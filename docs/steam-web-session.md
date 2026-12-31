# Steam web session and owned library

GameNode imports a Steam account's owned and Steam Family games without a Steam Web API key. The
only stored secret is the Steam store session cookie. A short-lived web API token is derived from
the authenticated store page on every check and never persisted.

| Concern | Path |
| --- | --- |
| Session, owned and Family games, achievements | `packages/plugin_steam/web.blood` |
| Account states and catalog sync | `packages/engine/accounts.blood` |
| Sign-in window, in its own process | `packages/login`, started by `packages/engine/login.blood` |
| HTTPS | `packages/net` |

Two details keep it equivalent to Playnite's sign-in browser, which is the reference for this flow:

- **Response decompression.** Steam's store front answers some requests with a gzip body even when
  the client did not advertise `Accept-Encoding` (the recommendation queue does this for its
  redirect and page responses alike). A client that does not decode `Content-Encoding` sees binary
  garbage, fails the UTF-8 check and reports `changed` on every check, no matter how fresh the
  cookie is. The client accepts the browser encodings for this reason.
- **Browser request headers and cookie bootstrap.** Store page requests send a Chrome-style
  `Accept` and `Accept-Language`; the token fallback also sends the store `Referer`. More
  importantly, Steam replies to a request that lacks its frontend cookies with a 302 back to the
  same URL and `Set-Cookie`; the client keeps a request-local cookie jar across those bounces (see
  "Validate the session" below). Playnite's browser has that jar already.

When a store page does not match the parsed contract the plugin answers with the code `changed`. It
logs nothing about the page: bodies, cookies and tokens never go into errors or logs.

## Sign-in window

Steam sign-in is opt-in and uses an isolated sign-in window in its own process. It reads the cookies
`steamLoginSecure`, `sessionid` and `steamRefresh_steam`.

- The window loads the store's own login page in an ephemeral profile owned by the host.
- The host reads the store session cookies from `store.steampowered.com` and the long-lived
  `steamRefresh_steam` renewal cookie from `login.steampowered.com`. Other cookies stay in the
  window.
- The window ends when Steam sets its session cookie. The app then validates the session as below;
  a cookie alone is not enough.
- Closing, cancelling or timing out the attempt saves nothing and restores the previous account
  state. A late result that arrives after cancel or sign-out is reported as superseded and never
  writes a credential.

## Stored credential

The credential is the minimal store cookie header:

```text
steamLoginSecure=<steamid>%7C%7C<access token>; sessionid=<session id>; steamRefresh_steam=<steamid>%7C%7C<refresh token>
```

- `steamLoginSecure` is percent-encoded; `%7C%7C` is the literal `||` between the SteamID and the
  session secret. The SteamID can be recovered from it when the store page cannot be parsed.
- `sessionid` is the accompanying store session cookie; Steam treats it as a CSRF value.
- `steamRefresh_steam` is the long-lived renewal cookie. Steam sets it on `login.steampowered.com`
  only when "remember me" is checked, which is the default. Without it, the access cookie cannot be
  renewed and the account needs a new sign-in when that cookie expires.
- Other cookies the store returned (for example `steamCountry`) are left out of the
  header.
- Steam rotates any of the three cookies through `Set-Cookie`. The client replaces the rotated
  values, keeps the rest of the header, and the app saves it before reporting the account connected, before the catalog sync finishes and
  after an achievement session validation.
- It is in Windows Credential Manager, or in the Secret Service on Linux.
- Neither the cookie nor the token is written to SQLite, settings, snapshots, logs or error text.

## Requests

### 1. Validate the session

```http
GET https://store.steampowered.com/explore/
Cookie: <stored header>
```

- Uses the same authenticated store page as Playnite's web login flow. One page takes at most 12
  requests, so the client follows at most 11 redirects, and only to HTTPS addresses of Steam hosts.
- Steam bootstraps a session-less client with a redirect to the **same URL** plus `Set-Cookie` for
  `steamCountry`, `browserid` and `Steam_Language`. That self-redirect is not a loop: the client
  merges every `Set-Cookie` from the response into a request-local cookie header and resends the
  same URL, within the same limit of 12 requests. It stops with `changed` when the answer brings no
  new cookie. Those frontend cookies are never persisted; only
  `steamLoginSecure`/`sessionid` rotate into the stored credential.

  This is why a client without a cookie jar sees a 302 on every store request (and a browser
  does not): the bootstrap cookies are the difference between the 302 and the real page.
- A final URL under `/login` means the session expired. So does a redirect whose `Location` is
  under `/login`, even one the client does not follow (another scheme or host).
- Reads at most 16 MiB, before and after decompression. A larger transfer is `changed`. The text must
  be UTF-8.
- Finds the `<div id="application_config" ...>` start tag and reads:
  - `data-userinfo` JSON: `logged_in`, `steamid`, `account_name`.
  - `data-store_user_config` JSON: `webapi_token`.
- HTML entities (`&quot;`, `&amp;`, decimal and hexadecimal entities) are decoded before JSON
  parsing.
- `logged_in == false` means `expired`. A missing/unparseable attribute or an empty token makes the
  client try the store home page (`GET https://store.steampowered.com/`, same contract) before the
  token fallback below. The recommendation queue is Playnite's page; the home page keeps working if
  that page changes shape.
- `Set-Cookie` values for `steamLoginSecure`, `sessionid` and `steamRefresh_steam` become the
  rotated cookie header.

### 2. Renew the session

```http
POST https://login.steampowered.com/jwt/finalizelogin
Cookie: steamRefresh_steam=<steamid>%7C%7C<refresh token>; sessionid=<session id>
Content-Type: application/x-www-form-urlencoded

nonce=<refresh token>&sessionid=<session id>&redir=https://store.steampowered.com/login/?redir=&redir_ssl=1
```

- The `nonce` is the token after `%7C%7C` in the refresh cookie, not the whole cookie value.

- Runs only after the store page answers `expired` and the credential has `steamRefresh_steam`.
- The answer names per-domain transfer endpoints in `transfer_info`. The client posts
  `nonce`, `auth` and `steamID` to the **store** endpoint
  (`https://store.steampowered.com/login/settoken`) with the session cookie. Steam now issues
  separate tokens per domain, so a community transfer cannot be reused for store requests.
- `Set-Cookie` from the transfer supplies a fresh `steamLoginSecure` (and may rotate
  `sessionid`/`steamRefresh_steam`). The account service persists the renewed header **before**
  validating it, so a later failure cannot lose a rotated refresh cookie.
- The renewed header is then validated with the normal store-page request.
- Only when the renewal itself is rejected, or the credential has no refresh cookie, does the
  session become `expired`. A network or page-shape failure keeps the credential.
- Concurrent store validations (check, catalog sync, achievement reads) are serialized inside the
  account service so two renewals cannot invalidate each other's refresh token.

### 3. Token fallback

```http
GET https://store.steampowered.com/pointssummary/ajaxgetasyncconfig
Cookie: <stored or rotated header>
```

Expected body:

```json
{ "success": 1, "data": { "webapi_token": "..." } }
```

- Used only when the store page has no parseable `application_config`/token.
- `success != 1`, a missing `data`, or an empty token means `expired`.
- The fallback has no identity fields, so the SteamID is decoded from `steamLoginSecure`; the
  account name is left empty and the app keeps the last known name from the account row.

### 4. Owned games

```http
GET https://api.steampowered.com/IPlayerService/GetOwnedGames/v1/
    ?access_token=<webapi_token>
    &steamid=<steamid>
    &format=json
    &language=english
    &include_appinfo=true
    &include_played_free_games=true
    &include_free_sub=false
    &skip_unvetted_apps=false
```

- Keeps numeric app ids with a non-empty name, trims whitespace, strips `™`, `®` and `©`, and
  deduplicates by app id.
- A 200 answer with a missing `response`/`games` array is `privacy`: Steam did not disclose the
  library. `game_count == 0` with an empty `games` array is a successful empty catalog.
- 401/403 is `expired`; 404 is `changed`.

### Play times

```http
GET https://api.steampowered.com/IPlayerService/ClientGetLastPlayedTimes/v1/
    ?access_token=<webapi_token>
    &min_last_played=0
```

- `response.games` has `appid`, `playtime_forever` (minutes), `first_playtime` and `last_playtime` (Unix seconds).
  0 or no value means that Steam does not know the date.
- The method is not in Steam's public documentation. A read with a real account on 2026-12-30 gave 134 games; 133
  had both dates, and no first date was later than the last one.
- `counters` uses it. See [steam-playtime-counter.md](steam-playtime-counter.md).

### 5. Steam Family group

```http
GET https://api.steampowered.com/IFamilyGroupsService/GetFamilyGroupForUser/v1/
    ?access_token=<webapi_token>
    &steamid=<steamid>
```

- `is_not_member_of_any_group == true` is a successful empty family catalog.
- Otherwise `family_groupid` is used for the shared-apps request. A missing group id is also
  treated as "no family".

### 6. Steam Family shared apps

```http
GET https://api.steampowered.com/IFamilyGroupsService/GetSharedLibraryApps/v1/
    ?access_token=<webapi_token>
    &steamid=<steamid>
    &family_groupid=<group id>
    &language=english
    &include_own=false
    &include_excluded=false
    &include_free=false
    &include_non_games=false
    &max_apps=10000
```

- Keeps entries with a numeric app id, a non-empty cleaned name and `exclude_reason == 0`.
- Excluded apps are left out, and nothing about them is logged.
- Duplicates are removed. The app merge treats owned as winning over family-shared.
- A family failure is isolated: owned catalog updates still apply, and the app reports the
  family error on its own, without failing the owned category.

## Achievements

Achievement definitions and the connected account's unlock state are read for one Steam app at a
time with the same session:

```http
GET https://api.steampowered.com/ISteamUserStats/GetSchemaForGame/v2/
    ?access_token=<webapi_token>
    &key=
    &appid=<app id>
    &l=<english|brazilian>
    &format=json
```

```http
GET https://api.steampowered.com/ISteamUserStats/GetPlayerAchievements/v1/
    ?access_token=<webapi_token>
    &key=
    &steamid=<steamid>
    &appid=<app id>
    &l=<english|brazilian>
    &format=json
```

`access_token` alone is not accepted by these two endpoints: Steam answers HTTP 400 HTML with
"Required parameter 'key' is missing", and `key=<token>` alone answers HTTP 403 HTML. A request
that carries both the derived `access_token` and an empty `key` parameter succeeds. This is
undocumented Steam behavior; the client sends the empty `key` and treats an unexpected 400/403
HTML answer as a categorized failure rather than assuming the shape.

### Observed response shapes

Sanitized with `l=english&format=json`; no cookie, token or SteamID is recorded here.

Normal game with achievements:

```json
{
  "game": {
    "gameName": "str",
    "gameVersion": "str",
    "availableGameStats": {
      "stats": [{ "name": "str", "defaultvalue": 0, "displayName": "str" }],
      "achievements": [{
        "name": "str",
        "defaultvalue": 0,
        "displayName": "str",
        "hidden": 0,
        "description": "str",
        "icon": "str",
        "icongray": "str"
      }]
    }
  }
}
```

```json
{
  "playerstats": {
    "steamID": "str",
    "gameName": "str",
    "achievements": [{
      "apiname": "str",
      "achieved": 1,
      "unlocktime": 1760000000,
      "name": "str",
      "description": "str"
    }],
    "success": true
  }
}
```

The player payload's `name` and `description` are localized by `l`; definitions and unlocks are
joined by the schema `name` and the player `apiname`.

| Case | Schema | Player | Meaning |
| --- | --- | --- | --- |
| App with no stats at all | 200 `{"game":{}}` | 400 JSON `{"playerstats":{"error":"Requested app has no stats","success":false}}` | none |
| Nonexistent app id | 400 JSON `{}` | 400 JSON with the same no-stats error | none |
| Stats but no achievements | 200 with `availableGameStats.stats` only, no `achievements` key | 200 `{"playerstats":{"steamID","gameName","success":true}}`, no `achievements` key | none |
| Private profile / undisclosed game details | 403 JSON `{"game":{}}` | 403 JSON `{"playerstats":{"error":"Profile is not public","success":false}}` | privacy |
| Invalid or expired token | 403 `text/html`, body starts `<html><head><title>Forbidden</title>... Access is denied. Retrying will not help.` | same | expired |
| Rate limiting / server error | 429 or 5xx after the shared bounded retries | same | `rate_limited` / `server` |
| Unexpected body or shape | 200 with an unparseable or incomplete body | any | changed |

An unlocked achievement with `unlocktime` 0 was not reproduced live in the first 100 games of the
probed account. The "no time" behavior is implemented from the specification and covered by a
fixture; it is not a captured response.

## Token lifetime

Steam uses three different lifetimes:

- `webapi_token` is short-lived (roughly one day, and Steam may rotate it sooner). GameNode never
  stores it: every startup check, Stores check and catalog sync validates the cookie and reads a
  fresh token first.
- `steamLoginSecure` is the store access cookie. Its JWT also expires in about a day; a browser
  silently renews it from `steamRefresh_steam` before it does. GameNode performs the same renewal
  (see "Renew the session") so the account stays connected.
- `steamRefresh_steam` is the long-lived renewal cookie set on `login.steampowered.com` when
  "remember me" is checked. Steam keeps it for roughly two hundred days and renews it during the
  exchange. It is the credential that makes a sign-in survive restarts for months, matching the
  browser's "remember me" behavior.

An API 401/403 after a successful store validation makes the catalog report `expired`, but it no
longer deletes the credential: the access token can be derived again on the next check. The app
removes the credential only when the store page itself rejects the session and renewal is
impossible.

## Retries and error categories

All Steam requests except the one for the public profile name share the retry policy:

- 429 and 5xx are retried at most three times (four attempts total) with a 100 ms, 200 ms, 400 ms
  backoff.
- A `Retry-After` header replaces the backoff: a number of seconds is capped at five, and a value that
  is not a number, such as a date, waits one second.
- After the retries: 429 is `rate_limited`, 5xx is `server`.

The plugin answers with an error code of the plugin protocol ([plugins.md](plugins.md)):

| Code | Meaning |
| --- | --- |
| `unreachable` | Connection failed or timed out |
| `rate_limited` | 429 after the bounded retries |
| `server` | 5xx or another unexpected HTTP status after retries |
| `expired` | Login redirect, `logged_in == false`, empty fallback data, or 401/403 |
| `privacy` | 200 owned response without a disclosed library |
| `changed` | The store page or JSON no longer matches the parsed contract, a 404 (`server` for achievements), or a redirect that left the Steam hosts or exceeded the limit |
| `invalid_credential` | The stored cookie header is empty or has a line break |

`fault` in `packages/plugin_steam/main.blood` makes the code from the error of `web.blood`, and
`catalog_error` in `packages/engine/stores.blood` turns it into the `CatalogError` that the screens
show. A family failure uses the same codes; the engine keeps it apart from the owned catalog, as
`shared_error`. The answer has only the code: no cookie, token, address, header or page body.

## Breakage behavior

Steam's store HTML and the family endpoints are unofficial. The client parses a narrow contract and
degrades instead of guessing:

- A store page layout change becomes `changed`, after the JSON token fallback has been tried. The
  app shows "Steam changed its response"; previously imported owned and family games stay cached and
  installed games are unaffected.
- An access-cookie expiry is renewed from `steamRefresh_steam` and is invisible to the user.
- A rejected refresh cookie, or a credential saved without one, becomes `expired`; the app
  removes the dead credential, the app keeps the cached library and asks for a new sign-in.
- A catalog token rejection keeps the credential and marks the catalog `expired`; the next check
  can mint a new token.
- A network outage becomes `unreachable`; the credential is kept and the cached
  library remains visible.
- Rate limits and server errors are retried briefly and then reported without a second sync
  starting.
- Steam Family can fail independently; the owned catalog and installed scan still complete.
- A superseded operation (sign-out or a newer attempt while one runs) returns no observations, so a
  late result cannot restore a catalog or credential.
