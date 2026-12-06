//! Builds the `Snapshot.ports` payload and the lazy detail payload from durable state.
//!
//! Everything here is pure: the caller passes the catalog entries, job rows, provenance rows,
//! live registration ids and remembered preferences it already read. The view types are the
//! UI contract (`ui/src/api/ports.ts`), so this module is where UI and host vocabulary meet:
//!
//! - catalog timestamps arrive in Unix milliseconds and leave in seconds;
//! - job phases collapse to the UI's flat vocabulary, with `AwaitingExecutable` shown as a
//!   completed install that still needs an executable;
//! - `CopyRoot::App` becomes the UI's `game` placement root.
//!
//! This module is also where a port entry's installability is decided. The upstream listing does
//! not carry release assets, so the entry starts optimistic and the detail response (which does
//! have them) adds facts that turn Install off with a reason.

use std::collections::{BTreeMap, HashMap, HashSet};
use std::path::PathBuf;

use gamenode_core::ports::catalog::{
    CatalogEntry, CopyRoot, Placement, PortAsset, PortRelease, SetupKind,
};
use gamenode_core::ports::job::{PortJobPhase as WorkerJobPhase, SuppliedStep};
use gamenode_core::ports::plan::{select_asset_for, select_release};
use gamenode_core::ports::store::{
    CopySearchPreferences, CopySearchRoot, InstallFormatPreference, PortInstallation, PortJobRow,
    PortPreferences,
};
use gamenode_core::ports::view::{
    CopySearchPreferencesView, CopySearchRootView, PortArgumentKind, PortArgumentSpec, PortArtView,
    PortCatalogError, PortCatalogState, PortCatalogStatus, PortDetailView, PortEntryView,
    PortFiltersView, PortInstallBlockReason, PortInstallationView, PortJobFailure, PortJobOutcome,
    PortJobPhaseView, PortJobView, PortLink, PortNoAssetReason, PortPackageOption,
    PortPlacementRoot, PortPreferencesView, PortProgress, PortProgressPhase, PortReleaseView,
    PortSetupKind, PortSetupSlot, PortsView,
};
use gamenode_platform::ports::catalog_worker::{CatalogError, CatalogState, CatalogStatus};

/// Facts a detail response adds to an entry the listing could not answer.
#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct EntryFacts {
    /// The selected release has no installable asset for the running platform.
    pub no_asset_reason: Option<PortNoAssetReason>,
    /// The selected release was withdrawn upstream.
    pub withdrawn: bool,
    /// Version of the unverified Linux build that can replace a blocked verified release.
    pub fallback_release: Option<String>,
}

/// Whether the catalog lists this entry on `platform` (design D13). Windows lists Windows
/// entries. Linux lists Linux or Windows entries, so Linux-only entries appear and Windows-only
/// entries stay visible as blocked. macOS lists no PC ports.
pub fn lists_entry(
    entry: &CatalogEntry,
    platform: gamenode_core::ports::view::PortPlatform,
) -> bool {
    use gamenode_core::ports::view::PortPlatform;
    match platform {
        PortPlatform::Windows => entry.supports_windows(),
        PortPlatform::Linux => entry.supports_linux() || entry.supports_windows(),
        PortPlatform::Macos => false,
    }
}

/// Everything one view build needs.
pub struct ViewInput<'a> {
    pub status: CatalogStatus,
    /// The stored snapshot with the overlay applied. [`build`] applies the platform rule.
    pub entries: &'a [CatalogEntry],
    /// Newest first.
    pub jobs: &'a [PortJobRow],
    pub installations: &'a [PortInstallation],
    /// Raw registration ids (without the `manual:`/`drmfree:` key prefix) that are live.
    pub live_registrations: &'a HashSet<String>,
    pub preferences: &'a PortPreferences,
    /// Detail-derived facts by catalog id.
    pub facts: &'a HashMap<String, EntryFacts>,
    /// Job ids the install runner currently owns.
    pub active_jobs: &'a HashSet<String>,
    /// The host platform whose install strategy applies to every entry.
    pub platform: gamenode_core::ports::view::PortPlatform,
}

/// Builds the complete PC ports projection.
pub fn build(input: ViewInput<'_>) -> PortsView {
    let installed_keys = installed_registration_keys(
        input.entries,
        input.installations,
        input.jobs,
        input.live_registrations,
    );
    let entries = input
        .entries
        .iter()
        .filter(|entry| lists_entry(entry, input.platform))
        .map(|entry| {
            let facts = input.facts.get(&entry.catalog_id);
            entry_view(
                entry,
                installed_keys.get(&entry.catalog_id).cloned(),
                facts,
                input.platform,
            )
        })
        .collect::<Vec<_>>();
    let jobs = input
        .jobs
        .iter()
        .map(|job| job_view(job, input.active_jobs.contains(&job.id)))
        .collect::<Vec<_>>();
    let unseen_count = jobs
        .iter()
        .filter(|job| match job.outcome {
            Some(PortJobOutcome::Cancelled) => false,
            Some(_) => !job.seen,
            None => true,
        })
        .count();
    PortsView {
        plugin_request: None,
        catalog: catalog_status(input.status),
        entries,
        provenance: provenance(input.installations, input.jobs),
        jobs,
        unseen_count,
        preferences: preferences_view(input.preferences),
    }
}

/// The UI's status vocabulary. `fetched_at` is Unix milliseconds in the worker and Unix seconds
/// in the contract; the conversion is here and tested.
pub fn catalog_status(status: CatalogStatus) -> PortCatalogStatus {
    PortCatalogStatus {
        state: match status.state {
            CatalogState::Idle => PortCatalogState::Idle,
            CatalogState::Refreshing => PortCatalogState::Refreshing,
            CatalogState::Ready => PortCatalogState::Ready,
            CatalogState::Unavailable => PortCatalogState::Unavailable,
            CatalogState::Stale => PortCatalogState::Stale,
        },
        fetched_at: status
            .fetched_at
            .map(|millis| millis.div_euclid(1000).max(0)),
        entry_count: status.entry_count,
        error: status.error.map(|error| match error {
            CatalogError::Unreachable => PortCatalogError::Unreachable,
            CatalogError::RateLimited => PortCatalogError::RateLimited,
            CatalogError::InvalidResponse => PortCatalogError::InvalidResponse,
            CatalogError::EmptyListing => PortCatalogError::EmptyListing,
            CatalogError::Unknown => PortCatalogError::Unknown,
        }),
    }
}

/// One merged catalog entry as the UI shows it. `facts` is `None` until the lazy release details
/// have loaded, which is what makes the Linux entry `declared` instead of `native` (design D1).
pub fn entry_view(
    entry: &CatalogEntry,
    installed_registration_key: Option<String>,
    facts: Option<&EntryFacts>,
    platform: gamenode_core::ports::view::PortPlatform,
) -> PortEntryView {
    let pinned = entry
        .pinned_release
        .as_deref()
        .map(str::trim)
        .filter(|version| !version.is_empty());
    let verified = entry.has_verified_release();
    let version = pinned.map(str::to_owned).or_else(|| {
        entry
            .verified
            .as_ref()
            .map(|release| release.version.clone())
    });
    let withdrawn = !entry.withdrawn.is_empty() || facts.is_some_and(|facts| facts.withdrawn);
    use gamenode_core::ports::view::{PortAvailability, PortPlatform};
    let no_asset_reason = facts.and_then(|facts| facts.no_asset_reason);
    let unverified_release_version = facts.and_then(|facts| facts.fallback_release.clone());
    let supported = match platform {
        PortPlatform::Windows => entry.supports_windows(),
        PortPlatform::Linux => entry.supports_linux(),
        PortPlatform::Macos => false,
    };
    let has_release = verified || pinned.is_some();
    // Windows keeps its listing-time optimism (design D7): Install is available from the listing
    // and the loaded detail can only turn it off. Linux needs the release assets, so it starts
    // `declared` and only a loaded detail can confirm `native` or `blocked` (design D1).
    let (mut availability, installable, install_block_reason) = if !supported {
        (
            PortAvailability::Blocked,
            false,
            Some(PortInstallBlockReason::WindowsOnly),
        )
    } else if platform == PortPlatform::Windows {
        let installable = !withdrawn && has_release && no_asset_reason.is_none();
        let reason = if withdrawn {
            Some(PortInstallBlockReason::Withdrawn)
        } else if !has_release {
            Some(PortInstallBlockReason::NoVerifiedRelease)
        } else {
            no_asset_reason.map(PortInstallBlockReason::from)
        };
        (
            if installable {
                PortAvailability::Native
            } else {
                PortAvailability::Blocked
            },
            installable,
            reason,
        )
    } else if facts.is_none() {
        (PortAvailability::Declared, false, None)
    } else if withdrawn {
        (
            PortAvailability::Blocked,
            false,
            Some(PortInstallBlockReason::Withdrawn),
        )
    } else if let Some(reason) = no_asset_reason {
        // The verified release cannot be installed here, but the project publishes a Linux build
        // the user may accept instead. Install stays available; the setup asks before using it.
        if unverified_release_version.is_some() {
            (PortAvailability::Native, true, None)
        } else {
            (
                PortAvailability::Blocked,
                false,
                Some(PortInstallBlockReason::from(reason)),
            )
        }
    } else if !has_release {
        (
            PortAvailability::Blocked,
            false,
            Some(PortInstallBlockReason::NoVerifiedRelease),
        )
    } else if let Some(reason) = linux_recipe_block(entry) {
        (PortAvailability::Blocked, false, Some(reason))
    } else {
        (PortAvailability::Native, true, None)
    };
    // A catalog reload clears the detail-derived facts; an installed entry is already proof that
    // the asset worked, so keep it native instead of showing "declared" again.
    if installed_registration_key.is_some() && supported {
        availability = PortAvailability::Native;
    }
    PortEntryView {
        catalog_id: entry.catalog_id.clone(),
        slug: entry.slug.clone(),
        name: entry.name.clone(),
        games: entry.game_titles().map(str::to_owned).collect(),
        consoles: console_names(&entry.consoles),
        supported_os: entry.supported_os.clone(),
        verified,
        prerelease: entry.is_prerelease_only(),
        version,
        guided: entry.has_guided_setup(),
        withdrawn,
        has_windows_asset: no_asset_reason.is_none(),
        no_asset_reason,
        installable,
        install_block_reason,
        availability,
        art: art_view(entry),
        project: project_link(entry),
        // The upstream model has no original-game URL, so the optional Source row stays empty.
        source: None,
        license: entry
            .license
            .as_deref()
            .map(str::trim)
            .filter(|license| !license.is_empty())
            .map(str::to_owned),
        requirements: setup_slots(entry),
        installed_registration_key,
        unverified_release_version,
    }
}

/// Design D5: a slot with no direct input path needs the Windows console extractor and cannot run
/// on Linux. A required slot that can be filled directly is installable without a per-recipe
/// review: the slot validation, the accepted hashes and the user's confirmation carry that risk.
fn linux_recipe_block(entry: &CatalogEntry) -> Option<PortInstallBlockReason> {
    let required = entry
        .launcher
        .setup_files
        .iter()
        .filter(|slot| slot.required)
        .collect::<Vec<_>>();
    if required.is_empty() {
        return None;
    }
    if required.iter().any(|slot| slot.packages_only) {
        return Some(PortInstallBlockReason::ConsoleExtraction);
    }
    None
}

/// The setup slots of a merged recipe, in recipe order.
pub fn setup_slots(entry: &CatalogEntry) -> Vec<PortSetupSlot> {
    entry
        .launcher
        .setup_files
        .iter()
        .map(|slot| {
            let placement = slot.placement().ok();
            let (root, destination, argument) = match &placement {
                Some(Placement::Copy { root, destination }) => {
                    (Some(placement_root(*root)), Some(destination.clone()), None)
                }
                Some(Placement::Flag { flag, .. }) => (
                    None,
                    None,
                    Some(PortArgumentSpec {
                        kind: PortArgumentKind::Flag,
                        name: flag.clone(),
                    }),
                ),
                Some(Placement::Positional) => (
                    None,
                    None,
                    Some(PortArgumentSpec {
                        kind: PortArgumentKind::Positional,
                        name: String::new(),
                    }),
                ),
                Some(Placement::Env { name }) => (
                    None,
                    None,
                    Some(PortArgumentSpec {
                        kind: PortArgumentKind::Env,
                        name: name.clone(),
                    }),
                ),
                Some(Placement::Unused) | None => (None, None, None),
            };
            PortSetupSlot {
                id: slot.id.clone(),
                label: slot.label.clone(),
                prompt: slot
                    .prompt
                    .as_deref()
                    .map(str::trim)
                    .filter(|prompt| !prompt.is_empty())
                    .map(str::to_owned),
                kind: match slot.kind {
                    SetupKind::File => PortSetupKind::File,
                    SetupKind::Folder => PortSetupKind::Folder,
                },
                required: slot.required,
                extensions: slot
                    .extensions
                    .iter()
                    .map(|extension| {
                        extension
                            .trim()
                            .trim_start_matches('.')
                            .to_ascii_lowercase()
                    })
                    .filter(|extension| !extension.is_empty())
                    .map(|extension| format!(".{extension}"))
                    .collect(),
                contains: slot.contains.clone(),
                accepted_labels: slot
                    .accepted
                    .iter()
                    .map(|accepted| {
                        accepted
                            .label
                            .as_deref()
                            .map(str::trim)
                            .filter(|label| !label.is_empty())
                            .map(str::to_owned)
                            .unwrap_or_else(|| {
                                format!("{}:{}", accepted.algo.label(), accepted.value)
                            })
                    })
                    .collect(),
                destination,
                root,
                argument,
                package_option: slot.from_package.as_ref().map(|package| {
                    let extractor = entry.extractor(&package.extractor);
                    PortPackageOption {
                        extractor_id: package.extractor.clone(),
                        tool_name: extractor
                            .map(|extractor| extractor.name.clone())
                            .filter(|name| !name.trim().is_empty())
                            .unwrap_or_else(|| package.extractor.clone()),
                        tool_source_url: extractor
                            .filter(|extractor| !extractor.repository.trim().is_empty())
                            .map(|extractor| {
                                if extractor.repository.contains("://") {
                                    extractor.repository.clone()
                                } else {
                                    format!(
                                        "https://github.com/{}",
                                        extractor.repository.trim_matches('/')
                                    )
                                }
                            }),
                        tool_license: extractor
                            .map(|extractor| extractor.license.clone())
                            .filter(|license| !license.trim().is_empty()),
                        title_id: package.title_id.clone(),
                        update_version: package.needs_update.clone(),
                        requires_update: package.needs_update.is_some(),
                    }
                }),
            }
        })
        .collect()
}

fn placement_root(root: CopyRoot) -> PortPlacementRoot {
    match root {
        CopyRoot::App => PortPlacementRoot::Game,
        CopyRoot::Data => PortPlacementRoot::Data,
        CopyRoot::Config => PortPlacementRoot::Config,
        CopyRoot::LocalData => PortPlacementRoot::LocalData,
    }
}

fn art_view(entry: &CatalogEntry) -> PortArtView {
    PortArtView {
        capsule: has_text(entry.art.capsule.as_deref()),
        hero: has_text(entry.art.hero.as_deref()),
    }
}

fn project_link(entry: &CatalogEntry) -> Option<PortLink> {
    let project = entry.project.as_ref()?;
    let url = project.source_url()?;
    let label = [
        project.name.as_str(),
        project.repository.as_deref().unwrap_or(""),
    ]
    .into_iter()
    .map(str::trim)
    .find(|label| !label.is_empty())
    .unwrap_or(&entry.name)
    .to_owned();
    Some(PortLink { label, url })
}

fn has_text(value: Option<&str>) -> bool {
    value.is_some_and(|value| !value.trim().is_empty())
}

/// Turns upstream console ids (`ps4`) into the names the UI shows (`PlayStation 4`).
pub fn console_names(consoles: &[String]) -> Vec<String> {
    let mut names = Vec::new();
    for console in consoles {
        let trimmed = console.trim();
        if trimmed.is_empty() {
            continue;
        }
        let name = console_name(trimmed);
        if !names.contains(&name) {
            names.push(name);
        }
    }
    names
}

fn console_name(console: &str) -> String {
    let known = match console.to_ascii_lowercase().as_str() {
        "ps1" | "psx" | "playstation" => "PlayStation",
        "ps2" | "playstation2" => "PlayStation 2",
        "ps3" | "playstation3" => "PlayStation 3",
        "ps4" | "playstation4" => "PlayStation 4",
        "ps5" | "playstation5" => "PlayStation 5",
        "psp" => "PlayStation Portable",
        "psvita" | "psv" => "PlayStation Vita",
        "nes" => "NES",
        "snes" => "SNES",
        "n64" => "Nintendo 64",
        "gc" | "gamecube" => "GameCube",
        "wii" => "Wii",
        "wiiu" => "Wii U",
        "switch" => "Nintendo Switch",
        "gb" => "Game Boy",
        "gbc" => "Game Boy Color",
        "gba" => "Game Boy Advance",
        "nds" | "ds" => "Nintendo DS",
        "3ds" => "Nintendo 3DS",
        "xbox" => "Xbox",
        "xbox360" => "Xbox 360",
        "xboxone" => "Xbox One",
        "xboxseries" | "xboxseriesx" => "Xbox Series",
        "pc" | "windows" => "PC",
        "saturn" => "Sega Saturn",
        "dreamcast" => "Dreamcast",
        "genesis" | "megadrive" => "Sega Genesis",
        _ => "",
    };
    if !known.is_empty() {
        return known.to_owned();
    }
    let mut chars = console.chars();
    match chars.next() {
        Some(first) => first.to_uppercase().chain(chars).collect(),
        None => String::new(),
    }
}

fn installed_registration_keys(
    entries: &[CatalogEntry],
    installations: &[PortInstallation],
    jobs: &[PortJobRow],
    live: &HashSet<String>,
) -> HashMap<String, String> {
    let by_job: HashMap<&str, &PortInstallation> = installations
        .iter()
        .map(|installation| (installation.job_id.as_str(), installation))
        .collect();
    let mut installed = HashMap::new();
    // Jobs are newest first, so the first match is the installation PC ports should link to.
    for job in jobs {
        let Some(registration_id) = job.registration_id.as_deref() else {
            continue;
        };
        if !live.contains(registration_id) {
            continue;
        }
        let Some(installation) = by_job.get(job.id.as_str()) else {
            continue;
        };
        if installation.registration_id != registration_id {
            continue;
        }
        if !entries
            .iter()
            .any(|entry| entry.catalog_id == installation.catalog_id)
        {
            continue;
        }
        installed
            .entry(installation.catalog_id.clone())
            .or_insert_with(|| registration_key(registration_id));
    }
    installed
}

/// The UI contract names DRM-free registrations `drmfree:<id>` (the library provider's own keys
/// are `manual:<id>`; the app translates when a command selects one).
pub fn registration_key(registration_id: &str) -> String {
    format!("drmfree:{registration_id}")
}

fn provenance(
    installations: &[PortInstallation],
    jobs: &[PortJobRow],
) -> BTreeMap<String, PortInstallationView> {
    let by_job: HashMap<&str, &PortJobRow> =
        jobs.iter().map(|job| (job.id.as_str(), job)).collect();
    installations
        .iter()
        .map(|installation| {
            let job = by_job.get(installation.job_id.as_str()).copied();
            let key = registration_key(&installation.registration_id);
            let view = PortInstallationView {
                registration_key: key.clone(),
                catalog_id: installation.catalog_id.clone(),
                slug: installation.slug.clone(),
                port_name: installation.port_name.clone(),
                installed_version: installation.installed_version.clone(),
                install_folder: installation.install_folder.clone(),
                job_id: Some(installation.job_id.clone()),
                installed_at: job
                    .and_then(|job| job.finished_at.or(Some(job.updated_at)))
                    .map(|millis| millis.div_euclid(1000).max(0)),
            };
            (key, view)
        })
        .collect()
}

fn job_view(job: &PortJobRow, active: bool) -> PortJobView {
    let awaiting = matches!(job.phase, WorkerJobPhase::AwaitingExecutable);
    let (phase, outcome) = match &job.phase {
        WorkerJobPhase::Queued => (PortJobPhaseView::Queued, None),
        WorkerJobPhase::Resolving => (PortJobPhaseView::Resolving, None),
        WorkerJobPhase::Downloading => (PortJobPhaseView::Downloading, None),
        WorkerJobPhase::Verifying => (PortJobPhaseView::Verifying, None),
        WorkerJobPhase::Extracting => (PortJobPhaseView::Extracting, None),
        WorkerJobPhase::SuppliedFiles { .. } => (PortJobPhaseView::SuppliedFiles, None),
        WorkerJobPhase::Finalizing => (PortJobPhaseView::Finalizing, None),
        // The UI treats a job that only waits for an executable as a completed install whose
        // follow-up picker is still open; it has no `awaitingExecutable` phase of its own.
        WorkerJobPhase::AwaitingExecutable => {
            (PortJobPhaseView::Completed, Some(PortJobOutcome::Completed))
        }
        WorkerJobPhase::Registering => (PortJobPhaseView::Registering, None),
        WorkerJobPhase::Completed => (PortJobPhaseView::Completed, Some(PortJobOutcome::Completed)),
        WorkerJobPhase::Cancelling => (PortJobPhaseView::Cancelling, None),
        WorkerJobPhase::Cancelled => (PortJobPhaseView::Cancelled, Some(PortJobOutcome::Cancelled)),
        WorkerJobPhase::Failed { .. } => (PortJobPhaseView::Failed, Some(PortJobOutcome::Failed)),
        WorkerJobPhase::Interrupted { .. } => (
            PortJobPhaseView::Interrupted,
            Some(PortJobOutcome::Interrupted),
        ),
    };
    let failure = match &job.phase {
        WorkerJobPhase::Failed { reason } => Some(PortJobFailure {
            message: reason.clone(),
            tool_output: job.failure_output.clone(),
        }),
        WorkerJobPhase::Interrupted { reason } => Some(PortJobFailure {
            message: reason.clone(),
            tool_output: job.failure_output.clone(),
        }),
        _ => None,
    };
    PortJobView {
        job_id: job.id.clone(),
        catalog_id: job.catalog_id.clone(),
        slug: job.slug.clone(),
        name: job.port_name.clone(),
        phase,
        slot_id: match &job.phase {
            WorkerJobPhase::SuppliedFiles { slot, .. } => Some(slot.clone()),
            _ => None,
        },
        outcome,
        failure,
        interruptible: !job.phase.is_terminal() && !awaiting && active,
        retryable: matches!(
            job.phase,
            WorkerJobPhase::Failed { .. }
                | WorkerJobPhase::Cancelled
                | WorkerJobPhase::Interrupted { .. }
        ),
        needs_executable: awaiting,
        seen: job.seen,
        started_at: Some(job.created_at.div_euclid(1000).max(0)),
        finished_at: job.finished_at.map(|millis| millis.div_euclid(1000).max(0)),
    }
}

fn preferences_view(preferences: &PortPreferences) -> PortPreferencesView {
    PortPreferencesView {
        view: preferences.view,
        filters: PortFiltersView {
            consoles: preferences.consoles.clone(),
            guided: preferences.guided,
            verified: preferences.verified,
            installed: preferences.installed,
            platform: preferences.platform_filter,
        },
        last_parent_folder: preferences.last_parent.clone(),
        install_format: preferences.install_format,
        copy_search: copy_search_view(preferences),
    }
}

fn copy_search_view(preferences: &PortPreferences) -> CopySearchPreferencesView {
    let downloads = gamenode_platform::ports::copy_search::downloads_root();
    let stored = preferences
        .copy_search
        .clone()
        .unwrap_or_else(|| default_copy_search(downloads.clone()));
    CopySearchPreferencesView {
        enabled: stored.enabled,
        roots: stored
            .roots
            .into_iter()
            .map(|root| CopySearchRootView {
                suggested: downloads
                    .as_ref()
                    .is_some_and(|path| path.display().to_string() == root.path),
                path: root.path,
                enabled: root.enabled,
            })
            .collect(),
    }
}

/// The list shown before the player changes anything: the switch off and Downloads suggested.
fn default_copy_search(downloads: Option<PathBuf>) -> CopySearchPreferences {
    CopySearchPreferences {
        // On by default so the install dialog offers to scan the suggested folder without a
        // first visit to Settings; the switch turns it off and the search still runs on demand.
        enabled: true,
        roots: downloads
            .map(|path| {
                vec![CopySearchRoot {
                    path: path.display().to_string(),
                    enabled: true,
                }]
            })
            .unwrap_or_default(),
    }
}

/// Builds `ports_detail` and the facts the entry list should learn from it. The selected asset,
/// its checksum gate and its malware warning come from `platform` (design D10).
pub fn build_detail(
    entry: &CatalogEntry,
    detail: Option<&CatalogEntry>,
    releases: &[PortRelease],
    installed_version: Option<&str>,
    platform: gamenode_core::ports::view::PortPlatform,
    install_format: InstallFormatPreference,
    fallback: Option<&PortRelease>,
) -> (PortDetailView, EntryFacts) {
    let merged = detail.unwrap_or(entry);
    let mut releases = releases.to_vec();
    releases.sort_by_key(|release| std::cmp::Reverse(release.released_at));

    // A withdrawn release still opens the detail pane so it can explain the withdrawal; only
    // the install plan refuses it.
    let configured_version = merged
        .pinned_release
        .as_deref()
        .map(str::trim)
        .filter(|version| !version.is_empty())
        .map(str::to_owned)
        .or_else(|| {
            merged
                .verified
                .as_ref()
                .map(|release| release.version.clone())
        });
    let selected = select_release(merged, &releases, &merged.withdrawn)
        .ok()
        .or_else(|| {
            let version = configured_version.as_deref()?;
            releases
                .iter()
                .find(|release| release.version == version)
                .cloned()
        });
    let selected_view = selected
        .as_ref()
        .map(|release| release_view(merged, release, platform, install_format));
    let selected_asset = selected
        .as_ref()
        .and_then(|release| select_asset_for(platform, merged, release, install_format).ok());
    let selected_withdrawn = selected.as_ref().is_some_and(|release| {
        merged
            .withdrawn
            .iter()
            .any(|withdrawn| withdrawn.version == release.version)
    });
    let no_asset_reason = match (&selected, &selected_asset) {
        (None, _) | (_, Some(_)) => None,
        (Some(_), None) => Some(no_asset_reason(
            merged,
            selected.as_ref(),
            platform,
            install_format,
        )),
    };
    let withdrawal_reason = configured_version.as_deref().and_then(|version| {
        merged
            .withdrawn
            .iter()
            .find(|withdrawn| withdrawn.version == version)
            .map(|withdrawn| withdrawn.reason.clone())
            .filter(|reason| !reason.trim().is_empty())
    });
    let fallback_view = fallback
        .filter(|release| select_asset_for(platform, merged, release, install_format).is_ok())
        .map(|release| release_view(merged, release, platform, install_format));
    let update_available = update_available(
        merged,
        &releases,
        fallback,
        installed_version,
        platform,
        install_format,
    );
    let facts = EntryFacts {
        no_asset_reason,
        withdrawn: selected_withdrawn,
        fallback_release: fallback_view
            .as_ref()
            .map(|release| release.version.clone()),
    };
    let view = PortDetailView {
        catalog_id: merged.catalog_id.clone(),
        description: text(&merged.description),
        developer: merged
            .developer
            .as_ref()
            .map(|developer| developer.name.clone())
            .and_then(|name| text(&name)),
        license: text(merged.license.as_deref().unwrap_or_default()),
        project: project_link(merged),
        source: None,
        art: art_view(merged),
        edition: text(merged.edition.as_deref().unwrap_or_default()),
        requirements: setup_slots(merged),
        releases: releases
            .iter()
            .map(|release| release_view(merged, release, platform, install_format))
            .collect(),
        selected_release: selected_view,
        withdrawal_reason,
        update_available,
        no_asset_reason,
        fallback_release: fallback_view,
    };
    (view, facts)
}

fn no_asset_reason(
    entry: &CatalogEntry,
    release: Option<&PortRelease>,
    platform: gamenode_core::ports::view::PortPlatform,
    install_format: InstallFormatPreference,
) -> PortNoAssetReason {
    let Some(release) = release else {
        return PortNoAssetReason::NoWindowsAsset;
    };
    match select_asset_for(platform, entry, release, install_format) {
        Ok(_) => PortNoAssetReason::NoExecutable,
        Err(gamenode_core::ports::plan::PlanError::NoWindowsAsset) => {
            PortNoAssetReason::NoWindowsAsset
        }
        Err(gamenode_core::ports::plan::PlanError::NoLinuxAsset) => PortNoAssetReason::NoLinuxAsset,
        Err(gamenode_core::ports::plan::PlanError::NoHostArchitecture) => {
            PortNoAssetReason::NoHostArchitecture
        }
        Err(gamenode_core::ports::plan::PlanError::NoMatchingAsset { .. })
        | Err(gamenode_core::ports::plan::PlanError::NoChecksum) => PortNoAssetReason::MissingAsset,
        Err(gamenode_core::ports::plan::PlanError::UnknownAssetFormat { .. })
        | Err(gamenode_core::ports::plan::PlanError::UnsupportedFormat { .. }) => {
            PortNoAssetReason::InstallerOnly
        }
        Err(_) => PortNoAssetReason::MissingAsset,
    }
}

fn release_view(
    entry: &CatalogEntry,
    release: &PortRelease,
    platform: gamenode_core::ports::view::PortPlatform,
    install_format: InstallFormatPreference,
) -> PortReleaseView {
    let asset = select_asset_for(platform, entry, release, install_format).ok();
    let withdrawn = entry
        .withdrawn
        .iter()
        .any(|withdrawn| withdrawn.version == release.version);
    PortReleaseView {
        version: release.version.clone(),
        released_at: iso_date(release.released_at),
        verified: entry
            .verified
            .as_ref()
            .is_some_and(|verified| verified.version == release.version),
        withdrawn,
        asset_name: asset.as_ref().map(|asset| asset.filename.clone()),
        asset_format: asset.as_ref().and_then(normalized_format),
        size_bytes: asset.as_ref().map(|asset| asset.size),
        checksum_verified: asset
            .as_ref()
            .is_some_and(|asset| asset.verified_sha256().is_some()),
        requires_checksum_confirmation: asset.as_ref().is_some_and(|asset| {
            asset.verified_sha256().is_none() && asset.unverified_sha256().is_some()
        }),
        malware_flag: asset.as_ref().and_then(|asset| {
            asset
                .scan
                .as_ref()
                .filter(|scan| scan.verdict == gamenode_core::ports::catalog::ScanVerdict::Flagged)
                .map(|scan| {
                    scan.engines
                        .clone()
                        .filter(|engines| !engines.trim().is_empty())
                        .unwrap_or_else(|| "a malware scan flagged this file".to_owned())
                })
        }),
    }
}

/// Only the formats the UI knows leave the host; an installer or an archive the installer does
/// not handle reports no format and is explained by [`PortNoAssetReason::InstallerOnly`].
fn normalized_format(asset: &PortAsset) -> Option<String> {
    let format = asset.normalized_format().or_else(|| {
        asset
            .filename
            .rsplit_once('.')
            .map(|(_, extension)| extension.trim().to_ascii_lowercase())
            .filter(|extension| !extension.is_empty())
    })?;
    matches!(format.as_str(), "zip" | "7z" | "exe").then_some(format)
}

fn update_available(
    entry: &CatalogEntry,
    releases: &[PortRelease],
    fallback: Option<&PortRelease>,
    installed_version: Option<&str>,
    platform: gamenode_core::ports::view::PortPlatform,
    install_format: InstallFormatPreference,
) -> Option<PortReleaseView> {
    let installed_version = installed_version?.trim();
    entry.verified.as_ref()?;
    let mut candidates = releases.to_vec();
    if let Some(fallback) = fallback
        && !candidates
            .iter()
            .any(|release| release.version == fallback.version)
    {
        candidates.push(fallback.clone());
    }
    let selected = gamenode_core::ports::plan::select_release_for(
        platform,
        entry,
        &candidates,
        &entry.withdrawn,
    )
    .ok()?;
    if selected.version == installed_version {
        return None;
    }
    if let Some(installed) = candidates
        .iter()
        .find(|release| release.version == installed_version)
        && selected.released_at <= installed.released_at
    {
        return None;
    }
    Some(release_view(entry, &selected, platform, install_format))
}

fn text(value: &str) -> Option<String> {
    let trimmed = value.trim();
    (!trimmed.is_empty()).then(|| trimmed.to_owned())
}

/// Formats Unix milliseconds as the ISO-8601 calendar date the UI parses.
pub fn iso_date(millis: i64) -> Option<String> {
    if millis <= 0 {
        return None;
    }
    let days = millis.div_euclid(1000).div_euclid(86_400);
    let (year, month, day) = civil_from_days(days);
    Some(format!("{year:04}-{month:02}-{day:02}"))
}

/// Howard Hinnant's `civil_from_days`: days since 1970-01-01 to a proleptic Gregorian date.
fn civil_from_days(days: i64) -> (i64, u32, u32) {
    let z = days + 719_468;
    let era = if z >= 0 { z } else { z - 146_096 } / 146_097;
    let day_of_era = z - era * 146_097;
    let year_of_era =
        (day_of_era - day_of_era / 1460 + day_of_era / 36_524 - day_of_era / 146_096) / 365;
    let year = year_of_era + era * 400;
    let day_of_year = day_of_era - (365 * year_of_era + year_of_era / 4 - year_of_era / 100);
    let month_prime = (5 * day_of_year + 2) / 153;
    let day = day_of_year - (153 * month_prime + 2) / 5 + 1;
    let month = month_prime + if month_prime < 10 { 3 } else { -9 };
    let year = year + i64::from(month <= 2);
    (year, month as u32, day as u32)
}

/// Maps a worker progress phase to the `ports:progress` vocabulary.
pub fn progress_from_job(progress: gamenode_platform::ports::JobProgress) -> Option<PortProgress> {
    let phase = match &progress.phase {
        WorkerJobPhase::Downloading => PortProgressPhase::Downloading,
        WorkerJobPhase::Verifying => PortProgressPhase::Verifying,
        WorkerJobPhase::Extracting => PortProgressPhase::Extracting,
        WorkerJobPhase::Finalizing => PortProgressPhase::Finalizing,
        WorkerJobPhase::Registering => PortProgressPhase::Registering,
        WorkerJobPhase::SuppliedFiles { step, .. } => match step {
            SuppliedStep::Hashing => PortProgressPhase::Hashing,
            SuppliedStep::ExtractingPackage => PortProgressPhase::ExtractingPackage,
            SuppliedStep::Copying => PortProgressPhase::Copying,
        },
        _ => return None,
    };
    Some(PortProgress {
        job_id: progress.job_id,
        phase,
        slot_id: progress.slot,
        bytes_done: progress.done,
        bytes_total: progress.total,
    })
}

#[cfg(test)]
mod tests {
    use super::*;
    use gamenode_core::ports::catalog::{
        AcceptedHash, CatalogProject, HashAlgorithm, LauncherRecipe, PreferredExecutables,
        ReleaseScan, ScanVerdict, SetupFile, VerifiedRelease, WithdrawnRelease,
    };
    use gamenode_core::ports::view::{PortAvailability, PortPlatform};

    fn entry() -> CatalogEntry {
        CatalogEntry {
            catalog_id: "qcat_lantern".into(),
            slug: "bloodborne-pc".into(),
            name: "Bloodborne".into(),
            supported_os: vec!["windows".into()],
            consoles: vec!["ps4".into()],
            games: vec![gamenode_core::ports::catalog::CatalogGame {
                title: "Bloodborne".into(),
                ..Default::default()
            }],
            project: Some(CatalogProject {
                name: "Lantern Engine".into(),
                repository: Some("owner/lantern".into()),
                ..Default::default()
            }),
            verified: Some(VerifiedRelease {
                version: "v0.9.38".into(),
                released_at: 1_793_220_348_000,
                ..Default::default()
            }),
            launcher: LauncherRecipe {
                folder_name: Some("Bloodborne".into()),
                preferred_executables: PreferredExecutables {
                    windows: vec!["Bloodborne.exe".into()],
                    ..Default::default()
                },
                setup_files: vec![SetupFile {
                    id: "game".into(),
                    label: "Bloodborne (CUSA03173)".into(),
                    kind: SetupKind::Folder,
                    contains: vec!["eboot.bin".into()],
                    destination: Some("CUSA03173".into()),
                    accepted: vec![AcceptedHash {
                        algo: HashAlgorithm::Sha256,
                        value: "a".repeat(64),
                        label: Some("CUSA03173 01.09".into()),
                    }],
                    ..Default::default()
                }],
                ..Default::default()
            },
            ..Default::default()
        }
    }

    fn job(id: &str, phase: WorkerJobPhase) -> PortJobRow {
        PortJobRow {
            id: id.into(),
            catalog_id: "qcat_lantern".into(),
            slug: "bloodborne-pc".into(),
            port_name: "Bloodborne".into(),
            release_version: Some("v0.9.38".into()),
            install_folder: Some(r"D:\Ports\Bloodborne".into()),
            phase,
            created_paths: Vec::new(),
            registration_id: None,
            error: None,
            failure_output: None,
            seen: false,
            created_at: 1_793_220_348_123,
            updated_at: 1_793_220_400_999,
            finished_at: None,
        }
    }

    fn input<'a>(
        entries: &'a [CatalogEntry],
        jobs: &'a [PortJobRow],
        installations: &'a [PortInstallation],
        live: &'a HashSet<String>,
        active: &'a HashSet<String>,
    ) -> ViewInput<'a> {
        input_on(
            gamenode_core::ports::view::PortPlatform::Windows,
            entries,
            jobs,
            installations,
            live,
            active,
        )
    }

    fn input_on<'a>(
        platform: gamenode_core::ports::view::PortPlatform,
        entries: &'a [CatalogEntry],
        jobs: &'a [PortJobRow],
        installations: &'a [PortInstallation],
        live: &'a HashSet<String>,
        active: &'a HashSet<String>,
    ) -> ViewInput<'a> {
        static STATUS: std::sync::OnceLock<CatalogStatus> = std::sync::OnceLock::new();
        static PREFERENCES: std::sync::OnceLock<PortPreferences> = std::sync::OnceLock::new();
        static FACTS: std::sync::OnceLock<HashMap<String, EntryFacts>> = std::sync::OnceLock::new();
        let status = STATUS.get_or_init(|| CatalogStatus {
            state: CatalogState::Ready,
            fetched_at: Some(1_793_220_348_000),
            entry_count: 1,
            error: None,
        });
        let preferences = PREFERENCES.get_or_init(PortPreferences::default);
        let facts = FACTS.get_or_init(HashMap::new);
        ViewInput {
            status: status.clone(),
            entries,
            jobs,
            installations,
            live_registrations: live,
            preferences,
            facts,
            active_jobs: active,
            platform,
        }
    }

    #[test]
    fn fetched_at_is_milliseconds_in_the_worker_and_seconds_in_the_contract() {
        let status = catalog_status(CatalogStatus {
            state: CatalogState::Ready,
            fetched_at: Some(1_793_220_348_999),
            entry_count: 7,
            error: None,
        });
        assert_eq!(status.fetched_at, Some(1_793_220_348));
        assert_eq!(status.entry_count, 7);
        assert_eq!(status.state, PortCatalogState::Ready);
    }

    #[test]
    fn entries_carry_console_names_slots_and_the_project_link() {
        let entries = [entry()];
        let live = HashSet::new();
        let active = HashSet::new();
        let view = build(input(&entries, &[], &[], &live, &active));
        let entry = &view.entries[0];
        assert_eq!(entry.consoles, vec!["PlayStation 4"]);
        assert_eq!(entry.version.as_deref(), Some("v0.9.38"));
        assert!(entry.installable);
        assert_eq!(entry.requirements[0].root, Some(PortPlacementRoot::Game));
        assert_eq!(
            entry.requirements[0].destination.as_deref(),
            Some("CUSA03173")
        );
        assert_eq!(entry.requirements[0].accepted_labels, ["CUSA03173 01.09"]);
        assert_eq!(
            entry.project.as_ref().map(|link| link.url.as_str()),
            Some("https://github.com/owner/lantern")
        );
        assert!(!entry.art.capsule);
    }

    #[test]
    fn linux_lists_linux_only_entries_and_windows_does_not() {
        use gamenode_core::ports::view::PortPlatform;

        let mut native = entry();
        native.catalog_id = "qcat_native".into();
        native.slug = "native".into();
        native.name = "Native".into();
        native.supported_os = vec!["linux".into()];
        let entries = [native, entry()];
        let live = HashSet::new();
        let active = HashSet::new();

        let view = build(input_on(
            PortPlatform::Linux,
            &entries,
            &[],
            &[],
            &live,
            &active,
        ));
        let ids = view
            .entries
            .iter()
            .map(|entry| entry.catalog_id.as_str())
            .collect::<Vec<_>>();
        assert_eq!(ids, ["qcat_native", "qcat_lantern"]);
        // A Windows-only entry stays listed on Linux so the pane can explain why it is blocked.
        assert_eq!(
            view.entries[1].install_block_reason,
            Some(PortInstallBlockReason::WindowsOnly)
        );

        let view = build(input_on(
            PortPlatform::Windows,
            &entries,
            &[],
            &[],
            &live,
            &active,
        ));
        let ids = view
            .entries
            .iter()
            .map(|entry| entry.catalog_id.as_str())
            .collect::<Vec<_>>();
        assert_eq!(ids, ["qcat_lantern"]);
    }

    #[test]
    fn withdrawn_and_no_asset_entries_are_not_installable() {
        let mut withdrawn = entry();
        withdrawn.withdrawn.push(WithdrawnRelease {
            version: "v0.9.38".into(),
            reason: "unsafe".into(),
            at: 0,
        });
        let facts = EntryFacts {
            no_asset_reason: Some(PortNoAssetReason::InstallerOnly),
            withdrawn: false,
            fallback_release: None,
        };
        let view = entry_view(
            &withdrawn,
            None,
            Some(&EntryFacts::default()),
            gamenode_core::ports::view::PortPlatform::Windows,
        );
        assert_eq!(
            view.install_block_reason,
            Some(PortInstallBlockReason::Withdrawn)
        );
        assert!(!view.installable);
        let view = entry_view(
            &entry(),
            None,
            Some(&facts),
            gamenode_core::ports::view::PortPlatform::Windows,
        );
        assert_eq!(
            view.install_block_reason,
            Some(PortInstallBlockReason::InstallerOnly)
        );
        assert!(!view.has_windows_asset);
    }

    #[test]
    fn awaiting_an_executable_reads_as_a_completed_install_that_needs_one() {
        let jobs = [job("job-1", WorkerJobPhase::AwaitingExecutable)];
        let live = HashSet::new();
        let active: HashSet<String> = ["job-1".to_owned()].into_iter().collect();
        let view = build(input(&[], &jobs, &[], &live, &active));
        let job = &view.jobs[0];
        assert_eq!(job.phase, PortJobPhaseView::Completed);
        assert_eq!(job.outcome, Some(PortJobOutcome::Completed));
        assert!(job.needs_executable);
        assert!(!job.interruptible);
        assert_eq!(view.unseen_count, 1);
        let json = serde_json::to_value(job).unwrap();
        assert_eq!(json["startedAt"], 1_793_220_348_i64);
    }

    #[test]
    fn the_unseen_count_excludes_seen_and_cancelled_jobs_and_includes_running_ones() {
        let mut running = job("run", WorkerJobPhase::Downloading);
        running.seen = false;
        let mut seen = job("seen", WorkerJobPhase::Completed);
        seen.seen = true;
        let mut failed = job(
            "failed",
            WorkerJobPhase::Failed {
                reason: "boom".into(),
            },
        );
        failed.seen = false;
        let mut cancelled = job("cancelled", WorkerJobPhase::Cancelled);
        cancelled.seen = false;
        let jobs = [running, seen, failed, cancelled];
        let live = HashSet::new();
        let active: HashSet<String> = ["run".to_owned()].into_iter().collect();
        let view = build(input(&[], &jobs, &[], &live, &active));
        assert_eq!(view.unseen_count, 2);
    }

    #[test]
    fn a_live_registration_links_the_entry_to_its_provenance() {
        let entries = [entry()];
        let installation = PortInstallation {
            registration_id: "reg-1".into(),
            catalog_id: "qcat_lantern".into(),
            slug: "bloodborne-pc".into(),
            port_name: "Bloodborne".into(),
            installed_version: "v0.9.38".into(),
            install_folder: r"D:\Ports\Bloodborne".into(),
            environment: BTreeMap::new(),
            job_id: "job-1".into(),
        };
        let mut completed = job("job-1", WorkerJobPhase::Completed);
        completed.registration_id = Some("reg-1".into());
        completed.finished_at = Some(1_793_220_500_000);
        let installations = [installation];
        let live: HashSet<String> = ["reg-1".to_owned()].into_iter().collect();
        let active = HashSet::new();
        let view = build(input(
            &entries,
            &[completed],
            &installations,
            &live,
            &active,
        ));
        assert_eq!(
            view.entries[0].installed_registration_key.as_deref(),
            Some("drmfree:reg-1")
        );
        let provenance = &view.provenance["drmfree:reg-1"];
        assert_eq!(provenance.install_folder, r"D:\Ports\Bloodborne");
        assert_eq!(provenance.installed_at, Some(1_793_220_500));

        let gone = HashSet::new();
        let view = build(input(&entries, &[], &installations, &gone, &active));
        assert_eq!(view.entries[0].installed_registration_key, None);
        assert!(view.provenance.contains_key("drmfree:reg-1"));
    }

    #[test]
    fn detail_picks_the_verified_release_and_its_windows_asset() {
        let entry = entry();
        let release = PortRelease {
            release_id: "rel".into(),
            version: "v0.9.38".into(),
            released_at: 1_793_220_348_000,
            assets: vec![PortAsset {
                id: "win".into(),
                url: "https://example.com/port.zip".into(),
                filename: "bloodborne-windows.zip".into(),
                os: Some("windows".into()),
                architecture: Some("x86_64".into()),
                format: Some("zip".into()),
                size: 100,
                checksum: Some(format!("sha256:{}", "b".repeat(64))),
                ..Default::default()
            }],
            ..Default::default()
        };
        let (detail, facts) = build_detail(
            &entry,
            None,
            &[release],
            None,
            PortPlatform::Windows,
            InstallFormatPreference::Automatic,
            None,
        );
        assert_eq!(facts, EntryFacts::default());
        let selected = detail.selected_release.expect("selected");
        assert_eq!(selected.version, "v0.9.38");
        assert_eq!(
            selected.asset_name.as_deref(),
            Some("bloodborne-windows.zip")
        );
        assert_eq!(selected.size_bytes, Some(100));
        assert!(selected.checksum_verified);
        assert!(!selected.requires_checksum_confirmation);
        assert_eq!(
            detail.releases[0].released_at.as_deref(),
            Some("2026-10-28")
        );
    }

    #[test]
    fn the_detail_shows_the_overlay_edition_note() {
        let mut entry = entry();
        entry.edition = Some("Needs your own God of War (USA) ISO.".into());
        let (detail, _) = build_detail(
            &entry,
            None,
            &[],
            None,
            PortPlatform::Windows,
            InstallFormatPreference::Automatic,
            None,
        );
        assert_eq!(
            detail.edition.as_deref(),
            Some("Needs your own God of War (USA) ISO.")
        );

        // A blank note is not shown, so the pane does not render an empty paragraph.
        entry.edition = Some("   ".into());
        let (detail, _) = build_detail(
            &entry,
            None,
            &[],
            None,
            PortPlatform::Windows,
            InstallFormatPreference::Automatic,
            None,
        );
        assert_eq!(detail.edition, None);
    }

    #[test]
    fn an_installer_only_asset_turns_install_off_after_detail() {
        let entry = entry();
        let release = PortRelease {
            release_id: "rel".into(),
            version: "v0.9.38".into(),
            released_at: 1,
            assets: vec![PortAsset {
                id: "win".into(),
                url: "https://example.com/setup.exe".into(),
                filename: "setup.msi".into(),
                os: Some("windows".into()),
                format: Some("msi".into()),
                size: 1,
                checksum: Some(format!("sha256:{}", "c".repeat(64))),
                ..Default::default()
            }],
            ..Default::default()
        };
        let (detail, facts) = build_detail(
            &entry,
            None,
            &[release],
            None,
            PortPlatform::Windows,
            InstallFormatPreference::Automatic,
            None,
        );
        assert_eq!(
            facts.no_asset_reason,
            Some(PortNoAssetReason::InstallerOnly)
        );
        assert_eq!(
            detail.no_asset_reason,
            Some(PortNoAssetReason::InstallerOnly)
        );
    }

    #[test]
    fn the_detail_reads_the_asset_of_its_platform() {
        let entry = entry();
        let windows = PortAsset {
            id: "win".into(),
            url: "https://example.com/port-windows.zip".into(),
            filename: "port-windows.zip".into(),
            os: Some("windows".into()),
            format: Some("zip".into()),
            size: 10,
            checksum: Some(format!("sha256:{}", "b".repeat(64))),
            scan: Some(ReleaseScan {
                verdict: ScanVerdict::Flagged,
                engines: Some("Trojan.Win32.MockPort".into()),
                url: None,
            }),
            ..Default::default()
        };
        let linux = PortAsset {
            id: "linux".into(),
            url: "https://example.com/port-linux.appimage".into(),
            filename: "port-linux.appimage".into(),
            os: Some("linux".into()),
            format: Some("appimage".into()),
            size: 20,
            checksum: Some(format!("sha256:{}", "d".repeat(64))),
            ..Default::default()
        };
        let release = |assets: Vec<PortAsset>| PortRelease {
            release_id: "rel".into(),
            version: "v0.9.38".into(),
            released_at: 1_793_220_348_000,
            assets,
            ..Default::default()
        };

        // A flagged Windows file must not raise the Linux malware gate.
        let (detail, _) = build_detail(
            &entry,
            None,
            &[release(vec![windows.clone(), linux.clone()])],
            None,
            PortPlatform::Linux,
            InstallFormatPreference::Automatic,
            None,
        );
        let selected = detail.selected_release.expect("selected");
        assert_eq!(selected.asset_name.as_deref(), Some("port-linux.appimage"));
        assert_eq!(selected.malware_flag, None);
        let (detail, _) = build_detail(
            &entry,
            None,
            &[release(vec![windows.clone(), linux.clone()])],
            None,
            PortPlatform::Windows,
            InstallFormatPreference::Automatic,
            None,
        );
        let selected = detail.selected_release.expect("selected");
        assert_eq!(selected.asset_name.as_deref(), Some("port-windows.zip"));
        assert_eq!(
            selected.malware_flag.as_deref(),
            Some("Trojan.Win32.MockPort")
        );

        // The reverse: a flagged Linux file must not raise the Windows gate.
        let mut flagged_linux = linux;
        flagged_linux.scan = Some(ReleaseScan {
            verdict: ScanVerdict::Flagged,
            engines: None,
            url: None,
        });
        let mut clean_windows = windows;
        clean_windows.scan = None;
        let assets = vec![clean_windows, flagged_linux];
        let (detail, _) = build_detail(
            &entry,
            None,
            &[release(assets.clone())],
            None,
            PortPlatform::Windows,
            InstallFormatPreference::Automatic,
            None,
        );
        assert_eq!(
            detail
                .selected_release
                .expect("selected")
                .malware_flag
                .as_deref(),
            None
        );
        let (detail, _) = build_detail(
            &entry,
            None,
            &[release(assets)],
            None,
            PortPlatform::Linux,
            InstallFormatPreference::Automatic,
            None,
        );
        assert_eq!(
            detail
                .selected_release
                .expect("selected")
                .malware_flag
                .as_deref(),
            Some("a malware scan flagged this file")
        );
    }

    #[test]
    fn the_detail_and_the_plan_name_the_same_preferred_asset() {
        use gamenode_core::ports::plan::{InstallPlanRequest, plan_install};
        let mut entry = entry();
        entry.supported_os = vec!["linux".into()];
        entry.launcher.setup_files.clear();
        entry.launcher.preferred_executables = PreferredExecutables::default();
        let release = PortRelease {
            release_id: "rel".into(),
            version: "v0.9.38".into(),
            released_at: 1_793_220_348_000,
            assets: vec![
                PortAsset {
                    id: "tar".into(),
                    url: "https://example.com/port-linux.tar.gz".into(),
                    filename: "port-linux-x86_64.tar.gz".into(),
                    os: Some("linux".into()),
                    architecture: Some("x86_64".into()),
                    format: Some("tar.gz".into()),
                    size: 10,
                    checksum: Some(format!("sha256:{}", "a".repeat(64))),
                    ..PortAsset::default()
                },
                PortAsset {
                    id: "appimage".into(),
                    url: "https://example.com/port-linux.AppImage".into(),
                    filename: "port-linux-x86_64.AppImage".into(),
                    os: Some("linux".into()),
                    architecture: Some("x86_64".into()),
                    format: Some("appimage".into()),
                    size: 20,
                    checksum: Some(format!("sha256:{}", "b".repeat(64))),
                    ..PortAsset::default()
                },
            ],
            ..PortRelease::default()
        };
        let (detail, _) = build_detail(
            &entry,
            None,
            std::slice::from_ref(&release),
            None,
            PortPlatform::Linux,
            InstallFormatPreference::AppImage,
            None,
        );
        assert_eq!(
            detail
                .selected_release
                .expect("selected")
                .asset_name
                .as_deref(),
            Some("port-linux-x86_64.AppImage")
        );
        let request = InstallPlanRequest {
            platform: PortPlatform::Linux,
            install_format: InstallFormatPreference::AppImage,
            entry: entry.clone(),
            releases: vec![release],
            withdrawn: Vec::new(),
            parent: "/tmp/ports".into(),
            job_id: "job-1".into(),
            target_empty: true,
            free_space: 1_000_000,
            library_roots: Vec::new(),
            supplied: Vec::new(),
            supplied_bytes: 0,
            confirmed_risk: false,
        };
        let plan = plan_install(&request).expect("a plan");
        assert_eq!(plan.asset.id, "appimage");
        assert_eq!(plan.asset.filename, "port-linux-x86_64.AppImage");
    }

    #[test]
    fn the_detail_offers_a_bundled_fallback_when_the_verified_release_has_no_linux_asset() {
        let entry = CatalogEntry {
            catalog_id: "qcat_astro".into(),
            slug: "astro".into(),
            name: "Astro Bot".into(),
            supported_os: vec!["windows".into(), "linux".into()],
            verified: Some(VerifiedRelease {
                version: "v1.2.30".into(),
                released_at: 1,
                ..VerifiedRelease::default()
            }),
            launcher: LauncherRecipe {
                folder_name: Some("Astro".into()),
                ..LauncherRecipe::default()
            },
            ..CatalogEntry::default()
        };
        let primary = PortRelease {
            release_id: "rel".into(),
            version: "v1.2.30".into(),
            released_at: 1,
            assets: vec![PortAsset {
                id: "win".into(),
                url: "https://example.com/astro-windows.zip".into(),
                filename: "Astro-windows.zip".into(),
                os: Some("windows".into()),
                format: Some("zip".into()),
                size: 10,
                checksum: Some(format!("sha256:{}", "b".repeat(64))),
                ..PortAsset::default()
            }],
            ..PortRelease::default()
        };
        let fallback = PortRelease {
            release_id: "fallback".into(),
            version: "v1.2.33".into(),
            released_at: 3,
            assets: vec![PortAsset {
                id: "linux".into(),
                url: "https://example.com/astro-linux.tar.gz".into(),
                filename: "Astro-Linux-x64.tar.gz".into(),
                os: Some("linux".into()),
                architecture: Some("x86_64".into()),
                format: Some("tar.gz".into()),
                size: 20,
                checksum: Some(format!("sha256:{}", "c".repeat(64))),
                ..PortAsset::default()
            }],
            ..PortRelease::default()
        };

        let (detail, facts) = build_detail(
            &entry,
            None,
            &[primary],
            None,
            PortPlatform::Linux,
            InstallFormatPreference::Automatic,
            Some(&fallback),
        );
        assert_eq!(facts.no_asset_reason, Some(PortNoAssetReason::NoLinuxAsset));
        assert_eq!(facts.fallback_release.as_deref(), Some("v1.2.33"));
        assert_eq!(
            detail
                .fallback_release
                .as_ref()
                .map(|release| release.version.as_str()),
            Some("v1.2.33")
        );
        assert_eq!(
            detail.no_asset_reason,
            Some(PortNoAssetReason::NoLinuxAsset)
        );
    }

    #[test]
    fn the_bundled_astro_fallback_unblocks_the_entry() {
        let fallbacks = gamenode_core::ports::fallback::FallbackReleases::parse(
            gamenode_core::ports::fallback::BUNDLED,
        )
        .expect("the bundled fallbacks parse");
        let fallback = fallbacks
            .release("qcat_fee39b0e-f110-472d-a917-719a4bc21f2d")
            .expect("the Astro Bot fallback is bundled");
        let entry = CatalogEntry {
            catalog_id: "qcat_fee39b0e-f110-472d-a917-719a4bc21f2d".into(),
            slug: "astro-bot-astro-bot-pc-port-astrohybrid".into(),
            name: "Astro Bot".into(),
            supported_os: vec!["windows".into(), "linux".into()],
            verified: Some(VerifiedRelease {
                version: "v1.2.30".into(),
                released_at: 1,
                ..VerifiedRelease::default()
            }),
            launcher: LauncherRecipe {
                folder_name: Some("Astro".into()),
                ..LauncherRecipe::default()
            },
            ..CatalogEntry::default()
        };
        let primary = PortRelease {
            release_id: "rel".into(),
            version: "v1.2.30".into(),
            released_at: 1,
            assets: vec![PortAsset {
                id: "win".into(),
                url: "https://example.com/astro-windows.zip".into(),
                filename: "Astro-windows.zip".into(),
                os: Some("windows".into()),
                format: Some("zip".into()),
                size: 10,
                checksum: Some(format!("sha256:{}", "b".repeat(64))),
                ..PortAsset::default()
            }],
            ..PortRelease::default()
        };

        let (detail, facts) = build_detail(
            &entry,
            None,
            &[primary],
            None,
            PortPlatform::Linux,
            InstallFormatPreference::Automatic,
            Some(&fallback),
        );
        assert_eq!(facts.fallback_release.as_deref(), Some("v1.2.33"));
        assert_eq!(
            detail
                .fallback_release
                .as_ref()
                .map(|release| release.version.as_str()),
            Some("v1.2.33")
        );
        let view = entry_view(&entry, None, Some(&facts), PortPlatform::Linux);
        assert!(view.installable);
        assert_eq!(view.unverified_release_version.as_deref(), Some("v1.2.33"));
    }

    #[test]
    fn a_newer_verified_release_is_offered_as_an_update() {
        let entry = entry();
        let newer = PortRelease {
            release_id: "new".into(),
            version: "v0.9.40".into(),
            released_at: 2,
            ..Default::default()
        };
        let older = PortRelease {
            release_id: "old".into(),
            version: "v0.9.38".into(),
            released_at: 1,
            ..Default::default()
        };
        let mut entry = entry;
        entry.verified = Some(VerifiedRelease {
            version: "v0.9.40".into(),
            ..Default::default()
        });
        let (detail, _) = build_detail(
            &entry,
            None,
            &[newer, older],
            Some("v0.9.38"),
            PortPlatform::Windows,
            InstallFormatPreference::Automatic,
            None,
        );
        assert_eq!(
            detail.update_available.map(|release| release.version),
            Some("v0.9.40".to_owned())
        );
    }

    #[test]
    fn a_withdrawn_release_still_explains_itself_in_the_detail_pane() {
        let mut entry = entry();
        entry.withdrawn.push(WithdrawnRelease {
            version: "v0.9.38".into(),
            reason: "the author pulled it".into(),
            at: 1,
        });
        let release = PortRelease {
            release_id: "rel".into(),
            version: "v0.9.38".into(),
            released_at: 1_793_220_348_000,
            assets: vec![PortAsset {
                id: "win".into(),
                url: "https://example.com/port.zip".into(),
                filename: "bloodborne-windows.zip".into(),
                os: Some("windows".into()),
                format: Some("zip".into()),
                size: 10,
                checksum: Some(format!("sha256:{}", "d".repeat(64))),
                ..Default::default()
            }],
            ..Default::default()
        };
        let (detail, facts) = build_detail(
            &entry,
            None,
            &[release],
            None,
            PortPlatform::Windows,
            InstallFormatPreference::Automatic,
            None,
        );
        assert!(facts.withdrawn);
        assert_eq!(
            detail.withdrawal_reason.as_deref(),
            Some("the author pulled it")
        );
        assert_eq!(
            detail
                .selected_release
                .as_ref()
                .map(|release| (release.version.as_str(), release.withdrawn)),
            Some(("v0.9.38", true))
        );
        let view = entry_view(
            &entry,
            None,
            Some(&facts),
            gamenode_core::ports::view::PortPlatform::Windows,
        );
        assert!(!view.installable);
        assert_eq!(
            view.install_block_reason,
            Some(PortInstallBlockReason::Withdrawn)
        );
    }

    #[test]
    fn linux_per_platform_install_availability() {
        use gamenode_core::ports::view::PortPlatform;

        // The fixture declares Windows only.
        let view = entry_view(
            &entry(),
            None,
            Some(&EntryFacts::default()),
            PortPlatform::Windows,
        );
        assert!(view.installable);
        assert_eq!(view.install_block_reason, None);

        let view = entry_view(
            &entry(),
            None,
            Some(&EntryFacts::default()),
            PortPlatform::Linux,
        );
        assert!(!view.installable);
        assert_eq!(
            view.install_block_reason,
            Some(PortInstallBlockReason::WindowsOnly)
        );

        // A reviewed native Linux entry with its asset is installable now that 2.7 has a picker.
        let mut native = entry();
        native.supported_os = vec!["linux".into()];
        native.linux_reviewed = true;
        let view = entry_view(
            &native,
            None,
            Some(&EntryFacts::default()),
            PortPlatform::Linux,
        );
        assert!(view.installable);
        assert_eq!(view.install_block_reason, None);
    }

    #[test]
    fn linux_is_declared_until_the_release_details_load() {
        let mut native = entry();
        native.supported_os = vec!["linux".into()];
        native.linux_reviewed = true;

        let view = entry_view(&native, None, None, PortPlatform::Linux);
        assert_eq!(view.availability, PortAvailability::Declared);
        assert!(!view.installable);
        assert_eq!(view.install_block_reason, None);

        let view = entry_view(
            &native,
            None,
            Some(&EntryFacts::default()),
            PortPlatform::Linux,
        );
        assert_eq!(view.availability, PortAvailability::Native);
        assert!(view.installable);
        assert_eq!(view.install_block_reason, None);
    }

    #[test]
    fn a_declared_linux_entry_without_a_linux_asset_is_blocked() {
        let mut native = entry();
        native.supported_os = vec!["linux".into()];
        let facts = EntryFacts {
            no_asset_reason: Some(PortNoAssetReason::NoLinuxAsset),
            withdrawn: false,
            fallback_release: None,
        };

        let view = entry_view(&native, None, Some(&facts), PortPlatform::Linux);
        assert_eq!(view.availability, PortAvailability::Blocked);
        assert_eq!(
            view.install_block_reason,
            Some(PortInstallBlockReason::NoLinuxAsset)
        );
        assert!(!view.installable);
    }

    #[test]
    fn a_bundled_fallback_unblocks_a_linux_entry() {
        let mut native = entry();
        native.supported_os = vec!["linux".into()];
        let facts = EntryFacts {
            no_asset_reason: Some(PortNoAssetReason::NoLinuxAsset),
            withdrawn: false,
            fallback_release: Some("v1.2.33".into()),
        };
        let view = entry_view(&native, None, Some(&facts), PortPlatform::Linux);
        assert!(view.installable);
        assert_eq!(view.unverified_release_version.as_deref(), Some("v1.2.33"));
        assert_eq!(view.install_block_reason, None);
    }

    #[test]
    fn windows_stays_optimistic_before_the_details_load() {
        let view = entry_view(&entry(), None, None, PortPlatform::Windows);
        assert!(view.installable);
        assert_eq!(view.availability, PortAvailability::Native);
        assert_eq!(view.install_block_reason, None);
    }

    #[test]
    fn a_guided_linux_recipe_needs_no_review_and_a_package_only_slot_is_blocked() {
        let mut guided = entry();
        guided.supported_os = vec!["linux".into()];
        guided.linux_reviewed = false;

        let view = entry_view(
            &guided,
            None,
            Some(&EntryFacts::default()),
            PortPlatform::Linux,
        );
        assert!(
            view.installable,
            "a direct-folder recipe installs without a per-recipe review"
        );
        assert_eq!(view.install_block_reason, None);

        guided.launcher.setup_files[0].packages_only = true;
        let view = entry_view(
            &guided,
            None,
            Some(&EntryFacts::default()),
            PortPlatform::Linux,
        );
        assert_eq!(view.availability, PortAvailability::Blocked);
        assert_eq!(
            view.install_block_reason,
            Some(PortInstallBlockReason::ConsoleExtraction)
        );
    }

    #[test]
    fn an_installed_linux_entry_stays_native_after_a_catalog_reload() {
        let mut native = entry();
        native.supported_os = vec!["linux".into()];
        let view = entry_view(
            &native,
            Some("drmfree:reg-1".into()),
            None,
            PortPlatform::Linux,
        );
        assert_eq!(view.availability, PortAvailability::Native);
        assert_eq!(
            view.installed_registration_key.as_deref(),
            Some("drmfree:reg-1")
        );
    }

    #[test]
    fn iso_dates_follow_the_gregorian_calendar() {
        assert_eq!(iso_date(0), None);
        assert_eq!(iso_date(1_700_000_000_000).as_deref(), Some("2023-11-14"));
        assert_eq!(iso_date(1_793_220_348_000).as_deref(), Some("2026-10-28"));
        assert_eq!(iso_date(951_782_400_000).as_deref(), Some("2000-02-29"));
    }

    #[test]
    fn progress_phases_use_the_ui_vocabulary() {
        let progress = gamenode_platform::ports::JobProgress {
            job_id: "job".into(),
            phase: WorkerJobPhase::SuppliedFiles {
                slot: "game".into(),
                step: SuppliedStep::Copying,
            },
            slot: Some("game".into()),
            done: 5,
            total: 10,
        };
        let view = progress_from_job(progress).expect("mapped");
        assert_eq!(view.phase, PortProgressPhase::Copying);
        assert_eq!(view.job_id, "job");
        assert_eq!(view.bytes_done, 5);
        let queued = gamenode_platform::ports::JobProgress {
            job_id: "job".into(),
            phase: WorkerJobPhase::Queued,
            slot: None,
            done: 0,
            total: 0,
        };
        assert!(progress_from_job(queued).is_none());
    }

    #[test]
    fn the_default_copy_search_is_on_and_suggests_downloads() {
        let default = default_copy_search(Some(PathBuf::from("/home/player/Downloads")));
        assert!(default.enabled);
        assert_eq!(default.roots.len(), 1);
        assert_eq!(default.roots[0].path, "/home/player/Downloads");
        assert!(default.roots[0].enabled);
        assert!(default_copy_search(None).roots.is_empty());
    }

    #[test]
    fn the_preferences_view_reports_the_install_format_and_the_resolved_search() {
        let preferences = PortPreferences {
            install_format: InstallFormatPreference::Archive,
            copy_search: Some(CopySearchPreferences {
                enabled: true,
                roots: vec![CopySearchRoot {
                    path: "/games".into(),
                    enabled: true,
                }],
            }),
            ..PortPreferences::default()
        };
        let view = preferences_view(&preferences);
        assert_eq!(view.install_format, InstallFormatPreference::Archive);
        assert!(view.copy_search.enabled);
        assert_eq!(view.copy_search.roots[0].path, "/games");

        let empty = preferences_view(&PortPreferences::default());
        assert_eq!(empty.install_format, InstallFormatPreference::Automatic);
        assert!(empty.copy_search.enabled);
    }
}
