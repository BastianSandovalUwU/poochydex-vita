# Poochydex Vita

**Poochydex Vita** is a native PS Vita port of **Poochydex**, a Pokédex originally built with Angular. It follows the design of [Poochydex U](https://github.com/BastianSandovalUwU/Poochydex-U), the version for the Wii U.

> Homebrew project in development. Requires a PS Vita with HENkaku or Ensō and [VitaShell](https://github.com/TheOfficialFloW/VitaShell), or the [Vita3K](https://vita3k.org/) emulator.

## Download

You need a PS Vita that runs homebrew, an internet connection, and the **correct date and time** on the console. With a wrong date, the app cannot connect.

1. Download `poochydex_vita.vpk` from the [releases page](https://github.com/BastianSandovalUwU/poochydex-vita/releases).
2. Copy it to the console with VitaShell, by USB or FTP.
3. Open it in VitaShell and accept the installation.
4. Open **Poochydex Vita** from the LiveArea.

**To update**, install the new file over the old one. What the app has saved is kept.

**To uninstall**, delete the app from the LiveArea, and also the `ux0:data/poochydex/` folder with VitaShell.

## Status

| Stage | Description | Status |
|-------|-------------|--------|
| 1 | HTTPS and JSON from all the hosts, also from several threads | ✅ Done |
| 2 | Code of the Wii U version | ✅ Done |
| 3 | Pokémon list: sizes and speed on the console | ✅ Done |
| 4 | Detail, filters, and evolutions: the same | ✅ Done |
| 5 | Sleep, LiveArea, licenses, and release | ✅ Done |

The app opens on the list of all 1025 Pokémon, and each one has its own detail screen. The filters reduce the list to some generations, and add the Alola, Galar, Paldea, Hisui, Gigantamax, and Mega forms to it. The detail screen also shows the evolution family, with what each one needs to evolve, and the other forms of the Pokémon. It has the Pokédex entries of all the games, and it plays the cry of each Pokémon when it is shown. Everything is saved on the memory card (`ux0:data/poochydex/`), so what has already been seen loads right away and also works offline.

A quiet song plays in the background, and it goes down while a cry plays. □ in the list stops it and plays it again, and the choice is remembered. To hear your own music instead, save it as `music.ogg` (Ogg Vorbis) or `music.mp3` in `ux0:data/poochydex/`, up to 20 MB.

It starts in Spanish. START switches between Spanish and English at any time, and the choice is remembered.

| Control | In the list | In the filters | In the detail screen |
|---------|-------------|----------------|----------------------|
| D-pad / left stick | Move the selection | Move between the filters | Left / right: previous / next Pokémon. Down, only on the D-pad: choose the game of the Pokédex entry. With the evolutions, the forms, or the games open, move between them |
| L / R | Previous / next page | | Previous / next Pokémon |
| ✕ | Open the selected Pokémon | Mark or unmark the filter | Show the evolutions; there and in the forms, open the selected one; in the games, go back to the detail |
| ○ | | Close the filters | Close the evolutions, the forms, or the games; back to the list |
| △ | Open the filters | Close the filters | Next picture: Home model, shiny, Sugimori, Global Link |
| □ | Stop / play the music; try again after a connection error | Remove all the filters | Show or hide the other forms; try again after a connection error |
| START | Spanish / English | Spanish / English | Spanish / English |
| SELECT | | | Old cry; again, the current one |

Everything can also be done with the touchscreen. The PS button goes to the LiveArea, where the app is closed by peeling off its page.

## Building

You need Git, CMake, `pkg-config`, and [VitaSDK](https://vitasdk.org/). The path of the project cannot have spaces.

```bash
git clone https://github.com/vitasdk/vdpm
./vdpm/bootstrap-vitasdk.sh --install-dir "$HOME/vitasdk"
export VITASDK=$HOME/vitasdk PATH=$HOME/vitasdk/bin:$PATH
vdpm install curl jansson sdl2 sdl2_image sdl2_ttf

cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake
cmake --build build -j 8
```

The result is `build/poochydex_vita.vpk`.

## License

[MIT](LICENSE) for the code of this project. The font is [M PLUS 1p](data/fonts/OFL.txt), under the SIL Open Font License, with a bigger ✕ (`tools/enlarge_cross.py`). The song is [Lofi Hip Hop Loop](https://opengameart.org/node/94031), by omfgdude, in the public domain (CC0). The licenses of the libraries inside the app are in [THIRD_PARTY_LICENSES.txt](THIRD_PARTY_LICENSES.txt), which is also in the package. Pokémon names and images, including the icon and the pictures of the LiveArea, belong to their owners.
