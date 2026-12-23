# ImmichFrame reference for a native Tab5 frame

Research snapshot: upstream ImmichFrame `main` at commit `bb87a5043ddfb8b1bf0f86248e0e1e5e24a9a20d`; Immich `main` at `c1404a48f30751361513a640122b3201df9e4852` currently describes API `4.0.0-rc.0`. The known server snapshot in the server wiki was Immich 3.4.2, whose release-tag OpenAPI spec differs from current `main`. Re-check the actual running server version and its spec before implementation.

## What the upstream frame does

**Verified upstream behavior:** ImmichFrame is a separate client/service that turns Immich media into a slideshow. Its settings cover display interval and transitions, clock/date/progress and photo metadata overlays, image fill/pan/zoom, optional video/audio, and configurable layout. Per-account filters include albums, people, favorites, tags, date bounds, minimum rating, archived assets, videos, and Immich memories (on-this-day/birthday). [Overview](https://github.com/immichFrame/ImmichFrame/blob/main/docs/docs/overview.md) · [configuration](https://github.com/immichFrame/ImmichFrame/blob/main/docs/docs/getting-started/configuration.md)

The current implementation builds a filtered random-asset pool via `POST /api/search/random`; it asks for EXIF and people metadata. Filter branches for favorites, selected albums, people, and tags are ORed, while visibility (timeline plus optional archive), non-trashed status, image/video type, date bounds and rating apply as common filters. [AccountSearchPool.cs](https://github.com/immichFrame/ImmichFrame/blob/main/ImmichFrame.Core/Logic/Pool/AccountSearchPool.cs) · [SearchFilters.cs](https://github.com/immichFrame/ImmichFrame/blob/main/ImmichFrame.Core/Helpers/SearchFilters.cs) · [PooledImmichFrameLogic.cs](https://github.com/immichFrame/ImmichFrame/blob/main/ImmichFrame.Core/Logic/PooledImmichFrameLogic.cs)

Upstream refreshes its API-backed pool on a configured interval, chooses the next asset from the pool, and fetches image media as needed. Its optional `DownloadImages` cache is disabled by default; when enabled, it stores fetched image preview media under an `ImageCache` directory and expires items according to `RenewImagesDuration`. This is a useful behavior reference, not a reason to duplicate the server-side cache design on an MCU. [configuration](https://github.com/immichFrame/ImmichFrame/blob/main/docs/docs/getting-started/configuration.md) · [PooledImmichFrameLogic.cs](https://github.com/immichFrame/ImmichFrame/blob/main/ImmichFrame.Core/Logic/PooledImmichFrameLogic.cs)

## Immich API building blocks

**Verified in Immich's current OpenAPI spec/docs:** API paths are relative to `/api`. The spec recognizes API-key auth in the `x-api-key` header (also bearer/cookie auth). Use a dedicated API key with the minimum permissions supported by the installed Immich version; do not put credentials in URLs or logs. Upstream ImmichFrame sets `X-API-KEY` on requests. [OpenAPI spec](https://github.com/immich-app/immich/blob/main/open-api/immich-openapi-specs.json) · [ImmichFrame HTTP helper](https://github.com/immichFrame/ImmichFrame/blob/main/ImmichFrame.Core/Helpers/HttpClientExtensionMethods.cs) · [Immich API-key instructions](https://docs.immich.app/features/command-line-interface#obtain-the-api-key)

| Need | API route | Practical notes |
|---|---|---|
| List albums for a settings picker | `GET /api/albums` | Returns album objects including `id`, `albumName`, `assetCount`, and optional `albumThumbnailAssetId`. Requires `album.read`. |
| List people for a picker | `GET /api/people` | Paginated response (`people`, `total`, `hasNextPage`); handle pagination and hidden-person policy. Requires `person.read`. |
| Select assets | `POST /api/search/random` | Both the checked v3.4.2 tag and current `main` describe random selection with a `filter`; use bounded request sizes. Prefer `filter.albumIds`, `filter.personIds`, and `filter.takenAt`: legacy top-level album/person/date fields are marked deprecated since v3.2.0 in both specs. Requires `asset.read`; `searchAssets` is a distinct metadata search endpoint and its request shape is not interchangeable. |
| Fetch display rendition | `GET /api/assets/{id}/thumbnail?size=preview&edited=true` | Media-size enums are version-sensitive: Immich v3.4.2 lists `thumbnail`, `preview`, `fullsize`, and `original`, while current `main` (4.0.0-rc.0) lists only `thumbnail`, `preview`, and `fullsize`. Thumbnail requests require `asset.view`; the separate original endpoint requires `asset.download`. Use `preview` for routine frame display. `edited=true` requests the edited/cropped version if available. |
| Fetch original | `GET /api/assets/{id}/original` | Separate download endpoint; may be much larger than preview. Avoid for normal slideshow unless there is a specific use. |
| Person portrait (optional UI) | `GET /api/people/{id}/thumbnail` | Distinct from asset thumbnail; only needed to decorate a settings picker. |

Sources: [Immich OpenAPI spec](https://github.com/immich-app/immich/blob/main/open-api/immich-openapi-specs.json) · [Immich v3.4.2 OpenAPI spec](https://github.com/immich-app/immich/blob/v3.4.2/open-api/immich-openapi-specs.json) · [official API docs index](https://docs.immich.app/api/)

## Relevant design recommendations (not claims about upstream)

- **Keep the first embedded milestone small:** settings for server URL/key, slideshow interval, all-photos vs selected album(s), and the requested same-month lookback across configurable prior years. Make SD caching opt-in and formatting a separate explicit confirmation path. Never format automatically on boot.
- **Use Immich's random-search filter for ordinary album/person/date selection**, rather than downloading a large asset catalogue to the Tab5. For “same month/season in earlier years,” calculate explicit local-date windows for each target year and query taken-at ranges (or fetch a bounded candidate set and filter locally if server semantics/version make combined windows awkward). Clarify that “season” needs a user-defined hemisphere/month mapping; Immich has no single universal season definition in the API.
- **Do not assume OR semantics across multiple filters.** ImmichFrame explicitly creates separate OR branches for album/person/favorite/tag sources and combines those with common constraints. Decide and document whether multi-album/person choices mean union or intersection; test the request against the target Immich version.
- **Stream bounded preview downloads and decode incrementally where possible.** Keep one current frame plus a small next-frame buffer; impose response-size/time limits and recover from stale IDs, 401/403, 404, server errors, malformed JSON, and network loss. Progressive JPEG, WebP support, and decoder RAM/PSRAM limits must be validated against the actual Tab5 display pipeline. Avoid loading originals by default.
- **Cache only useful display renditions.** A compact disk cache keyed by asset ID plus rendition/edit state can reduce repeated Wi-Fi traffic; add size/age limits, atomic writes, and cleanup. With SD caching off by default, continue in RAM and do not require/format a card. Immich may redirect media requests; ensure the HTTP client preserves authorization only for the trusted configured Immich origin and does not leak the API key to a redirected host.
- **Treat API key storage as a security decision.** Touchscreen provisioning is convenient, but persistent plaintext in firmware/NVS or serial logs is risky. Prefer setup-time entry and protected storage where available, provide clear reset/revoke guidance, and use HTTPS when the server supports it. A preconfigured build input must not be checked into public source or emitted in build logs/artifacts.
- **Refresh pickers and asset candidates independently.** Album/person lists change less often than media rotation; refresh them on settings entry or a conservative interval. Keep the UI usable if picker enumeration fails, and make selected IDs refreshable if albums/people are removed.

## Embedded-port pitfalls / open checks

- Immich is actively developed: endpoint payloads, permissions, and behavior depend on server version. The current `main` spec is a 4.0.0 release candidate and is not a substitute for the deployed server contract. The checked v3.4.2 release spec is available at the tag URL above. Query `/api/server/version` or otherwise record the live version, then test the exact payloads against that deployment before locking DTOs.
- `search/random` is documented as stable in both checked specs. Its newer `filter` field is present in v3.4.2, while older top-level fields remain in the DTO but are deprecated. Validate exact request JSON against the installed server's OpenAPI, especially `takenAt` date-window semantics and filter combinations.
- The spec documents `size=preview` etc. but does not guarantee a maximum byte size, codec, color profile, or exact pixel dimensions for each rendition. Verify content type, redirect behavior, edited-image handling, and decoder compatibility on the actual server and Tab5 firmware.
- API-key permission labels evolve, so confirm them against the installed server's spec/UI. In the checked v3.4.2 spec, random asset selection needs `asset.read`, preview thumbnails need `asset.view`, album/person pickers need `album.read` / `person.read`, and original downloads need `asset.download`. Request only permissions actually needed; a read-only frame should avoid mutation endpoints.
- Shared-library behavior needs a real compatibility test: an ImmichFrame issue reports that random search may not return assets shared to a frame account unless they appear in its timeline. Treat shared-album support as unverified, not guaranteed by a visible album picker. [Upstream issue](https://github.com/immichFrame/ImmichFrame/issues/625)
- “Same month/season across years” is a product rule rather than a built-in ImmichFrame feature or a dedicated Immich search endpoint. Clarify leap-day behavior, local timezone/date source, inclusive/exclusive boundaries, treatment of missing EXIF dates, and whether current-year photos are included.

## Primary source URLs

- ImmichFrame `main`: https://github.com/immichFrame/ImmichFrame/tree/main
- ImmichFrame overview: https://github.com/immichFrame/ImmichFrame/blob/main/docs/docs/overview.md
- ImmichFrame settings: https://github.com/immichFrame/ImmichFrame/blob/main/docs/docs/getting-started/configuration.md
- ImmichFrame search/filter implementation: https://github.com/immichFrame/ImmichFrame/blob/main/ImmichFrame.Core/Logic/Pool/AccountSearchPool.cs and https://github.com/immichFrame/ImmichFrame/blob/main/ImmichFrame.Core/Helpers/SearchFilters.cs
- ImmichFrame rendition/cache implementation: https://github.com/immichFrame/ImmichFrame/blob/main/ImmichFrame.Core/Logic/PooledImmichFrameLogic.cs
- Immich current `main` OpenAPI (4.0.0-rc.0 at snapshot): https://github.com/immich-app/immich/blob/main/open-api/immich-openapi-specs.json
- Immich v3.4.2 OpenAPI: https://github.com/immich-app/immich/blob/v3.4.2/open-api/immich-openapi-specs.json
- Official Immich API docs: https://immich.app/docs/api/
- Official API key instructions: https://immich.app/docs/features/command-line-interface#obtain-the-api-key
