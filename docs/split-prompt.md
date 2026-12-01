# Next run: work out COMMON placement, then split files by topic

Start it with:

    /loop until <one hour from now>, follow docs/split-prompt.md

Self-pace the loop. Each tick:

1. Merge whatever helpers finished.
2. Verify.
3. Push.
4. Hand out the next piece of work.

Stop when the hour is up. Push only states that pass verification.

## Goal

The source should be laid out like a real C program, with code split along its
natural seams: one topic or subsystem per file. Most files should come in
under about 300 lines, and many can be shorter. Today, after the last run, the
biggest files are:

| File | Lines |
| --- | ---: |
| `src/game/menu_root.c` | 5,246 |
| `src/game/display.c` | 3,892 |
| `src/game/actor_runtime.c` | 3,556 |
| `src/game/effect_runtime.c` | 3,462 |
| `src/game/player_runtime.c` | 3,426 |
| `src/game/event_pose_interpolate.c` | 1,781 |
| `src/game/map_object_action_update.c` | 1,188 |

Run `wc -l src/*/*.c | sort -rn` for the rest.

Splitting is blocked by how the linker (PSYLINK) places uninitialized
globals. Most splits move other files' `.bss` data. **First work out the
placement rule well enough to predict it; then split.**

## Where things are

- **Repo and branch:** `/home/voicedrew/Desktop/Verdite-Project/kings-field-2-decomp`, branch
  `cleanup/us-port`, draft PR
  https://github.com/Voicedrew11/kings-field-2-decomp/pull/1. Push to it as
  you go. Keep the PR description current. Don't merge it.
- **Rules:** `AGENTS.md`, plus `docs/cleanup-prompt.md` (the overall guide;
  see "File structure like a regular C program").
- **Verify:** `/home/voicedrew/Desktop/Verdite-Project/kf2-cleanup-tools/verify.sh`, run from a
  checkout's root. It builds and checks:
  - 564/564 functions exact;
  - every data owner matching retail (`data-match: N/N`);
  - no COMMON bucket violations.

  Only PASS counts. It takes about a minute.
- **Worktrees:** `../kf2-wt-a`, `../kf2-wt-b`, `../kf2-wt-c` and `../kf2-wt-fmt`
  exist, with `disc/` symlinked. In a fresh worktree, run
  `nix develop -c kf init --retail-dir disc/us/exe` once.
- **Write your own tooling out of tree**, in
  `/home/voicedrew/Desktop/Verdite-Project/kf2-cleanup-tools/`.
- **Formatter:** run `scripts/format.sh` after editing C.

## How a unit is defined now

- Each `.c` file is one unit in `config/units.toml`. Units are listed in
  ascending address order per image, each with a `profile`; a new unit copies
  its parent's profile.
- Address claims live in `config/layout.tsv`, not in the C files. The columns
  are `source`, `anchor` and `claim`:
  - The anchor is the function or global the claim belongs to. It is
    `name#n` for the n-th top-level line naming it, or `<eof>`.
  - `scripts/kf/model.py` re-inserts the claims before their anchors when it
    reads a source.
  - When code moves to a new file, change the `source` column of its rows.
    Rows stay in address order per source.
- A unit owns one contiguous run of functions in address order. Cuts happen at
  function boundaries; functions can't be reordered across files.
- A unit has at most one `RODATA(va, size)` claim, for its jump tables and
  string literals. Divide the range by address between the pieces.
- `config/match_baseline.tsv` has a unit column (the 3rd). Update it for moved
  functions.

## What is known about COMMON

- With `-fcommon`, an uninitialized global becomes a COMMON request. PSYLINK
  allocates exported COMMON after all fixed `.bss`, walking 512 hash buckets in
  increasing order. The bucket is `(len(name) + sum(name bytes)) & 511`.
  - Source: `scripts/kf/common_order.py`, docstring.
  - The decoded routine is recorded in the KF1 project, in
    `docs/patterns/common-allocation-fidelity.md`.
- **Within one bucket, the most recently interned symbol comes first.**
  Interning probably happens when the linker first sees a symbol while reading
  objects in link order, whether as a definition or as a reference
  (`extern`). This is the lead to test: a new unit that only *references*
  globals can still change interning order. That would explain the failures
  below.
- Renames show the same effect. A `.bss` name that fits its bucket still moved
  data (26–28/30); see `docs/name-confidence.md`, "Review notes".
- **Tools to read:**
  - `kf common-order`: bucket check;
  - `scripts/kf/data_match.py`: emits `unresolved-common-placement`;
  - `scripts/kf/lnk.py` and `scripts/kf/linked_symbols.py`: link model;
  - `scripts/kf/allocation_notes.py`.

  Built objects are under `build/`. Use the flake's binutils to read their
  symbol tables in link order.

### Test cases

| Split | Result | Notes |
| --- | --- | --- |
| `display.c` → `display_pool_fade.c` (0x8003537c..0x80035cc8) | **passed** | commit fff4335 |
| `menu_root.c` → `menu_input_helpers.c` (0x80022d80..0x80022e90, the file's tail) | **passed** | commit 5f8a484 |
| `effect_runtime.c` at `effect_update_dispatch` (0x80043388..end) | **failed** | data-match 20/31, even though the new unit defined no `.bss`; patch at `kf2-cleanup-tools/kf2-effect_update_split.patch` (pre-`layout.tsv` layout) |
| `menu_root.c` card dialogs (0x8001b35c..) | **failed** | the moved functions used file-scope `static`s of `menu_root.c`; making them global turned them into COMMON (19/30) |

## Plan

### Phase 1: a predictor (main agent; about the first 20 minutes)

1. Write a tool that reads the built objects in link order (the
   `config/units.toml` order plus the SDK objects) and simulates PSYLINK's
   COMMON allocation:
   - symbol interning order;
   - buckets;
   - most-recent-first within a bucket.

   It should output each COMMON symbol's address.
2. Check it predicts the current build exactly, with data matching 30/30.
3. Check it predicts the failure when the `effect_runtime.c` split is
   re-applied. That split is the main test case.
4. From the predictor, write down the rule for a safe cut. For example: "a new
   unit may reference COMMON symbol X only if ...", or "which unit must define
   or first mention each `.bss` global".
5. Put the rule in `AGENTS.md`, next to the COMMON rule.

Allowed fixes must be ones a real C programmer would write:
- choosing which file defines a global;
- where a global is declared or first used;
- header and include order;
- `static` versus global for file-private state.

Not allowed:
- dummy references or symbols added only to steer the linker;
- section attributes;
- `volatile`;
- padding.

If a split can only be made to match with a trick, it isn't a split we keep.

### Phase 2: split by topic (helpers plus main agent)

- For each file over 300 lines, sketch its topics from what the functions do,
  then choose cuts with the predictor before building anything.
- Hand mechanical splits to helper subagents, one file each, each in its own
  worktree. Each brief must name:
  - this file and `AGENTS.md`;
  - `verify.sh`;
  - the cut points and the rule from Phase 1;
  - which headers it may change.
- Helpers commit only states that pass verification. Review each diff before
  merging, then verify the merged tree before pushing.
- Order of attack: `menu_root.c`, `display.c`, `actor_runtime.c`,
  `effect_runtime.c`, `player_runtime.c`, `event_pose_interpolate.c`, then
  the rest.
- **Splitting is where file-private `static`s matter.** A static used on both
  sides of a cut can't stay static. Prefer cuts that keep a static's users
  together. If none exists, follow the Phase 1 rule for where it should be
  defined.
- Name files after topics, in `snake_case` (`menu_card_dialogs.c`,
  `actor_targeting.c`). Never name a file after an address.
- Shared types and macros go to the module header, never duplicated.

## Report at the end

- **Files:** before and after `wc -l src/*/*.c`.
- **The COMMON rule:** what you found, and where it's written down.
- **Each cut:** whether it passed or failed, and why.
- **Header changes,** and anything a helper did differently from its brief.
- **Checks:** verify, `pytest tests`, `ruff check scripts tests` (compare with
  the branch's current state, since some tests already fail; see the PR
  description).
