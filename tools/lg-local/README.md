# LG webOS with classic controls

## Install and update

Save the following repository in Homebrew Channel on the TV. Remove previous local or upstream feeds for this app. Leave the app itself installed.

```text
https://github.com/DjordjeMancic97/nuvio-native-legacy/releases/latest/download/repo.json
```

Refresh the repository and choose **Update** on **Nuvio Legacy**. This build keeps `space.nuvio.native.legacy` and uses the same version for the app, IPK and Homebrew manifest. From 2.1.3 onward, the LG app also checks this fork for updates.

## Player sources on LG

Open **Sources** to see the current file number above the list. Press **Green** to jump to filters. Press OK on **All qualities** to cycle resolutions or move right to change the order. **Cached first** puts fresh TorBox hits first, **Most seeds** compares counts across qualities, **Smallest** prefers smaller files, and **Original** uses the previous grouping. Press Down to browse. OK selects a file and Back closes the panel. Filters reset on reopening. Failed sources stay available at the bottom of the new orders.

**TorBox cached** means the configured TorBox service confirmed that torrent hash. The lightning filter requires that confirmation. A cache hit cannot guarantee that a particular episode opens, that the link is valid or that delivery can keep up. An addon claim, unknown state, negative check and failed attempt have distinct labels. The buffer readout appears when webOS provides it. The player keeps its existing automatic selection policy.

## BingePile on LG

Weekly recommendations appear under **Watch together** on Home. In Search, select **Ask BingePile** or press **Green**. Ask a film or TV question, or try “Find something similar to Dark”. Press Up from the posters and select **Follow up** to refine the request or ask about a title. **Edit** replaces your last question. **New chat** starts fresh when you submit. If you get a written answer after a list, **Show picks** brings back those posters and **Answer** switches back. Press OK to open a poster or hold OK for **Save**. **Continue in background** lets you browse while waiting. Press Green or choose **Resume chat** to return.

The TV holds up to four prior exchanges in memory for the current profile. Each follow-up sends recent questions, answers, displayed titles and focus along with your new question. Switching profiles, signing out or submitting a new chat clears this context. The conversation endpoint does not write those exchanges to Firestore. Older versions use the original Ask endpoint behavior. The shared daily limit of eight generation requests includes follow-ups and weekly refreshes.

This build uses a one-way account filter to skip requests for unrelated logins. For matching sessions it sends the current Nuvio access token over HTTPS to the household Firebase function for verification with Nuvio. The function selects the two BingePile accounts server-side and sends genre preferences, your question and recent chat context to OpenAI. Suggested titles are checked against TMDB. Keep private details out of questions. Sign out of Nuvio to stop access. Local builds omit this feature unless configured with NUVIO_OWNER_FILTER.

## Episode availability

When the provider supplies a precise release time, the episode card uses the TV's local time. With only a date, the exact release hour remains unknown. You can still try an early source manually. A listing alone does not confirm that the source will play.

## Publish from GitHub

1. Push your changes to `lg-2.1-classic`. Keep the version unchanged until the code is ready.
2. [Edit VERSION](https://github.com/DjordjeMancic97/nuvio-native-legacy/edit/lg-2.1-classic/tools/lg-local/VERSION) on that branch. Use a higher three-part version such as `2.1.5` and commit it directly to the branch, or merge it there with your code.
3. Check the [Actions run](https://github.com/DjordjeMancic97/nuvio-native-legacy/actions). The workflow builds the ARM IPK, validates the package and feed, checks every uploaded digest, and publishes a tagged GitHub release. The TV URL stays the same.

Keep the latest stable release dedicated to LG. Mark unrelated releases as prereleases so they cannot replace the Homebrew feed. Each feed pins its assets to one version. A failed build leaves the previous public release available. If an upload fails, inspect and remove only the failed draft before retrying.

The workflow uses the repository secret `LG_PUBLIC_CLIENT` for the three anonymous client properties described below. These values are public in the compiled app. Supply no personal credentials. The workflow has write access only during the release job.

This branch builds on the [2.1.1 LG profile fix](https://github.com/DjordjeMancic97/nuvio-native-legacy/tree/lg-2.1) from upstream `integracao/2.1` at `7a14eacccd24d5fd9c7a75f879ea458da7889aef`.

## Changes

- On webOS, use the 2.0.8-style settings grid, category pages and remote navigation. The existing list preference is respected. Two shortcuts beside Search open the 2.1 presets (wand) and parental controls (shield).
- Restore the compact player controls and direct audio, subtitles, aspect ratio and restart buttons. Keep 2.1 playback logic, multipart navigation and the extra options menu. Some secondary dialogs and settings still use 2.1 components.
- Keep the full bearer header within the session token limit.
- Reuse a completed profile sync when entering Home. A profile selection can still resume an interrupted sync.
- Validate empty and alternate-format profile data. Require confirmed locks before automatic entry.
- On webOS, show the failing stage and HTTP status. A rate-limited profile list or lock read honors Retry-After and allows one automatic retry. Without a usable header, wait 60 seconds after the first 429 and 120 after another.
- From 2.1.4, use the 2.0.8-style Home, Continue Watching cards, tabs, Search, Explore, Library, Agenda, TV Guide and Profile. The final Explore tile, Guide options and Profile's More options open the newer views. The LG text default is 85%. A previously forced 100% setting migrates once. Use Settings to select a different size.
- Search groups repeated movie and series IDs by type and fills missing poster and background art from matching copies. Different identifiers remain separate, even when names match. A conflicting movie or series response from a catalog addon is skipped so a compatible provider can supply episodes.
- Offline tests cover repeat searches, mixed IDs and all 366 synthetic Bleach video IDs on fresh, cached and wrong-type fallback loads. Run `bash tests/lg_classic.sh`, `bash tests/lg_library.sh` and `bash tests/episodiosdup.sh` on the development Mac.

## Rebuild on macOS

Use a checkout and SDK path without spaces. The tested tools are Apple Clang 21, GNU Make, Python 3, Zig 0.13.0, GNU-compatible readelf, and ares-package from @webos-tools/cli 3.2.6. The [openlgtv SDK](https://github.com/openlgtv/buildroot-nc4/releases) must include the ARM sysroot and GCC 14.2.0 runtime. The host only needs the SDK files, so the SDK compiler itself need not run on the Mac.

Set `WEBOS_SDK` to the extracted `arm-webos-linux-gnueabi_sdk-buildroot` directory. Override `ZIG`, `READELF` and `NUVIO_ARES_PACKAGE` with absolute executable paths as needed. The defaults are `zig`, `arm-webos-linux-gnueabi-readelf` and `ares-package`.

Provide the three client settings in an untracked `local.properties` in the project root or set `NUVIO_PROPERTIES` to its path. Use one `NAME=value` line for each of `NUVIO_SUPABASE_URL`, `NUVIO_SUPABASE_ANON_KEY` and `TV_LOGIN_WEB_BASE_URL`. Use only the app's public anonymous client configuration. Values are compiled into the executable. Never use a personal access token, service key or addon credentials.

```sh
bash tools/lg-local/build.sh
python3 tools/lg-local/feed.py
```

The package, SHA-256 checksum and feed go to `build/lg-local/`. For an optional LAN-only test, run `python3 tools/lg-local/serve.py --test`.

This lightweight variant omits local P2P, DTS and Dolby Vision conversion, advanced libass rendering and bundled TMDB, Trakt and Simkl client settings.

## Offline checks

Run from the repository root with the upstream SDL2 development dependencies installed.

```sh
export SDL_VIDEODRIVER=dummy
bash tests/lg_classic.sh
for suite in nuvem_bearer perfilsel perfis21 sync_perfis_retentar sync_prioridade syncordem sessao_corrida desc_sessao_pin episodiosdup
do
    bash "tests/$suite.sh" || exit 1
done
```

The previous 2.1.1 TV package had SHA-256 `08fd88e35c1a23b8a62734468b2d8f02e0f5786169e3d8599a1772b2c821ef47`. Archive timestamps can change the IPK checksum between builds. The stripped executable in that package had SHA-256 `8c709a09b2bfdeb52d7b1494dc6d1cd55853586212d7dd23751b67cbb93b5503`.
