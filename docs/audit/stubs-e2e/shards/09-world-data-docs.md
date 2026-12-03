# Shard 09 Audit Report: World Data, Help, System Config, Player/God Files & Docs

**Scope:** Exclusive audit of `area/*` (40 active areas + `XFSCoolony.are` + `area.lst` + `shutdown.txt`), remaining `system/*` (15 files excluding `craft_recipes.dat`, `skills.dat`, `herbs.dat`), `gods/*` (`gods/Darrik`), `player/*` (`player/d/Darrik`), `doc/*` (29 files including `doc/mudprogs/*`), and `README.md` (**90 files total**).  
**Companion Machine Ledger:** [09-world-data-docs.jsonl](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/shards/09-world-data-docs.jsonl) (**41** verified findings `S09-001`..`S09-041`, **0** deferrals).

---

## Executive Summary & Counts

| Dimension | Breakdown |
| :--- | :--- |
| **Total Findings** | **41** (`S09-001`..`S09-041`) |
| **By Origin** | `PREVIOUSLY-DEFERRED`: **26**, `NEW`: **11**, `PARTIAL-FIX`: **4**, `REGRESSED`: **0** |
| **By Detection Class** | `WORLD-DATA-STUB`: **32**, `DOC-BUILD-DRIFT`: **4**, `EMPTY-NOOP`: **3**, `PARTIAL-MIGRATION`: **1**, `UNWIRED-ORPHAN`: **1** |
| **By Recommended Action** | `Restore`: **20**, `Remove`: **12**, `Implement`: **6**, `Wire`: **3** (**0** `Defer`) |
| **By Impact** | `High`: **4**, `Medium`: **19**, `Low`: **18** |
| **Design Confirmations** | `needs_design_confirm: true`: **33**, `false`: **8** |

### Key Highlights
- **Zero Production Edits:** Verified clean working tree across all owned directories; `area/shutdown.txt` (`0` bytes) and Officer's Lounge (`area/omni_complex:150-154`, `#126` at `:565-575`) are verified resolved.
- **High-Impact World & Script Defects Found (`NEW`):**
  - **`S09-032` (`hunters.guild:232`):** Receptionist `M#6602` (`> act_prog gives~`) executes an unconditional `drop 100000000 credits` on every give trigger; additionally `corus.pt2:487` (`M#10247`) is missing an `endif` and `quarren.are:191-197` (`M#6807`) has a stray extra `endif`.
  - **`S09-029` (8 Disconnected Areas):** `monument.plaza` (100 rooms, 3 one-way exits OUT to `coruscant_streets`, 0 IN), `darkhand` (100 rooms, holds the Wave 4-approved Captain Harlef `#613` courier target), `hoth.are` (44 rooms), `dagobah` + `jediroom.are` (93 rooms), `mc90` (100 rooms), `questmaze.are` (200 rooms), `xfscolony.are` (72 rooms), and `hunters.guild` (45 rooms, reachable only via `mall #7399` builder room) have no mortal entry path from the active planet/space/street graph.
  - **`S09-030` & `S09-031` (Silenced & Empty MUDProgs):** 6 MUDProgs normalized to `0%` chance (`> *_prog 0~`) in `41caf0e` silently disable valid NPC/room triggers, and 18 MUDProgs have empty bodies or empty trigger keywords.
  - **`S09-035`..`S09-038` (`area/help.are` Parity):** 141 live commands and 57 live skills/tongues lack help topics; 44 help topics reference retired/missing commands or stale OLC/flag docs; 41 topics are completely empty and 4 state `"not implemented"` / `"under construction"`.

---

## 1. Re-Audit of `AUD-092` & `AUD-246` (Zero Deferrals)

### 1.1 `AUD-092`: `area/XFSCoolony.are` vs `area/xfscolony.are`
- **`S09-001` (`Remove`, `High`, `Wave S1`, `S`, `needs_design_confirm: false`):** [XFSCoolony.are](file:///d:/SWRIPMUD/area/XFSCoolony.are#L1-L824) (`#AREA {PROTO} Darrik's area in progress~`) defines 71 mostly empty rooms (`#1800`–`#1870`), 0 mobiles, and 0 objects, and is omitted from [area.lst](file:///d:/SWRIPMUD/area/area.lst#L40) to prevent the `exit(1)` collision on `#1800` with active [xfscolony.are](file:///d:/SWRIPMUD/area/xfscolony.are#L1-L1431). **Fix spec:** Delete `area/XFSCoolony.are` permanently.

### 1.2 `AUD-246` Batch A — 8 `if rand(0)` Disabled Quest/Service Scripts

| ID | Anchor | Former Condition | Action | Concrete Fix Spec (`needs_design_confirm: true`) |
| :--- | :--- | :--- | :--- | :--- |
| `S09-002` | [Ryloth.are:116](file:///d:/SWRIPMUD/area/Ryloth.are#L116-L136) (`M#822`) | `ovnuminv(24611) == 1` | `Remove` | Remove duplicate Hapes jewels `if rand(0)` branch (`:116-124`) & `speech_prog p queen~` (`:128-136`) on Koh'shak, consolidating the Hapes mission on Kuat `M#23094` (`S09-008`). |
| `S09-003` | [Ryloth.are:419](file:///d:/SWRIPMUD/area/Ryloth.are#L419-L429) (`M#899`) | `ovnuminv(2100) >= 1` | `Restore` | Author `#2100` (`special ryll ale`, `ITEM_DRINK_CON`, `TAKE`), restore `ovnuminv(2100) >= 1`, consume 1 via `#10299`, pay 5,000 cr + 100k smuggling XP once, delete `:427` taunt. |
| `S09-004` | [corus.pt2:343](file:///d:/SWRIPMUD/area/corus.pt2#L343-L354) (`M#10209`) | `ovnuminv(24611) >= 1` | `Restore` | Author dedicated `#10219` (`the corpse of Locke`, `ITEM_TRASH`, `TAKE`) + Locke mobile/drop, bind `ovnuminv(10219) >= 1`, keep 5,000 cr + 5,000 bounty XP payout. |
| `S09-005` | [corus.pt2:533](file:///d:/SWRIPMUD/area/corus.pt2#L533-L544) (`M#10248`) | `ovnuminv(10598) >= 1` | `Restore` | Author `#10598` (`diskstolen stolen disk`) in `corellia.are` (matching job list `#10248` at [corus.pt2:782](file:///d:/SWRIPMUD/area/corus.pt2#L782)), reset on Corellia bandits, consume via `#10299`, pay 3,000 cr + 50,000 leadership XP. |
| `S09-006` | [hunters.guild:146](file:///d:/SWRIPMUD/area/hunters.guild#L146-L186) (`M#6602`) | `ovnuminv(11113) >= 1` | `Restore` | Author `#11113` (`corpse of Commander Willard`) + Willard mob, merge `:145` and live-capture `:175` into one `> act_prog Willard~`, delete duplicate `drop 10000 credits` (`:152`). |
| `S09-007` | [hunters.guild:222](file:///d:/SWRIPMUD/area/hunters.guild#L222-L233) (`M#6602`) | `ovnuminv(3202) >= 1` | `Restore` | Author `#3202` (proposed: `corpse of Wulgren` matching `#6617:545`) + target mob, restore `ovnuminv(3202) >= 1`, pay 15,000 cr + 16,000 XP, remove mismatched `drop 20000 credits` (`:228`). |
| `S09-008` | [kuatcity.are:288](file:///d:/SWRIPMUD/area/kuatcity.are#L288-L303) (`M#23094`) | `ovnuminv(24611) == 1` | `Restore` | Author `#24611` (`Queen Mother's royal jewels`, `ITEM_TREASURE`, `TAKE`) + vault/mob drop, restore `ovnuminv(24611) == 1`, pay 25,000 cr (or 250,000 cr) once after `#10299` purge. |
| `S09-009` | [mc90:89](file:///d:/SWRIPMUD/area/mc90#L89-L101) (`M#6703`) | `ovnuminv(21209) >= 1` | `Restore` | Author `#21209` (`package for MC90 Captain`) + issuer, restore `ovnuminv(21209) >= 1`, delete `drop 2500 credits` (`:93`), keep 2,500 cr + 100k XP; requires active MC90 ship link (`S09-029`). |

### 1.3 `AUD-246` Batch B — 6 Remaining Pending Interactions (Officer's Lounge Verified Resolved)
*(Verified resolved: Room `#126` at [omni_complex:565-575](file:///d:/SWRIPMUD/area/omni_complex#L565-L575) and `speech_prog Gerard MacManus` at [:150-154](file:///d:/SWRIPMUD/area/omni_complex#L150-L154).)*

- **`S09-010` (`Restore`, [omni_complex:145-148](file:///d:/SWRIPMUD/area/omni_complex#L145-L148)):** `speech_prog turkey~` spawns `#10313` ration instead of `#21016` turkey (`PARTIAL-FIX`). **Spec:** Author `#21016` (`roast turkey`, `ITEM_FOOD`, `TAKE`, value0=50) and restore `mpoload 21016` (or rename trigger to `speech_prog ration~`).
- **`S09-011` (`Remove`, [omni_complex:515-517](file:///d:/SWRIPMUD/area/omni_complex#L515-L517)):** Dead `speech_prog goober123goober ~` (`break` stub replacing `mpat gilito mpoload 22501`). **Spec:** Delete debug password trigger from `R#122`.
- **`S09-012` (`Remove`, [limbo.are:576-578](file:///d:/SWRIPMUD/area/limbo.are#L576-L578)):** Dead `speech_prog autopilot~` (`break` stub replacing `mpat 5991 autopilot`, where `#5991` is inactive `space/spacegarage.ship:54`). **Spec:** Delete dead trigger from `M#40` (or replace with upgrade dialog under `AUD-306`).
- **`S09-013` (`Remove`, [limbo.are:595-607](file:///d:/SWRIPMUD/area/limbo.are#L595-L607)):** Master Yoda `M#50` `act_prog package.~` checks `ovnuminv(10208)` (`package to diktat on corellia`), which is already owned by Corellian Diktat `M#10504` ([corellia.are:104-114](file:///d:/SWRIPMUD/area/corellia.are#L104-L114)). **Spec:** Remove mispaired trigger from `M#50`.
- **`S09-014` (`Remove`, [limbo.are:1475-1486](file:///d:/SWRIPMUD/area/limbo.are#L1475-L1486)):** Room `#10` (`Empty Apartment`) has invalid `if $n == isimm` ([mud_prog.c:387](file:///d:/SWRIPMUD/src/mud_prog.c#L387) syntax error) and `speech_prog 100~` ration test (`mpmload 329`). **Spec:** Remove test progs from `R#10` (or fix to `if isimmort($n)` and `speech_prog ration~`).
- **`S09-015` (`Restore`, [coruscant_streets:1097](file:///d:/SWRIPMUD/area/coruscant_streets#L1097-L1110)):** Masoc `M#425` checks `ovnumcarry(22502)` for a nonexistent package. **Spec:** Author `#22502` (`sealed package for Masoc`, `ITEM_TRASH`, `TAKE`) with reset/issuer, add `mpat 10299 mppurge` cleanup (`:1104`), keep 10,000 cr + 40,000 XP payout.

### 1.4 `AUD-246` Batch C — 33 `* Unavailable prototype:` Resets + Duplicate Comment

| ID | Area & Lines | Unavailable Resets | Action | Concrete Fix Spec (`needs_design_confirm: true` except `S09-024`) |
| :--- | :--- | :--- | :--- | :--- |
| `S09-016` | [corulag.are:4279,4285](file:///d:/SWRIPMUD/area/corulag.are#L4279-L4288) | `M 10104` in `#21849`; `G 28207` on `M#21808` | `Restore` | Author/map `#10104` (or use `#21809`) at `:4279`; author `#28207` (`formal dress cloak`) at `:4285` and uncomment. |
| `S09-017` | [honoghr:1620](file:///d:/SWRIPMUD/area/honoghr#L1614-L1625) | `E 28100` (wield) on `M#1010` in `#1020` | `Restore` | Substitute Noghri weapon `#1001` or `#53` (vibroblade) at `:1620` (or author `#28100`) and uncomment. |
| `S09-018` | [hunter.ships:1809-1811](file:///d:/SWRIPMUD/area/hunter.ships#L1809-L1811) | 3x `M 204` in `#6407` | `Restore` | Author shared guard `#204` (`shipboard security trooper`, lvl 15) and uncomment (or remove if unguarded). |
| `S09-019` | [hunters.guild:1338-1375](file:///d:/SWRIPMUD/area/hunters.guild#L1338-L1375) | 13 resets: 4x `M 204`, `G 5652`, `O 2205`, 5x `G 2222/9551/2218/2214/2220`, `O 2213` | `Restore` | Wire `#204`; author local guild objects (`#6620`–`#6627` or original IDs) for Salesman (`#6603`), Nurse (`#6631`), and Barkeep (`#6605`/`#6628`). |
| `S09-020` | [kashyyyk:1746](file:///d:/SWRIPMUD/area/kashyyyk#L1743-L1748) | `G 31522` on `M#28608` (`#28615`) | `Restore` | Author `#31522` (`travel ration stew`, `ITEM_FOOD`) or substitute `#10313` and uncomment. |
| `S09-021` | [mall:1764-1771](file:///d:/SWRIPMUD/area/mall#L1764-L1771) | 2x `M 204` (`#7300`), `O 21203` (`#7311`), `O 1454` (`#7388`) | `Restore` | Wire `#204`; author mall fixtures (`#7312`/`#7313` or `#21203`/`#1454`) and uncomment. |
| `S09-022` | [mosespa.are:1733-1759](file:///d:/SWRIPMUD/area/mosespa.are#L1733-L1760) | `G 28207` (`M#3305`), `G 31506` (`M#3307`), `G 24600` (`M#3301`) | `Restore` | Substitute `#10314` canteen for `#31506`, wire `#28207` (`S09-016`), author `#24600` pass/gear, uncomment all 3. |
| `S09-023` | [quarren.are:5494,5585-5597](file:///d:/SWRIPMUD/area/quarren.are#L5494-L5598) | `G 31522` (`M#6804`), 3x `O 21115` + `O 21116` (`#6930`–`#6932`) | `Restore` | Wire `#31522` (`S09-020`); author `#21115` (cell bench) + `#21116` (cell basin) and uncomment all 7 resets. |
| `S09-024` | [space.are:9773](file:///d:/SWRIPMUD/area/space.are#L9771-L9774) | `* Duplicate wield reset: E 1 53 1 16` | `Remove` | Delete commented duplicate line `:9773` (`needs_design_confirm: false`). |

### 1.5 `AUD-246` Batch D (3 Replacement Objects) & Historical Exit Removals
- **`S09-025` (`Wire`, [limbo.are:1153](file:///d:/SWRIPMUD/area/limbo.are#L1153-L1160)):** Object `#61` (`ITEM_FURNITURE`) is the live `ResultVnum 61` for both `chair` and `couch` in [craft_recipes.dat:507,531](file:///d:/SWRIPMUD/system/craft_recipes.dat#L507-L538). **Spec:** Ratify shared `#61` base prototype (`create_proto` overrides name/short/desc/weight/values) and polish default long desc.
- **`S09-026` (`Implement`, [newacad.are:793](file:///d:/SWRIPMUD/area/newacad.are#L793-L800)):** Object `#10432` (`prototype forcepike`) has zero dice/condition (`0 0 0 11`) and serves `craft_recipes.dat:105`. **Spec:** Set fallback values `12 1 6 11` and weight `3`; confirm craft-only acquisition.
- **`S09-027` (`Wire`, [newacad.are:801](file:///d:/SWRIPMUD/area/newacad.are#L801-L808)):** Object `#10433` (`prototype disguise`) is type `92` (`ITEM_DISGUISE` per [mud.h:2695](file:///d:/SWRIPMUD/src/mud.h#L2695) — correcting the `ITEM_ARMOR` note in `ACTIVE_WORLD_RESTORATION.md:90`) and serves `craft_recipes.dat:559`. **Spec:** Set fallback values `12 12 0 0` and cost `5000`.
- **`S09-028` (`Restore`, [hunters.guild:595](file:///d:/SWRIPMUD/area/hunters.guild#L577-L595), [quarren.are:4675](file:///d:/SWRIPMUD/area/quarren.are#L4668-L4682)):** Wave 4 (`41caf0e`) deleted 7 exits to unloaded VNUMs across `grand_towers` (`#5064`), `hunters.guild` (`#6600` D2->`5604`), `mosespa.are` (`#3301`), and `quarren.are` (`#6882`, `#6905`, `#6908`). Deleting `hunters.guild #6600` D2 left the guild without a city entrance, and `quarren.are:4675` still says `"To the east is the land and city of Akatamer"`. **Spec:** Wire `hunters.guild #6600` south to an active city room; remove the stale Akatamer exit sentence at `quarren.are:4675`.

---

## 2. Full `area/*` Scan Findings (`NEW` & `PARTIAL-FIX`)

- **`S09-029` — 8 Disconnected / Unreachable Active Areas (`Wire`, `High`):** BFS from `mud.h` start/temple rooms, `planets/planet.lst`, `space/space.lst`, `space/ship.lst`, and MUDProg transfers shows 8 active areas have no mortal entry path:
  - [monument.plaza](file:///d:/SWRIPMUD/area/monument.plaza#L1087): 100 rooms, 3 one-way exits OUT (`#26020` -> `#336`/`#447`, `#26051` -> `#448`), **0** exits IN from `coruscant_streets`.
  - [darkhand](file:///d:/SWRIPMUD/area/darkhand#L738): 100 rooms (including Captain Harlef `#613` for the Wave 4-approved courier quest), 0 active ships/planets/exits.
  - [hoth.are](file:///d:/SWRIPMUD/area/hoth.are#L412) (44 rooms), [dagobah](file:///d:/SWRIPMUD/area/dagobah#L571) + [jediroom.are](file:///d:/SWRIPMUD/area/jediroom.are#L1) (93 rooms), [mc90](file:///d:/SWRIPMUD/area/mc90#L619) (100 rooms), [questmaze.are](file:///d:/SWRIPMUD/area/questmaze.are#L1) (200 rooms), [xfscolony.are](file:///d:/SWRIPMUD/area/xfscolony.are#L376) (72 rooms), and [hunters.guild](file:///d:/SWRIPMUD/area/hunters.guild#L577) (only reachable via `mall #7399` builder room).
- **`S09-030` — 6 MUDProgs Disabled with `0%` Trigger Chance (`Restore`, `Medium`):** `41caf0e` normalized malformed headers to `0~`, silently disabling [corellia.are:1785,1788](file:///d:/SWRIPMUD/area/corellia.are#L1785-L1793) (`R#10570`, also containing non-command narrative lines), [mall:425](file:///d:/SWRIPMUD/area/mall#L425-L430) (`' test` / `kill visiting`), [quarren.are:218](file:///d:/SWRIPMUD/area/quarren.are#L218-L220) (Ketson), [quarren.are:1061](file:///d:/SWRIPMUD/area/quarren.are#L1061-L1063) (`&B ^B Say`), and [Ryloth.are:632](file:///d:/SWRIPMUD/area/Ryloth.are#L632-L633).
- **`S09-031` — 18 Empty-Body / Empty-Keyword MUDProgs (`Remove`, `Medium`):** [hunters.guild:173](file:///d:/SWRIPMUD/area/hunters.guild#L173-L174) (`> act_prog Hasti~`), [quarren.are:439,498](file:///d:/SWRIPMUD/area/quarren.are#L439) (`> speech_prog ~`, `> act_prog ~`), [Ryloth.are:168](file:///d:/SWRIPMUD/area/Ryloth.are#L168) (`> fight_prog 100~`), plus 14 empty room triggers in `Ryloth.are` (`:471,:508,:576,:613,:632,:662,:722,:743,:772,:793,:841,:884,:934,:977`).
- **`S09-032` — 100M Credit Drop Exploit & Unbalanced `if`/`endif` (`Implement`, `High`):**
  - [hunters.guild:232](file:///d:/SWRIPMUD/area/hunters.guild#L230-L233): `M#6602` executes `drop 100000000 credits` on every give trigger!
  - [corus.pt2:487-495](file:///d:/SWRIPMUD/area/corus.pt2#L486-L495): `M#10247` `> give_prog reportinvestment~` opens `if ovnuminv(23098) >= 1` with no closing `endif`.
  - [quarren.are:191-197](file:///d:/SWRIPMUD/area/quarren.are#L191-L197): `M#6807` `> rand_prog 15~` has an extra closing `endif`.
- **`S09-033` — 78 Keyless `EX_LOCKED` Doors (`Restore`, `Medium`):** 78 exits across 13 active areas set `EX_LOCKED` (bit 4) with `key = -1`, including 15 exits where `41caf0e` replaced missing keys (`225`, `777`, `1837`, `20504`, `23113`–`23115`) with `-1` in [kuatcity.are:2412-3236](file:///d:/SWRIPMUD/area/kuatcity.are#L2412), [grand_towers_suites:162,180](file:///d:/SWRIPMUD/area/grand_towers_suites#L162), [hunter.ships:1246-1276](file:///d:/SWRIPMUD/area/hunter.ships#L1246), and [xfscolony.are:1092](file:///d:/SWRIPMUD/area/xfscolony.are#L1092).
- **`S09-034` — Void/Empty Rooms, `byss.jail`, & Active `BV30 PROTOTYPE` Flags (`Remove`, `Medium`):** [byss.jail](file:///d:/SWRIPMUD/area/byss.jail#L1-L109) holds only 2 `Floating in a void` rooms and 6 `dud` mobs/objects; active areas hold **742** non-void empty-description rooms, **>200** `Floating in a void`/`dud` entities, 6 `placeholder` state-marker objects (`#1811`–`#1816`) in [xfscolony.are:287-334](file:///d:/SWRIPMUD/area/xfscolony.are#L287-L334), and **566** active `BV30 PROTOTYPE` flags across 28 areas (`90` mobs, `95` objects, `381` rooms).

---

## 3. `area/help.are` Parity vs `command_skill_help_matrix.json`

- **`S09-035` (`Implement`, `Medium`):** **141 of 534** live commands in [commands.dat](file:///d:/SWRIPMUD/system/commands.dat#L1) lack help topics in [help.are](file:///d:/SWRIPMUD/area/help.are#L1), including core space/cargo/transit (`land`, `launch`, `lightspeed`, `leaveship`, `openhatch`, `closehatch`, `radar`, `recharge`, `shields`, `drive`, `loadcargo`, `unloadcargo`, `checkcargo`, `transfercargo`, `findserin`, `capture`, `chaff`, `fire`), player utilities (`compress`, `mccpstat`, `lookmap`, `beep`, `sacrifice`, `smoke`, `tanswer`/`tchat`/`tscore`/`tjoin`/`tquestion`/`twinner`), and OLC/staff (`olcset`, `olcshow`, `cfedit`, `cfcreate`, `maketemplateship`, `restoreship`, `shipdelete`, `checkareaships`, `dnd`, `trivia`).
- **`S09-036` (`Implement`, `Medium`):** **57** entries in `system/skills.dat` lack help topics (`aqua breath`, `force blast wrath`, `cutdoor`, `fourth attack`, `gemcutting`, `lightsaber crafting`, 12 legacy `make*` rows, `repair_module`, `scribe`, `slicing`, `study`, `stun`, `bite`, `claw`, `sting`, `tail`, `brew`, 3 weapon proficiencies, and 24 languages/tongues).
- **`S09-037` (`Remove`, `Medium`):** **44** stale help topics reference retired/missing commands (`DEITIES`, `CMENU`/`MMENU`/`OMENU`/`RMENU`, `MAKELIGHTSABER`, `MAKECONTAINER`, `MAKECOUNCIL`, `MAKEREPAIR`/`REPAIRSET`/`REPAIRSHOPS`/`REPAIRSTAT`, `PARDON`, `QPSET`, `VOTING`, `WAR`, `MUSE`, `THINK`, `COINDUCT`/`COOUTCAST`, `SETCOUNCIL`, `SHOW_MODULE`, `ADJUSTTRACTOR`, `USEPROG`), while [BUILD:1650-1653](file:///d:/SWRIPMUD/area/help.are#L1650-L1653) has empty `BUILD7`–`9` slots, [BUILD2:1694](file:///d:/SWRIPMUD/area/help.are#L1694) cites `rwalk`, [CRAFT:3093](file:///d:/SWRIPMUD/area/help.are#L3093) cites missing `CRAFT OLC`, [ROOMFLAGS:9659](file:///d:/SWRIPMUD/area/help.are#L9659) lists legacy bitvectors, and `GMCP`/`MCCP`/`MSSP`/`CFEDIT` have 0 entries.
- **`S09-038` (`Remove`, `Low`):** **45** placeholder help topics (`41` completely empty bodies such as `"JEDI MASTER"`, `AMOT`, `COMBAT_CLASS`, `CORPSES`, `HSET HEDIT`, `NEW_BUILDING_RULES`, `REDIT_FLAGS`, `SAVE *` drafts, `TRACTORBEAM`; plus `4` explicit `"not implemented"`/`"under construction"` notes in [ACTFLAGS:499-504](file:///d:/SWRIPMUD/area/help.are#L499-L504), [ASTAT:1118](file:///d:/SWRIPMUD/area/help.are#L1118), [ATTACKS:1171](file:///d:/SWRIPMUD/area/help.are#L1171), and [DEFENSES:3411](file:///d:/SWRIPMUD/area/help.are#L3411)).

---

## 4. Remaining `system/*`, `gods/*`, `player/*`, `doc/*` & `README.md`

- **`S09-039` (`Remove`, `Low`):**
  - [sysdata.dat:25](file:///d:/SWRIPMUD/system/sysdata.dat#L25) references nonexistent `Guildadvisor Laagos~`, retains retired `Muse 102` / `Think 102` (`:10-11`), and year-2000 `Highplayertime` (`:3`).
  - [log.txt](file:///d:/SWRIPMUD/system/log.txt#L1) (40 lines), [usage.txt](file:///d:/SWRIPMUD/system/usage.txt#L1) (2 lines), and [halloffame.lst](file:///d:/SWRIPMUD/system/halloffame.lst#L1) retain 2001 runtime logs; [ban.lst](file:///d:/SWRIPMUD/system/ban.lst#L1) holds 58 2000–2001 bans; [mudtitle.ans](file:///d:/SWRIPMUD/system/mudtitle.ans#L1)/`.asc`/`.rip` are identical 28-byte plain text stubs.
  - [player/d/Darrik](file:///d:/SWRIPMUD/player/d/Darrik#L24-L41) has duplicate `Clones 0` (`:24,:27`) and legacy DES `crypt(3)` password (`:41`). (`gods/Darrik` is clean: `Level 105`, `Pcflags 0`).
- **`S09-040` (`Implement`, `Low`):** [README.md:9-24](file:///d:/SWRIPMUD/README.md#L9-L24) still states `"Working on reimplementing newspace and creating wilderness"` (wilderness pointers were retired in `AUD-102`), omits `cfedit` from OLC status, and omits WSL build/test instructions.
- **`S09-041` (`Implement`, `Medium`):** While [doc/swripwin.txt](file:///d:/SWRIPMUD/doc/swripwin.txt#L1-L13) and the SWRIPMUD headers of [doc/mudprogs/INSTALL](file:///d:/SWRIPMUD/doc/mudprogs/INSTALL#L1-L31), [DOC](file:///d:/SWRIPMUD/doc/mudprogs/DOC#L1-L117), and [TRIGGER.txt](file:///d:/SWRIPMUD/doc/mudprogs/TRIGGER.txt#L1-L53) are current, all other `doc/*.txt` files remain unadapted 1993–1997 Merc 2.1 / SMAUG 1.0 docs ([class.txt:80-108](file:///d:/SWRIPMUD/doc/class.txt#L80-L108) lists 4 classes & levels 51–60; [olc.txt:10-91](file:///d:/SWRIPMUD/doc/olc.txt#L10-L91) omits `olc2.c`/`cfedit`; [command.txt:47-72](file:///d:/SWRIPMUD/doc/command.txt#L47-L72) omits `CommandGroupEx`; [area.txt:160,608-838](file:///d:/SWRIPMUD/doc/area.txt#L160) omits `Z` mobs, `BitSet`, Star Wars item types, & `#REPAIRS` retirement; [act.txt:13-40](file:///d:/SWRIPMUD/doc/act.txt#L13-L40) cites `char*` signatures; [player.txt:8](file:///d:/SWRIPMUD/doc/player.txt#L8) claims `player/a..z` exist on disk).

---

## Files Audited

All **90** exclusively owned files were inspected via full sequential reads or complete programmatic/structural parsing:

### `area/*` (43 files)
- [x] [area/ImpYApart.are](file:///d:/SWRIPMUD/area/ImpYApart.are) — 677 lines (7,170 bytes)
- [x] [area/Ryloth.are](file:///d:/SWRIPMUD/area/Ryloth.are) — 1,933 lines (23,243 bytes)
- [x] [area/Sorosuub](file:///d:/SWRIPMUD/area/Sorosuub) — 977 lines (23,175 bytes)
- [x] [area/VictorySDs.are](file:///d:/SWRIPMUD/area/VictorySDs.are) — 1,925 lines (34,917 bytes)
- [x] [area/XFSCoolony.are](file:///d:/SWRIPMUD/area/XFSCoolony.are) — 824 lines (6,394 bytes)
- [x] [area/area.lst](file:///d:/SWRIPMUD/area/area.lst) — 41 lines (476 bytes)
- [x] [area/avenger.are](file:///d:/SWRIPMUD/area/avenger.are) — 1,032 lines (19,522 bytes)
- [x] [area/byss.jail](file:///d:/SWRIPMUD/area/byss.jail) — 109 lines (837 bytes)
- [x] [area/cloning](file:///d:/SWRIPMUD/area/cloning) — 450 lines (7,742 bytes)
- [x] [area/corellia.are](file:///d:/SWRIPMUD/area/corellia.are) — 2,939 lines (47,751 bytes)
- [x] [area/corulag.are](file:///d:/SWRIPMUD/area/corulag.are) — 4,321 lines (94,435 bytes)
- [x] [area/corus.jail](file:///d:/SWRIPMUD/area/corus.jail) — 657 lines (4,413 bytes)
- [x] [area/corus.pt2](file:///d:/SWRIPMUD/area/corus.pt2) — 1,802 lines (29,294 bytes)
- [x] [area/coruscant_streets](file:///d:/SWRIPMUD/area/coruscant_streets) — 6,617 lines (124,493 bytes)
- [x] [area/dagobah](file:///d:/SWRIPMUD/area/dagobah) — 2,045 lines (54,787 bytes)
- [x] [area/darkhand](file:///d:/SWRIPMUD/area/darkhand) — 2,664 lines (48,345 bytes)
- [x] [area/executor.are](file:///d:/SWRIPMUD/area/executor.are) — 1,854 lines (29,949 bytes)
- [x] [area/grand_towers](file:///d:/SWRIPMUD/area/grand_towers) — 1,609 lines (22,535 bytes)
- [x] [area/grand_towers_suites](file:///d:/SWRIPMUD/area/grand_towers_suites) — 320 lines (2,714 bytes)
- [x] [area/help.are](file:///d:/SWRIPMUD/area/help.are) — 12,085 lines (428,828 bytes)
- [x] [area/honoghr](file:///d:/SWRIPMUD/area/honoghr) — 1,665 lines (33,497 bytes)
- [x] [area/hoth.are](file:///d:/SWRIPMUD/area/hoth.are) — 1,031 lines (16,408 bytes)
- [x] [area/hunter.ships](file:///d:/SWRIPMUD/area/hunter.ships) — 1,828 lines (19,266 bytes)
- [x] [area/hunters.guild](file:///d:/SWRIPMUD/area/hunters.guild) — 1,394 lines (24,203 bytes)
- [x] [area/jediroom.are](file:///d:/SWRIPMUD/area/jediroom.are) — 134 lines (2,362 bytes)
- [x] [area/kashyyyk](file:///d:/SWRIPMUD/area/kashyyyk) — 1,787 lines (27,891 bytes)
- [x] [area/kuatcity.are](file:///d:/SWRIPMUD/area/kuatcity.are) — 4,290 lines (88,298 bytes)
- [x] [area/land.vehicles](file:///d:/SWRIPMUD/area/land.vehicles) — 270 lines (5,177 bytes)
- [x] [area/limbo.are](file:///d:/SWRIPMUD/area/limbo.are) — 1,930 lines (33,734 bytes)
- [x] [area/mall](file:///d:/SWRIPMUD/area/mall) — 1,804 lines (30,393 bytes)
- [x] [area/mc90](file:///d:/SWRIPMUD/area/mc90) — 2,076 lines (37,951 bytes)
- [x] [area/monument.plaza](file:///d:/SWRIPMUD/area/monument.plaza) — 2,403 lines (41,509 bytes)
- [x] [area/mosespa.are](file:///d:/SWRIPMUD/area/mosespa.are) — 1,812 lines (31,482 bytes)
- [x] [area/newacad.are](file:///d:/SWRIPMUD/area/newacad.are) — 1,765 lines (39,495 bytes)
- [x] [area/newfighters.are](file:///d:/SWRIPMUD/area/newfighters.are) — 1,179 lines (46,282 bytes)
- [x] [area/omni_complex](file:///d:/SWRIPMUD/area/omni_complex) — 649 lines (11,399 bytes)
- [x] [area/quarren.are](file:///d:/SWRIPMUD/area/quarren.are) — 5,629 lines (113,714 bytes)
- [x] [area/questmaze.are](file:///d:/SWRIPMUD/area/questmaze.are) — 5,133 lines (97,045 bytes)
- [x] [area/shutdown.txt](file:///d:/SWRIPMUD/area/shutdown.txt) — 0 lines (0 bytes)
- [x] [area/space.are](file:///d:/SWRIPMUD/area/space.are) — 10,030 lines (193,737 bytes)
- [x] [area/techships.are](file:///d:/SWRIPMUD/area/techships.are) — 1,350 lines (10,519 bytes)
- [x] [area/templates.are](file:///d:/SWRIPMUD/area/templates.are) — 222 lines (3,346 bytes)
- [x] [area/xfscolony.are](file:///d:/SWRIPMUD/area/xfscolony.are) — 1,431 lines (20,472 bytes)

### Remaining `system/*`, `gods/*`, `player/*` (17 files)
- [x] [system/WIZLIST](file:///d:/SWRIPMUD/system/WIZLIST) — 5 lines (153 bytes)
- [x] [system/badnames.lst](file:///d:/SWRIPMUD/system/badnames.lst) — 258 lines (2,125 bytes)
- [x] [system/ban.lst](file:///d:/SWRIPMUD/system/ban.lst) — 59 lines (2,874 bytes)
- [x] [system/boot.txt](file:///d:/SWRIPMUD/system/boot.txt) — 1 line (68 bytes)
- [x] [system/commands.dat](file:///d:/SWRIPMUD/system/commands.dat) — 4,807 lines (63,765 bytes)
- [x] [system/disintigration.lst](file:///d:/SWRIPMUD/system/disintigration.lst) — 10 lines (65 bytes)
- [x] [system/dontresolve.lst](file:///d:/SWRIPMUD/system/dontresolve.lst) — 25 lines (295 bytes)
- [x] [system/halloffame.lst](file:///d:/SWRIPMUD/system/halloffame.lst) — 1 line (17 bytes)
- [x] [system/log.txt](file:///d:/SWRIPMUD/system/log.txt) — 40 lines (3,248 bytes)
- [x] [system/mudtitle.ans](file:///d:/SWRIPMUD/system/mudtitle.ans) — 1 line (28 bytes)
- [x] [system/mudtitle.asc](file:///d:/SWRIPMUD/system/mudtitle.asc) — 1 line (28 bytes)
- [x] [system/mudtitle.rip](file:///d:/SWRIPMUD/system/mudtitle.rip) — 1 line (28 bytes)
- [x] [system/socials.dat](file:///d:/SWRIPMUD/system/socials.dat) — 2,229 lines (74,409 bytes)
- [x] [system/sysdata.dat](file:///d:/SWRIPMUD/system/sysdata.dat) — 31 lines (570 bytes)
- [x] [system/usage.txt](file:///d:/SWRIPMUD/system/usage.txt) — 2 lines (72 bytes)
- [x] [gods/Darrik](file:///d:/SWRIPMUD/gods/Darrik) — 2 lines (32 bytes)
- [x] [player/d/Darrik](file:///d:/SWRIPMUD/player/d/Darrik) — 79 lines (1,379 bytes)

### `doc/*` & `README.md` (30 files)
- [x] [doc/act.txt](file:///d:/SWRIPMUD/doc/act.txt) — 146 lines (4,355 bytes)
- [x] [doc/area.txt](file:///d:/SWRIPMUD/doc/area.txt) — 927 lines (29,224 bytes)
- [x] [doc/class.txt](file:///d:/SWRIPMUD/doc/class.txt) — 108 lines (3,340 bytes)
- [x] [doc/command.txt](file:///d:/SWRIPMUD/doc/command.txt) — 136 lines (3,865 bytes)
- [x] [doc/contrib.txt](file:///d:/SWRIPMUD/doc/contrib.txt) — 164 lines (8,204 bytes)
- [x] [doc/drool.txt](file:///d:/SWRIPMUD/doc/drool.txt) — 118 lines (3,852 bytes)
- [x] [doc/hacker.txt](file:///d:/SWRIPMUD/doc/hacker.txt) — 358 lines (14,703 bytes)
- [x] [doc/license.SWReality](file:///d:/SWRIPMUD/doc/license.SWReality) — 42 lines (1,886 bytes)
- [x] [doc/license.SWRiP](file:///d:/SWRIPMUD/doc/license.SWRiP) — 34 lines (1,703 bytes)
- [x] [doc/license.diku](file:///d:/SWRIPMUD/doc/license.diku) — 103 lines (3,331 bytes)
- [x] [doc/license.merc](file:///d:/SWRIPMUD/doc/license.merc) — 46 lines (1,860 bytes)
- [x] [doc/license.txt](file:///d:/SWRIPMUD/doc/license.txt) — 46 lines (2,434 bytes)
- [x] [doc/olc.txt](file:///d:/SWRIPMUD/doc/olc.txt) — 91 lines (4,294 bytes)
- [x] [doc/pfile.txt](file:///d:/SWRIPMUD/doc/pfile.txt) — 106 lines (4,624 bytes)
- [x] [doc/player.txt](file:///d:/SWRIPMUD/doc/player.txt) — 14 lines (516 bytes)
- [x] [doc/readme.txt](file:///d:/SWRIPMUD/doc/readme.txt) — 29 lines (1,344 bytes)
- [x] [doc/security.txt](file:///d:/SWRIPMUD/doc/security.txt) — 102 lines (3,927 bytes)
- [x] [doc/skill.txt](file:///d:/SWRIPMUD/doc/skill.txt) — 325 lines (10,044 bytes)
- [x] [doc/smaug.txt](file:///d:/SWRIPMUD/doc/smaug.txt) — 171 lines (8,117 bytes)
- [x] [doc/smaugspells.txt](file:///d:/SWRIPMUD/doc/smaugspells.txt) — 174 lines (6,141 bytes)
- [x] [doc/swripwin.txt](file:///d:/SWRIPMUD/doc/swripwin.txt) — 13 lines (510 bytes)
- [x] [doc/vnum.txt](file:///d:/SWRIPMUD/doc/vnum.txt) — 15 lines (912 bytes)
- [x] [doc/mudprogs/Beggar.prg](file:///d:/SWRIPMUD/doc/mudprogs/Beggar.prg) — 37 lines (520 bytes)
- [x] [doc/mudprogs/CHANGES](file:///d:/SWRIPMUD/doc/mudprogs/CHANGES) — 40 lines (1,432 bytes)
- [x] [doc/mudprogs/DOC](file:///d:/SWRIPMUD/doc/mudprogs/DOC) — 969 lines (44,618 bytes)
- [x] [doc/mudprogs/Example.are](file:///d:/SWRIPMUD/doc/mudprogs/Example.are) — 38 lines (675 bytes)
- [x] [doc/mudprogs/FOO](file:///d:/SWRIPMUD/doc/mudprogs/FOO) — 34 lines (1,648 bytes)
- [x] [doc/mudprogs/INSTALL](file:///d:/SWRIPMUD/doc/mudprogs/INSTALL) — 385 lines (13,977 bytes)
- [x] [doc/mudprogs/TRIGGER.txt](file:///d:/SWRIPMUD/doc/mudprogs/TRIGGER.txt) — 59 lines (2,436 bytes)
- [x] [README.md](file:///d:/SWRIPMUD/README.md) — 24 lines (1,622 bytes)
