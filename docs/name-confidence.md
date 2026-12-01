# Name confidence

Every function and global name has a confidence tier in the curated identity
tables:

- functions: `name_confidence` column of `config/retail/function_identities.tsv`
- data: `confidence` column of `config/retail/data_identities.tsv`

| Tier | Meaning |
| --- | --- |
| `supported` | the name follows from the code: what it reads and writes, its callers, strings, KF1 counterparts checked against the KF2 body |
| `candidate` | a reasonable reading of the code that one more piece of evidence could overturn |
| `address-only` | no evidence yet; the name is still `DAT_xxxxxxxx` / `func_xxxxxxxx` or describes only the absence of uses |

KF1 names and the `holyland` port are leads, not proof: check the KF2 body.

Uninitialized globals are also bound by the linker's name hash; see the COMMON
rule in `CLAUDE.md` before renaming one.

## Log

Append one row per change: date, image, address, old name, new name, old tier,
new tier, evidence.

| Date | Image | Address | Old | New | Tier | Evidence |
| --- | --- | --- | --- | --- | --- | --- |
| 2026-12-01 | GAME | 0x8006e5a4 | DAT_8006e5a4 | cd_wait_frame | address-only → candidate | incremented once per call; `% 32` picks the moving VRAM tile |
| 2026-12-01 | GAME | 0x8006e5a8 | DAT_8006e5a8 | cd_wait_step | address-only → candidate | step index 5..26 driving the CD wait animation |
| 2026-12-01 | GAME | 0x8006e5ac | DAT_8006e5ac | cd_wait_tile_x | address-only → candidate | x of the moved 32x32 tile, advanced by 3 or 5 below 288 |
| 2026-12-01 | GAME | 0x8006e5b0 | DAT_8006e5b0 | cd_wait_tile_y | address-only → candidate | y of the moved tile, constant 0x158 |
| 2026-12-01 | GAME | 0x8001883c | func_8001883c | cd_wait_animate_loading_tiles | address-only → candidate | ClearImage/MoveImage of one tile per cd_wait_frame phase; called from CD wait loops |
| 2026-12-01 | GAME | 0x800196c8 | func_800196c8 | menu_collect_stocked_item_rows | address-only → candidate | copies rows with a nonzero mask whose secondary item code is not 50000 |
| 2026-12-01 | GAME | 0x8006e568..0x8006e59c | DAT_8006e568..DAT_8006e59c | pad_*_mask (14 words) | address-only → candidate | default pad bits (Psy-Q libetc) and the action each is tested for in player_runtime, menu_root, event_pose_interpolate; pad_square_mask and pad_start_mask are named by button because their actions are mixed |
| 2026-12-01 | OPEN | 0x8003e718 | DAT_8003e718 | sweep_fade_level | address-only → supported | RGB level of every sweep poly; ramps by 2 to 65 and back |
| 2026-12-01 | OPEN | 0x8003e71c | DAT_8003e71c | sweep_phase | address-only → supported | sweep row 0..13, then parks at 127 |
| 2026-12-01 | OPEN | 0x8003e720 | DAT_8003e720 | sweep_frame | address-only → candidate | per-call counter, returned in mode 0, compared with 88 to show the label |
| 2026-12-01 | OPEN | 0x80012638 | func_80012638 | opening_title_sweep | address-only → candidate | only caller passes KF_TITLE_RESET; mode 0 fades in and sweeps, 1 fades out, 2 resets |

## Review notes, not applied (2026-12-01)

Global renames tried in the lane A review and reverted. No name changed.

| Old | Tried | Result | Evidence |
| --- | --- | --- | --- |
| DAT_8003d23c, DAT_8003d23e, DAT_8003d24c, DAT_8003d24e (OPEN) | address form DAT_8003ddc8 etc. | blocked | DAT_8003ddc8 already names the OPEN datum at 0x8003e958; `config/us_port/address_map.tsv` records these as retarget aliases of 0x8003ddc8..0x8003ddda |
| DAT_8003a0e8, DAT_8003a0ea, DAT_8003a0f8, DAT_8003a0fa (END) | address form DAT_80038e10 etc. | not attempted | retarget aliases of 0x80038e10..0x80038e22; no code reads them, so an address-form name would still say nothing about meaning |
| DAT_80010260 (PSX) | none | left | 4-byte gap between overlay_path_table (0x80010254, 12 bytes) and overlay_index (0x80010268); no xrefs found in source |
| seq_data | seq_data_area | verify 28/30 | bucket check passes, but GAME `.bss` data-match diverges (resource_startup, player_runtime) |
| ss_sep_area | ss_seq_area | verify 28/30 | same as above |
| pl_ext_7540 | map_state | verify 28/30 | same as above |
| bank_head_buf | main_vab_head | verify 26/30 | GAME `.bss` diverges |
| rsc_hook_list | resource_callback_table | verify 26/30 | GAME `.bss` diverges |
| tmd_0_buffer | tmd_first_buffer | verify 27/30 | GAME `.bss` diverges |
| tmd_archive_28_buffer | tmd_slot28_workspace | verify 27/30 | GAME `.bss` diverges |

Lesson for the bss renames: a name can fit its linker bucket and still change
the `.bss` data-match. Check `kf check` data-match, not only `kf common-order`.
