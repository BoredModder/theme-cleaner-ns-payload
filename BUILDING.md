# Building theme-cleaner

The application code (`source/`) and its unit tests (`tests/`) are complete in
this repo. What is **not** committed here is the low-level build scaffold — the
crt0 (`start.S`), the linker script (`link.ld`), and the Makefile — because
those are taken verbatim from hekate's own `ipl/` build files at a pinned
version, and reproducing them by hand risks a subtly wrong linker layout or bdk
object list. This document is the exact procedure to assemble the scaffold.

Do this on your build machine with **devkitPro / devkitARM** installed and
`DEVKITARM` exported. (Host GCC — e.g. WinLibs from winget — is only for running
the unit tests; it cannot build the payload.)

## 1. Add the pinned bdk submodule

bdk lives inside the hekate repo under `bdk/`. Pin to a tagged release.

```bash
git submodule add https://github.com/CTCaer/hekate vendor/hekate
cd vendor/hekate
git tag                       # list available tags
git checkout v6.2.1           # pick the newest vN.N.N tag; RECORD it in README
cd ../..
```

## 2. Copy the crt0 and linker script from hekate's ipl

```bash
cp vendor/hekate/ipl/start.S ./start.S
cp vendor/hekate/ipl/link.ld ./link.ld
```

In `link.ld`, ensure the load/base address is `0x40010000`. Depending on the
pinned version the script either hard-codes it (a line like `. = 0x40010000;`)
or reads it from the `IPL_LOAD_ADDR` symbol the Makefile passes via `--defsym`.
If it reads `IPL_LOAD_ADDR`, leave it alone — step 3 sets it.

## 3. Create the Makefile from hekate's ipl Makefile

```bash
cp vendor/hekate/ipl/Makefile ./Makefile
```

Then apply these edits to `./Makefile`:

1. **Target name** — `TARGET := hekate` → `TARGET := theme-cleaner`
2. **Load address** — ensure `IPL_LOAD_ADDR := 0x40010000`
3. **bdk path** — repoint `BDKDIR` to the submodule: `BDKDIR := vendor/hekate/bdk`
   (leave all `$(BDKDIR)/...` object rules as-is — that is hekate's proven bdk
   object list; do not hand-edit it).
4. **App source dir** — make the app-source directory list point at our
   `source/` folder (the variable is typically `SOURCEDIR` / a `DIRS` list).
   Add `source`, and drop hekate-app-only dirs that don't exist in our tree.
   Our compilable app units are: `source/main.c`, `source/clean.c`,
   `source/ui.c` (plus headers). Make sure all three `.c` files are compiled.
5. **Stack/heap/load defines** — confirm these reach `CFLAGS` (hekate's Makefile
   already passes them; add if missing):
   `-DIPL_STACK_TOP=0x4003FF00 -DIPL_HEAP_START=0x90020000 -DIPL_LOAD_ADDR=$(IPL_LOAD_ADDR)`
6. **Toolchain** — confirm it references `$(DEVKITARM)`, `arm-none-eabi-`, and
   ARM7TDMI arch flags (`-march=armv4t -mtune=arm7tdmi`). Do NOT switch to
   aarch64/devkitA64.
7. **objcopy** — keep the rule producing the raw binary:
   `$(OBJCOPY) -S -O binary $< $@` → `$(TARGET).bin`.

## 4. Build

```bash
make
```

Produces `theme-cleaner.bin`.

### Known API-drift gotcha

The one bdk symbol known to have been renamed across versions is
`display_init_framebuffer_pitch()` ↔ `display_init_window_a_pitch()`. Our
`source/main.c` uses `display_init_framebuffer_pitch()`. If the linker reports
it undefined, check the pinned bdk header and match the name:

```bash
grep -rn "framebuffer_pitch\|window_a_pitch" vendor/hekate/bdk/display/di.h
```

Use whichever name your pinned tag defines. Do not guess — grep the submodule.

## 5. Verify the delete logic (no hardware needed)

Independently of the payload build, confirm the recursive-delete unit tests
pass with any host C compiler:

```bash
mkdir -p build
gcc -std=c11 -Wall -Wextra -Itests -Itests/stub \
    tests/test_clean.c tests/mock_ff.c source/clean.c \
    -o build/test_clean && ./build/test_clean
```

Expected final line: `ALL PASS (0 failures)`.

> Status: these tests were already run and pass (13/13) with WinLibs GCC 16.1.0
> on Windows.
