# Shard 02 Audit Report — Core Headers, Boot/DB, Persistence, Tables, Constants, Player Views & String Hash

**JSONL Catalog:** [`02-core-db-save.jsonl`](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/shards/02-core-db-save.jsonl)  
**Scope:** 7 exclusive files (**23,160 LOC** observed on disk; brief estimate was 21,008 LOC) — read sequentially end-to-end with zero production file modifications.

---

## Executive Summary & Counts

| Metric | Value | Breakdown |
| :--- | :--- | :--- |
| **Total Findings** | **26** | `S2-001` – `S2-026` |
| **By Origin** | `NEW: 22`, `PREVIOUSLY-DEFERRED: 4`, `PARTIAL-FIX: 0`, `REGRESSED: 0` | Zero deferrals carried forward |
| **By Stub Class** | `UNWIRED-ORPHAN: 8`, `PARTIAL-MIGRATION: 3`, `EXPLICIT-STUB: 3`, `ENUM-SWITCH-GAP: 3`, `EMPTY-NOOP: 3`, `FEATURE-GATE: 2`, `PERSIST-GAP: 2`, `WORLD-DATA-STUB: 1`, `DOC-BUILD-DRIFT: 1` | `TEST-GAP: 0` (out of shard scope) |
| **By Impact** | `Critical: 1`, `High: 3`, `Medium: 11`, `Low: 11` | Critical: `S2-006` (`sector_types` vs `movement_loss[]`) |
| **By Recommended Action** | `Remove: 16`, `Implement: 9`, `Wire: 1`, `Restore: 0` | 100% actionable `fix_spec` coverage |
| **Design Confirmation Needed** | `12 / 26` (`needs_design_confirm: true`) | Concrete default specs supplied for all 12 |

---

## 1. Ledger Re-Audits (Zero Deferrals)

### `S2-001` — `AUD-102` Half-Removed Wilderness Flags & Map Architecture (`PARTIAL-MIGRATION`, `High`, `Remove`, `needs_design_confirm: true`)
- **Locations:** [src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L854), [src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L3121-L3125), [src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L3173), [src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L7075-L7084), [src/db.c](file:///d:/SWRIPMUD/src/db.c#L98), [src/db.c](file:///d:/SWRIPMUD/src/db.c#L819), [src/db.c](file:///d:/SWRIPMUD/src/db.c#L2044-L2060)
- **Findings:** `AUD-102` removed `GameContext::wilderness` and `room_index_data::wild_cache` pointers, yet `mud.h` retains `PULSE_WILD`, room flags `ROOM_WILDERNESS` (32) through `ROOM_WILD_TRANSITION` (35) (`ROOM_MAX = 36`), `EX_WILDERNESS` (`BV27`), and undefined `MAP_INDEX_DATA` / `get_map_index()` / `init_maps()`. In `db.c`, `first_map` is never populated, `/* init_maps ( ); */` is commented out at `db.c:819`, and `load_rooms()` still allocates `MAP_DATA` (`M <vnum> <x> <y> <entry>`) without an index builder. Scanning all active `area/*.are` files found **0** rooms using 64-bit `ROOM_WILD*` or `EX_WILDERNESS` bits.
- **Fix Spec:** Remove `PULSE_WILD`, `MAP_INDEX_DATA`, `first_map`, `get_map_index`, `init_maps`, and `db.c:819`. Replace bits `32..35` and `BV27` with explicit `_RESERVED` bit comments only if numeric area compatibility requires fixed bit indices, or retire them together with unused `'M'` map lines.

### `S2-002` — `AUD-303` Incomplete `GameContext` & Global Encapsulation (`PARTIAL-MIGRATION`, `High`, `Implement`, `needs_design_confirm: false`)
- **Locations:** [src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L952-L958), [src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L5305-L5328), [src/db.c](file:///d:/SWRIPMUD/src/db.c#L71-L145), [src/save.c](file:///d:/SWRIPMUD/src/save.c#L47), [src/tables.c](file:///d:/SWRIPMUD/src/tables.c#L42-L46), [src/hashstr.c](file:///d:/SWRIPMUD/src/hashstr.c#L46)
- **Findings:** `GameContext` holds only `system_data sysdata`. All primary runtime entity lists (`first_char`, `first_object`, `first_area`, etc.) and index hash tables (`mob_index_hash`, `obj_index_hash`, `room_index_hash`), `save.c` tracking globals (`quitting_char`, `loading_char`, `saving_char`), `tables.c` registries (`skill_table`, `herb_table`, `top_sn`, `top_herb` — while table save/load functions take `GameContext *game` and ignore it), and `hashstr.c` (`string_hash[STR_HASH_SIZE]`) remain process-wide globals.
- **Fix Spec:** Move world lists, index hashes, `save.c` I/O pointers, skill/herb registries, and string-hash pool into `GameContext`-owned members and wire `db.c`/`save.c`/`tables.c`/`hashstr.c` to operate on `game->...`.

### `S2-003` — `AUD-302` Dormant Spell Bindings in `tables.c` (`UNWIRED-ORPHAN`, `Medium`, `Remove`, `needs_design_confirm: true`)
- **Locations:** [src/tables.c](file:///d:/SWRIPMUD/src/tables.c#L62-L146), [src/tables.c](file:///d:/SWRIPMUD/src/tables.c#L754-L837)
- **Findings:** `spell_function` and `spell_name` remain symmetric (~78 bindings plus `spell_notfound` fallback), retaining dormant legacy SMAUG spells tracked under `AUD-302` (`magic.c`).
- **Fix Spec:** Prune unused `spell_*` entries from `spell_function` and `spell_name` alongside Shard 06 `magic.c` / `skills.dat` reconciliation, retaining only Force/herb/active entries.

### `S2-004` — `AUD-090` Dead `do_make` Wiring (`UNWIRED-ORPHAN`, `Low`, `Remove`, `needs_design_confirm: false`)
- **Locations:** [src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L5681), [src/tables.c](file:///d:/SWRIPMUD/src/tables.c#L414), [src/tables.c](file:///d:/SWRIPMUD/src/tables.c#L1131)
- **Findings:** `do_make` (inert stub in `clans.c`) remains declared in `mud.h:5681` and mapped bidirectionally in `tables.c:414,1131`.
- **Fix Spec:** Remove `do_make` declaration from `mud.h:5681`, both lookup branches in `tables.c`, any `commands.dat` row, and the stub function in `clans.c`.

---

## 2. Core Header & Flag / Enum Gaps (`src/mud.h`)

- **`S2-006` (`Critical`, `ENUM-SWITCH-GAP`, `Implement`):** [src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L3180-L3187) expanded `sector_types` to **23** entries (`SECT_INSIDE=0`..`SECT_LAVA=22`, `SECT_MAX=23`) by inserting 9 sectors (`SECT_SPACE`, `SECT_WORLDCITY`, `SECT_INDUSTRIAL`, `SECT_OCEAN`, `SECT_WASTELAND`, `SECT_FROZEN`, `SECT_SWAMP`, `SECT_JUNGLE`, `SECT_LAVA`) mid-enum, while [src/act_move.c](file:///d:/SWRIPMUD/src/act_move.c#L35-L38) still initializes only **14** integers in `movement_loss[SECT_MAX]` and [src/act_move.c](file:///d:/SWRIPMUD/src/act_move.c#L67-L105) (`sect_names` / `sect_names2`) omits all 9 new sectors. Indices `14..22` zero-fill and indices `2..13` read misaligned costs.
- **`S2-007` (`Medium`, `PARTIAL-MIGRATION`, `Implement`):** `FLAG SYSTEM STATUS` at [src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L298-L333) documents unconverted integer bitmasks (`area_data.flags`, `exit_data.exit_info`, `race_type.affected`, mob `xflags`/`attacks`/`defenses`) alongside `FLAG_SET`.
- **`S2-008` (`Low`, `ENUM-SWITCH-GAP`, `Remove`):** 9 legacy SMAUG connection states (`CON_GET_EMULATION`, `CON_TITLE`, `CON_WAIT_1..3`, `CON_ACCEPTED`, `CON_GET_PKILL`, `CON_READ_IMOTD`, `CON_GET_NEW_EMAIL`) at [src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L1042-L1049) have no active `nanny()` handlers.
- **`S2-009` (`Low`, `UNWIRED-ORPHAN`, `Remove`, `needs_design_confirm: true`):** Unused `ship_data` fields (`trackers`, `next_in_spaceobject`, `prev_in_spaceobject`, `destin`) at [src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L1889-L1901) and orphaned `struct tracker_data` at [src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L5179-L5191).
- **`S2-010` (`Low`, `FEATURE-GATE`, `Remove`, `needs_design_confirm: true`):** Unwired `EX_SWIM` (`BV04`), `EX_RES1..EX_RES4` ([src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L3150-L3161)), and excluded `WEAR_RESERVED = 24` ([src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L3201-L3206)).
- **`S2-011` (`Low`, `UNWIRED-ORPHAN`, `Remove`):** Dead entity fields `mob_index_data::mobthac0` (`/* Unused */`), `char_data::mobthac0`, `pc_data::special_skills[5]`, `pc_data::openedtourney`, and `obj_index_data::rent` ([src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L3411), [src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L3698-L3702), [src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L3784)).
- **`S2-012` (`Low`, `UNWIRED-ORPHAN`, `Remove`):** Stale/undefined `extern char * const attack_table[13]` ([src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L5214)), undefined `requip_char` ([src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L6807) vs `re_equip_char`), `#if 0 void reboot_check(char *arg)` ([src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L6850-L6852)), phantom `/* request.c */` / `/* newscore.c */` headers ([src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L6790), [src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L6875)), unused `CO`/`DE` macros ([src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L6140-L6141)), and duplicate declarations (`first_spaceobject`/`last_spaceobject`, `SHIP_DIR`, `oprog_random_trigger`).

---

## 3. Boot, Area Loaders & Persistence (`src/db.c`, `src/save.c`, `src/tables.c`)

- **`S2-013` (`Medium`, `PERSIST-GAP`, `Implement`):** `mob_index_data::perm_frc` ([src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L3444), editable in `build.c`) is never parsed in `load_mobiles()` ([src/db.c](file:///d:/SWRIPMUD/src/db.c#L1315-L1342)) or copied in `create_mobile()` ([src/db.c](file:///d:/SWRIPMUD/src/db.c#L2922-L2950)) or `make_mobile()` ([src/db.c](file:///d:/SWRIPMUD/src/db.c#L6836-L6896), which also omits `speaks`, `speaking`, `vip_flags`, `height`, `weight`). Similarly `obj_index_data::level` ([src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L3773)) is not parsed in `load_objects()` ([src/db.c](file:///d:/SWRIPMUD/src/db.c#L1544-L1587)), and `make_object()` ([src/db.c](file:///d:/SWRIPMUD/src/db.c#L6725-L6752)) clones only `value[0..3]` (omitting `value[4..5]`, `layers`, `level`).
- **`S2-014` (`Medium`, `EMPTY-NOOP`, `Remove`, `needs_design_confirm: true`):** `load_production`, `load_depletion`, and `load_supply` ([src/db.c](file:///d:/SWRIPMUD/src/db.c#L2440-L2557), dispatched at [src/db.c](file:///d:/SWRIPMUD/src/db.c#L7063-L7065)) are commented-out no-ops while [src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L3951-L3953) keeps `production[8]`/`depletion[8]`/`supply[8]` (0 area files use them).
- **`S2-015` (`Low`, `EMPTY-NOOP`, `Remove`):** `boot_db()` logs `"Initializing request pipe"` ([src/db.c](file:///d:/SWRIPMUD/src/db.c#L505)) without opening a pipe; `load_area_file()` repeats `else if ( !str_cmp( word, "RANGES" ) )` ([src/db.c](file:///d:/SWRIPMUD/src/db.c#L7062-L7066)); `tail_chain()` ([src/db.c](file:///d:/SWRIPMUD/src/db.c#L8051-L8054)) is an empty `return;` stub with 7 call sites.
- **`S2-016` (`Low`, `UNWIRED-ORPHAN`, `Wire`, `needs_design_confirm: true`):** `do_vnums` and `do_newzones` ([src/db.c](file:///d:/SWRIPMUD/src/db.c#L7354-L7420), [src/tables.c](file:///d:/SWRIPMUD/src/tables.c#L481), [src/tables.c](file:///d:/SWRIPMUD/src/tables.c#L727)) are missing from `system/commands.dat`.
- **`S2-017` (`Medium`, `PERSIST-GAP`, `Implement`):** `pc_data::whoCloak` ([src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L3707)), `obj_data::blaster_setting` ([src/mud.h](file:///d:/SWRIPMUD/src/mud.h#L3817)), and PC `char_data::height`/`weight` are unserialized in [src/save.c](file:///d:/SWRIPMUD/src/save.c#L727-L1179) (`fwrite_char`/`fwrite_obj`) and [src/save.c](file:///d:/SWRIPMUD/src/save.c#L1479-L2809) (`fread_char`/`fread_obj_versioned`).
- **`S2-018` (`Medium`, `EMPTY-NOOP`, `Remove`, `needs_design_confirm: true`):** `set_alarm()` ([src/save.c](file:///d:/SWRIPMUD/src/save.c#L2811-L2815)) is a commented-out POSIX watchdog; `call_to_stop()` ([src/save.c](file:///d:/SWRIPMUD/src/save.c#L594-L597), called at [src/db.c](file:///d:/SWRIPMUD/src/db.c#L3752)) is an empty debug trap; `fread_char()` writes 4 `fprintf(stderr, "DEBUG: flags read = %d\r\n", legacy)` lines ([src/save.c](file:///d:/SWRIPMUD/src/save.c#L1831-L2128)).
- **`S2-019` (`Low`, `UNWIRED-ORPHAN`, `Remove`):** Orphaned `write_char_mobile()` and `read_char_mobile()` ([src/save.c](file:///d:/SWRIPMUD/src/save.c#L3416-L3460)) have 0 callers and `read_char_mobile()` discards `fread_mobile()`'s return pointer.
- **`S2-020` (`Medium`, `ENUM-SWITCH-GAP`, `Implement`):** `skill_tname[]` exposes `{ SKILL_MAX, "Max" }` ([src/tables.c](file:///d:/SWRIPMUD/src/tables.c#L57)), and `save_skill_table` / `save_herb_table` / `save_socials` / `save_commands` ([src/tables.c](file:///d:/SWRIPMUD/src/tables.c#L1511-L1658)) overwrite `.dat` files non-atomically via direct `fopen(..., "w")`.

---

## 4. Static Data Tables & Player Views (`src/const.c`, `src/player.c`, `src/hashstr.c`)

- **`S2-021` (`Medium`, `EXPLICIT-STUB`, `Remove`, `needs_design_confirm: true`):** `lck_app[26]` (`/* Have to fix this up... */`, [src/const.c](file:///d:/SWRIPMUD/src/const.c#L551-L580)) and all-zero `frc_app[26]` ([src/const.c](file:///d:/SWRIPMUD/src/const.c#L582-L610)) have 0 callers.
- **`S2-022` (`Medium`, `WORLD-DATA-STUB`, `Remove`, `needs_design_confirm: true`):** `npc_race[]` retains `43 "Gand-NPC"`, `59 "Noghri-NPC"`, and 31 dummy `r60..r90` slots ([src/const.c](file:///d:/SWRIPMUD/src/const.c#L300-L348)).
- **`S2-023` (`Medium`, `DOC-BUILD-DRIFT`, `Implement`, `needs_design_confirm: true`):** `race_table` maps `Dug` and `Gran` to `LANG_HUTT`, `Selonian` to `LANG_COMMON`, and all 8 playable droids to `LANG_BINARY` (leaving `LANG_DROID` unused in `race_table`); `Firrerreo` comment claims `+1500 mana` vs `+1000` in data ([src/const.c](file:///d:/SWRIPMUD/src/const.c#L111-L161)).
- **`S2-024` (`Low`, `UNWIRED-ORPHAN`, `Remove`):** `obj_attack_table` repeats `"stab"` for both `WEAPON_VIBRO_BLADE` and `WEAPON_BLADE`; `attack_table[13]` is commented out; dead `AM..AA`/`SLOT`/`LI` macros remain ([src/const.c](file:///d:/SWRIPMUD/src/const.c#L27-L34), [src/const.c](file:///d:/SWRIPMUD/src/const.c#L664-L709)).
- **`S2-005` (`High`, `EXPLICIT-STUB`, `Implement`, `needs_design_confirm: true`):** `do_score` ([src/player.c](file:///d:/SWRIPMUD/src/player.c#L150)) and `do_oldscore` ([src/player.c](file:///d:/SWRIPMUD/src/player.c#L523)) print hardcoded `"Lck: ??  Frc: ??"`.
- **`S2-025` (`Low`, `EXPLICIT-STUB`, `Remove`):** `do_score("test")` debug branch ([src/player.c](file:///d:/SWRIPMUD/src/player.c#L105-L124)) and `do_prompt()` preset-prompts TODO comment ([src/player.c](file:///d:/SWRIPMUD/src/player.c#L1118-L1119)).
- **`S2-026` (`Medium`, `FEATURE-GATE`, `Implement`, `needs_design_confirm: true`):** `do_score` ([src/player.c](file:///d:/SWRIPMUD/src/player.c#L160)) and `do_level` ([src/player.c](file:///d:/SWRIPMUD/src/player.c#L699)) hide Force `Max`/`Next` for level `<= 1`; `do_score` lacks `quest_curr`/`quest_accum`, `PLR_AUTOGOLD`, `pdeaths`/`mdeaths`, and `POS_SHOVE`/`POS_DRAG` from `do_oldscore`; `do_score("lang")` duplicates lines `285-306` with dead `IS_NPC` branches.
- **`src/hashstr.c` Note:** Clean except `string_hash[STR_HASH_SIZE]` global encapsulation (`S2-002`, `AUD-303`) and commented `//const short BERR = 255;` at [src/hashstr.c](file:///d:/SWRIPMUD/src/hashstr.c#L44).

---

## 5. Verified Non-Stubs / False Positives Cleared

- `db.c:3081,3115` (`ITEM_BLOODSTAIN`, `ITEM_SHOVEL` in `create_object()`): intentional fallthrough `case` labels with grouped `break;`.
- `char_data::craft_session` (`mud.h:3641`), `pc_data::quest_number` (`mud.h:3689`), and `ship_data::firstroom`/`lastroom` (`mud.h:1973-1974`): actively wired in `craft.h`, `build.c`/`mud_prog.c`, and room-range accessors.
- `pc_data::subprompt` (`mud.h:3700`): intentional transient OLC-editor substate prompt, not meant for quit-save persistence.
- `const.c:289-290` (`"Protocol Droid"` / `"Protocal Droid"`): intentional backward-compatible alias mapping for `RACE_PROTOCAL_DROID`.
- NPC `mob_index_data` OLC fields (`numattacks`, `hitplus`, `damplus`, `defposition`, `height`, `weight`, `vip_flags`): persisted in `#MOBILES` by `db.c`/`build.c` (only PC `height`/`weight` and `mob_index_data::perm_frc` had gaps).

---

## Files Audited

- [x] [`src/mud.h`](file:///d:/SWRIPMUD/src/mud.h) — **7,201** lines (100% read end-to-end)
- [x] [`src/db.c`](file:///d:/SWRIPMUD/src/db.c) — **8,054** lines (100% read end-to-end)
- [x] [`src/save.c`](file:///d:/SWRIPMUD/src/save.c) — **3,460** lines (100% read end-to-end)
- [x] [`src/tables.c`](file:///d:/SWRIPMUD/src/tables.c) — **2,185** lines (100% read end-to-end)
- [x] [`src/player.c`](file:///d:/SWRIPMUD/src/player.c) — **1,191** lines (100% read end-to-end)
- [x] [`src/const.c`](file:///d:/SWRIPMUD/src/const.c) — **709** lines (100% read end-to-end)
- [x] [`src/hashstr.c`](file:///d:/SWRIPMUD/src/hashstr.c) — **360** lines (100% read end-to-end)
- **Total Audited:** **7 / 7 files**, **23,160 LOC**
