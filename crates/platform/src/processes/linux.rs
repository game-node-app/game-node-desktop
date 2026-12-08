//! `/proc` process inspection for external runtime-use checks and playtime tracking.
//!
//! The identity of a process is `(pid, start time)`: Linux reuses PIDs, so a start-time change
//! means a different process. `created_at` is derived from `/proc/stat` `btime` and the `starttime`
//! field of `/proc/<pid>/stat`, assuming the common Linux userspace clock of 100 ticks per second.
//! Unreadable processes are skipped, exactly as the Windows adapter skips inaccessible handles.
use std::collections::BTreeMap;
use std::io::Read;
use std::time::{Duration, SystemTime, UNIX_EPOCH};

use gamenode_core::ports::{ProcessError, ProcessIdentity, ProcessInfo, Processes, StoreApp};

/// Linux `USER_HZ`; every architecture GameNode ships for uses 100 except alpha.
const TICKS_PER_SECOND: u64 = 100;

/// Bound on the `/proc` metadata read for one candidate process. Only store app ids are kept;
/// no other environment value or argument leaves the adapter.
const METADATA_LIMIT: u64 = 64 * 1024;

#[derive(Default)]
pub struct HostProcesses;

impl HostProcesses {
    pub fn new() -> Self {
        Self
    }
}

#[derive(Clone, Copy)]
struct Stat {
    parent: u32,
    start_ticks: u64,
}

fn boot_time() -> Option<SystemTime> {
    let text = std::fs::read_to_string("/proc/stat").ok()?;
    let seconds: u64 = text
        .lines()
        .find_map(|line| line.strip_prefix("btime "))?
        .trim()
        .parse()
        .ok()?;
    Some(UNIX_EPOCH + Duration::from_secs(seconds))
}

fn stat(pid: u32) -> Option<Stat> {
    let text = std::fs::read_to_string(format!("/proc/{pid}/stat")).ok()?;
    // `comm` may contain spaces and parentheses; fields resume after its final ')'.
    let mut fields = text.rsplit_once(')')?.1.split_ascii_whitespace();
    let _state = fields.next()?;
    let parent = fields.next()?.parse().ok()?;
    let start_ticks = fields.nth(17)?.parse().ok()?;
    Some(Stat {
        parent,
        start_ticks,
    })
}

fn executable(pid: u32) -> Option<String> {
    let path = std::fs::read_link(format!("/proc/{pid}/exe")).ok()?;
    let path = path.to_string_lossy();
    // A replaced or unlinked binary keeps the approved pathname plus this kernel suffix; keep
    // the process visible so a backup is not allowed to race an emulator running the old image.
    Some(path.strip_suffix(" (deleted)").unwrap_or(&path).to_owned())
}

/// Reads at most [`METADATA_LIMIT`] bytes of a `/proc` file.
fn read_bounded(path: &str) -> Option<Vec<u8>> {
    read_prefix(std::fs::File::open(path).ok()?)
}

fn read_prefix(source: impl Read) -> Option<Vec<u8>> {
    let mut bytes = Vec::new();
    source.take(METADATA_LIMIT).read_to_end(&mut bytes).ok()?;
    Some(bytes)
}

/// The process class that can report a store app id in its environment or command line.
///
/// Steam launches every game through its runtime or Proton, so the game and the Wine processes
/// live under `steamapps`, while the wrappers are named executables outside it.
fn is_steam_candidate(exe: &str) -> bool {
    if exe.contains("/steamapps/") || exe.contains("/Steam/steamrt") {
        return true;
    }
    matches!(
        exe.rsplit('/').next(),
        Some(
            "reaper"
                | "pv-adverb"
                | "srt-bwrap"
                | "srt-launcher-service"
                | "steam-runtime-supervisor"
                | "steam-runtime-launch-client"
                | "proton"
                | "wine-preloader"
                | "wine64-preloader"
                | "wineserver"
                | "winedevice.exe"
        )
    )
}

/// The value of one NUL-terminated `KEY=value` entry, without copying unrelated values.
fn environment_value<'a>(environment: &'a [u8], key: &[u8]) -> Option<&'a [u8]> {
    environment
        .split(|byte| *byte == 0)
        .find_map(|entry| entry.strip_prefix(key)?.strip_prefix(b"="))
}

/// A numeric app id: non-empty, at most ten digits, and nothing else.
fn app_id(bytes: &[u8]) -> Option<String> {
    if bytes.is_empty() || bytes.len() > 10 || !bytes.iter().all(u8::is_ascii_digit) {
        return None;
    }
    String::from_utf8(bytes.to_vec()).ok()
}

/// `.../steamapps/compatdata/<appid>` names the app the prefix belongs to.
fn compatibility_prefix_id(path: &[u8]) -> Option<String> {
    let text = std::str::from_utf8(path).ok()?.trim_end_matches('/');
    let last = text.rsplit('/').next()?;
    app_id(last.as_bytes())
}

/// `reaper SteamLaunch AppId=<appid>` carries the app id in its arguments.
fn command_line_id(command_line: &[u8]) -> Option<String> {
    let arguments: Vec<&[u8]> = command_line.split(|byte| *byte == 0).collect();
    if !arguments.contains(&b"SteamLaunch".as_slice()) {
        return None;
    }
    arguments
        .iter()
        .find_map(|argument| argument.strip_prefix(b"AppId=").and_then(app_id))
}

/// Extracts the store app a launch wrapper or compatibility layer hosts. Only the app id leaves
/// this function; no other environment value or argument is retained or logged.
fn parse_store_app(environment: &[u8], command_line: &[u8]) -> Option<StoreApp> {
    let id = [
        b"STEAM_COMPAT_APP_ID".as_slice(),
        b"SteamAppId",
        b"SteamGameId",
    ]
    .iter()
    .find_map(|key| environment_value(environment, key).and_then(app_id))
    .or_else(|| {
        environment_value(environment, b"STEAM_COMPAT_DATA_PATH").and_then(compatibility_prefix_id)
    })
    .or_else(|| command_line_id(command_line))?;
    Some(StoreApp {
        source: "steam".into(),
        id,
    })
}

fn inspect(pid: u32, boot: SystemTime) -> Option<(ProcessInfo, u32)> {
    let stat = stat(pid)?;
    let exe_path = executable(pid)?;
    let store_app = is_steam_candidate(&exe_path)
        .then(|| {
            let environment = read_bounded(&format!("/proc/{pid}/environ")).unwrap_or_default();
            let command_line = read_bounded(&format!("/proc/{pid}/cmdline")).unwrap_or_default();
            parse_store_app(&environment, &command_line)
        })
        .flatten();
    Some((
        ProcessInfo {
            pid,
            created_at: boot
                + Duration::from_millis(stat.start_ticks.saturating_mul(1000 / TICKS_PER_SECOND)),
            exe_path,
            parent: None,
            store_app,
        },
        stat.parent,
    ))
}

impl Processes for HostProcesses {
    fn list(&self) -> Result<Vec<ProcessInfo>, ProcessError> {
        let boot = boot_time().ok_or(ProcessError::Failed)?;
        let entries = std::fs::read_dir("/proc").map_err(|_| ProcessError::Failed)?;
        let mut identities = BTreeMap::new();
        let mut rows: Vec<(ProcessInfo, u32)> = Vec::new();
        for entry in entries.flatten() {
            let Some(pid) = entry
                .file_name()
                .to_str()
                .and_then(|name| name.parse::<u32>().ok())
            else {
                continue;
            };
            let Some((process, parent)) = inspect(pid, boot) else {
                continue;
            };
            identities.insert(
                pid,
                ProcessIdentity {
                    pid,
                    created_at: process.created_at,
                },
            );
            rows.push((process, parent));
        }
        Ok(rows
            .into_iter()
            .map(|(mut process, parent)| {
                process.parent = identities
                    .get(&parent)
                    .filter(|identity| identity.created_at <= process.created_at)
                    .cloned();
                process
            })
            .collect())
    }

    fn watch(
        &self,
        process: &ProcessInfo,
        on_exit: Box<dyn FnOnce(SystemTime) + Send>,
    ) -> Result<(), ProcessError> {
        let boot = boot_time().ok_or(ProcessError::Failed)?;
        let (current, _) = inspect(process.pid, boot).ok_or(ProcessError::Failed)?;
        if current.created_at != process.created_at {
            return Err(ProcessError::Failed);
        }
        let pid = rustix::process::Pid::from_raw(process.pid as i32).ok_or(ProcessError::Failed)?;
        let watched_pid = process.pid;
        let watched_created_at = process.created_at;
        let pidfd = rustix::process::pidfd_open(pid, rustix::process::PidfdFlags::empty()).ok();
        std::thread::Builder::new()
            .name("gamenode-process-watch".into())
            .spawn(move || {
                let waited = pidfd.is_some_and(|fd| {
                    // A pidfd is readable once any process, child or not, exits. Polling it never
                    // reaps a child that the application owns.
                    let mut poll_fds = [rustix::event::PollFd::new(
                        &fd,
                        rustix::event::PollFlags::IN,
                    )];
                    loop {
                        match rustix::event::poll(&mut poll_fds, None) {
                            Ok(_) => return true,
                            Err(rustix::io::Errno::INTR) => continue,
                            Err(_) => return false,
                        }
                    }
                });
                if !waited {
                    // Kernels without pidfds, or a vanished descriptor: poll the identity.
                    while inspect(watched_pid, boot)
                        .is_some_and(|(seen, _)| seen.created_at == watched_created_at)
                    {
                        std::thread::sleep(Duration::from_secs(1));
                    }
                }
                on_exit(SystemTime::now());
            })
            .map_err(|_| ProcessError::Failed)?;
        Ok(())
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::process::{Command, Stdio};

    fn canonical(path: &str) -> std::path::PathBuf {
        std::fs::canonicalize(path).unwrap()
    }

    fn environment(entries: &[&str]) -> Vec<u8> {
        entries.join("\0").into_bytes()
    }

    fn command_line(arguments: &[&str]) -> Vec<u8> {
        arguments.join("\0").into_bytes()
    }

    #[test]
    fn a_steam_wrapper_reports_the_app_it_hosts() {
        let compat = "STEAM_COMPAT_DATA_PATH=/games/steamapps/compatdata/2379780\0OTHER=value\0";
        for (entry, expected) in [
            ("STEAM_COMPAT_APP_ID=2379780", "2379780"),
            ("SteamAppId=2379780", "2379780"),
            ("SteamGameId=2379780", "2379780"),
        ] {
            let value = parse_store_app(&environment(&[entry, "PATH=/usr/bin"]), b"")
                .expect("the app id is read");
            assert_eq!(value.source, "steam");
            assert_eq!(value.id, expected);
        }
        let prefix = parse_store_app(compat.as_bytes(), b"").expect("the prefix names the app");
        assert_eq!(prefix.id, "2379780");
    }

    #[test]
    fn the_reaper_command_line_supplies_the_app_id() {
        let arguments = command_line(&[
            "/home/me/.local/share/Steam/steamrt64/reaper",
            "SteamLaunch",
            "AppId=2379780",
            "--",
            "/bin/true",
        ]);
        assert_eq!(
            parse_store_app(b"", &arguments).map(|app| app.id),
            Some("2379780".to_owned())
        );
        // Without the wrapper name the argument is not trusted.
        let plain = command_line(&["/usr/bin/game", "AppId=999"]);
        assert!(parse_store_app(b"", &plain).is_none());
    }

    #[test]
    fn a_non_steam_process_reports_no_app() {
        let entries = environment(&["SteamAppId=not-a-number", "DISPLAY=:0"]);
        assert!(parse_store_app(&entries, b"").is_none());
        assert!(parse_store_app(b"", b"").is_none());
        let too_long = environment(&["SteamAppId=12345678901"]);
        assert!(parse_store_app(&too_long, b"").is_none());
    }

    #[test]
    fn an_unreadable_or_oversized_file_is_bounded() {
        assert!(read_bounded("/proc/self/does-not-exist").is_none());
        let padded = format!("SteamAppId=2379780\0{}", "A".repeat(200 * 1024));
        let bytes = read_prefix(padded.as_bytes()).expect("the prefix is readable");
        assert_eq!(bytes.len() as u64, METADATA_LIMIT);
        assert_eq!(
            parse_store_app(&bytes, b"").map(|app| app.id),
            Some("2379780".to_owned())
        );
        let beyond = format!("{}STEAM_COMPAT_APP_ID=2379780\0", "A".repeat(70 * 1024));
        let bytes = read_prefix(beyond.as_bytes()).expect("the prefix is readable");
        assert!(
            parse_store_app(&bytes, b"").is_none(),
            "a key beyond the bound is not read"
        );
    }

    /// Acceptance helper for a machine with Steam open: prints the app ids the live process tree
    /// reports, so a Proton or Steam Linux Runtime game can be checked end to end.
    #[test]
    #[ignore = "reads the live /proc of this machine"]
    fn live_steam_layer_processes_report_their_app() {
        let mut apps: std::collections::BTreeMap<String, usize> = Default::default();
        for process in HostProcesses::new().list().unwrap() {
            if let Some(app) = process.store_app {
                *apps
                    .entry(format!("{}:{}", app.source, app.id))
                    .or_default() += 1;
            }
        }
        for (app, count) in &apps {
            println!("{app} reported by {count} process(es)");
        }
        assert!(
            !apps.is_empty(),
            "no process reported a store app id; is a Steam game running?"
        );
    }

    #[test]
    fn only_steam_launch_processes_are_candidates() {
        for exe in [
            "/games/steamapps/common/Balatro/Balatro.exe",
            "/home/me/.local/share/Steam/steamrt64/reaper",
            "/usr/lib/pressure-vessel/from-host/libexec/steam-runtime-tools-0/pv-adverb",
            "/games/steamapps/common/Proton - Experimental/files/bin/wineserver",
        ] {
            assert!(is_steam_candidate(exe), "{exe} is a candidate");
        }
        for exe in ["/usr/bin/firefox", "/home/me/games/balatro/Balatro"] {
            assert!(!is_steam_candidate(exe), "{exe} is not a candidate");
        }
    }

    #[test]
    fn a_child_is_listed_with_its_real_executable_and_parent() {
        let mut child = Command::new("/bin/sleep")
            .arg("5")
            .stdin(Stdio::null())
            .spawn()
            .unwrap();
        let adapter = HostProcesses::new();
        let process = adapter
            .list()
            .unwrap()
            .into_iter()
            .find(|process| process.pid == child.id())
            .expect("the child is listed");
        assert_eq!(
            std::path::Path::new(&process.exe_path),
            canonical("/bin/sleep")
        );
        let parent = process
            .parent
            .as_ref()
            .expect("the observing test process is its parent");
        assert_eq!(parent.pid, std::process::id());
        assert!(parent.created_at <= process.created_at);

        let (tx, rx) = std::sync::mpsc::channel();
        adapter
            .watch(
                &process,
                Box::new(move |at| {
                    tx.send(at).unwrap();
                }),
            )
            .unwrap();
        child.kill().unwrap();
        child.wait().unwrap();
        let at = rx.recv_timeout(Duration::from_secs(10)).unwrap();
        assert!(at >= process.created_at);
        assert!(at <= SystemTime::now());
    }

    #[test]
    fn a_reused_pid_identity_is_refused() {
        let mut child = Command::new("/bin/sleep")
            .arg("5")
            .stdin(Stdio::null())
            .spawn()
            .unwrap();
        let adapter = HostProcesses::new();
        let current = adapter
            .list()
            .unwrap()
            .into_iter()
            .find(|process| process.pid == child.id())
            .unwrap();
        let stale = ProcessInfo {
            created_at: current.created_at - Duration::from_secs(1),
            ..current
        };
        assert_eq!(
            adapter.watch(&stale, Box::new(|_| panic!("must not report an exit"))),
            Err(ProcessError::Failed)
        );
        child.kill().unwrap();
        child.wait().unwrap();
    }
}
