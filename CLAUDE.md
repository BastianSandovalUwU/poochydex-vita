# Poochydex Vita

Native PS Vita port of Poochydex, with the design of the Wii U version (Poochydex U). C++17 homebrew built with VitaSDK, packaged as a `.vpk`.

**Read [PLAN.md](PLAN.md) first:** it has the decisions, their reasons, the stages, and what was found in each one.

## Workflow

- **Build after every change.** Every change must end with a successful build, with no errors **and no warnings**:
  ```bash
  export VITASDK=$HOME/vitasdk PATH=$HOME/vitasdk/bin:$PATH
  # Only on first run or when CMakeLists.txt changed:
  cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake
  cmake --build build -j 8
  ```
  Output: `build/poochydex_vita.vpk`. The user tests it on a real PS Vita, and in Vita3K: do not write down anything as checked on the console until the user says so.
- Try it before in Vita3K: `/Applications/Vita3K.app/Contents/MacOS/Vita3K --frontend sdl build/poochydex_vita.vpk`. The files of the app are in `~/Library/Application Support/Vita3K/Vita3K/fs/ux0/data/poochydex/`. It only closes with `kill -9`.
- Work in stages: analyze, propose a plan, agree on where to start, and only then write code.
- The user handles git: do not commit, push, or switch branches.
- Talk to the user in Spanish; everything inside the repository is written in English.
- Only open the paths the user points to; do not browse sibling folders.
- Keep `PLAN.md` up to date: results, problems solved, and decisions that change.

## Shared code

The files shared with Poochydex U keep the same names and folders, so that a fix can be copied between both. Do not rename or move them. All of `api/`, `audio/` (except `built_in_song.cpp`), `third_party/`, and most of `ui/` are identical: before changing one of those, think whether the change belongs in both repositories. In them, "the SD card" is the memory card.

These are different on purpose:

- **Platform:** `main.cpp`, `gfx/renderer`, `input/gamepad`, `net/http`, `net/network`, `platform/`, and `cache/sd_cache`. `net/certificates`, `net/host_addresses`, `data/{cacert,music}.S`, and `platform/{inet_pton,memory,openssl_locks}.cpp` only exist here.
- **Without the TV and the other controllers:** `ui/app`, `ui/settings`, `ui/list_screen`, `ui/detail_screen`, `ui/touch_buttons`, `input/actions.h`, `localization/language.h`, and the names of the buttons in `localization/texts.h`.
- **Sizes for a smaller screen:** the constants of `ui/screen_bars.h`, `ui/pokemon_card`, `ui/list_screen`, `ui/touch_buttons`, `ui/detail_card`, `ui/detail_view`, `ui/stats_table`, and `ui/evolution_panel`. The last one also puts the names of Eevee's family next to the icons, and `ui/detail_view` makes the longest abilities smaller. When copying a fix, keep what each repository has.

## Code rules

The same as in Poochydex U:

- **Everything in English**, except the Spanish half of the on-screen texts. Those always go in both languages, in `source/localization/`.
- **Descriptive names.** No single letters or cryptic abbreviations, not even for loop indices.
- **No unnecessary comments.** Only the *why* of something non-obvious: library workarounds, hardware or API quirks.
- `camelCase` for variables and functions, `PascalCase` for types, `kPascalCase` for constants, lowercase namespaces, 3-space indentation, function opening brace on its own line.
- No magic numbers: extract them into named constants.
- Compiled with `-fno-exceptions -fno-rtti`.
- Every new `.cpp` file must be added to `target_sources` in `CMakeLists.txt`.

## Platform rules

- **The screens are drawn in 1280x720,** and `gfx::Renderer` reduces them to 960x540. Only the renderer knows the pixels of the console: it prepares the texts with them, so that they stay sharp. The touch panel uses `gfx::positionOfPixel`.
- **The font sizes are shared by all the screens** (`kFontSizes` in `gfx/renderer.cpp`). After changing them, check the longest texts, listed in "Stage 3" and "Stage 4" of PLAN.md.
- **`data/fonts/MPLUS1p-Medium.ttf` is not the original:** `tools/enlarge_cross.py` made its ✕ bigger. Run it again if the font is updated.
- **A button can have two actions** (`input/gamepad.cpp`) only when no screen uses both. The exception is □ in the detail: it opens the forms, unless there is something to try again.
- **Never block the main loop.** Network, files, and image decoding run on worker threads. Only the main thread draws and creates textures.
- **Do not remove `_pthread_stack_default_user`** (`source/platform/memory.cpp`): without it the threads get a minimal stack, too small for TLS and the image decoders.
- **Do not remove `source/platform/inet_pton.cpp`:** without it, libcurl can take the names of the hosts for addresses, and every HTTPS request fails (seen in Vita3K).
- **Hosts are looked up in `net/host_addresses`,** never by libcurl: `gethostbyname` of VitaSDK is not safe between threads.
- **Do not remove `source/platform/openssl_locks.cpp`** nor its `--wrap` options: the locks of OpenSSL use thousands of semaphores, and the console runs out of them. Vita3K has no limit and does not show the problem. Be careful with anything that creates many mutexes, semaphores, or threads.
- **Certificates are embedded in the executable** (`data/cacert.S`) and read once by `net/certificates`, which all the connections share: `CURLOPT_CAINFO` and `CURLOPT_CAINFO_BLOB` read them again for each client or connection. After changing it, check that a wrong certificate is still rejected (https://badssl.com).
- Jansson is built inside the project: the one of VitaSDK is position-independent code and `vita-elf-create` rejects it.
- The path of the project cannot have spaces: the macros of VitaSDK split their arguments with them.
- **The console does not tell the app that it slept or that it is being closed.** Do not count on any code at the exit, and save files only with `cache::writeFile`, which never leaves one half written. `network::update()` notices the sleep, and `net/http` makes the lost request again: do not keep a connection open anywhere else.
- **The pictures in `assets/sce_sys/`** need their exact size and a palette of 256 colors without interlacing. The console can refuse to install the package, and Vita3K does not check it.
- **`THIRD_PARTY_LICENSES.txt`** goes in the package and in each release: update it when a library changes.
- The title ID (`PDEX00001`) cannot change: with another one, an update would be another app.
