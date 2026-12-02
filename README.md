# GaupeNES

[![Build](https://github.com/bamsen04/GaupeNES/actions/workflows/build.yml/badge.svg)](https://github.com/bamsen04/GaupeNES/actions/workflows/build.yml)
[![Latest release](https://img.shields.io/github/v/release/bamsen04/GaupeNES)](https://github.com/bamsen04/GaupeNES/releases/latest)

A NES emulator written in C++20. Based on my own Emulator BamsenNES, which was based on the tutorial 100th Coin made as a patreon post.

## Download

Builds are on the [releases page](https://github.com/bamsen04/GaupeNES/releases/latest):

- `GaupeNES-win-amd64.exe`
- `GaupeNES-linux-amd64`

The Linux build needs GTK 3 and ALSA or PulseAudio:

    sudo apt install libgtk-3-0 libasound2t64 libpulse0
    chmod +x GaupeNES-linux-amd64
    ./GaupeNES-linux-amd64

## Controls

Load a ROM with Ctrl+O, reset with Ctrl+R.

| NES    | Key       |
| ------ | --------- |
| D-pad  | W A S D   |
| A      | Space     |
| B      | Shift     |
| Start  | Enter     |
| Select | Backspace |

## Building

You need CMake 3.20 or newer and a C++20 compiler.

    git clone --recursive https://github.com/bamsen04/GaupeNES.git
    cd GaupeNES
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --target GaupeNES --parallel

The first build compiles wxWidgets, which takes a while. If you cloned without `--recursive`, run `git submodule update --init --recursive`.

On Debian or Ubuntu, install the dependencies first:

    sudo apt install build-essential cmake ninja-build libgtk-3-dev libasound2-dev libpulse-dev

## Releases

Every push builds for Windows and Linux on GitHub Actions. A push to `main` creates a new release with the version number increased, unless the source is unchanged since the last release.

## Credits

- [wxWidgets](https://www.wxwidgets.org/)
- [miniaudio](https://miniaud.io/)
- The [NESdev Wiki](https://www.nesdev.org/wiki/)
- 100th Coin [AccuracyCoin](https://github.com/100thCoin/AccuracyCoin)
