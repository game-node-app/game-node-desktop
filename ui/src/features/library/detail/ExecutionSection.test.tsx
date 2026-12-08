import { describe, expect, it, vi } from 'vitest';
import { fireEvent, screen } from '@testing-library/react';
import { commands, type DetailView, type Row } from '../../../api';
import { ExecutionSection } from './ExecutionSection';
import { renderUiWithI18n } from '../../../components/ui/testUtils';

function row(overrides: Partial<Row> = {}): Row {
  return {
    playtime: { seconds: 100, source: 'store', lastPlayedAt: null },
    running: false,
    key: 'steam:1086940',
    title: "Baldur's Gate 3",
    detectedName: "Baldur's Gate 3",
    matchedName: "Baldur's Gate 3",
    provider: 'steam',
    providerName: 'Steam',
    installed: true,
    owned: true,
    shared: false,
    status: { matched: { gameId: 1, source: 'automatic' } },
    coverFile: null,
    releaseYear: 2023,
    addedAt: 0,
    isFavorite: false,
    hidden: false,
    gamenode: null,
    detailsAvailable: true,
    ...overrides,
  };
}

function detail(overrides: Partial<DetailView> = {}): DetailView {
  return {
    running: false,
    row: row(),
    installDir: '/games/bg3',
    releaseYear: 2023,
    hasArtwork: false,
    membership: { inLibrary: null },
    achievementBackend: false,
    achievements: null,
    suggestions: [],
    ...overrides,
  };
}

describe('ExecutionSection', () => {
  it('shows a native runtime and the Windows build note', () => {
    const view = detail({
      row: row({
        execution: {
          mode: 'native',
          tool: 'Steam Linux Runtime 3.0',
          short: 'sniper 3.0',
          nativeBuild: true,
          windowsBuild: true,
        },
      }),
    });
    renderUiWithI18n(<ExecutionSection detail={view} />);
    expect(screen.getByTestId('detail-execution')).toBeInTheDocument();
    expect(screen.getByTestId('execution-badge')).toHaveTextContent(
      'Native - sniper 3.0',
    );
    expect(
      screen.getByText(
        'A Windows build is also available, so this game can be tried through Proton.',
      ),
    ).toBeInTheDocument();
    expect(screen.queryByTestId('detail-native-available')).not.toBeInTheDocument();
  });

  it('shows a custom Proton tool, the native-build callout and opens Steam', () => {
    const open = vi.spyOn(commands, 'openEntry').mockResolvedValue(undefined);
    const view = detail({
      row: row({
        execution: {
          mode: 'proton',
          tool: 'Proton-GE Latest',
          nativeBuild: true,
          windowsBuild: true,
        },
      }),
    });
    renderUiWithI18n(<ExecutionSection detail={view} />);
    expect(screen.getByTestId('detail-native-available')).toHaveTextContent(
      'A native Linux build is available',
    );
    fireEvent.click(screen.getByTestId('detail-open-in-steam'));
    expect(open).toHaveBeenCalledWith('steam:1086940', 'details');
    open.mockRestore();
  });

  it('shows nothing without execution facts', () => {
    renderUiWithI18n(<ExecutionSection detail={detail()} />);
    expect(screen.queryByTestId('detail-execution')).not.toBeInTheDocument();
  });
});
