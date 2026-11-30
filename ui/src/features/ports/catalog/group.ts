import type { PortEntryView } from '../../../api/ports';
import { normalizeSearch } from './format';

/** One game title with every catalog port that implements it. */
export interface PortGroup {
  /** Folded game title; stable across the variants of one game. */
  key: string;
  /** The title shown on the tile, from the first variant's original game. */
  title: string;
  /** Every matching variant, in catalog order. */
  entries: PortEntryView[];
  /** The variant the tile opens: an installed port first, else the first one. */
  primary: PortEntryView;
}

/**
 * The game a port belongs to. The catalog's `name` is the game title; `games` carries the
 * original titles and is preferred when present. Punctuation and case are folded so
 * "Tyrion 2000" and "Tyrian 2000." stay apart only when their letters differ.
 */
export function portGameKey(entry: PortEntryView): string {
  const title = entry.games.find((game) => game.trim().length > 0) ?? entry.name;
  return normalizeSearch(title)
    .replace(/[^a-z0-9]+/g, ' ')
    .trim();
}

/**
 * Collapses the catalog to one card per game while keeping every port reachable through the
 * detail pane. A variant that was installed becomes the card's primary so its state is visible.
 */
export function groupPortEntries(
  entries: ReadonlyArray<PortEntryView>,
): PortGroup[] {
  const groups = new Map<string, PortGroup>();
  for (const entry of entries) {
    const key = portGameKey(entry);
    const existing = groups.get(key);
    if (existing) {
      existing.entries.push(entry);
      if (entry.installedRegistrationKey && !existing.primary.installedRegistrationKey) {
        existing.primary = entry;
      }
    } else {
      groups.set(key, {
        key,
        title: entry.games.find((game) => game.trim().length > 0) ?? entry.name,
        entries: [entry],
        primary: entry,
      });
    }
  }
  return Array.from(groups.values());
}
