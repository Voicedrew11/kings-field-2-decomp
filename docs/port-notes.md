# Port technical notes

Addresses identify the original retail executables. Port corrections are not
matching claims and do not belong in `source` or `master`.

## Structure

| Path | Role |
| --- | --- |
| `src/{psx,open,game,end,lib}` | Original programs, as generated on `source` |
| `build.json` | Program membership and per-unit defines, shared with `source` |
| `cmake/program_unit.cpp.in` | Wrapper that compiles one original unit |
| `include/kf/psx/` | Port-owned declarations of the PlayStation library interface |
| `include/psx-sdk/` | The header names the original sources include |
| `src/runtime/` | Transitional implementation of that interface |
| `src/platform/` | Window, input, clock, entry point (from the King's Field port) |
| `src/renderer/` | GLES3/WebGL2 renderer (from the King's Field port) |
| `src/audio/` | Software SPU, sequencer and VAB/SEQ/ADPCM codecs (from the King's Field port) |

### One executable, four programs

CMake reads `build.json` and generates one wrapper per original unit. The
wrapper includes the library declarations at global scope, then the original
file inside `namespace kf_<program>`, under `#pragma clang section` names
`kf_<program>_data` / `kf_<program>_bss`. Program-local names such as
`display_initialize` (GAME, OPEN and END each have one) therefore stay distinct,
and the linker's `__start_`/`__stop_` symbols bound each program's globals.

`main` is renamed per program. PSX.EXE's original loop is the coordinator:
`Load` maps `cdrom:OPEN.EXE;1` and friends to a program, and `Exec` restores
that program's initialized data, clears its BSS and calls its `main`, which is
what loading the executable did. The request byte at `0x800102f0` is the
runtime-owned `kf_psx_overlay_request`.

### Library runtime

`src/runtime` implements the roughly 140 library calls the programs use, without Sony
headers or code. It is a bring-up seam, not the product: the King's Field port
replaced every library call with direct platform, renderer and audio calls, and
this port follows it subsystem by subsystem.

- **GPU**: ordering-table links hold runtime handles (24-bit indices into a
  registry), never truncated addresses. `DrawOTag` walks the table and converts
  polygon, rectangle and draw-mode packets to native faces in table order.
  The renderer's target is the whole 1024x512 frame buffer, so drawing
  environments, `LoadImage`/`StoreImage`/`MoveImage`/`ClearImage` and the
  display area share one coordinate space. Texture decoding reads a CPU mirror
  updated by image transfers; textures rendered into the frame buffer are not
  mirrored yet.
- **GTE**: library functions evaluated with the coprocessor's fixed-point
  stages (from the King's Field port): Q12 matrices, 16-bit saturation, the
  seeded reciprocal, depth cue and normal-color lighting. Transforms report
  the coprocessor FLAG bits: GAME sends every vertex whose flag is not exactly
  `0x1000` (only IR0 saturated) to the clipping path. `Clip3FTP`/`Clip4FTP`
  clip in camera space against the near plane and an `hw x vw` window at
  distance `h`; the library's exact clipping arithmetic is not reproduced.
  `catan` is a floating-point approximation.
- **CD-ROM**: sectors come from the user's BIN/CUE or ISO image; `CdSearchFile`
  walks ISO9660, so `.T` archives and movie streams use their real extents.
  Reads complete synchronously.
- **Events**: GAME's request queue runs from CD-ROM and root-counter events.
  Raising an event queues a delivery for each open, enabled match; deliveries
  run at vertical blank, when leaving a critical section and when an event is
  polled. Interrupt-mode handlers are called there; others are marked.
- **Memory card**: `bu00:NAME` is the file `NAME` in the card directory, with
  the retail block size. `format` keeps existing files.
- **Heap**: `InitHeap` gives each program a heap of its retail size
  (GAME `0x801f8000 - 0x801da018`, OPEN/END `0xf8000`).
- **Pads**: `PadRead` returns the documented digital-pad bits.
- **Sound**: `Ss*` calls drive the software SPU and sequencer from the King's
  Field port (`src/audio`). Bank, score and voice numbers follow the library,
  so `SsUtKeyOff` and `SpuGetAllKeysStatus` address the voice that
  `SsUtKeyOn` returned. Streamed bodies (`SsVabTransBodyPartly`) are collected
  until the bank is complete. Two format facts differ from King's Field data:
  King's Field II banks record a file size smaller than their sample table, so
  the table total sizes the body, and score tempo events (`FF 51`) carry three
  tempo bytes with no length byte.
- **Movies**: stream frames are assembled from the disc, but MDEC output is
  black.

## US release (SLUS-00158)

This branch is `us-source` (generated from `us-port`) with the port on top.
Build and run:

```sh
nix develop -c cmake --preset linux && nix develop -c cmake --build --preset linux
LD_LIBRARY_PATH=/usr/lib SDL_VIDEO_DRIVER=offscreen KF_PAD_SCRIPT=... KF_CAPTURE=DIR \
  build/linux/kings-field-2 --disc "disc/us/King's Field (USA).cue"
```

- `LD_LIBRARY_PATH=/usr/lib` is needed on this Fedora host: Nix's libglvnd
  loads the system's 32-bit Mesa EGL driver from there. Without it SDL reports
  "Could not find a valid EGL device". Other hosts need the same i686 driver.
- Both releases are accepted. The disc check takes SLPS-00069 or SLUS-00158,
  and card files may be `BISLPS` or `BASLUS` (the product code the program
  writes). The default save directory is now `SLUS00158` (was `SLPS00069`).
- OPEN plays `OP0`-`OP2.S` (MDEC is not implemented, so the frames are black)
  and loads `OPU.D`. The title screen comes after the movies.
- `SsSetSerialAttr` and `SsSetSerialVol` are recorded no-ops, and so is
  `StopCallback`. Their constants `SS_SERIAL_A` 0, `SS_MIX` 0 and `SS_SON` 1
  come from the retail call site in OPEN.EXE (`a0`=0, `a1`=0, `a2`=1 at
  0x80012320), not from a Psy-Q header, which this repository does not carry.

What boots (headless, US disc, `KF_PAD_SCRIPT` presses Cross every 90 ticks):

| Milestone | Evidence |
| --- | --- |
| Title | Capture frame 16 (640x240): the KING'S FIELD logo and START, 129,556 non-black pixels of 153,600 |
| GAME.EXE starts | Log: `kf2: running GAME.EXE`; the FDAT region callback warning |
| First map renders | Captures 200 and later (320x240): HP/MP panel, compass and terrain, about 59,650 non-black pixels per frame |

Region code modules: each FDAT module (`src/fdatNN`) is compiled inside GAME
(`namespace kf_game::fdatNN`, see `cmake/area_unit.cpp.in`) with its own data and
BSS sections. When GAME loads a region, `kf_psx_load_area_module` restores the
module's initialized data, clears its BSS and returns its dispatch table, as reading
FDAT.T entry `3r+2` over `rsc_hook_list` did. FDAT11's check of LIBSND's
`_svm_vab_pg` is answered from the runtime's open banks. The headless run reaches the
first map with FDAT02 active; the other modules are linked but not yet visited.

Missing: movie decoding, CD-DA (serial) audio, END (linked, not run), the
memory-card write path and saves.

## Portability edits to original sources

These are the only edits to generated files; keep them minimal and explicit.

| File | Edit |
| --- | --- |
| `include/kf/lib/overlay.h` | The mailbox bytes `0x800102f0`/`0x800102f8` are runtime variables (`kf_psx_overlay_request`, `kf_psx_overlay_mailbox_flag`); `KF_GAME_HEAP_BYTES` replaces the `BSS_END` heap bound |
| `src/game/main.cpp` | `InitHeap(NULL, KF_GAME_HEAP_BYTES)`; the runtime allocates the heap |
| `src/game/memory_arena.cpp` | `memory_malloc_checked` tests for a null block, not a retail RAM range |
| `src/game/resource_startup.cpp` | The weapon table copy stops at the table; retail writes 8 zero padding bytes into the map-cell array. Map actor data (FDAT 3r+1) uses the no-op callback table, because it holds retail code pointers |
| `src/game/map_object_pool.cpp` | `va_arg` reads promoted `int` before narrowing |
| `src/game/actor_runtime.cpp`, `src/game/effect_magic_impact.cpp` | Unknown position mode and unknown target return a defined value |
| `include/kf/game/cd.h` | `CdMemory.stream_work_buffer` has a 0x1808-byte tail for the shape-bank copy that reads past it on retail; the size check moves with it |
| `src/open/main.cpp` | `opening_title_sweep` takes `static_cast<s32>(TITLE_RESET)`: the C++ view declares `s32` and passes an `enum class` |
| `src/open/movie.cpp` | The missing-file path returns `exit_reason` (the C++ view's `s32` function had a bare `return;`) |
| `include/kf/game/{card,menu}.h` | `struct DIRENTRY` comes from the library header, not a forward declaration |

Not in the table: `src/{open,end}/main.cpp` still pass the retail heap base
`0x80100000` to `InitHeap`, which ignores it.

## Memory adjacency

Retail code sometimes reads or writes across the end of one object into the
next, which was harmless in the original memory layout. The sanitizer preset
(`cmake --preset sanitize`) finds these: each is either bounded at its source
with a note above, or recorded here. Known remaining reports in a short
US run (title, then the first map) under the sanitizer preset, both retail
edge cases:

- `map_cell_add_layer_occupancy` (`collision_query.cpp`) indexes row `-1` of
  the map-cell grid near the map edge (inside the same retail object).
- `map_object_update_actions` (`map_object_action_update.cpp`) reads map
  object `380 + 255` when its tail was not set up, which normally comes from a
  region callback.

## Region code modules

FDAT entry `3 * region + 2` is MIPS code linked to run at `0x8019e138` in
GAME's BSS, starting with a 32-entry callback table (for example region 0:
`0x8019e1c0`, ...). GAME calls through `resource_state.active_table` for map
object setup, events, actor behavior and magic. These modules are not part of
the four reconstructed executables. Until they are reconstructed as source,
the port installs `callback_default_table` (32 no-op callbacks), so
region-specific scripted behavior is missing. On the US release, FDAT entry
`3 * region + 1` (map actors) is also linked code and pointers into it, so the
map-actor transition uses the same table; the first attempt jumped into it and
faulted at `0x8019f1c8`.

## ILP32 requirement

`s32`/`u32` are `long`, library vectors use `long`, and about 600 static layout
checks include structures with pointers. The port therefore builds for i686
Linux (and wasm32, whose pointers are also 32-bit). Moving to LP64 requires
host representations at the resource and save boundaries first.

## WebAssembly

`emcmake cmake --preset wasm && cmake --build --preset wasm` compiles and links
the same sources for wasm32, which is ILP32 as well. The page has no disc
import yet, and the busy pad wait in `PadRead` and the program loader still
need browser yields (Asyncify, as in the King's Field port) before it can run.

## Diagnostics

`KF_CAPTURE`, `KF_PAD_SCRIPT`, `KF_TRACE` and `KF_WATCHDOG` are described in the
README. Fatal signals print the faulting address and the return address at the
stack top, which identifies jumps through retail code pointers. Other fatal
signals print their name (illegal instruction, arithmetic exception, bus error)
before the backtrace. Captures are 320x240 or 640x240 PPM frames; count
non-black pixels to tell a rendered frame from a black one.

Scripted US run used for the table above (`TICK:MASK` pairs, 60 Hz ticks,
Cross is `0x40`, Start is `0x800`):

    KF_PAD_SCRIPT="300:40,306:0,390:40,396:0,..." # Cross every 90 ticks to 6000

