# Lane 4 Home Themes (`alvidaa/themes/`)

Modular Home-screen layouts for the standalone C++/GLES3 DirectFB launcher (`alvidaa-ui`). Each theme lives in its own header and draws onto the shared `Canvas` using a read-only `View` snapshot — no supervisor, APM, Model-RPC, or preference changes required.

## Included themes

| ID | Label | Inspiration | File |
| --- | --- | --- | --- |
| `alvidaa` | Alvidaa Classic | Default Lane 4 dock + pan | [`alvidaa.hpp`](alvidaa.hpp) |
| `tvos` | tvOS Home | Lane 3 `native-tvos.js` (`@SGNight`) | [`tvos.hpp`](tvos.hpp) |
| `deskbox` | Deskbox Console | Lane 3 `deskbox-home.js` (`@lhenr1que`) | [`deskbox.hpp`](deskbox.hpp) |
| `fmtv` | Free My TV | Lane 3 `free-my-tv-native.js` (`@JacksonDCollins` et al.) | [`fmtv.hpp`](fmtv.hpp) |
| `minimal` | Minimal Flat | Lane 1 `launcher/next/minimal.html` (`@SayanthD`) | [`minimal.hpp`](minimal.hpp) |
| `quatro` | Quatro | Four-app pt-BR Home: clean Android TV header + tvOS dock | [`quatro.hpp`](quatro.hpp) |

Users switch themes live in **Home settings → Launcher theme** (`alvidaa_theme` in `alvidaa-prefs.json`).

## Quatro

A personal Home built around four pinned apps (Plex, YouTube, Globoplay and the browser), with every Home string in Brazilian Portuguese. It differs from the other themes in three ways:

- **Own artwork.** The brand tiles, door icons and backdrop glow are pre-rendered PNGs in [`quatro/`](quatro/) (sources are the `.svg` files next to them; `quatro/render.sh` re-renders them). Both asset pipelines (`alvidaa/assets.cjs` and `tv-runner/prepare-assets.py`) ship them as `quatro_<name>.rgba`. A favorite is matched to its tile by name (`plex`, `youtube`, `globoplay`, `browser`/`navegador`/`internet`); any other favorite falls back to the icon the TV reports.
- **Favorites first.** `ThemeSpec::appsAfterFavorites` makes the shell order the Shortcuts band as favorites, Apps, TV settings, Home settings. The other themes keep Apps first.
- **Own date and greeting.** `View` carries `hour`, `minute`, `weekday`, `day` and `month` so the theme can format them; the Apps drawer and the settings pages are drawn by the shell and stay in English.

Pin the four apps in **Home settings → Apps** for the tiles to appear. `tv-runner/build-fmtv.py` builds the TV binary with `-DALVIDAA_DEFAULT_THEME="quatro"`, so a fresh install starts on it; a saved `alvidaa_theme` preference still wins, and host tests keep the `alvidaa` default.

## Adding or editing a theme

1. Create `backends/directfb-launcher/alvidaa/themes/<id>.hpp` returning a `ThemeSpec` (`id`, `label`, `accent`, `drawBackground`, `drawHome`, `appsAfterFavorites`) using the helpers in [`theme.hpp`](theme.hpp).
2. Register it in [`registry.hpp`](registry.hpp) (`alvidaa_theme` validation, Home settings cycling, and `Shell::status()` pick it up automatically).
3. Test locally without a TV:
   - `python3 -m unittest backends/directfb-launcher/test_native_parity.py`
   - `node backends/directfb-launcher/emulator/cli.cjs` (live interactive preview on Linux)

For radically different navigation/UX models that don't fit the shared `Dock` + `Shortcuts` state machine, `alvidaa-supervisor` also supports swapping the `--ui` binary directly without forking the supervisor or vendor IPC layer.
