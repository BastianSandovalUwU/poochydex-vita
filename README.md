# Poochydex Vita

**Poochydex Vita** is a native PS Vita port of **Poochydex**, a Pokédex originally built with Angular. It follows the design of [Poochydex U](https://github.com/BastianSandovalUwU/Poochydex-U), the version for the Wii U.

> Homebrew project in an early stage: for now it is only a network test. Requires a PS Vita with HENkaku or Ensō and [VitaShell](https://github.com/TheOfficialFloW/VitaShell), or the [Vita3K](https://vita3k.org/) emulator.

## Status

| Stage | Description | Status |
|-------|-------------|--------|
| 1 | HTTPS and JSON from all the hosts, also from several threads | ✅ Works in Vita3K, real hardware pending |
| 2 | Code of the Wii U version | Not started |
| 3 | Pokémon list | Not started |
| 4 | Detail, filters, and evolutions | Not started |
| 5 | Finish and release | Not started |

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

What the app saves is in `ux0:data/poochydex/`.

## License

[MIT](LICENSE) for the code of this project. The font is [M PLUS 1p](data/fonts/OFL.txt), under the SIL Open Font License. Pokémon names and images belong to their owners.
