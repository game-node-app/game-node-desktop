//! Minimal reader for Steam's binary `appcache/appinfo.vdf` (v41).
//!
//! The cache is a large, undocumented, user-writable file. This reader seeks over the entries it
//! does not need, parses only the requested app ids plus the SteamPlay manifest app (`891390`),
//! and enforces bounds on every length it trusts. A different magic, a truncated file or an
//! unknown value type is reported as unsupported rather than guessed at; the scan then keeps the
//! facts it resolved last time.

use std::{
    collections::{BTreeMap, BTreeSet},
    io::{Read, Seek, SeekFrom},
};

use super::Files;

const MAGIC: u32 = 0x0756_4429;
const HEADER_LEN: u64 = 16;
const ENTRY_FIXED: u64 = 60;
const MAX_FILE: u64 = 512 * 1024 * 1024;
const MAX_STRING_TABLE: u64 = 64 * 1024 * 1024;
const MAX_ENTRY: u64 = 64 * 1024 * 1024;
const MAX_STRINGS: u32 = 1_000_000;
const MAX_DEPTH: usize = 32;

/// The SteamPlay manifest app, whose `extended.compat_tools` and `extended.app_mappings` name the
/// built-in compatibility tools and their per-app defaults.
pub const STEAMPLAY_APP_ID: u32 = 891_390;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum AppInfoError {
    /// A version or layout this reader does not support.
    Unsupported,
    /// The file ended or contradicted its own lengths.
    Malformed,
    /// The file could not be opened or read.
    Io,
}

#[derive(Clone, Debug, Default)]
pub struct AppInfo {
    pub apps: BTreeMap<u32, App>,
    pub tools: BTreeMap<String, Tool>,
    pub mappings: BTreeMap<u32, Mapping>,
    /// At least one wanted entry was malformed or could not be parsed. The facts resolved from the
    /// rest of the file are still usable, but the scan is degraded and keeps last-known values.
    pub degraded: bool,
}

#[derive(Clone, Debug, Default)]
pub struct App {
    pub name: Option<String>,
    pub app_type: Option<String>,
    pub oslist: Vec<String>,
    pub launch_oslist: BTreeSet<String>,
    pub depots: BTreeMap<String, Depot>,
    /// The app's own per-platform default (`config.app_mappings`).
    pub mappings: Vec<Mapping>,
}

#[derive(Clone, Debug, Default)]
pub struct Depot {
    pub oslist: Vec<String>,
    pub dlc: bool,
    pub shared: bool,
}

#[derive(Clone, Debug, Default)]
pub struct Mapping {
    pub platform: Option<String>,
    pub tool: String,
}

#[derive(Clone, Debug, Default)]
pub struct Tool {
    pub appid: Option<u32>,
    pub display_name: Option<String>,
    pub from_oslist: Vec<String>,
    pub aliases: Vec<String>,
}

/// Reads the cache, visiting only `wanted` app ids (which should include [`STEAMPLAY_APP_ID`]).
pub fn read(
    files: &dyn Files,
    path: &str,
    wanted: &BTreeSet<u32>,
) -> Result<AppInfo, AppInfoError> {
    let mut file = files.open(path).map_err(|_| AppInfoError::Io)?;
    let len = file.seek(SeekFrom::End(0)).map_err(|_| AppInfoError::Io)?;
    if len < HEADER_LEN || len > MAX_FILE {
        return Err(AppInfoError::Unsupported);
    }
    file.seek(SeekFrom::Start(0))
        .map_err(|_| AppInfoError::Io)?;
    let mut header = [0u8; HEADER_LEN as usize];
    file.read_exact(&mut header)
        .map_err(|_| AppInfoError::Malformed)?;
    if u32::from_le_bytes(header[0..4].try_into().unwrap()) != MAGIC {
        return Err(AppInfoError::Unsupported);
    }
    let string_table_offset = u64::from_le_bytes(header[8..16].try_into().unwrap());
    if string_table_offset < HEADER_LEN || string_table_offset > len {
        return Err(AppInfoError::Malformed);
    }
    let table_len = len - string_table_offset;
    if table_len > MAX_STRING_TABLE {
        return Err(AppInfoError::Unsupported);
    }
    file.seek(SeekFrom::Start(string_table_offset))
        .map_err(|_| AppInfoError::Io)?;
    let mut table = vec![0u8; table_len as usize];
    file.read_exact(&mut table)
        .map_err(|_| AppInfoError::Malformed)?;
    let strings = parse_string_table(&table).ok_or(AppInfoError::Malformed)?;

    let mut info = AppInfo::default();
    let mut found = BTreeSet::new();
    file.seek(SeekFrom::Start(HEADER_LEN))
        .map_err(|_| AppInfoError::Io)?;
    let mut position = HEADER_LEN;
    while position + 8 <= string_table_offset {
        let mut id_and_size = [0u8; 8];
        file.read_exact(&mut id_and_size)
            .map_err(|_| AppInfoError::Malformed)?;
        position += 8;
        let app_id = u32::from_le_bytes(id_and_size[0..4].try_into().unwrap());
        if app_id == 0 {
            break;
        }
        let size = u32::from_le_bytes(id_and_size[4..8].try_into().unwrap()) as u64;
        if size < ENTRY_FIXED {
            return Err(AppInfoError::Malformed);
        }
        let mut rest = [0u8; ENTRY_FIXED as usize];
        file.read_exact(&mut rest)
            .map_err(|_| AppInfoError::Malformed)?;
        position += ENTRY_FIXED;
        let blob_len = size - ENTRY_FIXED;
        if blob_len > MAX_ENTRY || position + blob_len > string_table_offset {
            return Err(AppInfoError::Malformed);
        }
        if wanted.contains(&app_id) {
            let mut blob = vec![0u8; blob_len as usize];
            file.read_exact(&mut blob)
                .map_err(|_| AppInfoError::Malformed)?;
            found.insert(app_id);
            match parse_app(&blob, &strings) {
                Some(app) => {
                    if app_id == STEAMPLAY_APP_ID {
                        info.tools = app.tools;
                        info.mappings = app.global_mappings.into_iter().collect();
                    }
                    info.apps.insert(app_id, app.app);
                }
                None => info.degraded = true,
            }
        } else {
            file.seek(SeekFrom::Current(blob_len as i64))
                .map_err(|_| AppInfoError::Io)?;
        }
        position += blob_len;
        if found.len() == wanted.len() {
            break;
        }
    }
    Ok(info)
}

struct ParsedApp {
    app: App,
    tools: BTreeMap<String, Tool>,
    global_mappings: Vec<(u32, Mapping)>,
}

fn parse_app(blob: &[u8], strings: &[String]) -> Option<ParsedApp> {
    let mut position = 0;
    let root = parse_dict(blob, &mut position, strings, 0).ok()?;
    let appinfo = root.get("appinfo").and_then(Value::dict)?;
    let common = appinfo.get("common").and_then(Value::dict);
    let config = appinfo.get("config").and_then(Value::dict);
    let extended = appinfo.get("extended").and_then(Value::dict);

    let mut app = App {
        name: common
            .and_then(|common| common.get("name"))
            .and_then(Value::text)
            .map(str::to_owned),
        app_type: common
            .and_then(|common| common.get("type"))
            .and_then(Value::text)
            .map(|value| value.trim().to_ascii_lowercase()),
        oslist: common
            .and_then(|common| common.get("oslist"))
            .and_then(Value::text)
            .map(oslist)
            .unwrap_or_default(),
        ..App::default()
    };

    if let Some(config) = config {
        if let Some(launch) = config.get("launch").and_then(Value::dict) {
            for value in launch.values().filter_map(Value::dict) {
                if let Some(os) = value
                    .get("config")
                    .and_then(Value::dict)
                    .and_then(|config| config.get("oslist"))
                    .and_then(Value::text)
                {
                    app.launch_oslist.extend(oslist(os));
                }
            }
        }
        app.mappings = mappings(config);
    }

    if let Some(depots) = appinfo.get("depots").and_then(Value::dict) {
        for (id, value) in depots {
            if id.is_empty() || !id.bytes().all(|b| b.is_ascii_digit()) {
                continue;
            }
            let Some(value) = value.dict() else {
                continue;
            };
            let config = value.get("config").and_then(Value::dict);
            let shared = value.contains_key("depotfromapp") || value.contains_key("sharedinstall");
            let dlc = value.contains_key("dlcappid")
                || config.is_some_and(|config| {
                    config.contains_key("dlcappid") || config.contains_key("optionaldlc")
                });
            let oslist = config
                .and_then(|config| config.get("oslist"))
                .and_then(Value::text)
                .map(oslist)
                .unwrap_or_default();
            app.depots.insert(
                id.clone(),
                Depot {
                    oslist,
                    dlc,
                    shared,
                },
            );
        }
    }

    let mut tools = BTreeMap::new();
    let mut global_mappings = Vec::new();
    if let Some(extended) = extended {
        if let Some(compat_tools) = extended.get("compat_tools").and_then(Value::dict) {
            for (id, value) in compat_tools {
                let Some(value) = value.dict() else {
                    continue;
                };
                tools.insert(
                    normalize_tool(id),
                    Tool {
                        appid: value.get("appid").and_then(Value::u64).map(|id| id as u32),
                        display_name: value
                            .get("display_name")
                            .and_then(Value::text)
                            .map(str::to_owned),
                        from_oslist: value
                            .get("from_oslist")
                            .and_then(Value::text)
                            .map(oslist)
                            .unwrap_or_default(),
                        aliases: value
                            .get("aliases")
                            .and_then(Value::text)
                            .map(|aliases| {
                                aliases
                                    .split(',')
                                    .map(normalize_tool)
                                    .filter(|alias| !alias.is_empty())
                                    .collect()
                            })
                            .unwrap_or_default(),
                    },
                );
            }
        }
        if let Some(global) = extended.get("app_mappings").and_then(Value::dict) {
            for (id, value) in global {
                let Ok(app_id) = id.trim().parse::<u32>() else {
                    continue;
                };
                let Some(value) = value.dict() else {
                    continue;
                };
                let Some(tool) = value.get("tool").and_then(Value::text) else {
                    continue;
                };
                let tool = tool.trim();
                if tool.is_empty() {
                    continue;
                }
                global_mappings.push((
                    app_id,
                    Mapping {
                        platform: value
                            .get("platform")
                            .and_then(Value::text)
                            .map(|platform| platform.trim().to_ascii_lowercase()),
                        tool: normalize_tool(tool),
                    },
                ));
            }
        }
    }
    Some(ParsedApp {
        app,
        tools,
        global_mappings,
    })
}

fn mappings(config: &BTreeMap<String, Value>) -> Vec<Mapping> {
    config
        .get("app_mappings")
        .and_then(Value::dict)
        .map(|mappings| {
            mappings
                .values()
                .filter_map(Value::dict)
                .filter_map(|mapping| {
                    let tool = mapping.get("tool").and_then(Value::text)?;
                    let tool = tool.trim();
                    if tool.is_empty() {
                        return None;
                    }
                    Some(Mapping {
                        platform: mapping
                            .get("platform")
                            .and_then(Value::text)
                            .map(|platform| platform.trim().to_ascii_lowercase()),
                        tool: normalize_tool(tool),
                    })
                })
                .collect()
        })
        .unwrap_or_default()
}

pub fn normalize_tool(value: &str) -> String {
    value.trim().to_ascii_lowercase()
}

fn oslist(value: &str) -> Vec<String> {
    value
        .split(',')
        .map(|part| part.trim().to_ascii_lowercase())
        .filter(|part| !part.is_empty())
        .collect()
}

fn parse_string_table(bytes: &[u8]) -> Option<Vec<String>> {
    if bytes.len() < 4 {
        return None;
    }
    let count = u32::from_le_bytes(bytes[0..4].try_into().ok()?);
    if count > MAX_STRINGS {
        return None;
    }
    let mut position = 4;
    let mut strings = Vec::with_capacity((count as usize).min(64 * 1024));
    for _ in 0..count {
        let end = bytes[position..].iter().position(|byte| *byte == 0)?;
        strings.push(String::from_utf8_lossy(&bytes[position..position + end]).into_owned());
        position += end + 1;
    }
    Some(strings)
}

#[derive(Clone, Debug, PartialEq)]
enum Value {
    Dict(BTreeMap<String, Value>),
    Text(String),
    WideText(String),
    Number(i64),
    Unsigned(u64),
}

impl Value {
    fn dict(&self) -> Option<&BTreeMap<String, Value>> {
        match self {
            Self::Dict(value) => Some(value),
            _ => None,
        }
    }

    fn text(&self) -> Option<&str> {
        match self {
            Self::Text(value) | Self::WideText(value) => Some(value),
            _ => None,
        }
    }

    fn u64(&self) -> Option<u64> {
        match self {
            Self::Number(value) => u64::try_from(*value).ok(),
            Self::Unsigned(value) => Some(*value),
            _ => None,
        }
    }
}

fn parse_dict(
    data: &[u8],
    position: &mut usize,
    strings: &[String],
    depth: usize,
) -> Result<BTreeMap<String, Value>, ()> {
    if depth > MAX_DEPTH {
        return Err(());
    }
    let mut values = BTreeMap::new();
    loop {
        let kind = *data.get(*position).ok_or(())?;
        *position += 1;
        if kind == 0x08 {
            return Ok(values);
        }
        let key = u32::from_le_bytes(
            data.get(*position..*position + 4)
                .ok_or(())?
                .try_into()
                .map_err(|_| ())?,
        );
        *position += 4;
        let key = strings
            .get(key as usize)
            .cloned()
            .unwrap_or_else(|| String::new());
        let value = match kind {
            0x00 => Value::Dict(parse_dict(data, position, strings, depth + 1)?),
            0x01 => {
                let end = data[*position..]
                    .iter()
                    .position(|byte| *byte == 0)
                    .ok_or(())?;
                let text = String::from_utf8_lossy(&data[*position..*position + end]).into_owned();
                *position += end + 1;
                Value::Text(text)
            }
            0x02 => {
                let raw = take::<4>(data, position)?;
                Value::Number(i64::from(i32::from_le_bytes(raw)))
            }
            0x03 => {
                let raw = take::<4>(data, position)?;
                let _ = f32::from_le_bytes(raw);
                Value::Unsigned(0)
            }
            0x04 | 0x06 => {
                let raw = take::<4>(data, position)?;
                Value::Unsigned(u64::from(u32::from_le_bytes(raw)))
            }
            0x05 => {
                let mut end = *position;
                while end + 1 < data.len() {
                    if data[end] == 0 && data[end + 1] == 0 {
                        break;
                    }
                    end += 2;
                }
                if end + 1 >= data.len() {
                    return Err(());
                }
                let units: Vec<u16> = data[*position..end]
                    .chunks_exact(2)
                    .map(|pair| u16::from_le_bytes([pair[0], pair[1]]))
                    .collect();
                let text = String::from_utf16_lossy(&units);
                *position = end + 2;
                Value::WideText(text)
            }
            0x07 => {
                let raw = take::<8>(data, position)?;
                Value::Unsigned(u64::from_le_bytes(raw))
            }
            0x0a => {
                let raw = take::<8>(data, position)?;
                Value::Number(i64::from_le_bytes(raw))
            }
            _ => return Err(()),
        };
        values.insert(key, value);
    }
}

fn take<const N: usize>(data: &[u8], position: &mut usize) -> Result<[u8; N], ()> {
    let raw = data
        .get(*position..*position + N)
        .ok_or(())?
        .try_into()
        .map_err(|_| ())?;
    *position += N;
    Ok(raw)
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::discovery::memory::MemoryFiles;

    #[derive(Clone, Debug)]
    enum Node {
        Dict(Vec<(&'static str, Node)>),
        Text(&'static str),
        UInt(u64),
    }

    fn write_dict(node: &Node, keys: &mut Vec<String>, out: &mut Vec<u8>) {
        let Node::Dict(entries) = node else {
            return;
        };
        for (key, value) in entries {
            let index = if let Some(index) = keys.iter().position(|entry| entry == key) {
                index
            } else {
                keys.push((*key).to_owned());
                keys.len() - 1
            };
            match value {
                Node::Dict(_) => {
                    out.push(0x00);
                    out.extend_from_slice(&(index as u32).to_le_bytes());
                    write_dict(value, keys, out);
                    out.push(0x08);
                }
                Node::Text(text) => {
                    out.push(0x01);
                    out.extend_from_slice(&(index as u32).to_le_bytes());
                    out.extend_from_slice(text.as_bytes());
                    out.push(0);
                }
                Node::UInt(number) => {
                    out.push(0x07);
                    out.extend_from_slice(&(index as u32).to_le_bytes());
                    out.extend_from_slice(&number.to_le_bytes());
                }
            }
        }
    }

    fn appinfo_fixture(apps: Vec<(u32, Node)>) -> Vec<u8> {
        let mut keys = Vec::new();
        let mut entries = Vec::new();
        for (id, tree) in apps {
            let mut blob = Vec::new();
            write_dict(&tree, &mut keys, &mut blob);
            blob.push(0x08);
            entries.push((id, blob));
        }
        let mut file = Vec::new();
        file.extend_from_slice(&MAGIC.to_le_bytes());
        file.extend_from_slice(&1u32.to_le_bytes());
        file.extend_from_slice(&0u64.to_le_bytes());
        for (id, blob) in &entries {
            file.extend_from_slice(&id.to_le_bytes());
            file.extend_from_slice(&((ENTRY_FIXED + blob.len() as u64) as u32).to_le_bytes());
            file.extend_from_slice(&[0u8; ENTRY_FIXED as usize]);
            file.extend_from_slice(blob);
        }
        file.extend_from_slice(&0u32.to_le_bytes());
        let table_offset = file.len() as u64;
        file[8..16].copy_from_slice(&table_offset.to_le_bytes());
        file.extend_from_slice(&(keys.len() as u32).to_le_bytes());
        for key in keys {
            file.extend_from_slice(key.as_bytes());
            file.push(0);
        }
        file
    }

    fn game_app() -> Node {
        Node::Dict(vec![(
            "appinfo",
            Node::Dict(vec![
                (
                    "common",
                    Node::Dict(vec![
                        ("name", Node::Text("Game")),
                        ("type", Node::Text("game")),
                        ("oslist", Node::Text("windows,macos,linux")),
                    ]),
                ),
                (
                    "config",
                    Node::Dict(vec![(
                        "launch",
                        Node::Dict(vec![(
                            "0",
                            Node::Dict(vec![(
                                "config",
                                Node::Dict(vec![("oslist", Node::Text("linux"))]),
                            )]),
                        )]),
                    )]),
                ),
                (
                    "depots",
                    Node::Dict(vec![(
                        "10",
                        Node::Dict(vec![(
                            "config",
                            Node::Dict(vec![("oslist", Node::Text("linux"))]),
                        )]),
                    )]),
                ),
            ]),
        )])
    }

    fn steamplay_app() -> Node {
        Node::Dict(vec![(
            "appinfo",
            Node::Dict(vec![(
                "extended",
                Node::Dict(vec![
                    (
                        "compat_tools",
                        Node::Dict(vec![(
                            "steamlinuxruntime_sniper",
                            Node::Dict(vec![
                                ("appid", Node::UInt(1_628_350)),
                                ("display_name", Node::Text("Steam Linux Runtime 3.0")),
                                ("from_oslist", Node::Text("linux")),
                            ]),
                        )]),
                    ),
                    (
                        "app_mappings",
                        Node::Dict(vec![(
                            "570",
                            Node::Dict(vec![
                                ("platform", Node::Text("linux")),
                                ("tool", Node::Text("SteamLinuxRuntime_sniper")),
                            ]),
                        )]),
                    ),
                ]),
            )]),
        )])
    }

    #[test]
    fn reads_wanted_apps_and_tool_definitions() {
        let file = appinfo_fixture(vec![(570, game_app()), (891390, steamplay_app())]);
        let files = MemoryFiles::new().with_binary("/steam/appcache/appinfo.vdf", file);
        let wanted = BTreeSet::from([570, 891390]);
        let info = read(&files, "/steam/appcache/appinfo.vdf", &wanted).unwrap();
        assert_eq!(info.apps[&570].name.as_deref(), Some("Game"));
        assert!(info.apps[&570].launch_oslist.contains("linux"));
        assert!(
            info.apps[&570].depots["10"]
                .oslist
                .iter()
                .any(|os| os == "linux")
        );
        assert_eq!(
            info.tools["steamlinuxruntime_sniper"]
                .display_name
                .as_deref(),
            Some("Steam Linux Runtime 3.0")
        );
        assert_eq!(info.mappings[&570].tool, "steamlinuxruntime_sniper");
    }

    #[test]
    fn rejects_unknown_magic_and_truncation() {
        let files = MemoryFiles::new().with_binary("/appinfo", b"nope".to_vec());
        assert!(matches!(
            read(&files, "/appinfo", &BTreeSet::from([1])),
            Err(AppInfoError::Unsupported | AppInfoError::Malformed)
        ));
        let mut file = appinfo_fixture(vec![(1, game_app())]);
        file.truncate(20);
        let files = MemoryFiles::new().with_binary("/appinfo", file);
        assert!(read(&files, "/appinfo", &BTreeSet::from([1])).is_err());
    }

    #[test]
    fn a_malformed_wanted_entry_marks_the_read_degraded() {
        let mut file = appinfo_fixture(vec![(1, game_app())]);
        // Corrupt the first blob's type byte after the 16-byte header and the entry prefix.
        file[16 + 8 + 60] = 0x7f;
        let files = MemoryFiles::new().with_binary("/appinfo", file);
        let info = read(&files, "/appinfo", &BTreeSet::from([1])).unwrap();
        assert!(info.degraded);
        assert!(!info.apps.contains_key(&1));
    }

    #[test]
    fn rejects_an_overrunning_entry_length_and_a_too_deep_blob() {
        let mut file = appinfo_fixture(vec![(1, game_app())]);
        file[20..24].copy_from_slice(&u32::MAX.to_le_bytes());
        let files = MemoryFiles::new().with_binary("/appinfo", file);
        assert!(matches!(
            read(&files, "/appinfo", &BTreeSet::from([1])),
            Err(AppInfoError::Malformed)
        ));

        fn deep(depth: usize) -> Node {
            if depth == 0 {
                Node::Text("deep")
            } else {
                Node::Dict(vec![("a", deep(depth - 1))])
            }
        }
        let app = Node::Dict(vec![("appinfo", Node::Dict(vec![("common", deep(40))]))]);
        let files = MemoryFiles::new().with_binary("/appinfo", appinfo_fixture(vec![(1, app)]));
        let info = read(&files, "/appinfo", &BTreeSet::from([1])).unwrap();
        assert!(info.degraded);
    }

    /// Acceptance helper: run on a machine with Steam to prove the reader against the real cache.
    #[test]
    #[ignore = "reads the local Steam cache"]
    fn reads_the_reference_steam_cache() {
        let Some(home) = dirs::home_dir() else {
            return;
        };
        let path = home.join(".local/share/Steam/appcache/appinfo.vdf");
        let Some(path) = path.to_str() else {
            return;
        };
        let wanted = BTreeSet::from([570, 1_086_940, 891_390]);
        let info = read(&crate::discovery::StdFiles, path, &wanted).unwrap();
        assert_eq!(info.apps[&570].name.as_deref(), Some("Dota 2"));
        assert!(info.apps[&570].launch_oslist.contains("linux"));
        assert!(
            info.tools["steamlinuxruntime_sniper"]
                .display_name
                .as_deref()
                .is_some_and(|name| name.contains("3.0"))
        );
        assert_eq!(info.apps[&1_086_940].oslist, ["windows", "macos"]);
    }
}
