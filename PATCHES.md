# Changes from upstream

This is the Asciiverse packaging of Cataclysm: Bright Nights, by its
contributors (github.com/cataclysmbn/Cataclysm-BN, a fork of
CleverRaven's Cataclysm: Dark Days Ahead, after Whales' Cataclysm),
stable release v0.14.0 (2026-12-15), terminal (curses) edition. Licence:
CC BY-SA 3.0, the Magical Nights mod CC BY-SA 4.0, the Terminus font
under the SIL Open Font License (`LICENSE.txt`,
`LICENSE-OFL-Terminus-Font.txt`, copied from upstream's source at
v0.13.0 into `asciiverse/`, since upstream's macOS build ships none).

## Upstream's builds, not ours

Upstream publishes official curses builds with every release:
`cbn-linux-curses-x64` (a tarball) and `cbn-osx-curses-universal`
(a disk image, also published as `-x64` and `-arm`, the same file). The
Linux and macOS packages are made from those, unchanged, so the game is
exactly what upstream released; nothing is compiled for them here. For
Windows upstream builds only the tiles edition, so the Windows package is
built here from upstream's source (below).
Upstream's game already takes a folder for all of a player's files
(`--userdir`), which is all our state-folder rule needs, so building it
ourselves would have bought nothing but a long C++ build.

This repository therefore holds only the packaging. The `upstream`
remote (github.com/cataclysmbn/Cataclysm-BN) is set with `--no-tags`
and never fetched: its history is several gigabytes. The release
workflow downloads upstream's files and checks them against the sha256
sums pinned in it:

- `cbn-linux-curses-x64-v0.14.0.tar.gz`
  `b632913eebad267465aec51945f54fdf44cb6340b5e750f33e89c0fac4918cda`
- `cbn-osx-curses-universal-v0.14.0.dmg`
  `23bc7bdb7c993792bff158ad2669cd2dca511e2e2ab1d45eb7caea0afa41d5a5`

The Windows build clones upstream's tag and checks it is commit
`5bee3200b3d6c2bc4abf42a4238ed1eae61e09c4`.

To move to a later release: change `UPSTREAM`, `BASE`, `SOURCE_COMMIT`,
the file names and the sums in the workflow, and tag `v<release>-av.1`.

## Windows, built from source

On a GitHub Windows runner in MSYS2 UCRT64 (clang with GCC's C++ library, linked by lld, CMake, Ninja: gcc rejects upstream's code, and its Windows code outside MSVC needs GCC's library), the
curses edition (`CURSES=ON`, no tiles, no sound, no tests, all
translations), linked to MSYS2's ncurses, which draws in the Windows
console, and to SDL3 core, which the game links in every edition since
0.14. Upstream's documentation still describes an SDL2 build in MSYS2;
what is current is in the workflow. Left out of the build: the shader
compiler (`BUILD_SHADERCROSS=OFF`: the precompiled shaders are used, as
upstream allows; they are not in the source, so they are taken from
upstream's Linux curses build of the same release, checked by its sum) and the Mesa software
renderer download (`CATA_WINDOWS_LAVAPIPE=OFF`), both for the graphical
edition. The DLLs it loads from MSYS2 ship beside it.

Windows ARM64 (from v0.14.0-av.2): the same build on `windows-11-arm`
in MSYS2 CLANGARM64 (clang, LLVM's C++ library, lld), the same patch,
zipped as `cataclysm-bn-aarch64-pc-windows-msvc.zip`.
`asciiverse/windows-libcxx.patch` (Windows builds only, after the
terminal patch): upstream opens files on MinGW through GCC's
`__gnu_cxx::stdio_filebuf` over `_wfopen`, which LLVM's C++ library lacks;
built with libc++, the file wrappers in `fstream_utils.h` and
`cata_utility.cpp` open a wide `std::filesystem::path` instead, so UTF-8
paths still go through the wide API. The x64 build (GCC's library) is
unchanged by it. The same patch adds `#include <vector>` to
`game/flag_trait.h` and `catalua_hooks.h`, which use `std::vector` but
got it only through GCC's library.

Upstream's Windows curses edition is not a terminal game: on Windows its
code takes `wincurse.cpp`, which draws in a window of its own (GDI), in
place of ncurses. `asciiverse/windows-terminal.patch`, applied to the
source in the Windows build only, makes Windows take the ncurses path
as Linux does: every preprocessor test that reads "Windows and not
tiles" as "wincurse" asks for `CATA_WINCURSE` instead, which is never
defined (15 lines in nine files), and `ncurses_def.cpp` has no
`<langinfo.h>` on Windows: a stand-in `nl_langinfo()` there answers
"UTF-8", which the console's wide-character drawing is, so the start-up
UTF-8 check passes unchanged. A new `src/console_win.cpp` gives the IME
code (`ime.cpp`) the console's window from `GetConsoleWindow()`, since
the two files that define `getWindowHandle()` for their own windows
(wincurse and tiles) are not built.

## What we change in the package

- **A start script**, `cataclysm-bn` (`asciiverse/cataclysm-bn`), which
  av runs and which follows av's symbolic link to find the game. It
  starts the game with `--basepath` (the data beside it) and `--userdir
  $XDG_STATE_HOME/cataclysm-bn/` (else `~/.local/state/cataclysm-bn/`),
  so worlds, saves, options, key bindings, memorials, templates and logs
  all go to the state folder (on Windows, `%LOCALAPPDATA%\cataclysm-bn`,
  through the start program `cataclysm-bn.exe`, `asciiverse/launcher.c`,
  which also clears `TERM` for the game so ncurses draws through the
  Windows console); upstream's default is `~/.cataclysm-bn` on
  Linux and `~/Library/Application Support/Cataclysm-BN` on macOS. On
  macOS it sets `DYLD_LIBRARY_PATH` to the game's folder, as upstream's
  own app does, for libraries shipped there, and adds the
  system's `/usr/share/terminfo` to `TERMINFO_DIRS` (unless it is already
  set): the bundled ncurses looks for terminal descriptions only where it
  was built, so on a Mac without that folder it stopped with "cannot
  initialize terminal type". The game itself
  is renamed `cataclysm-bn-curses`.
- **Linux: debug information stripped** from the game (`strip`): upstream
  ships it with full debug information, 386 MB; stripped it is 96 MB and
  runs the same. On macOS upstream ships one universal game; each archive
  keeps the slice for its architecture (`lipo -thin`; every slice carries
  its own signature) and upstream's SDL3 frameworks beside it, which the
  game loads from its own folder.
- **Left out**: upstream's launchers (`cataclysm-launcher`, the app's
  `Cataclysm.sh`, which opens Terminal.app), `json_formatter` (a modding
  tool), the app bundle's icon and property list, and the optional
  Monster Girls Mutations mod (`data/mods/Monster_Girls`): its anime
  catgirl, cowgirl and bunnygirl mutation lines carry flirtatious
  innuendo, and the Asciiverse catalog has no sex content, so it is left
  out to be safe. It is off by default upstream and nothing depends on
  it.

## Packaging (new files)

- `asciiverse/cataclysm-bn`: the start script (above).
- `asciiverse/launcher.c`: the start program on Windows (above).
- `asciiverse/stage.sh`: gathers what ships into `stage/` from an
  unpacked upstream build: the start script, the game, `data/`, `lang/`,
  `lib/` (Linux), the macOS SDL3 frameworks, the licences, `VERSION.txt`,
  README.md and this file.
- `asciiverse/record-preview.py` and `asciiverse/cataclysm-bn.cast`: the
  catalog preview, after Cataclysm: DDA's recorder.
- `asciiverse/cataclysm-bn.toml`, `asciiverse/cataclysm-bn.md`: the
  catalog manifest and store page, as drafts for hub.
- `.github/workflows/asciiverse-release.yml`: on a `*-av.*` tag, downloads
  and checks upstream's builds, stages them, starts the game once to see
  it make its state folder (Linux, macOS arm64 and Windows), builds the
  Windows edition from source, and releases one
  archive per target with SHA256SUMS.

## Not shipped

- Linux on arm64: upstream builds no curses edition for it.
- System packages (.deb, .rpm and so on): upstream's Linux game links
  glibc 2.38, ncursesw 6 and SQLite 3 from the system, so they would not
  be the self-contained packages our other titles have.
