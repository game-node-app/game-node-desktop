//! Plugin-owned installed discovery and counters, independent of Core/OS ports.

use serde::Deserialize;
use std::{
    collections::{BTreeMap, BTreeSet},
    io,
    path::Path,
};
pub mod appinfo;
pub mod compat;
pub mod counter;
mod keyvalues;
#[cfg(test)]
mod memory;
mod path;
mod registry;
mod scanner;
#[cfg(test)]
mod tests;

pub trait ReadSeek: io::Read + io::Seek {}
impl<T: io::Read + io::Seek> ReadSeek for T {}

pub trait Files: Send + Sync {
    fn canonicalize(&self, path: &str) -> io::Result<String>;
    fn read_dir(&self, path: &str) -> io::Result<Vec<String>>;
    fn read_to_string(&self, path: &str) -> io::Result<String>;
    fn read_to_string_bounded(&self, path: &str, max: usize) -> io::Result<String>;
    fn open(&self, path: &str) -> io::Result<Box<dyn ReadSeek>>;
    fn is_dir(&self, path: &str) -> bool;
}

pub trait RootResolver {
    fn expand_home(&self, path: &str) -> Option<String>;
    fn registry_string(&self, key: &str, value: &str) -> Option<String>;
}

#[derive(Clone, Copy, Debug, PartialEq, Eq, Deserialize)]
#[serde(rename_all = "lowercase")]
pub enum Platform {
    Windows,
    Linux,
}

#[derive(Clone, Deserialize)]
pub struct Action {
    pub uri: String,
}

#[derive(Clone, Default, Deserialize)]
struct Root {
    path: Option<String>,
    registry: Option<String>,
    value: Option<String>,
}
#[derive(Clone, Default, Deserialize)]
struct Roots {
    #[serde(default)]
    windows: Vec<Root>,
    #[serde(default)]
    linux: Vec<Root>,
}

/// Only provider-owned configuration crosses into this implementation. The host
/// validates the complete manifest before sending it through provider context.
#[derive(Clone, Deserialize)]
pub struct Manifest {
    pub id: String,
    #[serde(default)]
    roots: Roots,
    #[serde(default)]
    pub exclude_ids: Vec<String>,
    pub launch: Option<Action>,
    pub install: Option<Action>,
}

#[derive(Default)]
struct RawRecord {
    id: Option<String>,
    name: Option<String>,
    install_dir: Option<String>,
    fields: BTreeMap<String, String>,
    steam_root: Option<String>,
    library: Option<String>,
    installed_depots: Vec<String>,
}

pub struct ScanInput<'a> {
    pub files: &'a dyn Files,
    pub roots: &'a [String],
}

#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Installed {
    pub id: String,
    pub name: Option<String>,
    pub install_dir: String,
    pub fields: BTreeMap<String, String>,
}

/// One successful discovery scan: the installed games plus where the scan looked.
#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Scan {
    pub records: Vec<Installed>,
    /// The Steam root the scan started from, already canonicalized. Absent when Steam is not
    /// installed.
    pub install_root: Option<String>,
    /// How many library folders the scan used, including the root's own. Absent when Steam is
    /// not installed.
    pub library_folders: Option<u32>,
}

impl Manifest {
    pub fn resolve_roots(&self, platform: Platform, resolver: &dyn RootResolver) -> Vec<String> {
        let roots = match platform {
            Platform::Windows => &self.roots.windows,
            Platform::Linux => &self.roots.linux,
        };
        roots
            .iter()
            .filter_map(|root| match (&root.path, &root.registry, &root.value) {
                (Some(path), None, None) => resolver.expand_home(path),
                (None, Some(key), Some(value)) => {
                    resolver.registry_string(key.strip_prefix("HKCU\\").unwrap_or(key), value)
                }
                _ => None,
            })
            .filter(|path| !path.trim().is_empty())
            .collect()
    }

    pub fn scan(
        &self,
        platform: Platform,
        files: &dyn Files,
        resolver: &dyn RootResolver,
    ) -> Result<Vec<Installed>, String> {
        Ok(self.scan_with_location(platform, files, resolver)?.records)
    }

    /// Scans like [`Manifest::scan`] and also reports where the scan looked.
    pub fn scan_with_location(
        &self,
        platform: Platform,
        files: &dyn Files,
        resolver: &dyn RootResolver,
    ) -> Result<Scan, String> {
        let mut cache = crate::discovery::compat::LastKnown::default();
        self.scan_with_location_and_cache(platform, files, resolver, &mut cache)
    }

    /// Scans and reuses the last facts for games whose required local sources could not be read.
    pub fn scan_with_location_and_cache(
        &self,
        platform: Platform,
        files: &dyn Files,
        resolver: &dyn RootResolver,
        cache: &mut crate::discovery::compat::LastKnown,
    ) -> Result<Scan, String> {
        let roots = self.resolve_roots(platform, resolver);
        let scanned = scanner::scan(&ScanInput {
            files,
            roots: &roots,
        })?;

        let mut by_root: BTreeMap<String, Vec<String>> = BTreeMap::new();
        for record in &scanned.records {
            if let (Some(root), Some(id)) = (&record.steam_root, &record.id) {
                by_root.entry(root.clone()).or_default().push(id.clone());
            }
        }
        let compat: BTreeMap<String, crate::discovery::compat::Compat> = by_root
            .into_iter()
            .map(|(root, apps)| {
                (
                    root.clone(),
                    crate::discovery::compat::Compat::read(files, &root, &apps),
                )
            })
            .collect();

        let mut next_cache = crate::discovery::compat::LastKnown::new();
        let mut seen = BTreeSet::new();
        let records = scanned
            .records
            .into_iter()
            .filter_map(|record| {
                let id = record.id?.trim().to_owned();
                let install_dir = record.install_dir?.trim().to_owned();
                if id.is_empty()
                    || id.chars().any(char::is_control)
                    || install_dir.is_empty()
                    || self.exclude_ids.contains(&id)
                    || !seen.insert(id.clone())
                {
                    return None;
                }
                if platform == Platform::Linux
                    && let Some(source) =
                        record.steam_root.as_ref().and_then(|root| compat.get(root))
                    && source.is_non_game(&id)
                {
                    return None;
                }
                let mut fields = record.fields;
                if platform == Platform::Linux {
                    let source = record.steam_root.as_ref().and_then(|root| compat.get(root));
                    let facts = source
                        .map(|source| {
                            let version = record.library.as_ref().and_then(|library| {
                                files
                                    .read_to_string_bounded(
                                        &path::join(
                                            &path::join(
                                                &path::join(library, "steamapps"),
                                                "compatdata",
                                            ),
                                            &format!("{id}/version"),
                                        ),
                                        256,
                                    )
                                    .ok()
                            });
                            source.resolve(&id, &record.installed_depots, version.as_deref())
                        })
                        .unwrap_or_default();
                    let resolved = facts.fields();
                    let degraded = source.is_some_and(|source| source.degraded);
                    crate::discovery::compat::clear_fact_fields(&mut fields);
                    let effective =
                        crate::discovery::compat::effective_facts(cache, &id, resolved, degraded);
                    fields.extend(effective.clone());
                    if !effective.is_empty() {
                        next_cache.insert(id.clone(), effective);
                    }
                }
                Some(Installed {
                    id,
                    install_dir,
                    name: record
                        .name
                        .map(|name| name.trim().to_owned())
                        .filter(|name| !name.is_empty()),
                    fields,
                })
            })
            .collect();
        if platform == Platform::Linux {
            *cache = next_cache;
        }
        Ok(Scan {
            records,
            install_root: scanned.install_root,
            library_folders: scanned.library_folders,
        })
    }
}

pub struct SystemRoots;
impl RootResolver for SystemRoots {
    fn expand_home(&self, path: &str) -> Option<String> {
        match path.strip_prefix('~') {
            None => Some(path.to_owned()),
            Some(rest) if rest.is_empty() || rest.starts_with(['/', '\\']) => dirs::home_dir()
                .and_then(|home| home.into_os_string().into_string().ok())
                .map(|home| format!("{}{}", home.trim_end_matches(['/', '\\']), rest)),
            _ => None,
        }
    }
    fn registry_string(&self, key: &str, value: &str) -> Option<String> {
        registry::platform::read_current_user_string(key, value)
    }
}

pub struct StdFiles;
impl Files for StdFiles {
    fn canonicalize(&self, path: &str) -> io::Result<String> {
        std::fs::canonicalize(path)?
            .into_os_string()
            .into_string()
            .map(|path| self::path::normalize(&path))
            .map_err(|_| io::Error::new(io::ErrorKind::InvalidData, "non-text path"))
    }
    fn read_dir(&self, path: &str) -> io::Result<Vec<String>> {
        let mut names = vec![];
        for entry in std::fs::read_dir(path)? {
            if let Ok(name) = entry?.file_name().into_string() {
                names.push(name);
            }
        }
        Ok(names)
    }
    fn read_to_string(&self, path: &str) -> io::Result<String> {
        std::fs::read_to_string(path)
    }
    fn read_to_string_bounded(&self, path: &str, max: usize) -> io::Result<String> {
        let metadata = std::fs::metadata(path)?;
        if metadata.len() > max as u64 {
            return Err(io::Error::new(
                io::ErrorKind::InvalidData,
                "file is larger than the allowed bound",
            ));
        }
        std::fs::read_to_string(path)
    }
    fn open(&self, path: &str) -> io::Result<Box<dyn ReadSeek>> {
        Ok(Box::new(std::fs::File::open(path)?))
    }
    fn is_dir(&self, path: &str) -> bool {
        Path::new(path).is_dir()
    }
}
