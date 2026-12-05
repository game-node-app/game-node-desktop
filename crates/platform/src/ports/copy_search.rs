//! The opt-in copy search: a bounded, read-only walk over the folders the user listed.
//!
//! The walk never follows a symbolic link, never descends into a hidden directory (a name
//! starting with `.`, which also covers `.gamenode-partial`), skips the app-data folder and every
//! disabled root, and records each directory by device and inode so an enabled folder inside
//! another enabled folder is read once. It reads at most [`SEARCH_DEPTH`] levels and
//! [`SEARCH_ENTRY_BUDGET`] entries per folder, independent of the other folders, and keeps only
//! the best [`SEARCH_RESULT_CAP`] candidates for the whole search. Nothing is written and no path
//! is logged.

use std::collections::HashSet;
use std::fs;
use std::path::{Path, PathBuf};
use std::sync::atomic::{AtomicBool, Ordering};

use gamenode_core::ports::catalog::{SetupKind, is_safe_relative_path};

/// How many directory levels below a root the walk reads.
pub const SEARCH_DEPTH: usize = 6;
/// How many filesystem entries one root may be charged for.
pub const SEARCH_ENTRY_BUDGET: u64 = 100_000;
/// How many candidates the whole search keeps.
pub const SEARCH_RESULT_CAP: usize = 20;
/// How many folders the list may hold.
pub const MAX_ROOTS: usize = 10;

/// The user's Downloads folder, the suggested default for the list.
pub fn downloads_root() -> Option<PathBuf> {
    dirs::download_dir().filter(|path| path.is_dir())
}

/// Why a list of folders cannot be saved.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum RootError {
    /// The list holds more than [`MAX_ROOTS`] folders.
    TooMany,
    /// Two entries resolve to the same folder.
    Duplicate,
    /// The entry is a symbolic link.
    SymbolicLink,
    /// The entry is inside or equal to the app-data folder.
    AppData,
    /// The entry is the filesystem root or a virtual system folder.
    SystemRoot,
}

impl std::fmt::Display for RootError {
    fn fmt(&self, formatter: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        match self {
            Self::TooMany => formatter.write_str("the list holds more than ten folders"),
            Self::Duplicate => formatter.write_str("the folder is already listed"),
            Self::SymbolicLink => formatter.write_str("a symbolic link cannot be listed"),
            Self::AppData => formatter.write_str("the GameNode data folder cannot be searched"),
            Self::SystemRoot => formatter.write_str("a system folder cannot be searched"),
        }
    }
}

/// Checks the folder list the panel and a forged patch both go through.
pub fn validate_roots(roots: &[SearchRoot], app_data: &Path) -> Result<(), RootError> {
    if roots.len() > MAX_ROOTS {
        return Err(RootError::TooMany);
    }
    let app_data = canonical_or_lexical(app_data);
    let mut seen = HashSet::new();
    for root in roots {
        if is_symbolic_link(&root.path) {
            return Err(RootError::SymbolicLink);
        }
        let canonical = canonical_or_lexical(&root.path);
        if canonical.starts_with(&app_data) {
            return Err(RootError::AppData);
        }
        if canonical == Path::new("/") || is_virtual_root(&canonical) {
            return Err(RootError::SystemRoot);
        }
        if !seen.insert(canonical) {
            return Err(RootError::Duplicate);
        }
    }
    Ok(())
}

/// One listed folder.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct SearchRoot {
    pub path: PathBuf,
    pub enabled: bool,
}

/// What a slot accepts: extensions for a file slot, `contains` markers for a folder slot.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct CopySearchCriteria {
    pub kind: SetupKind,
    pub extensions: Vec<String>,
    pub contains: Vec<String>,
}

/// The bounds of one search. Tests pass smaller values.
#[derive(Clone, Copy, Debug)]
pub struct CopySearchLimits {
    pub depth: usize,
    pub entries: u64,
    pub results: usize,
}

impl Default for CopySearchLimits {
    fn default() -> Self {
        Self {
            depth: SEARCH_DEPTH,
            entries: SEARCH_ENTRY_BUDGET,
            results: SEARCH_RESULT_CAP,
        }
    }
}

/// One candidate the user can choose.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct FoundCopy {
    /// The candidate path; a file for a file slot, a folder for a folder slot.
    pub path: PathBuf,
    /// The file's size; `None` for a folder, because sizing one means walking it.
    pub size: Option<u64>,
    /// The listed folder the candidate was found under.
    pub root: PathBuf,
}

/// Why a slot cannot be searched.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum CopySearchReason {
    /// The slot declares no extension and no `contains` marker.
    NoCriterion,
}

/// The result of one search.
#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct CopySearchOutcome {
    pub matches: Vec<FoundCopy>,
    pub reason: Option<CopySearchReason>,
    pub cancelled: bool,
    /// Filesystem entries read, across every root.
    pub visited: u64,
    /// Entries or folders that could not be read.
    pub unreadable: u64,
}

/// Everything one search needs.
pub struct CopySearchRequest<'a> {
    pub roots: &'a [SearchRoot],
    pub criteria: &'a CopySearchCriteria,
    pub app_data: &'a Path,
    pub cancel: &'a AtomicBool,
    pub limits: CopySearchLimits,
}

/// Walks the enabled roots and returns at most `limits.results` ranked candidates.
pub fn search(request: &CopySearchRequest<'_>) -> CopySearchOutcome {
    let mut outcome = CopySearchOutcome::default();
    if request.criteria.kind == SetupKind::File {
        if request.criteria.extensions.is_empty() {
            outcome.reason = Some(CopySearchReason::NoCriterion);
            return outcome;
        }
    } else if request.criteria.contains.is_empty() {
        outcome.reason = Some(CopySearchReason::NoCriterion);
        return outcome;
    }

    let app_data = canonical_or_lexical(request.app_data);
    let extensions: HashSet<String> = request
        .criteria
        .extensions
        .iter()
        .map(|extension| normalize_extension(extension))
        .filter(|extension| !extension.is_empty())
        .collect();

    let mut roots: Vec<PathBuf> = Vec::new();
    let mut disabled: Vec<PathBuf> = Vec::new();
    for root in request.roots {
        let canonical = canonical_or_lexical(&root.path);
        if !root.enabled {
            disabled.push(canonical);
            continue;
        }
        if is_symbolic_link(&root.path)
            || !root.path.is_dir()
            || canonical.starts_with(&app_data)
            || is_virtual_root(&canonical)
        {
            continue;
        }
        roots.push(canonical);
    }
    // Deepest first: a nested enabled folder gets its full depth before its parent reaches it,
    // and the visited set then keeps the parent from reading it again.
    roots.sort_by(|left, right| {
        path_depth(right)
            .cmp(&path_depth(left))
            .then_with(|| left.cmp(right))
    });
    roots.dedup();

    let mut visited: HashSet<DirId> = HashSet::new();
    for root in &roots {
        if request.cancel.load(Ordering::Relaxed) {
            outcome.matches.clear();
            outcome.cancelled = true;
            return outcome;
        }
        let mut budget = request.limits.entries;
        let mut stack = vec![(root.clone(), 0usize)];
        while let Some((directory, depth)) = stack.pop() {
            if request.cancel.load(Ordering::Relaxed) {
                outcome.matches.clear();
                outcome.cancelled = true;
                return outcome;
            }
            if depth > 0
                && (directory.starts_with(&app_data)
                    || disabled
                        .iter()
                        .any(|disabled| directory.starts_with(disabled)))
            {
                continue;
            }
            let Some(id) = directory_id(&directory) else {
                outcome.unreadable += 1;
                continue;
            };
            if !visited.insert(id) {
                continue;
            }
            let entries = match fs::read_dir(&directory) {
                Ok(entries) => entries,
                Err(_) => {
                    outcome.unreadable += 1;
                    continue;
                }
            };
            let mut children = Vec::new();
            for entry in entries {
                if budget == 0 {
                    break;
                }
                let Ok(entry) = entry else {
                    outcome.unreadable += 1;
                    continue;
                };
                budget -= 1;
                outcome.visited += 1;
                let name = entry.file_name().to_string_lossy().into_owned();
                let path = entry.path();
                let Ok(file_type) = entry.file_type() else {
                    outcome.unreadable += 1;
                    continue;
                };
                if file_type.is_symlink() {
                    continue;
                }
                if file_type.is_dir() {
                    if name.starts_with('.') || name == ".gamenode-partial" {
                        continue;
                    }
                    if path.starts_with(&app_data)
                        || disabled.iter().any(|disabled| path.starts_with(disabled))
                    {
                        continue;
                    }
                    if request.criteria.kind == SetupKind::Folder
                        && contains_all(&path, &request.criteria.contains)
                    {
                        offer(
                            &mut outcome.matches,
                            FoundCopy {
                                path: path.clone(),
                                size: None,
                                root: root.clone(),
                            },
                            request.limits.results,
                        );
                    }
                    if depth < request.limits.depth {
                        children.push((path, depth + 1));
                    }
                } else if file_type.is_file() {
                    if name.contains(".gamenode-copy-") {
                        continue;
                    }
                    if request.criteria.kind == SetupKind::File
                        && matches_extension(&name, &extensions)
                    {
                        let size = entry.metadata().map(|metadata| metadata.len()).ok();
                        offer(
                            &mut outcome.matches,
                            FoundCopy {
                                path,
                                size,
                                root: root.clone(),
                            },
                            request.limits.results,
                        );
                    }
                }
            }
            stack.extend(children);
        }
    }
    outcome.matches.sort_by(rank);
    outcome.matches.truncate(request.limits.results);
    outcome
}

/// Keeps the list ordered by depth, then path, and bounded to `cap`.
fn offer(matches: &mut Vec<FoundCopy>, candidate: FoundCopy, cap: usize) {
    if cap == 0 {
        return;
    }
    if matches.len() >= cap
        && let Some(last) = matches.last()
        && rank(&candidate, last) != std::cmp::Ordering::Less
    {
        return;
    }
    let position = matches
        .partition_point(|existing| rank(existing, &candidate) != std::cmp::Ordering::Greater);
    matches.insert(position, candidate);
    matches.truncate(cap);
}

/// Shallower paths first, then alphabetical.
fn rank(left: &FoundCopy, right: &FoundCopy) -> std::cmp::Ordering {
    path_depth(&left.path)
        .cmp(&path_depth(&right.path))
        .then_with(|| left.path.cmp(&right.path))
}

fn path_depth(path: &Path) -> usize {
    path.components().count()
}

fn canonical_or_lexical(path: &Path) -> PathBuf {
    fs::canonicalize(path).unwrap_or_else(|_| path.to_path_buf())
}

fn is_symbolic_link(path: &Path) -> bool {
    fs::symlink_metadata(path)
        .map(|metadata| metadata.file_type().is_symlink())
        .unwrap_or(false)
}

#[cfg(target_os = "linux")]
fn is_virtual_root(path: &Path) -> bool {
    ["/proc", "/sys", "/dev"]
        .iter()
        .any(|root| path.starts_with(root))
}

#[cfg(not(target_os = "linux"))]
fn is_virtual_root(_path: &Path) -> bool {
    false
}

fn normalize_extension(extension: &str) -> String {
    extension
        .trim()
        .trim_start_matches('.')
        .to_ascii_lowercase()
}

fn matches_extension(name: &str, extensions: &HashSet<String>) -> bool {
    Path::new(name)
        .extension()
        .and_then(|extension| extension.to_str())
        .map(|extension| extensions.contains(&extension.to_ascii_lowercase()))
        .unwrap_or(false)
}

fn contains_all(directory: &Path, markers: &[String]) -> bool {
    !markers.is_empty()
        && markers
            .iter()
            .all(|marker| is_safe_relative_path(marker) && directory.join(marker).is_file())
}

#[cfg(unix)]
#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash)]
struct DirId {
    device: u64,
    inode: u64,
}

#[cfg(unix)]
fn directory_id(path: &Path) -> Option<DirId> {
    use std::os::unix::fs::MetadataExt;
    fs::metadata(path).ok().map(|metadata| DirId {
        device: metadata.dev(),
        inode: metadata.ino(),
    })
}

#[cfg(not(unix))]
#[derive(Clone, Debug, PartialEq, Eq, Hash)]
struct DirId(PathBuf);

#[cfg(not(unix))]
fn directory_id(path: &Path) -> Option<DirId> {
    fs::canonicalize(path).ok().map(DirId)
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::fs;
    use std::sync::atomic::AtomicBool;
    use tempfile::TempDir;

    fn write(path: &Path) {
        if let Some(parent) = path.parent() {
            fs::create_dir_all(parent).unwrap();
        }
        fs::write(path, b"x").unwrap();
    }

    fn file_criteria(extensions: &[&str]) -> CopySearchCriteria {
        CopySearchCriteria {
            kind: SetupKind::File,
            extensions: extensions.iter().map(|value| value.to_string()).collect(),
            contains: Vec::new(),
        }
    }

    fn folder_criteria(markers: &[&str]) -> CopySearchCriteria {
        CopySearchCriteria {
            kind: SetupKind::Folder,
            extensions: Vec::new(),
            contains: markers.iter().map(|value| value.to_string()).collect(),
        }
    }

    fn roots(paths: &[(&Path, bool)]) -> Vec<SearchRoot> {
        paths
            .iter()
            .map(|(path, enabled)| SearchRoot {
                path: path.to_path_buf(),
                enabled: *enabled,
            })
            .collect()
    }

    fn search_with(
        roots: &[SearchRoot],
        criteria: &CopySearchCriteria,
        app_data: &Path,
        limits: CopySearchLimits,
    ) -> CopySearchOutcome {
        search(&CopySearchRequest {
            roots,
            criteria,
            app_data,
            cancel: &AtomicBool::new(false),
            limits,
        })
    }

    fn default_limits() -> CopySearchLimits {
        CopySearchLimits {
            depth: SEARCH_DEPTH,
            entries: 10_000,
            results: SEARCH_RESULT_CAP,
        }
    }

    #[test]
    fn finds_a_file_slot_by_extension_and_reports_its_size() {
        let tree = TempDir::new().unwrap();
        write(&tree.path().join("game.iso"));
        let roots = roots(&[(tree.path(), true)]);
        let outcome = search_with(
            &roots,
            &file_criteria(&["iso"]),
            &tree.path().join("app-data"),
            default_limits(),
        );
        assert!(outcome.reason.is_none());
        assert_eq!(outcome.matches.len(), 1);
        assert_eq!(outcome.matches[0].path, tree.path().join("game.iso"));
        assert_eq!(outcome.matches[0].size, Some(1));
        assert_eq!(outcome.matches[0].root, tree.path());
    }

    #[test]
    fn a_slot_without_a_criterion_is_not_searched() {
        let tree = TempDir::new().unwrap();
        write(&tree.path().join("game.iso"));
        let roots = roots(&[(tree.path(), true)]);
        let outcome = search_with(
            &roots,
            &file_criteria(&[]),
            &tree.path().join("app-data"),
            default_limits(),
        );
        assert_eq!(outcome.reason, Some(CopySearchReason::NoCriterion));
        assert_eq!(outcome.visited, 0);
    }

    #[test]
    fn a_folder_slot_matches_every_contains_marker() {
        let tree = TempDir::new().unwrap();
        write(&tree.path().join("Game/eboot.bin"));
        write(&tree.path().join("Other/readme.txt"));
        let roots = roots(&[(tree.path(), true)]);
        let outcome = search_with(
            &roots,
            &folder_criteria(&["eboot.bin"]),
            &tree.path().join("app-data"),
            default_limits(),
        );
        assert_eq!(outcome.matches.len(), 1);
        assert_eq!(outcome.matches[0].path, tree.path().join("Game"));
        assert_eq!(outcome.matches[0].size, None, "folders report no size");
    }

    #[test]
    fn depth_limit_stops_the_walk_but_finds_the_last_level() {
        let tree = TempDir::new().unwrap();
        let shallow = tree.path().join("a");
        let mut deep = tree.path().join("a");
        for level in 0..SEARCH_DEPTH - 1 {
            deep = deep.join(format!("d{level}"));
        }
        write(&shallow.join("shallow.iso"));
        write(&deep.join("deep.iso"));
        write(&deep.join("too-deep/too-deep.iso"));
        let roots = roots(&[(tree.path(), true)]);
        let outcome = search_with(
            &roots,
            &file_criteria(&["iso"]),
            &tree.path().join("app-data"),
            default_limits(),
        );
        let names: Vec<_> = outcome
            .matches
            .iter()
            .map(|found| {
                found
                    .path
                    .file_name()
                    .unwrap()
                    .to_string_lossy()
                    .into_owned()
            })
            .collect();
        assert!(names.contains(&"shallow.iso".to_string()));
        assert!(names.contains(&"deep.iso".to_string()));
        assert!(!names.contains(&"too-deep.iso".to_string()));
    }

    #[test]
    fn one_folder_budget_does_not_stop_another() {
        let first = TempDir::new().unwrap();
        let second = TempDir::new().unwrap();
        write(&first.path().join("one.iso"));
        write(&first.path().join("two.iso"));
        write(&second.path().join("three.iso"));
        let roots = roots(&[(first.path(), true), (second.path(), true)]);
        let outcome = search_with(
            &roots,
            &file_criteria(&["iso"]),
            &first.path().join("app-data"),
            CopySearchLimits {
                depth: SEARCH_DEPTH,
                entries: 1,
                results: SEARCH_RESULT_CAP,
            },
        );
        assert!(
            outcome
                .matches
                .iter()
                .any(|found| found.path.ends_with("three.iso")),
            "the second folder keeps its own budget"
        );
    }

    #[test]
    fn the_result_cap_keeps_the_shallowest_and_still_walks() {
        let tree = TempDir::new().unwrap();
        for index in 0..25 {
            write(&tree.path().join(format!("{index:02}.iso")));
        }
        let deep = tree.path().join("deep");
        write(&deep.join("deep.iso"));
        let roots = roots(&[(tree.path(), true)]);
        let outcome = search_with(
            &roots,
            &file_criteria(&["iso"]),
            &tree.path().join("app-data"),
            default_limits(),
        );
        assert_eq!(outcome.matches.len(), SEARCH_RESULT_CAP);
        assert!(outcome.matches[0].path.ends_with("00.iso"));
        assert!(
            !outcome
                .matches
                .iter()
                .any(|found| found.path.ends_with("deep.iso"))
        );
        assert!(
            outcome.visited > SEARCH_RESULT_CAP as u64,
            "the walk continues"
        );
    }

    #[test]
    fn a_symbolic_link_loop_is_not_followed() {
        let tree = TempDir::new().unwrap();
        let inner = tree.path().join("inner");
        fs::create_dir_all(&inner).unwrap();
        #[cfg(unix)]
        std::os::unix::fs::symlink(tree.path(), inner.join("loop")).unwrap();
        write(&inner.join("game.iso"));
        let roots = roots(&[(tree.path(), true)]);
        let outcome = search_with(
            &roots,
            &file_criteria(&["iso"]),
            &tree.path().join("app-data"),
            default_limits(),
        );
        assert_eq!(outcome.matches.len(), 1);
    }

    #[test]
    fn a_hidden_child_is_skipped_but_a_hidden_root_is_walked() {
        let tree = TempDir::new().unwrap();
        write(&tree.path().join(".hidden/secret.iso"));
        write(&tree.path().join("visible.iso"));
        let visible_roots = roots(&[(tree.path(), true)]);
        let outcome = search_with(
            &visible_roots,
            &file_criteria(&["iso"]),
            &tree.path().join("app-data"),
            default_limits(),
        );
        assert_eq!(outcome.matches.len(), 1);
        assert!(outcome.matches[0].path.ends_with("visible.iso"));

        let hidden = TempDir::new().unwrap();
        write(&hidden.path().join("secret.iso"));
        let hidden_roots = roots(&[(hidden.path(), true)]);
        let outcome = search_with(
            &hidden_roots,
            &file_criteria(&["iso"]),
            &hidden.path().join("app-data"),
            default_limits(),
        );
        assert_eq!(
            outcome.matches.len(),
            1,
            "an explicitly listed hidden root is read"
        );
    }

    #[test]
    fn a_disabled_folder_inside_an_enabled_one_is_not_read() {
        let tree = TempDir::new().unwrap();
        let blocked = tree.path().join("blocked");
        write(&blocked.join("secret.iso"));
        write(&tree.path().join("visible.iso"));
        let roots = roots(&[(tree.path(), true), (&blocked, false)]);
        let outcome = search_with(
            &roots,
            &file_criteria(&["iso"]),
            &tree.path().join("app-data"),
            default_limits(),
        );
        assert_eq!(outcome.matches.len(), 1);
        assert!(outcome.matches[0].path.ends_with("visible.iso"));
    }

    #[test]
    fn an_enabled_folder_inside_another_is_read_once_at_full_depth() {
        let tree = TempDir::new().unwrap();
        let inner = tree.path().join("inner");
        let mut deep = inner.clone();
        for level in 0..SEARCH_DEPTH - 1 {
            deep = deep.join(format!("d{level}"));
        }
        write(&deep.join("deep.iso"));
        let roots = roots(&[(tree.path(), true), (&inner, true)]);
        let outcome = search_with(
            &roots,
            &file_criteria(&["iso"]),
            &tree.path().join("app-data"),
            default_limits(),
        );
        assert_eq!(outcome.matches.len(), 1);
        assert!(outcome.matches[0].path.ends_with("deep.iso"));
    }

    #[test]
    fn the_app_data_subtree_is_skipped_inside_an_enabled_root() {
        let tree = TempDir::new().unwrap();
        let app_data = tree.path().join("app-data");
        write(&app_data.join("stored.iso"));
        write(&tree.path().join("game.iso"));
        let roots = roots(&[(tree.path(), true)]);
        let outcome = search_with(
            &roots,
            &file_criteria(&["iso"]),
            &app_data,
            default_limits(),
        );
        assert_eq!(outcome.matches.len(), 1);
        assert!(outcome.matches[0].path.ends_with("game.iso"));
    }

    #[test]
    fn delivery_partials_and_promotion_copies_are_not_returned() {
        let tree = TempDir::new().unwrap();
        write(&tree.path().join(".gamenode-partial/part.iso"));
        write(&tree.path().join(".game.gamenode-copy-123"));
        write(&tree.path().join("game.iso"));
        let roots = roots(&[(tree.path(), true)]);
        let outcome = search_with(
            &roots,
            &file_criteria(&["iso"]),
            &tree.path().join("app-data"),
            default_limits(),
        );
        assert_eq!(outcome.matches.len(), 1);
        assert!(outcome.matches[0].path.ends_with("game.iso"));
    }

    #[test]
    fn ranking_is_shallowest_then_alphabetical() {
        let tree = TempDir::new().unwrap();
        write(&tree.path().join("b.iso"));
        write(&tree.path().join("a.iso"));
        write(&tree.path().join("nested/c.iso"));
        let roots = roots(&[(tree.path(), true)]);
        let outcome = search_with(
            &roots,
            &file_criteria(&["iso"]),
            &tree.path().join("app-data"),
            default_limits(),
        );
        let names: Vec<_> = outcome
            .matches
            .iter()
            .map(|found| {
                found
                    .path
                    .file_name()
                    .unwrap()
                    .to_string_lossy()
                    .into_owned()
            })
            .collect();
        assert_eq!(names, vec!["a.iso", "b.iso", "c.iso"]);
    }

    #[test]
    fn cancellation_returns_no_candidate() {
        let tree = TempDir::new().unwrap();
        write(&tree.path().join("game.iso"));
        let roots = roots(&[(tree.path(), true)]);
        let cancel = AtomicBool::new(true);
        let outcome = search(&CopySearchRequest {
            roots: &roots,
            criteria: &file_criteria(&["iso"]),
            app_data: &tree.path().join("app-data"),
            cancel: &cancel,
            limits: default_limits(),
        });
        assert!(outcome.cancelled);
        assert!(outcome.matches.is_empty());
    }

    #[test]
    fn an_unreadable_directory_is_skipped() {
        let tree = TempDir::new().unwrap();
        let blocked = tree.path().join("blocked");
        fs::create_dir_all(&blocked).unwrap();
        write(&tree.path().join("game.iso"));
        #[cfg(unix)]
        {
            use std::os::unix::fs::PermissionsExt;
            fs::set_permissions(&blocked, fs::Permissions::from_mode(0o000)).unwrap();
        }
        let roots = roots(&[(tree.path(), true)]);
        let outcome = search_with(
            &roots,
            &file_criteria(&["iso"]),
            &tree.path().join("app-data"),
            default_limits(),
        );
        // Running as root can still read the folder; the search must not fail either way.
        assert!(outcome.matches.len() <= 1);
        #[cfg(unix)]
        {
            use std::os::unix::fs::PermissionsExt;
            let _ = fs::set_permissions(&blocked, fs::Permissions::from_mode(0o755));
        }
    }

    #[test]
    fn the_folder_list_refuses_more_than_ten() {
        let tree = TempDir::new().unwrap();
        let roots: Vec<SearchRoot> = (0..MAX_ROOTS + 1)
            .map(|index| SearchRoot {
                path: tree.path().join(format!("folder-{index}")),
                enabled: true,
            })
            .collect();
        assert_eq!(
            validate_roots(&roots, &tree.path().join("app-data")),
            Err(RootError::TooMany)
        );
    }

    #[test]
    fn the_folder_list_refuses_duplicates_by_canonical_path() {
        let tree = TempDir::new().unwrap();
        let folder = tree.path().join("folder");
        fs::create_dir_all(&folder).unwrap();
        let roots = roots(&[(folder.as_path(), true), (&folder.join("."), true)]);
        assert_eq!(
            validate_roots(&roots, &tree.path().join("app-data")),
            Err(RootError::Duplicate)
        );
    }

    #[cfg(unix)]
    #[test]
    fn the_folder_list_refuses_a_symbolic_link() {
        let tree = TempDir::new().unwrap();
        let real = tree.path().join("real");
        fs::create_dir_all(&real).unwrap();
        let link = tree.path().join("link");
        std::os::unix::fs::symlink(&real, &link).unwrap();
        let roots = roots(&[(link.as_path(), true)]);
        assert_eq!(
            validate_roots(&roots, &tree.path().join("app-data")),
            Err(RootError::SymbolicLink)
        );
    }

    #[test]
    fn the_folder_list_refuses_the_app_data_folder() {
        let tree = TempDir::new().unwrap();
        let app_data = tree.path().join("app-data");
        let child = app_data.join("child");
        fs::create_dir_all(&child).unwrap();
        for path in [app_data.as_path(), child.as_path()] {
            let roots = roots(&[(path, true)]);
            assert_eq!(
                validate_roots(&roots, &app_data),
                Err(RootError::AppData),
                "{path:?} is inside the data folder"
            );
        }
    }

    #[cfg(target_os = "linux")]
    #[test]
    fn the_folder_list_refuses_system_roots() {
        let tree = TempDir::new().unwrap();
        for path in [
            Path::new("/"),
            Path::new("/proc"),
            Path::new("/sys"),
            Path::new("/dev"),
        ] {
            let roots = roots(&[(path, true)]);
            assert_eq!(
                validate_roots(&roots, &tree.path().join("app-data")),
                Err(RootError::SystemRoot),
                "{path:?} is a system root"
            );
        }
    }

    #[test]
    fn the_folder_list_accepts_another_mount_and_a_missing_folder() {
        let tree = TempDir::new().unwrap();
        let other = tree.path().join("mnt-games");
        fs::create_dir_all(&other).unwrap();
        let missing = tree.path().join("removed-later");
        let roots = roots(&[(other.as_path(), true), (missing.as_path(), true)]);
        assert_eq!(
            validate_roots(&roots, &tree.path().join("app-data")),
            Ok(()),
            "a library on another disk is allowed and a folder may disappear later"
        );
    }
}
