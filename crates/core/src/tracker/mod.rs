//! Pure game process tracking. The engine supplies times and session ids and executes effects.
pub mod runtime_sessions;
pub mod scripted;

use crate::playtime::Session;
use crate::ports::{ProcessInfo, StoreApp};
use crate::provider::path::normalize;
use std::collections::{BTreeMap, BTreeSet};
use std::time::UNIX_EPOCH;

const DAY: i64 = 24 * 60 * 60;

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Entry {
    pub key: String,
    pub install_dir: String,
    pub source: String,
    pub counter: bool,
    pub game_id: Option<u64>,
    pub title: String,
    /// The provider id, matching `StoreApp::source` on a process the store hosts.
    pub provider: String,
    /// The provider-local app id, matching `StoreApp::id`.
    pub store_id: String,
    /// When true, only store app-id evidence may mark this entry running; the executable path
    /// never does. Store games hosted by a launch wrapper or compatibility layer set this.
    pub requires_app_id: bool,
}
#[derive(Clone, Debug)]
pub enum Input {
    Library {
        account: Option<String>,
        entries: Vec<Entry>,
        at: i64,
    },
    Listed {
        at: i64,
        processes: Vec<ProcessInfo>,
    },
    Exited {
        process: ProcessInfo,
        at: i64,
    },
    Tick {
        now: i64,
    },
    Stop {
        at: i64,
    },
}
#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Effect {
    GameStopped {
        key: String,
        play_period: String,
        last_gameplay_exit: i64,
        /// Length of the session that just ended, from its start to the last exit.
        play_seconds: u32,
    },
    Watch(ProcessInfo),
    OpenSession(Session),
    Checkpoint {
        id: String,
        at: i64,
    },
    CloseSession {
        id: String,
        ended_at: i64,
        game_id: Option<u64>,
    },
    ReadCounter {
        key: String,
    },
}

type Identity = (u32, std::time::SystemTime);
struct Running {
    /// When this execution began: the earliest process start, clamped by the observation time and
    /// the tracker's floor. It survives daily session splits and is the authority for the live
    /// session clock, including counter-backed entries whose sessions are not recorded here.
    started_at: i64,
    play_period: String,
    processes: BTreeMap<Identity, ProcessInfo>,
    session: Option<Session>,
    last_exit: i64,
}
/// Matching rules are supplied by the host, allowing both platforms to be tested anywhere.
pub struct Tracker {
    policies: BTreeMap<String, crate::drm_free::ProcessPolicy>,
    process_attributions: BTreeMap<Identity, String>,
    floor: i64,
    windows: bool,
    account: Option<String>,
    entries: BTreeMap<String, Entry>,
    active: BTreeMap<String, Running>,
}
impl Tracker {
    pub fn new(windows: bool) -> Self {
        Self {
            windows,
            account: None,
            policies: BTreeMap::new(),
            process_attributions: BTreeMap::new(),
            floor: i64::MIN,
            entries: BTreeMap::new(),
            active: BTreeMap::new(),
        }
    }
    pub fn set_policies(&mut self, policies: BTreeMap<String, crate::drm_free::ProcessPolicy>) {
        if self.policies != policies {
            self.process_attributions.clear();
        }
        self.policies = policies;
    }
    pub fn set_floor(&mut self, at: i64) {
        self.floor = at;
    }

    pub fn running(&self) -> BTreeSet<String> {
        self.active.keys().cloned().collect()
    }

    /// The Unix second each running game's current execution began, by library key. This is the
    /// authoritative session clock source: it is known for counter-backed entries too, where no
    /// durable [`Session`] exists, and it keeps the original start across daily session splits.
    pub fn running_started_at(&self) -> BTreeMap<String, i64> {
        self.active
            .iter()
            .map(|(key, running)| (key.clone(), running.started_at))
            .collect()
    }

    pub fn update(&mut self, input: Input, mut next_id: impl FnMut() -> String) -> Vec<Effect> {
        let mut effects = Vec::new();
        match input {
            Input::Library {
                account,
                entries,
                at,
            } => {
                if account != self.account || account.is_none() {
                    if self.account.is_some() {
                        self.floor = at;
                    }
                    self.stop(at, &mut effects, &mut next_id);
                    self.process_attributions.clear();
                }
                self.account = account;
                let entries: BTreeMap<_, _> =
                    entries.into_iter().map(|e| (e.key.clone(), e)).collect();
                let removed: Vec<_> =
                    self.active
                        .keys()
                        .filter(|key| {
                            entries.get(*key).zip(self.entries.get(*key)).is_none_or(
                                |(new, old)| {
                                    new.install_dir != old.install_dir
                                        || new.counter != old.counter
                                        || new.source != old.source
                                        || new.store_id != old.store_id
                                        || new.requires_app_id != old.requires_app_id
                                },
                            )
                        })
                        .cloned()
                        .collect();
                if !removed.is_empty() {
                    self.floor = at;
                }
                for key in removed {
                    self.close(&key, at, &mut effects, &mut next_id);
                }
                self.process_attributions.retain(|_, key| {
                    entries
                        .get(key)
                        .zip(self.entries.get(key))
                        .is_some_and(|(new, old)| {
                            new.install_dir == old.install_dir
                                && new.source == old.source
                                && new.game_id == old.game_id
                                && new.counter == old.counter
                                && new.store_id == old.store_id
                                && new.requires_app_id == old.requires_app_id
                        })
                });
                self.entries = entries;
            }
            Input::Listed { at, processes } if self.account.is_some() => {
                let process_index: BTreeMap<_, _> = processes
                    .iter()
                    .map(|process| ((process.pid, process.created_at), process))
                    .collect();
                let mut grouped: BTreeMap<String, BTreeMap<Identity, ProcessInfo>> =
                    BTreeMap::new();
                for process in processes.iter().cloned() {
                    if let Some(entry) = match_process_policy(
                        &self.entries,
                        &self.policies,
                        &process,
                        &process_index,
                        &self.process_attributions,
                        self.windows,
                    ) {
                        grouped
                            .entry(entry.key.clone())
                            .or_default()
                            .insert((process.pid, process.created_at), process);
                    }
                }
                self.process_attributions = grouped
                    .iter()
                    .flat_map(|(key, processes)| {
                        processes.keys().map(|identity| (*identity, key.clone()))
                    })
                    .collect();
                let old_keys: Vec<_> = self.active.keys().cloned().collect();
                for key in old_keys {
                    let current = grouped.get(&key);
                    let running = self.active.get_mut(&key).unwrap();
                    let missing: Vec<_> = running
                        .processes
                        .keys()
                        .filter(|id| current.is_none_or(|p| !p.contains_key(id)))
                        .copied()
                        .collect();
                    for id in missing {
                        running.processes.remove(&id);
                        running.last_exit = running.last_exit.max(at);
                    }
                    if running.processes.is_empty() && current.is_none_or(|p| p.is_empty()) {
                        let manual = self.entries[&key].source == "manual";
                        if !manual || at >= running.last_exit.saturating_add(10) {
                            let ended = running.last_exit;
                            let period = running.play_period.clone();
                            let play_seconds = ended
                                .saturating_sub(running.started_at)
                                .clamp(0, u32::MAX as i64)
                                as u32;
                            self.close(&key, ended, &mut effects, &mut next_id);
                            if manual {
                                effects.push(Effect::GameStopped {
                                    key,
                                    play_period: period,
                                    last_gameplay_exit: ended,
                                    play_seconds,
                                });
                            }
                        }
                    }
                }
                for (key, processes) in grouped {
                    if !self.active.contains_key(&key) {
                        let started_at = processes
                            .values()
                            .filter_map(|p| p.created_at.duration_since(UNIX_EPOCH).ok())
                            .map(|t| t.as_secs() as i64)
                            .min()
                            .unwrap_or(at)
                            .min(at)
                            .max(self.floor);
                        let session = self.open(&key, started_at, &mut effects, &mut next_id);
                        self.active.insert(
                            key.clone(),
                            Running {
                                started_at,
                                play_period: if self.entries[&key].source == "manual" {
                                    next_id()
                                } else {
                                    String::new()
                                },
                                processes: BTreeMap::new(),
                                session,
                                last_exit: i64::MIN,
                            },
                        );
                    }
                    let running = self.active.get_mut(&key).unwrap();
                    for (id, process) in processes {
                        if let std::collections::btree_map::Entry::Vacant(slot) =
                            running.processes.entry(id)
                        {
                            effects.push(Effect::Watch(process.clone()));
                            slot.insert(process);
                        }
                    }
                }
            }
            Input::Exited { process, at } => {
                let id = (process.pid, process.created_at);
                let key = self
                    .active
                    .iter()
                    .find(|(_, r)| r.processes.contains_key(&id))
                    .map(|(k, _)| k.clone());
                if let Some(key) = key {
                    let running = self.active.get_mut(&key).unwrap();
                    running.processes.remove(&id);
                    running.last_exit = running.last_exit.max(at);
                    if running.processes.is_empty() && self.entries[&key].source != "manual" {
                        self.close(&key, at, &mut effects, &mut next_id);
                    }
                }
            }
            Input::Tick { now } => {
                let keys: Vec<_> = self.active.keys().cloned().collect();
                for key in keys {
                    let now = if self.active[&key].processes.is_empty() {
                        self.active[&key].last_exit
                    } else {
                        now
                    };
                    self.checkpoint(&key, now, &mut effects, &mut next_id);
                }
            }
            Input::Stop { at } => {
                self.floor = at;
                self.stop(at, &mut effects, &mut next_id);
                self.account = None;
            }
            _ => {}
        }
        effects
    }
    fn open(
        &self,
        key: &str,
        at: i64,
        effects: &mut Vec<Effect>,
        next_id: &mut impl FnMut() -> String,
    ) -> Option<Session> {
        let entry = &self.entries[key];
        if entry.counter {
            return None;
        }
        let row = Session {
            id: next_id(),
            account_id: self.account.clone()?,
            entry_key: key.into(),
            game_id: entry.game_id,
            source: entry.source.clone(),
            platform_id: 6,
            started_at: at,
            checkpoint_at: at,
            ended_at: None,
        };
        effects.push(Effect::OpenSession(row.clone()));
        Some(row)
    }
    fn checkpoint(
        &mut self,
        key: &str,
        now: i64,
        effects: &mut Vec<Effect>,
        next_id: &mut impl FnMut() -> String,
    ) {
        while let Some(session) = self.active.get(key).and_then(|r| r.session.as_ref()) {
            let boundary = session.started_at.saturating_add(DAY);
            if now < boundary {
                break;
            }
            effects.push(Effect::CloseSession {
                id: session.id.clone(),
                ended_at: boundary,
                game_id: self.entries[key].game_id,
            });
            let next = self.open(key, boundary, effects, next_id);
            self.active.get_mut(key).unwrap().session = next;
        }
        if let Some(session) = self.active.get_mut(key).and_then(|r| r.session.as_mut())
            && now.saturating_sub(session.checkpoint_at) >= 60
        {
            session.checkpoint_at = now;
            effects.push(Effect::Checkpoint {
                id: session.id.clone(),
                at: now,
            });
        }
    }
    fn close(
        &mut self,
        key: &str,
        at: i64,
        effects: &mut Vec<Effect>,
        next_id: &mut impl FnMut() -> String,
    ) {
        let at = at.max(self.active[key].last_exit);
        self.checkpoint(key, at, effects, next_id);
        let running = self.active.remove(key).unwrap();
        if let Some(session) = running.session {
            effects.push(Effect::CloseSession {
                id: session.id,
                ended_at: at,
                game_id: self.entries[key].game_id,
            });
        } else {
            effects.push(Effect::ReadCounter { key: key.into() });
        }
    }
    fn stop(&mut self, at: i64, effects: &mut Vec<Effect>, next_id: &mut impl FnMut() -> String) {
        for key in self.running() {
            self.close(&key, at, effects, next_id);
        }
    }
}

/// Deepest folder wins; the executable must be below a separator, never merely share a prefix.
pub fn match_entry<'a>(
    entries: &'a BTreeMap<String, Entry>,
    exe: &str,
    windows: bool,
) -> Option<&'a Entry> {
    let compare = |path: &str| {
        let path = normalize(path);
        if windows { path.to_lowercase() } else { path }
    };
    let exe = compare(exe);
    entries
        .values()
        .filter_map(|entry| {
            let dir = compare(&entry.install_dir);
            if dir.is_empty() {
                return None;
            }
            let prefix = if dir.ends_with(['/', '\\']) {
                dir.clone()
            } else {
                format!("{dir}{}", if windows { '\\' } else { '/' })
            };
            (exe.starts_with(&prefix) && exe.len() > prefix.len()).then_some((dir.len(), entry))
        })
        .max_by_key(|(depth, _)| *depth)
        .map(|(_, entry)| entry)
}
fn match_policy<'a>(
    entries: &'a BTreeMap<String, Entry>,
    policies: &BTreeMap<String, crate::drm_free::ProcessPolicy>,
    exe: &str,
    windows: bool,
) -> Option<&'a Entry> {
    let compare = |p: &str| {
        let p = normalize(p);
        if windows { p.to_lowercase() } else { p }
    };
    let executable = compare(exe);
    entries
        .values()
        .filter_map(|entry| {
            if entry.requires_app_id {
                return None;
            }
            let root = compare(&entry.install_dir);
            let prefix = format!(
                "{}{}",
                root.trim_end_matches(['/', '\\']),
                if windows { '\\' } else { '/' }
            );
            if !executable.starts_with(&prefix) {
                return None;
            }
            let explicit = match policies.get(&entry.key) {
                Some(crate::drm_free::ProcessPolicy::Ignored) => return None,
                Some(crate::drm_free::ProcessPolicy::Explicit { gameplay, .. }) => {
                    if !gameplay.iter().any(|p| compare(p) == executable) {
                        return None;
                    }
                    true
                }
                _ if entry.source == "manual" => return None,
                _ => false,
            };
            Some((explicit, root.len(), entry))
        })
        .max_by(|a, b| {
            (a.0, a.1)
                .cmp(&(b.0, b.1))
                .then_with(|| b.2.key.cmp(&a.2.key))
        })
        .map(|(_, _, e)| e)
}

/// A process reports the store app a launch wrapper or compatibility layer hosts. The app id is
/// authoritative: it names the game even when the executable belongs to a runtime or Proton build.
fn match_store_app<'a>(
    entries: &'a BTreeMap<String, Entry>,
    app: Option<&StoreApp>,
) -> Option<&'a Entry> {
    let app = app?;
    entries.values().find(|entry| {
        entry.requires_app_id && entry.provider == app.source && entry.store_id == app.id
    })
}

/// A launched wrapper can hand execution to a child outside the game's installation folder.
/// Keep that child with the entry matched by its parent chain, using PID plus creation time so a
/// reused PID cannot inherit an old game's attribution.
fn match_process_policy<'a>(
    entries: &'a BTreeMap<String, Entry>,
    policies: &BTreeMap<String, crate::drm_free::ProcessPolicy>,
    process: &ProcessInfo,
    process_index: &BTreeMap<(u32, std::time::SystemTime), &ProcessInfo>,
    previous_attributions: &BTreeMap<Identity, String>,
    windows: bool,
) -> Option<&'a Entry> {
    let mut current = Some(process);
    let mut visited = BTreeSet::new();
    while let Some(process) = current {
        if !visited.insert((process.pid, process.created_at)) {
            return None;
        }
        if let Some(entry) = match_store_app(entries, process.store_app.as_ref()) {
            return Some(entry);
        }
        if let Some(entry) = match_policy(entries, policies, &process.exe_path, windows) {
            return Some(entry);
        }
        let parent = process.parent.as_ref()?;
        let identity = (parent.pid, parent.created_at);
        if let Some(parent_process) = process_index.get(&identity) {
            current = Some(*parent_process);
        } else if let Some(entry) = previous_attributions
            .get(&identity)
            .and_then(|key| entries.get(key))
        {
            return Some(entry);
        } else {
            current = None;
        }
    }
    None
}

#[cfg(test)]
mod tests;
