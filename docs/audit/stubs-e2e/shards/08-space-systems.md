# Shard 08 Audit Report — Space Systems, Ship Templates, Space & Planet World Data

**Scope:** Exclusive sequential audit of [space.c](file:///d:/SWRIPMUD/src/space.c) (11,603 LOC), [space2.c](file:///d:/SWRIPMUD/src/space2.c) (4,348 LOC), [space2.h](file:///d:/SWRIPMUD/src/space2.h) (1,190 LOC), and [templateparse.c](file:///d:/SWRIPMUD/src/templateparse.c) (597 LOC) — **17,738 LOC** across 4 C/H files — plus **619** files in `space/*` and **9** files in `planets/*` (**628** data files total), cross-referenced against [REMEDIATION_LEDGER.md](file:///d:/SWRIPMUD/docs/audit/REMEDIATION_LEDGER.md), [ACTIVE_WORLD_RESTORATION.md](file:///d:/SWRIPMUD/docs/audit/ACTIVE_WORLD_RESTORATION.md), and [AUDIT_PLAN.md](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/AUDIT_PLAN.md).

**Zero-Deferral Policy Applied:** Every finding carries an actionable `recommended_action` in `{Implement, Wire, Restore, Remove}`, a concrete `fix_spec`, `target_wave`, `effort`, and `needs_design_confirm` flag. Zero production files were modified.

---

## 1. Summary Counts (21 Findings: `S08-001` – `S08-021`)

### By Origin
| Origin | Count | IDs |
|---|---:|---|
| `PREVIOUSLY-DEFERRED` | 8 | `S08-001`, `S08-002`, `S08-003`, `S08-004`, `S08-005`, `S08-006`, `S08-014`, `S08-015` |
| `PARTIAL-FIX` | 1 | `S08-007` |
| `NEW` | 12 | `S08-008`, `S08-009`, `S08-010`, `S08-011`, `S08-012`, `S08-013`, `S08-016`, `S08-017`, `S08-018`, `S08-019`, `S08-020`, `S08-021` |
| `REGRESSED` | 0 | — |
| **Total** | **21** | |

### By Detection Class
| `stub_class` | Count | IDs |
|---|---:|---|
| `PARTIAL-MIGRATION` | 7 | `S08-004`, `S08-005`, `S08-006`, `S08-007`, `S08-010`, `S08-011`, `S08-012` |
| `WORLD-DATA-STUB` | 4 | `S08-002`, `S08-003`, `S08-014`, `S08-015` |
| `FEATURE-GATE` | 2 | `S08-001`, `S08-008` |
| `DOC-BUILD-DRIFT` | 2 | `S08-013`, `S08-020` |
| `UNWIRED-ORPHAN` | 2 | `S08-016`, `S08-017` |
| `PERSIST-GAP` | 2 | `S08-018`, `S08-019` |
| `EXPLICIT-STUB` | 1 | `S08-009` |
| `TEST-GAP` | 1 | `S08-021` |
| `EMPTY-NOOP` | 0 | — |
| `ENUM-SWITCH-GAP` | 0 | — |
| **Total** | **21** | |

### By Recommended Action & Impact
| `recommended_action` | Count | Impact Breakdown |
|---|---:|---|
| `Implement` | 11 | 4 High, 3 Medium, 4 Low |
| `Remove` | 5 | 0 High, 3 Medium, 2 Low |
| `Restore` | 3 | 3 High, 0 Medium, 0 Low |
| `Wire` | 2 | 2 High, 0 Medium, 0 Low |
| **Total** | **21** | **9 High, 7 Medium, 5 Low** |

---

## 2. Explicit Re-Audit of Previously Deferred Space Ledger Items

### `AUD-178` — Coruscant Turbocar, Serin Routes, & 599 Inactive `space/*` Files (`S08-002`, `S08-003`)
- **Coruscant Turbocar #226:** `update_traffic` ([space.c:410-434](file:///d:/SWRIPMUD/src/space.c#L410-L434)) aborts early unless turbocar `#226` (`ROOM_CORUSCANT_TURBOCAR`) and all ten `station_vnum[10]` rooms (`215..224`, [space.c:138-149](file:///d:/SWRIPMUD/src/space.c#L138-L149)) are loaded. [turbocar.menar1.coruscant](file:///d:/SWRIPMUD/space/turbocar.menar1.coruscant) exists (`Cockpit 226`, `Entrance 225`, `Firstroom 225`, `Lastroom 226`, `Lastdoc 222`), is omitted from [ship.lst](file:///d:/SWRIPMUD/space/ship.lst), and active `coruscant_streets` only contains rooms `199..200` in the `190..240` band (`215..226` are absent).
- **Serin Shuttle Routes:** `serin[MAX_BUS]` ([space.c:91-135](file:///d:/SWRIPMUD/src/space.c#L91-L135)) configures 7 routes, while [ship.lst](file:///d:/SWRIPMUD/space/ship.lst) only loads [serin.pluogus](file:///d:/SWRIPMUD/space/serin.pluogus) (`32140`) and [serin.tocca](file:///d:/SWRIPMUD/space/serin.tocca) (`32410`). All 5 missing route ships exist in `space/` and all interior rooms `32425..32455` exist in `area/space.are`:
  - [serin3.ship](file:///d:/SWRIPMUD/space/serin3.ship) (`Serin Cassia`, cockpit `32425`, `Lastdoc 28038` missing, 3/7 stops loaded: `10500, 3300, 822`)
  - [serin4.ship](file:///d:/SWRIPMUD/space/serin4.ship) (`Serin Siego`, cockpit `32435`, `Lastdoc 4305` missing, 3/7 stops loaded: `301, 10500, 11206`)
  - [serin6.ship](file:///d:/SWRIPMUD/space/serin6.ship) (`Serin Amose`, cockpit `32445`, `Owner ~`, `Lastdoc 21100` missing, only 1/8 stops loaded: `3300` — blocked by `active_serin_ship` `loaded_stops < 2` at [space.c:346](file:///d:/SWRIPMUD/src/space.c#L346))
  - [filename.ship](file:///d:/SWRIPMUD/space/filename.ship) (`Serin Edena`, cockpit `32440`, `Owner ~`, `Lastdoc 29001` missing, 4/7 stops loaded: `301, 21943, 23082, 10500`)
  - [serin.odani](file:///d:/SWRIPMUD/space/serin.odani) (`Serin Odani`, cockpit `32450`, `Lastdoc 10500` loaded, 3/7 stops loaded: `28613, 23082, 10500`)
  - Additionally, `do_pluogus` ([space.c:10500](file:///d:/SWRIPMUD/src/space.c#L10500)) hardcodes `do_findserin(ch, "pluogus")`.
- **Full `space/` Inventory (619 files):** 2 manifests ([space.lst](file:///d:/SWRIPMUD/space/space.lst), [ship.lst](file:///d:/SWRIPMUD/space/ship.lst)), 11 active `.space`, 7 active ships (`senate.shuttle`, `serin.pluogus`, `serin.tocca`, `space.mall`, `coruscant.ferry`, `tw00`, `6030`), 1 0-byte file ([tz32462.ship](file:///d:/SWRIPMUD/space/tz32462.ship)), 1 unreferenced `#SPACE` file ([Wroona](file:///d:/SWRIPMUD/space/Wroona), `Doca 4300` missing, malformed `Type 1~`), **350** unreferenced `#SHIP` files with broken/unloaded VNUMs (`Cockpit`: 174, `Entrance`: 174, `Firstroom`: 173, `Lastroom`: 176, `Shipyard`: 121, `Lastdoc`: 248, `Pilotseat/Coseat/Gunseat/Navseat`: 172, `Engineroom`: 51, `Hanger`: 44), and **247** unreferenced `#SHIP` files with valid active-area VNUMs (`140` empty owner, `82` named/clan, `22` `public`, `2` `Public`, `1` `PUblic`, `7` `Trainer`).

### `AUD-217` — Rebel Shipyard `#1900` & Shipyard Allowlist (`S08-001`)
- `do_ordership` ([space2.c:3064](file:///d:/SWRIPMUD/src/space2.c#L3064)) permits 6 shipyard rooms: `32000`, `32050`, `1900`, `1102`, `100`, `5993`.
- Only `32000` (`space.are`, `0x20000010`, `space/coruscant-shipyard.space` `Doca 32000`) and `32050` (`space.are`, `0x20000010`, `space/kuat.space` `Docc 32050`) work end-to-end.
- `#1900` (`Rebel Alliance Shipyard`, [xfscolony.are:1387](file:///d:/SWRIPMUD/area/xfscolony.are#L1387)) already has `ROOM_SPACECRAFT|ROOM_CAN_LAND` (`536870928`) and bidirectional exit to `#1800`, **but has zero matching `space/*.space` dock entry**, causing `spaceobject_from_vnum` ([space2.c:3089-3092](file:///d:/SWRIPMUD/src/space2.c#L3089-L3092)) to return `NULL` when launching/docking built ships.
- `#1102` and `#5993` are absent from active `area/area.lst` rooms; `#100` (`omni_complex`) has flags `0x820008` (lacks `ROOM_CAN_LAND` and `.space` entry).

### `AUD-306` — Legacy Space Stubs & Partial Newspace Seams (`S08-004` – `S08-007`)
- `do_fly` & `do_bomb` (stubbed as `"Not implemented yet!"` in pre-cleanup `cebe629`) were deleted in `41caf0e`, leaving `HEAVY_BOMB` orphaned in [mud.h:1599](file:///d:/SWRIPMUD/src/mud.h#L1599), `new_missile` ([space.c:6467](file:///d:/SWRIPMUD/src/space.c#L6467)), and `do_radar` ([space.c:10373](file:///d:/SWRIPMUD/src/space.c#L10373)) with no firing path in `fire_projectile_weapon` ([space.c:9240-9320](file:///d:/SWRIPMUD/src/space.c#L9240-L9320)). Atmospheric `CLOUD_CAR` flight works via `do_drive`/`drive_ship` ([space.c:10506](file:///d:/SWRIPMUD/src/space.c#L10506)).
- `do_upgradeship`/`do_degradeship` empty functions were removed, yet `ship->upgradeblock` ([mud.h:1941](file:///d:/SWRIPMUD/src/mud.h#L1941), [space.c:3814](file:///d:/SWRIPMUD/src/space.c#L3814)), `ship->alarm` ([space.c:3813](file:///d:/SWRIPMUD/src/space.c#L3813)), and stale help text ([help.are:2085-2086](file:///d:/SWRIPMUD/area/help.are#L2085-L2086)) remain.
- `do_cargo` ([space2.c:3936-4177](file:///d:/SWRIPMUD/src/space2.c#L3936-L4177)) is gated at `Level 110` in [commands.dat:957](file:///d:/SWRIPMUD/system/commands.dat#L957), has unreachable search syntax at line `4166` (caught early at `3967`), no active `space/*.space` `Cargo` records, no caller for `randomize_spaceobject_cargo` ([space2.c:3914](file:///d:/SWRIPMUD/src/space2.c#L3914)), and `ship->maxcargo` is ignored across `module_type_install2`, `do_loadcargo`, `do_transfercargo`, and `do_showship`.
- `launchship` ([space.c:7541-7551](file:///d:/SWRIPMUD/src/space.c#L7541-L7551)) partially resolved its `TODO` via `ship_from_hanger`, but still has no system/pad fallback when `fromLocation == NULL`; `do_land`/`landship` ignore `seca`/`secb`/`secc` flags checked in `space_show_landing_choices` ([space2.h:784-798](file:///d:/SWRIPMUD/src/space2.h#L784-L798)) and `do_land` ([space.c:7595](file:///d:/SWRIPMUD/src/space.c#L7595)) prints `"Land where?\n\n)"`.

### `AUD-307` — Missing Planetary Gravity, `SPACE_SUN`, and Planet Economy Fields (`S08-014`, `S08-015`)
- **Active `space/*.space` (11 files):** 10 of 11 omit `Gravity` (`gravity == 0`), disabling `space_in_range_h` interdiction ([space.c:3108-3116](file:///d:/SWRIPMUD/src/space.c#L3108-L3116)) and yielding `clearance = 0.0` ([space.c:9819-9820](file:///d:/SWRIPMUD/src/space.c#L9819-L9820)). Only `honoghr.filename` has `Gravity 50` (and sets `Trainer 1`, `Doca 1000`). Zero `SPACE_SUN` (`0`) objects exist, leaving stellar evasion ([space.c:954-975](file:///d:/SWRIPMUD/src/space.c#L954-L975)) unused.
- **All 8 `planets/*.planet` files:** Omit `BaseValue`, `Flags`, and `PopSupport` ([planet.lst](file:///d:/SWRIPMUD/planets/planet.lst), [coruscant.planet](file:///d:/SWRIPMUD/planets/coruscant.planet)), so all planets load with `base_value = 0`, `pop_support = 0.0`, and `flags = 0` (even Coruscant lacks `PLANET_NOCAPTURE`).

---

## 3. Newspace (`space2.c` / `space2.h` / `templateparse.c`) vs Legacy `space.c` Seams

1. **Skill-Gated Newspace Commands (`S08-008`):** `do_sabotage` ([space2.c:1413](file:///d:/SWRIPMUD/src/space2.c#L1413)) and `do_repair_module` ([space2.c:4179](file:///d:/SWRIPMUD/src/space2.c#L4179)) are absent from `commands.dat` and blocked in [skills.dat:2408](file:///d:/SWRIPMUD/system/skills.dat#L2408) (`Minlevel 110`, missing teacher `206`) and [skills.dat:2433](file:///d:/SWRIPMUD/system/skills.dat#L2433) (`Minlevel 120 > MAX_LEVEL 110`), with `bug()` called on normal `do_sabotage` use ([space2.c:1539](file:///d:/SWRIPMUD/src/space2.c#L1539)).
2. **Module Limits & Room-Flag Safety (`S08-010`, `S08-011`):** `MOD_HULL` skips module limits (`is_external_mod` omits it), `MOD_FLAG` mutates room flags without verifying `froom->ship == ship`, and `build_template_ship` ([space2.c:2984](file:///d:/SWRIPMUD/src/space2.c#L2984)) leaves `maxhull = 0` (clamping `hull = 0` at `do_launch` [space.c:7413](file:///d:/SWRIPMUD/src/space.c#L7413)).
3. **Persistence & Admin Tooling Drift (`S08-016` – `S08-019`):** Legacy fields (`upgradeblock`, `alarm`, `trackers`, `destin`, `crash`, `caughtsmugcargo`, `autospeed`, `inorbitof`), dead enums (`SECT_SPACE`, `SHIP_REFUEL`, `SHIP_FLYING`), `print_distance_ship` leak, non-landed state reset on boot, and `do_setship`/`do_copyship` omissions create persistent data drift.
4. **Template Parser (`S08-013`):** All 38 `templatetypes` strings match rooms `2701..2732, 2751, 2752, 2761, 2762` in `area/templates.are`, but [templateparse.c](file:///d:/SWRIPMUD/src/templateparse.c) lacks `DIR_SOMEWHERE`, omits `extra_descr`/`mudprog` cloning, leaves `cockpitroom` commented out (`442`), sets `engineroom` to `vnumArray[0]` when `rtype 4` is absent, and reverses directions `15..17` in its doc comment (`576-578`). *(Verified negative check: `fire ion` works properly because SMAUG `str_prefix(ctx.rest, "ions")` at [space.c:9502](file:///d:/SWRIPMUD/src/space.c#L9502) matches prefixes.)*

---

## 4. Detailed Findings & Fix Specifications

### `S08-001` — Rebel Shipyard `#1900` and Non-Core Shipyards Missing `.space` Docks / Active Rooms
- **Class / Origin / Impact:** `FEATURE-GATE` | `PREVIOUSLY-DEFERRED` | **High** | **Prior Ref:** `AUD-217`
- **Action:** **Wire** | **Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** `true`
- **Anchors:** [space2.c:3064](file:///d:/SWRIPMUD/src/space2.c#L3064) (`do_ordership`, `spaceobject_from_vnum`), [xfscolony.are:1387](file:///d:/SWRIPMUD/area/xfscolony.are#L1387), [space.lst:1](file:///d:/SWRIPMUD/space/space.lst#L1)
- **Fix Spec:** Add a `.space` dock file (e.g., `space/rebel-shipyard.space` registered in `space.lst`) with `Doca 1900` so Rebel Alliance Shipyard `#1900` resolves in `spaceobject_from_vnum`; confirm with design whether `#1102`, `#5993`, and `#100` should be removed from `do_ordership` or given active `ROOM_CAN_LAND` rooms and `.space` docks.

### `S08-002` — Missing Coruscant Turbocar `#226` & 5 Inactive Serin Bus Routes
- **Class / Origin / Impact:** `WORLD-DATA-STUB` | `PREVIOUSLY-DEFERRED` | **High** | **Prior Ref:** `AUD-178`
- **Action:** **Restore** | **Wave:** `Wave S1` | **Effort:** `M` | **Design Confirm:** `true`
- **Anchors:** [space.c:138](file:///d:/SWRIPMUD/src/space.c#L138) (`station_vnum`, `update_traffic`, `serin`, `active_serin_ship`, `do_pluogus`), [ship.lst:1](file:///d:/SWRIPMUD/space/ship.lst#L1), [turbocar.menar1.coruscant:1](file:///d:/SWRIPMUD/space/turbocar.menar1.coruscant#L1), [serin6.ship:1](file:///d:/SWRIPMUD/space/serin6.ship#L1)
- **Fix Spec:** Restore rooms `215..226` in Coruscant streets and register `turbocar.menar1.coruscant` in `ship.lst` (or retire `update_traffic`/turbocar cleanly); normalize `Owner` on `serin6.ship`/`filename.ship`, align stop lists on `serin3.ship`, `serin4.ship`, `serin6.ship`, `filename.ship`, and `serin.odani` so each has `>= 2` valid stops, and add approved Serin ships to `ship.lst`.

### `S08-003` — 350 Inactive Broken-VNUM Ship Files, 0-Byte `tz32462.ship`, and Malformed `space/Wroona`
- **Class / Origin / Impact:** `WORLD-DATA-STUB` | `PREVIOUSLY-DEFERRED` | **Medium** | **Prior Ref:** `AUD-178`
- **Action:** **Remove** | **Wave:** `Wave S1` | **Effort:** `M` | **Design Confirm:** `true`
- **Anchors:** [ship.lst:1](file:///d:/SWRIPMUD/space/ship.lst#L1), [Wroona:1](file:///d:/SWRIPMUD/space/Wroona#L1), `space/tz32462.ship` (0 bytes)
- **Fix Spec:** Remove `tz32462.ship`, malformed `Wroona`, and the 350 broken-VNUM inactive ship files (after design sign-off on archival vs deletion); triage the 247 valid-VNUM inactive ships (140 unowned, 82 named/clan, 25 `public`/`Public`/`PUblic`, 7 `Trainer`) into active `ship.lst` or archive/delete.

### `S08-004` — Cargo Search Mortal-Blocked, Zero Spaceobject `Cargo` Data, Ignored `ship->maxcargo`
- **Class / Origin / Impact:** `PARTIAL-MIGRATION` | `PREVIOUSLY-DEFERRED` | **High** | **Prior Ref:** `AUD-306`
- **Action:** **Implement** | **Wave:** `Wave S1` | **Effort:** `M` | **Design Confirm:** `true`
- **Anchors:** [space2.c:3936](file:///d:/SWRIPMUD/src/space2.c#L3936) (`do_cargo`, `randomize_spaceobject_cargo`, `do_loadcargo`, `do_transfercargo`), [commands.dat:957](file:///d:/SWRIPMUD/system/commands.dat#L957), [space.c:5909](file:///d:/SWRIPMUD/src/space.c#L5909) (`do_showship`), [help.are:942](file:///d:/SWRIPMUD/area/help.are#L942)
- **Fix Spec:** Enforce `ship->maxcargo` in `module_type_install2`, `do_loadcargo`, `do_transfercargo`, and print `ship->maxcargo` in `do_showship`; seed planetary `Cargo` or boot/periodic `randomize_spaceobject_cargo` calls across active `.space` markets; fix `do_cargo` unreachable search guard (`3967`/`4166`), lower `commands.dat:957` level from `110` for gameplay, and update `help.are:942`.

### `S08-005` — Historical `do_fly`/`do_bomb` Removal Leaves Orphaned `HEAVY_BOMB` vs Working `do_drive`
- **Class / Origin / Impact:** `PARTIAL-MIGRATION` | `PREVIOUSLY-DEFERRED` | **Medium** | **Prior Ref:** `AUD-306`
- **Action:** **Remove** | **Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** `true`
- **Anchors:** [mud.h:1599](file:///d:/SWRIPMUD/src/mud.h#L1599) (`HEAVY_BOMB`), [space.c:6467](file:///d:/SWRIPMUD/src/space.c#L6467) (`new_missile`), [space.c:9240](file:///d:/SWRIPMUD/src/space.c#L9240) (`fire_projectile_weapon`), [help.are:4516](file:///d:/SWRIPMUD/area/help.are#L4516)
- **Fix Spec:** Confirm with design whether orbital bombing is unwanted: if unwanted, remove `HEAVY_BOMB` from `mud.h:1599`, `new_missile` (`space.c:6467`), and `do_radar` (`space.c:10373`), keeping `CLOUD_CAR` atmospheric flight on `do_drive`/`drive_ship` (`space.c:10506`); otherwise wire bomb release through `fire_projectile_weapon`/`do_fire`.

### `S08-006` — Retired `do_upgradeship`/`do_degradeship` Leaves `upgradeblock`, `alarm`, and Help Drift
- **Class / Origin / Impact:** `PARTIAL-MIGRATION` | `PREVIOUSLY-DEFERRED` | **Medium** | **Prior Ref:** `AUD-306`
- **Action:** **Remove** | **Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** `true`
- **Anchors:** [mud.h:1941](file:///d:/SWRIPMUD/src/mud.h#L1941), [space.c:3813](file:///d:/SWRIPMUD/src/space.c#L3813), [space.c:5548](file:///d:/SWRIPMUD/src/space.c#L5548) (`do_setship`), [help.are:2085](file:///d:/SWRIPMUD/area/help.are#L2085)
- **Fix Spec:** Remove `ship->upgradeblock` (or enforce it in `do_install_module`/`do_remove_module` if retained for builder locking), wire `ship->alarm` into a ship module or remove it, and delete/update stale `upgradeship`/`upgradeship installalarm` help entries at `help.are:2085-2086`.

### `S08-007` — `launchship` Null Fallback Gap and `do_land`/`landship` Bypassing Security Flags
- **Class / Origin / Impact:** `PARTIAL-MIGRATION` | `PARTIAL-FIX` | **High** | **Prior Ref:** `AUD-306`
- **Action:** **Implement** | **Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** `false`
- **Anchors:** [space.c:7541](file:///d:/SWRIPMUD/src/space.c#L7541) (`launchship`), [space.c:7595](file:///d:/SWRIPMUD/src/space.c#L7595) (`do_land`), [space.c:7742](file:///d:/SWRIPMUD/src/space.c#L7742) (`landship`), [space2.h:784](file:///d:/SWRIPMUD/src/space2.h#L784) (`space_show_landing_choices`)
- **Fix Spec:** Add `starsystem_from_vnum`/`spaceobject_from_vnum` fallback when `fromLocation == NULL` in `launchship` (`7541-7551`); enforce `seca`/`secb`/`secc` landing flags in `do_land` (`7604-7606`) and `landship` (`7742-7748`) matching `space_show_landing_choices`; fix `"Land where?\n\n)"` (`7595`) and delete dead comments (`7658-7662`).

### `S08-008` — `do_sabotage` & `do_repair_module` Immortal-Gated in `skills.dat` with `bug()` / Penalty Bugs
- **Class / Origin / Impact:** `FEATURE-GATE` | `NEW` | **High** | **Prior Ref:** `—`
- **Action:** **Wire** | **Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** `true`
- **Anchors:** [space2.c:1413](file:///d:/SWRIPMUD/src/space2.c#L1413) (`do_sabotage`), [space2.c:4179](file:///d:/SWRIPMUD/src/space2.c#L4179) (`do_repair_module`), [skills.dat:2408](file:///d:/SWRIPMUD/system/skills.dat#L2408), [skills.dat:2433](file:///d:/SWRIPMUD/system/skills.dat#L2433)
- **Fix Spec:** Confirm intended skill levels and teachers with design, lower `repair_module` (`skills.dat:2408`) and `sabotage` (`2433`) from `110`/`120` to mortal levels (assigning an active teacher instead of missing `#206`), remove normal-path `bug()` at `space2.c:1539`, and guard `obj->value[0]` mutation at `space2.c:4243`.

### `S08-009` — `do_fuel` Named-Ship Lookup Commented Out
- **Class / Origin / Impact:** `EXPLICIT-STUB` | `NEW` | **Medium** | **Prior Ref:** `—`
- **Action:** **Implement** | **Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** `false`
- **Anchors:** [space2.c:1568](file:///d:/SWRIPMUD/src/space2.c#L1568) (`do_fuel`), [space2.c:1584](file:///d:/SWRIPMUD/src/space2.c#L1584)
- **Fix Spec:** Restore named ship lookup at `space2.c:1584-1595` matching `<ship>` against docked vessels (`ship->docked` / bay occupants), keeping `ship->docked` as the no-arg default.

### `S08-010` — `MOD_HULL` Skips Slot Limits & `MOD_FLAG` Mutates Arbitrary Room VNUMs
- **Class / Origin / Impact:** `PARTIAL-MIGRATION` | `NEW` | **High** | **Prior Ref:** `—`
- **Action:** **Implement** | **Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** `false`
- **Anchors:** [space2.c:2435](file:///d:/SWRIPMUD/src/space2.c#L2435) (`module_type_install2`), [space2.c:2076](file:///d:/SWRIPMUD/src/space2.c#L2076) (`update_ship_modules`), [space2.c:2660](file:///d:/SWRIPMUD/src/space2.c#L2660) (`do_remove_module`)
- **Fix Spec:** Enforce module slot/hull caps on `MOD_HULL` (`2435-2436, 2475-2476`) and verify `froom != NULL && froom->ship == ship` before toggling room flags in `MOD_FLAG` install (`2263`), boot recomputation (`2076`), and removal (`2660`).

### `S08-011` — `build_template_ship` Zero-Stat Ships & `do_transship` Mis-Checked Class Guard
- **Class / Origin / Impact:** `PARTIAL-MIGRATION` | `NEW` | **High** | **Prior Ref:** `—`
- **Action:** **Implement** | **Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** `true`
- **Anchors:** [space2.c:2984](file:///d:/SWRIPMUD/src/space2.c#L2984) (`build_template_ship`), [space.c:7413](file:///d:/SWRIPMUD/src/space.c#L7413) (`do_launch`), [space2.c:1202](file:///d:/SWRIPMUD/src/space2.c#L1202) (`do_transship`)
- **Fix Spec:** Initialize safe baseline `maxhull`/`hull`/`maxenergy`/`realspeed` (or block launch with 0 `maxhull`) in `build_template_ship` (`2984-3019`), and enforce the exact non-mob non-capital ship predicate matching the error string in `do_transship` (`1202-1206`).

### `S08-012` — Newspace Command Argument, Formatting, and Trajectory Vector Edge Bugs
- **Class / Origin / Impact:** `PARTIAL-MIGRATION` | `NEW` | **Low** | **Prior Ref:** `—`
- **Action:** **Implement** | **Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** `false`
- **Anchors:** [space2.c:2203](file:///d:/SWRIPMUD/src/space2.c#L2203) (`do_install_module`), [space2.c:2587](file:///d:/SWRIPMUD/src/space2.c#L2587) (`do_remove_module`), [space2.c:1064](file:///d:/SWRIPMUD/src/space2.c#L1064) (`do_shiptrack`), [space.c:8016](file:///d:/SWRIPMUD/src/space.c#L8016) (`do_trajectory`)
- **Fix Spec:** Pass parsed target argument in `do_install_module`/`do_remove_module`, check filtered count in `do_show_modules` (`2744`), output usage in `do_shiptrack` (`1064-1165`), append `\n` in `do_openbay`/`do_closebay`/`do_request` (`297, 319, 1018, 1045`), and fix zero-heading check in `do_trajectory` (`space.c:8016`).

### `S08-013` — `templateparse.c` Lacks `DIR_SOMEWHERE`, ExtraDesc/MProg Cloning, Cockpit Parsing, & Accurate Dir Docs
- **Class / Origin / Impact:** `DOC-BUILD-DRIFT` | `NEW` | **Low** | **Prior Ref:** `—`
- **Action:** **Implement** | **Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** `false`
- **Anchors:** [templateparse.c:240](file:///d:/SWRIPMUD/src/templateparse.c#L240) (`join_template_rooms`), [templateparse.c:102](file:///d:/SWRIPMUD/src/templateparse.c#L102) (`make_template_room`), [templateparse.c:433](file:///d:/SWRIPMUD/src/templateparse.c#L433) (`parse_ship_template`), [templateparse.c:576](file:///d:/SWRIPMUD/src/templateparse.c#L576)
- **Fix Spec:** Support `DIR_SOMEWHERE` (`10`) in `join_template_rooms` (`240-263`), clone `extra_descr`/`mudprogs` in `make_template_room` (`102-159`), clean up `cockpitroom`/`engineroom` assignment (`433-443`), and fix direction numbers `15..17` in comments (`576-578`).

### `S08-014` — Active `space/*.space` Files Omit `Gravity` and `SPACE_SUN`
- **Class / Origin / Impact:** `WORLD-DATA-STUB` | `PREVIOUSLY-DEFERRED` | **High** | **Prior Ref:** `AUD-307`
- **Action:** **Restore** | **Wave:** `Wave S1` | **Effort:** `M` | **Design Confirm:** `true`
- **Anchors:** [space.lst:1](file:///d:/SWRIPMUD/space/space.lst#L1), [space.c:3108](file:///d:/SWRIPMUD/src/space.c#L3108) (`space_in_range_h`), [space.c:954](file:///d:/SWRIPMUD/src/space.c#L954) (`update_ships_realspace`)
- **Fix Spec:** Add balanced `Gravity` values across active `space/*.space` files and add `SPACE_SUN` (`0`) entries per starsystem if stellar evasion is desired, activating `space_in_range_h` interdiction and launch `clearance`.

### `S08-015` — All 8 `planets/*.planet` Files Omit `BaseValue`, `Flags`, and `PopSupport`
- **Class / Origin / Impact:** `WORLD-DATA-STUB` | `PREVIOUSLY-DEFERRED` | **High** | **Prior Ref:** `AUD-307`
- **Action:** **Restore** | **Wave:** `Wave S1` | **Effort:** `S` | **Design Confirm:** `true`
- **Anchors:** [planet.lst:1](file:///d:/SWRIPMUD/planets/planet.lst#L1), [coruscant.planet:1](file:///d:/SWRIPMUD/planets/coruscant.planet#L1)
- **Fix Spec:** Populate `BaseValue`, `PopSupport`, and `Flags` (e.g., `PLANET_NOCAPTURE` on `coruscant.planet`) across all 8 active `planets/*.planet` files with design confirmation.

### `S08-016` — Unwired / Write-Only Ship & Spaceobject Fields (`trackers`, `destin`, `crash`, `caughtsmugcargo`, `autospeed`, `inorbitof`)
- **Class / Origin / Impact:** `UNWIRED-ORPHAN` | `NEW` | **Low** | **Prior Ref:** `—`
- **Action:** **Remove** | **Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** `true`
- **Anchors:** [mud.h:1889](file:///d:/SWRIPMUD/src/mud.h#L1889), [mud.h:1901](file:///d:/SWRIPMUD/src/mud.h#L1901), [mud.h:1697](file:///d:/SWRIPMUD/src/mud.h#L1697), [space.c:995](file:///d:/SWRIPMUD/src/space.c#L995)
- **Fix Spec:** Confirm whether `inorbitof` should appear in `do_status`/`do_info`, then remove unused `trackers`, `destin`, `crash`, `caughtsmugcargo`, and `autospeed` across `mud.h`, `space.c`, `space2.c`, and `comm.c`.

### `S08-017` — Dead Space Enums (`SECT_SPACE`, `SHIP_REFUEL`, `SHIP_FLYING`) & Orphaned `print_distance_ship` Leak
- **Class / Origin / Impact:** `UNWIRED-ORPHAN` | `NEW` | **Low** | **Prior Ref:** `—`
- **Action:** **Remove** | **Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** `false`
- **Anchors:** [mud.h:3182](file:///d:/SWRIPMUD/src/mud.h#L3182), [mud.h:1592](file:///d:/SWRIPMUD/src/mud.h#L1592), [space.c:3118](file:///d:/SWRIPMUD/src/space.c#L3118) (`print_distance_ship`)
- **Fix Spec:** Delete unused `print_distance_ship` (`space.c:3118-3133`, which leaks `malloc(64)`) and retire dead enum values `SECT_SPACE`, `SHIP_REFUEL`, and `SHIP_FLYING` safely without shifting persisted enum ordinals.

### `S08-018` — Non-Landed Ship Flight & Hyperspace State Not Persisted Across Reboot
- **Class / Origin / Impact:** `PERSIST-GAP` | `NEW` | **Medium** | **Prior Ref:** `—`
- **Action:** **Implement** | **Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** `true`
- **Anchors:** [space.c:3813](file:///d:/SWRIPMUD/src/space.c#L3813) (`save_ship_file`), [space.c:4138](file:///d:/SWRIPMUD/src/space.c#L4138) (`fread_ship_internal`), [space.c:4675](file:///d:/SWRIPMUD/src/space.c#L4675) (`resetship`)
- **Fix Spec:** Confirm boot policy with design; if in-flight ships should survive restarts, serialize realspace/hyperspace vectors, `starsystem`, and `currspeed` in `save_ship_file`/`fread_ship_internal` and preserve them in `resetship`.

### `S08-019` — `do_setship`, `do_setspaceobject`, and `do_copyship` Missing Saves, Stale Usage, and Validation Skips
- **Class / Origin / Impact:** `PERSIST-GAP` | `NEW` | **Medium** | **Prior Ref:** `—`
- **Action:** **Implement** | **Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** `false`
- **Anchors:** [space.c:4902](file:///d:/SWRIPMUD/src/space.c#L4902) (`do_setship`), [space.c:5580](file:///d:/SWRIPMUD/src/space.c#L5580), [space.c:2611](file:///d:/SWRIPMUD/src/space.c#L2611) (`do_setspaceobject`), [space.c:5963](file:///d:/SWRIPMUD/src/space.c#L5963) (`do_copyship`)
- **Fix Spec:** Add `save_ship` on `maxintmodules`/`maxextmodules` and `"Done.\n"` on all four branches (`5580-5594, 5758-5767`), update `do_setship` (`4902-4918`) and `do_setspaceobject` (`2611-2616`) usage strings, and make `do_copyship` (`5963-6020`) copy `maxextmodules`/`maxintmodules`/`hull`/`energy`, sanitize via `smash_tilde`, check duplicate filenames, and call `update_ship_modules`.

### `S08-020` — 40 of 78 Live Space Commands Missing `help.are` Entries & `SHOW_MODULE` Keyword Drift
- **Class / Origin / Impact:** `DOC-BUILD-DRIFT` | `NEW` | **Low** | **Prior Ref:** `—`
- **Action:** **Implement** | **Wave:** `Wave S2` | **Effort:** `S` | **Design Confirm:** `false`
- **Anchors:** [help.are:10505](file:///d:/SWRIPMUD/area/help.are#L10505), [space2.c:2744](file:///d:/SWRIPMUD/src/space2.c#L2744) (`do_show_modules`)
- **Fix Spec:** Author help entries in `area/help.are` for active undocumented space commands and update `SHOW_MODULE` (`help.are:10505`) to match `show_modules`.

### `S08-021` — Newspace Modules, Cargo, Transit Loops, Landing Security, & Template Parsing Lack Automated Tests
- **Class / Origin / Impact:** `TEST-GAP` | `NEW` | **Medium** | **Prior Ref:** `—`
- **Action:** **Implement** | **Wave:** `Wave S2` | **Effort:** `M` | **Design Confirm:** `false`
- **Anchors:** [space2.c:2176](file:///d:/SWRIPMUD/src/space2.c#L2176) (`do_install_module`), [space.c:410](file:///d:/SWRIPMUD/src/space.c#L410) (`update_traffic`), [templateparse.c:433](file:///d:/SWRIPMUD/src/templateparse.c#L433) (`parse_ship_template`)
- **Fix Spec:** Add automated tests exercising module cap/hull limits, `MOD_FLAG` ship-room checks, `do_fuel` dock selection, `do_cargo` capacity limits, `landship` security flags, `update_traffic`/Serin stop safety, and `parse_ship_template`.

---

## Files Audited

- [x] [src/space.c](file:///d:/SWRIPMUD/src/space.c) — **11,603 lines** (sequential full inspection)
- [x] [src/space2.c](file:///d:/SWRIPMUD/src/space2.c) — **4,348 lines** (sequential full inspection)
- [x] [src/space2.h](file:///d:/SWRIPMUD/src/space2.h) — **1,190 lines** (sequential full inspection)
- [x] [src/templateparse.c](file:///d:/SWRIPMUD/src/templateparse.c) — **597 lines** (sequential full inspection)
- [x] `space/*` — **619 files** (2 manifests: `space.lst`, `ship.lst`; 11 active `.space`; 7 active ships; 1 0-byte `tz32462.ship`; 1 inactive `Wroona`; 350 broken-VNUM inactive ships; 247 valid-VNUM inactive ships)
- [x] `planets/*` — **9 files** (1 manifest: `planet.lst`; 8 `.planet` files: `coruscant`, `corellia`, `corulag`, `kuat`, `kashyyyk`, `ryloth`, `tatooine`, `honoghr`)
