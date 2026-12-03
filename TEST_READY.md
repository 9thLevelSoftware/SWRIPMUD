# E2E Test Suite Ready

**Project**: SWRIPMUD (`d:\SWRIPMUD`)  
**Status**: **READY** (Wave M8: `229/229` Active E2E Cases, `0` Excluded, `4/4` Persistence Suites)  
**Updated**: `2026-12-03`

## Test Runner
- **Full Gate Command**:
  `wsl -- python3 /mnt/d/SWRIPMUD/tests/e2e/run_e2e.py --tier all --mode gate --json-out /var/tmp/swrip-e2e-report.json`
  (Also available via `make -C src test` inside WSL.)
- **Per-Tier Gate Commands**:
  - Tier 1: `wsl -- python3 /mnt/d/SWRIPMUD/tests/e2e/run_e2e.py --tier 1 --mode gate --json-out /var/tmp/swrip-e2e-t1.json`
  - Tier 2: `wsl -- python3 /mnt/d/SWRIPMUD/tests/e2e/run_e2e.py --tier 2 --mode gate --json-out /var/tmp/swrip-e2e-t2.json`
  - Tier 3: `wsl -- python3 /mnt/d/SWRIPMUD/tests/e2e/run_e2e.py --tier 3 --mode gate --json-out /var/tmp/swrip-e2e-t3.json`
  - Tier 4: `wsl -- python3 /mnt/d/SWRIPMUD/tests/e2e/run_e2e.py --tier 4 --mode gate --json-out /var/tmp/swrip-e2e-t4.json`
- **Static Scanners Only**:
  `wsl -- python3 /mnt/d/SWRIPMUD/tests/e2e/static_scanners.py --repo /mnt/d/SWRIPMUD --mode post-remediation --check all`
- **Runner Self-Check (diagnostic smoke)**:
  `wsl -- python3 /mnt/d/SWRIPMUD/tests/e2e/run_e2e.py --self-check --mode diagnostic`
- **Expected**: All `229/229` E2E tests and `4/4` `tests/persistence/*` scripts pass with exit code `0`, `ERROR=0`, `SKIP=0`, `0` excluded cases in `manifest.py`, and ASan/UBSan/LSan sanitizer checks pass with `0` errors and `0` bytes leaked.
- **Isolation & Concurrency Safety**:
  - `tests/e2e/wsl_env.py` stages `/mnt/d/SWRIPMUD/{src,area,system,space,planets,clans,boards,bin}` into isolated `/var/tmp/swrip-e2e-*` directories (`d:\SWRIPMUD` stays clean), provisions `/var/tmp/swrip-sysroot` non-root, acquires `flock /var/tmp/swrip-wsl-build.lock` with `-j <= 2` (`MAKEFLAGS`), and allocates collision-free TCP ports (`15000..31900` / `10000..14970`, skipping `4000..4099`). Never run `wsl --shutdown`.
  - Direct WSL builds use `make -C src` (`src/Makefile`; `src/Makefile-win` retired/removed) with `-Werror` and automatic `-isystem` sysroot detection when `/var/tmp/swrip-sysroot` is present. `bin/startup` exports default `ASAN_OPTIONS`, `LSAN_OPTIONS`, and `UBSAN_OPTIONS` (when unset) if `bin/swrip` links `libasan`/`libubsan`.

## Coverage Summary
| Tier | Active | Excluded | Description |
|------|-------:|---------:|-------------|
| 1. Feature Coverage | 99 | 0 | `4`–`7` happy-path tests per feature (`F01..F09`: 44 with `T1-F04-03` retired into `T1-F04-02`; `F10..F18`: 55) |
| 2. Boundary & Corner | 99 | 0 | `5`–`6` boundary/negative/error tests per feature (`F01..F09`: 45; `F10..F18`: 54) |
| 3. Cross-Feature | 22 | 0 | Pairwise feature interaction tests (`T3-01`..`T3-22`) covering `F01..F18` |
| 4. Real-World Application | 9 | 0 | End-to-end multi-feature workloads (`T4-01`..`T4-09`) covering `F01..F18` |
| **Total (E2E Gate)** | **229** | **0** | `100%` adopted in `tests/e2e/manifest.py`; zero duplicate IDs; `>= 209` threshold satisfied across all `18` features |

## Feature Checklist
| Feature | Tier 1 | Tier 2 | Tier 3 | Tier 4 |
|---------|-------:|-------:|:------:|:------:|
| F01: Allocators & Interned Strings (`static` + LSan/ASan) | 5 | 5 | ✓ (`T3-01`) | ✓ (`T4-01, T4-05, T4-09`) |
| F02: `BitSet` / `FLAG_SET` & Flag Tables | 5 | 5 | ✓ (`T3-02, T3-19`) | ✓ (`T4-01, T4-05`) |
| F03: `WILDERNESS_*` Removal & `GameContext` Reentrancy | 5 | 5 | ✓ (`T3-03`) | ✓ (`T4-01, T4-09`) |
| F04: TCP Socket Loop, `nanny` Auth, DES->SHA-256 & `id.c` | 4 | 5 | ✓ (`T3-04, T3-20`) | ✓ (`T4-02, T4-03, T4-07, T4-09`) |
| F05: Telnet FSM, `MCCP2`, UTF-8/Color, Pager & `MSSP` | 5 | 5 | ✓ (`T3-05`) | ✓ (`T4-02, T4-03, T4-09`) |
| F06: `GMCP` JSON Telemetry | 5 | 5 | ✓ (`T3-06`) | ✓ (`T4-03, T4-09`) |
| F07: Core DB, Boot, `const.c`/`tables.c` & 40-Area `area/` | 5 | 5 | ✓ (`T3-07`) | ✓ (`T4-01, T4-05, T4-06, T4-08`) |
| F08: Player Save/Load (`a`..`z`), Corpses, Storerooms & Vendors | 5 | 5 | ✓ (`T3-08, T3-21`) | ✓ (`T4-02, T4-03, T4-04, T4-06`) |
| F09: Combat, Blasters, Corpses, Tracking & `special.c` | 5 | 5 | ✓ (`T3-09`) | ✓ (`T4-02, T4-07`) |
| F10: Force Spells, Standard Skills & SW Skills | 6 | 6 | ✓ (`T3-10`) | ✓ (`T4-07`) |
| F11: Modern OLC (`olc`/`olc2`), Legacy `build` & `#REPAIRS` | 6 | 6 | ✓ (`T3-11`) | ✓ (`T4-04, T4-05`) |
| F12: Crafting System (`craft.c` + `craft_recipes.dat`) | 6 | 6 | ✓ (`T3-12`) | ✓ (`T4-04, T4-05`) |
| F13: World Handler, Resets & Ticks (`handler`/`reset`/`update`) | 6 | 6 | ✓ (`T3-13`) | ✓ (`T4-02`) |
| F14: MUDProgs (`mud_prog`/`mud_comm`), Admin & `grub` | 6 | 6 | ✓ (`T3-14, T3-22`) | ✓ (`T4-02, T4-09`) |
| F15: Gameplay, Shops, Vendors & Clans/Planets | 7 | 6 | ✓ (`T3-15`) | ✓ (`T4-04, T4-06`) |
| F16: Comms, Aliases, Boards, Arena, Trivia & Bounty | 6 | 6 | ✓ (`T3-16`) | ✓ (`T4-06, T4-07`) |
| F17: Space, Ships, Templates (`2701..2762`) & Planets | 6 | 6 | ✓ (`T3-17`) | ✓ (`T4-08`) |
| F18: Build & Toolchain (`Makefile`, `bin/startup`, dead files) | 6 | 6 | ✓ (`T3-18`) | ✓ (`T4-01`) |

## Suite Files
- `tests/e2e/`: `wsl_env.py`, `telnet_client.py`, `static_scanners.py`, `framework.py`, `manifest.py`, `run_e2e.py`, `__init__.py`
- `tests/e2e/tiers/`: `__init__.py`, `tier1_f01_09.py`, `tier2_f01_09.py`, `tier1_f10_18.py`, `tier2_f10_18.py`, `tier3_pairwise.py`, `tier4_workloads.py`
- `tests/persistence/`: `bounty_recovery_test.py`, `clan_roster_test.py`, `clone_save_test.py`, `home_recovery_test.py`

## Operational Notes
1. **Fixtures**: Immortal fixture uses `"Immtest"` (`Toplevel 110`, `CommandGroupEx 0..9 -1`); legacy DES `crypt(3)` fixture uses `"Legacydes"` (`seed_des_legacy_fixture`).
2. **Tier 4 `--feature` filter**: `run_e2e.py --tier 4 --mode gate` runs all 9 Tier 4 scenarios; `--feature Fxx` matches exact `spec.feature` strings (`F01..F18` for Tiers 1–3, comma-joined multi-feature strings for Tier 4).
3. **Auction Daytime Clock Tests (`T1-F15-02`, `T2-F15-04`)**: Use a deterministic boot-time `clock_hour` fixture (`time_info.hour` inside `9..18` for happy-path auction settlement vs outside `9..18` for nighttime rejection) so both cases run deterministically in `gate` mode with `0` skips.
