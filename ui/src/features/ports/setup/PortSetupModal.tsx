import React, { useEffect, useMemo, useState } from 'react';
import { SegmentedControl } from '@mantine/core';
import { IconLoader2, IconPackage, IconTrash, IconX } from '@tabler/icons-react';
import { FloatingModal } from '../../../components/FloatingModal';
import { Pill, Switch } from '../../../components/ui';
import { commands } from '../../../api';
import {
  usePortDetail,
  usePortProgress,
  usePortsView,
  type CopySearchOutcome,
  type CopySearchRoot,
  type FoundCopyView,
  type PortCommandError,
  type PortPluginSource,
  type PortEntryView,
  type PortInstallBlockReason,
  type PortInstallProblem,
  type PortPackageOption,
  type PortProgress,
  type PortProgressPhase,
  type PortReleaseView,
  type PortSetupSlot,
  type PortSuppliedChoice,
} from '../../../api/ports';
import { useAppInfo } from '../../../api/useSnapshot';
import { useI18n } from '../../../i18n';
import { formatI18n } from '../../library/formatters';
import { formatBytes, formatPortDate, versionLabel } from '../catalog/format';
import { closePortSetup, createSetupId, usePortSetupStore } from './setupStore';
import { openSettingsModal } from '../../../store/uiStore';

interface SlotSelection {
  mode: 'direct' | 'package';
  /** Direct pick, or the base package in package mode. */
  path: string | null;
  /** Update package in package mode; null when the extractor needs none. */
  updatePath: string | null;
}

interface SlotPickError {
  message: string;
  acceptedLabels: string[];
  /** The folder holds console packages; point at the package option. */
  packagesFound: boolean;
}

/** The one copy search the setup modal shows; a new search replaces it. */
interface CopySearchView {
  slotId: string;
  busy: boolean;
  outcome?: CopySearchOutcome;
  error?: string;
}

const cardClass =
  'flex flex-col gap-sm rounded-sm border border-border-subtle bg-secondary p-md';
const sectionTitleClass = 'text-sm font-semibold text-text-default';
const hintClass = 'text-xs text-text-dimmed';
const secondaryButtonClass =
  'inline-flex items-center justify-center gap-1.5 rounded-sm border border-border-subtle bg-raised px-md py-compact text-sm font-medium text-text-default transition-colors hover:bg-surface focus-visible:ring-2 focus-visible:ring-brand focus-visible:outline-none disabled:cursor-not-allowed disabled:opacity-50';
const primaryButtonClass =
  'inline-flex items-center justify-center gap-1.5 rounded-sm border border-transparent bg-brand px-md py-compact text-sm font-semibold text-on-primary transition-colors hover:bg-brand-4 focus-visible:ring-2 focus-visible:ring-brand focus-visible:outline-none disabled:cursor-not-allowed disabled:opacity-50';
const chipClass =
  'inline-flex items-center rounded-full border border-border-subtle bg-raised px-2 py-0.5 text-[11px] font-medium text-text-dimmed';
const chipStrongClass =
  'inline-flex items-center rounded-full border border-brand bg-accent-subtle px-2 py-0.5 text-[11px] font-semibold text-text-default';

function blockReasonMessage(
  reason: PortInstallBlockReason,
  t: (key: string) => string,
): string {
  switch (reason) {
    case 'withdrawn':
      return t('Ports::This port was withdrawn upstream.');
    case 'noVerifiedRelease':
      return t('Ports::No verified release is available, so Install is unavailable.');
    case 'notReviewed':
      return t('Ports::This recipe has not been reviewed for Linux.');
    case 'consoleExtraction':
      return t(
        'Ports::This recipe needs the Windows console-package extractor, which is not available on Linux.',
      );
    case 'installerOnly':
      return t('Ports::The Windows download is an installer, which GameNode does not run.');
    case 'noWindowsAsset':
      return t('Ports::No Windows download is available.');
    case 'noLinuxAsset':
      return t('Ports::No native Linux download is available.');
    case 'missingAsset':
      return t('Ports::The Windows download is missing from the release.');
    case 'noExecutable':
      return t("Ports::None of the port's expected executables is available.");
    default:
      return t('Ports::Install is unavailable for this entry.');
  }
}

function progressLabel(
  phase: PortProgressPhase,
  t: (key: string) => string,
): string {
  switch (phase) {
    case 'hashing':
      return t('Ports::Hashing the selection…');
    case 'extractingPackage':
      return t('Ports::Extracting the package…');
    case 'copying':
      return t('Ports::Copying the selection…');
    default:
      return t('Ports::Checking the selection…');
  }
}

/** Words a typed plan refusal. The host never sends a plan error as a raw string. */
function installProblemMessage(
  problem: PortInstallProblem,
  t: (key: string) => string,
  locale: string,
): string {
  switch (problem.code) {
    case 'targetNotEmpty':
      return t(
        'Ports::That install folder already contains files. Choose another parent folder and try again.',
      );
    case 'targetInsideLibrary':
      return t(
        "Ports::The install folder is inside another library entry's folder. Choose another parent folder.",
      );
    case 'notEnoughSpace':
      return formatI18n(
        t('Ports::Not enough free space: the install needs {} and only {} is available.'),
        formatBytes(problem.required, locale),
        formatBytes(problem.available, locale),
      );
    case 'missingRequiredUpdate':
      return formatI18n(
        t('Ports::The base package needs update {}. Choose the update package too.'),
        problem.version,
      );
    case 'withdrawn':
      return formatI18n(t('Ports::This release was withdrawn: {}'), problem.reason);
    case 'releaseUnavailable':
      return t('Ports::The selected release is no longer available upstream.');
    case 'noVerifiedRelease':
      return t('Ports::This port has no verified release.');
    case 'noWindowsAsset':
    case 'noMatchingAsset':
      return t('Ports::No Windows download is available.');
    case 'noLinuxAsset':
      return t('Ports::No native Linux download is available.');
    case 'unknownAssetFormat':
    case 'unsupportedFormat':
      return formatI18n(
        t('Ports::The Windows download uses an unsupported format: {}'),
        problem.code === 'unsupportedFormat' ? problem.format : problem.filename,
      );
    case 'noChecksum':
      return t('Ports::The download has no checksum to verify.');
    case 'missingSlot':
      return formatI18n(
        t('Ports::Choose a file or folder for {}.'),
        problem.label,
      );
    case 'other':
    default:
      return t('Ports::The install could not start.');
  }
}

function installErrorMessage(
  error: unknown,
  t: (key: string) => string,
  locale: string,
): string {
  const command = error as Partial<PortCommandError> | null;
  if (
    command &&
    command.code === 'installBlocked' &&
    command.message &&
    typeof command.message === 'object'
  ) {
    return installProblemMessage(command.message as PortInstallProblem, t, locale);
  }
  return t('Ports::The install could not start.');
}

function releaseFromEntry(entry: PortEntryView | null): PortReleaseView | null {
  if (!entry?.version) return null;
  return {
    version: entry.version,
    releasedAt: null,
    verified: entry.verified,
    withdrawn: entry.withdrawn,
    assetName: null,
    assetFormat: null,
    sizeBytes: null,
    checksumVerified: entry.verified,
    requiresChecksumConfirmation: false,
    malwareFlag: null,
  };
}

function selectionIsComplete(
  slot: PortSetupSlot,
  selection: SlotSelection | undefined,
): boolean {
  if (!selection?.path) return false;
  if (selection.mode === 'direct') return true;
  if (!slot.packageOption) return false;
  return !slot.packageOption.requiresUpdate || Boolean(selection.updatePath);
}

function buildSupplied(
  slots: PortSetupSlot[],
  selections: Record<string, SlotSelection | undefined>,
): PortSuppliedChoice[] {
  const supplied: PortSuppliedChoice[] = [];
  for (const slot of slots) {
    const selection = selections[slot.id];
    if (!selection?.path) continue;
    if (selection.mode === 'package') {
      if (!selectionIsComplete(slot, selection)) continue;
      supplied.push({ slotId: slot.id, path: selection.path, package: true });
      if (selection.updatePath) {
        supplied.push({
          slotId: slot.id,
          path: selection.updatePath,
          package: true,
          update: true,
        });
      }
    } else {
      supplied.push({ slotId: slot.id, path: selection.path });
    }
  }
  return supplied;
}

interface RequirementRowProps {
  sources?: PortPluginSource[];
  onSource?: (source: PortPluginSource, update?: boolean) => void;
  slot: PortSetupSlot;
  selection: SlotSelection | undefined;
  error: SlotPickError | undefined;
  busy: boolean;
  /** True while any slot is being hashed, so no second pick can start. */
  anyBusy: boolean;
  progress: PortProgress | null;
  onPick: (slot: PortSetupSlot, kind: 'file' | 'folder' | 'package', update?: boolean) => void;
  onModeChange: (slot: PortSetupSlot, mode: 'direct' | 'package') => void;
  onClear: (slotId: string) => void;
  /** Linux offers only the extracted folder: the pinned console extractor is Windows-only. */
  allowPackages?: boolean;
  /** The settings switch; when off, the manual picker is the only way. */
  copySearchEnabled: boolean;
  search: CopySearchView | null;
  onSearch: (slot: PortSetupSlot) => void;
  onCancelSearch: () => void;
  onCloseSearch: () => void;
  onOpenSettings: () => void;
  onAddFolder: (slot: PortSetupSlot) => void;
  /** False once the list holds ten folders. */
  canAddFolder: boolean;
  /** The effective list: GameNode defaults plus the folders the player added. */
  searchRoots: CopySearchRoot[];
  onToggleSearchRoot: (index: number) => void;
  onRemoveSearchRoot: (index: number) => void;
  onChooseCandidate: (slot: PortSetupSlot, candidate: FoundCopyView) => void;
}

const RequirementRow: React.FC<RequirementRowProps> = ({
  sources, onSource,
  slot,
  selection,
  error,
  busy,
  anyBusy,
  progress,
  onPick,
  onModeChange,
  onClear,
  allowPackages = true,
  copySearchEnabled,
  search,
  onSearch,
  onCancelSearch,
  onCloseSearch,
  onOpenSettings,
  onAddFolder,
  canAddFolder,
  searchRoots,
  onToggleSearchRoot,
  onRemoveSearchRoot,
  onChooseCandidate,
}) => {
  const { t, locale } = useI18n();
  const packageOption: PortPackageOption | null = allowPackages
    ? slot.packageOption
    : null;
  // A slot that can extract console packages opens in package mode. The extracted folder stays
  // available as the other segment, and switching between them clears the old choice.
  const packageMode =
    packageOption != null && (selection?.mode ?? 'package') === 'package';
  const percent =
    progress && progress.bytesTotal > 0
      ? Math.min(100, Math.round((progress.bytesDone / progress.bytesTotal) * 100))
      : null;

  return (
    <div
      data-testid={`port-setup-slot-${slot.id}`}
      data-slot-state={busy ? 'busy' : selection?.path ? 'chosen' : 'empty'}
      className={cardClass}
    >
      <div className="flex flex-wrap items-start justify-between gap-compact">
        <div className="min-w-0 flex-1">
          <h4 className="break-words text-sm font-semibold text-text-default">{slot.label}</h4>
          {slot.prompt && <p className="mt-0.5 break-words text-xs text-text-dimmed">{slot.prompt}</p>}
        </div>
        <span className={slot.required ? chipStrongClass : chipClass}>
          {slot.required ? t('Ports::Required') : t('Ports::Optional')}
        </span>
      </div>

      {packageOption && (
        <div className="flex flex-col gap-1">
          <SegmentedControl
            fullWidth
            size="xs"
            radius="sm"
            color="brand"
            data-testid={`port-setup-mode-${slot.id}`}
            aria-label={formatI18n(
              t('Ports::Game files source for {}'),
              slot.label,
            )}
            value={packageMode ? 'package' : 'direct'}
            onChange={(value) =>
              onModeChange(slot, value === 'package' ? 'package' : 'direct')
            }
            disabled={anyBusy}
            data={[
              { value: 'package', label: t('Ports::Packages (.pkg)') },
              { value: 'direct', label: t('Ports::Extracted folder') },
            ]}
          />
          <p className="text-xs text-text-dimmed">
            {t(
              'Ports::Choose your base package and, when required, the update package. If you already extracted the game folder, choose Extracted folder.',
            )}
          </p>
        </div>
      )}

      {sources && sources.length > 0 && (
        <div className="flex flex-col gap-1">
          <p className={hintClass}>{t('ports.pluginSources')}</p>
          {sources.filter((source) => packageMode ? !source.directory : source.directory === (slot.kind === 'folder')).map((source) => (
            <div key={source.path} className="flex flex-wrap gap-1">
              <button type="button" className={`${secondaryButtonClass} max-w-full whitespace-normal break-all text-left`} disabled={anyBusy || busy} onClick={() => onSource?.(source)}>{source.path}</button>
              {packageMode && slot.packageOption?.requiresUpdate && <button type="button" className={secondaryButtonClass} disabled={anyBusy || busy} onClick={() => onSource?.(source, true)}>{t('ports.pluginUseUpdate')}</button>}
            </div>
          ))}
        </div>
      )}
      {slot.acceptedLabels.length > 0 && (
        <p className="break-words text-xs text-text-dimmed">
          {formatI18n(t('Ports::Accepted: {}'), slot.acceptedLabels.join(', '))}
        </p>
      )}
      {!packageMode && slot.destination && (
        <p className="break-words text-xs text-text-dimmed">
          {formatI18n(t('Ports::Placed at {}'), slot.destination)}
        </p>
      )}
      {!packageMode && !slot.destination && slot.argument && (
        <p className="break-words text-xs text-text-dimmed">
          {formatI18n(t('Ports::Passed as {}'), slot.argument.name)}
        </p>
      )}

      {packageMode && packageOption ? (
        <div className="flex flex-col gap-compact rounded-sm border border-border-subtle bg-body p-sm">
          <div className="flex min-w-0 items-center gap-compact text-xs text-text-dimmed">
            <IconPackage size={15} stroke={1.75} aria-hidden="true" />
            <span className="break-words">
              {formatI18n(t('Ports::Extracted with {}'), packageOption.toolName)}
            </span>
          </div>
          {packageOption.requiresUpdate && (
            <p className="text-xs text-text-dimmed">
              {formatI18n(
                t('Ports::Update {} is required.'),
                packageOption.updateVersion ?? '?',
              )}
            </p>
          )}

          <div className="flex flex-col gap-1">
            <span className="text-xs text-text-dimmed">
              {t('Ports::Base package')}
            </span>
            <div className="flex flex-wrap items-center gap-compact">
              <span className="min-w-0 flex-1 break-all text-xs text-text-default">
                {selection?.path ?? t('Ports::Not chosen yet')}
              </span>
              <button
                type="button"
                data-testid={`port-setup-pick-${slot.id}-base`}
                aria-label={`${t('Ports::Choose base package')}: ${slot.label}`}
                onClick={() => onPick(slot, 'package', false)}
                disabled={anyBusy}
                className={secondaryButtonClass}
              >
                {t('Ports::Choose base package')}
              </button>
            </div>
          </div>

          {packageOption.requiresUpdate && (
            <div className="flex flex-col gap-1">
              <span className="text-xs text-text-dimmed">
                {t('Ports::Update package')}
              </span>
              <div className="flex flex-wrap items-center gap-compact">
                <span className="min-w-0 flex-1 break-all text-xs text-text-default">
                  {selection?.updatePath ?? t('Ports::Not chosen yet')}
                </span>
                <button
                  type="button"
                  data-testid={`port-setup-pick-${slot.id}-update`}
                  aria-label={`${t('Ports::Choose update package')}: ${slot.label}`}
                  onClick={() => onPick(slot, 'package', true)}
                  disabled={anyBusy}
                  className={secondaryButtonClass}
                >
                  {t('Ports::Choose update package')}
                </button>
              </div>
            </div>
          )}
        </div>
      ) : (
        <div className="flex flex-wrap items-center gap-compact">
          <span className="min-w-0 flex-1 break-all text-xs text-text-default">
            {selection?.path ?? t('Ports::Not chosen yet')}
          </span>
          <button
            type="button"
            data-testid={`port-setup-pick-${slot.id}`}
            aria-label={`${slot.kind === 'folder' ? t('Ports::Choose folder') : t('Ports::Choose file')}: ${slot.label}`}
            onClick={() => onPick(slot, slot.kind)}
            disabled={anyBusy}
            className={secondaryButtonClass}
          >
            {slot.kind === 'folder' ? t('Ports::Choose folder') : t('Ports::Choose file')}
          </button>
          {copySearchEnabled && (
            <button
              type="button"
              data-testid={`port-setup-search-action-${slot.id}`}
              aria-label={`${t('Ports::Search my folders')}: ${slot.label}`}
              onClick={() => onSearch(slot)}
              disabled={anyBusy}
              className={secondaryButtonClass}
            >
              {t('Ports::Search my folders')}
            </button>
          )}
          {selection?.path && (
            <button
              type="button"
              data-testid={`port-setup-clear-${slot.id}`}
              aria-label={`${t('Ports::Remove')}: ${slot.label}`}
              onClick={() => onClear(slot.id)}
              disabled={anyBusy}
              className={secondaryButtonClass}
            >
              {t('Ports::Remove')}
            </button>
          )}
        </div>
      )}

      {search && search.slotId === slot.id && (
        <div
          data-testid={`port-setup-search-${slot.id}`}
          className="flex flex-col gap-1 rounded-sm border border-border-subtle bg-body p-sm"
        >
          <div className="flex flex-col gap-1">
            <div className="flex flex-wrap items-center gap-compact">
              <span className="text-xs font-semibold text-text-default">
                {t('Ports::Search folders')}
              </span>
              {canAddFolder ? (
                <button
                  type="button"
                  data-testid={`port-setup-search-add-${slot.id}`}
                  className={secondaryButtonClass}
                  onClick={() => onAddFolder(slot)}
                >
                  {t('Ports::Add folder')}
                </button>
              ) : null}
            </div>
            {searchRoots.length === 0 ? (
              <p className="text-xs text-text-dimmed">
                {t('Ports::No search folder is listed.')}
              </p>
            ) : (
              <ul className="flex flex-col gap-1">
                {searchRoots.map((root, index) => (
                  <li
                    key={root.path}
                    className="flex flex-wrap items-center gap-compact"
                  >
                    <Switch
                      aria-label={formatI18n(
                        t('Ports::Search {}'),
                        root.path,
                      )}
                      checked={root.enabled}
                      onChange={() => onToggleSearchRoot(index)}
                    />
                    <span className="min-w-0 flex-1 break-all text-xs text-text-default">
                      {root.path}
                    </span>
                    {root.suggested ? (
                      <Pill tone="neutral">{t('Ports::Suggested')}</Pill>
                    ) : null}
                    <button
                      type="button"
                      data-testid={`port-setup-search-remove-${slot.id}-${index}`}
                      aria-label={`${t('Ports::Remove')}: ${root.path}`}
                      className={secondaryButtonClass}
                      onClick={() => onRemoveSearchRoot(index)}
                    >
                      <IconTrash size={14} stroke={1.75} aria-hidden="true" />
                    </button>
                  </li>
                ))}
              </ul>
            )}
          </div>
          {search.busy ? (
            <div className="flex flex-wrap items-center gap-compact text-xs text-text-default">
              <IconLoader2
                size={14}
                stroke={1.75}
                className="animate-spin text-brand"
                aria-hidden="true"
              />
              <span role="status" aria-live="polite">
                {t('Ports::Searching your folders…')}
              </span>
              <button
                type="button"
                data-testid={`port-setup-search-cancel-${slot.id}`}
                className={secondaryButtonClass}
                onClick={onCancelSearch}
              >
                {t('Ports::Cancel')}
              </button>
            </div>
          ) : search.error ? (
            <div className="flex flex-col gap-1">
              <p role="alert" className="break-words text-xs text-danger">
                {search.error}
              </p>
              <div className="flex flex-wrap gap-compact">
                <button
                  type="button"
                  className={secondaryButtonClass}
                  onClick={onOpenSettings}
                >
                  {t('Ports::Open Settings')}
                </button>
                <button
                  type="button"
                  className={secondaryButtonClass}
                  onClick={onCloseSearch}
                >
                  {t('Ports::Close')}
                </button>
              </div>
            </div>
          ) : search.outcome?.reason ? (
            <div className="flex flex-wrap items-center gap-compact">
              <p className="text-xs text-text-dimmed">
                {t('Ports::This slot has nothing to search for.')}
              </p>
              <button
                type="button"
                className={secondaryButtonClass}
                onClick={onCloseSearch}
              >
                {t('Ports::Close')}
              </button>
            </div>
          ) : search.outcome && search.outcome.matches.length === 0 ? (
            <div className="flex flex-col gap-1">
              <p className="text-xs text-text-dimmed">
                {t('Ports::No match found.')}
              </p>
              <div className="flex flex-wrap gap-compact">
                <button
                  type="button"
                  className={secondaryButtonClass}
                  onClick={onCloseSearch}
                >
                  {t('Ports::Close')}
                </button>
              </div>
            </div>
          ) : (
            <ul className="flex flex-col gap-1">
              {search.outcome?.matches.map((candidate) => (
                <li key={candidate.id}>
                  <button
                    type="button"
                    data-testid={`port-setup-search-result-${slot.id}-${candidate.id}`}
                    className="flex w-full flex-col gap-0.5 rounded-sm border border-border-subtle bg-raised px-sm py-1 text-left transition-colors hover:bg-surface focus-visible:ring-2 focus-visible:ring-brand focus-visible:outline-none"
                    onClick={() => onChooseCandidate(slot, candidate)}
                  >
                    <span className="min-w-0 break-all text-xs text-text-default">
                      {candidate.path}
                    </span>
                    <span className="text-[11px] text-text-dimmed">
                      {candidate.folder}
                      {candidate.size != null
                        ? ` · ${formatBytes(candidate.size, locale)}`
                        : ''}
                    </span>
                  </button>
                </li>
              ))}
              <li className="flex flex-wrap gap-compact">
                <button
                  type="button"
                  className={secondaryButtonClass}
                  onClick={onCloseSearch}
                >
                  {t('Ports::Close')}
                </button>
              </li>
            </ul>
          )}
        </div>
      )}

      {busy && (
        <div
          data-testid={`port-setup-progress-${slot.id}`}
          role="status"
          aria-live="polite"
          className="flex flex-col gap-1 rounded-sm border border-border-subtle bg-body p-sm"
        >
          <div className="flex items-center gap-compact text-xs text-text-default">
            <IconLoader2
              size={14}
              stroke={1.75}
              className="animate-spin text-brand"
              aria-hidden="true"
            />
            <span>{progressLabel(progress?.phase ?? 'hashing', t)}</span>
            {percent != null && (
              <span className="ml-auto text-text-dimmed">
                {formatI18n(t('Ports::{}%'), percent)}
              </span>
            )}
          </div>
          <div className="h-1.5 overflow-hidden rounded-full bg-raised" aria-hidden="true">
            <div
              className="h-full rounded-full bg-brand transition-[width] duration-200"
              style={{ width: `${percent ?? 15}%` }}
            />
          </div>
        </div>
      )}

      {error && (
        <div
          data-testid={`port-setup-rejected-${slot.id}`}
          role="alert"
          className="rounded-sm border border-danger bg-danger-subtle px-sm py-compact text-xs text-text-default"
        >
          {error.packagesFound && packageOption ? (
            <p className="break-words font-medium">
              {t(
                'Ports::That folder contains game packages. Choose Packages (.pkg) above and pick the base package and, when required, the update package.',
              )}
            </p>
          ) : (
            <>
              <p className="break-words">{error.message || t('Ports::The selection was rejected.')}</p>
              {error.acceptedLabels.length > 0 && (
                <p className="mt-1 break-words text-text-dimmed">
                  {formatI18n(
                    t('Ports::Accepted versions: {}'),
                    error.acceptedLabels.join(', '),
                  )}
                </p>
              )}
            </>
          )}
        </div>
      )}
    </div>
  );
};

/**
 * Guided setup for one catalog entry.
 *
 * Steps: confirm the release, choose the parent folder, satisfy each recipe slot (with the
 * console-package alternative) and accept the safety confirmations. Start closes the modal and
 * hands the request to the host; the job keeps running and its progress lives in PC ports.
 */
export const PortSetupModal: React.FC = () => {
  const { t, locale } = useI18n();
  const { open, catalogId, retryJobId, session, pluginRequestId } = usePortSetupStore();
  const ports = usePortsView();
  const appInfo = useAppInfo();
  // Only the host-reported platform counts: while AppInfo is still loading the modal keeps the
  // Windows behavior instead of briefly hiding package mode on every platform.
  const linux = appInfo?.data?.platform === 'linux';
  const detailQuery = usePortDetail(open ? catalogId : null);

  const entry = catalogId
    ? (ports.entries.find((candidate) => candidate.catalogId === catalogId) ?? null)
    : null;
  const pluginReview = ports.pluginRequest?.id === pluginRequestId ? ports.pluginRequest : null;
  const detail = detailQuery.data ?? null;
  const requirements = detail?.requirements ?? entry?.requirements ?? [];

  const [parentFolder, setParentFolder] = useState<string | null>(
    () => ports.preferences.lastParentFolder,
  );
  const [typedParent, setTypedParent] = useState('');
  const [pickerError, setPickerError] = useState<string | null>(null);
  const [selections, setSelections] = useState<
    Record<string, SlotSelection | undefined>
  >({});
  const [pickErrors, setPickErrors] = useState<Record<string, SlotPickError | undefined>>({});
  const [busySlot, setBusySlot] = useState<string | null>(null);
  const [acceptUnverified, setAcceptUnverified] = useState(false);
  const [acceptUnverifiedRelease, setAcceptUnverifiedRelease] = useState(false);
  const [acceptMalware, setAcceptMalware] = useState(false);
  const [starting, setStarting] = useState(false);
  const [startError, setStartError] = useState<string | null>(null);
  const [copySearch, setCopySearch] = useState<CopySearchView | null>(null);
  /** True once the user has touched a source control, so validation is not shown on a fresh form. */
  const [interacted, setInteracted] = useState(false);
  // A fresh id per setup session so hashing progress never leaks between sessions.
  const setupId = useMemo(createSetupId, [session]);
  const progress = usePortProgress(open ? setupId : null);

  // The verified release can be a Windows-only build. The host then offers the project's newest
  // Linux build, and the user has to opt in before it replaces the verified release.
  const fallback = detail?.fallbackRelease ?? null;
  const fallbackSelected = fallback != null && acceptUnverifiedRelease;
  const fallbackSameVersion =
    fallback != null &&
    detail?.selectedRelease != null &&
    fallback.version === detail.selectedRelease.version;
  const release = fallbackSelected
    ? fallback
    : (detail?.selectedRelease ?? releaseFromEntry(entry));

  // The snapshot may arrive after the modal opened; offer the remembered folder then.
  useEffect(() => {
    if (!parentFolder && ports.preferences.lastParentFolder) {
      setParentFolder(ports.preferences.lastParentFolder);
    }
  }, [parentFolder, ports.preferences.lastParentFolder]);

  // Keep the typed fallback in step with the picker and the remembered folder.
  useEffect(() => {
    setTypedParent(parentFolder ?? '');
  }, [parentFolder]);

  // A new session (another entry) starts from a clean form and a fresh progress key.
  useEffect(() => {
    setSelections({});
    setPickErrors({});
    setBusySlot(null);
    setAcceptUnverified(false);
    setAcceptUnverifiedRelease(false);
    setAcceptMalware(false);
    setStartError(null);
    setStarting(false);
    setInteracted(false);
    setPickerError(null);
  }, [session]);

  if (!open) return null;

  const withdrawn = entry?.withdrawn === true || detail?.selectedRelease?.withdrawn === true;
  const blockReason: PortInstallBlockReason | null = !entry
    ? null
    : withdrawn
      ? 'withdrawn'
      : entry.installable
        ? null
        : (entry.installBlockReason ?? 'noVerifiedRelease');
  const prerelease =
    entry?.prerelease === true ||
    (release != null && !release.verified && !fallbackSelected);
  const releaseDate = formatPortDate(release?.releasedAt, locale);
  const missingRequired = retryJobId
    ? []
    : requirements.filter(
        (slot) => slot.required && !selectionIsComplete(slot, selections[slot.id]),
      );
  const needsChecksumGate =
    release?.requiresChecksumConfirmation === true && !acceptUnverified;
  const needsMalwareGate = Boolean(release?.malwareFlag) && !acceptMalware;
  const needsUnverifiedReleaseGate = fallback != null && !acceptUnverifiedRelease;
  // The list learned that this entry has a fallback, but the detail (with the release card) is
  // still loading. Do not let Start skip the consent the card would ask for.
  const fallbackPending =
    entry?.unverifiedReleaseVersion != null && fallback == null && detailQuery.isLoading;
  const canStart =
    Boolean(entry) &&
    blockReason == null &&
    Boolean(parentFolder) &&
    missingRequired.length === 0 &&
    !needsUnverifiedReleaseGate &&
    !fallbackPending &&
    !needsChecksumGate &&
    !needsMalwareGate &&
    !starting &&
    busySlot == null;

  const handleClose = () => {
    if (starting) return;
    if (pluginRequestId) void commands.portsDismissPluginSetup(pluginRequestId);
    closePortSetup();
  };

  const handlePick = async (
    slot: PortSetupSlot,
    kind: 'file' | 'folder' | 'package',
    update = false,
  ) => {
    if (busySlot) return;
    setInteracted(true);
    setStartError(null);
    setPickErrors((previous) => {
      if (!previous[slot.id]) return previous;
      const next = { ...previous };
      delete next[slot.id];
      return next;
    });
    setBusySlot(slot.id);
    try {
      const result = await commands.portsPickSupplied({
        setupId,
        catalogId: entry?.catalogId ?? null,
        slotId: slot.id,
        kind,
        ...(kind === 'package' ? { update } : {}),
        ...(kind === 'package' ? {} : { extensions: slot.extensions }),
      });
      if (!result) return;
      const status = result.status;
      if (status === 'accepted') {
        setSelections((previous) => {
          const current = previous[slot.id];
          if (kind === 'package') {
            return {
              ...previous,
              [slot.id]: {
                mode: 'package',
                path: update ? (current?.path ?? null) : result.path,
                updatePath: update ? result.path : (current?.updatePath ?? null),
              },
            };
          }
          return {
            ...previous,
            [slot.id]: { mode: 'direct', path: result.path, updatePath: null },
          };
        });
      } else {
        const rejected = status.rejected;
        setPickErrors((previous) => ({
          ...previous,
          [slot.id]: {
            message: rejected.message || t('Ports::The selection was rejected.'),
            acceptedLabels:
              rejected.acceptedLabels.length > 0
                ? rejected.acceptedLabels
                : slot.acceptedLabels,
            packagesFound: rejected.packagesFound === true,
          },
        }));
      }
    } catch {
      setPickErrors((previous) => ({
        ...previous,
        [slot.id]: {
          message: t('Ports::The file could not be checked.'),
          acceptedLabels: slot.acceptedLabels,
          packagesFound: false,
        },
      }));
    } finally {
      setBusySlot(null);
    }
  };

  const handleModeChange = (slot: PortSetupSlot, mode: 'direct' | 'package') => {
    setInteracted(true);
    setStartError(null);
    setPickErrors((previous) => {
      if (!previous[slot.id]) return previous;
      const next = { ...previous };
      delete next[slot.id];
      return next;
    });
    // A different source mode never keeps the old choice: a package path is not a folder and a
    // folder is not a package, so leaving it in place would count as a complete selection.
    setSelections((previous) => ({
      ...previous,
      [slot.id]: { mode, path: null, updatePath: null },
    }));
  };

  const handleClear = (slotId: string) => {
    setSelections((previous) => {
      const next = { ...previous };
      delete next[slotId];
      return next;
    });
  };

  const handleSearch = (slot: PortSetupSlot) => {
    if (!catalogId) return;
    setCopySearch({ slotId: slot.id, busy: true });
    void commands
      .portsSearchCopy({ setupId, catalogId, slotId: slot.id })
      .then((outcome) => setCopySearch({ slotId: slot.id, busy: false, outcome }))
      .catch((cause) =>
        setCopySearch({
          slotId: slot.id,
          busy: false,
          error:
            cause instanceof Error
              ? cause.message
              : t('Ports::The search could not run.'),
        }),
      );
  };

  /** Cancelling or closing the panel stops the host walk and discards its results. */
  const closeCopySearch = () => {
    setCopySearch(null);
    void commands.portsCancelCopySearch().catch(() => undefined);
  };

  const chooseCandidate = (slot: PortSetupSlot, candidate: FoundCopyView) => {
    if (!copySearch?.outcome) return;
    setCopySearch({ ...copySearch, busy: true });
    void commands
      .portsAcceptCopy({
        searchId: copySearch.outcome.searchId,
        candidateId: candidate.id,
      })
      .then((status) => {
        if (status === 'accepted') {
          setSelections((previous) => ({
            ...previous,
            [slot.id]: {
              mode: 'direct',
              path: candidate.path,
              updatePath: null,
            },
          }));
          setInteracted(true);
          setPickErrors((previous) => {
            const next = { ...previous };
            delete next[slot.id];
            return next;
          });
          setCopySearch(null);
          return;
        }
        setPickErrors((previous) => ({
          ...previous,
          [slot.id]: {
            message: status.rejected.message,
            acceptedLabels: status.rejected.acceptedLabels,
            packagesFound: status.rejected.packagesFound,
          },
        }));
        setCopySearch((current) =>
          current ? { ...current, busy: false } : current,
        );
      })
      .catch((cause) =>
        setCopySearch((current) =>
          current
            ? {
                ...current,
                busy: false,
                error:
                  cause instanceof Error
                    ? cause.message
                    : t('Ports::The copy could not be accepted.'),
              }
            : current,
        ),
      );
  };

  /** Adds a folder through the native picker and re-runs the search in place. */
  /** Saves the effective list and re-runs the open search in place. */
  const saveSearchRoots = (roots: CopySearchRoot[]) => {
    const slot = copySearch
      ? requirements.find((candidate) => candidate.id === copySearch.slotId)
      : undefined;
    void (async () => {
      try {
        await commands.portsSavePreferences({
          copySearch: {
            enabled: true,
            roots: roots.map((root) => ({
              path: root.path,
              enabled: root.enabled,
            })),
          },
        });
        if (slot) handleSearch(slot);
      } catch (cause) {
        setCopySearch((current) =>
          current
            ? {
                ...current,
                busy: false,
                error:
                  cause instanceof Error
                    ? cause.message
                    : t('Ports::The search could not run.'),
              }
            : current,
        );
      }
    })();
  };

  const addSearchFolder = (slot: PortSetupSlot) => {
    void (async () => {
      try {
        const current = ports.preferences.copySearch.roots;
        if (current.length >= 10) return;
        const path = await commands.portsPickParent(current[0]?.path ?? null);
        if (!path) return;
        if (current.some((root) => root.path === path)) {
          setCopySearch({
            slotId: slot.id,
            busy: false,
            error: t('settings.ports.copySearch.duplicate'),
          });
          return;
        }
        saveSearchRoots([...current, { path, enabled: true, suggested: false }]);
      } catch (cause) {
        setCopySearch({
          slotId: slot.id,
          busy: false,
          error:
            cause instanceof Error
              ? cause.message
              : t('Ports::The search could not run.'),
        });
      }
    })();
  };

  const toggleSearchRoot = (index: number) => {
    saveSearchRoots(
      ports.preferences.copySearch.roots.map((root, current) =>
        current === index ? { ...root, enabled: !root.enabled } : root,
      ),
    );
  };

  const removeSearchRoot = (index: number) => {
    saveSearchRoots(
      ports.preferences.copySearch.roots.filter(
        (_, current) => current !== index,
      ),
    );
  };

  const handleChooseParent = async () => {
    setPickerError(null);
    try {
      const folder = await commands.portsPickParent(parentFolder);
      if (!folder) return;
      setParentFolder(folder);
      setStartError(null);
      void commands
        .portsSetPreferences({ lastParentFolder: folder })
        .catch(() => undefined);
    } catch {
      // The native picker is unavailable in a plain browser; the row keeps the old value and the
      // typed fallback below takes over.
      setPickerError(
        t(
          'Ports::The folder picker could not open. Type the folder path instead.',
        ),
      );
    }
  };

  /** Applies a typed absolute path; the host validates it again when the install is planned. */
  const applyTypedParent = () => {
    const value = typedParent.trim();
    if (!value || value === parentFolder) return;
    setParentFolder(value);
    setPickerError(null);
    setStartError(null);
    void commands
      .portsSetPreferences({ lastParentFolder: value })
      .catch(() => undefined);
  };

  const handleStart = async () => {
    if (!canStart || !parentFolder) return;
    setStarting(true);
    setStartError(null);
    try {
      const jobId = await commands.portsInstall({
        catalogId: catalogId as string,
        ...(pluginRequestId ? { pluginRequestId } : {}),
        parentFolder,
        supplied: buildSupplied(requirements, selections),
        ...(acceptUnverified ? { acceptUnverifiedChecksum: true } : {}),
        ...(fallbackSelected ? { acceptUnverifiedRelease: true } : {}),
        ...(acceptMalware ? { acceptMalwareFlag: true } : {}),
        ...(retryJobId ? { retryJobId } : {}),
      });
      if (!jobId) {
        setStartError(t('Ports::The install could not start.'));
        return;
      }
      if (pluginRequestId) void commands.portsDismissPluginSetup(pluginRequestId);
      closePortSetup();
    } catch (error) {
      setStartError(installErrorMessage(error, t, locale));
    } finally {
      setStarting(false);
    }
  };

  const title = entry
    ? formatI18n(t('Ports::Set up {}'), entry.name)
    : t('Ports::Guided setup');

  return (
    <FloatingModal.Root
      opened
      onClose={handleClose}
      geometryKey={`port-setup-${catalogId ?? 'entry'}`}
      defaultSize={{ width: 760, height: 660 }}
      minSize={{ width: 560, height: 440 }}
      zIndex={1000}
    >
      <FloatingModal.Overlay backgroundOpacity={0.62} />
      <FloatingModal.Content className="flex flex-col bg-chrome">
        <FloatingModal.Header className="bg-chrome px-control-inline py-md">
          <div className="min-w-0">
            <FloatingModal.Title
              title={title}
              className="line-clamp-2 break-words text-lg font-semibold text-text-default"
            >
              {title}
            </FloatingModal.Title>
            <div className="line-clamp-2 break-words text-xs text-text-dimmed">
              {t('Ports::GameNode downloads the port. You supply your own game files.')}
            </div>
          </div>
          <FloatingModal.CloseButton
            icon={<IconX size={18} stroke={1.5} />}
            className="rounded-sm text-text-dimmed transition-colors hover:bg-raised hover:text-text-default"
          />
        </FloatingModal.Header>

        <FloatingModal.Body className="gap-md p-control-inline">
          {!entry && (
            <div
              data-testid="port-setup-missing-entry"
              className="rounded-sm border border-danger bg-danger-subtle px-md py-sm text-sm text-text-default"
            >
              {t('Ports::This entry is no longer in the catalog.')}
            </div>
          )}

          {/* Release confirmation */}
          <section data-testid="port-setup-release" className={cardClass}>
            <div className="flex flex-wrap items-start justify-between gap-sm">
              <div className="min-w-0 flex-1">
                <h3 className={sectionTitleClass}>{t('Ports::Release')}</h3>
                <p
                  data-testid="port-setup-release-version"
                  className="break-words text-sm text-text-default"
                >
                  {release?.version ?? t('Ports::No release information is available yet.')}
                </p>
                {releaseDate && (
                  <p className={hintClass}>
                    {formatI18n(t('Ports::Released: {}'), releaseDate)}
                  </p>
                )}
              </div>
              <div className="flex flex-wrap gap-1.5">
                {release?.verified && (
                  <span data-testid="port-setup-verified" className={chipStrongClass}>
                    {t('Ports::Verified release')}
                  </span>
                )}
                {fallbackSelected && (
                  <span data-testid="port-setup-unverified-release" className={chipClass}>
                    {t('Ports::Not verified')}
                  </span>
                )}
                {prerelease && (
                  <span data-testid="port-setup-prerelease" className={chipClass}>
                    {t('Ports::Pre-release')}
                  </span>
                )}
                {withdrawn && (
                  <span
                    data-testid="port-setup-withdrawn"
                    className="inline-flex items-center rounded-full border border-danger bg-danger-subtle px-2 py-0.5 text-[11px] font-semibold text-text-default"
                  >
                    {t('Ports::Withdrawn')}
                  </span>
                )}
              </div>
            </div>

            {pluginReview && <div className="rounded-sm border border-border-subtle bg-raised p-sm text-sm text-text-default" role="status">
              <p>{t('ports.pluginRequest', { plugin: pluginReview.pluginId })}</p>
              <p className="break-all text-xs text-text-dimmed">{pluginReview.publisherFingerprint}</p>
            </div>}
            {blockReason && (
              <p
                data-testid="port-setup-blocked"
                role="alert"
                className="break-words rounded-sm border border-warning bg-warning-subtle px-sm py-compact text-xs text-text-default"
              >
                {blockReasonMessage(blockReason, t)}
                {detail?.withdrawalReason ? ` ${detail.withdrawalReason}` : ''}
              </p>
            )}

            {retryJobId && (
              <p data-testid="port-setup-retry-note" className={hintClass}>
                {t('Ports::The files you chose last time are reused. To use different files, start a new install.')}
              </p>
            )}
          </section>

          {/* Parent folder */}
          <section data-testid="port-setup-folder" className={cardClass}>
            <div className="flex flex-wrap items-center justify-between gap-sm">
              <div className="min-w-0 flex-1">
                <h3 className={sectionTitleClass}>{t('Ports::Parent folder')}</h3>
                <p
                  data-testid="port-setup-folder-value"
                  className="break-all text-sm text-text-default"
                >
                  {parentFolder ?? t('Ports::No folder chosen')}
                </p>
              </div>
              <button
                type="button"
                data-testid="port-setup-choose-folder"
                onClick={handleChooseParent}
                className={secondaryButtonClass}
              >
                {parentFolder ? t('Ports::Change folder') : t('Ports::Choose folder')}
              </button>
            </div>
            <input
              type="text"
              data-testid="port-setup-folder-input"
              aria-label={t('Ports::Or type the folder path')}
              placeholder={t('Ports::Or type the folder path')}
              value={typedParent}
              onChange={(event) => setTypedParent(event.currentTarget.value)}
              onBlur={applyTypedParent}
              onKeyDown={(event) => {
                if (event.key === 'Enter') {
                  event.preventDefault();
                  applyTypedParent();
                }
              }}
              className="rounded-sm border border-border-subtle bg-raised px-sm py-compact text-sm text-text-default focus-visible:ring-2 focus-visible:ring-brand focus-visible:outline-none"
            />
            {pickerError && (
              <p
                data-testid="port-setup-picker-error"
                role="alert"
                className="text-xs text-warning"
              >
                {pickerError}
              </p>
            )}
            <p className={hintClass}>
              {t('Ports::The port is installed in a new subfolder inside this folder.')}
            </p>
          </section>

          {/* Recipe slots: release-only entries show just the release and folder steps. A retry
              reuses the stored plan, so its slot choices are not editable here. */}
          {requirements.length > 0 && !retryJobId && (
            <section data-testid="port-setup-requirements" className="flex flex-col gap-sm">
              <h3 className={sectionTitleClass}>{t('Ports::Files you need to supply')}</h3>
              {requirements.map((slot) => (
                <RequirementRow
                  sources={pluginReview?.sources}
                  onSource={(source, update) => {
                    setInteracted(true);
                    setStartError(null);
                    setPickErrors((previous) => ({ ...previous, [slot.id]: undefined }));
                    setSelections((previous) => {
                      const mode = previous[slot.id]?.mode ?? (!linux && slot.packageOption ? 'package' : 'direct');
                      const current = previous[slot.id] ?? { mode, path: null, updatePath: null };
                      return { ...previous, [slot.id]: { ...current, ...(update ? { updatePath: source.path } : { path: source.path }) } };
                    });
                  }}
                  key={slot.id}
                  slot={slot}
                  allowPackages={!linux}
                  selection={selections[slot.id]}
                  error={pickErrors[slot.id]}
                  busy={busySlot === slot.id}
                  anyBusy={busySlot != null}
                  progress={busySlot === slot.id ? progress : null}
                  onPick={(target, kind, update) => {
                    void handlePick(target, kind, update);
                  }}
                  onModeChange={handleModeChange}
                  onClear={handleClear}
                  copySearchEnabled={ports.preferences.copySearch.enabled}
                  search={copySearch}
                  onSearch={handleSearch}
                  onCancelSearch={closeCopySearch}
                  onCloseSearch={closeCopySearch}
                  onOpenSettings={() => openSettingsModal('ports')}
                  onAddFolder={addSearchFolder}
                  canAddFolder={ports.preferences.copySearch.roots.length < 10}
                  searchRoots={ports.preferences.copySearch.roots}
                  onToggleSearchRoot={toggleSearchRoot}
                  onRemoveSearchRoot={removeSearchRoot}
                  onChooseCandidate={chooseCandidate}
                />
              ))}
            </section>
          )}

          {fallback && (
            <section
              data-testid="port-setup-fallback-gate"
              className="flex flex-col gap-sm rounded-sm border border-warning bg-warning-subtle p-md"
            >
              <h3 className={sectionTitleClass}>
                {fallbackSameVersion
                  ? formatI18n(
                      t("Ports::The catalog's release {} has no Linux asset."),
                      versionLabel(detail?.selectedRelease?.version ?? entry?.version),
                    )
                  : formatI18n(
                      t('Ports::The verified release {} has no Linux build.'),
                      versionLabel(detail?.selectedRelease?.version ?? entry?.version),
                    )}
              </h3>
              <p className="text-sm text-text-default">
                {fallbackSameVersion
                  ? t(
                      'Ports::A Linux build of the same version is available from the project. It is not verified by the catalog.',
                    )
                  : formatI18n(
                      t(
                        'Ports::The newest Linux build is {}. It is not verified by the catalog.',
                      ),
                      versionLabel(fallback.version),
                    )}
              </p>
              <label className="flex cursor-pointer items-start gap-2.5 text-sm text-text-default">
                <input
                  type="checkbox"
                  data-testid="port-setup-accept-unverified-release"
                  checked={acceptUnverifiedRelease}
                  onChange={(event) =>
                    setAcceptUnverifiedRelease(event.currentTarget.checked)
                  }
                  className="mt-0.5 h-4 w-4 shrink-0 cursor-pointer accent-brand"
                />
                <span className="break-words">
                  {t(
                    'Ports::Use this build even though the catalog has not verified it.',
                  )}
                </span>
              </label>
            </section>
          )}

          {/* Safety confirmations */}
          {release?.requiresChecksumConfirmation && (
            <section data-testid="port-setup-checksum-gate" className={cardClass}>
              <h3 className={sectionTitleClass}>
                {t('Ports::This download only has an unverified checksum.')}
              </h3>
              <label className="flex cursor-pointer items-start gap-2.5 text-sm text-text-default">
                <input
                  type="checkbox"
                  data-testid="port-setup-accept-unverified"
                  checked={acceptUnverified}
                  onChange={(event) => setAcceptUnverified(event.currentTarget.checked)}
                  className="mt-0.5 h-4 w-4 shrink-0 cursor-pointer accent-brand"
                />
                <span className="break-words">
                  {t('Ports::Download it anyway and check the file against that checksum.')}
                </span>
              </label>
            </section>
          )}

          {release?.malwareFlag && (
            <section
              data-testid="port-setup-malware-gate"
              className="flex flex-col gap-sm rounded-sm border border-danger bg-danger-subtle p-md"
            >
              <h3 className={sectionTitleClass}>
                {formatI18n(t('Ports::A malware scan flagged this download: {}'), release.malwareFlag)}
              </h3>
              <label className="flex cursor-pointer items-start gap-2.5 text-sm text-text-default">
                <input
                  type="checkbox"
                  data-testid="port-setup-accept-malware"
                  checked={acceptMalware}
                  onChange={(event) => setAcceptMalware(event.currentTarget.checked)}
                  className="mt-0.5 h-4 w-4 shrink-0 cursor-pointer accent-brand"
                />
                <span className="break-words">
                  {t('Ports::I understand the risk and want to continue.')}
                </span>
              </label>
            </section>
          )}

          {interacted && missingRequired.length > 0 && (
            <p data-testid="port-setup-missing-required" className="text-xs text-text-dimmed">
              {formatI18n(
                t('Ports::Missing required files: {}'),
                missingRequired.map((slot) => slot.label).join(', '),
              )}
            </p>
          )}

          {startError && (
            <p
              data-testid="port-setup-start-error"
              role="alert"
              className="rounded-sm border border-danger bg-danger-subtle px-md py-sm text-sm text-text-default"
            >
              {startError}
            </p>
          )}
        </FloatingModal.Body>

        <FloatingModal.Footer className="flex-wrap justify-between gap-sm bg-chrome px-control-inline py-md">
          <span className="min-w-0 flex-1 break-words text-xs text-text-dimmed">
            {t('Ports::You can close this window while the install runs.')}
          </span>
          <div className="flex flex-wrap justify-end gap-compact">
            <button type="button" onClick={handleClose} className={secondaryButtonClass}>
              {t('Close')}
            </button>
            <button
              type="button"
              data-testid="port-setup-start"
              onClick={() => {
                void handleStart();
              }}
              disabled={!canStart}
              className={primaryButtonClass}
            >
              {starting
                ? t('Ports::Starting…')
                : retryJobId
                  ? t('Ports::Retry install')
                  : t('Ports::Start install')}
            </button>
          </div>
        </FloatingModal.Footer>

        <FloatingModal.ResizeHandle />
      </FloatingModal.Content>
    </FloatingModal.Root>
  );
};
