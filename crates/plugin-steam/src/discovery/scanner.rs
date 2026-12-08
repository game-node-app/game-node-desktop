//! Plugin-owned Steam library manifest scanner.

use std::collections::BTreeSet;

use super::keyvalues::{Value, parse_root};
use super::{Files, RawRecord, ScanInput};

use super::path;

// Preserve the baseline scanner's single-component rule on the native OS.
fn is_install_name(name: &str) -> bool {
    !name.is_empty()
        && name != "."
        && name != ".."
        && !name.contains('/')
        && !name.contains('\\')
        && std::path::Path::new(name).components().count() == 1
}

fn listed_libraries(files: &dyn Files, root: &str) -> Vec<String> {
    let candidates = [
        path::join(&path::join(root, "steamapps"), "libraryfolders.vdf"),
        path::join(&path::join(root, "config"), "libraryfolders.vdf"),
    ];
    let Some((file, text)) = candidates
        .iter()
        .find_map(|file| files.read_to_string(file).ok().map(|text| (file, text)))
    else {
        return Vec::new();
    };
    let folders = match parse_root(&text, "libraryfolders") {
        Ok(folders) => folders,
        Err(error) => {
            tracing::warn!(%error, file, "ignored a malformed libraryfolders file");
            return Vec::new();
        }
    };
    let mut paths = Vec::new();
    for (key, value) in folders.entries() {
        if key.is_empty() || !key.bytes().all(|b| b.is_ascii_digit()) {
            continue;
        }
        let path = match value {
            Value::Block(_) => value.text("path"),
            Value::Text(text) => Some(text.as_str()),
        };
        if let Some(path) = path.filter(|path| !path.trim().is_empty()) {
            paths.push(path.to_owned());
        }
    }
    paths
}

fn read_game(files: &dyn Files, root: &str, library: &str, file_name: &str) -> Option<RawRecord> {
    let steamapps = path::join(library, "steamapps");
    let file = path::join(&steamapps, file_name);
    let text = match files.read_to_string(&file) {
        Ok(text) => text,
        Err(error) => {
            tracing::warn!(%error, file, "could not read a Steam app manifest");
            return None;
        }
    };
    let state = match parse_root(&text, "AppState") {
        Ok(state) => state,
        Err(error) => {
            tracing::warn!(%error, file, "ignored a malformed Steam app manifest");
            return None;
        }
    };
    let id = state.text("appid")?.trim();
    if id.is_empty() || id.len() > 20 || !id.bytes().all(|b| b.is_ascii_digit()) {
        tracing::warn!(file, "ignored a Steam manifest without a numeric app id");
        return None;
    }
    let install_name = state.text("installdir")?.trim();
    if !is_install_name(install_name) {
        tracing::warn!(
            file,
            "ignored a Steam manifest with an unusable install folder"
        );
        return None;
    }
    let install_dir = path::join(&path::join(&steamapps, "common"), install_name);
    if !files.is_dir(&install_dir) {
        return None;
    }
    let mut record = RawRecord {
        id: Some(id.to_owned()),
        name: state.text("name").map(str::to_owned),
        install_dir: Some(install_dir),
        steam_root: Some(root.to_owned()),
        library: Some(library.to_owned()),
        ..RawRecord::default()
    };
    if let Some(flags) = state.text("StateFlags") {
        record
            .fields
            .insert("state_flags".to_owned(), flags.trim().to_owned());
    }
    if let Some(depots) = state.get("InstalledDepots") {
        for (id, _) in depots.entries() {
            if !id.is_empty() && id.bytes().all(|byte| byte.is_ascii_digit()) {
                record.installed_depots.push(id.clone());
            }
        }
    }
    Some(record)
}

/// One scan pass: the records it produced and where the scan looked.
#[derive(Default)]
pub struct Scanned {
    pub records: Vec<RawRecord>,
    /// The first usable Steam root, already canonicalized.
    pub install_root: Option<String>,
    /// Distinct library folders whose `steamapps` folder could be listed, including each root's
    /// own library. Folders listed in `libraryfolders.vdf` but not present on this PC do not count,
    /// because the scan cannot use them.
    pub library_folders: Option<u32>,
}

pub fn scan(input: &ScanInput<'_>) -> Result<Scanned, String> {
    let mut seen_roots = BTreeSet::new();
    let mut seen_libraries = BTreeSet::new();
    let mut records = Vec::new();
    let mut install_root = None;
    let mut library_folders = 0u32;
    for root in input.roots {
        let Ok(root) = input.files.canonicalize(root) else {
            continue;
        };
        if !seen_roots.insert(path::normalize(&root).to_lowercase()) {
            continue;
        }
        install_root.get_or_insert_with(|| root.clone());
        let mut libraries = vec![root.clone()];
        libraries.extend(listed_libraries(input.files, &root));
        for library in libraries {
            let Ok(library) = input.files.canonicalize(&library) else {
                continue;
            };
            if !seen_libraries.insert(path::normalize(&library).to_lowercase()) {
                continue;
            }
            let steamapps = path::join(&library, "steamapps");
            let Ok(mut names) = input.files.read_dir(&steamapps) else {
                continue;
            };
            library_folders = library_folders.saturating_add(1);
            names.sort();
            for name in names {
                let lower = name.to_ascii_lowercase();
                if lower.starts_with("appmanifest_") && lower.ends_with(".acf") {
                    records.extend(read_game(input.files, &root, &library, &name));
                }
            }
        }
    }
    Ok(Scanned {
        records,
        library_folders: install_root.as_ref().map(|_| library_folders),
        install_root,
    })
}
