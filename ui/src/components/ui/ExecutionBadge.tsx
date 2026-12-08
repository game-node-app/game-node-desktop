import React from 'react';
import type { ExecutionView } from '../../api';
import { useI18n } from '../../i18n';
import { cx } from './cx';
import type { Translate } from './gamePresentation';

export interface ExecutionBadgeProps {
  execution: ExecutionView;
  /** Grid covers use a translucent surface so the art stays readable. */
  compact?: boolean;
  className?: string;
}

/** The short badge text: `Native - sniper 3.0`, `Proton 9.0`, or `Proton`. */
export function executionText(execution: ExecutionView, t: Translate): string {
  if (execution.mode === 'native') {
    const runtime = execution.short ?? execution.tool;
    return runtime
      ? `${t('Library::Native')} - ${runtime}`
      : t('Library::Native');
  }
  return execution.tool ?? t('Library::Proton');
}

/** The full fact for the tooltip and assistive technology. */
export function executionFullText(execution: ExecutionView, t: Translate): string {
  if (execution.mode === 'native') {
    return execution.tool
      ? `${t('Library::Native')} · ${execution.tool}`
      : t('Library::Native');
  }
  return execution.tool ?? t('Library::Proton');
}

/** A compact execution badge shared by list rows and grid covers. */
export const ExecutionBadge: React.FC<ExecutionBadgeProps> = ({
  execution,
  compact = false,
  className,
}) => {
  const { t } = useI18n();
  const text = executionText(execution, t);
  const full = executionFullText(execution, t);
  const native = execution.mode === 'native';
  return (
    <span
      role="img"
      aria-label={full}
      title={full}
      data-testid="execution-badge"
      data-mode={execution.mode}
      className={cx(
        'inline-flex h-[17px] max-w-full shrink-0 items-center gap-[5px] overflow-hidden rounded-full border px-[7px] text-[10px] font-medium leading-none',
        native
          ? 'border-success/30 bg-success-subtle text-text-default'
          : 'border-brand/40 bg-accent-subtle text-text-default',
        compact && 'bg-body/80 backdrop-blur-md',
        className,
      )}
    >
      <span
        aria-hidden="true"
        className={cx(
          'h-[5px] w-[5px] shrink-0 rounded-full',
          native ? 'bg-success' : 'bg-brand',
        )}
      />
      <span className="truncate">{text}</span>
    </span>
  );
};
