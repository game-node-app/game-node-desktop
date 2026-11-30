//! One-time fallback releases for Linux (design D15).
//!
//! The catalog marks one release per entry as verified. A project can publish a newer release
//! before the catalog approves it, and a verified release can be a Windows-only hotfix. The app
//! does not query GitHub at runtime: `ports/fallback-releases.toml` is generated once, reviewed
//! and embedded at build time. It is consulted only when the verified release has no usable
//! Linux asset, and the user still has to accept the unverified release in the setup. When the
//! catalog verifies a release with a Linux asset, the catalog wins and the fallback is ignored.

use std::collections::BTreeMap;

use serde::Deserialize;

use crate::ports::catalog::{PortAsset, PortRelease};

/// The generated fallback table, embedded so a data change needs a rebuild (like the overlay).
pub const BUNDLED: &str = include_str!("../../../../ports/fallback-releases.toml");

/// The whole document: one fallback per catalog entry, keyed by the upstream `qcat_...` id.
#[derive(Clone, Debug, Default, Deserialize)]
#[serde(default)]
pub struct FallbackReleases {
    #[serde(rename = "entry")]
    pub entry: BTreeMap<String, FallbackEntry>,
}

/// The newest stable release the project published with a Linux build at scrape time.
#[derive(Clone, Debug, Default, Deserialize)]
#[serde(default, rename_all = "camelCase")]
pub struct FallbackEntry {
    pub version: String,
    /// Unix milliseconds.
    pub released_at: i64,
    /// Where the data came from, for the reviewer reading the file.
    pub repository: Option<String>,
    pub assets: Vec<FallbackAsset>,
}

#[derive(Clone, Debug, Default, Deserialize)]
#[serde(default, rename_all = "camelCase")]
pub struct FallbackAsset {
    pub filename: String,
    pub url: String,
    pub size: u64,
    /// Lowercase or uppercase hex; stored without the `sha256:` prefix.
    pub sha256: Option<String>,
    pub format: Option<String>,
    pub architecture: Option<String>,
}

impl FallbackReleases {
    /// Parses the document. A malformed bundled file is a build/test failure, never a runtime
    /// surprise.
    pub fn parse(document: &str) -> Result<Self, toml::de::Error> {
        toml::from_str(document)
    }

    /// The fallback release for one catalog entry, if it has an asset with a checksum. A fallback
    /// without a checksum is refused here, so the planner never silently accepts an unverifiable
    /// download.
    pub fn release(&self, catalog_id: &str) -> Option<PortRelease> {
        let entry = self.entry.get(catalog_id)?;
        let assets: Vec<PortAsset> = entry
            .assets
            .iter()
            .filter_map(|asset| {
                let sha256 = asset.sha256.as_deref().map(str::trim).filter(|sha256| {
                    sha256.len() == 64 && sha256.chars().all(|c| c.is_ascii_hexdigit())
                })?;
                Some(PortAsset {
                    id: asset.filename.clone(),
                    filename: asset.filename.clone(),
                    url: asset.url.clone(),
                    os: Some("linux".into()),
                    architecture: asset.architecture.clone(),
                    format: asset.format.clone(),
                    size: asset.size,
                    checksum: Some(format!("sha256:{}", sha256.to_ascii_lowercase())),
                    ..PortAsset::default()
                })
            })
            .collect();
        (!assets.is_empty()).then(|| PortRelease {
            release_id: format!("fallback:{}", entry.version),
            version: entry.version.clone(),
            released_at: entry.released_at,
            notes: None,
            prerelease: false,
            assets,
        })
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    const DOC: &str = r#"
[entry."qcat_astro"]
version = "v1.2.33"
releasedAt = 1795920933000
repository = "imnotsharingmyname/pcportastrobot"
assets = [
  { filename = "AstroBot-Linux-x64.tar.gz", url = "https://github.com/owner/repo/releases/download/v1.2.33/AstroBot-Linux-x64.tar.gz", size = 147707346, sha256 = "204068b6c83154b899efd00fe1995842e75f0c91111213fef545df7d42c7fa11", format = "tar.gz", architecture = "x86_64" },
  { filename = "no-checksum.tar.gz", url = "https://github.com/owner/repo/releases/download/v1.2.33/no-checksum.tar.gz", size = 1 },
]
"#;

    #[test]
    fn a_fallback_builds_a_linux_release_from_its_asset() {
        let fallbacks = FallbackReleases::parse(DOC).expect("valid");
        let release = fallbacks.release("qcat_astro").expect("fallback");
        assert_eq!(release.version, "v1.2.33");
        assert_eq!(release.released_at, 1_795_920_933_000);
        assert_eq!(
            release.assets.len(),
            1,
            "the asset without a checksum is dropped"
        );
        let asset = &release.assets[0];
        assert_eq!(asset.os.as_deref(), Some("linux"));
        assert_eq!(asset.architecture.as_deref(), Some("x86_64"));
        assert_eq!(asset.format.as_deref(), Some("tar.gz"));
        assert_eq!(
            asset.checksum.as_deref(),
            Some("sha256:204068b6c83154b899efd00fe1995842e75f0c91111213fef545df7d42c7fa11")
        );
    }

    #[test]
    fn an_unknown_entry_or_a_bad_checksum_yields_no_release() {
        let fallbacks = FallbackReleases::parse(DOC).expect("valid");
        assert!(fallbacks.release("qcat_missing").is_none());

        let bad = FallbackReleases::parse(
            r#"
[entry."qcat_bad"]
version = "v1"
assets = [{ filename = "a.tar.gz", url = "https://github.com/a/b", sha256 = "not-hex" }]
"#,
        )
        .expect("valid toml");
        assert!(bad.release("qcat_bad").is_none());
    }

    #[test]
    fn the_bundled_fallbacks_are_valid_and_name_a_linux_build() {
        let fallbacks = FallbackReleases::parse(BUNDLED).expect("the bundled fallbacks parse");
        let astro = fallbacks
            .release("qcat_fee39b0e-f110-472d-a917-719a4bc21f2d")
            .expect("the Astro Bot fallback is bundled");
        assert_eq!(astro.version, "v1.2.33");
        assert!(
            astro
                .assets
                .iter()
                .any(|asset| asset.filename.to_ascii_lowercase().contains("linux"))
        );
    }
}
