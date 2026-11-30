import { describe, expect, it } from 'vitest';
import type { PortEntryView } from '../../../api/ports';
import { groupPortEntries, portGameKey } from './group';

function entry(overrides: Partial<PortEntryView> & { catalogId: string }): PortEntryView {
  return {
    slug: overrides.catalogId,
    name: 'Tyrion 2000',
    games: ['Tyrion 2000'],
    consoles: ['PC'],
    supportedOS: ['linux'],
    verified: true,
    prerelease: false,
    version: '1.0.0',
    guided: false,
    withdrawn: false,
    hasWindowsAsset: false,
    noAssetReason: null,
    installable: true,
    installBlockReason: null,
    availability: 'native',
    art: { capsule: true, hero: true },
    project: null,
    source: null,
    license: null,
    requirements: [],
    installedRegistrationKey: null,
    unverifiedReleaseVersion: null,
    ...overrides,
  };
}

describe('groupPortEntries', () => {
  it('keeps one card per game and every variant reachable', () => {
    const groups = groupPortEntries([
      entry({ catalogId: 'qcat_a', project: { label: 'OpenTyrian2000', url: '' } }),
      entry({
        catalogId: 'qcat_b',
        version: '1.5.3',
        project: { label: 'OpenTyrian2000 Engaged', url: '' },
      }),
      entry({
        catalogId: 'qcat_c',
        name: 'Star Wars: X-Wing',
        games: ['Star Wars: X-Wing'],
      }),
    ]);

    expect(groups).toHaveLength(2);
    expect(groups[0].entries.map((item) => item.catalogId)).toEqual([
      'qcat_a',
      'qcat_b',
    ]);
    expect(groups[0].primary.catalogId).toBe('qcat_a');
    expect(groups[1].primary.catalogId).toBe('qcat_c');
  });

  it('makes an installed variant the card so its state is visible', () => {
    const groups = groupPortEntries([
      entry({ catalogId: 'qcat_a' }),
      entry({
        catalogId: 'qcat_b',
        installedRegistrationKey: 'drmfree:qcat_b',
      }),
    ]);
    expect(groups).toHaveLength(1);
    expect(groups[0].primary.catalogId).toBe('qcat_b');
  });

  it('folds case, diacritics and punctuation in the game key', () => {
    expect(portGameKey(entry({ catalogId: 'x', games: ['Tyrion 2000'] }))).toBe(
      'tyrion 2000',
    );
    expect(portGameKey(entry({ catalogId: 'y', games: ['TYRION-2000!'] }))).toBe(
      'tyrion 2000',
    );
    expect(portGameKey(entry({ catalogId: 'z', games: ['Tyrian 2000'] }))).toBe(
      'tyrian 2000',
    );
  });
});
