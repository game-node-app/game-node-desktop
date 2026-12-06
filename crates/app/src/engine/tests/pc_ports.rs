//! App wiring tests: blocking work runs on workers, the snapshot carries `PortsView`, progress
//! ticks never republish it, and a removed port keeps its files and provenance.

use std::sync::atomic::{AtomicI64, AtomicUsize, Ordering};
use std::sync::{Arc, Condvar, Mutex};
use std::time::{Duration, Instant};

use crate::plugin_host::{
    provider::Completion,
    runtime::{Observer, ProviderRuntime},
};
use gamenode_core::drm_free::{LocalGameStore, Registration};
use gamenode_core::ports::StorageError;
use gamenode_core::ports::catalog::{
    CatalogArt, CatalogEntry, CatalogProject, CatalogSnapshot, LauncherRecipe, PortAsset,
    PortRelease, PreferredExecutables, SetupFile, SetupKind, VerifiedRelease,
};
use gamenode_core::ports::job::PortJobPhase;
use gamenode_core::ports::matching::PortMatchInput;
use gamenode_core::ports::plan::PortInstallPlan;
use gamenode_core::ports::store::{
    CopySearchPreferences, CopySearchRoot, PortInstallation, PortJobResume, PortJobRow,
    PortOverlayRow, PortPreferences, PortStore, PortViewMode,
};
use gamenode_core::ports::view::{
    CopySearchReason, PortCatalogState, PortProgress, PortProgressPhase, PortsView,
};
use gamenode_platform::db::SqliteSettingsStore;
use gamenode_platform::ports::catalog_worker::{CatalogSource, Clock};
use gamenode_platform::ports::job_runner::{InstallJobRequest, JobError};
use gamenode_platform::ports::overlay_source::{FetchedOverlay, OverlayFetcher};
use gamenode_platform::ports::quiver::QuiverError;
use gamenode_plugin_protocol::{models, proto::ProviderOperation};
use tonic::Status;

use crate::engine::pc_ports::{
    InstallRunner, PortAcceptCopyRequest, PortCopySearchRequest, PortFiltersPatch,
    PortInstallRequest, PortPickSuppliedRequest, PortPreferencesPatch, PortSuppliedPickKind,
    PortSuppliedStatus, PortsError, PortsEvent, PortsService, PortsServiceConfig,
};

use super::{FakeApi, FakeCreds, harness};

struct FakeCatalog {
    entries: Vec<CatalogEntry>,
    detail: Option<CatalogEntry>,
    releases: Vec<PortRelease>,
    gate: Arc<Gate>,
    detail_calls: Arc<AtomicUsize>,
}

impl FakeCatalog {
    fn new(
        entries: Vec<CatalogEntry>,
        detail: Option<CatalogEntry>,
        releases: Vec<PortRelease>,
    ) -> Self {
        Self {
            entries,
            detail,
            releases,
            gate: Arc::new(Gate::open()),
            detail_calls: Arc::new(AtomicUsize::new(0)),
        }
    }

    fn detail_calls(&self) -> usize {
        self.detail_calls.load(Ordering::SeqCst)
    }
}

impl CatalogSource for FakeCatalog {
    fn listing(&self) -> Result<Vec<CatalogEntry>, QuiverError> {
        self.gate.wait();
        Ok(self.entries.clone())
    }
    fn detail(&self, _slug: &str) -> Result<CatalogEntry, QuiverError> {
        self.detail_calls.fetch_add(1, Ordering::SeqCst);
        self.detail.clone().ok_or(QuiverError::InvalidResponse)
    }
    fn releases(&self, _slug: &str) -> Result<Vec<PortRelease>, QuiverError> {
        Ok(self.releases.clone())
    }
}

/// A one-shot gate: `close` blocks the next waiter, `open` releases it.
struct Gate {
    closed: Mutex<bool>,
    changed: Condvar,
}

impl Gate {
    fn open() -> Self {
        Self {
            closed: Mutex::new(false),
            changed: Condvar::new(),
        }
    }
    fn close(&self) {
        *self.closed.lock().unwrap() = true;
    }
    fn release(&self) {
        *self.closed.lock().unwrap() = false;
        self.changed.notify_all();
    }
    fn wait(&self) {
        let mut closed = self.closed.lock().unwrap();
        while *closed {
            closed = self.changed.wait(closed).unwrap();
        }
    }
}

struct FakeOverlay;

impl OverlayFetcher for FakeOverlay {
    fn fetch(&self, _etag: Option<&str>) -> FetchedOverlay {
        FetchedOverlay::Failed {
            reason: "offline in tests".into(),
        }
    }
}

struct FakeClock(AtomicI64);

impl Clock for FakeClock {
    fn now_millis(&self) -> i64 {
        self.0.load(Ordering::SeqCst)
    }
}

/// A store that can hold one operation until the test releases it.
struct GateStore {
    inner: Arc<dyn PortStore>,
    gate: Arc<Gate>,
}

impl GateStore {
    fn new(inner: Arc<dyn PortStore>, open: bool) -> Self {
        let gate = Arc::new(Gate::open());
        if !open {
            gate.close();
        }
        Self { inner, gate }
    }
    fn release(&self) {
        self.gate.release();
    }
    fn close(&self) {
        self.gate.close();
    }
}

impl PortStore for GateStore {
    fn replace_catalog_snapshot(&self, snapshot: &CatalogSnapshot) -> Result<(), StorageError> {
        self.inner.replace_catalog_snapshot(snapshot)
    }
    fn catalog_snapshot(&self) -> Result<Option<CatalogSnapshot>, StorageError> {
        self.inner.catalog_snapshot()
    }
    fn overlay(&self) -> Result<Option<PortOverlayRow>, StorageError> {
        self.inner.overlay()
    }
    fn save_overlay(&self, overlay: &PortOverlayRow) -> Result<(), StorageError> {
        self.inner.save_overlay(overlay)
    }
    fn jobs(&self) -> Result<Vec<PortJobRow>, StorageError> {
        self.gate.wait();
        self.inner.jobs()
    }
    fn job(&self, id: &str) -> Result<Option<PortJobRow>, StorageError> {
        self.inner.job(id)
    }
    fn save_job(&self, job: &PortJobRow) -> Result<(), StorageError> {
        self.inner.save_job(job)
    }
    fn save_job_resume(&self, job_id: &str, resume: &PortJobResume) -> Result<(), StorageError> {
        self.inner.save_job_resume(job_id, resume)
    }
    fn job_resume(&self, job_id: &str) -> Result<Option<PortJobResume>, StorageError> {
        self.inner.job_resume(job_id)
    }
    fn record_created_path(&self, job_id: &str, path: &str) -> Result<(), StorageError> {
        self.inner.record_created_path(job_id, path)
    }
    fn created_paths(&self, job_id: &str) -> Result<Vec<String>, StorageError> {
        self.inner.created_paths(job_id)
    }
    fn commit_install(
        &self,
        job: &PortJobRow,
        registration: &Registration,
        installation: &PortInstallation,
    ) -> Result<(), StorageError> {
        self.inner.commit_install(job, registration, installation)
    }
    fn installations(&self) -> Result<Vec<PortInstallation>, StorageError> {
        self.inner.installations()
    }
    fn save_installation(&self, installation: &PortInstallation) -> Result<(), StorageError> {
        self.inner.save_installation(installation)
    }
    fn relink_installation(&self, job_id: &str, registration_id: &str) -> Result<(), StorageError> {
        self.inner.relink_installation(job_id, registration_id)
    }
    fn preferences(&self) -> Result<PortPreferences, StorageError> {
        self.inner.preferences()
    }
    fn save_preferences(&self, preferences: &PortPreferences) -> Result<(), StorageError> {
        self.gate.wait();
        self.inner.save_preferences(preferences)
    }
}

/// The PC ports tests start real worker threads and SQLite handles. Running them one at a time
/// keeps the other engine tests' timing-sensitive waits from starving.
fn serial() -> &'static tokio::sync::Mutex<()> {
    static LOCK: std::sync::OnceLock<tokio::sync::Mutex<()>> = std::sync::OnceLock::new();
    LOCK.get_or_init(|| tokio::sync::Mutex::new(()))
}

fn database() -> SqliteSettingsStore {
    SqliteSettingsStore::new(gamenode_platform::db::open(std::path::Path::new(":memory:")).unwrap())
}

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
        art: CatalogArt::default(),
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
            ..Default::default()
        },
        ..Default::default()
    }
}

fn native_entry() -> CatalogEntry {
    CatalogEntry {
        catalog_id: "qcat_native".into(),
        slug: "native-port".into(),
        name: "Native Port".into(),
        supported_os: vec!["linux".into()],
        verified: Some(VerifiedRelease {
            version: "v1.0.0".into(),
            released_at: 1,
            ..Default::default()
        }),
        launcher: LauncherRecipe {
            folder_name: Some("Native Port".into()),
            preferred_executables: PreferredExecutables {
                linux: vec!["Native.AppImage".into()],
                ..Default::default()
            },
            ..Default::default()
        },
        ..Default::default()
    }
}

/// A picker that always answers with the same path, for the guided-setup checks.
struct FixedPicker(&'static str);

impl gamenode_platform::installations::PortFilePicker for FixedPicker {
    fn folder(
        &self,
        _initial: Option<&str>,
    ) -> Result<Option<String>, gamenode_core::drm_free::LocalError> {
        Ok(Some(self.0.to_owned()))
    }
    fn file(
        &self,
        _extensions: &[String],
        _initial: Option<&str>,
    ) -> Result<Option<String>, gamenode_core::drm_free::LocalError> {
        Ok(Some(self.0.to_owned()))
    }
    fn executable(
        &self,
        _initial: Option<&str>,
    ) -> Result<Option<String>, gamenode_core::drm_free::LocalError> {
        Ok(None)
    }
}

fn release(checksum: Option<String>, unverified: Option<String>) -> PortRelease {
    PortRelease {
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
            size: 1_000,
            checksum,
            unverified_checksum: unverified,
            ..Default::default()
        }],
        ..Default::default()
    }
}

fn start(config: PortsServiceConfig) -> (Arc<PortsService>, std::sync::mpsc::Receiver<PortsEvent>) {
    let (tx, rx) = std::sync::mpsc::channel();
    let service = PortsService::start(config);
    service.set_observer(Arc::new(move |event| {
        let _ = tx.send(event);
    }));
    (service, rx)
}

struct FailingSteamRuntime;

#[async_trait::async_trait]
impl ProviderRuntime for FailingSteamRuntime {
    fn accounts(&self) -> Vec<String> {
        vec!["steam".into()]
    }
    fn has_provider(&self, provider: &str) -> bool {
        provider == "steam"
    }
    fn status(&self, _: &str) -> Option<models::AccountStatus> {
        None
    }
    fn available(&self, _: &str) -> bool {
        false
    }
    fn availability(&self, _: &str) -> &'static str {
        "failed"
    }
    fn set_observer(&self, _: Observer) {}
    async fn execute(&self, _: &str, _: ProviderOperation) -> Result<Completion, Status> {
        Err(Status::unavailable("fixture Steam process failure"))
    }
    async fn shutdown(&self) {}
}

fn wait_for_view(
    rx: &std::sync::mpsc::Receiver<PortsEvent>,
    mut predicate: impl FnMut(&PortsView) -> bool,
) -> PortsView {
    let deadline = Instant::now() + Duration::from_secs(10);
    loop {
        let left = deadline.saturating_duration_since(Instant::now());
        let event = rx.recv_timeout(left).expect("a ports view");
        if let PortsEvent::Changed { view, .. } = event
            && predicate(&view)
        {
            return view;
        }
    }
}

fn service_config(
    store: Arc<dyn PortStore>,
    local_games: Arc<dyn LocalGameStore>,
    catalog: Arc<dyn CatalogSource>,
) -> PortsServiceConfig {
    PortsServiceConfig {
        store,
        local_games,
        catalog,
        fallbacks: Arc::new(gamenode_core::ports::fallback::FallbackReleases::default()),
        overlay_fetcher: Arc::new(FakeOverlay),
        clock: Arc::new(FakeClock(AtomicI64::new(1_793_220_348_000))),
        data_dir: std::env::temp_dir(),
        platform: gamenode_core::ports::PortPlatform::Windows,
        install: None,
    }
}

/// A runner that reports jobs without touching a disk, for the cache-ownership cases.
struct FakeRunner {
    active: Option<String>,
    queued: Vec<String>,
    owning: Vec<String>,
}

impl FakeRunner {
    fn idle() -> Self {
        Self {
            active: None,
            queued: Vec::new(),
            owning: Vec::new(),
        }
    }

    fn active(job_id: &str) -> Self {
        Self {
            active: Some(job_id.to_owned()),
            queued: Vec::new(),
            owning: vec![job_id.to_owned()],
        }
    }

    fn awaiting(job_id: &str) -> Self {
        Self {
            active: None,
            queued: Vec::new(),
            owning: vec![job_id.to_owned()],
        }
    }
}

impl InstallRunner for FakeRunner {
    fn enqueue(&self, _request: InstallJobRequest) -> Result<(), JobError> {
        Ok(())
    }
    fn cancel(&self, _job_id: &str) -> bool {
        false
    }
    fn complete_with_executable(&self, _job_id: &str, _executable: &str) -> Result<(), JobError> {
        Ok(())
    }
    fn awaiting_jobs(&self) -> Result<Vec<PortJobRow>, JobError> {
        Ok(Vec::new())
    }
    fn active_job(&self) -> Option<String> {
        self.active.clone()
    }
    fn queued_jobs(&self) -> Vec<String> {
        self.queued.clone()
    }
    fn is_active(&self, job_id: &str) -> bool {
        self.owning.iter().any(|owned| owned == job_id)
    }
    fn shutdown(&self) {}
}

fn write_bytes(path: &std::path::Path, bytes: &[u8]) {
    if let Some(parent) = path.parent() {
        std::fs::create_dir_all(parent).unwrap();
    }
    std::fs::write(path, bytes).unwrap();
}

/// A stored overlay with one pinned extractor, for the helper-tools group.
fn overlay_with_extractor() -> PortOverlayRow {
    let sha = "a".repeat(64);
    PortOverlayRow {
        version: 1,
        etag: None,
        payload: format!(
            r#"schema_version = 1

[[extractor]]
id = "ps4-pkg"
name = "Fixture PKG extractor"
repository = "example/fixture-pkg"
tag = "v2.4.1"
asset = "fixture-pkg-win64.zip"
sha256 = "{sha}"
license = "GPL-3.0"
executable = "fixture-pkg.exe"
args = ["extract", "{{package}}", "--out", "{{out}}"]
"#
        ),
    }
}

#[tokio::test]
async fn starting_and_opening_pc_ports_never_waits_for_the_network() {
    let _serial = serial().lock().await;
    let db = database();
    let store: Arc<dyn PortStore> = Arc::new(db.ports_store());
    let local: Arc<dyn LocalGameStore> = Arc::new(db.local_game_store());
    let catalog = Arc::new(FakeCatalog::new(
        vec![entry()],
        Some(entry()),
        vec![release(Some(format!("sha256:{}", "a".repeat(64))), None)],
    ));
    catalog.gate.close();

    let started = Instant::now();
    let (service, rx) = start(service_config(store, local, catalog.clone()));
    service.open();
    service.refresh();
    assert!(
        started.elapsed() < Duration::from_millis(100),
        "starting and opening took {:?}",
        started.elapsed()
    );

    catalog.gate.release();
    let view = wait_for_view(&rx, |view| view.catalog.state == PortCatalogState::Ready);
    assert_eq!(view.catalog.entry_count, 1);
    assert_eq!(view.entries[0].catalog_id, "qcat_lantern");
    service.shutdown();
}

#[tokio::test]
async fn failed_steam_runtime_leaves_the_pc_ports_service_and_saved_job_untouched() {
    let _serial = serial().lock().await;
    let db = database();
    let ports_store: Arc<dyn PortStore> = Arc::new(db.ports_store());
    let local: Arc<dyn LocalGameStore> = Arc::new(db.local_game_store());
    let job = PortJobRow {
        id: "ports-job-preserved".into(),
        catalog_id: "qcat_lantern".into(),
        slug: "bloodborne-pc".into(),
        port_name: "Bloodborne".into(),
        release_version: Some("v0.9.38".into()),
        install_folder: Some("D:/Ports/Bloodborne".into()),
        phase: PortJobPhase::Completed,
        created_paths: Vec::new(),
        registration_id: None,
        error: None,
        failure_output: None,
        seen: false,
        created_at: 1,
        updated_at: 1,
        finished_at: Some(1),
    };
    ports_store.save_job(&job).unwrap();
    let (service, events) = start(service_config(
        ports_store.clone(),
        local,
        Arc::new(FakeCatalog::new(vec![entry()], None, Vec::new())),
    ));
    let initial_view = wait_for_view(&events, |view| view.jobs.len() == 1);
    assert_eq!(initial_view.jobs[0].job_id, job.id);

    let mut h = harness(FakeApi::new(), FakeCreds::with(None));
    {
        let shared = Arc::get_mut(&mut h.engine.shared).unwrap();
        shared.ports.pc_ports = Some(service.clone());
        shared.ports.port_store = Some(ports_store.clone());
    }
    h.engine.set_provider_runtime(Arc::new(FailingSteamRuntime));
    assert_eq!(h.engine.provider_availability("steam"), "failed");
    h.engine.provider_check("steam").await;

    assert!(
        h.engine.pc_ports_supported(),
        "PC ports remains available after Steam failure"
    );
    assert_eq!(ports_store.job(&job.id).unwrap(), Some(job));
    service.shutdown();
}

#[tokio::test]
async fn the_catalog_status_carries_seconds_and_the_entries_are_merged() {
    let _serial = serial().lock().await;
    let db = database();
    let store: Arc<dyn PortStore> = Arc::new(db.ports_store());
    let local: Arc<dyn LocalGameStore> = Arc::new(db.local_game_store());
    let catalog = Arc::new(FakeCatalog::new(
        vec![entry()],
        Some(entry()),
        vec![release(Some(format!("sha256:{}", "a".repeat(64))), None)],
    ));
    let (service, rx) = start(service_config(store, local, catalog));
    service.open();
    let view = wait_for_view(&rx, |view| view.catalog.state == PortCatalogState::Ready);
    assert_eq!(view.catalog.fetched_at, Some(1_793_220_348));
    assert_eq!(view.catalog.entry_count, 1);
    assert_eq!(view.entries[0].consoles, ["PlayStation 4"]);
    service.shutdown();
}

#[tokio::test]
async fn a_catalog_entry_the_platform_does_not_list_is_not_found_and_is_not_fetched() {
    let _serial = serial().lock().await;
    let db = database();
    let store: Arc<dyn PortStore> = Arc::new(db.ports_store());
    let local: Arc<dyn LocalGameStore> = Arc::new(db.local_game_store());
    let catalog = Arc::new(FakeCatalog::new(
        vec![entry(), native_entry()],
        Some(entry()),
        vec![],
    ));
    let (service, rx) = start(service_config(store, local, catalog.clone()));
    service.open();
    let _ = wait_for_view(&rx, |view| view.catalog.state == PortCatalogState::Ready);
    assert_eq!(catalog.detail_calls(), 0);

    assert!(
        service.detail("qcat_native").expect("no error").is_none(),
        "Windows does not list a Linux-only entry"
    );
    assert_eq!(catalog.detail_calls(), 0, "a hidden entry is never fetched");

    assert!(service.detail("qcat_lantern").expect("no error").is_some());
    assert_eq!(catalog.detail_calls(), 1);
    service.shutdown();
}

#[tokio::test]
async fn a_hidden_catalog_entry_refuses_a_guided_setup_pick() {
    let _serial = serial().lock().await;
    let db = database();
    let store: Arc<dyn PortStore> = Arc::new(db.ports_store());
    let local: Arc<dyn LocalGameStore> = Arc::new(db.local_game_store());
    let catalog = Arc::new(FakeCatalog::new(
        vec![entry(), native_entry()],
        Some(entry()),
        vec![],
    ));
    let (service, rx) = start(service_config(store, local, catalog));
    service.open();
    let _ = wait_for_view(&rx, |view| view.catalog.state == PortCatalogState::Ready);

    let request = PortPickSuppliedRequest {
        setup_id: "setup-1".into(),
        catalog_id: Some("qcat_native".into()),
        slot_id: "game".into(),
        kind: PortSuppliedPickKind::File,
        update: false,
        extensions: vec!["mpq".into()],
    };
    let pick = service
        .pick_supplied(&request, &FixedPicker("/tmp/copy.mpq"))
        .expect("no error")
        .expect("a pick");
    match pick.status {
        PortSuppliedStatus::Rejected { message, .. } => {
            assert!(message.contains("not available"), "{message}");
        }
        other => panic!("expected a rejection, got {other:?}"),
    }
    service.shutdown();
}

#[tokio::test]
async fn linux_lists_windows_only_entries_and_still_resolves_them() {
    let _serial = serial().lock().await;
    let db = database();
    let store: Arc<dyn PortStore> = Arc::new(db.ports_store());
    let local: Arc<dyn LocalGameStore> = Arc::new(db.local_game_store());
    let catalog = Arc::new(FakeCatalog::new(
        vec![entry(), native_entry()],
        Some(entry()),
        vec![],
    ));
    let mut config = service_config(store, local, catalog);
    config.platform = gamenode_core::ports::PortPlatform::Linux;
    let (service, rx) = start(config);
    service.open();
    let _ = wait_for_view(&rx, |view| view.catalog.state == PortCatalogState::Ready);

    assert!(
        service.detail("qcat_lantern").expect("no error").is_some(),
        "Linux lists Windows-only entries as blocked"
    );
    assert!(service.detail("qcat_native").expect("no error").is_some());
    service.shutdown();
}

#[tokio::test]
async fn linux_serves_the_catalog_and_needs_install_dependencies_for_a_job() {
    let _serial = serial().lock().await;
    let db = database();
    let store: Arc<dyn PortStore> = Arc::new(db.ports_store());
    let local: Arc<dyn LocalGameStore> = Arc::new(db.local_game_store());
    let catalog = Arc::new(FakeCatalog::new(
        vec![entry()],
        Some(entry()),
        vec![release(Some(format!("sha256:{}", "a".repeat(64))), None)],
    ));
    let mut config = service_config(store, local, catalog);
    config.platform = gamenode_core::ports::PortPlatform::Linux;
    assert!(
        config.install.is_none(),
        "this test config has no install dependencies"
    );
    let (service, rx) = start(config);
    assert!(service.is_supported(), "Linux has an install strategy");
    service.open();
    let view = wait_for_view(&rx, |view| view.catalog.state == PortCatalogState::Ready);
    assert_eq!(view.catalog.entry_count, 1);
    assert_eq!(view.entries.len(), 1);
    assert!(view.jobs.is_empty(), "a read-only build queues no jobs");

    // The catalog is usable without install dependencies; queueing needs the runner production
    // builds construct when the platform supports installs.
    let error = service
        .install(&PortInstallRequest {
            plugin_request_id: None,
            catalog_id: "qcat_lantern".into(),
            parent_folder: std::env::temp_dir().to_string_lossy().into_owned(),
            supplied: Vec::new(),
            accept_unverified_checksum: false,
            accept_malware_flag: false,
            accept_unverified_release: false,
            retry_job_id: None,
        })
        .expect_err("no runner in this config");
    assert_eq!(
        error,
        PortsError::Unavailable("install worker unavailable".into())
    );
    service.shutdown();
}

#[tokio::test]
async fn preferences_round_trip_and_reach_the_view() {
    let _serial = serial().lock().await;
    let db = database();
    let store: Arc<dyn PortStore> = Arc::new(db.ports_store());
    let local: Arc<dyn LocalGameStore> = Arc::new(db.local_game_store());
    let catalog = Arc::new(FakeCatalog::new(vec![entry()], None, Vec::new()));
    let (service, rx) = start(service_config(store.clone(), local, catalog));
    service
        .set_preferences(&PortPreferencesPatch {
            view: Some(PortViewMode::List),
            filters: Some(PortFiltersPatch {
                consoles: Some(vec!["PlayStation 4".into()]),
                guided: Some(true),
                verified: Some(false),
                installed: Some(false),
                platform: Some(gamenode_core::ports::PortPlatformFilter::NativeLinux),
            }),
            last_parent_folder: Some(Some(r"D:\Ports".into())),
            install_format: Some(gamenode_core::ports::store::InstallFormatPreference::Archive),
            copy_search: None,
        })
        .expect("saved");
    let stored = store.preferences().unwrap();
    assert_eq!(stored.view, PortViewMode::List);
    assert_eq!(
        stored.install_format,
        gamenode_core::ports::store::InstallFormatPreference::Archive
    );
    assert_eq!(stored.consoles, ["PlayStation 4"]);
    assert_eq!(
        stored.platform_filter,
        gamenode_core::ports::PortPlatformFilter::NativeLinux
    );
    assert!(stored.guided);
    assert_eq!(stored.last_parent.as_deref(), Some(r"D:\Ports"));
    let view = wait_for_view(&rx, |view| {
        view.preferences.view == PortViewMode::List && view.preferences.filters.guided
    });
    assert_eq!(
        view.preferences.filters.consoles,
        vec!["PlayStation 4".to_owned()]
    );
    assert_eq!(
        view.preferences.last_parent_folder.as_deref(),
        Some(r"D:\Ports")
    );
    service.shutdown();
}

#[tokio::test]
async fn copy_search_preferences_are_validated_and_stored() {
    let _serial = serial().lock().await;
    let db = database();
    let store: Arc<dyn PortStore> = Arc::new(db.ports_store());
    let local: Arc<dyn LocalGameStore> = Arc::new(db.local_game_store());
    let catalog = Arc::new(FakeCatalog::new(vec![entry()], None, Vec::new()));
    let data = tempfile::tempdir().unwrap();
    let mut config = service_config(store.clone(), local, catalog);
    config.data_dir = data.path().to_owned();
    let (service, _rx) = start(config);

    let valid = CopySearchPreferences {
        enabled: true,
        roots: vec![CopySearchRoot {
            path: "/home/player/Games".into(),
            enabled: true,
        }],
    };
    service
        .set_preferences(&PortPreferencesPatch {
            copy_search: Some(valid.clone()),
            ..Default::default()
        })
        .expect("saved");
    assert_eq!(store.preferences().unwrap().copy_search, Some(valid));

    let inside = data.path().join("covers");
    let error = service
        .set_preferences(&PortPreferencesPatch {
            copy_search: Some(CopySearchPreferences {
                enabled: true,
                roots: vec![CopySearchRoot {
                    path: inside.display().to_string(),
                    enabled: true,
                }],
            }),
            ..Default::default()
        })
        .expect_err("the app-data folder is refused");
    assert!(matches!(error, PortsError::Invalid(_)));
    service.shutdown();
}

#[tokio::test]
async fn copy_search_stores_candidates_and_accepts_one_by_id() {
    let _serial = serial().lock().await;
    let db = database();
    let store: Arc<dyn PortStore> = Arc::new(db.ports_store());
    let local: Arc<dyn LocalGameStore> = Arc::new(db.local_game_store());
    let mut catalog_entry = entry();
    catalog_entry.supported_os = vec!["windows".into(), "linux".into()];
    catalog_entry.launcher.setup_files = vec![SetupFile {
        id: "game".into(),
        label: "Bloodborne (CUSA03173)".into(),
        kind: SetupKind::Folder,
        contains: vec!["eboot.bin".into()],
        ..SetupFile::default()
    }];
    let catalog = Arc::new(FakeCatalog::new(
        vec![catalog_entry.clone()],
        Some(catalog_entry.clone()),
        Vec::new(),
    ));
    let data = tempfile::tempdir().unwrap();
    let mut config = service_config(store.clone(), local, catalog);
    config.data_dir = data.path().join("gamenode-data");
    let (service, rx) = start(config);
    service.open();
    let _ = wait_for_view(&rx, |view| view.catalog.state == PortCatalogState::Ready);

    let games = tempfile::tempdir().unwrap();
    let game = games.path().join("CUSA03173");
    std::fs::create_dir_all(&game).unwrap();
    std::fs::write(game.join("eboot.bin"), b"x").unwrap();
    let search = CopySearchPreferences {
        enabled: true,
        roots: vec![CopySearchRoot {
            path: games.path().display().to_string(),
            enabled: true,
        }],
    };
    store
        .save_preferences(&PortPreferences {
            copy_search: Some(search.clone()),
            ..PortPreferences::default()
        })
        .unwrap();

    let request = PortCopySearchRequest {
        setup_id: "setup-1".into(),
        catalog_id: catalog_entry.catalog_id.clone(),
        slot_id: "game".into(),
    };
    let outcome = service.search_copy(&request).expect("a search");
    assert_eq!(outcome.matches.len(), 1);
    assert_eq!(outcome.matches[0].size, None);
    assert_eq!(outcome.matches[0].folder, games.path().to_string_lossy());

    let accepted = service
        .accept_copy(&PortAcceptCopyRequest {
            search_id: outcome.search_id.clone(),
            candidate_id: outcome.matches[0].id.clone(),
        })
        .expect("accept");
    assert_eq!(accepted, PortSuppliedStatus::Accepted);

    let unknown = service
        .accept_copy(&PortAcceptCopyRequest {
            search_id: outcome.search_id.clone(),
            candidate_id: "c99".into(),
        })
        .expect_err("an unknown candidate id");
    assert!(matches!(unknown, PortsError::Invalid(_)));

    let unknown_slot = service
        .search_copy(&PortCopySearchRequest {
            setup_id: "setup-1".into(),
            catalog_id: catalog_entry.catalog_id.clone(),
            slot_id: "missing".into(),
        })
        .expect_err("an unknown slot");
    assert!(matches!(unknown_slot, PortsError::Invalid(_)));

    // A candidate replaced by a symbolic link after the search is refused.
    #[cfg(unix)]
    {
        std::fs::remove_dir_all(&game).unwrap();
        std::os::unix::fs::symlink(data.path(), &game).unwrap();
        let replaced = service
            .accept_copy(&PortAcceptCopyRequest {
                search_id: outcome.search_id.clone(),
                candidate_id: outcome.matches[0].id.clone(),
            })
            .expect("a rejection");
        assert!(matches!(replaced, PortSuppliedStatus::Rejected { .. }));
        std::fs::remove_file(&game).unwrap();
        std::fs::create_dir_all(&game).unwrap();
        std::fs::write(game.join("eboot.bin"), b"x").unwrap();
    }

    // A newer search replaces the candidates; the previous search id is stale.
    let newer = service.search_copy(&request).expect("a second search");
    assert_ne!(newer.search_id, outcome.search_id);
    let stale = service
        .accept_copy(&PortAcceptCopyRequest {
            search_id: outcome.search_id,
            candidate_id: newer.matches[0].id.clone(),
        })
        .expect_err("a stale search id");
    assert!(matches!(stale, PortsError::Invalid(_)));

    // The switch gates every search.
    store
        .save_preferences(&PortPreferences {
            copy_search: Some(CopySearchPreferences {
                enabled: false,
                roots: search.roots.clone(),
            }),
            ..PortPreferences::default()
        })
        .unwrap();
    let off = service
        .search_copy(&request)
        .expect_err("the switch is off");
    assert!(matches!(off, PortsError::Unavailable(_)));

    service.shutdown();
}

#[tokio::test]
async fn copy_search_covers_every_root_and_refuses_an_unsearchable_slot() {
    let _serial = serial().lock().await;
    let db = database();
    let store: Arc<dyn PortStore> = Arc::new(db.ports_store());
    let local: Arc<dyn LocalGameStore> = Arc::new(db.local_game_store());
    let mut catalog_entry = entry();
    catalog_entry.supported_os = vec!["windows".into(), "linux".into()];
    catalog_entry.launcher.setup_files = vec![
        SetupFile {
            id: "game".into(),
            label: "Bloodborne".into(),
            kind: SetupKind::Folder,
            contains: vec!["eboot.bin".into()],
            ..SetupFile::default()
        },
        SetupFile {
            id: "blank".into(),
            label: "Anything".into(),
            kind: SetupKind::File,
            ..SetupFile::default()
        },
    ];
    let catalog = Arc::new(FakeCatalog::new(
        vec![catalog_entry.clone()],
        Some(catalog_entry.clone()),
        Vec::new(),
    ));
    let data = tempfile::tempdir().unwrap();
    let mut config = service_config(store.clone(), local, catalog);
    config.data_dir = data.path().join("gamenode-data");
    let (service, rx) = start(config);
    service.open();
    let _ = wait_for_view(&rx, |view| view.catalog.state == PortCatalogState::Ready);

    let first = tempfile::tempdir().unwrap();
    let second = tempfile::tempdir().unwrap();
    for (root, name) in [(&first, "Game1"), (&second, "Game2")] {
        std::fs::create_dir_all(root.path().join(name)).unwrap();
        std::fs::write(root.path().join(name).join("eboot.bin"), b"x").unwrap();
    }
    let roots = vec![
        CopySearchRoot {
            path: first.path().display().to_string(),
            enabled: true,
        },
        CopySearchRoot {
            path: second.path().display().to_string(),
            enabled: true,
        },
    ];
    store
        .save_preferences(&PortPreferences {
            copy_search: Some(CopySearchPreferences {
                enabled: true,
                roots: roots.clone(),
            }),
            ..PortPreferences::default()
        })
        .unwrap();

    let request = PortCopySearchRequest {
        setup_id: "setup-1".into(),
        catalog_id: catalog_entry.catalog_id.clone(),
        slot_id: "game".into(),
    };
    let outcome = service.search_copy(&request).expect("a search");
    assert_eq!(outcome.matches.len(), 2, "both roots are searched");

    let blank = service
        .search_copy(&PortCopySearchRequest {
            slot_id: "blank".into(),
            ..request
        })
        .expect("an outcome");
    assert_eq!(blank.reason, Some(CopySearchReason::NoCriterion));

    let disabled: Vec<CopySearchRoot> = roots
        .into_iter()
        .map(|root| CopySearchRoot {
            enabled: false,
            ..root
        })
        .collect();
    store
        .save_preferences(&PortPreferences {
            copy_search: Some(CopySearchPreferences {
                enabled: true,
                roots: disabled,
            }),
            ..PortPreferences::default()
        })
        .unwrap();
    let no_root = service
        .search_copy(&PortCopySearchRequest {
            setup_id: "setup-1".into(),
            catalog_id: catalog_entry.catalog_id.clone(),
            slot_id: "game".into(),
        })
        .expect_err("no enabled folder");
    assert!(matches!(no_root, PortsError::Unavailable(_)));
    service.shutdown();
}

#[tokio::test]
async fn clearing_the_port_cache_keeps_installed_ports_and_provenance() {
    let _serial = serial().lock().await;
    let db = database();
    let store: Arc<dyn PortStore> = Arc::new(db.ports_store());
    let local: Arc<dyn LocalGameStore> = Arc::new(db.local_game_store());
    store.save_overlay(&overlay_with_extractor()).unwrap();
    let catalog = Arc::new(FakeCatalog::new(vec![entry()], Some(entry()), Vec::new()));
    let data = tempfile::tempdir().unwrap();
    let mut config = service_config(store.clone(), local.clone(), catalog);
    config.data_dir = data.path().to_owned();
    let (service, _rx) = start(config);

    let install = tempfile::tempdir().unwrap();
    let executable = install.path().join("Bloodborne.exe");
    write_bytes(&executable, b"installed port");
    let registration = Registration {
        id: "port-1".into(),
        title: "Bloodborne".into(),
        executable: executable.to_string_lossy().into_owned(),
        file_identity: "1:2:3".into(),
        root: install.path().to_string_lossy().into_owned(),
        working_directory: install.path().to_string_lossy().into_owned(),
        arguments: Vec::new(),
        gameplay: Vec::new(),
        launchers: Vec::new(),
        revision: 1,
        removed: false,
        rediscovery_allowed: false,
        transferred_from: None,
        custom_cover: None,
        available: true,
    };
    let installation = PortInstallation {
        registration_id: registration.id.clone(),
        catalog_id: "qcat_lantern".into(),
        slug: "bloodborne-pc".into(),
        port_name: "Bloodborne".into(),
        installed_version: "v0.9.38".into(),
        install_folder: registration.root.clone(),
        environment: Default::default(),
        job_id: "job-1".into(),
    };
    let job = PortJobRow {
        id: "job-1".into(),
        catalog_id: "qcat_lantern".into(),
        slug: "bloodborne-pc".into(),
        port_name: "Bloodborne".into(),
        release_version: Some("v0.9.38".into()),
        install_folder: Some(registration.root.clone()),
        phase: PortJobPhase::Completed,
        created_paths: Vec::new(),
        registration_id: Some(registration.id.clone()),
        error: None,
        failure_output: None,
        seen: false,
        created_at: 1,
        updated_at: 1,
        finished_at: Some(1),
    };
    store
        .commit_install(&job, &registration, &installation)
        .unwrap();
    assert!(
        local
            .registrations()
            .unwrap()
            .iter()
            .any(|known| known.id == "port-1" && !known.removed),
        "the install is a real registration before the clear"
    );

    let asset = data
        .path()
        .join("ports/cache/qcat_lantern/v0.9.38/bloodborne-windows.zip");
    write_bytes(&asset, &[b'a'; 1000]);
    let tool_archive = data
        .path()
        .join("ports/tools/ps4-pkg/v2.4.1/download/fixture-pkg-win64.zip");
    write_bytes(&tool_archive, &[b'b'; 2500]);
    let tool_exe = data
        .path()
        .join("ports/tools/ps4-pkg/v2.4.1/tool/fixture-pkg.exe");
    write_bytes(&tool_exe, &[b'c'; 1500]);
    let art = data.path().join("ports/art/qcat_lantern/capsule.png");
    write_bytes(&art, b"artwork");

    let before = service.tools_cache().expect("cache info");
    assert_eq!(before.downloads_bytes, 1000);
    assert_eq!(before.helper_tools.len(), 1);
    assert_eq!(before.helper_tools[0].license, "GPL-3.0");
    assert_eq!(
        before.helper_tools[0].source_url.as_deref(),
        Some("https://github.com/example/fixture-pkg")
    );
    assert_eq!(before.helper_tools[0].version, "v2.4.1");
    assert_eq!(before.helper_tools[0].cache_bytes, 4000);
    assert!(!before.install_active);

    let after = service.clear_cache().expect("the cache is cleared");
    assert_eq!(after.total_bytes(), 0, "every cache entry is gone");
    assert!(!asset.exists());
    assert!(!tool_archive.exists());
    assert!(!tool_exe.exists());
    assert_eq!(std::fs::read(&art).unwrap(), b"artwork");
    assert_eq!(std::fs::read(&executable).unwrap(), b"installed port");
    assert!(
        local
            .registrations()
            .unwrap()
            .iter()
            .any(|known| known.id == "port-1" && !known.removed),
        "clearing the cache never removes a registration"
    );
    let installations = store.installations().unwrap();
    assert_eq!(installations.len(), 1);
    assert_eq!(installations[0].job_id, "job-1");
    service.shutdown();
}

#[tokio::test]
async fn clearing_the_port_cache_is_refused_while_an_install_is_active() {
    let _serial = serial().lock().await;
    let db = database();
    let store: Arc<dyn PortStore> = Arc::new(db.ports_store());
    let local: Arc<dyn LocalGameStore> = Arc::new(db.local_game_store());
    let catalog = Arc::new(FakeCatalog::new(vec![entry()], None, Vec::new()));
    let data = tempfile::tempdir().unwrap();
    let mut config = service_config(store.clone(), local, catalog);
    config.data_dir = data.path().to_owned();
    let (service, rx) = start(config);
    // Wait for startup to finish: it installs the real runner slot, which the fake replaces.
    wait_for_view(&rx, |_| true);

    let asset = data
        .path()
        .join("ports/cache/qcat_lantern/v0.9.38/bloodborne-windows.zip");
    write_bytes(&asset, b"cached release");

    service.set_runner_for_test(Arc::new(FakeRunner::active("job-running")));
    match service.clear_cache() {
        Err(PortsError::InstallInProgress) => {}
        other => panic!("a running install must refuse the clear, got {other:?}"),
    }
    assert!(asset.is_file(), "a refused clear leaves the cache intact");

    // A job waiting for the user's executable pick has no active or queued entry; the runner's
    // `is_active` is what refuses the clear.
    let waiting = PortJobRow {
        id: "job-waiting".into(),
        catalog_id: "qcat_lantern".into(),
        slug: "bloodborne-pc".into(),
        port_name: "Bloodborne".into(),
        release_version: None,
        install_folder: None,
        phase: PortJobPhase::AwaitingExecutable,
        created_paths: Vec::new(),
        registration_id: None,
        error: None,
        failure_output: None,
        seen: false,
        created_at: 1,
        updated_at: 1,
        finished_at: None,
    };
    store.save_job(&waiting).unwrap();
    service.set_runner_for_test(Arc::new(FakeRunner::awaiting("job-waiting")));
    match service.clear_cache() {
        Err(PortsError::InstallInProgress) => {}
        other => panic!("a waiting install must refuse the clear, got {other:?}"),
    }
    assert!(asset.is_file());

    service.set_runner_for_test(Arc::new(FakeRunner::idle()));
    let cleared = service
        .clear_cache()
        .expect("an idle runner allows the clear");
    assert_eq!(cleared.downloads_bytes, 0);
    assert!(!asset.exists());
    service.shutdown();
}

#[tokio::test]
async fn an_unverified_checksum_needs_the_request_flag() {
    let _serial = serial().lock().await;
    let db = database();
    let store: Arc<dyn PortStore> = Arc::new(db.ports_store());
    let local: Arc<dyn LocalGameStore> = Arc::new(db.local_game_store());
    let catalog = Arc::new(FakeCatalog::new(
        vec![entry()],
        Some(entry()),
        vec![release(None, Some(format!("sha256:{}", "b".repeat(64))))],
    ));
    let (service, rx) = start(service_config(store, local, catalog));
    service.open();
    wait_for_view(&rx, |view| view.catalog.state == PortCatalogState::Ready);
    let parent = tempfile::tempdir().unwrap();
    let mut request = PortInstallRequest {
        plugin_request_id: None,
        catalog_id: "qcat_lantern".into(),
        parent_folder: parent.path().to_string_lossy().into_owned(),
        supplied: Vec::new(),
        accept_unverified_checksum: false,
        accept_malware_flag: false,
        accept_unverified_release: false,
        retry_job_id: None,
    };
    assert!(service.prepare_install(&request).is_err());
    request.accept_unverified_checksum = true;
    let prepared = service.prepare_install(&request).expect("confirmed plan");
    assert!(prepared.plan.asset.unverified);
    assert_eq!(prepared.plan.asset.sha256, "b".repeat(64));
    service.shutdown();
}

#[tokio::test]
async fn a_bundled_fallback_needs_the_unverified_release_flag() {
    let _serial = serial().lock().await;
    let db = database();
    let store: Arc<dyn PortStore> = Arc::new(db.ports_store());
    let local: Arc<dyn LocalGameStore> = Arc::new(db.local_game_store());
    let verified = PortRelease {
        release_id: "rel-v1".into(),
        version: "v1.0.0".into(),
        released_at: 1,
        assets: vec![PortAsset {
            id: "win".into(),
            url: "https://example.com/native-windows.zip".into(),
            filename: "Native-windows.zip".into(),
            os: Some("windows".into()),
            architecture: Some("x86_64".into()),
            format: Some("zip".into()),
            size: 10,
            checksum: Some(format!("sha256:{}", "d".repeat(64))),
            ..PortAsset::default()
        }],
        ..PortRelease::default()
    };
    let catalog = Arc::new(FakeCatalog::new(
        vec![native_entry()],
        Some(native_entry()),
        vec![verified],
    ));
    let mut config = service_config(store, local, catalog);
    config.platform = gamenode_core::ports::PortPlatform::Linux;
    config.fallbacks = Arc::new(
        gamenode_core::ports::fallback::FallbackReleases::parse(
            r#"
[entry."qcat_native"]
version = "v1.0.1"
releasedAt = 2
repository = "owner/native"
assets = [
  { filename = "Native.AppImage", url = "https://github.com/owner/native/releases/download/v1.0.1/Native.AppImage", size = 10, sha256 = "cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc", format = "appimage", architecture = "x86_64" },
]
"#,
        )
        .expect("valid fallbacks"),
    );
    let (service, rx) = start(config);
    service.open();
    wait_for_view(&rx, |view| view.catalog.state == PortCatalogState::Ready);

    let parent = tempfile::tempdir().unwrap();
    let mut request = PortInstallRequest {
        plugin_request_id: None,
        catalog_id: "qcat_native".into(),
        parent_folder: parent.path().to_string_lossy().into_owned(),
        supplied: Vec::new(),
        accept_unverified_checksum: false,
        accept_malware_flag: false,
        accept_unverified_release: false,
        retry_job_id: None,
    };
    assert!(service.prepare_install(&request).is_err());

    request.accept_unverified_release = true;
    let prepared = service
        .prepare_install(&request)
        .expect("confirmed fallback plan");
    assert_eq!(prepared.plan.release.version, "v1.0.1");
    assert_eq!(prepared.plan.asset.filename, "Native.AppImage");
    assert_eq!(
        prepared.plan.risks,
        vec![gamenode_core::ports::plan::InstallRisk::UnverifiedRelease {
            version: "v1.0.1".into()
        }]
    );
    service.shutdown();
}

#[tokio::test]
async fn a_package_install_without_its_required_update_is_blocked() {
    let _serial = serial().lock().await;
    let db = database();
    let store: Arc<dyn PortStore> = Arc::new(db.ports_store());
    let local: Arc<dyn LocalGameStore> = Arc::new(db.local_game_store());
    let mut fixture = entry();
    fixture.extractors = vec![gamenode_core::ports::catalog::Extractor {
        id: "ps4-pkg".into(),
        name: "Fixture PKG extractor".into(),
        repository: "example/fixture-pkg".into(),
        tag: "v2.4.1".into(),
        asset: "fixture-pkg-win64.zip".into(),
        sha256: "a".repeat(64),
        license: "GPL-3.0".into(),
        executable: "fixture-pkg.exe".into(),
        args: vec![
            "extract".into(),
            "{package}".into(),
            "--out".into(),
            "{out}".into(),
        ],
    }];
    fixture.launcher.setup_files = vec![gamenode_core::ports::catalog::SetupFile {
        id: "game".into(),
        label: "Bloodborne game folder".into(),
        kind: gamenode_core::ports::catalog::SetupKind::Folder,
        destination: Some("CUSA03173".into()),
        from_package: Some(gamenode_core::ports::catalog::FromPackage {
            extractor: "ps4-pkg".into(),
            title_id: None,
            needs_update: Some("01.09".into()),
        }),
        ..Default::default()
    }];
    let catalog = Arc::new(FakeCatalog::new(
        vec![fixture.clone()],
        Some(fixture),
        vec![release(Some(format!("sha256:{}", "a".repeat(64))), None)],
    ));
    let (service, rx) = start(service_config(store, local, catalog));
    service.open();
    wait_for_view(&rx, |view| view.catalog.state == PortCatalogState::Ready);
    let parent = tempfile::tempdir().unwrap();

    let error = service
        .prepare_install(&PortInstallRequest {
            plugin_request_id: None,
            catalog_id: "qcat_lantern".into(),
            parent_folder: parent.path().to_string_lossy().into_owned(),
            supplied: vec![crate::engine::pc_ports::PortSuppliedChoice {
                slot_id: "game".into(),
                path: r"D:\Dumps\base.pkg".into(),
                package: true,
                update: false,
            }],
            accept_unverified_checksum: false,
            accept_malware_flag: false,
            accept_unverified_release: false,
            retry_job_id: None,
        })
        .unwrap_err();
    assert_eq!(
        error,
        PortsError::InstallBlocked(
            crate::engine::pc_ports::PortInstallProblem::MissingRequiredUpdate {
                slot: "game".into(),
                version: "01.09".into(),
            }
        )
    );
    service.shutdown();
}

#[tokio::test]
async fn retry_reuses_the_stored_plan_and_its_supplied_sources() {
    let _serial = serial().lock().await;
    let db = database();
    let store: Arc<dyn PortStore> = Arc::new(db.ports_store());
    let local: Arc<dyn LocalGameStore> = Arc::new(db.local_game_store());
    let catalog = Arc::new(FakeCatalog::new(
        vec![entry()],
        Some(entry()),
        vec![release(Some(format!("sha256:{}", "a".repeat(64))), None)],
    ));
    let (service, rx) = start(service_config(store.clone(), local, catalog));
    service.open();
    wait_for_view(&rx, |view| view.catalog.state == PortCatalogState::Ready);
    let parent = tempfile::tempdir().unwrap();
    let prepared = service
        .prepare_install(&PortInstallRequest {
            plugin_request_id: None,
            catalog_id: "qcat_lantern".into(),
            parent_folder: parent.path().to_string_lossy().into_owned(),
            supplied: Vec::new(),
            accept_unverified_checksum: false,
            accept_malware_flag: false,
            accept_unverified_release: false,
            retry_job_id: None,
        })
        .expect("plan");
    let plan: PortInstallPlan = prepared.plan.clone();
    let mut row = job_row(
        &plan,
        PortJobPhase::Failed {
            reason: "boom".into(),
        },
    );
    row.registration_id = None;
    row.finished_at = Some(1_793_220_400_000);
    store.save_job(&row).unwrap();
    store
        .save_job_resume(
            &row.id,
            &PortJobResume {
                plan: plan.clone(),
                match_input: PortMatchInput::Title {
                    title: "Bloodborne".into(),
                },
            },
        )
        .unwrap();
    let retried = service
        .prepare_install(&PortInstallRequest {
            plugin_request_id: None,
            catalog_id: "qcat_lantern".into(),
            parent_folder: parent.path().to_string_lossy().into_owned(),
            supplied: Vec::new(),
            accept_unverified_checksum: false,
            accept_malware_flag: false,
            accept_unverified_release: false,
            retry_job_id: Some(row.id.clone()),
        })
        .expect("retry plan");
    assert_ne!(retried.job_id, row.id);
    assert_eq!(retried.plan.target, plan.target);
    assert!(
        retried
            .plan
            .staging
            .ends_with(&format!(".gamenode-staging-{}", retried.job_id))
    );
    assert_eq!(
        retried.match_input,
        PortMatchInput::Title {
            title: "Bloodborne".into()
        }
    );
    service.shutdown();
}

fn job_row(plan: &PortInstallPlan, phase: PortJobPhase) -> PortJobRow {
    PortJobRow {
        id: plan
            .staging
            .rsplit("-staging-")
            .next()
            .unwrap_or("job")
            .to_owned(),
        catalog_id: plan.catalog_id.clone(),
        slug: plan.slug.clone(),
        port_name: plan.title.clone(),
        release_version: Some(plan.release.version.clone()),
        install_folder: Some(plan.target.clone()),
        phase,
        created_paths: Vec::new(),
        registration_id: None,
        error: None,
        failure_output: None,
        seen: false,
        created_at: 1_793_220_348_000,
        updated_at: 1_793_220_348_000,
        finished_at: None,
    }
}

#[tokio::test]
async fn progress_ticks_do_not_publish_a_snapshot() {
    let _serial = serial().lock().await;
    let mut h = harness(FakeApi::new(), FakeCreds::with(None));
    let seen = Arc::new(AtomicUsize::new(0));
    let progress = Arc::new(Mutex::new(Vec::<PortProgress>::new()));
    {
        let shared = Arc::get_mut(&mut h.engine.shared).unwrap();
        let seen = Arc::clone(&seen);
        let progress = Arc::clone(&progress);
        shared.ports.port_progress = Arc::new(crate::engine::PortProgressPublisher::new(
            tokio::runtime::Handle::current(),
            move |tick| {
                seen.fetch_add(1, Ordering::SeqCst);
                progress.lock().unwrap().push(tick);
            },
        ));
    }
    let before = h.publishes.load(Ordering::SeqCst);
    h.engine
        .on_ports_event(crate::engine::pc_ports::PortsEvent::Progress(
            PortProgress {
                job_id: "job-1".into(),
                phase: PortProgressPhase::Downloading,
                slot_id: None,
                bytes_done: 2,
                bytes_total: 10,
            },
        ));
    tokio::time::sleep(Duration::from_millis(350)).await;
    assert_eq!(
        h.publishes.load(Ordering::SeqCst),
        before,
        "a progress tick must not republish the snapshot"
    );
    assert_eq!(seen.load(Ordering::SeqCst), 1);
    assert_eq!(progress.lock().unwrap()[0].bytes_done, 2);
}

#[tokio::test]
async fn removing_a_port_registration_keeps_the_files_and_provenance() {
    let _serial = serial().lock().await;
    let mut h = harness(FakeApi::new(), FakeCreds::with(None));
    let db = database();
    let ports_store: Arc<dyn PortStore> = Arc::new(db.ports_store());
    let local_store: Arc<dyn LocalGameStore> = Arc::new(db.local_game_store());
    let folder = tempfile::tempdir().unwrap();
    let executable = folder.path().join("Bloodborne.exe");
    std::fs::write(&executable, b"fixture").unwrap();
    let registration = Registration {
        id: "port-1".into(),
        title: "Bloodborne".into(),
        executable: executable.to_string_lossy().into_owned(),
        file_identity: "1:2:3".into(),
        root: folder.path().to_string_lossy().into_owned(),
        working_directory: folder.path().to_string_lossy().into_owned(),
        arguments: Vec::new(),
        gameplay: Vec::new(),
        launchers: Vec::new(),
        revision: 1,
        removed: false,
        rediscovery_allowed: false,
        transferred_from: None,
        custom_cover: None,
        available: true,
    };
    let installation = PortInstallation {
        registration_id: registration.id.clone(),
        catalog_id: "qcat_lantern".into(),
        slug: "bloodborne-pc".into(),
        port_name: "Bloodborne".into(),
        installed_version: "v0.9.38".into(),
        install_folder: registration.root.clone(),
        environment: [("BLOODBORNE_PATH".to_owned(), "D:/dump".to_owned())].into(),
        job_id: "job-1".into(),
    };
    let job = PortJobRow {
        id: "job-1".into(),
        catalog_id: "qcat_lantern".into(),
        slug: "bloodborne-pc".into(),
        port_name: "Bloodborne".into(),
        release_version: Some("v0.9.38".into()),
        install_folder: Some(registration.root.clone()),
        phase: PortJobPhase::Completed,
        created_paths: Vec::new(),
        registration_id: Some(registration.id.clone()),
        error: None,
        failure_output: None,
        seen: false,
        created_at: 1,
        updated_at: 1,
        finished_at: Some(1),
    };
    ports_store
        .commit_install(&job, &registration, &installation)
        .unwrap();
    {
        let shared = Arc::get_mut(&mut h.engine.shared).unwrap();
        shared.ports.local_games = Some(local_store.clone());
        shared.ports.port_store = Some(ports_store.clone());
    }
    // The launch environment comes from the provenance row.
    let environment = h.engine.port_launch_environment("port-1");
    assert_eq!(
        environment.get("BLOODBORNE_PATH").map(String::as_str),
        Some("D:/dump")
    );

    h.engine.remove_local_game("port-1".into(), false);
    h.until("port removed", |snapshot| {
        snapshot
            .local_games
            .registrations
            .iter()
            .any(|registration| registration.id == "port-1" && registration.removed)
    })
    .await;
    assert!(
        executable.is_file(),
        "removing a port never deletes its files"
    );
    assert_eq!(
        ports_store.installations().unwrap().len(),
        1,
        "the provenance row survives the registration"
    );
}

#[tokio::test]
async fn setting_preferences_returns_before_a_slow_database_answers() {
    let _serial = serial().lock().await;
    let db = database();
    let slow = Arc::new(GateStore::new(Arc::new(db.ports_store()), false));
    let store: Arc<dyn PortStore> = slow.clone();
    let local: Arc<dyn LocalGameStore> = Arc::new(db.local_game_store());
    let catalog = Arc::new(FakeCatalog::new(vec![entry()], None, Vec::new()));
    let (service, _rx) = start(service_config(store, local, catalog));
    let mut h = harness(FakeApi::new(), FakeCreds::with(None));
    {
        let shared = Arc::get_mut(&mut h.engine.shared).unwrap();
        shared.ports.pc_ports = Some(service.clone());
        shared.ports.port_progress = Arc::new(crate::engine::PortProgressPublisher::disabled(
            tokio::runtime::Handle::current(),
        ));
    }
    let started = Instant::now();
    h.engine.ports_set_preferences(PortPreferencesPatch {
        view: Some(PortViewMode::List),
        ..Default::default()
    });
    assert!(
        started.elapsed() < Duration::from_millis(100),
        "the command returned before SQLite answered: {:?}",
        started.elapsed()
    );
    slow.release();
    service.shutdown();
}

#[tokio::test]
async fn marking_a_result_seen_returns_before_a_slow_database_answers() {
    let _serial = serial().lock().await;
    let db = database();
    let slow = Arc::new(GateStore::new(Arc::new(db.ports_store()), true));
    let store: Arc<dyn PortStore> = slow.clone();
    let local: Arc<dyn LocalGameStore> = Arc::new(db.local_game_store());
    let catalog = Arc::new(FakeCatalog::new(vec![entry()], None, Vec::new()));
    let (service, rx) = start(service_config(store, local, catalog));
    wait_for_view(&rx, |_| true);
    let mut h = harness(FakeApi::new(), FakeCreds::with(None));
    {
        let shared = Arc::get_mut(&mut h.engine.shared).unwrap();
        shared.ports.pc_ports = Some(service.clone());
    }
    slow.close();
    let started = Instant::now();
    h.engine.ports_mark_seen("qcat_lantern".into());
    assert!(
        started.elapsed() < Duration::from_millis(100),
        "mark seen returned before SQLite answered: {:?}",
        started.elapsed()
    );
    slow.release();
    service.shutdown();
}

#[tokio::test]
async fn a_changed_ports_view_reaches_the_snapshot() {
    let _serial = serial().lock().await;
    let h = harness(FakeApi::new(), FakeCreds::with(None));
    let mut view = PortsView::default();
    view.catalog.state = PortCatalogState::Ready;
    view.catalog.fetched_at = Some(1_793_220_348);
    view.catalog.entry_count = 1;
    view.unseen_count = 2;
    h.engine.on_ports_event(PortsEvent::Changed {
        view: view.clone(),
        completion: None,
    });
    assert_eq!(h.engine.snapshot().ports, view);
}

#[test]
fn the_supplied_pick_payload_matches_the_ui_contract() {
    use crate::engine::pc_ports::{PortSuppliedPick, PortSuppliedStatus};
    let accepted = serde_json::to_value(PortSuppliedPick {
        slot_id: "game".into(),
        path: r"D:\Dumps\game".into(),
        status: PortSuppliedStatus::Accepted,
    })
    .unwrap();
    assert_eq!(accepted["status"], "accepted");
    assert_eq!(accepted["slotId"], "game");

    let rejected = serde_json::to_value(PortSuppliedPick {
        slot_id: "game".into(),
        path: r"D:\Dumps\old".into(),
        status: PortSuppliedStatus::Rejected {
            message: "wrong version".into(),
            accepted_labels: vec!["CUSA03173 01.09".into()],
            packages_found: false,
        },
    })
    .unwrap();
    assert_eq!(rejected["status"]["rejected"]["message"], "wrong version");
    assert_eq!(
        rejected["status"]["rejected"]["acceptedLabels"][0],
        "CUSA03173 01.09"
    );
    assert_eq!(rejected["status"]["rejected"]["packagesFound"], false);

    let packages = serde_json::to_value(PortSuppliedStatus::Rejected {
        message: "the folder contains game packages".into(),
        accepted_labels: Vec::new(),
        packages_found: true,
    })
    .unwrap();
    assert_eq!(packages["rejected"]["packagesFound"], true);
}

#[test]
fn a_blocked_install_serializes_a_typed_problem() {
    use crate::commands::PortCommandError;
    use crate::engine::pc_ports::PortInstallProblem;

    let error: PortCommandError = PortsError::InstallBlocked(PortInstallProblem::TargetNotEmpty {
        target: r"D:\Ports\Bloodborne".into(),
    })
    .into();
    assert_eq!(
        serde_json::to_value(error).unwrap(),
        serde_json::json!({
            "code": "installBlocked",
            "message": {
                "code": "targetNotEmpty",
                "target": r"D:\Ports\Bloodborne",
            },
        })
    );
}

#[test]
fn packaged_supplied_files_count_towards_the_space_estimate() {
    use crate::engine::pc_ports::supplied_bytes;
    use gamenode_core::ports::plan::{SuppliedChoice, SuppliedSource};

    let dir = tempfile::tempdir().unwrap();
    let base = dir.path().join("base.pkg");
    let update = dir.path().join("update.pkg");
    std::fs::write(&base, vec![1u8; 1_000]).unwrap();
    std::fs::write(&update, vec![2u8; 500]).unwrap();

    // The extracted estimate is twice the package files; the package files themselves are read
    // from the user's disk and are not copied into the install folder.
    assert_eq!(
        supplied_bytes(&[SuppliedChoice {
            slot: "game".into(),
            source: SuppliedSource::Packages {
                base: base.to_string_lossy().into_owned(),
                update: Some(update.to_string_lossy().into_owned()),
            },
        }]),
        3_000
    );
    assert_eq!(
        supplied_bytes(&[SuppliedChoice {
            slot: "game".into(),
            source: SuppliedSource::Packages {
                base: base.to_string_lossy().into_owned(),
                update: None,
            },
        }]),
        2_000
    );
}

#[test]
fn a_preferences_patch_distinguishes_a_missing_folder_from_null() {
    use crate::engine::pc_ports::PortPreferencesPatch;
    let missing: PortPreferencesPatch = serde_json::from_str("{}").unwrap();
    assert_eq!(missing.last_parent_folder, None);
    assert_eq!(missing.install_format, None);
    let cleared: PortPreferencesPatch =
        serde_json::from_str(r#"{"lastParentFolder":null}"#).unwrap();
    assert_eq!(cleared.last_parent_folder, Some(None));
    let set: PortPreferencesPatch =
        serde_json::from_str(r#"{"lastParentFolder":"D:\\Ports"}"#).unwrap();
    assert_eq!(set.last_parent_folder, Some(Some(r"D:\Ports".into())));
    let format: PortPreferencesPatch =
        serde_json::from_str(r#"{"installFormat":"archive"}"#).unwrap();
    assert_eq!(
        format.install_format,
        Some(gamenode_core::ports::store::InstallFormatPreference::Archive)
    );
}

#[tokio::test]
async fn progress_is_coalesced_to_the_latest_value_per_job() {
    let _serial = serial().lock().await;
    let seen = Arc::new(Mutex::new(Vec::<PortProgress>::new()));
    let sink = Arc::clone(&seen);
    let publisher =
        crate::engine::PortProgressPublisher::new(tokio::runtime::Handle::current(), move |tick| {
            sink.lock().unwrap().push(tick)
        });
    for done in 1..=20 {
        publisher.publish(PortProgress {
            job_id: "job-1".into(),
            phase: PortProgressPhase::Downloading,
            slot_id: None,
            bytes_done: done,
            bytes_total: 100,
        });
    }
    tokio::time::sleep(Duration::from_millis(350)).await;
    let seen = seen.lock().unwrap();
    assert!(
        seen.len() <= 2,
        "twenty ticks burst into {} events",
        seen.len()
    );
    assert_eq!(seen.last().map(|tick| tick.bytes_done), Some(20));
}

#[tokio::test(flavor = "multi_thread")]
async fn a_completed_install_appears_in_the_library_without_a_manual_rescan() {
    let _serial = serial().lock().await;
    let mut h = harness(FakeApi::new(), FakeCreds::with(None));
    let db = database();
    let ports_store: Arc<dyn PortStore> = Arc::new(db.ports_store());
    let local_store: Arc<dyn LocalGameStore> = Arc::new(db.local_game_store());
    {
        let shared = Arc::get_mut(&mut h.engine.shared).unwrap();
        shared.ports.local_games = Some(local_store.clone());
        shared.ports.port_store = Some(ports_store.clone());
        shared.state.get_mut().unwrap().library = gamenode_core::library::LibraryMachine::new(
            crate::providers::load_bundled(
                gamenode_core::provider::Platform::current().expect("a supported platform"),
            )
            .providers,
            Default::default(),
        );
    }
    let folder = tempfile::tempdir().unwrap();
    let executable = folder.path().join("Lantern Engine.exe");
    std::fs::write(&executable, b"fixture").unwrap();
    let registration = Registration {
        id: "port-1".into(),
        title: "Bloodborne".into(),
        executable: executable.to_string_lossy().into_owned(),
        file_identity: "1:2:3".into(),
        root: folder.path().to_string_lossy().into_owned(),
        working_directory: folder.path().to_string_lossy().into_owned(),
        arguments: Vec::new(),
        gameplay: Vec::new(),
        launchers: Vec::new(),
        revision: 1,
        removed: false,
        rediscovery_allowed: false,
        transferred_from: None,
        custom_cover: None,
        available: true,
    };
    // An entry the sign-in scan must find: seeing it proves that scan already read the store, so
    // it cannot be the scan that picks up the install below.
    local_store
        .save_registration(&Registration {
            id: "earlier".into(),
            title: "Earlier".into(),
            file_identity: "4:5:6".into(),
            ..registration.clone()
        })
        .unwrap();
    h.signed_out().await;
    h.sign_in("token").await;
    h.until("sign-in scan finished", |snapshot| {
        snapshot.library.as_ref().is_some_and(|library| {
            !library.scanning && library.rows.iter().any(|row| row.key == "manual:earlier")
        })
    })
    .await;

    let installation = PortInstallation {
        registration_id: registration.id.clone(),
        catalog_id: "qcat_lantern".into(),
        slug: "bloodborne-pc".into(),
        port_name: "Lantern Engine".into(),
        installed_version: "v0.9.38".into(),
        install_folder: registration.root.clone(),
        environment: Default::default(),
        job_id: "job-1".into(),
    };
    let job = PortJobRow {
        id: "job-1".into(),
        catalog_id: "qcat_lantern".into(),
        slug: "bloodborne-pc".into(),
        port_name: "Lantern Engine".into(),
        release_version: Some("v0.9.38".into()),
        install_folder: Some(registration.root.clone()),
        phase: PortJobPhase::Completed,
        created_paths: Vec::new(),
        registration_id: Some(registration.id.clone()),
        error: None,
        failure_output: None,
        seen: false,
        created_at: 1,
        updated_at: 1,
        finished_at: Some(1),
    };
    ports_store
        .commit_install(&job, &registration, &installation)
        .unwrap();

    h.engine
        .port_install_completed(gamenode_platform::ports::InstallCompletion {
            job_id: job.id.clone(),
            registration,
            installation,
            match_input: PortMatchInput::None,
        });

    h.until("the installed port is a library row", |snapshot| {
        snapshot.library.as_ref().is_some_and(|library| {
            library
                .rows
                .iter()
                .any(|row| row.key == "manual:port-1" && row.title == "Bloodborne")
        })
    })
    .await;
}

/// Records the exact host plan and exposes controlled native job transitions.
struct ReviewRunner {
    store: Arc<dyn PortStore>,
    plans: Mutex<Vec<InstallJobRequest>>,
}
impl InstallRunner for ReviewRunner {
    fn enqueue(&self, _: InstallJobRequest) -> Result<(), JobError> {
        panic!("plugin install must use the guarded runner");
    }
    fn enqueue_checked(
        &self,
        request: InstallJobRequest,
        check: gamenode_platform::ports::job_runner::InstallAuthority,
    ) -> Result<(), JobError> {
        if !check() {
            return Err(JobError::Closed);
        }
        self.store.save_job(&PortJobRow {
            id: request.job_id.clone(),
            catalog_id: request.plan.catalog_id.clone(),
            slug: "fixture".into(),
            port_name: "Fixture".into(),
            release_version: None,
            install_folder: Some(request.plan.target.clone()),
            phase: PortJobPhase::Queued,
            created_paths: vec![],
            registration_id: None,
            error: None,
            failure_output: None,
            seen: false,
            created_at: 1,
            updated_at: 1,
            finished_at: None,
        })?;
        self.plans.lock().unwrap().push(request);
        Ok(())
    }
    fn cancel(&self, id: &str) -> bool {
        if let Ok(Some(mut row)) = self.store.job(id)
            && !row.phase.is_terminal()
        {
            row.phase = PortJobPhase::Cancelled;
            self.store.save_job(&row).unwrap();
            return true;
        }
        false
    }
    fn complete_with_executable(&self, _: &str, _: &str) -> Result<(), JobError> {
        Err(JobError::Closed)
    }
    fn awaiting_jobs(&self) -> Result<Vec<PortJobRow>, JobError> {
        Ok(vec![])
    }
    fn active_job(&self) -> Option<String> {
        None
    }
    fn queued_jobs(&self) -> Vec<String> {
        vec![]
    }
    fn is_active(&self, _: &str) -> bool {
        false
    }
    fn shutdown(&self) {}
}

#[tokio::test]
async fn plugin_guided_setup_keeps_the_host_plan_and_waits_for_native_completion() {
    let _serial = serial().lock().await;
    let db = database();
    let store: Arc<dyn PortStore> = Arc::new(db.ports_store());
    let local: Arc<dyn LocalGameStore> = Arc::new(db.local_game_store());
    let catalog = Arc::new(FakeCatalog::new(
        vec![entry()],
        Some(entry()),
        vec![release(Some(format!("sha256:{}", "a".repeat(64))), None)],
    ));
    let (service, events) = start(service_config(store.clone(), local, catalog));
    service.open();
    let view = wait_for_view(&events, |v| v.catalog.state == PortCatalogState::Ready);
    let runner = Arc::new(ReviewRunner {
        store: store.clone(),
        plans: Mutex::new(vec![]),
    });
    service.set_runner_for_test(runner.clone());
    let mut h = harness(FakeApi::new(), FakeCreds::with(None));
    Arc::get_mut(&mut h.engine.shared).unwrap().ports.pc_ports = Some(service.clone());
    h.engine.on_ports_event(PortsEvent::Changed {
        view,
        completion: None,
    });
    let engine = h.engine.clone();
    let result = tokio::spawn(async move {
        engine
            .review_plugin_port(
                "qcat_lantern".into(),
                gamenode_core::ports::view::PortPluginRequest {
                    id: String::new(),
                    catalog_id: String::new(),
                    plugin_id: "fixture.plugin".into(),
                    publisher_fingerprint: "publisher".into(),
                    sources: vec![],
                },
                Arc::new(|| Ok(())),
            )
            .await
    });
    let review = tokio::time::timeout(Duration::from_secs(5), async {
        loop {
            if let Some(r) = h.engine.snapshot().ports.plugin_request {
                break r;
            }
            tokio::task::yield_now().await;
        }
    })
    .await
    .unwrap();
    assert!(!result.is_finished());
    assert!(runner.plans.lock().unwrap().is_empty());
    let parent = tempfile::tempdir().unwrap();
    let mut request = PortInstallRequest {
        plugin_request_id: Some("edited".into()),
        catalog_id: review.catalog_id.clone(),
        parent_folder: parent.path().to_string_lossy().into_owned(),
        supplied: vec![],
        accept_unverified_checksum: false,
        accept_malware_flag: false,
        accept_unverified_release: false,
        retry_job_id: None,
    };
    assert!(h.engine.ports_install(request.clone()).await.is_err());
    assert!(runner.plans.lock().unwrap().is_empty());
    request.plugin_request_id = None;
    assert!(
        h.engine
            .plugin_port_install_check(&request)
            .unwrap()
            .is_none(),
        "an unrelated manual install is not fenced by the open review"
    );
    request.plugin_request_id = Some(review.id.clone());
    let native = h.engine.ports_install(request).await.unwrap().unwrap();
    h.engine.dismiss_plugin_port(review.id);
    tokio::time::sleep(Duration::from_millis(300)).await;
    assert!(!result.is_finished(), "queued is not completed");
    assert_eq!(
        runner.plans.lock().unwrap()[0].plan.catalog_id,
        "qcat_lantern"
    );
    let mut row = store.job(&native).unwrap().unwrap();
    row.phase = PortJobPhase::AwaitingExecutable;
    store.save_job(&row).unwrap();
    tokio::time::sleep(Duration::from_millis(300)).await;
    assert!(
        !result.is_finished(),
        "executable selection is not completed"
    );
    row.phase = PortJobPhase::Completed;
    store.save_job(&row).unwrap();
    tokio::time::timeout(Duration::from_secs(5), result)
        .await
        .unwrap()
        .unwrap()
        .unwrap();
    service.shutdown();
}
