# Shard 07 Audit Report: Gameplay, Economy, Clans, Arena, Bounty & Trivia

**Owner:** `shard-07-gameplay-clans`  
**Scope:** 12 C/H files (`src/act_info.c`, `src/misc.c`, `src/clans.c`, `src/act_obj.c`, `src/act_move.c`, `src/shops.c`, `src/krearena.c`, `src/trivia.c`, `src/trivia.h`, `src/bounty.c`, `src/makeobjs.c`, `src/bet.h`) + `clans/*` (`clan.lst`, `empire.clan`, `empire.clan.mem`, `hunters-guild.clan`, `hunters-guild.clan.mem`).  
**Policy:** Read-only on production files; zero deferrals (`Implement`, `Wire`, `Restore`, `Remove` only).

---

## Executive Summary

All 17 assigned files (23,915 C/H LOC + 25 `clans/*` lines = 23,940 total LOC) were read sequentially end-to-end and cross-checked against Phase 0 scanner outputs (`scanners/*.json`), [REMEDIATION_LEDGER.md](file:///d:/SWRIPMUD/docs/audit/REMEDIATION_LEDGER.md), and [ACTIVE_WORLD_RESTORATION.md](file:///d:/SWRIPMUD/docs/audit/ACTIVE_WORLD_RESTORATION.md).

**20 findings** (`S07-001`..`S07-020`) are recorded in [07-gameplay-econ-clans.jsonl](file:///d:/SWRIPMUD/docs/audit/stubs-e2e/shards/07-gameplay-econ-clans.jsonl):
- **By Origin:** `NEW`: 14 | `PARTIAL-FIX`: 5 | `PREVIOUSLY-DEFERRED`: 1 | `REGRESSED`: 0
- **By Detection Class:** `EMPTY-NOOP`: 3 | `EXPLICIT-STUB`: 1 | `PARTIAL-MIGRATION`: 3 | `UNWIRED-ORPHAN`: 2 | `ENUM-SWITCH-GAP`: 3 | `PERSIST-GAP`: 2 | `FEATURE-GATE`: 2 | `WORLD-DATA-STUB`: 2 | `DOC-BUILD-DRIFT`: 2
- **By Recommended Action:** `Implement`: 14 | `Remove`: 3 | `Restore`: 2 | `Wire`: 1

**Key Takeaways:**
1. **`AUD-220` (`aquest request`) Deep Audit (`S07-001`):** `do_aquest` (`src/misc.c:4188-4193`) explicitly disables quest requests, and the underlying `generate_quest()` (`src/misc.c:4287-4445`) is incomplete even if enabled: it never sets `PLR_QUESTOR`, `questgiver`, or `countdown`, comments out `AFLAG_NOQUEST`, restricts targets to `IS_EVIL` via a 99,999-iteration random VNUM loop, omits a NULL check before `obj_to_room` on quest tokens (`#75-#79`), and zero active area mobs are assigned `spec_questmaster`. Meanwhile `#70-#79` prototypes exist in `area/limbo.are` (`#72`/`#74` are placeholder duds) and the kill hook (`src/fight.c:2300`) is already wired.
2. **Clans & Recruitment Disconnect (`S07-005`..`S07-009`):** `do_make` (`src/clans.c:917`) remains an active `Huh?` stub; `do_empower` (`src/clans.c:3095`) omits `"outcast"` even though `do_outcast` checks it; `do_members delete` leaves `.mem` files on disk; `first_senator`/`first_guard` are dead globals; and `clans/empire.clan` + `clans/hunters-guild.clan` lack `Enlist1`/`Enlist2`/`Leader`/`Storeroom`/`Board` while `area/space.are` `#32044` advertises Rebel Alliance enlistment (with no Rebel clan in `clans/clan.lst`).
3. **Consumables, Auction, Vendor Persistence & Admin Gaps (`S07-002`..`S07-004`, `S07-010`..`S07-017`):** `do_eat`/`do_drink` comment out `COND_FULL`/`COND_THIRST` while `ITEM_FOUNTAIN`/`ITEM_PILL`/`do_quaff` enforce them; `do_drink` lacks `case ITEM_BLOOD:`; `do_fill` duplicates `ITEM_CORPSE_NPC` instead of `ITEM_DROID_CORPSE` and keeps a `"You can't do that... yet."` stub for `ITEM_MONEY`; `do_auction` blocks weapons/devices/components; `fwrite_vendor` drops `Description`; `do_rembounty` gives zero output; `do_config` hides `PLR_NICE`; and `do_channels` retains retired `guild`/`order` toggles.
4. **Help Parity (`S07-018`..`S07-020`):** 34 live Shard 07 commands (all 7 trivia commands + 27 clan/arena/bounty/object/misc/info commands) lack `area/help.are` topics, and `REPAIRSET`/`REPAIRSHOPS`/`SHOPVALUES`/`QUEST` retain stale docs.

---

## Findings by Subsystem

### 1. Quests, Survival & Consumables (`src/misc.c`)
- **`S07-001` (`FEATURE-GATE` / `PREVIOUSLY-DEFERRED` / `Implement` / High — `AUD-220`):** [src/misc.c:4188](file:///d:/SWRIPMUD/src/misc.c#L4188) (`do_aquest`, `generate_quest`)  
  `aquest request` returns `"Quest requests are currently disabled."`. Enabling it safely requires: (a) cooldown/active-quest checks in `do_aquest`; (b) iterating live NPCs instead of 99,999 random VNUM rolls, uncommenting `AFLAG_NOQUEST`, relaxing `IS_EVIL`, NULL-checking `get_obj_index(objvnum)`, and setting `PLR_QUESTOR`/`questgiver`/`countdown` in `generate_quest` (`src/misc.c:4287-4445`); (c) Star Wars lore/credits text; and (d) assigning `spec_questmaster` to world NPCs and replacing `#72`/`#74` duds in `area/limbo.are`. (`needs_design_confirm: true`)
- **`S07-002` (`FEATURE-GATE` / `NEW` / `Restore` / Low):** [src/misc.c:1542](file:///d:/SWRIPMUD/src/misc.c#L1542), [src/misc.c:1672](file:///d:/SWRIPMUD/src/misc.c#L1672) (`do_drink`, `do_eat`)  
  `COND_FULL`/`COND_THIRST` updates are commented out in `do_drink` (`ITEM_DRINK_CON`) and `do_eat` (`ITEM_FOOD`) while active in `ITEM_FOUNTAIN` (`misc.c:1510`), `ITEM_PILL` (`1718`), and `do_quaff` (`1774,1808`). Restore condition updates in eat/drink or remove condition gating uniformly. (`needs_design_confirm: true`)
- **`S07-003` (`ENUM-SWITCH-GAP` / `NEW` / `Implement` / Medium):** [src/misc.c:1474](file:///d:/SWRIPMUD/src/misc.c#L1474), [src/misc.c:1071](file:///d:/SWRIPMUD/src/misc.c#L1071) (`do_drink`, `do_fill`)  
  `do_drink` searches for `ITEM_BLOOD` (`misc.c:1447`) but lacks `case ITEM_BLOOD:` in its switch; `do_fill` assigns `src_item4 = ITEM_CORPSE_NPC` instead of `ITEM_DROID_CORPSE`.
- **`S07-004` (`EXPLICIT-STUB` / `NEW` / `Implement` / Low):** [src/misc.c:1255](file:///d:/SWRIPMUD/src/misc.c#L1255), [src/misc.c:2875](file:///d:/SWRIPMUD/src/misc.c#L2875) (`do_fill`, `actiondesc`)  
  `do_fill` prints `"You can't do that... yet.\n"` on `ITEM_MONEY`; `actiondesc` skips `act()` on `case ITEM_PIPE: return;`.

### 2. Clans, Planets & World Roster Data (`src/clans.c`, `clans/*`)
- **`S07-005` (`EMPTY-NOOP` / `PARTIAL-FIX` / `Remove` / Low — `AUD-090`):** [src/clans.c:917](file:///d:/SWRIPMUD/src/clans.c#L917) (`do_make`)  
  Two-line `Huh?` stub still wired in `mud.h:5681` and `tables.c:414,1131`. Remove from all three files.
- **`S07-006` (`PARTIAL-MIGRATION` / `NEW` / `Wire` / Medium):** [src/clans.c:3095](file:///d:/SWRIPMUD/src/clans.c#L3095) (`do_empower`, `do_outcast`)  
  `do_outcast` (`clans.c:1053`) checks `"outcast"` in `bestowments`, which is missing from `empower_table[]`. Add `"outcast"` to `empower_table[]` and help text.
- **`S07-007` (`PERSIST-GAP` / `NEW` / `Implement` / Medium):** [src/clans.c:3508](file:///d:/SWRIPMUD/src/clans.c#L3508), [src/clans.c:3730](file:///d:/SWRIPMUD/src/clans.c#L3730), [src/clans.c:1673](file:///d:/SWRIPMUD/src/clans.c#L1673) (`do_members`, `update_member`, `do_showplanet`)  
  `do_members delete` leaves `.mem` files on disk and `do_members` lacks usage help; `update_member` duplicates identical assignments in both `CLAN_PLAIN` and `else` arms; `do_showplanet` omits `governed_by`, `base_value`, `flags`, `pop_support`, `population`, and `areas`.
- **`S07-008` (`UNWIRED-ORPHAN` / `PARTIAL-FIX` / `Remove` / Low — `AUD-323`):** [src/clans.c:41](file:///d:/SWRIPMUD/src/clans.c#L41), [src/clans.c:47](file:///d:/SWRIPMUD/src/clans.c#L47) (`first_senator`, `last_senator`, `first_guard`, `last_guard`)  
  Dead global list heads never populated or serialized. Remove along with dead references in `mud_prog.c:946`, `act_wiz.c:5695`, `db.c:6398`, and `mud.h`. (`needs_design_confirm: true`)
- **`S07-009` (`WORLD-DATA-STUB` / `NEW` / `Restore` / Medium):** [clans/clan.lst:1](file:///d:/SWRIPMUD/clans/clan.lst#L1), [clans/empire.clan:1](file:///d:/SWRIPMUD/clans/empire.clan#L1), [clans/hunters-guild.clan:1](file:///d:/SWRIPMUD/clans/hunters-guild.clan#L1) (`do_enlist`, `load_clans`)  
  Both shipped `.clan` files lack `Enlist1`/`Enlist2`/`Leader`/`Storeroom`/`Board`, leaving `do_enlist` non-functional everywhere; `area/space.are:3944` (`#32044`) has `ROOM_RECRUIT` for a nonexistent Rebel Alliance clan while `#32096` (`area/space.are:5104`) advertises Empire enlistment without `ROOM_RECRUIT` or `Enlist1`. (`needs_design_confirm: true`)

### 3. Objects, Movement, Economy, Arena & Bounty (`src/act_obj.c`, `src/act_move.c`, `src/shops.c`, `src/krearena.c`, `src/bounty.c`)
- **`S07-010` (`ENUM-SWITCH-GAP` / `NEW` / `Implement` / Medium):** [src/act_obj.c:3248](file:///d:/SWRIPMUD/src/act_obj.c#L3248), [src/act_obj.c:3016](file:///d:/SWRIPMUD/src/act_obj.c#L3016) (`do_auction`)  
  Only 8 item types can be auctioned (`ITEM_WEAPON`, `ITEM_DEVICE`, ship comps, etc. blocked) and inspection only prints `ITEM_ARMOR` details. (`needs_design_confirm: true`)
- **`S07-011` (`ENUM-SWITCH-GAP` / `NEW` / `Implement` / Low):** [src/act_obj.c:1670](file:///d:/SWRIPMUD/src/act_obj.c#L1670), [src/act_obj.c:2278](file:///d:/SWRIPMUD/src/act_obj.c#L2278) (`wear_obj`)  
  `ITEM_LIGHT` equips before `bit == -1` validation; `case ITEM_HOLD` omits `ITEM_WAND`/`ITEM_STAFF`/`ITEM_SCROLL`/`ITEM_AMMO`/`ITEM_BATTERY`/`ITEM_BOLT` from its skip-`use_prog` list.
- **`S07-012` (`EMPTY-NOOP` / `NEW` / `Remove` / Low):** [src/act_move.c:999](file:///d:/SWRIPMUD/src/act_move.c#L999), [src/act_move.c:1188](file:///d:/SWRIPMUD/src/act_move.c#L1188) (`move_char`)  
  Unimplemented `/* check for traps on exit - later */` comment and unreachable `if (brief)` branch (`brief` is always `FALSE`). (`needs_design_confirm: true`)
- **`S07-013` (`PERSIST-GAP` / `PARTIAL-FIX` / `Implement` / Low — `AUD-221,AUD-032`):** [src/shops.c:1711](file:///d:/SWRIPMUD/src/shops.c#L1711), [src/shops.c:1835](file:///d:/SWRIPMUD/src/shops.c#L1835), [src/shops.c:1421](file:///d:/SWRIPMUD/src/shops.c#L1421) (`fwrite_vendor`, `fread_vendor`, `do_shops`)  
  `fwrite_vendor` omits `Description` that `fread_vendor` reads; `fread_vendor` has empty `case 'L'/'N'`; `do_shops` omits `separate_repair` hours/types.
- **`S07-014` (`EMPTY-NOOP` / `PARTIAL-FIX` / `Implement` / Low — `AUD-012,AUD-247`):** [src/krearena.c:955](file:///d:/SWRIPMUD/src/krearena.c#L955), [src/krearena.c:540](file:///d:/SWRIPMUD/src/krearena.c#L540) (`do_accept`, `show_jack_pot`, `start_game`)  
  `do_accept` silently leaves `ch->challenged` set when the challenger died/lacks a room; `show_jack_pot` prints 60-digit zero-padded numbers (`%.60d`); `start_game:415` has a dead `if (1==1)`.
- **`S07-015` (`UNWIRED-ORPHAN` / `NEW` / `Implement` / Medium):** [src/bounty.c:530](file:///d:/SWRIPMUD/src/bounty.c#L530), [src/bounty.c:39](file:///d:/SWRIPMUD/src/bounty.c#L39), [src/bounty.c:244](file:///d:/SWRIPMUD/src/bounty.c#L244) (`do_rembounty`, `first_bounty`, `is_bounty_hunter`)  
  `do_rembounty` produces zero output on all paths; `first_bounty`/`last_bounty` are unused globals; `is_bounty_hunter` hardcodes 3 clan names rather than checking `CLAN_GUILD`. (`needs_design_confirm: true`)

### 4. Player Info, Config, Channels & Help Parity (`src/act_info.c`, `src/trivia.c`, `area/help.are`)
- **`S07-016` (`PARTIAL-MIGRATION` / `PARTIAL-FIX` / `Implement` / Low — `AUD-318`):** [src/act_info.c:3970](file:///d:/SWRIPMUD/src/act_info.c#L3970), [src/act_info.c:3814](file:///d:/SWRIPMUD/src/act_info.c#L3814) (`do_config`, `do_channels`)  
  `do_config` omits `PLR_NICE` from its display despite supporting `+nice`/`-nice`; `do_channels` retains retired `guild`/`order` toggles, gates `newbieasst` display behind `log_level` while `+all` enables it for all players, and `-all` misses 8 channels.
- **`S07-017` (`PARTIAL-MIGRATION` / `NEW` / `Implement` / Low):** [src/act_info.c:2744](file:///d:/SWRIPMUD/src/act_info.c#L2744), [src/act_info.c:4585](file:///d:/SWRIPMUD/src/act_info.c#L4585) (`do_who`, `do_showstatistic_web`)  
  `do_who` hides a player's name when `title` lacks `wch->name` and `ch->top_level <= wch->top_level`; `do_showstatistic_web` keeps commented-out `flag_string(..., ris_flags)`.
- **`S07-018` (`WORLD-DATA-STUB` / `NEW` / `Implement` / Medium):** [src/trivia.c:92](file:///d:/SWRIPMUD/src/trivia.c#L92) (`do_trivia`..`do_trivia_winner`)  
  All 7 registered trivia commands lack help entries in `area/help.are`.
- **`S07-019` (`DOC-BUILD-DRIFT` / `NEW` / `Implement` / Low):** [src/clans.c:2497](file:///d:/SWRIPMUD/src/clans.c#L2497), [src/krearena.c:298](file:///d:/SWRIPMUD/src/krearena.c#L298), [src/bounty.c:531](file:///d:/SWRIPMUD/src/bounty.c#L531), [src/act_obj.c:2609](file:///d:/SWRIPMUD/src/act_obj.c#L2609), [src/misc.c:540](file:///d:/SWRIPMUD/src/misc.c#L540), [src/act_info.c:1490](file:///d:/SWRIPMUD/src/act_info.c#L1490)  
  27 additional live commands across Shard 07 files are registered in `system/commands.dat` without `area/help.are` entries.
- **`S07-020` (`DOC-BUILD-DRIFT` / `NEW` / `Implement` / Low — `AUD-305`):** [src/misc.c:4283](file:///d:/SWRIPMUD/src/misc.c#L4283), [src/shops.c:1328](file:///d:/SWRIPMUD/src/shops.c#L1328) (`do_aquest`, `do_makeshop`)  
  `do_aquest` directs players to `HELP QUEST` (where questmaster help sits beneath the `QUEST` channel topic), and `area/help.are` retains depreciated `REPAIRSET`/`REPAIRSHOPS` topics and medieval `SHOPVALUES` item types.

---

## Clean / Verified Files Note
- [src/makeobjs.c](file:///d:/SWRIPMUD/src/makeobjs.c) (402 LOC), [src/bet.h](file:///d:/SWRIPMUD/src/bet.h) (233 LOC), and [src/trivia.h](file:///d:/SWRIPMUD/src/trivia.h) (39 LOC) were audited end-to-end with zero stub/orphan/persistence defects (`bet.h` comment on `do_give`/`do_wimpy` is benign historical commentary).

---

## Files Audited

| File | Line Count | Audit Status | Key Findings |
| --- | ---: | --- | --- |
| [src/act_info.c](file:///d:/SWRIPMUD/src/act_info.c) | 4,860 | Complete (1–4860) | `S07-016`, `S07-017`, `S07-019` |
| [src/misc.c](file:///d:/SWRIPMUD/src/misc.c) | 4,586 | Complete (1–4586) | `S07-001` (`AUD-220`), `S07-002`, `S07-003`, `S07-004`, `S07-019`, `S07-020` |
| [src/clans.c](file:///d:/SWRIPMUD/src/clans.c) | 3,816 | Complete (1–3816) | `S07-005` (`AUD-090`), `S07-006`, `S07-007`, `S07-008` (`AUD-323`), `S07-019` |
| [src/act_obj.c](file:///d:/SWRIPMUD/src/act_obj.c) | 3,423 | Complete (1–3423) | `S07-010`, `S07-011`, `S07-019` |
| [src/act_move.c](file:///d:/SWRIPMUD/src/act_move.c) | 2,451 | Complete (1–2451) | `S07-012` |
| [src/shops.c](file:///d:/SWRIPMUD/src/shops.c) | 1,928 | Complete (1–1928) | `S07-013`, `S07-020` |
| [src/krearena.c](file:///d:/SWRIPMUD/src/krearena.c) | 1,124 | Complete (1–1124) | `S07-014`, `S07-019` |
| [src/bounty.c](file:///d:/SWRIPMUD/src/bounty.c) | 543 | Complete (1–543) | `S07-015`, `S07-019` |
| [src/trivia.c](file:///d:/SWRIPMUD/src/trivia.c) | 535 | Complete (1–535) | `S07-018` |
| [src/makeobjs.c](file:///d:/SWRIPMUD/src/makeobjs.c) | 402 | Complete (1–402) | Clean |
| [src/bet.h](file:///d:/SWRIPMUD/src/bet.h) | 233 | Complete (1–233) | Clean |
| [src/trivia.h](file:///d:/SWRIPMUD/src/trivia.h) | 39 | Complete (1–39) | Clean |
| [clans/clan.lst](file:///d:/SWRIPMUD/clans/clan.lst) | 3 | Complete (1–3) | `S07-009` |
| [clans/empire.clan](file:///d:/SWRIPMUD/clans/empire.clan) | 8 | Complete (1–8) | `S07-009` |
| [clans/empire.clan.mem](file:///d:/SWRIPMUD/clans/empire.clan.mem) | 3 | Complete (1–3) | `S07-009` |
| [clans/hunters-guild.clan](file:///d:/SWRIPMUD/clans/hunters-guild.clan) | 8 | Complete (1–8) | `S07-009` |
| [clans/hunters-guild.clan.mem](file:///d:/SWRIPMUD/clans/hunters-guild.clan.mem) | 3 | Complete (1–3) | `S07-009` |
| **Total** | **23,940** | **17 / 17 files audited** | **20 findings** |
