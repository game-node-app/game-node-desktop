import React, { useDeferredValue, useEffect, useMemo, useRef, useState } from 'react';
import { commands } from '../../api/commands';
import { detectPortPlatform, usePortsView } from '../../api/ports';
import type { PortFilters, PortViewMode } from '../../api/ports';
import { useAppInfo } from '../../api/useSnapshot';
import { useI18n } from '../../i18n';
import { uiStore, useUiStore } from '../../store/uiStore';
import { formatI18n } from '../library/formatters';
import {
  PortCredit,
  PortEmptyState,
  PortGrid,
  PortList,
  PortLoadingState,
  PortRefreshingBanner,
  PortStaleBanner,
  PortUnavailableState,
  PortsToolbar,
  filterPortEntries,
  formatCatalogAge,
  groupPortEntries,
  portFiltersAreDefault,
} from './catalog';
import { PortDetailPane } from './detail';
import { PortSetupHost } from './setup';

const DEFAULT_FILTERS: PortFilters = {
  consoles: [],
  guided: false,
  verified: false,
  installed: false,
  platform: 'all',
};

/**
 * Content area of the PC ports destination.
 *
 * The sidebar owns `activeDestination` and the single `ports_open` call that starts the
 * first fetch; this view reads `Snapshot.ports`, applies the local search plus the
 * remembered filters, and keeps selection local (the contract persists the view and the
 * filters only). The guided setup modal is mounted once here so closing it never stops a
 * running job (desktop-port-catalog D1).
 */
export const PortsView: React.FC = () => {
  const ports = usePortsView();
  const appInfo = useAppInfo();
  const { t, locale } = useI18n();
  const platform = detectPortPlatform(
    typeof navigator !== 'undefined' ? navigator.userAgent : null,
    appInfo?.data?.platform,
  );
  const linux = platform === 'linux';

  const [search, setSearch] = useState('');
  const deferredSearch = useDeferredValue(search);
  const [selectedId, setSelectedId] = useState<string | null>(null);
  // One card per game by default; the detail pane keeps every port of that game reachable.
  const [grouped, setGrouped] = useState(true);
  const focusCatalogId = useUiStore((s) => s.portsFocusCatalogId);

  // A library entry's provenance link opens PC ports on that catalog entry once.
  useEffect(() => {
    if (!focusCatalogId) return;
    setSelectedId(focusCatalogId);
    uiStore.setState((prev) => ({ ...prev, portsFocusCatalogId: null }));
  }, [focusCatalogId]);

  const preferences = ports.preferences;
  const storedFilters = preferences?.filters ?? DEFAULT_FILTERS;
  // The control only exists in the read-only phase; elsewhere a persisted value must not hide
  // entries with no way to clear it.
  const filters = linux ? storedFilters : { ...storedFilters, platform: 'all' as const };
  const view: PortViewMode = preferences?.view ?? 'grid';
  const catalog = ports.catalog;
  const entries = ports.entries;

  const consoles = useMemo(() => {
    const names = new Set<string>();
    for (const entry of entries) {
      for (const consoleName of entry.consoles) names.add(consoleName);
    }
    return Array.from(names).sort((a, b) => a.localeCompare(b));
  }, [entries]);

  const filtered = useMemo(
    () => filterPortEntries(entries, deferredSearch, filters),
    [entries, deferredSearch, filters],
  );
  // Groups of the whole catalog drive the detail pane's variant selector, so a sibling stays
  // reachable even when the current search or filter hides it. Groups of `filtered` drive the
  // cards on screen.
  const allGroups = useMemo(() => groupPortEntries(entries), [entries]);
  const groups = useMemo(() => groupPortEntries(filtered), [filtered]);
  const displayed = useMemo(
    () => (grouped ? groups.map((group) => group.primary) : filtered),
    [filtered, grouped, groups],
  );
  const displaySelectedId = useMemo(() => {
    if (!grouped || !selectedId) return selectedId;
    const group = groups.find((candidate) =>
      candidate.entries.some((entry) => entry.catalogId === selectedId),
    );
    return group?.primary.catalogId ?? selectedId;
  }, [grouped, groups, selectedId]);
  const variantCounts = useMemo(() => {
    const counts: Record<string, number> = {};
    if (grouped) {
      for (const group of groups) {
        if (group.entries.length > 1) counts[group.primary.catalogId] = group.entries.length;
      }
    }
    return counts;
  }, [grouped, groups]);

  const selectedEntry = useMemo(
    () => entries.find((entry) => entry.catalogId === selectedId) ?? null,
    [entries, selectedId],
  );
  const selectedVariants = useMemo(
    () =>
      selectedId
        ? (allGroups.find((group) =>
            group.entries.some((entry) => entry.catalogId === selectedId),
          )?.entries ?? [])
        : [],
    [allGroups, selectedId],
  );

  // The entry's own detail can reveal there is no Linux asset, and the native Linux filter then
  // hides it. That is not a reason to close the pane the user just opened: the pane explains the
  // block. A filter or search change still closes it, and so does an entry that leaves the
  // catalog.
  const filtersKey = `${deferredSearch}\u0000${JSON.stringify(filters)}`;
  const filtersKeyRef = useRef(filtersKey);
  useEffect(() => {
    const filtersChanged = filtersKeyRef.current !== filtersKey;
    filtersKeyRef.current = filtersKey;
    if (!selectedId) return;
    const stillListed = entries.some((entry) => entry.catalogId === selectedId);
    const stillFiltered = filtered.some((entry) => entry.catalogId === selectedId);
    if (!stillListed || (filtersChanged && !stillFiltered)) {
      setSelectedId(null);
    }
  }, [entries, filtered, filtersKey, selectedId]);

  const setFilters = (next: PortFilters) => {
    commands.portsSetPreferences({ filters: next });
  };

  const setView = (next: PortViewMode) => {
    commands.portsSetPreferences({ view: next });
  };

  const refresh = () => {
    commands.portsRefresh();
  };

  const clearFilters = () => {
    setFilters({ ...DEFAULT_FILTERS });
  };

  const refreshing = catalog.state === 'refreshing';
  const showRefreshingBanner = refreshing && entries.length > 0;
  const unavailable = catalog.state === 'unavailable' && entries.length === 0;
  const loading =
    entries.length === 0 &&
    (catalog.state === 'idle' ||
      (catalog.state === 'refreshing' && catalog.fetchedAt == null));
  const showGridOrList = !unavailable && !loading;
  const hasSearch = search.length > 0;
  const hasFilters = !portFiltersAreDefault(filters);
  const age = formatCatalogAge(catalog.fetchedAt, locale);

  const statusText = (() => {
    if (refreshing && !showRefreshingBanner) return t('Ports::Refreshing the catalog');
    if (catalog.state === 'unavailable') return t('Ports::Catalog unavailable');
    if (catalog.fetchedAt != null && age) {
      return formatI18n(t('Ports::Last updated {}'), age);
    }
    return showRefreshingBanner ? '' : t('Ports::Catalog ready');
  })();

  return (
    <div
      data-testid="ports-view"
      className="flex h-full w-full flex-col overflow-hidden bg-body"
    >
      <PortsToolbar
        search={search}
        onSearchChange={setSearch}
        filters={filters}
        onFiltersChange={setFilters}
        view={view}
        onViewChange={setView}
        consoles={consoles}
        showPlatformFilter={linux}
        visibleCount={filtered.length}
        visibleGroups={grouped ? groups.length : null}
        grouped={grouped}
        onGroupedChange={setGrouped}
        totalCount={entries.length}
        refreshing={refreshing}
        onRefresh={refresh}
      />

      <div className="flex min-h-0 w-full flex-1 overflow-hidden">
        <div className="flex min-w-0 flex-1 flex-col overflow-hidden">
          {showRefreshingBanner && <PortRefreshingBanner />}
          {catalog.state === 'stale' && (
            <PortStaleBanner
              fetchedAt={catalog.fetchedAt}
              age={age}
              error={catalog.error}
            />
          )}

          {unavailable ? (
            <PortUnavailableState
              error={catalog.error}
              onRetry={refresh}
              retrying={refreshing}
            />
          ) : loading ? (
            <PortLoadingState label={t('Ports::The port catalog is being prepared.')} />
          ) : showGridOrList && displayed.length === 0 ? (
            <PortEmptyState
              totalCount={entries.length}
              hasSearch={hasSearch}
              hasFilters={hasFilters}
              onClearSearch={() => setSearch('')}
              onClearFilters={clearFilters}
              onRefresh={refresh}
            />
          ) : view === 'grid' ? (
            <PortGrid
              entries={displayed}
              selectedId={displaySelectedId}
              variantCounts={variantCounts}
              onSelect={setSelectedId}
            />
          ) : (
            <PortList
              entries={displayed}
              selectedId={displaySelectedId}
              variantCounts={variantCounts}
              onSelect={setSelectedId}
            />
          )}

          <footer
            data-testid="ports-footer"
            className="flex shrink-0 flex-wrap items-center justify-between gap-compact border-t border-border-subtle bg-chrome px-md py-compact"
          >
            <PortCredit />
            {statusText ? (
              <span
                data-testid="ports-catalog-status"
                data-state={catalog.state}
                role="status"
                className="text-xs text-text-dimmed"
              >
                {statusText}
              </span>
            ) : null}
          </footer>
        </div>

        {selectedEntry && (
          <PortDetailPane
            entry={selectedEntry}
            variants={selectedVariants}
            onSelectVariant={setSelectedId}
            onClose={() => setSelectedId(null)}
          />
        )}
      </div>

      <PortSetupHost />
    </div>
  );
};
