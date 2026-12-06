-- Linux install options for native PC ports: the preferred install format and the opt-in copy
-- search. `NULL` in `copy_search_json` means the search was never configured; `install_format`
-- defaults to the existing asset ranking.
ALTER TABLE port_preferences ADD COLUMN install_format TEXT NOT NULL DEFAULT 'automatic';
ALTER TABLE port_preferences ADD COLUMN copy_search_json TEXT;
