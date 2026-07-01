# theme-cleaner

A Hekate-launchable Nintendo Switch payload that removes a broken LayeredFS
**home-menu theme** so the console boots back to the stock home menu.

It deletes `sd:/atmosphere/contents/0100000000001000` (the qlaunch / home-menu
title). Game mods and sysmodules under other title IDs are left untouched.

## Controls

- **POWER** — confirm / proceed / reboot
- **VOL + / VOL −** — cancel (on the confirmation screen only)

Flow: it checks whether the theme folder exists. If not, it says "nothing to
clean." If it does, it shows the exact path and warns the delete is permanent —
POWER deletes it, VOL cancels. Either way you end on a "Press POWER to reboot"
screen.

## Building the payload

Requires **devkitPro** with **devkitARM** installed and `DEVKITARM` exported
(this payload runs on the Tegra X1 BPMP / ARM7TDMI — a plain host GCC or
devkitA64 will NOT work). See [BUILDING.md](BUILDING.md) for the full,
step-by-step setup (bdk submodule, `start.S`/`link.ld`, and the Makefile).

Short version, once the scaffold from BUILDING.md is in place:

```bash
git submodule update --init --recursive   # pulls bdk (CTCaer/hekate, pinned tag)
make
```

Output: `theme-cleaner.bin`.

> This project is derived from hekate/bdk and is therefore **GPLv2**.

## Installing

Copy `theme-cleaner.bin` to your SD card at `sd:/bootloader/payloads/`. It then
appears in Hekate under **Payloads**. Launch it there, or inject it directly
over RCM with your usual tool.

> After it finishes it performs a normal reboot. If Hekate is your boot payload,
> that returns you to Hekate. On a hand-injected RCM setup you'll return to RCM
> and can re-inject.

## Running the unit tests

The recursive-delete logic (`source/clean.c`) has host unit tests that need no
hardware and no cross-compiler — just any host C compiler:

```bash
mkdir -p build
gcc -std=c11 -Wall -Wextra -Itests -Itests/stub \
    tests/test_clean.c tests/mock_ff.c source/clean.c \
    -o build/test_clean && ./build/test_clean
```

Expected: every line prints `ok:` and the final line is `ALL PASS (0 failures)`.

On Windows with the WinLibs GCC installed via winget, call `gcc.exe` by its full
path (e.g. under `%LOCALAPPDATA%\Microsoft\WinGet\Packages\BrechtSanders.WinLibs...\mingw64\bin`)
if `gcc` is not yet on your PATH, and use `-o build/test_clean.exe`.

## Manual on-device test checklist

1. **Present-theme path:** with a theme installed at the target path, launch the
   payload → it shows the path → press **POWER** → "Success" → reboot → the stock
   home menu loads.
2. **Absent-theme path:** with no theme folder present, launch → "nothing to
   clean" → POWER reboots.
3. **Cancel path:** with a theme present, launch → press **VOL+** → "Cancelled,
   nothing was deleted" → confirm the folder is still on the SD card.

## Project layout

```
source/
  config.h    single source of truth: THEME_PATH, recursion depth guard
  clean.c/.h  recursive delete logic (unit-tested; no bdk/UI dependency)
  ui.c/.h     screens + button input (bdk gfx/btn)
  main.c      entry point + state machine: Init -> Scan -> Confirm -> Delete -> End
tests/
  stub/libs/fatfs/ff.h   mock FatFS header for host builds
  mock_ff.c/.h           in-memory filesystem + test helpers
  test_clean.c           unit tests for the delete logic
```
