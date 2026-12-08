import React from 'react';
import { IconExternalLink } from '@tabler/icons-react';
import { commands, type DetailView } from '../../../api';
import { Button, ExecutionBadge, SectionLabel } from '../../../components/ui';
import { useI18n } from '../../../i18n';

export interface ExecutionSectionProps {
  detail: DetailView;
}

/**
 * How the store runs an installed game: mode, tool/runtime, the other build and the shortcut to
 * the store's own compatibility setting. Steam never has its files written here.
 */
export function ExecutionSection({ detail }: ExecutionSectionProps) {
  const { t } = useI18n();
  const row = detail.row;
  const execution = row.execution;
  if (!execution) return null;
  const native = execution.mode === 'native';
  return (
    <section
      data-testid="detail-execution"
      className="flex flex-col gap-[6px]"
    >
      <SectionLabel>{t('Detail::Execution')}</SectionLabel>
      <div className="flex flex-col gap-[8px] rounded-control border border-border-subtle bg-raised p-[10px]">
        <div className="flex min-w-0 items-center gap-[8px]">
          <ExecutionBadge execution={execution} />
          <span className="truncate text-[13px] font-semibold text-text-primary">
            {native
              ? execution.tool ?? t('Library::Native')
              : t('Detail::Via Proton')}
          </span>
        </div>

        {!native && execution.nativeBuild === true ? (
          <div
            data-testid="detail-native-available"
            className="flex items-start gap-[8px] rounded-sm border border-success/20 bg-success-subtle px-[8px] py-[7px]"
          >
            <span
              aria-hidden="true"
              className="mt-[4px] h-[6px] w-[6px] shrink-0 rounded-full bg-success"
            />
            <div>
              <div className="text-[11px] font-semibold text-success">
                {t('Detail::Native build available')}
              </div>
              <div className="mt-[2px] text-[10px] text-text-dimmed">
                {t('Detail::Native build description')}
              </div>
            </div>
          </div>
        ) : null}

        {native && execution.windowsBuild === true ? (
          <div
            data-testid="detail-windows-available"
            className="text-[11px] text-text-secondary"
          >
            {t('Detail::Windows build available')}
          </div>
        ) : null}

        <div className="flex items-end justify-between gap-[8px]">
          <p className="max-w-[200px] text-[10px] leading-[1.35] text-text-dimmed">
            {t('Detail::Execution hint')}
          </p>
          {row.detailsAvailable ? (
            <Button
              variant="secondary"
              size="sm"
              leftIcon={IconExternalLink}
              data-testid="detail-open-in-steam"
              onClick={() => commands.openEntry(row.key, 'details')}
            >
              {t('Detail::Open in Steam')}
            </Button>
          ) : null}
        </div>
      </div>
    </section>
  );
}
