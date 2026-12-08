//! How a store runs an installed game, as the provider reported it.
//!
//! The values come from documented provider record fields (see
//! `docs/steam-linux-execution.md`). Core never guesses and never reads a store-specific file.

use std::collections::BTreeMap;

use serde::{Deserialize, Serialize};

pub const EXECUTION_FIELD: &str = "execution";
pub const TOOL_FIELD: &str = "execution_tool";
pub const SHORT_FIELD: &str = "execution_short";
pub const NATIVE_BUILD_FIELD: &str = "native_build";
pub const WINDOWS_BUILD_FIELD: &str = "windows_build";

#[derive(Clone, Copy, Debug, PartialEq, Eq, Serialize, Deserialize)]
#[serde(rename_all = "camelCase")]
pub enum ExecutionMode {
    Native,
    Proton,
}

#[derive(Clone, Debug, PartialEq, Eq, Serialize, Deserialize)]
#[serde(rename_all = "camelCase")]
pub struct ExecutionView {
    pub mode: ExecutionMode,
    /// The tool or runtime proper name, such as `Proton 9.0` or `Steam Linux Runtime 3.0`.
    #[serde(default)]
    pub tool: Option<String>,
    /// The short native form, such as `sniper 3.0`.
    #[serde(default)]
    pub short: Option<String>,
    /// `Some(true)` when the store publishes a native Linux build.
    #[serde(default)]
    pub native_build: Option<bool>,
    /// `Some(true)` when the store publishes a Windows build.
    #[serde(default)]
    pub windows_build: Option<bool>,
}

/// Parses the facts a provider attached to one record. An unknown or contradictory payload is
/// ignored rather than half-shown.
pub fn from_fields(fields: &BTreeMap<String, String>) -> Option<ExecutionView> {
    let mode = match fields.get(EXECUTION_FIELD).map(String::as_str) {
        Some("native") => ExecutionMode::Native,
        Some("proton") => ExecutionMode::Proton,
        _ => return None,
    };
    let text = |name: &str| {
        fields
            .get(name)
            .map(|value| value.trim())
            .filter(|value| !value.is_empty())
            .map(str::to_owned)
    };
    let availability = |name: &str| match fields.get(name).map(String::as_str) {
        Some("available") => Some(true),
        Some("unavailable") => Some(false),
        _ => None,
    };
    Some(ExecutionView {
        mode,
        tool: text(TOOL_FIELD),
        short: text(SHORT_FIELD),
        native_build: availability(NATIVE_BUILD_FIELD),
        windows_build: availability(WINDOWS_BUILD_FIELD),
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    fn fields(pairs: &[(&str, &str)]) -> BTreeMap<String, String> {
        pairs
            .iter()
            .map(|(key, value)| ((*key).to_owned(), (*value).to_owned()))
            .collect()
    }

    #[test]
    fn parses_native_and_proton_facts() {
        let native = from_fields(&fields(&[
            ("execution", "native"),
            ("execution_tool", "Steam Linux Runtime 3.0"),
            ("execution_short", "sniper 3.0"),
            ("native_build", "available"),
            ("windows_build", "unavailable"),
        ]))
        .unwrap();
        assert_eq!(native.mode, ExecutionMode::Native);
        assert_eq!(native.tool.as_deref(), Some("Steam Linux Runtime 3.0"));
        assert_eq!(native.short.as_deref(), Some("sniper 3.0"));
        assert_eq!(native.native_build, Some(true));
        assert_eq!(native.windows_build, Some(false));

        let proton = from_fields(&fields(&[
            ("execution", "proton"),
            ("execution_tool", "Proton-GE Latest"),
            ("native_build", "available"),
        ]))
        .unwrap();
        assert_eq!(proton.mode, ExecutionMode::Proton);
        assert_eq!(proton.tool.as_deref(), Some("Proton-GE Latest"));
        assert_eq!(proton.short, None);
        assert_eq!(proton.windows_build, None);
    }

    #[test]
    fn ignores_an_unknown_mode_and_empty_tool() {
        assert_eq!(from_fields(&fields(&[("execution", "wine")])), None);
        let facts = from_fields(&fields(&[
            ("execution", "native"),
            ("execution_tool", "   "),
            ("native_build", "yes"),
        ]))
        .unwrap();
        assert_eq!(facts.tool, None);
        assert_eq!(facts.native_build, None);
    }
}
