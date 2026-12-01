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
