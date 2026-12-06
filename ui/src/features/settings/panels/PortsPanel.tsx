import React, { useEffect, useState } from 'react';
import { IconPlus, IconTrash } from '@tabler/icons-react';
import {
  commands,
  usePortsView,
  type CopySearchPreferences,
  type InstallFormatPreference,
  type PortPreferencesPatch,
} from '../../../api';
import { Button, Pill, SegmentedControl, Switch } from '../../../components/ui';
import { useI18n } from '../../../i18n';
import { SettingsCard, SettingsPanel, SettingsRow } from '../components';

const MAX_ROOTS = 10;

const FORMATS: {
  value: InstallFormatPreference;
  key: string;
}[] = [
  { value: 'automatic', key: 'settings.ports.installFormat.automatic' },
  { value: 'appImage', key: 'settings.ports.installFormat.appImage' },
  { value: 'archive', key: 'settings.ports.installFormat.archive' },
];

/**
 * Ports (Linux only): the remembered install format and the opt-in copy search.
 * Every control applies immediately and reverts when the awaited save fails.
 */
export const PortsPanel: React.FC = () => {
  const { t } = useI18n();
  const ports = usePortsView();
  const preferences = ports.preferences;
  const [installFormat, setInstallFormat] =
    useState<InstallFormatPreference>('automatic');
  const [copySearch, setCopySearch] = useState<CopySearchPreferences>({
    enabled: false,
    roots: [],
  });
  const [error, setError] = useState<string | null>(null);

  useEffect(() => {
    if (!preferences) return;
    setInstallFormat(preferences.installFormat);
    setCopySearch(preferences.copySearch);
  }, [preferences]);

  const save = async (patch: PortPreferencesPatch, revert: () => void) => {
    setError(null);
    try {
      await commands.portsSavePreferences(patch);
    } catch (cause) {
      revert();
      setError(
        cause instanceof Error
          ? cause.message
          : t('settings.ports.saveFailed'),
      );
    }
  };

  const changeFormat = (next: InstallFormatPreference) => {
    const previous = installFormat;
    setInstallFormat(next);
    void save({ installFormat: next }, () => setInstallFormat(previous));
  };

  const changeSearch = (next: CopySearchPreferences) => {
    const previous = copySearch;
    setCopySearch(next);
    void save(
      {
        copySearch: {
          enabled: next.enabled,
          roots: next.roots.map(({ path, enabled }) => ({ path, enabled })),
        },
      },
      () => setCopySearch(previous),
    );
  };

  const toggleRoot = (index: number) => {
    changeSearch({
      ...copySearch,
      roots: copySearch.roots.map((root, current) =>
        current === index ? { ...root, enabled: !root.enabled } : root,
      ),
    });
  };

  const removeRoot = (index: number) => {
    changeSearch({
      ...copySearch,
      roots: copySearch.roots.filter((_, current) => current !== index),
    });
  };

  const addRoot = async () => {
    const path = await commands.portsPickParent(
      copySearch.roots[0]?.path ?? null,
    );
    if (!path) return;
    if (copySearch.roots.some((root) => root.path === path)) {
      setError(t('settings.ports.copySearch.duplicate'));
      return;
    }
    changeSearch({
      ...copySearch,
      roots: [...copySearch.roots, { path, enabled: true, suggested: false }],
    });
  };

  return (
    <SettingsPanel
      title={t('settings.nav.ports')}
      description={t('settings.ports.description')}
    >
      {error ? (
        <p role="alert" className="text-body text-danger">
          {error}
        </p>
      ) : null}

      <SettingsCard title={t('settings.ports.installFormat.title')}>
        <SettingsRow
          label={t('settings.ports.installFormat.label')}
          help={t('settings.ports.installFormat.help')}
          control={(ids) => (
            <SegmentedControl<InstallFormatPreference>
              aria-labelledby={ids.labelId}
              aria-describedby={ids.describedBy}
              segmentPadding="regular"
              value={installFormat}
              onChange={changeFormat}
              data={FORMATS.map(({ value, key }) => ({
                value,
                label: t(key),
              }))}
            />
          )}
        />
      </SettingsCard>

      <SettingsCard
        title={t('settings.ports.copySearch.title')}
        action={
          <Switch
            aria-label={t('settings.ports.copySearch.switch')}
            checked={copySearch.enabled}
            onChange={(event) =>
              changeSearch({
                ...copySearch,
                enabled: event.currentTarget.checked,
              })
            }
          />
        }
      >
        <SettingsRow
          label={t('settings.ports.copySearch.switch')}
          help={t('settings.ports.copySearch.help')}
          control={
            <span className="text-caption tabular-nums text-text-muted">
              {`${copySearch.roots.length}/${MAX_ROOTS}`}
            </span>
          }
        />
        {copySearch.roots.map((root, index) => (
          <SettingsRow
            key={root.path}
            compact
            label={root.path}
            labelSize="compact"
            control={
              <div className="flex items-center gap-compact">
                {root.suggested ? (
                  <Pill tone="neutral">
                    {t('settings.ports.copySearch.suggested')}
                  </Pill>
                ) : null}
                <Switch
                  aria-label={t('settings.ports.copySearch.toggleFolder', {
                    path: root.path,
                  })}
                  checked={root.enabled}
                  onChange={() => toggleRoot(index)}
                />
                <Button
                  size="sm"
                  variant="ghost"
                  leftIcon={IconTrash}
                  aria-label={t('settings.ports.copySearch.removeFolder', {
                    path: root.path,
                  })}
                  onClick={() => removeRoot(index)}
                />
              </div>
            }
          />
        ))}
        {copySearch.roots.length === 0 ? (
          <p className="px-md py-sm text-body text-text-secondary">
            {t('settings.ports.copySearch.empty')}
          </p>
        ) : null}
        <div className="flex items-center justify-end px-md py-sm">
          <Button
            size="sm"
            variant="secondary"
            leftIcon={IconPlus}
            disabled={copySearch.roots.length >= MAX_ROOTS}
            onClick={() => void addRoot()}
          >
            {t('settings.ports.copySearch.addFolder')}
          </Button>
        </div>
      </SettingsCard>
    </SettingsPanel>
  );
};
