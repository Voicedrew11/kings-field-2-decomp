Write and run an orchestration plan with three subagents, loosely following the
steps below. Reorder, merge, split or drop steps as you see fit; nothing here is
literal.

## Goal

King's Field II (US, `SLUS-00158`) is 100% matched on the `us-port` branch:
564 / 564 functions exact across `PSX.EXE`, `GAME.EXE`, `OPEN.EXE` and
`END.EXE`. Clean the codebase up so that it reads like a real, hand-written C
project with no decompilation cruft left.

Work on a new local branch `cleanup/us-port` cut from `us-port`. Don't push
without asking the user.

## The one hard rule

The matching build must keep succeeding. Inside `nix develop`, `kf build` plus
`kf check` must show 564 / 564 exact, and nothing may regress the
`config/match_baseline.tsv` bank. Every other policy in `CLAUDE.md`,
`AGENTS.md` and `docs/`, and every ratchet or floor under `config/cleanliness/`,
can be changed or dropped when it blocks the work. Our policies are a mess, so
do what you think is right, then update the docs and floors to match.

Known gaps are not regressions; don't spend time on them unless a step needs
them. GAME doesn't relink yet because of extern-only `.bss` and PSX-image
symbols, GAME data modules match 5 / 16, and tests still carry JP addresses.
See `docs/us-port.md`.

## Guidelines

- **About the game:** read `README.md`, `HANDOFF.md`, `docs/us-port.md` and
  `docs/kf2-toolchain-and-lineage.md`. The disc images live in the ignored
  `disc/`: `disc/us/exe/` for US and `disc/jp/` for JP comparison.
- **Renaming:** rename anything in the repo given enough evidence. That covers
  functions, globals, types, members, locals, files and units. The curated
  identities in `config/retail/function_identities.tsv` and
  `data_identities.tsv` drive symbol names, so a rename changes the TSV and the
  source together.
- **Sources that aren't truth:** KF1 counterparts and the `holyland` port
  (`../holyland`) are leads, not sources of truth. A KF1 name is a template, so
  check the KF2 body before using it.
- **No `__attribute__((aligned))` or section attributes,** unless there is
  evidence the original used them or nothing else matches (`.bss`/`.sbss`
  placement may force it).
- **Layout claims:** `ADDRESS`/`DATA`/`RODATA` claims now live in `config/layout.tsv` (see AGENTS.md); keep C sources free of addresses.
- **No `volatile`, `M2C_FIELD`, inline asm or padding added to steer codegen.**
  There are none today; keep it that way.
- **Tooling:** ignore most of the existing tooling that looks built for these
  tasks (`scripts/kf/readability.py`, `cleanliness.py`, `casts.py`, `enums.py`,
  `booleans.py`, the `kf clean` exporters and the like). A less capable model
  wrote them. Write your own one-off tooling out of tree, in
  `../kf2-cleanup-tools/`. The formatter script from the last step is the
  exception: it is a deliverable and lives in the repo.
- **Commits:** commit when a step finishes or after a large chunk of work. Or
  commit freely and squash into logical commits at the end. Don't spam commits.
  Never put a Claude session URL in a commit message.

- **No project prefix:** names don't need a `Kf`/`KF_`/`kf_` prefix; everything
  here is King's Field. Drop it from types, constants and macros. No Psy-Q SDK
  name collides with the stripped names; resolve the few clashes inside the repo
  (`Actor`, `DISPLAY_WIDTH`, `END`, `OPEN`) by renaming. Pure renames don't
  change code, but the structure tables under `config/retail/` name types too.
- **File structure like a regular C program:** code is split the way a person
  would organise it: one topic or subsystem per file (actor targeting, actor
  movement, effect spawning, menu items, card saves, ...), so most files land
  around a few hundred lines (~300) rather than thousands. There is no hard cap;
  the split should follow the code's natural seams. Each piece is its own unit in
  `config/units.toml` and owns a contiguous address run with its share of the
  `RODATA` range; shared types go to the module header.
  - Known blocker: adding a unit moves where PSYLINK places other units'
    uninitialized (COMMON) globals. Functions stay 564/564 but data-match drops
    to ~20/30 (`.bss unresolved-common-placement`). Before splitting at scale,
    work out PSYLINK's COMMON allocation order (`kf common-order`,
    `scripts/kf/data_match.py`) and which unit must define each `.bss` global so
    the retail order holds. Test cases: splitting `display.c` at the pool/menu-fade functions (0x8003537c..0x80035cc8) passed; splitting `effect_runtime.c` at `effect_update_dispatch` failed twice, even with the new unit defining no `.bss` at all, so it is not only about where `.bss` is defined (the original unit's COMMON requests, or object order, may matter).

## Subagents

Use three subagents. Give each one a lane, and give each its own git worktree so
they don't edit the same files at the same time. Merge their work back through
you, one lane at a time, and run `kf build` + `kf check` after each merge.

A subagent sees none of this conversation. Its brief must name:

- the docs it has to follow (this file, `CLAUDE.md`, `docs/us-port.md`);
- the match check it runs;
- the interface it may change, meaning the headers it owns.

Before merging, review each subagent's diff and anything it did differently
from its brief yourself. Report those deviations at the end.

Suggested lanes:

- **A, names and identities:** global, function and local names, the confidence
  log, and comments.
- **B, types and declarations:** structs, prototypes, externs, casts and union
  views.
- **C, layout and presentation:** data ownership, unit merges, unused code, the
  formatter, and keeping the docs and policies in sync.

B's header work and A's renames collide. Run them in phases, for example:

1. A does the global renames.
2. B does the structs.
3. A does the locals.

Or split them by unit. Don't run them blind in parallel.

## Steps (reorder or change freely)

Counts were taken on `us-port` at `517ca76`. Re-measure them; they are leads,
not targets.

### Names (lane A)

1. **Globals to `snake_case` without a `g_` prefix.** Today these are
   `g_resource_space` and `g_weapon_table`, plus anything else not already in
   snake_case. Update the naming rule in `CLAUDE.md`/`AGENTS.md`.
2. **Name confidence.** Confidence already lives apart from the names, in the
   `name_confidence`, `signature_confidence` and `confidence` columns of the
   identity TSVs. Its tiers are `supported`, `candidate` and `address-only`.
   - Re-review every `candidate` and `address-only` row (3 + 3 functions,
     22 + 31 data). Promote, rename or demote each one on evidence.
   - Make the tiers easy to find from `README.md`.
   - Log every later confidence change, with its evidence, in one discoverable
     file such as `docs/name-confidence.md`.
3. **Address-derived names.** Rename the 250 `DAT_` and 14 `func_` references,
   and names with an address suffix like `unused_qword_801c7fb4`. Dig deep for
   evidence:
   - Most are US-only code that was never identified, for example
     `func_8001883c`, the frame-timed state machine the CD wait loops call.
   - Clusters: `menu_root.c` (135), `player_runtime.c` (42), `open/audio.c` (38).
   - This also clears the failing board ratchet.
4. **Locals.** Rename every local in every function where evidence supports it.
   There are no m2c `var_`/`temp_` names left, but generic and placeholder names
   remain.
5. **Comments.** Remove useless ones, plus any reconstruction or matching
   history, and don't document the game code for now. Keep the brief comments
   that explain a match-forced shape.

### Types and declarations (lane B)

6. **Structs.** This is the large one. There are 219 `typedef struct`s, and 217
   type names carry a number or hex suffix or a per-function "view"
   (`KfMapObjectTailAction88CellCopyView`, `KfTargetCandidateWord0c`, …).
   - Merge views of the same object into one struct, defined once in the
     header that owns it. Use the call tree to decide which views are the same
     object.
   - Name types for what the data is, not for the function that uses them.
   - Rename members on evidence.
   - Replace the 44 `.value`/`.bytes`/`.halves` union scalar views with real
     members.
   - Model the objects `HANDOFF.md` lists as not yet modelled. Examples are the
     audio state at 0x80197630 and the blocks at 0x8016b600, 0x801749d0,
     0x8019b6a8, 0x801b2140 and 0x801c7540.
   - Treat unused locals that sit next to a struct access as likely missing
     members of that struct.
   - Some matches will break. Fix them when the struct really is shared.
7. **Fewer casts.** There are about 589 pointer casts. Most should disappear
   once the structs are right.
8. **Prototypes.** Give each function one declaration, in a logical header. Fix
   the callers rather than aliasing or copying a prototype to fit one call.
   Codegen may need fixing.
9. **Externs.** Move all 91 `extern` lines into the owning module's header, as
   the single source of truth. Keep an exception only where it is truly
   impossible otherwise.
10. **Second struct pass.** Remove the remaining raw offset arithmetic and byte
    views of known objects, as in `foo(base + 0x3400)`.

### Layout and presentation (lane C)

11. **Data ownership.** Make sure every `DATA()` global sits in the unit that
    owns it, not in a convenience unit.
    - Where it helps, make the GAME relink: define the extern-only
      `.bss`/PSX-image symbols in their real owners and fix the COMMON order
      (`kf common-order`).
    - Avoid section hints where possible; `.bss`/`.sbss` may need them.
    - If a block really was a data-only file in retail, keep it as a data-only
      file.
12. **Unit merges.** The 20 GAME units have work-in-progress names (for
    example `floor_item_find_free.c`, `matrix_rotation.c`,
    `collision_grid_sample.c`). Merge and rename them where there is evidence
    of the original file boundaries: KF1's file layout, shared statics,
    contiguity, and string or data ownership. Update `config/units.toml`.
13. **Control flow.** Rewrite the 209 retained gotos (`effect_update_dispatch`
    alone has 42), the 27 functions over 150 lines and the 13 deeply nested
    ones wherever the match allows. Give up on a site that won't match.
14. **Unused code.** Remove anything unused in `src/` and `include/kf/`, as
    long as everything still matches.
15. **Formatter.** Run a code pretty-printer over all our `.c`/`.h`/`.inc`
    files and make a script that does it.
    - Format aggressively and destructively. `clang-format` keeps much of the
      existing layout as if a human wrote it; uncrustify with a big config
      probably works better.
    - Commit the config and script, for example `scripts/format.sh`.
    - Leave vendored, SDK and `vendor/` code alone.
    - Rebuild afterwards: formatting must not change a single byte.

## Before declaring done

- `kf build` and `kf check`: 564 / 564 exact, with no bank regression.
- `ruff check scripts tests` and the repo tests, after fixing any you
  invalidated or deciding they're obsolete.
- `git diff --check`.
- Docs and policies match what the code now does.
- Report:
  - what changed;
  - what you gave up on, and why;
  - every subagent deviation;
  - before and after counts for each step above.
