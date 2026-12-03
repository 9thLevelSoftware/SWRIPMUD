# Phase 2 Adversarial Code Verification Report (`verify-code`)

**Verifier:** `verify-code`  
**Scope Audited:** All **140** Phase 1 findings across Shards 02–07 (`02-core-db-save`, `03-net-proto-comms`, `04-olc-craft-build`, `05-world-mprog-wiz`, `06-combat-force-skills`, `07-gameplay-econ-clans`), cross-checked directly against `src/`, `system/`, `boards/`, `clans/`, `REMEDIATION_LEDGER.md`, Phase 0 scanner outputs, and cross-shard module seams (`olc2.c ↔ db.c/save.c`, `mud.h ↔ handlers`, `comm.c/interp.c ↔ olc.c/act_wiz.c`).  
**Policy:** Strictly read-only on production files and Shards 02–07 artifacts; zero deferrals enforced (`Implement` | `Wire` | `Restore` | `Remove`).  
**Companion JSONL (Net-New Cross-Shard Findings):** [10a-verify-code.jsonl](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/shards/10a-verify-code.jsonl) (`V1-001`–`V1-004`).

---

## 1. Executive Verification Summary

| Metric | Count | Breakdown |
|---|---:|---|
| **Total Phase 1 Findings Reviewed** | **140** | S2: `26`, S03: `16`, S4: `27`, S5: `16`, S6: `35`, S7: `20` |
| **Accepted (Verified Clean)** | **126** | Exact `file:line`, symbol, and behavior verified on disk |
| **Accepted with Corrections / Caveats** | **7** | `S2-006`, `S2-010`, `S4-020`, `S06-033`, `S06-035`, `S07-015`, `S07-017` |
| **Merged / Deduplicated** | **6** | `S2-003`→`S06-001..003`, `S2-004`→`S07-005`, `S2-008`→`S03-010`, `S4-002`→`S2-013`, `S4-005`→`S2-013`, `S4-009`→`S2-014` |
| **Rejected (False Positive)** | **1** | `S06-018` code claim (`do_hijack` `SHIP_DISABLED` branch is live, not unreachable; retain `improve_module` help note under doc parity) *(+ partial-claim rejections in `S2-010` `WEAR_RESERVED=24` and `S4-009` `db.c` active-parser premise)* |
| **Net-New Cross-Shard Findings** | **4** | `V1-001` (`High`), `V1-002` (`High`), `V1-003` (`High`), `V1-004` (`Medium`) |
| **Zero-Deferral Leaks Found** | **0** | All 140 Phase 1 rows + 4 net-new rows specify `{Implement, Wire, Restore, Remove}` |

### Key Adversarial Findings
1. **Conflicting Persistence Claims (`S4-009` vs `S2-014`):** `S4-009` claimed `db.c:2440-2552` actively parses `#PRODUCTION`/`#DEPLETION`/`#SUPPLY` and recommended `Wire` in `fold_area_file`. Direct inspection of [db.c:2440-2557](file:///d:/SWRIPMUD/src/db.c#L2440-L2557) confirms all three `load_*` bodies are commented out (`/* Replaced by new cargo system - DV 3-24-04 */`), matching `S2-014`. However, `S2-014` missed that [shops.c:629-649,735,941-978](file:///d:/SWRIPMUD/src/shops.c#L629-L649) (`ITEM_CARGO` buy/sell), [db.c:2796-2799](file:///d:/SWRIPMUD/src/db.c#L2796-L2799) (`area_update`), and [build.c:8193-8201,8495-8541](file:///d:/SWRIPMUD/src/build.c#L8193-L8201) (`do_astat`/`do_aset`) still actively read/mutate `area->production`/`depletion`/`supply`. **Merged into `S2-014`** with full cross-file scope (`needs_design_confirm: true`).
2. **False-Positive Control-Flow Read (`S06-018`):** `do_hijack` at [swskills.c:1715-1725](file:///d:/SWRIPMUD/src/swskills.c#L1715-L1725) uses `if (ship->shipstate != SHIP_LANDED && ship->shipstate != SHIP_DISABLED)` specifically so `SHIP_DISABLED` reaches line `1721` and sends `"The ships drive is disabled .\n"`. Reject the `EMPTY-NOOP` unreachable-branch code claim; retain only the missing `improve_module` help-entry note (`S07-019` doc parity).
3. **Intentional ABI Guard Misclassified (`S2-010`):** `WEAR_RESERVED = 24` at [mud.h:3200-3206](file:///d:/SWRIPMUD/src/mud.h#L3200-L3206) is an intentional `AUD-168` ABI slot guard preserving `WEAR_DISGUISE = 25` compatibility for persisted `#RESETS`/pfiles, not a stub. Reject the `WEAR_RESERVED` portion of `S2-010` and retain `EX_SWIM` / `EX_RES1..4`.
4. **Misread Timer Restore (`S4-020`):** `S4-020` claimed `do_craft_build` never restores `SUB_CRAFT_MENU` after build completion; in fact [fight.c:269-274](file:///d:/SWRIPMUD/src/fight.c#L269-L274) saves and restores `tempsub = ch->substate` around `(timer->do_fun)(ch, "")`. Retain `S4-020` for its valid claims (`ch->substate != 1` magic literal, uncleared `custom_name`/`extra_arg`, `number_percent() >= chance`, and `craft_interpret_during_build` abort leak).
5. **Conflicting Cross-Shard Dispositions (`STUB-S05-009` vs `S07-002`):** `STUB-S05-009` recommends `Remove` for `COND_FULL`/`COND_THIRST` in `update.c`, while `S07-002` recommends `Restore` in `misc.c:do_eat`/`do_drink`. Phase 3 synthesis must align both under a single `needs_design_confirm: true` decision.
6. **MD-vs-JSONL Drift in Shard 06:** `06-combat-force-skills.jsonl` defines `S06-029`..`S06-035` (`7` items), whereas `06-combat-force-skills.md` skipped `S06-029` (`punch`/`stun`), numbered `S06-029..034` as `S06-030..035`, and omitted `S06-035` (`create fire`) from the prose report. Canonical synthesis IDs should follow `06-combat-force-skills.jsonl`.

---

## 2. Rejections, Corrections & Deduplication Registry

### 2.1 Rejections & Partial-Claim Corrections

| Finding ID | Verdict | Verified Evidence & Correction |
|---|---|---|
| `S06-018` | **REJECT** *(code claim)* | [swskills.c:1715-1725](file:///d:/SWRIPMUD/src/swskills.c#L1715-L1725): `shipstate != SHIP_LANDED && shipstate != SHIP_DISABLED` deliberately lets `SHIP_DISABLED` pass to `if (ship->shipstate == SHIP_DISABLED)` (`1721`) for a distinct diagnostic message. Not dead/unreachable. Only the appended missing `improve_module` help note is valid (merge into doc parity with `S07-019`). |
| `S4-009` | **REJECT** *(`db.c` premise)* + **MERGE**→`S2-014` | [db.c:2440-2557](file:///d:/SWRIPMUD/src/db.c#L2440-L2557) has all parsing in `load_production`, `load_depletion`, `load_supply` commented out (`/* Replaced by new cargo system - DV 3-24-04 */`). `S4-009` misread these as active parsers; merge into `S2-014` and expand `S2-014` to cover `shops.c:629-649,735,941-978`, `db.c:2796-2799`, and `build.c:8193-8201,8495-8541`. |
| `S2-010` | **ACCEPT-WITH-CORRECTION** | **Reject `WEAR_RESERVED = 24`** as a false positive: [mud.h:3200-3206](file:///d:/SWRIPMUD/src/mud.h#L3200-L3206) intentionally reserves index 24 (`AUD-168`) for saved numeric wear slots before `WEAR_DISGUISE = 25`. Retain `EX_SWIM` (`BV04`) and `EX_RES1..4` cleanup (keeping bit positions stable in `ex_flags[]` at [build.c:113](file:///d:/SWRIPMUD/src/build.c#L113) if `.are` exits depend on bit indices). |
| `S2-006` | **ACCEPT-WITH-CORRECTION** | Symbol correction: `sect_names2` does not exist; the second table at [act_move.c:88-106](file:///d:/SWRIPMUD/src/act_move.c#L88-L106) is `sect_types[]`. Scope also expands cross-shard via `V1-002` (`sent_total`/`room_sents` and terrain switches). |
| `S4-020` | **ACCEPT-WITH-CORRECTION** | `fight.c:269-274` already restores `tempsub = ch->substate` (`SUB_CRAFT_MENU`) on normal timer completion (unless paused via `craft pause` first). Retain the other 4 verified bugs (`substate != 1` magic literal, uncleared `custom_name`/`extra_arg`, `number_percent() >= chance`, and `craft_interpret_during_build` abort leak). |
| `S06-033` | **ACCEPT-WITH-CORRECTION** | `study` (`system/skills.dat:2763` `Code do_study`) duplicates `S06-015`; retain `S06-033` primarily for `cutdoor` ([skills.dat:1596](file:///d:/SWRIPMUD/system/skills.dat#L1596)). |
| `S06-035` | **ACCEPT-WITH-CORRECTION** | `Flags 512` in [skills.dat:175](file:///d:/SWRIPMUD/system/skills.dat#L175) is `SP_MINOR << 9` (`SPOW_MASK` bits `9..10` per [mud.h:2572,2580](file:///d:/SWRIPMUD/src/mud.h#L2572-L2580)), not an "unused bit 9" (`SF_*` starts at `BV11`), though `spell_affect` ignores `SPELL_POWER`. Legacy `create fire` name mismatch is confirmed. |
| `S07-015` | **ACCEPT-WITH-CORRECTION** | [bounty.c:532-536](file:///d:/SWRIPMUD/src/bounty.c#L532-L536) *does* print `"Bounty records are awaiting recovery..."` on `recover_bounty_transaction()` failure; `do_rembounty` is silent on empty args, unknown target, and successful removal. |
| `S07-017` | **ACCEPT-WITH-CORRECTION** | In [act_info.c:2744-2750,2783-2786](file:///d:/SWRIPMUD/src/act_info.c#L2744-L2786), `ch->top_level > wch->top_level` intentionally hides `[realname]` from peers/lower-level chars when disguised via `do_disguise` (`S06-017`). Flag `needs_design_confirm: true` so `do_who` does not leak disguised identities while fixing plain custom-title omission; `do_showstatistic_web` commented block (`4585-4590`) is confirmed dead. |

### 2.2 Cross-Shard & Intra-Shard Deduplication Pairs

| Canonical Finding | Merged / Linked Finding(s) | Overlap & Synthesis Rule |
|---|---|---|
| `S06-001`, `S06-002`, `S06-003` | **`S2-003`** *(merged)* | Same `AUD-302` dormant `magic.c`/`tables.c`/`mud.h` spell entries. `S06` provides the exact 28-Remove / 15-Wire / 1-static breakdown (correcting `S2-003`'s `"~78"` figure: `tables.c` has ~85 total rows, of which 43 are dormant + 1 internal helper). |
| `S07-005` | **`S2-004`** *(merged)* | Exact duplicate of dead `AUD-090` `do_make` stub ([clans.c:917](file:///d:/SWRIPMUD/src/clans.c#L917), [mud.h:5681](file:///d:/SWRIPMUD/src/mud.h#L5681), [tables.c:414,1131](file:///d:/SWRIPMUD/src/tables.c#L414)). |
| `S03-010` | **`S2-008`** *(merged)* | Identical 9 unused `CON_*` states in [mud.h:1043-1047](file:///d:/SWRIPMUD/src/mud.h#L1043-L1047); `S03-010` also covers `CON_GET_MSP` / `nanny_get_msp()`. |
| `S2-013` | **`S4-002`, `S4-005`** *(merged)* | `S2-013` + `S4-002` cover `pMobIndex->perm_frc` (`olc2.c`/`build.c`/`db.c`); `S2-013` + `S4-005` cover `pObjIndex->level`; `S2-013` uniquely adds `make_object`/`make_mobile`/`create_mobile` field drops. |
| `S2-014` | **`S4-009`** *(merged)* | Area `production[8]`/`depletion[8]`/`supply[8]` across `mud.h`, `db.c`, `build.c`, and `shops.c` (correcting `S4-009`'s false `db.c` active-loader claim). |
| `S07-001` | `S06-024`, `S06-025` *(coordinated)* | All three track `AUD-220` (`do_aquest` + `generate_quest` in S7, `raw_kill` hook and `spec_questmaster` stub in S6). |
| `STUB-S05-009` | `S07-002` *(reconcile action)* | Both govern `COND_FULL`/`COND_THIRST` (`update.c` vs `misc.c`). Resolve conflicting `Remove` (`S05`) vs `Restore` (`S07`) under one design decision (`needs_design_confirm: true`). |
| `S03-003` | `S07-016` *(coordinated)* | Retired `guild`/`order`/`pray`/`council` channel cleanup across `act_comm.c:channel_names[]` (`S03-003`) and `act_info.c:do_channels` (`S07-016`). |
| `S02-002` | `S03-011` *(coordinated)* | `AUD-303` `GameContext` encapsulation (`db.c`/`save.c`/`tables.c`/`hashstr.c` vs `comm.c` per-tick hack). |
| `S06-015` | `S06-033` (`study` part) *(deduped)* | Both specify setting `Code do_study` in [skills.dat:2763](file:///d:/SWRIPMUD/system/skills.dat#L2763); `S06-033` retains `cutdoor`. |

---

## 3. Shard-by-Shard Verification Tables (140 / 140 Findings Checked)

### 3.1 Shard 02 (`02-core-db-save` — `S2-001`..`S2-026`)
| ID | Anchors Verified | Verdict | Notes |
|---|---|---|---|
| `S2-001` | `mud.h:854,3121-3125,3173,7075-7084`; `db.c:98,819,2044-2060` | **ACCEPT** | `ROOM_WILD*`/`EX_WILDERNESS` carry `AUD-102` reserved comments; map index API & `PULSE_WILD` dead. |
| `S2-002` | `mud.h:952-958,5305-5328`; `db.c:71-145`; `save.c:47`; `tables.c:42-46`; `hashstr.c:46` | **ACCEPT** | Coordinate with `S03-011` (`AUD-303`). |
| `S2-003` | `tables.c:62-146,754-837` | **MERGE-DUP** → `S06-001..003` | Correct `~78` dormant count to 43 dormant + 1 helper (`~85` total rows). |
| `S2-004` | `mud.h:5681`; `tables.c:414,1131` | **MERGE-DUP** → `S07-005` | Exact duplicate of `S07-005` (`clans.c:917`). |
| `S2-005` | `player.c:150,523` | **ACCEPT** | Both `do_score` and `do_oldscore` print literal `"Lck: ??  Frc: ??"`. |
| `S2-006` | `mud.h:3180-3187`; `act_move.c:35-38,67-106` | **ACCEPT-WITH-CORRECTION** | Table at `act_move.c:88` is `sect_types[]` (not `sect_names2`). Expanded via `V1-002`. |
| `S2-007` | `mud.h:298-333` | **ACCEPT** | Unconverted bitmasks remain alongside `FLAG_SET`. |
| `S2-008` | `mud.h:1042-1049` | **MERGE-DUP** → `S03-010` | Exact subset of `S03-010`. |
| `S2-009` | `mud.h:1889-1901,5179-5191` | **ACCEPT** | Zero references to `trackers`, `destin`, `ship_data::next_in_spaceobject`, `tracker_data` in `src/*.c`. |
| `S2-010` | `mud.h:3150-3166,3201-3206` | **ACCEPT-WITH-CORRECTION** | **Reject `WEAR_RESERVED=24`** (`AUD-168` ABI guard); keep `EX_SWIM`/`EX_RES1..4`. |
| `S2-011` | `mud.h:3411,3580,3698,3702,3784`; `db.c:1286,1586`; `olc2.c:5490,5676` | **ACCEPT** | Also note `olc2.c:5490,5676` copies `mobthac0`. |
| `S2-012` | `mud.h:5214,5305,5325,6074,6083,6140,6790,6807,6850,6875,7104-7105` | **ACCEPT** | All 9 dead/duplicate declarations verified verbatim. |
| `S2-013` | `mud.h:3444,3773`; `db.c:1315-1342,1544-1587,2922-2950,6725-6752,6836-6896` | **ACCEPT** | Absorbs `S4-002` and `S4-005` in synthesis. |
| `S2-014` | `mud.h:3951-3953`; `db.c:2440-2557,2796-2799,7063-7065`; `shops.c:629-649,735,941-978`; `build.c:8193,8495` | **ACCEPT** | Absorbs `S4-009`; expanded to include `shops.c` `ITEM_CARGO` & `build.c:do_aset`/`do_astat`. |
| `S2-015` | `db.c:505,7062,7066,8051-8054` | **ACCEPT** | Empty `tail_chain()`, fake pipe log, duplicate `RANGES` branch verified. |
| `S2-016` | `db.c:7354-7420`; `tables.c:481,727,1187,1368`; `system/commands.dat` | **ACCEPT** | Confirmed absent from `commands.dat`. |
| `S2-017` | `mud.h:3707,3817`; `save.c:727-1179,1479-2809` | **ACCEPT** | Confirmed absent from `save.c` (`rg` found only `obj->weight`). |
| `S2-018` | `save.c:594-597,1831,1940,2091,2128,2811-2815`; `db.c:3752` | **ACCEPT** | All 4 `fprintf(stderr, "DEBUG: ...")` lines, `call_to_stop()`, and no-op `set_alarm()` verified. |
| `S2-019` | `save.c:68-69,3416-3460` | **ACCEPT** | Zero callers; `read_char_mobile` discards `fread_mobile` pointer. |
| `S2-020` | `tables.c:57,1430,1516,1542,1569,1630` | **ACCEPT** | `SKILL_MAX` exposed in `skill_tname[]` and direct `fopen(..., "w")` savers verified. |
| `S2-021` | `const.c:551-610`; `mud.h:5209-5210` | **ACCEPT** | Zero callers in `src/*.c`. |
| `S2-022` | `const.c:300,316,318-348` | **ACCEPT** | `43 "Gand-NPC"`, `59 "Noghri-NPC"`, and `r60..r90` verified (`AUD-243` index-stability note applies). |
| `S2-023` | `const.c:111-161`; `mud.h:1395` | **ACCEPT** | Dug/Gran→`LANG_HUTT`, Selonian→`LANG_COMMON`, 8 droids→`LANG_BINARY`, Firrerreo `+1000` vs `+1500` comment verified. |
| `S2-024` | `const.c:27-34,664-709` | **ACCEPT** | Duplicate `"stab"`, commented `attack_table[13]`, dead `AM..AA`/`SLOT`/`LI` macros verified. |
| `S2-025` | `player.c:105-124,1118-1119` | **ACCEPT** | `"test"` branch and preset-prompt TODO comment verified. |
| `S2-026` | `player.c:76-104,160,285-306,534-616,699` | **ACCEPT** | `FORCE_ABILITY > 1`, `do_oldscore` field parity, and duplicate language loop verified. |

### 3.2 Shard 03 (`03-net-proto-comms` — `S03-001`..`S03-016`)
| ID | Anchors Verified | Verdict | Notes |
|---|---|---|---|
| `S03-001` | `boards/boards.txt:1`; `boards.c:1455-1491` | **ACCEPT** | `boards.txt` contains only `$`. |
| `S03-002` | `act_comm.c:82-185,1037-1064` | **ACCEPT** | `CHANNEL_MUSIC` and `CHANNEL_QUEST` missing from `channel_table[]`. |
| `S03-003` | `act_comm.c:3017-3022` | **ACCEPT** | Coordinate with `S07-016` (`act_info.c:do_channels`). |
| `S03-004` | `boards.c:530-589,663,694` | **ACCEPT** | Mail list stub, `IS_MAIL` vote gap, `>` vs `>=` verified. |
| `S03-005` | `boards.c:1676-1685` | **ACCEPT** | `do_bstat` omits `extra_removers`. |
| `S03-006` | `gmcp.c:39-64,111-121,287-298,896,920` | **ACCEPT** | 5 `Core.*` modules, minimal `Room.Info`, commented cache calls verified. |
| `S03-007` | `comm.c:1515-1639,1894-1965,2086-2146` | **ACCEPT** | `TELOPT_MSSP` missing in `telopt()`/`is_known_telopt()`, dead `TS_DO` arms, write-only TTYPE flags verified. |
| `S03-008` | `comm.c:1251,6244-6255,7066-7151` | **ACCEPT** | Hourly `player_count` and hardcoded MSSP literals verified. |
| `S03-009` | `comm.c:6259-6262,6308-6311` | **ACCEPT** | `../bin/scripts/{whocount.pl,daily.sh}` absent from `bin/`. |
| `S03-010` | `comm.c:4068-4111`; `mud.h:1043-1048` | **ACCEPT** | Absorbs `S2-008` (`CON_*` states). |
| `S03-011` | `comm.c:645-653,1083-1096,2319,3323,5567,5578,6611` | **ACCEPT** | `d->hostip` NULL defect extended via `V1-003` (`act_wiz.c:4173`). |
| `S03-012` | `act_comm.c:2022-2071`; `system/` | **ACCEPT** | `system/mudrip.rip` verified missing (`system/mudtitle.rip` exists). |
| `S03-013` | `act_comm.c:1817-1825,1859-1866,2927-2937` | **ACCEPT** | Stale `cast identify` text and commented blocks verified. |
| `S03-014` | `interp.c:103,275,308-361,459-504,754-773` | **ACCEPT** | `SUB_CRAFT_MENU` uses raw `argument` pre-trim/pipe/target; `check_alias` precedes `OlcInterpretStage::LATE`. |
| `S03-015` | `comments.c:169-170,188,234,374,414-433,445` | **ACCEPT** | Offline rejection, missing `stop_editing`, `#ifdef NOTDEFD` verified. |
| `S03-016` | `id.c:214,273-275,340-361` | **ACCEPT** | `(void)system;` discard and commented `workaround()` verified. |

### 3.3 Shard 04 (`04-olc-craft-build` — `S4-001`..`S4-027`)
| ID | Anchors Verified | Verdict | Notes |
|---|---|---|---|
| `S4-001` | `olc.c:1671`; `olc2.c:9001`; `build.c:8240` | **ACCEPT** | 5 of 14 entity domains covered by OLC2. |
| `S4-002` | `olc2.c:471,5929`; `build.c:1965,7243`; `db.c:1317` | **MERGE-DUP** → `S2-013` | `pMobIndex->perm_frc` OLC2/DB persistence gap. |
| `S4-003` | `olc2.c:480-483`; `mud.h:3389-3451` | **ACCEPT** | `force`/`move`/`carry_weight` lack `MOB_INDEX_DATA` backing. |
| `S4-004` | `build.c:7198-7209`; `db.c:1315` | **ACCEPT** | `'Z'` complexmob check omits `saving_*` and RIS bitsets. |
| `S4-005` | `olc2.c:391,3651`; `build.c:7300`; `db.c:1544` | **MERGE-DUP** → `S2-013` | `pObjIndex->level` OLC2/DB persistence gap. |
| `S4-006` | `olc2.c:359-420`; `build.c:3566,4019,4495` | **ACCEPT** | Verified `oedit` vs `do_oset` asymmetry. |
| `S4-007` | `olc2.c:840-844`; `mud.h:2697`; `build.c:331-335` | **ACCEPT** | 5 resource types missing in `g_olc_item_value_info`; cross-linked to `V1-001`. |
| `S4-008` | `olc2.c:328-357`; `build.c:7409`; `db.c:2037` | **ACCEPT** | `home_generation` omitted in `redit2`/`do_redit`. |
| `S4-009` | `build.c:7190`; `db.c:2440-2557` | **REJECT** *(`db.c` premise)* + **MERGE**→`S2-014` | `db.c:2440-2557` loaders are commented out (`/* Replaced by new cargo system - DV 3-24-04 */`). |
| `S4-010` | `olc2.c:884-886,3192-3194`; `olc.c:1525` | **ACCEPT** | Commented `fold_area` in room/proto-object save vs `"Changes saved."`. |
| `S4-011` | `olc2.c:2669,3223,4569,6046` | **ACCEPT** | Unreachable room help, empty `object_olc_after_revert`, duplicate mob revert msg. |
| `S4-012` | `olc2.c:6067,6071,6746,6872,7280,7330` | **ACCEPT** | Missing `olc_is_direction_alias` in `medit`/`shopset`/`cfedit`; duplicate `revert` at `7330`. |
| `S4-013` | `olc2.c:9216,9325,9427,9467` | **ACCEPT** | Missing concurrent editor lock outside `cfedit`, `strtoi` keeper `0`, dead `arg2`. |
| `S4-014` | `olc.c:246,1703-1713`; `olc2.c:268-289`; `olc.h:1150` | **ACCEPT** | Verified all 3 flag/arg inconsistencies. |
| `S4-015` | `olc.h:1807,1817-1855`; `olc2.c:6980-7019` | **ACCEPT** | Commented `CRAFT_INLINE` and missing 4 repair fields + unclosed `[` in `olc_show_shop`. |
| `S4-016` | `olc2.c:8750-8785,8887-8961`; `craft.c:2279-2418` | **ACCEPT** | Hidden `item_vnum`/`disabled`/`blocked_wear_flags` and missing validation on slot `add`. |
| `S4-017` | `craft.h:38-42` | **ACCEPT** | Unused `CraftAffectTarget` enum. |
| `S4-018` | `craft.c:2671,2720` | **ACCEPT** | `craft_cmd_name` and `craft_cmd_set` omit `smash_tilde`. |
| `S4-019` | `craft.c:1609-1613`; `craft_recipes.dat:1-22,456-466` | **ACCEPT** | Missing `BlockedWearFlag` exclusions and silent `ITEM_WEAR_BODY` fallback. |
| `S4-020` | `craft.c:2976-3016,3088,3258,3279-3332`; `fight.c:269-274`; `interp.c:442` | **ACCEPT-WITH-CORRECTION** | `fight.c:269-274` restores `tempsub` on normal timer completion; all other 4 issues confirmed. |
| `S4-021` | `craft.c:697-786,1931-2067,2171-2272` | **ACCEPT** | UX display/lookup mismatch, silent invalid `Gsn`→`-1`, 2/18 hardcoded fallback. |
| `S4-022` | `craft_recipes.dat:98,500-559`; `limbo.are:1153`; `newacad.are:793` | **ACCEPT** | Shared `#61` / academy `#10432`/`#10433` prototypes (`AUD-021`) + 9 missing help topics. |
| `S4-023` | `build.c:1822-1842,3506-3520,4586-4602,5064-5099,5398-5539,5832-5848` | **ACCEPT** | Dead `SUB_REPEATCMD` and uncalled `ex_*` handlers verified. |
| `S4-024` | `build.c:4665-4674` | **ACCEPT** | `do_rset sector` assigns `strtoi(arg3)` with zero range check. |
| `S4-025` | `build.c:1960,2245,2614,3280,4242,4495,5263,5348,8257,8320` | **ACCEPT** | Shifted `0..13` sector help and mismatched diagnostics verified. |
| `S4-026` | `area/help.are:1729,1755,8218`; `olc.c:1703`; `olc2.c:9001` | **ACCEPT** | Missing OLC2 help topics and `BUILD3`/`BUILD4`/`OLC` drift. |
| `S4-027` | `tests/e2e/tiers/tier2_f10_18.py:417`; `tests/e2e/manifest.py:221` | **ACCEPT** | Missing regression coverage and excluded `T2-F12-04`. |

### 3.4 Shard 05 (`05-world-mprog-wiz` — `STUB-S05-001`..`STUB-S05-016`)
| ID | Anchors Verified | Verdict | Notes |
|---|---|---|---|
| `STUB-S05-001` | `act_wiz.c:1879-1973` | **ACCEPT** | 95-line `#if 0` legacy `do_owhere`. |
| `STUB-S05-002` | `update.c:1316-1331,2420,2431,2631-2817` | **ACCEPT** | `#if 0` `reboot_check` and stale comments verified. |
| `STUB-S05-003` | `update.c:2057-2081` | **ACCEPT** | Dead `#ifdef UNDEFD` loop in `aggr_update`. |
| `STUB-S05-004` | `mud_prog.c:208-218,230-242,2495-2509` | **ACCEPT** | Dead `#ifdef` and commented `oprog_act_trigger` verified. |
| `STUB-S05-005` | `handler.c:3382-3384`; `comm.c:4233`; `mud.h:6705` | **ACCEPT** | Empty `name_stamp_stats()` still declared and called. |
| `STUB-S05-006` | `handler.c:2901-2905` | **ACCEPT** | Obsolete `affect_bit_name_obs()` returning `""`. |
| `STUB-S05-007` | `handler.c:949,2859`; `mud.h:3019`; `build.c:381` | **ACCEPT** | `APPLY_PALM` (`AUD-320`) inert no-op still authorable in `a_types`. |
| `STUB-S05-008` | `update.c:101-331`; `comm.c:3914-3974`; `act_info.c:4601,4724`; `mud.h:1306` | **ACCEPT** | `COMMANDO_ABILITY` offered in chargen, skipped in `max_level()` (clamped to `1`) and `skills.dat`. |
| `STUB-S05-009` | `update.c:406-500,611-731,1440-1452` | **ACCEPT** | Reconcile `Remove` vs `S07-002` `Restore` under one design decision. |
| `STUB-S05-010` | `mud_prog.c:889-890`; `area/help.are:5727` | **ACCEPT** | Hardcoded `return FALSE;` for `norecall`; coordinate with `S06-014`. |
| `STUB-S05-011` | `mud_comm.c:48-82`; `mud.h:7150-7151`; `db.c:5727-5728` | **ACCEPT** | `RANDIW_PROG`/`SPEECHIW_PROG` omitted from `mprog_type_to_name` and triggers. |
| `STUB-S05-012` | `reset.c:2300` | **ACCEPT** | `place_reset` rejects `'B'` (`!strchr("DROMGEPTH", letter)`). |
| `STUB-S05-013` | `mapper.c:46,115`; `area/space.are:2099`; `db.c:1691`; `skills.dat:993` | **ACCEPT** | `device->value[3] != 52` rejects `#32232` (`value[3] = 53` → `slot_lookup(53)` `"know essence"`). |
| `STUB-S05-014` | `grub.c:1149-1165` | **ACCEPT** | `system/grub.dat` absent from `system/` and hardcoded SMAUG tables verified. |
| `STUB-S05-015` | `grub.c:218-257,367-392`; `mud.h:2678` | **ACCEPT** | `go_otype_to_disp` maps 36/104 types; `go_accum_aff` omits `APPLY_CHA`/`APPLY_MOVE`. |
| `STUB-S05-016` | `grub.c:1364-1380,1513-1559,1602-1685` | **ACCEPT** | `xxxobxxx` debug scaffold and unguarded `mm` snoop clone verified. |

### 3.5 Shard 06 (`06-combat-force-skills` — `S06-001`..`S06-035`)
| ID | Anchors Verified | Verdict | Notes |
|---|---|---|---|
| `S06-001` | `magic.c:1791..5991` (28 spells) | **ACCEPT** | Absorbs `S2-003` (`AUD-302` fantasy spells). |
| `S06-002` | `magic.c:2342..5905` (15 spells); `skills.dat` | **ACCEPT** | `"You fail to breathe."` typo at `magic.c:4560` verified. |
| `S06-003` | `magic.c:1980,1995` | **ACCEPT** | `spell_cause_critical` only called by `spell_cause_critical_no_fighting`. |
| `S06-004` | `magic.c:2469-2473` | **ACCEPT** | `"You can't do that... yet."` on `!IS_NPC(victim)`. |
| `S06-005` | `magic.c:889`; `skills.dat:609,1151` | **ACCEPT** | `constexpr bool require_spell_components = false;` verified. |
| `S06-006` | `magic.c:450-463,1471` | **ACCEPT** | Commented `say_spell` no-op and call site. |
| `S06-007` | `magic.c:103-106` | **ACCEPT** | `personal_lookup` returns `-1`. |
| `S06-008` | `magic.c:5197-5200,5283-5315` | **ACCEPT** | Unimplemented `SA_*` arms returning `rNONE`. |
| `S06-009` | `magic.c:5400-5403` | **ACCEPT** | `vnum == 0` returns `rNONE` instead of `rSPELL_FAILED`. |
| `S06-010` | `magic.c:1824-1828,3441-3445` | **ACCEPT** | Both `if`/`else` branches assign `tmp = level;`. |
| `S06-011` | `skills.c:623,1021-1024` | **ACCEPT** | Empty `if (!str_cmp(arg2, "adept")) return;` verified. |
| `S06-012` | `skills.c:4027-4030` | **ACCEPT** | `check_illegal_psteal` returns `FALSE` unconditionally. |
| `S06-013` | `skills.c:1316-1319` | **ACCEPT** | Empty `learn_from_failure` body (`AUD-309`). |
| `S06-014` | `skills.c:3027-3031` | **ACCEPT** | Commented `ROOM_NO_RECALL` check in `do_recall`. |
| `S06-015` | `skills.c:4263-4274`; `commands.dat:4163`; `skills.dat:2763` | **ACCEPT** | Early guard rejects `ITEM_BOOK` before inner `ITEM_BOOK` check; Level 105 & `spell_null` verified. |
| `S06-016` | `swskills.c:3013-3055` | **ACCEPT** | Silent `POS_STUNNED` return after alignment/lag + `IS_NPC` mismatch with `aff_paralysis`. |
| `S06-017` | `swskills.c:594-636`; `skills.dat:1581,1644` | **ACCEPT** | Shared `do_disguise` ignores `ITEM_DISGUISE` and hardcodes `gsn_disguise`. |
| `S06-018` | `swskills.c:1715-1725` | **REJECT** *(code claim)* | `SHIP_DISABLED` branch (`1721`) is reachable and intentional; retain only missing `improve_module` help note under doc parity. |
| `S06-019` | `fight.c:2164-2168`; `mud_prog.c:2110` | **ACCEPT** | Empty `death_cry` stub and call site verified. |
| `S06-020` | `fight.c:803-830,1429,1440`; `mud.h:2338-2396`; `skills.c:3269,3320,3812`; `update.c:2198` | **ACCEPT** | 28/32 `ATCK_*` and 18/22 `DFND_*` flags have zero runtime dispatch. |
| `S06-021` | `fight.c:1152-1166`; `mud.h:2295` | **ACCEPT** | `AFF_ICESHIELD` omitted and lines `1158-1159` duplicate `1155-1156`. |
| `S06-022` | `fight.c:1016-1026`; `update.c:1661` | **ACCEPT** | `WEAPON_VIBRO_AXE` omitted from melee battery penalty. |
| `S06-023` | `fight.c:1735-1738,2397-2407,2458-2497` | **ACCEPT** | Unreachable `!victim`, empty `!npcvict`, commented legacy kill block verified. |
| `S06-024` | `fight.c:2300-2305` | **ACCEPT** | Coordinate with `S07-001` (`AUD-220`). |
| `S06-025` | `special.c:140-142` | **ACCEPT** | Empty `{ return FALSE; }` stub; coordinate with `S07-001`. |
| `S06-026` | `special.c:29-47,728-746,906-933` | **ACCEPT** | 13 zero macros, nonexistent `29108`/`21148`/`21149`, missing `PLANET_CORUSCANT` in `spec_police` verified. |
| `S06-027` | `special.c:501-512,585-589` | **ACCEPT** | Missing `in_room` guard and `obj->value[2] = 0` bug verified. |
| `S06-028` | `special.c:1350-1361` | **ACCEPT** | Commented `spec_random_pop` block verified. |
| `S06-029` | `skills.dat:2387,2775`; `commands.dat:4097` | **ACCEPT** | JSONL `S06-029` (omitted in MD): `punch`/`stun` wiring mismatch verified. |
| `S06-030` | `skills.dat:1824,3281-3329` | **ACCEPT** | JSONL `S06-030` (numbered `S06-031` in MD): 6 inert rows verified. |
| `S06-031` | `skills.dat:2999,3056,3094,3131,3159` | **ACCEPT** | JSONL `S06-031` (MD `S06-032`): 5 Tongue entries with `Code spell_smaug` verified. |
| `S06-032` | `skills.dat:26,87,1747,2131,2590` | **ACCEPT** | JSONL `S06-032` (MD `S06-033`): 5 mortal-gated skills verified. |
| `S06-033` | `skills.dat:1596,2763` | **ACCEPT-WITH-CORRECTION** | JSONL `S06-033` (MD `S06-034`): `study` (`2763`) overlaps `S06-015`; `cutdoor` (`1596`) verified. |
| `S06-034` | `herbs.dat:1-15`; `area/` | **ACCEPT** | JSONL `S06-034` (MD `S06-035`): 0 `ITEM_PIPE`/`ITEM_HERB`/`ITEM_HERB_CON` in `area/`, `pipeweed` incomplete. |
| `S06-035` | `skills.dat:172-193` | **ACCEPT-WITH-CORRECTION** | JSONL `S06-035` (omitted in MD): `Flags 512` is `SP_MINOR` (`mud.h:2572,2580`), not unused bit 9; `create fire` naming drift confirmed. |

### 3.6 Shard 07 (`07-gameplay-econ-clans` — `S07-001`..`S07-020`)
| ID | Anchors Verified | Verdict | Notes |
|---|---|---|---|
| `S07-001` | `misc.c:4188-4193,4287-4445` | **ACCEPT** | `AUD-220` disabled `aquest request` & incomplete `generate_quest` verified. |
| `S07-002` | `misc.c:1542-1575,1631-1680` | **ACCEPT** | Coordinate `Restore` vs `STUB-S05-009` `Remove`. |
| `S07-003` | `misc.c:1070-1071,1447,1474` | **ACCEPT** | Missing `case ITEM_BLOOD:` in `do_drink` and duplicate `ITEM_CORPSE_NPC` in `do_fill`. |
| `S07-004` | `misc.c:1255-1257,2875-2876` | **ACCEPT** | `"You can't do that... yet."` and silent `case ITEM_PIPE: return;` verified. |
| `S07-005` | `clans.c:917-921`; `mud.h:5681`; `tables.c:414,1131` | **ACCEPT** | Absorbs `S2-004`. |
| `S07-006` | `clans.c:1053,3095-3132` | **ACCEPT** | `do_outcast` checks `"outcast"`, omitted from `empower_table[]`. |
| `S07-007` | `clans.c:1673-1701,3508-3538,3730-3768` | **ACCEPT** | Disk `.mem` leak on delete, duplicate `CLAN_PLAIN` arm, `do_showplanet` omissions verified. |
| `S07-008` | `clans.c:41-48`; `mud_prog.c:952`; `act_wiz.c:5695`; `db.c:6398` | **ACCEPT** | `first_senator`/`first_guard` never populated or serialized. |
| `S07-009` | `clans/clan.lst`, `empire.clan`, `hunters-guild.clan` | **ACCEPT** | Both `.clan` files lack `Enlist1`/`Enlist2`/`Leader`/`Storeroom`/`Board`. |
| `S07-010` | `act_obj.c:3016-3023,3248-3286` | **ACCEPT** | 8-type allowlist (`/* insert any more item types here... */`) and `ITEM_ARMOR`-only inspect. |
| `S07-011` | `act_obj.c:1670-1695,2278-2288` | **ACCEPT** | `ITEM_LIGHT` before `bit == -1`; `ITEM_HOLD` skips omit wands/staves/scrolls/ammo/battery/bolt. |
| `S07-012` | `act_move.c:617,999,1188-1189` | **ACCEPT** | Dead `brief` branch and exit-trap comment verified. |
| `S07-013` | `shops.c:1421-1439,1711-1729,1782,1835-1838` | **ACCEPT** | `fwrite_vendor` omits `Description`; empty `'L'`/`'N'`; `do_shops` omits repair hours/types. |
| `S07-014` | `krearena.c:415,540-542,955-956` | **ACCEPT** | Silent `do_accept` return, `%.60d`, `if (1==1)` verified. |
| `S07-015` | `bounty.c:39-40,244-251,530-543`; `mud.h:5331-5332` | **ACCEPT-WITH-CORRECTION** | Line `534` *does* emit recovery error; empty args/miss/success are silent. Unused `first_bounty` & hardcoded names verified. |
| `S07-016` | `act_info.c:3814-3935,3970-4145` | **ACCEPT** | `PLR_NICE` hidden in `do_config`; `do_channels` `guild`/`order`/`newbieasst`/`-all` verified. |
| `S07-017` | `act_info.c:2744-2750,2783-2786,4585-4590` | **ACCEPT-WITH-CORRECTION** | Flag `needs_design_confirm: true` on `do_who` because `do_disguise` (`S06-017`) uses `pcdata->title` to hide real name below `ch->top_level`. |
| `S07-018` | `trivia.c:92`; `commands.dat:4330-4384` | **ACCEPT** | All 7 trivia commands lack `help.are` topics. |
| `S07-019` | `commands.dat` / `help.are` (27 commands) | **ACCEPT** | Confirmed via `command_skill_help_matrix.json` (plus `improve_module` from `S06-018`). |
| `S07-020` | `misc.c:4283`; `shops.c:1328`; `help.are` | **ACCEPT** | `HELP QUEST` redirect and `REPAIRSET`/`REPAIRSHOPS`/`SHOPVALUES` drift. |

---

## 4. Cross-Shard Seam Audit & Net-New Findings (`V1-001`..`V1-004`)

### Seam 1: `src/olc2.c` (S4) ↔ `src/db.c` & `src/save.c` (S2)
- Verified that OLC2 `medit` (`numattacks`, `hitplus`, `damplus`, `defposition`, `height`, `weight`, `vip_flags`) IS persisted via `MOB_INDEX_DATA` (`build.c:fold_area_file` + `db.c:load_mobiles`) — confirming those 7 AST flags in `struct_field_persistence_matrix.json` are false positives on `CHAR_DATA`.
- Verified true OLC2↔DB persistence gaps: `MOB_INDEX_DATA::perm_frc` (`S2-013`/`S4-002`), `OBJ_INDEX_DATA::level` (`S2-013`/`S4-005`), `medit` non-prototype `force`/`move`/`carry_weight` (`S4-003`), `fold_area_file` `'Z'` missing `saving_*`/RIS (`S4-004`), `save.c` missing `whoCloak`/`blaster_setting`/PC `height`/`weight` (`S2-017`), and `area_data` cargo arrays (`S2-014`/`S4-009`).

### Seam 2: `src/mud.h` Enums/Flags (S2) ↔ `src/handler.c` (S5) / `src/magic.c` (S6) / `src/act_obj.c` & `src/act_move.c` (S7)
- **`V1-001` (`High`, `UNWIRED-ORPHAN`, `Remove`, `needs_design_confirm: true`):** [mud.h:2697,2701-2882](file:///d:/SWRIPMUD/src/mud.h#L2701-L2882) declares an entire unimplemented Resource/Gathering taxonomy (`ITEM_RESOURCE`..`ITEM_SALVAGE`, 80+ `RESCLASS_*`/`RESRARITY_*`/`RST_*` constants, `RST_IS_*` macros, and undefined `extern const flag_name resource_class_names[]`, `resource_rarity_names[]`, `resource_subtype_names[]`). Zero `.c` gameplay files or `craft_recipes.dat` entries reference any of them (`S4-007` saw only the missing `olc2.c` table rows).
- **`V1-002` (`High`, `ENUM-SWITCH-GAP`, `Implement`):** Extends `S2-006` across S2/S5/S6/S7/S8: `sent_total[SECT_MAX]` and `room_sents[SECT_MAX][26]` ([act_move.c:109-209](file:///d:/SWRIPMUD/src/act_move.c#L109-L209)) supply only 14 legacy rows for `SECT_MAX = 23` (shifted onto wrong sectors and zeroed for `14..22`); `SECT_OCEAN` (`11`) is omitted from boat/drowning checks ([act_move.c:806](file:///d:/SWRIPMUD/src/act_move.c#L806), [update.c:1978](file:///d:/SWRIPMUD/src/update.c#L1978), [space.c:10796](file:///d:/SWRIPMUD/src/space.c#L10796)); and `do_scan` (`skills.c:4118`), `do_dig` (`skills.c:1564`), `do_bury` (`act_obj.c:2521`), and `do_mine` (`swskills.c:693`) omit all 9 new sectors (`SECT_SPACE`, `SECT_WORLDCITY`, `SECT_INDUSTRIAL`, `SECT_OCEAN`, `SECT_WASTELAND`, `SECT_FROZEN`, `SECT_SWAMP`, `SECT_JUNGLE`, `SECT_LAVA`).
- **`V1-004` (`Medium`, `ENUM-SWITCH-GAP`, `Remove`, `needs_design_confirm: true`):** Cross-referencing all 103 `item_types` in [mud.h:2678-2698](file:///d:/SWRIPMUD/src/mud.h#L2678-L2698) against all gameplay `.c` files and `system/craft_recipes.dat` identifies **23** declared types with zero gameplay consumers (`ITEM_STUNGRENADE`, `ITEM_TRACKINGDEVICE`, `ITEM_MAGNET`, `ITEM_GOVERNMENT`, `ITEM_FUEL`, `ITEM_LOCKPICK`, `ITEM_NOTE`, `ITEM_PEN`, `ITEM_PAPER`, `ITEM_MAP`, `ITEM_DIAL`, `ITEM_FIREWEAPON`, `ITEM_MISSILE`, `ITEM_OLDTRAP`, `ITEM_INCENSE`, `ITEM_RUNE`, `ITEM_RUNEPOUCH`, `ITEM_MATCH`, `ITEM_SPIKE`, `ITEM_DISEASE`, `ITEM_SHORT_BOW`, `ITEM_LONG_BOW`, `ITEM_QUIVER`).

### Seam 3: `src/interp.c` & `src/comm.c` (S3) ↔ `src/olc.c` / `src/olc2.c` (S4) / `src/act_wiz.c` (S5)
- **`V1-003` (`High`, `PARTIAL-MIGRATION`, `Implement`):** `new_descriptor()` ([comm.c:1050-1105](file:///d:/SWRIPMUD/src/comm.c#L1050-L1105)) never populates `dnew->hostip` (leaving it `NULL`), while `do_users()` ([act_wiz.c:4173](file:///d:/SWRIPMUD/src/act_wiz.c#L4173)) passes `td->hostip` unchecked to `str_printf("%s@%s", ..., td->hostip)`.
- Verified `close_area()` ([act_wiz.c:5518-5992](file:///d:/SWRIPMUD/src/act_wiz.c#L5518-L5992)) *does* invoke `olc_invalidate_target()` and `invalidate_mprog_editors()` across all destroyed rooms, extradescs, mobiles, shops, objects, and areas, and `check_playing()` ([comm.c:4700-4723](file:///d:/SWRIPMUD/src/comm.c#L4700-L4723)) safely resets `CON_EDITING` on reconnect when `olc_abort_descriptor()` clears `ch->editor` / `ch->substate`.
