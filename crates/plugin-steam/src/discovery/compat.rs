//! Resolve how a Steam game runs from the client's local compatibility state.
//!
//! The precedence and file contract are documented in `docs/steam-linux-execution.md`. Every
//! source is optional except the app cache; an unreadable or unsupported file marks the read
//! degraded so the scan can keep the facts it resolved last time.

use std::collections::{BTreeMap, BTreeSet};

use super::{
    Files, Platform,
    appinfo::{self, AppInfo, AppInfoError, Mapping, STEAMPLAY_APP_ID, Tool},
    keyvalues::{Value, parse_root},
    path::join,
};

/// Bound for the text configuration files this module reads.
pub const MAX_CONFIG: usize = 8 * 1024 * 1024;

pub const EXECUTION: &str = "execution";
pub const EXECUTION_TOOL: &str = "execution_tool";
pub const EXECUTION_SHORT: &str = "execution_short";
pub const NATIVE_BUILD: &str = "native_build";
pub const WINDOWS_BUILD: &str = "windows_build";
pub const FACT_FIELDS: [&str; 5] = [
    EXECUTION,
    EXECUTION_TOOL,
    EXECUTION_SHORT,
    NATIVE_BUILD,
    WINDOWS_BUILD,
];

/// Last successfully resolved facts by Steam app id, kept in memory for the plugin's lifetime.
pub type LastKnown = BTreeMap<String, BTreeMap<String, String>>;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Execution {
    Native,
    Proton,
}

impl Execution {
    pub const fn as_str(self) -> &'static str {
        match self {
            Self::Native => "native",
            Self::Proton => "proton",
        }
    }
}

#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Facts {
    pub execution: Option<Execution>,
    pub tool: Option<String>,
    pub short: Option<String>,
    pub native_build: Option<bool>,
    pub windows_build: Option<bool>,
}

impl Facts {
    /// The record fields; unknown facts are omitted.
    pub fn fields(&self) -> BTreeMap<String, String> {
        let mut fields = BTreeMap::new();
        if let Some(execution) = self.execution {
            fields.insert(EXECUTION.to_owned(), execution.as_str().to_owned());
        }
        if let Some(tool) = &self.tool {
            fields.insert(EXECUTION_TOOL.to_owned(), tool.clone());
        }
        if let Some(short) = &self.short {
            fields.insert(EXECUTION_SHORT.to_owned(), short.clone());
        }
        if let Some(available) = self.native_build {
            fields.insert(
                NATIVE_BUILD.to_owned(),
                if available {
                    "available"
                } else {
                    "unavailable"
                }
                .to_owned(),
            );
        }
        if let Some(available) = self.windows_build {
            fields.insert(
                WINDOWS_BUILD.to_owned(),
                if available {
                    "available"
                } else {
                    "unavailable"
                }
                .to_owned(),
            );
        }
        fields
    }
}

#[derive(Clone, Debug, Default)]
struct CustomTool {
    display_name: Option<String>,
    from_oslist: Vec<String>,
}

#[derive(Clone, Debug, Default)]
pub struct Compat {
    pub appinfo: Option<AppInfo>,
    /// The user's per-app `CompatToolMapping`, and the `0` default.
    mappings: BTreeMap<String, String>,
    default_tool: Option<String>,
    /// `platform_overrides/<appid>.src` for the most recently used account.
    platform_overrides: BTreeMap<String, Option<Platform>>,
    custom_tools: BTreeMap<String, CustomTool>,
    pub degraded: bool,
}

impl Compat {
    /// Reads the local sources under one Steam root for `apps`.
    pub fn read(files: &dyn Files, root: &str, apps: &[String]) -> Self {
        let mut compat = Self::default();
        let wanted: BTreeSet<u32> = apps
            .iter()
            .filter_map(|id| id.trim().parse::<u32>().ok())
            .chain(std::iter::once(STEAMPLAY_APP_ID))
            .collect();
        match appinfo::read(files, &join(root, "appcache/appinfo.vdf"), &wanted) {
            Ok(info) => {
                compat.degraded |= info.degraded;
                compat.appinfo = Some(info);
            }
            Err(AppInfoError::Io) => {
                // A missing cache on a first run is not a transient failure, but there are no
                // facts to keep either; treating it as degraded is harmless.
                compat.degraded = true;
            }
            Err(_) => compat.degraded = true,
        }
        let (mappings, default_tool, degraded) = read_mappings(files, root);
        compat.mappings = mappings;
        compat.default_tool = default_tool;
        compat.degraded |= degraded;
        let (overrides, degraded) = read_platform_overrides(files, root);
        compat.platform_overrides = overrides;
        compat.degraded |= degraded;
        compat.custom_tools = read_custom_tools(files, root);
        compat
    }

    pub fn resolve(
        &self,
        app_id: &str,
        installed_depots: &[String],
        prefix_version: Option<&str>,
    ) -> Facts {
        let app = self.appinfo.as_ref().and_then(|info| {
            app_id
                .trim()
                .parse::<u32>()
                .ok()
                .and_then(|id| info.apps.get(&id))
        });
        let native_build = app.map(|app| supports(app, Platform::Linux));
        let windows_build = app.map(|app| supports(app, Platform::Windows));

        let user_tool = self.mappings.get(app_id).and_then(|name| self.tool(name));
        let tool_platform = user_tool
            .as_ref()
            .and_then(|tool| platform_from_oslist(&tool.from_oslist));
        let override_platform = self.platform_overrides.get(app_id).copied().flatten();
        let mut platform = override_platform
            .or(tool_platform)
            .or_else(|| app.and_then(|app| installed_platform(app, installed_depots)))
            .or_else(|| app.and_then(default_platform));
        if let (Some(override_platform), Some(tool_platform)) = (override_platform, tool_platform)
            && override_platform != tool_platform
        {
            // A stale override that disagrees with the selected tool is a contradiction.
            platform = None;
        }

        let mut tool = if platform.is_some() { user_tool } else { None };
        if tool.is_none()
            && let Some(app) = app
        {
            tool = self.mapping_tool(&app.mappings, platform);
        }
        if tool.is_none()
            && let Some(global) = self
                .appinfo
                .as_ref()
                .and_then(|info| info.mappings.get(&app_id.parse::<u32>().ok()?))
                .map(|mapping| mapping.tool.clone())
        {
            tool = self
                .tool(&global)
                .filter(|tool| oslist_matches(&tool.from_oslist, platform));
        }
        if tool.is_none() {
            tool = match platform {
                Some(Platform::Linux) => self.tool("steamlinuxruntime"),
                Some(Platform::Windows) => self
                    .default_tool
                    .as_deref()
                    .and_then(|name| self.tool(name)),
                None => None,
            };
        }
        if platform.is_none() {
            platform = tool
                .as_ref()
                .and_then(|tool| platform_from_oslist(&tool.from_oslist));
        }

        let execution = platform.map(|platform| match platform {
            Platform::Linux => Execution::Native,
            Platform::Windows => Execution::Proton,
        });
        if tool.is_none()
            && execution == Some(Execution::Proton)
            && let Some(display) = prefix_version.and_then(proton_from_prefix)
        {
            tool = Some(ResolvedTool {
                key: String::new(),
                display: Some(display),
                from_oslist: Vec::new(),
            });
        }
        let short = match (execution, tool.as_ref()) {
            (Some(Execution::Native), Some(tool)) => {
                short_runtime(&tool.key, tool.display.as_deref())
            }
            _ => None,
        };
        Facts {
            execution,
            tool: tool.and_then(|tool| tool.display),
            short,
            native_build,
            windows_build,
        }
    }

    /// Whether appinfo identifies the app as a tool, config or DLC rather than a game.
    pub fn is_non_game(&self, app_id: &str) -> bool {
        self.appinfo
            .as_ref()
            .and_then(|info| {
                app_id
                    .trim()
                    .parse::<u32>()
                    .ok()
                    .and_then(|id| info.apps.get(&id))
            })
            .and_then(|app| app.app_type.as_deref())
            .is_some_and(|app_type| matches!(app_type, "tool" | "config" | "dlc"))
    }

    fn mapping_tool(
        &self,
        mappings: &[Mapping],
        platform: Option<Platform>,
    ) -> Option<ResolvedTool> {
        mappings.iter().find_map(|mapping| {
            let tool = self.tool(&mapping.tool)?;
            (oslist_matches(&tool.from_oslist, platform) || platform.is_none()).then_some(tool)
        })
    }

    fn tool(&self, name: &str) -> Option<ResolvedTool> {
        let key = appinfo::normalize_tool(name);
        if key.is_empty() {
            return None;
        }
        if let Some(custom) = self.custom_tools.get(&key) {
            return Some(ResolvedTool {
                key,
                display: clean(custom.display_name.as_deref().unwrap_or(name)),
                from_oslist: custom.from_oslist.clone(),
            });
        }
        let info = self.appinfo.as_ref()?;
        if let Some(tool) = info.tools.get(&key) {
            return Some(resolved(key, tool));
        }
        info.tools.iter().find_map(|(key, tool)| {
            tool.aliases
                .iter()
                .any(|alias| alias == key)
                .then(|| resolved(key.clone(), tool))
        })
    }
}

#[derive(Clone, Debug)]
struct ResolvedTool {
    key: String,
    display: Option<String>,
    from_oslist: Vec<String>,
}

fn resolved(key: String, tool: &Tool) -> ResolvedTool {
    ResolvedTool {
        display: clean(tool.display_name.as_deref().unwrap_or(&key)),
        key,
        from_oslist: tool.from_oslist.clone(),
    }
}

fn supports(app: &appinfo::App, platform: Platform) -> bool {
    let oslist = match platform {
        Platform::Linux => "linux",
        Platform::Windows => "windows",
    };
    app.oslist.iter().any(|os| os == oslist) || app.launch_oslist.contains(oslist)
}

fn installed_platform(app: &appinfo::App, installed: &[String]) -> Option<Platform> {
    let mut linux = false;
    let mut windows = false;
    for id in installed {
        let Some(depot) = app.depots.get(id) else {
            continue;
        };
        if depot.shared || depot.dlc {
            continue;
        }
        for os in &depot.oslist {
            match os.as_str() {
                "linux" if supports(app, Platform::Linux) => linux = true,
                "windows" if supports(app, Platform::Windows) => windows = true,
                _ => {}
            }
        }
    }
    if linux {
        Some(Platform::Linux)
    } else if windows {
        Some(Platform::Windows)
    } else {
        None
    }
}

fn default_platform(app: &appinfo::App) -> Option<Platform> {
    if supports(app, Platform::Linux) {
        Some(Platform::Linux)
    } else if supports(app, Platform::Windows) {
        Some(Platform::Windows)
    } else {
        None
    }
}

fn platform_from_oslist(oslist: &[String]) -> Option<Platform> {
    if oslist.iter().any(|os| os == "windows") {
        Some(Platform::Windows)
    } else if oslist.iter().any(|os| os == "linux") {
        Some(Platform::Linux)
    } else {
        None
    }
}

fn oslist_matches(oslist: &[String], platform: Option<Platform>) -> bool {
    match platform {
        None => true,
        Some(Platform::Linux) => oslist.is_empty() || oslist.iter().any(|os| os == "linux"),
        Some(Platform::Windows) => oslist.is_empty() || oslist.iter().any(|os| os == "windows"),
    }
}

fn proton_from_prefix(value: &str) -> Option<String> {
    for token in value.split_whitespace() {
        if token.starts_with("experimental") {
            return Some("Proton Experimental".to_owned());
        }
        if let Some(rest) = token.split_once("proton-").map(|(_, rest)| rest) {
            let version = rest.trim_end_matches("-x86_64");
            if version
                .chars()
                .next()
                .is_some_and(|first| first.is_ascii_digit())
            {
                return Some(format!("Proton {version}"));
            }
        }
        // Steam writes a bare `<version>-<build>` in the prefix for the default Proton,
        // for example `11.0-100` or `9.0-203`.
        if token
            .chars()
            .next()
            .is_some_and(|first| first.is_ascii_digit())
            && token.contains('.')
            && token.chars().all(|character| {
                character.is_ascii_alphanumeric() || matches!(character, '.' | '-' | '_')
            })
        {
            return Some(format!("Proton {token}"));
        }
        // A custom build's version file may name it directly (`GE-Proton11-1`).
        if token.contains("Proton") && !token.chars().any(char::is_control) {
            return Some(token.to_owned());
        }
    }
    None
}

fn short_runtime(key: &str, display: Option<&str>) -> Option<String> {
    let codename = match key {
        "steamlinuxruntime" => "scout",
        key if key.contains("soldier") => "soldier",
        key if key.contains("sniper") => "sniper",
        key if key.ends_with("_4") || key.contains("steamrt4") => "steamrt4",
        _ => return None,
    };
    let version = display?.split_whitespace().find(|part| {
        part.chars()
            .next()
            .is_some_and(|first| first.is_ascii_digit())
            && part.contains('.')
    })?;
    Some(format!("{codename} {version}"))
}

fn clean(value: &str) -> Option<String> {
    let value: String = value
        .trim()
        .chars()
        .filter(|character| !character.is_control())
        .take(120)
        .collect();
    (!value.is_empty()).then_some(value)
}

fn read_mappings(
    files: &dyn Files,
    root: &str,
) -> (BTreeMap<String, String>, Option<String>, bool) {
    let path = join(&join(root, "config"), "config.vdf");
    let text = match files.read_to_string_bounded(&path, MAX_CONFIG) {
        Ok(text) => text,
        Err(error) if error.kind() == std::io::ErrorKind::NotFound => {
            return (BTreeMap::new(), None, false);
        }
        Err(_) => return (BTreeMap::new(), None, true),
    };
    let Ok(config) = parse_root(&text, "InstallConfigStore") else {
        return (BTreeMap::new(), None, true);
    };
    let Some(mapping) = config
        .get("Software")
        .and_then(|value| value.get("Valve"))
        .and_then(|value| value.get("Steam"))
        .and_then(|value| value.get("CompatToolMapping"))
    else {
        return (BTreeMap::new(), None, false);
    };
    let mut mappings = BTreeMap::new();
    let mut default_tool = None;
    for (id, value) in mapping.entries() {
        let Some(name) = value.text("name").and_then(clean) else {
            continue;
        };
        if id == "0" {
            default_tool = Some(name);
        } else if id.bytes().all(|byte| byte.is_ascii_digit()) {
            mappings.insert(id.clone(), name);
        }
    }
    (mappings, default_tool, false)
}

fn read_platform_overrides(
    files: &dyn Files,
    root: &str,
) -> (BTreeMap<String, Option<Platform>>, bool) {
    let Some(account) = recent_account(files, root) else {
        return (BTreeMap::new(), false);
    };
    let userdata = join(root, "userdata");
    let path = join(&join(&join(&userdata, &account), "config"), "compat.vdf");
    let text = match files.read_to_string_bounded(&path, MAX_CONFIG) {
        Ok(text) => text,
        Err(error) if error.kind() == std::io::ErrorKind::NotFound => {
            return (BTreeMap::new(), false);
        }
        Err(_) => return (BTreeMap::new(), true),
    };
    let Ok(overrides) = parse_root(&text, "platform_overrides") else {
        return (BTreeMap::new(), true);
    };
    let mut values = BTreeMap::new();
    for (id, value) in overrides.entries() {
        if id.is_empty() || !id.bytes().all(|byte| byte.is_ascii_digit()) {
            continue;
        }
        // `src` is the installed build platform; `dest` is the host this build runs on.
        let platform = match value.text("src").map(str::trim) {
            Some("windows") => Some(Platform::Windows),
            Some("linux") => Some(Platform::Linux),
            _ => None,
        };
        values.insert(id.clone(), platform);
    }
    (values, false)
}

fn recent_account(files: &dyn Files, root: &str) -> Option<String> {
    let userdata = join(root, "userdata");
    let mut accounts = files.read_dir(&userdata).ok()?;
    accounts.sort();
    let mut best: Option<(i64, String)> = None;
    let mut fallback: Option<String> = None;
    for account in accounts {
        if account.is_empty() || !account.bytes().all(|byte| byte.is_ascii_digit()) {
            continue;
        }
        if fallback.is_none() {
            fallback = Some(account.clone());
        }
        let directory = join(&join(&userdata, &account), "config");
        let Ok(text) =
            files.read_to_string_bounded(&join(&directory, "localconfig.vdf"), MAX_CONFIG)
        else {
            continue;
        };
        let Ok(config) = parse_root(&text, "UserLocalConfigStore") else {
            continue;
        };
        let Some(apps) = config
            .get("Software")
            .and_then(|value| value.get("Valve"))
            .and_then(|value| value.get("Steam"))
            .and_then(|value| value.get("apps"))
        else {
            continue;
        };
        let latest = apps
            .entries()
            .iter()
            .filter_map(|(_, app)| app.text("LastPlayed"))
            .filter_map(|value| value.trim().parse::<i64>().ok())
            .filter(|value| *value > 0)
            .max();
        if let Some(latest) = latest
            && best.as_ref().is_none_or(|(current, _)| latest > *current)
        {
            best = Some((latest, account));
        }
    }
    best.map(|(_, account)| account).or(fallback)
}

fn read_custom_tools(files: &dyn Files, root: &str) -> BTreeMap<String, CustomTool> {
    let directory = join(root, "compatibilitytools.d");
    let Ok(entries) = files.read_dir(&directory) else {
        return BTreeMap::new();
    };
    let mut tools = BTreeMap::new();
    for entry in entries {
        let candidate = join(&directory, &entry);
        let file = if files.is_dir(&candidate) {
            join(&candidate, "compatibilitytool.vdf")
        } else if entry.eq_ignore_ascii_case("compatibilitytool.vdf") {
            candidate
        } else {
            continue;
        };
        let Ok(text) = files.read_to_string_bounded(&file, MAX_CONFIG) else {
            continue;
        };
        let Ok(manifest) = parse_root(&text, "compatibilitytools") else {
            tracing::warn!("ignored a malformed Steam compatibility tool manifest");
            continue;
        };
        let Some(compat_tools) = manifest.get("compat_tools") else {
            continue;
        };
        for (id, value) in compat_tools.entries() {
            let Some(block) = matches!(value, Value::Block(_)).then_some(value) else {
                continue;
            };
            tools.insert(
                appinfo::normalize_tool(id),
                CustomTool {
                    display_name: block.text("display_name").and_then(clean),
                    from_oslist: block
                        .text("from_oslist")
                        .map(|list| {
                            list.split(',')
                                .map(|part| part.trim().to_ascii_lowercase())
                                .filter(|part| !part.is_empty())
                                .collect()
                        })
                        .unwrap_or_default(),
                },
            );
        }
    }
    tools
}

/// Removes every fact key from a field map; used before writing freshly resolved facts.
pub fn clear_fact_fields(fields: &mut BTreeMap<String, String>) {
    for key in FACT_FIELDS {
        fields.remove(key);
    }
}

/// Keeps the last facts for an app when the scan is degraded, or replaces them with the fresh
/// resolution. The returned map is also what the next cache should hold.
pub fn effective_facts(
    cache: &LastKnown,
    app_id: &str,
    resolved: BTreeMap<String, String>,
    degraded: bool,
) -> BTreeMap<String, String> {
    if degraded {
        cache.get(app_id).cloned().unwrap_or(resolved)
    } else {
        resolved
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::discovery::appinfo::{App, Depot, Tool};

    fn tool(display: &str, from: &[&str]) -> Tool {
        Tool {
            display_name: Some(display.to_owned()),
            from_oslist: from.iter().map(|os| (*os).to_owned()).collect(),
            ..Tool::default()
        }
    }

    fn app(oslist: &[&str], launch: &[&str], depots: &[(&str, &[&str], bool, bool)]) -> App {
        App {
            oslist: oslist.iter().map(|os| (*os).to_owned()).collect(),
            launch_oslist: launch.iter().map(|os| (*os).to_owned()).collect(),
            depots: depots
                .iter()
                .map(|(id, os, dlc, shared)| {
                    (
                        (*id).to_owned(),
                        Depot {
                            oslist: os.iter().map(|os| (*os).to_owned()).collect(),
                            dlc: *dlc,
                            shared: *shared,
                        },
                    )
                })
                .collect(),
            ..App::default()
        }
    }

    fn info(
        apps: Vec<(u32, App)>,
        tools: Vec<(&str, Tool)>,
        mappings: Vec<(u32, &str)>,
    ) -> AppInfo {
        AppInfo {
            apps: apps.into_iter().collect(),
            tools: tools
                .into_iter()
                .map(|(id, tool)| (id.to_owned(), tool))
                .collect(),
            mappings: mappings
                .into_iter()
                .map(|(id, tool)| {
                    (
                        id,
                        Mapping {
                            platform: None,
                            tool: tool.to_owned(),
                        },
                    )
                })
                .collect(),
            degraded: false,
        }
    }

    fn compat(info: AppInfo) -> Compat {
        Compat {
            appinfo: Some(info),
            ..Compat::default()
        }
    }

    #[test]
    fn native_game_reports_its_runtime_and_short_form() {
        let info = info(
            vec![(
                570,
                app(
                    &["windows", "linux"],
                    &["linux"],
                    &[("10", &["linux"], false, false)],
                ),
            )],
            vec![
                (
                    "steamlinuxruntime",
                    tool("Steam Linux Runtime 1.0", &["linux"]),
                ),
                (
                    "steamlinuxruntime_sniper",
                    tool("Steam Linux Runtime 3.0", &["linux"]),
                ),
            ],
            vec![],
        );
        let mut compat = compat(info);
        compat
            .mappings
            .insert("570".into(), "SteamLinuxRuntime_sniper".into());
        let facts = compat.resolve("570", &["10".into()], None);
        assert_eq!(facts.execution, Some(Execution::Native));
        assert_eq!(facts.tool.as_deref(), Some("Steam Linux Runtime 3.0"));
        assert_eq!(facts.short.as_deref(), Some("sniper 3.0"));
        assert_eq!(facts.native_build, Some(true));
        assert_eq!(facts.windows_build, Some(true));
    }

    #[test]
    fn a_custom_proton_tool_wins_over_a_native_mapping_and_reports_native_available() {
        let info = info(
            vec![(
                1086940,
                app(
                    &["windows", "macos"],
                    &["linux"],
                    &[
                        ("10", &["linux"], false, false),
                        ("11", &["windows"], false, false),
                    ],
                ),
            )],
            vec![(
                "steamlinuxruntime_sniper",
                tool("Steam Linux Runtime 3.0", &["linux"]),
            )],
            vec![],
        );
        let mut compat = compat(info);
        compat
            .mappings
            .insert("1086940".into(), "Proton-GE Latest".into());
        compat.custom_tools.insert(
            "proton-ge latest".into(),
            CustomTool {
                display_name: Some("Proton-GE Latest".into()),
                from_oslist: vec!["windows".into()],
            },
        );
        let facts = compat.resolve("1086940", &["10".into(), "11".into()], None);
        assert_eq!(facts.execution, Some(Execution::Proton));
        assert_eq!(facts.tool.as_deref(), Some("Proton-GE Latest"));
        assert_eq!(facts.native_build, Some(true));
        assert_eq!(facts.windows_build, Some(true));
    }

    #[test]
    fn a_forced_platform_wins_and_shared_depots_are_ignored() {
        let info = info(
            vec![(
                570,
                app(
                    &["windows", "linux"],
                    &["linux"],
                    &[
                        ("99", &["windows"], false, true),
                        ("10", &["linux"], false, false),
                    ],
                ),
            )],
            vec![(
                "steamlinuxruntime",
                tool("Steam Linux Runtime 1.0", &["linux"]),
            )],
            vec![],
        );
        let mut compat = compat(info);
        compat
            .platform_overrides
            .insert("570".into(), Some(Platform::Windows));
        let facts = compat.resolve("570", &["99".into()], None);
        assert_eq!(facts.execution, Some(Execution::Proton));
        // No Proton tool is known, so the mode is reported without an invented version.
        assert_eq!(facts.tool, None);
    }

    #[test]
    fn a_linux_build_defaults_to_the_scout_runtime() {
        let info = info(
            vec![(1, app(&["linux"], &["linux"], &[]))],
            vec![(
                "steamlinuxruntime",
                tool("Steam Linux Runtime 1.0", &["linux"]),
            )],
            vec![],
        );
        let compat = compat(info);
        let facts = compat.resolve("1", &[], None);
        assert_eq!(facts.execution, Some(Execution::Native));
        assert_eq!(facts.tool.as_deref(), Some("Steam Linux Runtime 1.0"));
        assert_eq!(facts.short.as_deref(), Some("scout 1.0"));
    }

    #[test]
    fn missing_appinfo_reports_no_execution() {
        let pid = compat(AppInfo::default());
        let facts = pid.resolve("1", &[], None);
        assert_eq!(facts.execution, None);
        assert_eq!(facts.native_build, None);
    }

    #[test]
    fn the_documented_field_names_match_the_constants() {
        let document = include_str!("../../../../docs/steam-linux-execution.md");
        for field in FACT_FIELDS {
            assert!(document.contains(field), "missing {field} in the contract");
        }
    }

    #[test]
    fn a_linux_server_depot_does_not_make_a_windows_game_native() {
        let info = info(
            vec![(
                3678970,
                app(
                    &["windows"],
                    &["windows"],
                    &[
                        ("1", &["windows"], false, false),
                        ("2", &["linux"], false, false),
                    ],
                ),
            )],
            vec![],
            vec![],
        );
        let compat = compat(info);
        let facts = compat.resolve("3678970", &["1".into()], None);
        assert_eq!(facts.execution, Some(Execution::Proton));
        assert_eq!(facts.native_build, Some(false));
        assert_eq!(facts.windows_build, Some(true));
    }

    #[test]
    fn a_prefix_version_names_an_otherwise_unknown_proton_tool() {
        let info = info(
            vec![(
                1,
                app(
                    &["windows"],
                    &["windows"],
                    &[("10", &["windows"], false, false)],
                ),
            )],
            vec![],
            vec![],
        );
        let compat = compat(info);
        let facts = compat.resolve("1", &["10".into()], Some("1795447021 proton-11.0-3-x86_64"));
        assert_eq!(facts.execution, Some(Execution::Proton));
        assert_eq!(facts.tool.as_deref(), Some("Proton 11.0-3"));

        let bare = compat.resolve("1", &["10".into()], Some("11.0-100"));
        assert_eq!(bare.tool.as_deref(), Some("Proton 11.0-100"));
        let old = compat.resolve("1", &["10".into()], Some("9.0-203"));
        assert_eq!(old.tool.as_deref(), Some("Proton 9.0-203"));
    }

    #[test]
    fn a_degraded_scan_keeps_the_last_facts_and_a_readable_scan_replaces_them() {
        let old = BTreeMap::from([(EXECUTION.to_owned(), "native".to_owned())]);
        let cache = LastKnown::from([("570".to_owned(), old.clone())]);
        assert_eq!(effective_facts(&cache, "570", BTreeMap::new(), true), old);
        assert_eq!(
            effective_facts(&cache, "571", BTreeMap::new(), true),
            BTreeMap::new()
        );
        let fresh = BTreeMap::from([(EXECUTION.to_owned(), "proton".to_owned())]);
        assert_eq!(effective_facts(&cache, "570", fresh.clone(), false), fresh);
        assert!(effective_facts(&cache, "570", BTreeMap::new(), false).is_empty());
    }

    #[test]
    fn the_most_recently_used_account_supplies_the_platform_override() {
        let files = crate::discovery::memory::MemoryFiles::new()
            .with_file(
                "/steam/userdata/1/config/localconfig.vdf",
                r#""UserLocalConfigStore" { "Software" { "Valve" { "Steam" { "apps" {
                    "570" { "LastPlayed" "100" "Playtime" "1" }
                } } } } }"#,
            )
            .with_file(
                "/steam/userdata/1/config/compat.vdf",
                r#""platform_overrides" { "570" { "dest" "linux" "src" "linux" } }"#,
            )
            .with_file(
                "/steam/userdata/2/config/localconfig.vdf",
                r#""UserLocalConfigStore" { "Software" { "Valve" { "Steam" { "apps" {
                    "570" { "LastPlayed" "200" "Playtime" "1" }
                } } } } }"#,
            )
            .with_file(
                "/steam/userdata/2/config/compat.vdf",
                r#""platform_overrides" { "570" { "dest" "linux" "src" "windows" } }"#,
            );
        let (overrides, degraded) = read_platform_overrides(&files, "/steam");
        assert!(!degraded);
        assert_eq!(overrides["570"], Some(Platform::Windows));
    }

    #[test]
    fn config_and_overrides_parse_case_insensitively() {
        let files = crate::discovery::memory::MemoryFiles::new()
            .with_file(
                "/steam/config/config.vdf",
                r#""InstallConfigStore" { "Software" { "Valve" { "Steam" {
                    "CompatToolMapping" {
                        "0" { "name" "proton_experimental" }
                        "570" { "name" "SteamLinuxRuntime_sniper" }
                    }
                } } } }"#,
            )
            .with_dir("/steam/userdata/1/config")
            .with_file(
                "/steam/userdata/1/config/localconfig.vdf",
                r#""UserLocalConfigStore" { "Software" { "Valve" { "Steam" { "apps" {
                    "570" { "LastPlayed" "100" "Playtime" "1" }
                } } } } }"#,
            )
            .with_file(
                "/steam/userdata/1/config/compat.vdf",
                r#""platform_overrides" { "570" { "dest" "linux" "src" "windows" } }"#,
            )
            .with_file(
                "/steam/compatibilitytools.d/Proton-GE Latest/compatibilitytool.vdf",
                r#""compatibilitytools" { "compat_tools" { "Proton-GE Latest" {
                    "display_name" "Proton-GE Latest" "from_oslist" "windows"
                } } }"#,
            );
        let (mappings, default, degraded) = read_mappings(&files, "/steam");
        assert!(!degraded);
        assert_eq!(default.as_deref(), Some("proton_experimental"));
        assert_eq!(mappings["570"], "SteamLinuxRuntime_sniper");
        let (overrides, degraded) = read_platform_overrides(&files, "/steam");
        assert!(!degraded);
        assert_eq!(overrides["570"], Some(Platform::Windows));
        let tools = read_custom_tools(&files, "/steam");
        assert_eq!(
            tools["proton-ge latest"].display_name.as_deref(),
            Some("Proton-GE Latest")
        );
    }
}
