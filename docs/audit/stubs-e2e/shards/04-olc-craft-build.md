# Shard 04 Audit Report — OLC Engine, Crafting System & Legacy World Building

**Auditor:** `shard-04-olc-craft`  
**Audit Scope:** Full sequential end-to-end inspection of 7 exclusively assigned files (28,349 total lines), cross-checked against Phase 0 scanners (`docs/audit/stubs-e2e/scanners/*.json`), [REMEDIATION_LEDGER.md](file:///d:/SWRIPMUD/docs/audit/REMEDIATION_LEDGER.md), [ACTIVE_WORLD_RESTORATION.md](file:///d:/SWRIPMUD/docs/audit/ACTIVE_WORLD_RESTORATION.md), and persistence/runtime wiring in [mud.h](file:///d:/SWRIPMUD/src/mud.h), [db.c](file:///d:/SWRIPMUD/src/db.c), [interp.c](file:///d:/SWRIPMUD/src/interp.c), [tables.c](file:///d:/SWRIPMUD/src/tables.c), [commands.dat](file:///d:/SWRIPMUD/system/commands.dat), [skills.dat](file:///d:/SWRIPMUD/system/skills.dat), and [help.are](file:///d:/SWRIPMUD/area/help.are).  
**Structured Companion:** [04-olc-craft-build.jsonl](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/shards/04-olc-craft-build.jsonl) (27 verified findings, `S4-001`–`S4-027`, zero deferrals).

---

## Executive Metrics

| Dimension | Breakdown | Total |
| :--- | :--- | ---: |
| **By Origin** | `NEW`: 26, `PREVIOUSLY-DEFERRED`: 1 (`AUD-021`/`AUD-127`), `PARTIAL-FIX`: 0, `REGRESSED`: 0 | **27** |
| **By Stub Class** | `PARTIAL-MIGRATION`: 12, `PERSIST-GAP`: 5, `EMPTY-NOOP`: 3, `WORLD-DATA-STUB`: 2, `DOC-BUILD-DRIFT`: 2, `ENUM-SWITCH-GAP`: 1, `UNWIRED-ORPHAN`: 1, `TEST-GAP`: 1 | **27** |
| **By Action** | `Implement`: 19, `Wire`: 5, `Remove`: 3, `Restore`: 0, `Defer`: **0** | **27** |
| **By Impact** | `High`: 5 (`S4-001`, `S4-002`, `S4-004`, `S4-018`, `S4-024`), `Medium`: 16, `Low`: 6 | **27** |
| **By Target Wave** | `Wave S1`: 6, `Wave S2`: 13, `Wave S3`: 7, `Wave S4`: 1 | **27** |
| **Design Confirm** | `needs_design_confirm: true`: 6 (`S4-001`, `S4-003`, `S4-005`, `S4-010`, `S4-019`, `S4-022`) | **6 / 27** |

---

## 1. OLC Entity Coverage Matrix (Primary Hotspot 1)

Schema-driven OLC2 ([olc.h](file:///d:/SWRIPMUD/src/olc.h), [olc.c](file:///d:/SWRIPMUD/src/olc.c), [olc2.c](file:///d:/SWRIPMUD/src/olc2.c)) currently implements **5 of 14** buildable/configurable MUD entity domains. The remaining **9** domains exist only via legacy ad-hoc commands (`build.c` or subsystem files) and have no OLC2 schema, clone/revert buffer, or `do_olc` subcommand.

| # | Entity Domain | OLC2 Support? | OLC2 Entry / Schema | Legacy Editor / Persistence | Gaps Identified |
| :-: | :--- | :---: | :--- | :--- | :--- |
| 1 | **Rooms** | Yes | `olc r[oom]` ([olc.c:1703](file:///d:/SWRIPMUD/src/olc.c#L1703)), `redit2` (`rwalk` alias), `get_room_schema()` ([olc2.c:302-357](file:///d:/SWRIPMUD/src/olc2.c#L302-L357)) | `do_rset`, `do_redit`, `fold_area_file` `#ROOMS` | `olc room <arg>` drops `rest` (`S4-014`); omits `home_generation` (`S4-008`); `room_olc_save` is a commented no-op (`S4-010`); dead help (`S4-011`); no concurrent lock (`S4-013`). |
| 2 | **Objects** | Yes | `olc o[bject]`, `oedit`, `get_object_schema()` ([olc2.c:359-426](file:///d:/SWRIPMUD/src/olc2.c#L359-L426)) | `do_oset`, `do_ocreate`, `fold_area_file` `#OBJECTS` | `level` edits `pObjIndex->level` but never saves (`S4-005`); omits `layers` (`S4-006`); 5 new `ITEM_*` types missing in `g_olc_item_value_info` (`S4-007`); empty prototype `object_olc_save` (`S4-010`); no lock (`S4-013`). |
| 3 | **Mobiles** | Yes | `olc m[obile]`, `medit`, `get_mobile_schema()` ([olc2.c:428-534](file:///d:/SWRIPMUD/src/olc2.c#L428-L534)) | `do_mset`, `do_mcreate`, `fold_area_file` `#MOBILES` | `perm_frc` never saved/loaded (`S4-002`); `force`/`move`/`carry_weight` lack proto storage (`S4-003`); `sav1..5` + RIS omitted from `'Z'` check (`S4-004`); EARLY stage hijacks `n`/`s`/`d` (`S4-012`); no lock (`S4-013`). |
| 4 | **Shops / Repairs** | Yes | `olc s[hop]`, `shopset`, `get_shop_schema()` ([olc2.c:536-573](file:///d:/SWRIPMUD/src/olc2.c#L536-L573)) | `do_makeshop`, `do_shopset` (`shops.c`), `fold_area_file` `#SHOPS` | EARLY stage hijacks `s`/`n`/`d` (`S4-012`); `olc_show_shop` omits 4 repair fields & unclosed `[` (`S4-015`); `strtoi` maps non-numeric keeper to 0, no lock (`S4-013`). |
| 5 | **Craft Recipes** | Yes | `olc c[raft]`, `cfedit`, `cfcreate`, `get_craft_schema()` ([olc2.c:575-735](file:///d:/SWRIPMUD/src/olc2.c#L575-L735)) | `craft_save_recipes()` (`system/craft_recipes.dat`) | `CRAFT_INLINE` `olc_show_typed` commented out (`S4-015`); `craft_flag_vector_from_string` rejects `+`/`-` (`S4-014`); EARLY stage hijacks `n`/`s`/`e`/`d` (`S4-012`); slot `item_vnum` hidden/unvalidated (`S4-016`). |
| 6 | **Areas** | **No** | — | `do_aset`, `do_astat`, `foldarea`/`savearea`/`installarea` ([build.c:7141-8572](file:///d:/SWRIPMUD/src/build.c#L7141-L8572)) | Missing OLC2 schema (`S4-001`); `fold_area_file` wipes `production`/`depletion`/`supply` (`S4-009`); `aset` usage & `planet` errors incomplete (`S4-025`). |
| 7 | **Resets** | **No** | — | `do_reset` (`reset.c`), `parse_reset` / `sprint_reset` (`build.c`) | Missing OLC2 list/entry schema (`S4-001`). |
| 8 | **MUDProgs** | **No** | — | `do_mpedit`, `do_opedit`, `do_rpedit` ([build.c:8929+](file:///d:/SWRIPMUD/src/build.c#L8929)) | Missing OLC2 editor & buffer schema (`S4-001`). |
| 9 | **Clans** | **No** | — | `do_setclan`, `do_makeclan` (`clans.c`) | Missing OLC2 schema (`S4-001`). |
| 10 | **Planets** | **No** | — | `do_setplanet`, `do_makeplanet` (`clans.c`) | Missing OLC2 schema (`S4-001`). |
| 11 | **Ships / Space** | **No** | — | `do_setship`, `do_makeship`, `do_makespaceobject`, `do_setspaceobject` (`space.c`/`space2.c`) | Missing OLC2 schema (`S4-001`). |
| 12 | **Skills / Spells** | **No** | — | `do_sset` (`skills.c`), `system/skills.dat` | Missing OLC2 schema (`S4-001`). |
| 13 | **Commands** | **No** | — | `do_cedit` (`tables.c`), `system/commands.dat` | Missing OLC2 schema (`S4-001`). |
| 14 | **Help Topics** | **No** | — | `do_hedit`, `do_hset` (`act_wiz.c`), `area/help.are` | Missing OLC2 schema (`S4-001`); missing help topics for `cfedit`/`cfcreate`/`olcset`/`olcshow` (`S4-026`). |

*(Note: `do_rdelete` remains at [build.c:9622-9679](file:///d:/SWRIPMUD/src/build.c#L9622-L9679); legacy `do_odelete`/`do_mdelete` were retired under `AUD-305`.)*

---

## 2. Schema-by-Schema & Persistence Diff (`olc2.c` ↔ `build.c` ↔ `db.c` / `fold_area_file`) (Primary Hotspot 2)

### 2.1 Resolution of `struct_field_persistence_matrix.json` `olc2_editable_not_persisted` (8 Flagged Fields)

Phase 0 flagged **8 fields** on `char_data` as `olc2_editable_not_persisted` because the automated AST scanner matched `medit`'s `CHAR_DATA` schema keys against player save serialization (`save.c`) rather than NPC prototype `MOB_INDEX_DATA` serialization (`build.c:fold_area_file` + `db.c:load_mobiles`):

| Flagged `char_data` Field | OLC2 Key ([olc2.c](file:///d:/SWRIPMUD/src/olc2.c)) | Synced to `MOB_INDEX_DATA`? | Persisted in `fold_area_file` / `load_mobiles`? | True Status |
| :--- | :--- | :--- | :--- | :--- |
| `numattacks` | `numattacks` (`L454`) | Yes (`L5877`) | **Yes** ([build.c:7263](file:///d:/SWRIPMUD/src/build.c#L7263), [db.c:1336](file:///d:/SWRIPMUD/src/db.c#L1336)) | False positive on `char_data` (persisted via `MOB_INDEX_DATA` `'Z'` line) |
| `hitplus` | `hitplus` (`L452`) | Yes (`L5871`) | **Yes** ([build.c:7233](file:///d:/SWRIPMUD/src/build.c#L7233), [db.c:1292](file:///d:/SWRIPMUD/src/db.c#L1292)) | False positive on `char_data` (persisted via `#MOBILES` dice line) |
| `damplus` | `damplus` (`L453`) | Yes (`L5874`) | **Yes** ([build.c:7236](file:///d:/SWRIPMUD/src/build.c#L7236), [db.c:1297](file:///d:/SWRIPMUD/src/db.c#L1297)) | False positive on `char_data` (persisted via `#MOBILES` dice line) |
| `defposition` | `defposition` (`L458`) | Yes (`L5883`) | **Yes** ([build.c:7239](file:///d:/SWRIPMUD/src/build.c#L7239), [db.c:1301](file:///d:/SWRIPMUD/src/db.c#L1301)) | False positive on `char_data` (persisted via `#MOBILES` pos line) |
| `height` | `height` (`L461`) | Yes (`L5886`) | **Yes** ([build.c:7259](file:///d:/SWRIPMUD/src/build.c#L7259), [db.c:1334](file:///d:/SWRIPMUD/src/db.c#L1334)) | False positive on `char_data` (persisted via `'Z'` line 2) |
| `weight` | `weight` (`L462`) | Yes (`L5889`) | **Yes** ([build.c:7260](file:///d:/SWRIPMUD/src/build.c#L7260), [db.c:1335](file:///d:/SWRIPMUD/src/db.c#L1335)) | False positive on `char_data` (persisted via `'Z'` line 2) |
| `vip_flags` | `vip` (`L479`) | Yes (`L5965`) | **Yes** ([build.c:7275](file:///d:/SWRIPMUD/src/build.c#L7275), [db.c:1395](file:///d:/SWRIPMUD/src/db.c#L1395)) | False positive on `char_data` (persisted via `'Z'` `vip_flags`) |
| `carry_weight` | `carry_weight` (`L483`) | **No** (not in `MOB_INDEX_DATA`) | **No** | **TRUE `PERSIST-GAP` (`S4-003`)** |

Manual full-schema audit also uncovered **4 additional genuine `PERSIST-GAP` bugs missed by the AST scanner**:
1. **`MOB_INDEX_DATA::perm_frc` (`S4-002`)**: Edited by `medit frc` (`olc2.c:471` -> `idx->perm_frc` at `5931`) and `mset frc` (`build.c:1965`), yet `fold_area_file` (`7243-7250`) and `load_mobiles` (`db.c:1317-1323`) serialize/load only 7 stats (`str..lck`), silently zeroing NPC Force affinity on save/reboot.
2. **`CHAR_DATA::max_mana` (`force`) & `max_move` (`move`) (`S4-003`)**: Exposed on `medit` (`olc2.c:480-481`), absent from `MOB_INDEX_DATA` (`mud.h:3389-3451`) and area files.
3. **`complexmob` (`'Z'`) omits saves & RIS (`S4-004`)**: `fold_area_file` (`build.c:7198-7209`) skips `saving_poison_death..saving_spell_staff` and `resistant`/`immune`/`susceptible` when deciding between `'S'` and `'Z'`; editing only saves/RIS on an otherwise default mob silently drops them on reload.
4. **`OBJ_INDEX_DATA::level` (`S4-005`)**: Edited by `oedit level` (`olc2.c:391` -> `dst->level` at `3651-3652`), never written by `fold_area_file` (`build.c:7300-7384`) and never read by `load_objects` (`db.c:1544-1586`).
5. **`AREA_DATA::production[8]`, `depletion[8]`, `supply[8]` (`S4-009`)**: Edited by `do_aset` (`build.c:8495-8541`) and loaded by `db.c:2440-2552, 7063-7065`, never written by `fold_area_file` (`7141-7567`).

### 2.2 Schema Diff Summary Across All 5 OLC2 Entities

| Entity | In `olc2.c` Only (Missing/Broken in `build.c`) | In `build.c` / `db.c` Only (Missing in `olc2.c`) | Shared Persistence / UI Drift |
| :--- | :--- | :--- | :--- |
| **Room** (`10` schema fields, `L328-353`) | Typed `flags`/`sector_type` bounds (unlike `do_rset sector`, `S4-024`) | `home_generation` (`build.c:7409`, `db.c:2037`) (`S4-008`) | `room_olc_save` commented no-op (`S4-010`); `olc_room_edit_help` early return (`S4-011`); `olc room` drops `rest` (`S4-014`); no lock (`S4-013`). |
| **Object** (`23` schema fields, `L369-408`) | `value4`, `value5`, `trigflags`, `wearloc`, `count`, `timer` (`do_oset` only handles `value0..3`, `S4-006`) | `layers` (`build.c:4019`), `rent` (unused in `mud.h:3784`), named shortcuts (`gemtype`/`spicetype`/`spell1..3`/`slevel`/`weapontype`) (`S4-006`) | `level` unpersisted (`S4-005`); `ITEM_RESOURCE..SALVAGE` absent in `g_olc_item_value_info` (`S4-007`); proto `object_olc_save` empty (`S4-010`); empty `object_olc_after_revert` (`S4-011`). |
| **Mobile** (`46` schema fields, `L425-533`) | Inline dice proxy (`hitnodice`..`damsizedice`), `affect`, `sav1..5`, `vip`, RIS bitsets | Instance-only `mset` stats (`thirst`/`full`/`drunk`/`mentalstate`, `hit`/`mana`/`move`, clan membership, PC fields) — appropriate for PCs/runtime | `perm_frc` unpersisted (`S4-002`); `force`/`move`/`carry_weight` lack proto storage (`S4-003`); `'Z'` check drops `sav`/`RIS` (`S4-004`); EARLY hijacks `n`/`s`/`d` (`S4-012`); duplicate revert msg (`S4-011`). |
| **Shop** (`11` active fields, `L551-571`; `keeper` commented `L549`) | All `#REPAIRS` split-repair settings (`splitrepair`, `repairtypes`, `repairopen`, `repairclose`); `shopset` replaces old `build.c` shop edits | `keeper` change (intentionally disabled `L549`), mob keyword lookup in `do_shopset` (`strtoi` only `L9467`) | `olc_show_shop` omits all 4 split-repair fields & misses `]` at `L6997` (`S4-015`); EARLY hijacks `s`/`n`/`d` (`S4-012`); `do_shopset` `strtoi` defaults invalid strings to vnum `0` (`S4-013`). |
| **Craft** (`17` schema fields, `L599-728`) | Full data-driven `CraftRecipe` editor (`cfedit`/`cfcreate`) — no legacy `build.c` equivalent | — | `CRAFT_INLINE` `olc_show_typed` commented out (`S4-015`); `craft_flag_vector_from_string` rejects `+`/`-` (`S4-014`); EARLY hijacks `n`/`s`/`e`/`d` (`S4-012`); slot `item_vnum` hidden/unvalidated (`S4-016`). |

---

## 3. Crafting System & Legacy `make*` Seam Audit (Primary Hotspot 3)

- **Recipe Inventory ([craft_recipes.dat](file:///d:/SWRIPMUD/system/craft_recipes.dat))**: 18 active recipes (`armor`, `bowcaster`, `vibroblade`, `forcepike`, `blaster`, `lightsaber`, `spice`, `grenade`, `landmine`, `light`, `jewelry`, `comlink`, `shield`, `container`, `medpac`, `chair`, `couch`, `disguise`).
  - **Batch D World Stubs (`AUD-021`, `S4-022`)**: `chair` (`L500`) and `couch` (`L524`) both emit generic `limbo.are` `#61` (`a piece of furniture`); `forcepike` (`L98`) and `disguise` (`L552`) emit academy prototype VNUMs `#10432`/`#10433` (`newacad.are:793, 801`). *(Note: `couch`'s `SlotVnum 26008`/`26009` resolve in active `area/monument.plaza` `L375-390`.)*
  - **Missing Help Topics (`S4-022`)**: `9/18` recipes lack `help.are` entries (`vibroblade`, `forcepike`, `grenade`, `landmine`, `light`, `jewelry`, `comlink`, `chair`, `couch`).
  - **Missing Wear Exclusions (`S4-019`)**: `armor` (`L1-22`) has zero `BlockedWearFlag` exclusions; `jewelry`/`container`/`comlink` omit `BlockedWearFlag 0` (`take`); `container` (`L456-466`) omits `BlockedWearFlag 21` (`disguise`).
- **`src/craft.h` & `src/craft.c` Code Gaps**:
  - Unused `enum class CraftAffectTarget` ([craft.h:38-42](file:///d:/SWRIPMUD/src/craft.h#L38-L42)) (`S4-017`).
  - Pfile tilde-injection risk: `craft_cmd_name` ([craft.c:2671](file:///d:/SWRIPMUD/src/craft.c#L2671)) and `craft_cmd_set` (`2720`) omit `smash_tilde()` (`S4-018`).
  - Build state & roll bugs: `do_craft_build` (`3088`) checks literal `1` (`SUB_PAUSE`) instead of symbolic substate and does not restore `SUB_CRAFT_MENU` (`19` in `mud.h:1060`); `craft_cleanup_session_after_build` (`2976-3016`) leaves `custom_name`/`extra_arg` populated; `craft_begin_build` (`3258`) uses `number_percent() >= chance` (1% failure at skill 100); `craft_interpret_during_build` (`3279-3332`) leaks `use`/`base`/`name`/`set`/`list`/`help` into `interp.c:442-450` timer abort (`S4-020`).
  - UX/Loader blind spots (`S4-021`): `craft_show_session` (`2171-2200`) hides slot `item_type`/`item_vnum` requirements & selected item names; `craft_show_recipe_list` (`2256-2272`) shows `display_name` while `craft_find_recipe` (`2245-2254`) matches only `name`; `craft_load_recipes` (`697-786`) silently resets invalid `Gsn` to `-1` (unrestricted!) and ignores bad enums/booleans; `build_craft_recipes()` (`1931-2067`) hardcoded fallback covers only `2/18` recipes (`armor`, `bowcaster`).
- **Legacy `make*` Seam Audit**: Zero retired `do_make*` crafting command implementations remain in [build.c](file:///d:/SWRIPMUD/src/build.c), [craft.c](file:///d:/SWRIPMUD/src/craft.c), [olc2.c](file:///d:/SWRIPMUD/src/olc2.c), or [commands.dat](file:///d:/SWRIPMUD/system/commands.dat) (`command_skill_wiring`: `do_make_retired_craft_count: 0`, `registered_retired_craft_count: 0`). The `9` remaining `do_make*` functions in `tables.c` are builder/admin utilities (`do_makeboard`, `do_makeclan`, `do_makeship`, `do_maketemplateship`, `do_makeshop`, `do_makespaceobject`, `do_makewizlist`, `do_makeplanet`, plus `clans.c`'s unregistered `do_make` tracked separately in `AUD-090` / Shard 07; inert `skills.dat` progression rows tracked under `AUD-127` / Shard 06).

---

## 4. Complete Findings Catalog (`S4-001` – `S4-027`)

### `S4-001` — OLC2 entity coverage covers only 5 of 14 buildable entity types (`PARTIAL-MIGRATION`, High, `Wave S4`, L, `needs_design_confirm: true`)
- **Anchors**: [olc.c:1671](file:///d:/SWRIPMUD/src/olc.c#L1671) (`olc_dispatch_entry_command`), [olc2.c:9001](file:///d:/SWRIPMUD/src/olc2.c#L9001) (`do_cfedit`), [build.c:8240](file:///d:/SWRIPMUD/src/build.c#L8240) (`do_aset`)
- **Evidence**: Only `room`, `object`, `mobile`, `shop`, and `craft` have OLC2 schemas/adapters; Areas, Resets, MUDProgs, Clans, Planets, Ships, Skills, Commands, and Help remain legacy-only (Section 1).
- **Fix Spec**: Add `OlcField` schemas + `OlcOps` adapters in [olc2.c](file:///d:/SWRIPMUD/src/olc2.c) starting with `AREA_DATA` (`olc area`) and `RESET_DATA` (`olc reset`), then MUDProgs, Clans, Planets, Ships, Skills, Commands, and Help, registering entry subcommands in [olc_dispatch_entry_command](file:///d:/SWRIPMUD/src/olc.c#L1671).

### `S4-002` — `pMobIndex->perm_frc` editable in `medit`/`mset` but never saved or loaded (`PERSIST-GAP`, High, `Wave S1`, S, `needs_design_confirm: false`)
- **Anchors**: [olc2.c:471](file:///d:/SWRIPMUD/src/olc2.c#L471) (`get_mobile_schema`), [build.c:7243](file:///d:/SWRIPMUD/src/build.c#L7243) (`fold_area_file`), [db.c:1317](file:///d:/SWRIPMUD/src/db.c#L1317) (`load_mobiles`)
- **Evidence**: `medit frc` (`olc2.c:5929-5931`) and `mset frc` (`build.c:1965`) write `idx->perm_frc`, but `#MOBILES` `'Z'` writes/reads only 7 stats (`str..lck`).
- **Fix Spec**: Serialize `pMobIndex->perm_frc` (8th int or optional `'Z'` extension tag defaulting to 0) in [fold_area_file](file:///d:/SWRIPMUD/src/build.c#L7243-L7250) and read it back in [load_mobiles](file:///d:/SWRIPMUD/src/db.c#L1317-L1323).

### `S4-003` — `medit` exposes non-prototype `CHAR_DATA` fields (`force`/`max_mana`, `move`/`max_move`, `carry_weight`) (`PERSIST-GAP`, Medium, `Wave S2`, M, `needs_design_confirm: true`)
- **Anchors**: [olc2.c:480](file:///d:/SWRIPMUD/src/olc2.c#L480) (`get_mobile_schema`), [mud.h:3389](file:///d:/SWRIPMUD/src/mud.h#L3389) (`mob_index_data`), [build.c:7194](file:///d:/SWRIPMUD/src/build.c#L7194) (`fold_area_file`)
- **Evidence**: `force`, `move`, and `carry_weight` (`olc2.c:480-483`) mutate `CHAR_DATA` clones only; `MOB_INDEX_DATA` lacks these fields, so prototype edits vanish on reload.
- **Fix Spec**: Gate `force`/`move`/`carry_weight` in `get_mobile_schema()` to instance mode only (and recompute `carry_weight` from carried items), or extend `MOB_INDEX_DATA` + `#MOBILES` `'Z'` persistence if fixed NPC Force/Move overrides are desired.

### `S4-004` — `fold_area_file` omits `saving_*` and `resistant`/`immune`/`susceptible` from `'Z'` `complexmob` check (`PERSIST-GAP`, High, `Wave S1`, S, `needs_design_confirm: false`)
- **Anchors**: [build.c:7198](file:///d:/SWRIPMUD/src/build.c#L7198) (`fold_area_file`), [db.c:1315](file:///d:/SWRIPMUD/src/db.c#L1315) (`load_mobiles`)
- **Evidence**: `complexmob` (`build.c:7198-7209`) never checks `saving_*` or `resistant`/`immune`/`susceptible`; mobs matching default stats fold as `'S'` and lose saves + RIS bitsets.
- **Fix Spec**: Add all 5 `saving_*` checks and `resistant.any() || immune.any() || susceptible.any()` (plus `perm_frc != 0`) to `complexmob` at [build.c:7198-7209](file:///d:/SWRIPMUD/src/build.c#L7198-L7209).

### `S4-005` — `oedit` edits `pObjIndex->level` which `fold_area_file` and `load_objects` never persist (`PERSIST-GAP`, Medium, `Wave S2`, S, `needs_design_confirm: true`)
- **Anchors**: [olc2.c:391](file:///d:/SWRIPMUD/src/olc2.c#L391) (`get_object_schema`), [build.c:7300](file:///d:/SWRIPMUD/src/build.c#L7300) (`fold_area_file`), [db.c:1544](file:///d:/SWRIPMUD/src/db.c#L1544) (`load_objects`)
- **Evidence**: `olc_object_apply_prototype_changes` (`olc2.c:3651-3652`) sets `dst->level = edited->level` on `OBJ_INDEX_DATA`, yet `#OBJECTS` neither writes nor loads `level`.
- **Fix Spec**: Write an optional `'L <level>'` record in [fold_area_file](file:///d:/SWRIPMUD/src/build.c#L7360) and read it in [load_objects](file:///d:/SWRIPMUD/src/db.c#L1623), or restrict `oedit level` to instance-only if prototype levels are reset-driven.

### `S4-006` — `oedit` omits `layers` (`rent`), while `do_oset` omits `value4`/`value5` (`PARTIAL-MIGRATION`, Medium, `Wave S2`, S, `needs_design_confirm: false`)
- **Anchors**: [olc2.c:359](file:///d:/SWRIPMUD/src/olc2.c#L359) (`get_object_schema`), [build.c:4019](file:///d:/SWRIPMUD/src/build.c#L4019) (`do_oset`)
- **Evidence**: `do_oset` edits `layers` (`4019-4034`), `rent` (`4008`), and shortcuts (`gemtype`/`spicetype`/`spell1..3`/`slevel`/`weapontype` `4460-4572`), while `oedit` omits `layers`; conversely `do_oset` rejects `value4`/`value5` (`3566`).
- **Fix Spec**: Add `layers` to [get_object_schema](file:///d:/SWRIPMUD/src/olc2.c#L359-L420) + `olc_object_apply_prototype_changes`; remove unused `rent` from `do_oset` (or document unused); add `value4`/`value5` and missing spice help (`lumni`/`lycin`) in `do_oset`.

### `S4-007` — 5 item types (`ITEM_RESOURCE`–`ITEM_SALVAGE`) missing from `g_olc_item_value_info` (`ENUM-SWITCH-GAP`, Medium, `Wave S2`, S, `needs_design_confirm: false`)
- **Anchors**: [olc2.c:840](file:///d:/SWRIPMUD/src/olc2.c#L840) (`g_olc_item_value_info`), [mud.h:2697](file:///d:/SWRIPMUD/src/mud.h#L2697) (`item_types`), [build.c:331](file:///d:/SWRIPMUD/src/build.c#L331) (`o_types`)
- **Evidence**: `mud.h` defines 103 `item_types`; `g_olc_item_value_info` defines 98 before its `{-1}` sentinel (`olc2.c:843`), leaving `ITEM_RESOURCE`, `ITEM_MATERIAL`, `ITEM_COMPOUND`, `ITEM_SPECIMEN`, and `ITEM_SALVAGE` returning `nullptr` from `find_olc_item_value_info()`.
- **Fix Spec**: Add entries for all 5 resource/salvage item types before line `843` in [olc2.c](file:///d:/SWRIPMUD/src/olc2.c#L843) with their exact `value[0..5]` labels.

### `S4-008` — `get_room_schema()` and `do_redit` omit `room_index_data::home_generation` (`PARTIAL-MIGRATION`, Low, `Wave S2`, S, `needs_design_confirm: false`)
- **Anchors**: [olc2.c:328](file:///d:/SWRIPMUD/src/olc2.c#L328), [build.c:7409](file:///d:/SWRIPMUD/src/build.c#L7409), [db.c:2037](file:///d:/SWRIPMUD/src/db.c#L2037)
- **Evidence**: Persisted via `G %d` in `#ROOMS`, never exposed in `redit2` or `redit`.
- **Fix Spec**: Expose `homegen` (`&ROOM_INDEX_DATA::home_generation`) in `get_room_schema()`, `olc_room_clone`, `olc_room_apply_changes`, and `olc_show_room` in [olc2.c](file:///d:/SWRIPMUD/src/olc2.c#L328-L357).

### `S4-009` — Area cargo arrays `production[8]`, `depletion[8]`, `supply[8]` wiped by `fold_area_file` (`PERSIST-GAP`, Medium, `Wave S1`, S, `needs_design_confirm: false`)
- **Anchors**: [build.c:7190](file:///d:/SWRIPMUD/src/build.c#L7190) (`fold_area_file`), [db.c:2440](file:///d:/SWRIPMUD/src/db.c#L2440) (`load_production`/`depletion`/`supply`)
- **Evidence**: `db.c:2440-2552, 7063-7065` loads `#PRODUCTION`/`#DEPLETION`/`#SUPPLY` and `do_aset` (`build.c:8495-8541`) edits them, but `fold_area_file` never writes them.
- **Fix Spec**: Write non-zero `#PRODUCTION`, `#DEPLETION`, and `#SUPPLY` sections in [fold_area_file](file:///d:/SWRIPMUD/src/build.c#L7190) matching `db.c` loaders.

### `S4-010` — `room_olc_save` and prototype `object_olc_save` do nothing while `olc_stop` prints `"Changes saved."` (`EMPTY-NOOP`, Medium, `Wave S2`, S, `needs_design_confirm: true`)
- **Anchors**: [olc2.c:884](file:///d:/SWRIPMUD/src/olc2.c#L884) (`room_olc_save`), [olc.c:1525](file:///d:/SWRIPMUD/src/olc.c#L1525) (`olc_stop`)
- **Evidence**: `room_olc_save` (`olc2.c:884-886`) has `fold_area` commented out and `object_olc_save` (`3192-3194`) is empty for prototypes, yet `olc_stop` prints `"Changes saved.\n"`.
- **Fix Spec**: Uniformly emit a `"Changes committed to memory; run 'foldarea'/'savearea' to write to disk."` warning on room/object/mob/shop prototype saves (or auto-save via `fold_area_file` under a config toggle).

### `S4-011` — Dead help block in `olc_room_edit_help`, empty `object_olc_after_revert`, and duplicate mob revert message (`EMPTY-NOOP`, Low, `Wave S2`, S, `needs_design_confirm: false`)
- **Anchors**: [olc2.c:2669](file:///d:/SWRIPMUD/src/olc2.c#L2669), [olc2.c:3223](file:///d:/SWRIPMUD/src/olc2.c#L3223)
- **Evidence**: Unconditional `return;` at `2669` leaves lines `2670-2693` unreachable; `object_olc_after_revert` has 0 statements; `mobile_olc_after_revert` (`4569-4573`) repeats `olc_mobile_edit_revert` (`6046`).
- **Fix Spec**: Delete the unreachable block or remove the stray `return;` in `olc_room_edit_help`, remove empty `object_olc_after_revert`, and deduplicate mob revert output.

### `S4-012` — `medit`, `shopset`, and `cfedit` lack direction-alias pass-through at `OlcInterpretStage::EARLY` (`PARTIAL-MIGRATION`, Medium, `Wave S1`, S, `needs_design_confirm: false`)
- **Anchors**: [olc2.c:6071](file:///d:/SWRIPMUD/src/olc2.c#L6071), [interp.c:465](file:///d:/SWRIPMUD/src/interp.c#L465)
- **Evidence**: `olc_mobile_edit_interpret` (`6071`), `olc_shop_edit_interpret` (`6746`), and `olc_craft_edit_interpret` (`7280`) omit `olc_is_direction_alias(command)`, causing `n`/`s`/`e`/`d` movement to hit field prefixes. Also duplicate `"revert"` at `7330` and missing `\n` at `6067`, `6872`.
- **Fix Spec**: Guard `if (olc_is_direction_alias(command)) return false;` in all three interpreters, remove duplicate `7330`, and add trailing `\n` at `6067`/`6872`.

### `S4-013` — Missing concurrent editor lock on `redit2`/`oedit`/`medit`/`shopset`, plus `strtoi` vnum-0 fallback (`PARTIAL-MIGRATION`, Medium, `Wave S2`, S, `needs_design_confirm: false`)
- **Anchors**: [olc2.c:9216](file:///d:/SWRIPMUD/src/olc2.c#L9216), [olc2.c:9467](file:///d:/SWRIPMUD/src/olc2.c#L9467)
- **Evidence**: Only `do_cfedit` checks `first_descriptor` for concurrent editors; `do_shopset` passes non-numeric `arg1` through `strtoi` -> keeper `0` and carries dead `arg2` locals (`9325`, `9350`, `9427`, `9454`).
- **Fix Spec**: Extract shared `olc_find_concurrent_editor` across all 5 entry commands, enforce `is_number(arg1)` (or support mob keyword lookup) in `do_shopset`, and remove unused `arg2`.

### `S4-014` — `olc room` drops `rest`, `bitset_apply_from_string` ignores bad flags silently, `craft_flag_vector_from_string` rejects `+`/`-` (`PARTIAL-MIGRATION`, Medium, `Wave S2`, S, `needs_design_confirm: false`)
- **Anchors**: [olc.c:1703](file:///d:/SWRIPMUD/src/olc.c#L1703), [olc2.c:268](file:///d:/SWRIPMUD/src/olc2.c#L268), [olc.h:1150](file:///d:/SWRIPMUD/src/olc.h#L1150)
- **Evidence**: `olc room` passes empty `buf` (`olc.c:1703-1713`); `bitset_apply_from_string` (`olc.c:246`) ignores `unknown` tokens; `craft_flag_vector_from_string` rejects `+`/`-` advertised by `olc_send_value_error`.
- **Fix Spec**: Pass `rest` to `do_redit2`, reject unknown tokens in `bitset_apply_from_string`, and add `+`/`-`/`!` support to `craft_flag_vector_from_string`.

### `S4-015` — `CRAFT_INLINE` `olc_show_typed` commented out and `olc_show_shop()` omits 4 repair fields (`PARTIAL-MIGRATION`, Low, `Wave S2`, S, `needs_design_confirm: false`)
- **Anchors**: [olc.h:1807](file:///d:/SWRIPMUD/src/olc.h#L1807), [olc2.c:6980](file:///d:/SWRIPMUD/src/olc2.c#L6980)
- **Evidence**: `olc.h:1807, 1817-1855` comments out `CRAFT_INLINE`; `olc_show_shop` omits `splitrepair`/`repairtypes`/`repairopen`/`repairclose` and leaves `"[Buy: ..."` unclosed (`6997`).
- **Fix Spec**: Implement `olc_show_craft`, uncomment `CRAFT_INLINE` in `olc_show_typed`, and update `olc_show_shop` to display repair fields cleanly.

### `S4-016` — `cfedit` `craft_slot_summary` and `craft_dump_recipe` omit `item_vnum`, `disabled`, `blocked_wear_flags`; slot `add` skips validation (`PARTIAL-MIGRATION`, Low, `Wave S2`, S, `needs_design_confirm: false`)
- **Anchors**: [olc2.c:8750](file:///d:/SWRIPMUD/src/olc2.c#L8750), [craft.c:2279](file:///d:/SWRIPMUD/src/craft.c#L2279)
- **Evidence**: Both summaries hide `slot.item_vnum`, `craft_dump_recipe` omits `disabled` and `blocked_wear_flags`, and `olc_craft_edit_slots_field` (`8887-8961`) skips negative `item_type` / missing `get_obj_index(vnum)` checks.
- **Fix Spec**: Print `item_vnum` (plus `disabled` and `blocked_wear_flags` in `craft_dump_recipe`) and validate `item_type >= 0` & `get_obj_index(vnum)` on slot creation/edit.

### `S4-017` — Unused `CraftAffectTarget` enum in `craft.h` (`UNWIRED-ORPHAN`, Low, `Wave S3`, S, `needs_design_confirm: false`)
- **Anchors**: [craft.h:38](file:///d:/SWRIPMUD/src/craft.h#L38)
- **Evidence**: `CraftAffectTarget` (`38-42`) has zero references; `CraftAffectDef` uses `bool use_duration` (`50`).
- **Fix Spec**: Delete the unused enum from [craft.h](file:///d:/SWRIPMUD/src/craft.h#L38-L42).

### `S4-018` — `craft_cmd_name` and `craft_cmd_set` omit `smash_tilde` (`PARTIAL-MIGRATION`, High, `Wave S1`, S, `needs_design_confirm: false`)
- **Anchors**: [craft.c:2671](file:///d:/SWRIPMUD/src/craft.c#L2671), [craft.c:2720](file:///d:/SWRIPMUD/src/craft.c#L2720)
- **Evidence**: Unsanitized `custom_name` and `extra_arg` are interpolated into crafted object strings (`1752-1768`) and saved into `~`-delimited pfiles.
- **Fix Spec**: Apply `smash_tilde` and length bounds in `craft_cmd_name` and `craft_cmd_set`.

### `S4-019` — Missing `BlockedWearFlag` exclusions and silent `ITEM_WEAR_BODY` wearloc fallback (`WORLD-DATA-STUB`, Medium, `Wave S3`, S, `needs_design_confirm: true`)
- **Anchors**: [craft.c:1609](file:///d:/SWRIPMUD/src/craft.c#L1609), [craft_recipes.dat:1](file:///d:/SWRIPMUD/system/craft_recipes.dat#L1)
- **Evidence**: `armor` has 0 `BlockedWearFlag` lines; `jewelry`/`container`/`comlink` allow `take` (`0`) and `container` (`456-466`) allows `disguise` (`21`); `craft_apply_extra_wearloc` defaults invalid/empty `extra_arg` to `ITEM_WEAR_BODY`.
- **Fix Spec**: Add explicit `BlockedWearFlag` rules on `armor`/`jewelry`/`container`/`comlink`, disallow `take` in `craft_cmd_set wearloc`, and fail explicitly if required `extra_arg` is unset/invalid.

### `S4-020` — `do_craft_build` magic substate `1`, missing `SUB_CRAFT_MENU` restore, timer-abort leak, and 1% fail at skill 100 (`PARTIAL-MIGRATION`, Medium, `Wave S3`, S, `needs_design_confirm: false`)
- **Anchors**: [craft.c:3088](file:///d:/SWRIPMUD/src/craft.c#L3088), [interp.c:437](file:///d:/SWRIPMUD/src/interp.c#L437)
- **Evidence**: `3088` tests literal `1` (`SUB_PAUSE`), leaves `custom_name`/`extra_arg` dirty (`2976-3016`), doesn't restore `SUB_CRAFT_MENU` (`19`), `3258` uses `number_percent() >= chance`, and `craft_interpret_during_build` lets `use`/`base`/`name`/`set`/`list`/`help` fall into `interp.c:442` timer abort.
- **Fix Spec**: Use symbolic `SUB_PAUSE`/`SUB_CRAFT_MENU`, reset all session inputs in `craft_cleanup_session_after_build`, change `>=` to `>`, and block non-build mutations cleanly inside `craft_interpret_during_build`.

### `S4-021` — Craft UX & loader gaps: hidden slot requirements, `list`/`select` mismatch, silent loader fallbacks, 2/18 hardcoded fallback (`PARTIAL-MIGRATION`, Medium, `Wave S3`, M, `needs_design_confirm: false`)
- **Anchors**: [craft.c:2171](file:///d:/SWRIPMUD/src/craft.c#L2171), [craft.c:697](file:///d:/SWRIPMUD/src/craft.c#L697)
- **Evidence**: `craft_show_session` omits slot types/vnums/selected items; `list` prints `display_name` while `select` matches only `name`; invalid `Gsn` becomes `-1` (unrestricted!) silently; `build_craft_recipes()` defines only `2/18` recipes.
- **Fix Spec**: Display slot constraints + assigned items in `craft_show_session`, match both `name` and `display_name` in `craft_find_recipe`, log `bug()` on invalid recipe keys, and either keep `build_craft_recipes()` in parity or fail closed with a clear error when `craft_recipes.dat` fails to load.

### `S4-022` — Craft recipe Batch D placeholders (`#61`, `#10432`, `#10433`) and `9/18` missing `help.are` topics (`WORLD-DATA-STUB`, Medium, `Wave S3`, M, `needs_design_confirm: true`, `prior_audit_ref: AUD-021`)
- **Anchors**: [craft_recipes.dat:500](file:///d:/SWRIPMUD/system/craft_recipes.dat#L500), [limbo.are:1153](file:///d:/SWRIPMUD/area/limbo.are#L1153), [newacad.are:793](file:///d:/SWRIPMUD/area/newacad.are#L793)
- **Evidence**: `chair` and `couch` both use `#61`; `forcepike` and `disguise` use `#10432`/`#10433`; 9 recipes lack `help.are` coverage (`AUD-021`, `AUD-127`, `command_skill_help_matrix.json`).
- **Fix Spec**: Author distinct crafted prototypes replacing `#61`/`#10432`/`#10433`, update `craft_recipes.dat` `ResultVnum`s, and add `help.are` entries for all 9 undocumented recipes.

### `S4-023` — Dead commented-out `SUB_REPEATCMD` blocks and uncalled `do_redit` `ex_*` stubs (`PARTIAL-MIGRATION`, Low, `Wave S3`, S, `needs_design_confirm: false`)
- **Anchors**: [build.c:1822](file:///d:/SWRIPMUD/src/build.c#L1822), [build.c:5512](file:///d:/SWRIPMUD/src/build.c#L5512)
- **Evidence**: Commented `on` in `do_mset` leaves dead repeatcmd blocks (`3506-3520`, `4586-4602`, `5832-5848`) and uncalled `ex_*` interactive stubs (`5064-5099`, `5398-5539`, `ex_to_room` doesn't link `to_room`).
- **Fix Spec**: Remove the dead `SUB_REPEATCMD` scaffolding and uncalled `ex_*` substate blocks across `do_mset`/`do_oset`/`do_redit`.

### `S4-024` — `do_rset sector` assigns unvalidated `sector_type`, risking OOB `movement_loss[]` access (`EMPTY-NOOP`, High, `Wave S1`, S, `needs_design_confirm: false`)
- **Anchors**: [build.c:4665](file:///d:/SWRIPMUD/src/build.c#L4665), [mud.h:3180](file:///d:/SWRIPMUD/src/mud.h#L3180)
- **Evidence**: `do_rset sector` assigns `location->sector_type = strtoi(arg3);` with zero bounds check (`0..SECT_MAX-1`).
- **Fix Spec**: Reject `val < 0 || val >= SECT_MAX` before assigning `location->sector_type` in [build.c:4665-4674](file:///d:/SWRIPMUD/src/build.c#L4665-L4674).

### `S4-025` — Misleading/broken builder help and error diagnostics in `build.c` (`DOC-BUILD-DRIFT`, Medium, `Wave S2`, S, `needs_design_confirm: false`)
- **Anchors**: [build.c:5263](file:///d:/SWRIPMUD/src/build.c#L5263), [mud.h:3180](file:///d:/SWRIPMUD/src/mud.h#L3180)
- **Evidence**: `redit sector` prints shifted `0..13` names (`2:field` instead of `2:space`, omitting `14..22`) + `"Out of range\n."`; `redit exflags` (`5348`) prints `"no_mob"` (real flag: `"nomob"`) + retired `"wilderness"`; `mset frc` (`1960`) prints `minattr..maxattr` for a `0..20` check, `3280/3300/3320` print `"0 to 30000"` for `0..32767`, `2245` misses `\n`, `2614` prints stale clan member warning; `oset rmaffect` (`4242-4290`) silent on miss, `spicetype` (`4495`) omits `lumni`/`lycin`; `aset` (`8257-8260`, `8320-8338`) omits 5 fields & ignores bad `planet`.
- **Fix Spec**: Update all listed usage/help/error branches in [build.c](file:///d:/SWRIPMUD/src/build.c) to match runtime tables and enums.

### `S4-026` — `area/help.are` OLC syntax drift and missing help topics for `cfedit`, `cfcreate`, `olcset`, `olcshow` (`DOC-BUILD-DRIFT`, Medium, `Wave S2`, S, `needs_design_confirm: false`)
- **Anchors**: [help.are:1755](file:///d:/SWRIPMUD/area/help.are#L1755), [olc.c:1703](file:///d:/SWRIPMUD/src/olc.c#L1703), [olc2.c:9001](file:///d:/SWRIPMUD/src/olc2.c#L9001)
- **Evidence**: `cfedit`, `cfcreate`, `olcset`, and `olcshow` lack `help.are` entries; `HELP BUILD3`/`BUILD4` (`1729`, `1755`) contain `"OLC roomPuts you..."` typo and broken `"olc <mob>"` syntax; `HELP OLC` (`8218`) overstates schema entity coverage.
- **Fix Spec**: Add `help.are` entries for `CFEDIT`, `CFCREATE`, `OLCSET`, and `OLCSHOW`, and fix `HELP BUILD2`/`BUILD3`/`BUILD4`/`OLC`.

### `S4-027` — Missing E2E/unit regression coverage for `foldarea` loss seams, OLC2 direction pass-through, locks, `rset` bounds, and craft tilde safety (`TEST-GAP`, Medium, `Wave S3`, M, `needs_design_confirm: false`)
- **Anchors**: [tier2_f10_18.py:417](file:///d:/SWRIPMUD/tests/e2e/tiers/tier2_f10_18.py#L417), [manifest.py:221](file:///d:/SWRIPMUD/tests/e2e/manifest.py#L221)
- **Evidence**: `T2-F12-04` remains excluded in `manifest.py:221`, and zero tests verify `perm_frc`, save/RIS-only `'Z'` folds, `pObjIndex->level`, `production`/`depletion`/`supply` `foldarea` roundtrips, `n`/`s`/`e`/`d` inside `medit`/`shopset`/`cfedit`, concurrent editor locks, `rset sector` bounds, or `craft` tilde sanitization.
- **Fix Spec**: Add automated F11/F12 test cases covering each seam and re-adopt `T2-F12-04` with safe assertions.

---

## 5. Files Audited

All 7 exclusively assigned files were read sequentially end-to-end (100% line coverage); zero production files were modified (`git status` clean).

- [x] [src/build.c](file:///d:/SWRIPMUD/src/build.c) — `9,894` / `9,894` lines audited
- [x] [src/olc2.c](file:///d:/SWRIPMUD/src/olc2.c) — `9,763` / `9,763` lines audited
- [x] [src/craft.c](file:///d:/SWRIPMUD/src/craft.c) — `3,558` / `3,558` lines audited
- [x] [src/olc.c](file:///d:/SWRIPMUD/src/olc.c) — `2,343` / `2,343` lines audited
- [x] [src/olc.h](file:///d:/SWRIPMUD/src/olc.h) — `2,031` / `2,031` lines audited
- [x] [src/craft.h](file:///d:/SWRIPMUD/src/craft.h) — `180` / `180` lines audited
- [x] [system/craft_recipes.dat](file:///d:/SWRIPMUD/system/craft_recipes.dat) — `580` / `580` lines audited

**Total Owned Lines Audited:** `28,349` lines across `7` files.
