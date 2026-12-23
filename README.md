# Poochydex Vita

**Poochydex Vita** is a native PS Vita port of **Poochydex**, a Pokédex originally built with Angular. It follows the design of [Poochydex U](https://github.com/BastianSandovalUwU/Poochydex-U), the version for the Wii U.

> Homebrew project in development, not released yet. Requires a PS Vita with HENkaku or Ensō and [VitaShell](https://github.com/TheOfficialFloW/VitaShell), or the [Vita3K](https://vita3k.org/) emulator.

## Status

| Stage | Description | Status |
|-------|-------------|--------|
| 1 | HTTPS and JSON from all the hosts, also from several threads | ✅ Done |
| 2 | Code of the Wii U version | ✅ Works on a real PS Vita |
| 3 | Pokémon list: sizes and speed on the console | Works in Vita3K, details on real hardware pending |
| 4 | Detail, filters, and evolutions: the same | Works in Vita3K, details on real hardware pending |
| 5 | Sleep, LiveArea, licenses, and release | Works in Vita3K, real hardware and release pending |

| Control | In the list | In the filters | In the detail screen |
|---------|-------------|----------------|----------------------|
| D-pad / left stick | Move the selection | Move between the filters | Left / right: previous / next Pokémon. With the evolutions open, move between them |
| L / R | Previous / next page | | Previous / next Pokémon |
| ✕ | Open the selected Pokémon | Mark or unmark the filter | Show the evolutions; there, open the selected one |
| ○ | | Close the filters | Close the evolutions; back to the list |
| △ | Open the filters | Close the filters | Normal / shiny |
| □ | Try again after a connection error | Remove all the filters | Try again after a connection error |
| START | Spanish / English | Spanish / English | Spanish / English |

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

## Installing

1. Copy the `.vpk` to the console with VitaShell, by USB or FTP.
2. Open it in VitaShell and accept the installation.

The console needs an internet connection and the **correct date and time**: with a wrong date, the certificates are rejected.

What the app saves is in `ux0:data/poochydex/`. What was already opened also works without a connection.

## License

[MIT](LICENSE) for the code of this project. The font is [M PLUS 1p](data/fonts/OFL.txt), under the SIL Open Font License, with a bigger ✕ (`tools/enlarge_cross.py`). The licenses of the libraries inside the app are in [THIRD_PARTY_LICENSES.txt](THIRD_PARTY_LICENSES.txt), which is also in the package. Pokémon names and images, including the icon and the pictures of the LiveArea, belong to their owners.
