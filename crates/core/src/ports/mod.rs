//! Adapter interfaces implemented outside `core`, and the PC ports domain they persist.
//!
//! Settings persistence, credential storage, the GameNode auth API and opening the system browser,
//! plus what provider scans need from the host: read-only file access ([`HostFiles`]) and root
//! resolution ([`RootResolver`]). Library, game API and tracking interfaces sit next to the code
//! that uses them (`library`, `game_api`) or arrive with their roadmap steps.
//!
//! The PC ports catalog model, overlay, install plan, job phases and durable state live in the
//! submodules; the platform implements [`PortStore`] over SQLite and executes the plan.

pub mod catalog;
pub mod fallback;
pub mod job;
pub mod matching;
pub mod overlay;
pub mod plan;
pub mod store;
pub mod view;

pub use catalog::{
    AcceptedHash, CatalogArt, CatalogDeveloper, CatalogEntry, CatalogGame, CatalogProject,
    CatalogSnapshot, CheckingRelease, CopyRoot, ExecutableRoles, Extractor, FromPackage,
    HashAlgorithm, LauncherRecipe, Placement, PortAsset, PortRelease, PreferredExecutables,
    RecipeError, ReleaseScan, ScanVerdict, SetupFile, SetupKind, VerifiedRelease, WithdrawnRelease,
    is_safe_relative_path, is_valid_env_name,
};
pub use fallback::{FallbackAsset, FallbackEntry, FallbackReleases};
pub use job::{PortJobPhase, SuppliedStep, TransitionError};
pub use overlay::{
    Overlay, OverlayEntry, OverlayError, OverlaySetupFile, SUPPORTED_SCHEMA_VERSION,
};
pub use plan::{
    EXTRACTED_SIZE_ESTIMATE, InstallPlanRequest, InstallRisk, PlanError, PlannedAsset,
    PlannedRelease, PlannedSlot, PortInstallPlan, RegistrationTemplate, SUPPORTED_FORMATS,
    SuppliedChoice, SuppliedSource, folder_name, join_folder, join_relative,
    newest_installable_release, plan_install, sanitize_folder_name, select_asset, select_release,
    select_release_for, space_estimate,
};
pub use store::{
    CopySearchPreferences, CopySearchRoot, InstallFormatPreference, PortInstallation,
    PortJobResume, PortJobRow, PortOverlayRow, PortPlatformFilter, PortPreferences, PortStore,
    PortViewMode,
};
pub use view::{
    CopySearchOutcome, CopySearchPreferencesView, CopySearchReason, CopySearchRootView,
    FoundCopyView, PortArgumentKind, PortArgumentSpec, PortArtKind, PortArtView, PortCatalogError,
    PortCatalogState, PortCatalogStatus, PortDetailView, PortEntryView, PortFiltersView,
    PortHelperToolView, PortInstallBlockReason, PortInstallationView, PortJobFailure,
    PortJobOutcome, PortJobPhaseView, PortJobView, PortLink, PortNoAssetReason, PortPackageOption,
    PortPlacementRoot, PortPlatform, PortPreferencesView, PortProgress, PortProgressPhase,
    PortReleaseView, PortSetupKind, PortSetupSlot, PortToolsCacheView, PortsView,
};

use async_trait::async_trait;
use url::Url;

use crate::auth::{SessionError, SignInFailure, User};
use crate::callback::Provider;
use crate::credential::{SessionCredential, StorageMethod};
use crate::settings::{AppPreferences, Settings, WindowGeometry};

/// Failure to read or write local state. Messages are safe to show: no credentials or URLs.
#[derive(Clone, Debug, PartialEq, Eq, thiserror::Error)]
pub enum StorageError {
    /// The database was written by a newer version of GameNode Desktop and was left untouched.
    #[error("the local database uses schema {found}, but this version supports up to {supported}")]
    NewerSchema { found: u32, supported: u32 },
    /// A migration failed and was rolled back; the database was left at the previous version.
    #[error("local database migration {version} failed and was rolled back")]
    MigrationFailed { version: u32 },
    #[error("the local database could not be used: {0}")]
    Failed(String),
}

/// Durable, non-secret settings.
pub trait SettingsStore: Send + Sync {
    fn load(&self) -> Result<Settings, StorageError>;
    fn save(&self, settings: &Settings) -> Result<(), StorageError>;

    /// Persists only window geometry, leaving application preferences and the other settings
    /// untouched. Geometry and preference saves write disjoint keys, so either may land last.
    fn save_window(&self, window: Option<WindowGeometry>) -> Result<(), StorageError>;

    /// Persists every application preference as its own key, leaving window geometry and the
    /// other settings untouched.
    fn save_preferences(&self, preferences: &AppPreferences) -> Result<(), StorageError>;

    /// The last completed watched-folder check, as unix seconds. It lives in the same settings
    /// store so the status bar can show it after a restart.
    fn load_discovery_last_checked_at(&self) -> Result<Option<i64>, StorageError> {
        Ok(None)
    }

    /// Records a completed watched-folder check.
    fn save_discovery_last_checked_at(&self, _at: i64) -> Result<(), StorageError> {
        Ok(())
    }
}

/// Why a credential operation failed. Deliberately not "unavailable": absence of a credential
/// service is decided once, when the store is selected, never per operation.
#[derive(Clone, Copy, Debug, PartialEq, Eq, thiserror::Error)]
pub enum CredentialError {
    /// The credential service exists but is locked or refused access.
    #[error("the credential store is locked or access was denied")]
    Locked,
    #[error("the credential store failed")]
    Failed,
}

/// Where the session credential lives. All calls may block; run them on a blocking worker.
pub trait CredentialStore: Send + Sync {
    fn method(&self) -> StorageMethod;
    fn load(&self) -> Result<Option<SessionCredential>, CredentialError>;
    fn save(&self, credential: &SessionCredential) -> Result<(), CredentialError>;
    /// Deleting a credential that does not exist succeeds.
    fn delete(&self) -> Result<(), CredentialError>;
}

/// The existing GameNode auth endpoints.
#[async_trait]
pub trait AuthApi: Send + Sync {
    /// Starts a provider sign-in (`POST /v1/auth/sign-in/social`) and returns the URL for the
    /// system browser (the authorization proxy URL).
    async fn begin_sign_in(
        &self,
        provider: Provider,
        success_url: &str,
        failure_url: &str,
    ) -> Result<Url, SignInFailure>;

    /// `GET /v1/auth/get-session` with the credential as a bearer token.
    async fn get_session(&self, credential: &SessionCredential) -> Result<User, SessionError>;

    /// `POST /v1/auth/sign-out`. `Err` means invalidation could not be confirmed.
    async fn sign_out(&self, credential: &SessionCredential) -> Result<(), ()>;
}

/// Opens a URL in the user's default browser.
#[derive(Clone, Copy, Debug, PartialEq, Eq, thiserror::Error)]
#[error("could not open the system browser")]
pub struct BrowserError;

/// Opens a URL in the user's default browser.
pub trait BrowserOpener: Send + Sync {
    fn open(&self, url: &Url) -> Result<(), BrowserError>;
}

/// Why a provider URI could not be handed to the operating system.
#[derive(Clone, Copy, Debug, PartialEq, Eq, thiserror::Error)]
pub enum UriError {
    /// Nothing on this computer handles the URI's scheme (the store client is not installed).
    #[error("no application handles this kind of link")]
    NoHandler,
    #[error("the link could not be opened")]
    Failed,
    /// The operating-system URI handler cannot apply the requested execution customization.
    #[error("URI handlers cannot apply this launch customization")]
    Unsupported,
}

/// Hands one provider-declared URI (`steam://rungameid/620`) to the OS handler for its scheme.
///
/// Separate from [`BrowserOpener`], which only opens web pages: the two have different rules about
/// which URLs they accept. The URI is passed as a single argument, never through a shell. All calls
/// may block until the OS has accepted the URI; run them on a blocking worker.
pub trait UriOpener: Send + Sync {
    fn open(&self, uri: &Url) -> Result<(), UriError>;

    /// Opens a custom URI only when the handler can honor every supplied execution field.
    /// Existing handlers support only the URI itself; they must not silently ignore argv, cwd or
    /// environment changes.
    fn open_custom(
        &self,
        uri: &Url,
        arguments: &[String],
        working_directory: &str,
        environment: &crate::drm_free::LaunchEnvironmentDelta,
    ) -> Result<(), UriError> {
        if !arguments.is_empty() || !working_directory.is_empty() || !environment.is_empty() {
            return Err(UriError::Unsupported);
        }
        self.open(uri)
    }
}

/// Read-only file access for provider scanners.
///
/// Paths are plain strings in the host's own style (`C:\Games\Steam` on Windows, `/home/me/.steam`
/// on Linux), so scanners can be tested on any OS with an in-memory double. All calls may block.
pub trait HostFiles: Send + Sync {
    fn read_to_string(&self, path: &str) -> std::io::Result<String>;
    /// File and folder names (not full paths) directly inside `path`.
    fn read_dir(&self, path: &str) -> std::io::Result<Vec<String>>;
    fn is_dir(&self, path: &str) -> bool;
    /// The real path with links resolved; fails if the path does not exist.
    fn canonicalize(&self, path: &str) -> std::io::Result<String>;
}

/// Turns the location hints of a provider manifest into concrete host paths.
pub trait RootResolver: Send + Sync {
    /// Replaces a leading `~` with the user's home folder. `None` if the home folder is unknown.
    fn expand_home(&self, path: &str) -> Option<String>;
    /// A string value under a Windows registry key. `key` names its hive as `HKCU\subkey` or
    /// `HKLM\subkey`. Always `None` where there is no registry.
    fn registry_string(&self, key: &str, value: &str) -> Option<String>;
}

/// A process identity includes creation time because operating systems reuse pids.
#[derive(Clone, Debug, PartialEq, Eq, PartialOrd, Ord)]
pub struct ProcessIdentity {
    pub pid: u32,
    pub created_at: std::time::SystemTime,
}

#[derive(Clone, Debug, PartialEq, Eq, PartialOrd, Ord)]
pub struct ProcessInfo {
    pub pid: u32,
    pub created_at: std::time::SystemTime,
    pub exe_path: String,
    pub parent: Option<ProcessIdentity>,
    /// The store app a launch wrapper or compatibility layer reports for this process.
    pub store_app: Option<StoreApp>,
}

/// The store app an execution wrapper reports for the process it hosts.
#[derive(Clone, Debug, PartialEq, Eq, PartialOrd, Ord)]
pub struct StoreApp {
    /// The provider id, matching `StoredEntry.provider`.
    pub source: String,
    /// The provider-local app id, matching `StoredEntry.store_id`.
    pub id: String,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq, thiserror::Error)]
pub enum ProcessError {
    #[error("process tracking is unavailable on this platform")]
    Unsupported,
    #[error("the process could not be inspected or watched")]
    Failed,
}

/// Read executable paths and observe exits. Calls may block; adapters own all OS handles.
pub trait Processes: Send + Sync {
    fn list(&self) -> Result<Vec<ProcessInfo>, ProcessError>;
    /// Calls `on_exit` once with the actual exit time. A failed watch falls back to listings.
    fn watch(
        &self,
        process: &ProcessInfo,
        on_exit: Box<dyn FnOnce(std::time::SystemTime) + Send>,
    ) -> Result<(), ProcessError>;
}

/// Durable playtime operations. The engine runs these on its FIFO storage thread.
/// Every account-scoped operation must include the owning account id.
pub trait PlaytimeStore: Send + Sync {
    fn load_source(&self) -> Result<crate::playtime::PlaytimeSource, StorageError>;
    fn save_source(&self, source: crate::playtime::PlaytimeSource) -> Result<(), StorageError>;
    fn open_session(&self, session: &crate::playtime::Session) -> Result<(), StorageError>;
    fn checkpoint(&self, account: &str, id: &str, at: i64) -> Result<(), StorageError>;
    fn close_session(
        &self,
        account: &str,
        id: &str,
        at: i64,
        game_id: Option<u64>,
    ) -> Result<(), StorageError>;
    /// Startup-only repair, across all accounts, before tracking begins.
    fn recover(&self) -> Result<(), StorageError>;
    fn sessions(&self, account: &str) -> Result<Vec<crate::playtime::Session>, StorageError>;
    fn totals(&self, account: &str) -> Result<Vec<crate::playtime::Total>, StorageError>;
    fn save_total(&self, total: &crate::playtime::Total) -> Result<(), StorageError>;
    fn load_sync(&self) -> Result<crate::sync::SyncPreferences, StorageError>;
    fn save_sync(&self, preferences: crate::sync::SyncPreferences) -> Result<(), StorageError>;
    /// The last completed submission pass for one account, if a pass ever completed.
    fn load_sync_summary(
        &self,
        account: &str,
    ) -> Result<Option<crate::sync::SyncSummary>, StorageError>;
    fn save_sync_summary(
        &self,
        account: &str,
        summary: crate::sync::SyncSummary,
    ) -> Result<(), StorageError>;
}

/// The absolute provider-total endpoint; measured sessions have no sender in this step.
#[async_trait]
pub trait PlaytimeApi: Send + Sync {
    async fn submit(
        &self,
        credential: &SessionCredential,
        total: &crate::playtime::Submission,
    ) -> Result<(), crate::playtime::SubmitError>;
}
