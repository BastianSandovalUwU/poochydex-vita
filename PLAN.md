# Poochydex Vita: Project Plan and Context

Native PS Vita port of Poochydex. It keeps the design and most of the code of Poochydex U, the version for the Wii U, whose `PLAN.md` has the analysis of the web app and of the APIs.

Goal: the same app as on the Wii U, with the same design, controlled with the touchscreen and the buttons.

This plan was written on 2026-12-22 with what the sources of VitaSDK, SDL, curl, and Vita3K say. The author has a PS Vita with VitaShell, ready to install and test the app.

## Decisions

- **Its own repository**, chosen by the author to keep each console in order. It starts as a copy of the code of Poochydex U, which does not change.
- **The shared files keep the same names and folders in both.** A fix, a new name, or a change in the API has to be made in both repositories, and this way it can be copied without adapting it.
- **The layout is kept in 1280x720.** `SDL_RenderSetLogicalSize` multiplies it by 0.75: it takes 960x540 of the 960x544 of the Vita, and only 2 rows are left over at the top and 2 at the bottom.
- **Without the second screen:** `ui/tv_screen`, `TvFrames`, and the button that changes the TV are not part of this version.
- **Repository:** `poochydex-vita`, created on 2026-12-22. The app is called "Poochydex Vita", and its title ID is `PDEX00001`, confirmed by the author the same day.

## Tools

- VitaSDK has builds for Macs with Apple chips. Its package manager, `vdpm`, uses pacman now: `vdpm install curl jansson sdl2 sdl2_image sdl2_ttf`. Older guides with `install-all.sh` are out of date.
- Versions on 2026-12-22: curl 8.17.0 with OpenSSL 1.1.1, Jansson 2.15.1, SDL 2.32.8, SDL_image 2.8.12, SDL_ttf 2.24.0 with HarfBuzz. curl has no Brotli, and the app only asks for gzip.
- The packages `openssl` (1.0.2) and `openssl-1.1.1` cannot be installed together. curl needs the second one.
- Vita3K has a build for Macs with Apple chips. It takes the place of Cemu in the daily work: stage 1 confirmed that the network works there.

## What changes

About 900 of the 8200 lines of `source/` belong to the Wii U. The rest only uses SDL2, curl, Jansson, and the standard library.

| Part | On the Wii U | On the Vita |
|------|--------------|-------------|
| `main.cpp` | `WHBProc`, two renderers, startup errors in the WHB console | One renderer, a plain loop, startup errors in a system dialog. It also sets the size of the heap and of the thread stacks |
| `net/network` | `nn::ac`, a flag set at startup | `sceNetCtlInetGetState`, asked every time, so that it is right after waking up |
| `net/http` | Embedded certificates, read again by curl on every connection | Embedded certificates, read once for all the connections (`net/certificates`), and hosts looked up one at a time (see Risks) |
| `platform/worker_thread` | `OSSetThreadPriority` | `sceKernelChangeThreadPriority` |
| `input/gamepad` | VPAD | `sceCtrl` and the front panel of `sceTouch`. The rear panel is ignored |
| `input/wireless_controllers` | KPAD | Not needed |
| `gfx/renderer` | GX2 swap, `OSTime`, system font | SDL swaps the screen, SDL timers, font inside the package |
| `cache/sd_cache` | `fs:/vol/external01/poochydex/` | `ux0:data/poochydex/` |
| Package | `.wuhb` with an icon | `.vpk` with an icon and the pictures of the LiveArea |

These shared files also change, because they name the TV or the buttons: `ui/app`, `ui/settings`, `ui/list_screen`, `ui/detail_screen`, `ui/touch_buttons`, `input/actions.h`, `localization/language.h`, and `localization/texts.h`. All of `api/` and the rest of `ui/` should be copied as they are.

Buttons, by their position on the GamePad except for ✕ and ○:

| Button | Action |
|--------|--------|
| D-pad, left stick | Move |
| ✕ / ○ | Open or mark / back |
| △ | Filters in the list, next picture in the detail (only shiny until version 0.1.0) |
| □ | Try again, clear the filters, music in the list, other forms in the detail (these two after version 0.1.0) |
| L / R | Page in the list, previous and next Pokémon in the detail. The Vita has no ZL and ZR, and no screen uses both pairs |
| Start | Language |
| Select | Cry, in the detail (after version 0.1.0) |
| D-pad down | Choose the game of the Pokédex entry, in the detail (after version 0.1.0) |

There is only one set of button names, so `ButtonLayout` and the second text of `ButtonText` are not needed. "HOME: Exit" and the button of the TV leave the bottom bar, which gives room for bigger buttons.

## Size of the interface

The screen has 5 inches and the GamePad 6.2, so everything would be 20 % smaller: a button at the bottom, with its touch margin, would go from 4.7 to 3.8 mm high.

- **List:** 6 columns instead of 7, with the same 3 rows. Cards of 186x192 with a gap of 12 fill exactly the same grid as before (156x190 with a gap of 14), and leave room for bigger texts. It shows 18 Pokémon instead of 21.
- **Fonts:** 17, 20, 24, and 36, instead of the 15, 17, 21, and 32 of the Wii U. The same size in millimeters would be 19, 21, 26, and 40, but then some names do not fit in their card. See "Stage 3".
- **Sharp texts:** a text prepared for 1280x720 and shrunk to 0.75 looks blurry. `gfx::Renderer` has to open the fonts at 0.75 of their size and draw the result without scaling it. The screens do not notice it.
- **Detail, filters, and evolutions:** same layout, with the bigger fonts. The evolution families with 4 rows are the tightest part: there, the name goes next to the icon (see "Stage 4").

## Risks

Found in the sources of VitaSDK and libcurl. Stage 1 already has the solutions of the first three:

- **Thread stacks.** `std::thread` cannot choose its stack, and the Vita gives it a minimal one (only 4 KB are guaranteed). TLS and the image decoders need much more. Solution: define `_pthread_stack_default_user` (256 KB to begin with), which VitaSDK reads for every thread.
- **DNS from several threads.** The package of curl has no resolver of its own, and `gethostbyname` of VitaSDK keeps its answer in static memory. Two workers that look up different hosts at the same time can get the address of the other one, and fail now and then with a certificate error. Solution: `net/http` looks up each host behind a mutex, remembers it, and gives it to curl with `CURLOPT_RESOLVE`. A failed connection forgets the address.
- **Slow HTTPS.** With the certificates in memory (`CURLOPT_CAINFO_BLOB`) curl reads the whole bundle again on every new connection. With a file (`CURLOPT_CAINFO`) it keeps it, but once per client. Solution: `net/certificates` reads them once and gives them to every connection.
- **Limits of the kernel.** Vita3K does not have the ones of the console. OpenSSL used thousands of semaphores: see "First runs on the console".
- **Speed.** The processor is slower. The 512x512 models are the heaviest part: there may have to be fewer image workers than the 4 of the GamePad.
- **Suspension.** After waking up, the connections are broken. Solved in stage 5.
- **Closing.** The console closes the app without telling it, so a file could be left half written more often than on the Wii U. Solved in stage 5.

## Font

It needs a free one, because the app cannot count on the system font. M PLUS 1p and M PLUS Rounded 1c (OFL license) have everything: the accents, ♀, ♂, the arrows, −, and ✕ ○ △ □. Noto Sans and Nunito lack the symbols. Chosen: M PLUS 1p Medium, which takes 1.7 MB instead of 3.4. Its ✕ was made bigger in stage 3.

## Stages

Each one ends with a `.vpk` that the author tests. For now it is mostly in Vita3K. The first runs on a real PS Vita were on 2026-12-22. The app opened, but no download worked until the third one (see "First runs on the console"). With stage 5, the author confirmed that the app works on the console. The result of each check was not written down, so the lists under "Still to check on the console" stay as a guide in case something fails.

- [x] **Stage 1: minimal test.** A `.vpk` with only text that gets HTTPS and JSON from all the hosts, and then many icons from 4 threads at the same time. It was only run in Vita3K, but the whole app downloads on the console now. See "Stage 1".
- [x] **Stage 2: copy the code.** Works in Vita3K and on the console. See "Stage 2". Bring the `source/` of Poochydex U without the second screen and the wireless controllers, and replace the parts of the table above. Remove `source/network_test/` and what `net/http` only has for it. **Done when** it builds without warnings and opens the list with its original sizes.
- [x] **Stage 3: list.** Works in Vita3K and on the console. See "Stage 3". The 6 columns, the sizes of the texts and the buttons, and the speed. The font, the sharp texts, the buttons, the touchscreen, and the cache are already there since stage 2. **Done when** the scroll keeps 60 fps on the console, with the icons on the memory card, and the author accepts the sizes.
- [x] **Stage 4: detail, filters, and evolutions.** Works in Vita3K and on the console. See "Stage 4". The same, with the biggest families and the longest texts in both languages.
- [ ] **Stage 5: finish.** Suspension, no network, LiveArea, list of licenses, and release. Works in Vita3K and on the console; only publishing the release is missing. See "Stage 5".

## To decide

- Whether the PlayStation TV is supported, which has no touchscreen. Everything can be done with the buttons, so it should work, but the author cannot promise it without testing it there.

## Stage 1

`source/network_test/`, removed in stage 2 and still in the first commit of the code, got one thing from each host, first with the certificates in memory and then in a file. After that, 4 threads got 96 things at the same time (JSON, icons, and 512x512 models) and decoded them. Before each request it forgot the address of a host, and every 6 it opened new connections, to make the threads look for hosts and start TLS at the same time. The results were on the screen and in `ux0:data/poochydex/network_test.log`.

### Results in Vita3K (2026-12-22)

Five runs, one of them by the author, with 96 of 96 correct in all of them. The times, from the first two, are the ones of a fast computer and say nothing about the console, except when they are compared with each other:

| TLS handshake | Certificates in memory | In a file |
|---------------|------------------------|-----------|
| First host of the client (Poochydex API) | 781 and 723 ms | 707 and 722 ms |
| PokéAPI | 732 and 739 ms | 88 and 83 ms |
| GitHub | 654 and 700 ms | 28 and 26 ms |
| imgur | 889 and 913 ms | 385 and 357 ms |

So the certificates must not be read on every connection. The file was used until the first runs on the console. **Vita3K is enough for the daily work**, with network included.

### Problems found and solved

- **Every request failed with "no alternative certificate subject name matches target ipv4 address" (60) or a handshake failure (35).** `inet_pton` of VitaSDK answered -1 for the name of a host, because the system function of Vita3K answers an error instead of 0. libcurl only checks that it is not 0, so it took the name for an address and did not send it to the server. Fixed with our own `inet_pton`. It is not known whether the console does the same, but the new one is right in both cases.
- **`vita-elf-create: Invalid relocation type 25`:** the package of Jansson is position-independent code. The same version is built inside the project.
- **`multiple definition of pte_os...`:** OpenSSL asks for `-pthread`, which links the whole library, and libwebp asks for it again. The second one is removed in `CMakeLists.txt`.
- `SDL2_ttf.pc` does not declare HarfBuzz: it is linked separately.

### Still to check on the console

The network test is no longer in the app: to run it, build the first commit of the code. Its times help to choose the number of image workers and the speed of the processor.

- [ ] Nothing fails in several runs.
- [ ] The time of each connection, at the normal speed of the processor and at 444 MHz. Vita3K always says 444.
- [ ] The longest frame while the threads work.
- [ ] The free stack. Vita3K answers almost all of it, which does not look real.
- [ ] What happens when the console sleeps during the test.

## First runs on the console

On 2026-12-22 the author installed the app on a PS Vita. It opened and showed its texts, but nothing could be downloaded:

1. First run: `error adding trust anchors from locations: CAfile: app0:cacert.pem CApath: none` (77).
2. Second run, with the certificates embedded in the executable and read by the app: the spinner of the list never ended.

**Cause: OpenSSL ran out of semaphores.** Each of its locks is a `pthread_rwlock_t`, which takes several semaphores of the kernel, and every certificate has several locks. The 113 certificates took more than 2100, and the whole app reached 3634. Vita3K has no limit. The one of the console was not found in any document. With a limit of 1000 added to a copy of the app, Vita3K shows both failures, with the same message in the first one. The second one was an endless loop of our own: without semaphores, OpenSSL fails without advancing in the text of the certificates.

What changed:

- **`platform/openssl_locks`** has locks made with an atomic counter, without objects of the kernel. The linker puts them in the place of the ones of OpenSSL (`--wrap` in `CMakeLists.txt`). The app reaches 53 semaphores now. Before, it already had 298 when it began to read the certificates.
- **`net/certificates`** reads the certificates once for all the connections, from the executable (`data/cacert.S`). It ends when OpenSSL does not advance, and its error says how many could be read.

Checked in Vita3K: with a limit of 1000, the list, the details, the evolutions, and the shiny models load. With a limit of 400, the list loads. No semaphore is refused in either. The five hosts answer. A certificate that is expired, self-signed, from an unknown authority, or of another host is rejected. The locks were also tested on the Mac with 8 threads at the same time.

- [x] The downloads work on the console, confirmed by the author on 2026-12-22 with this change.

## Stage 2

The code of Poochydex U 0.1.0 without the second screen and the wireless controllers. All of `api/`, `localization/names`, and most of `ui/` are the same files.

What was decided on the way:

- **Texts:** the fonts are opened at 0.75 of their size and drawn without scaling, beginning in a whole pixel. This was planned for stage 3, but the font had to change now anyway.
- **Touch:** only the front panel, and only one finger. When it lifts, another one that is still on the screen starts a new touch, so the list does not jump.
- **Buttons:** L and R change the page in the list and the Pokémon in the detail. `ButtonLayout` and `ButtonText` do not exist here.
- **Startup errors** are shown in a dialog of the system.
- **The main loop never ends,** because the console closes the app without telling it.

### Checked in Vita3K (2026-12-22)

With simulated buttons and touches, starting without any saved file: loading, list, movement, filters, detail, evolutions, language, a flick of the list, and opening a card with the finger. 60 fps in every part. The only long frame, of 230 ms, was in the first seconds, while the list and its icons arrived: look at it on the console.

To see the pictures, a copy of the app has to draw on a surface with `SDL_CreateSoftwareRenderer` and save it: Vita3K does not let a program read the real screen.

### Still to check on the console

- [ ] It opens, and the texts are sharp and big enough to read.
- [ ] The scroll is smooth with the buttons and with the finger, also the first time, while the icons arrive.
- [ ] The left stick and L / R.
- [ ] The buttons at the bottom can be tapped, and the touch is where the finger is, also in the corners.
- [ ] The second time it opens from the memory card, also without a network.
- [ ] It goes on working after the console sleeps.

## Stage 3

The sizes, on 2026-12-22. The fonts are the same for all the screens, so the detail, the filters, and the evolutions were adjusted too:

- **Fonts:** 17, 20, 24, and 36, which are 13, 15, 18, and 27 pixels of the console. They are between 5 and 9 % smaller than on the GamePad, in millimeters, instead of 20 %. With 24, the widest name of the 1055 different ones takes 163 of the 174 of a card. With 26, five of them are cut.
- **Buttons:** 40 high instead of 32. With their touch margin they take the 52 of the bar at the bottom: 4.5 mm, close to the 4.7 of the GamePad. The bar takes that room from the one at the top, which goes from 64 to 56, so the grid and the detail keep their height.
- **Lines of a paragraph:** 1.25 times the size of the font, because the spacing of M PLUS is almost 1.5.
- **✕:** the one of the font is smaller than ○ △ □, and its other crosses are too thick or too small. `tools/enlarge_cross.py` makes it 4/3 bigger inside the font. It is the only change in `data/fonts/MPLUS1p-Medium.ttf`, and the license allows it.
- **Evolutions:** the families with one or two rows use the whole height of the panel, because Runerigus needs 4 lines. The cells are a bit wider, so that Hydrapple only needs 2.

### Checked in Vita3K (2026-12-22)

With scripted buttons and touches: the list, with forms and with the longest name (one of the Tauros from Paldea), the filters, the detail, no connection with a saved list, and the families of Eevee, Tyrogue, Applin, Yamask, and Nincada. Eevee and Applin also in English. 60 fps in every part, starting without any saved file, and the longest frame took 26 ms. The one of 230 ms of stage 2 did not happen again.

### Still to check on the console

- [ ] The texts can be read without effort, and the buttons can be tapped without looking for them.
- [ ] 60 fps in the list, with the icons on the memory card and also the first time.
- [ ] How many image workers and which processor speed are better. The emulator uses the power of the computer.

## Stage 4

On 2026-12-22, all the texts that come from PokéAPI were measured with the font of the app, in both languages: the 540 evolution families, read and described by the code of the app built for the Mac, and the names of the abilities, the genus, and the last Pokédex entry of the 1025 species, from the tables that PokéAPI publishes in its repository (`data/v2/csv`).

| Text | Result |
|------|--------|
| Conditions of the evolutions | All fit. The longest one is the one of Runerigus, with 4 lines |
| Pokédex entries | All fit: 20 in English and 9 in Spanish need the font one size smaller, which `drawParagraph` already does |
| Name and genus in the title | All fit, also with the forms. The longest one, a Tauros from Paldea in Spanish, takes 989 of the 1012 available |
| Abilities | Two were cut in Spanish: "Electricidad Estática", the one of Pikachu, and "Absorbe Electricidad" |

What changed:

- **Abilities:** a name that does not fit is written with the font one size smaller.
- **Eevee,** the only family with 4 rows, has the name next to the icon, which goes from 41 to 69.
- **Families that do not evolve** keep the room of one more row for the notice. With the higher cells of stage 3, the one of Phione and Manaphy was left outside of the panel.

### Checked in Vita3K (2026-12-22)

With scripted buttons and touches: Pikachu with its shiny model, a swipe to the next one, the filters in English, the families of Eevee, Phione, and Darkrai, moving inside a family and opening another member, the longest entry in both languages, and the detail and the evolutions without a connection. 60 fps in every part.

### Still to check on the console

- [ ] The texts of the detail and of the evolutions can be read without effort, also the smallest ones.
- [ ] How long a 512x512 model takes to appear, and whether the change of Pokémon stutters meanwhile.

## Stage 5

On 2026-12-22:

- **Suspension.** The console does not tell the app that it slept, nor that it was in the LiveArea. `network::update()` compares the clock of the console between two frames: with a gap of more than 2 seconds, it takes the connection as lost, the same as when the system says so. `net/http` then closes what was open, cuts the request in progress, waits up to 10 seconds for the Wi-Fi, and makes it again.
- **Without a network.** When the connection comes back, the app loads again what failed, as if the user pressed □.
- **Saved files.** `cache::writeFile` writes a `.tmp` file and gives it its name when it is complete, so closing the app never leaves a broken one.
- **Battery.** SDL kept the console awake as long as the app was open. Now the screen turns off with the settings of the system.
- **LiveArea.** `pic0.png` (960x544) while the app loads, and `bg.png` (840x500) and `startup.png` (280x158) in its page, with the design of the splash screens of the Wii U. They need those sizes and a palette of 256 colors, like the ones in the samples of VitaSDK. Vita3K does not check it.
- **Licenses.** `THIRD_PARTY_LICENSES.txt`, also inside the package as `licenses.txt`. It only has what the linker puts in the executable: HarfBuzz and libjpeg-turbo are not in it. `pthread-embedded` is LGPL: the source code and the way to build the app have to stay public.
- **Version** 0.1.0, which is `00.10` for the console.

### Checked in Vita3K (2026-12-22)

Vita3K cannot sleep, so a copy of the app stopped its main loop for 4 seconds, had no network for 2 or 3 more, and left the open connections without an answer:

| Case | Before | Now |
|------|--------|-----|
| Open a Pokémon right after waking up | "No internet connection" until □ is pressed | Loads when the network comes back |
| Sleep during a download | Still loading 6 seconds after the network came back | Loads |
| Open the app, or a Pokémon, without a network that comes back later | □ had to be pressed (not run, seen in the code) | Loads on its own |

Vita3K was also closed by force three times while the icons were being saved: none of the 107 files was broken. The five hosts answer with a limit of 1000 semaphores, the wrong certificates are rejected, and the list, the detail, the evolutions, and the shiny models keep 60 fps, also after the sleep.

### Still to check on the console

- [x] The package installs and the app works, confirmed by the author on 2026-12-22.
- [ ] The three pictures of the LiveArea look right.
- [ ] After sleeping for some minutes, and after going to the LiveArea and back, a new Pokémon loads without pressing □.
- [ ] The screen turns off on its own.
- [ ] The scroll and the change of Pokémon are smooth. If not, try fewer image workers (`kImageWorkers` in `main.cpp`) or the processor at 444 MHz.

### Release

Version 0.1.0 is ready since 2026-12-22, and the author publishes it. The files are the ones that were tested on the console, not a new build:

- Files: `poochydex_vita.vpk`, always with the same name, and `THIRD_PARTY_LICENSES.txt`.
- Keep the executable with symbols of each release (`build/poochydex_vita`), needed to read the addresses of a crash.
- The title ID, `PDEX00001`, cannot change anymore.
- The next versions have to raise `VITA_VERSION` in `CMakeLists.txt` and `kUserAgent` in `source/net/http.cpp`.

## Pictures of the detail

Added on 2026-12-23, after version 0.1.0, here and in the Wii U version at the same time. The detail can show the same four pictures as the web app.

- **One button for all of them:** △, or tapping the picture. It goes through the Home model, shiny, Sugimori, and Global Link, in the order of the web app and without the ones that the Pokémon does not have. For a Pokémon that only has the first two, it works as before.
- **The choice stays when the Pokémon changes,** decided by the author. The ones that do not have that picture show the Home model, and the next one that has it shows it again. It also stays when going back to the list. It is forgotten when the app is closed.
- **New pictures appear on their own:** the app downloads the whole list each time it starts. Today #1 to #386 have both artworks, and no alternate form has them. Only a new kind of picture needs a change in the app.
- **White frame for Sugimori:** those are JPEG files with a white background, which would look cut out over the card. Removing the background could also remove the white parts of the drawing.
- **Artworks are reduced to 512 pixels** (`kMaximumImageSize` in `gfx/texture_loader.cpp`), the size of the Home models, by the worker thread that decodes them. They have up to 1000 pixels, which would take almost 4 times the memory and the time to upload.
- **Only the chosen picture is downloaded,** also for the neighbors. While it loads, the Home model stays if it was already there; otherwise, the icon is shown. The Home model is only downloaded to replace a picture that fails.
- **Long titles use the small font:** "Global Link no disponible" does not fit next to the number with the usual one.
- **The corners of the panels no longer have a dark line:** `Renderer::createRoundedRect` starts from transparent white instead of transparent black, which mixed with the border when the textures are scaled to 0.75.

The new files are `ui/pokemon_pictures.{h,cpp}`, the same in both repositories.

### Checked in Vita3K (2026-12-23)

| Check, with scripted buttons | Result |
|------------------------------|--------|
| The four pictures of Pikachu; Sugimori and Global Link of Raichu and Gengar; the evolutions with Sugimori chosen | Correct |
| Sugimori in #386, then #387 and #388, which do not have it, and back | Sugimori, Home, Home, and Sugimori |
| Without a network: a saved artwork, and one that is not saved | It opens, and "Sugimori no disponible" with the icon |
| The Home view of Pikachu, compared with its screenshot of stage 4 | The same, except the text of the button and the corners of the panels |

### Still to check on the console

- [ ] How long an artwork takes to appear, and whether the change of Pokémon stays smooth meanwhile.

## Other forms

Added on 2026-12-23, after version 0.1.0, here and in the Wii U version at the same time. It is the "Varieties" section of the web app: the detail shows the species and all its alternate forms, and any of them can be opened.

- **A panel in the place of the ones of the detail,** like the evolutions. It opens and closes with □, and ✕ or a tap opens a form. The panel stays open, so that the forms can be compared. The button only appears when the Pokémon has other forms, and changing to one that has none closes the panel.
- **The same button tries again after a connection error,** which goes first: while there is an error in the detail, the button of the forms is not there.
- **99 more forms than the ones of the filters** (Rotom, Deoxys, Giratina, the caps of Pikachu...), decided by the author. They only appear in this panel: the list and its filters are the same as before. They are `otherForms()` in `api/known_forms.cpp`, with the pictures and types of PokéAPI. When the Poochydex API has one of them, its data goes first; today it has 5.
- **Left out on purpose:** the forms that look the same as another one (the totems, the meteors of Minior in other colors, Zygarde with Power Construct...) and 16 without a Home model, like the cosplay Pikachu and the builds of Koraidon and Miraidon. The web app shows many of them with a placeholder picture.
- **Opening a form does not change the filters.** `PokemonSelection` can show a Pokémon that the filter hides, and the list keeps its species selected. The previous and next ones are the neighbors of that species.
- **Names:** the ones of PokéAPI, which lacks 15 in Spanish. 13 of those were taken from the community (WikiDex and Pokémon GO Hub), and the females of Basculegion and Oinkologne are called like the ones that PokéAPI does have. All are in `localization/names.cpp`, like the rest.
- **Seven caps of Pikachu only have the Home model,** so there the button of the pictures disappears.

The size of the cells depends on how many forms there are: from 2 to 6 in most cases, 8 for Minior, and 10 for Pikachu. The new files are `ui/forms_panel.{h,cpp}`, the same in both repositories.

### Checked in Vita3K (2026-12-23)

| Check, with scripted buttons | Result |
|------------------------------|--------|
| Charizard, Tauros, Oricorio, and Pikachu: open the panel, move, and open a form | Correct |
| The longest name, "Tauros de Paldea (Variedad Combatiente)" | It fits in the title and in its cell |
| Without a network, a Pokémon that is not saved | □ tries again, and the button of the forms is not there |
| All the species with the code of the app, on a desktop build | 213 have other forms, no form is repeated, and all have a name, a type, and a Home model |
| 6000 random steps over the selection, the filters, and the forms, on the same build | No errors |
| The 297 pictures of the 99 forms, asked to PokéAPI | All exist, except the 7 shiny caps already left out |

### Still to check on the console

- [ ] How long the models of the panel take to appear, and whether moving stays smooth meanwhile.

## Cries

Added on 2026-12-23, after version 0.1.0, here and in the Wii U version at the same time. The detail plays the same two cries as the web app.

- **One button for both,** decided by the author: SELECT, or tapping the speaker of the card. The bottom bar has no room for another button. It plays the old cry, then the current one, and so on. The ones without an old cry repeat the current one.
- **The current cry plays on its own when a Pokémon is shown,** asked for by the author on the same day; the web app only plays it with its buttons. It is immediate when the detail opens. When the Pokémon changes inside the detail, also from the evolutions or the forms, it waits 0.4 s (`CryPlayer::playSoon`), so that the ones that are only passed by are neither heard nor downloaded.
- **The cry stops** when the Pokémon changes or when the detail is closed.
- **The speaker is between the height and the weight,** and the types moved up 10 pixels to give it room. It turns yellow while it plays, and the text below says which cry it is, or why it does not play.
- **The files are the ones of PokéAPI** (`cryUrl` in `api/pokeapi.cpp`), about 14 KB each. All the Pokémon and forms of the app have the current one. The old one exists up to #649 and for the forms 10001 to 10024 (`hasOldCry`).
- **Their names lie:** all of them end in `.ogg`, but 78 are MP3 and 24 are WAV. `audio/sound_decoder` looks at the contents. SDL reads the WAV files, and two small decoders inside the repository read the others: stb_vorbis and dr_mp3, in `third_party/`. They need no package, and both repositories have the same ones.
- **Downloaded when they are going to play,** and saved in `cries/`, so that they also play offline. After a failure, the same button connects again.
- **SDL uses the main audio port, which should not stop the music of the system** (`audio/speaker`). It is opened when the app starts, because the Wii U version needs it and both share the file.

### Checked in Vita3K (2026-12-23)

The sound that SDL gives to the console was recorded and compared with the original files.

| Check, with scripted buttons | Result |
|------------------------------|--------|
| Pikachu (MP3) and Groudon (Ogg), current and old | The same sound as the file |
| Without a network: a saved cry, and one that is not saved | It plays, and "Sin red" |
| Groudon, one of the heaviest: "Antiguo" and "Previous" next to "950.0 kg" | They fit |
| Semaphores | 56 at most, and none refused |
| The 1962 cries in Ogg and MP3, decoded on the Mac | All of them, from 0.2 to 3.8 s. The slowest takes 6 ms there |
| The 24 cries in WAV | Only their headers: all have 16 bits and one channel, like the one of Heat Rotom, which was played in Cemu |
| 236,000 damaged files, looking for undefined behavior and invalid memory accesses | No errors |
| On its own: opening the detail and the next Pokémon | The current cry of each one, once |
| Five Pokémon in a row | Only the last one is heard |

### Still to check on the console

- [ ] That it is heard without noise and at a good volume, on the speakers and with headphones.
- [ ] That it still plays after the console sleeps, and that the music of the system goes on.

## Background music

Added on 2026-12-23, after version 0.1.0, here and in the Wii U version at the same time.

- **The song is "Lofi Hip Hop Loop", by omfgdude** (https://opengameart.org/node/94031), chosen by the author. It is CC0, so it can be published with the app; the music of the games cannot. It lasts 2:08 and it was made to be repeated. It is `data/music.ogg`, exactly as it was downloaded, embedded in the executable: the package grows from 5.0 to 6.4 MB.
- **The user can have another one:** `music.ogg` or `music.mp3` in `ux0:data/poochydex/`, up to 20 MB, because the whole file stays in memory. One that cannot be read is ignored, and the song of the app plays.
- **In the list, □ stops it and plays it again.** It is on the first time, and the choice is saved (`musicOff` in `settings.json`). When it comes back, it goes on from where it was. After a failure, that button tries again, as always, and the control of the bar only works with a tap: that is why it loses the name of the button.
- **One output for everything** (`audio/speaker`): SDL can only open the audio of the Wii U once, so the callback mixes the music and the cry. The music plays at half of its volume, and at a fifth of it during a cry. Every change takes a moment, without clicks.
- **It is decoded on its own thread** (`audio/music_stream`), which keeps 2 seconds ready. The thread where SDL asks for the sound has a stack of 32 KB on the Wii U, too small for the MP3 decoder.
- **The name of the selected Pokémon is cut with "…"** when it does not fit next to the controls of the list, which now need more room.

### Checked in Vita3K (2026-12-23)

The sound that SDL gives to the console was recorded and compared with the song.

| Check, with scripted buttons | Result |
|------------------------------|--------|
| The song of the app, and a cry over it | The same as the file, without gaps. It goes down and comes back |
| □ to stop it and to play it again | Correct |
| Without a network: □, and a tap on the control | □ tries again and the music goes on; the tap stops it |
| Semaphores | 53 at most, and none refused |
| The song of the app and an MP3, decoded on the Mac and played over the loop | They start again without a gap or a jump |
| 9000 damaged songs, looking for undefined behavior | No errors |

### Still to check on the console

- [ ] The volume of the music next to the cries, on the speakers and with headphones.
- [ ] What happens when the music of the system is already playing.
- [ ] That it comes back after the console sleeps, and that it never cuts while many pictures load.

## Pokédex entries of all the games

Added on 2026-12-23, after version 0.1.0, here and in the Wii U version at the same time. The detail only had the most recent entry; the web app has all of them in a table.

- **A panel with the list of games,** decided by the author, in the place of the ones of the detail. It has every game whose Pokédex has the Pokémon, from the oldest to the most recent one: 38 for Pikachu, and 15 for half of the species. It opens with ↓ on the D-pad, or by tapping the entry; the left stick does not open it. Pokémon with only one entry do not have the control.
- **The entry of the marked game is below the list,** in the same place as in the detail. Moving to a game, or tapping it, is enough to choose it: ✕ and ○ close the panel, and both keep it.
- **The choice stays when the Pokémon changes,** like the picture. The ones that are not in that game show their most recent entry, and the next one that is in it shows it again. It is forgotten when the app is closed.
- **No new download:** PokéAPI sends all the entries in the response of the species, which the app already asked for. The details saved by version 0.1.0 only have the last one: they are shown at once, and completed when there is a connection. Without one, they stay as they are.
- **The texts are cleaned** (`joinLines` in `api/pokeapi.cpp`): the old games split them in lines and pages, and also some of their words. In Spanish, "capu-" and "llo" become "capullo", but "casco-calavera" keeps its hyphen; in English, all the hyphens at the end of a line belong to the word. 11 Spanish texts still have a hyphen in the middle of a word, like "agi-tar": PokéAPI has them like that.
- **The names of the 38 games** are the official ones, from the tables of PokéAPI, in `localization/names.cpp`.

The new files are `ui/games_panel.{h,cpp}` and `ui/pokedex_entries.{h,cpp}`, the same in both repositories.

### Checked in Vita3K (2026-12-23)

| Check, with scripted buttons and touches | Result |
|------------------------------------------|--------|
| Pikachu: open the panel with a tap, tap a game, move, and close it | Correct |
| The next Pokémon, the language, and the picture, with the panel open | It stays open, with the same game |
| Wyrdeer, with one entry, and Gholdengo, with two | The first one has no control and ↓ does nothing; the second one shows both |
| A detail saved by version 0.1.0, without a connection and then with it | Its only entry, and then all of them |
| Without a connection, a Pokémon that is not saved, with the panel open | The error is in the panel, and the chosen game comes back with the next one that is saved |
| Semaphores | 53 at most, and none refused |
| The 33,604 texts of the 1025 species, in both languages, read by the code of the app on the Mac, against the tables of PokéAPI | All correct, in order, and the same after saving and reading them |
| All those texts, measured with the font of the app | They fit in 3 lines or less |

### Still to check on the console

- [ ] That the games can be tapped with a finger when there are more than 24: their cells are the smallest of the app.
