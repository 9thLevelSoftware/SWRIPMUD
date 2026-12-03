#!/usr/bin/env python3
"""ABI enum and bitmask baseline capture and regression verifier for SWRIPMUD.

Captures exact integer values and bit indices from `src/mud.h` and `src/const.c`
for all persisted/ABI-sensitive enum and bitflag domains, and verifies in
`--verify` mode that no surviving constant shifts numeric value or bit index.
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path
from typing import Any


RESERVED_NAME_RE = re.compile(r"^_(?:AFF_)?[Rr][Ee][Ss][Ee][Rr][Vv][Ee][Dd]_")

CATEGORY_ORDER: tuple[str, ...] = (
    "item_types",
    "apply_types",
    "wear_locations",
    "affected_by_types",
    "exit_flags",
    "attack_types",
    "defense_types",
    "condition_types",
    "connection_types",
    "sector_types",
    "prog_types",
    "npc_race",
)


def detect_repo_root(explicit_repo: str | None) -> Path:
    if explicit_repo:
        root = Path(explicit_repo).resolve()
        if not (root / "src" / "mud.h").is_file() or not (root / "src" / "const.c").is_file():
            raise FileNotFoundError(f"Could not find src/mud.h and src/const.c under {root}")
        return root

    here = Path(__file__).resolve()
    for parent in [here.parent, *here.parents]:
        if (parent / "src" / "mud.h").is_file() and (parent / "src" / "const.c").is_file():
            return parent

    cwd = Path.cwd().resolve()
    if (cwd / "src" / "mud.h").is_file() and (cwd / "src" / "const.c").is_file():
        return cwd

    raise FileNotFoundError("Unable to locate SWRIPMUD repository root; pass --repo <path>")


def strip_c_comments(text: str) -> str:
    """Strip C/C++ /* ... */ and // ... comments while preserving string literals."""
    out: list[str] = []
    i = 0
    n = len(text)
    while i < n:
        ch = text[i]
        if ch == '"':
            out.append(ch)
            i += 1
            while i < n:
                c2 = text[i]
                out.append(c2)
                if c2 == "\\" and i + 1 < n:
                    i += 1
                    out.append(text[i])
                elif c2 == '"':
                    i += 1
                    break
                i += 1
        elif ch == "'" :
            out.append(ch)
            i += 1
            while i < n:
                c2 = text[i]
                out.append(c2)
                if c2 == "\\" and i + 1 < n:
                    i += 1
                    out.append(text[i])
                elif c2 == "'":
                    i += 1
                    break
                i += 1
        elif ch == "/" and i + 1 < n and text[i + 1] == "*":
            i += 2
            while i + 1 < n and not (text[i] == "*" and text[i + 1] == "/"):
                if text[i] == "\n":
                    out.append("\n")
                i += 1
            i += 2
        elif ch == "/" and i + 1 < n and text[i + 1] == "/":
            i += 2
            while i < n and text[i] != "\n":
                i += 1
        else:
            out.append(ch)
            i += 1
    return "".join(out)


def _strip_outer_parens(expr: str) -> str:
    s = expr.strip()
    while s.startswith("(") and s.endswith(")"):
        depth = 0
        balanced = True
        for idx, ch in enumerate(s):
            if ch == "(":
                depth += 1
            elif ch == ")":
                depth -= 1
                if depth == 0 and idx != len(s) - 1:
                    balanced = False
                    break
        if balanced and depth == 0:
            s = s[1:-1].strip()
        else:
            break
    return s


def eval_c_int_expr(
    expr: str,
    symbols: dict[str, tuple[int, int | None]],
) -> tuple[int, int | None]:
    """Evaluate a C constant expression (decimal, hex, BVxx, 1U << k, or symbol).

    Returns (integer_value, bit_index_or_none).
    """
    s = _strip_outer_parens(expr)
    if not s:
        raise ValueError("Empty constant expression")

    # Handle BVxx directly or via symbol table
    if s in symbols:
        return symbols[s]

    m_bv = re.fullmatch(r"BV(\d{2})", s)
    if m_bv:
        bit_idx = int(m_bv.group(1), 10)
        return (1 << bit_idx, bit_idx)

    # Shift expression: 1 << k, 1U << k, 1ULL << k
    m_shift = re.fullmatch(r"1[uUlL]*\s*<<\s*(.+)", s)
    if m_shift:
        rhs_val, _ = eval_c_int_expr(m_shift.group(1), symbols)
        return (1 << rhs_val, rhs_val)

    # Hex literal (with optional sign and U/L suffix)
    m_hex = re.fullmatch(r"([+-]?0[xX][0-9a-fA-F]+)[uUlL]*", s)
    if m_hex:
        val = int(m_hex.group(1), 16)
        bit_idx = (val.bit_length() - 1) if val > 0 and (val & (val - 1)) == 0 else None
        return (val, bit_idx)

    # Decimal integer literal (with optional sign and U/L suffix)
    m_dec = re.fullmatch(r"([+-]?\d+)[uUlL]*", s)
    if m_dec:
        val = int(m_dec.group(1), 10)
        return (val, None)

    raise ValueError(f"Cannot evaluate C constant expression: {expr!r}")


def parse_enums(clean_header: str, symbols: dict[str, tuple[int, int | None]]) -> dict[str, dict[str, dict[str, Any]]]:
    """Parse typedef enum / enum blocks from comment-stripped src/mud.h."""
    enums_by_name: dict[str, dict[str, dict[str, Any]]] = {}

    pattern = re.compile(
        r"(?:typedef\s+)?enum\s*(?P<tag>[A-Za-z_][A-Za-z0-9_]*)?\s*\{(?P<body>[^}]*)\}\s*(?P<alias>[A-Za-z_][A-Za-z0-9_]*)?\s*;",
        re.DOTALL,
    )

    for m in pattern.finditer(clean_header):
        tag = m.group("tag") or ""
        alias = m.group("alias") or ""
        enum_name = alias or tag
        if not enum_name:
            continue

        entries: dict[str, dict[str, Any]] = {}
        next_val = 0
        for raw_item in m.group("body").split(","):
            item = raw_item.strip()
            if not item:
                continue
            if "=" in item:
                ident, rhs = item.split("=", 1)
                ident = ident.strip()
                rhs = rhs.strip()
                val, bit_idx = eval_c_int_expr(rhs, symbols)
            else:
                ident = item
                val = next_val
                bit_idx = None

            entries[ident] = {"value": val, "bit_index": bit_idx}
            symbols[ident] = (val, bit_idx)
            next_val = val + 1

        enums_by_name[enum_name] = entries

    return enums_by_name


def parse_defines(clean_header: str) -> dict[str, tuple[int, int | None]]:
    """Parse simple single-line #define constants (including BV00..BV31) from src/mud.h."""
    # Join backslash line continuations first
    joined = re.sub(r"\\\r?\n", " ", clean_header)
    symbols: dict[str, tuple[int, int | None]] = {}

    define_re = re.compile(r"^\s*#\s*define\s+([A-Za-z_][A-Za-z0-9_]*)[ \t]+(.+?)\s*$", re.MULTILINE)
    pending: list[tuple[str, str]] = []

    for m in define_re.finditer(joined):
        name = m.group(1)
        rhs = m.group(2).strip()
        # Skip function-like macros: `#define FOO(x)` won't match above because `(` follows name,
        # unless there is a space before `(`, which shouldn't be treated as object macro.
        pending.append((name, rhs))

    # Multi-pass resolution so forward-referenced or BV-referenced macros resolve cleanly
    for _ in range(4):
        progressed = False
        for name, rhs in pending:
            if name in symbols:
                continue
            try:
                val, bit_idx = eval_c_int_expr(rhs, symbols)
                symbols[name] = (val, bit_idx)
                progressed = True
            except ValueError:
                continue
        if not progressed:
            break

    return symbols


def parse_npc_race(
    clean_const_c: str,
    symbols: dict[str, tuple[int, int | None]],
) -> dict[str, dict[str, Any]]:
    """Parse `npc_race[]` entries with numeric IDs 0..59 from src/const.c."""
    m = re.search(
        r"const\s+flag_name\s+npc_race\s*\[\s*\]\s*=\s*\{(?P<body>.*?)\}\s*;",
        clean_const_c,
        re.DOTALL,
    )
    if not m:
        raise ValueError("Could not locate `const flag_name npc_race[]` in src/const.c")

    body = m.group("body")
    pair_re = re.compile(r'\{\s*([^,{}]+?)\s*,\s*(?:"([^"]*)"|nullptr|NULL|0)\s*\}')

    entries: dict[str, dict[str, Any]] = {}
    for pm in pair_re.finditer(body):
        expr = pm.group(1).strip()
        label = pm.group(2)
        if label is None:
            # Terminator { (size_t)-1, nullptr }
            break
        val, _ = eval_c_int_expr(expr, symbols)
        if 0 <= val <= 59:
            entries[label] = {"value": val, "bit_index": None}

    return entries


def capture_snapshot(repo_root: Path) -> dict[str, Any]:
    mud_h_path = repo_root / "src" / "mud.h"
    const_c_path = repo_root / "src" / "const.c"

    mud_h_clean = strip_c_comments(mud_h_path.read_text(encoding="utf-8", errors="replace"))
    const_c_clean = strip_c_comments(const_c_path.read_text(encoding="utf-8", errors="replace"))

    symbols = parse_defines(mud_h_clean)
    enums = parse_enums(mud_h_clean, symbols)

    def pick_enum(*candidates: str) -> dict[str, dict[str, Any]]:
        for cand in candidates:
            if cand in enums:
                return enums[cand]
        raise ValueError(f"Could not find enum matching any of {candidates} in src/mud.h")

    # For affected_by_types (AffectFlags), enum ordinals 0..31 ARE the bit indices in FlagSet.
    raw_aff = pick_enum("affected_by_types", "AffectFlags")
    affected_by: dict[str, dict[str, Any]] = {}
    for k, info in raw_aff.items():
        val = info["value"]
        # Store bit_index = val for non-sentinel flag bits (0..63, excluding AFF_NONE=-1 and AFF_MAX)
        is_sentinel = k in ("AFF_NONE", "AFF_MAX") or val < 0
        affected_by[k] = {
            "value": val,
            "bit_index": None if is_sentinel else val,
        }

    def collect_defines(pred) -> dict[str, dict[str, Any]]:
        out: dict[str, dict[str, Any]] = {}
        for name, (val, bit_idx) in symbols.items():
            if pred(name):
                out[name] = {"value": val, "bit_index": bit_idx}
        return out

    categories: dict[str, dict[str, dict[str, Any]]] = {
        "item_types": pick_enum("item_types"),
        "apply_types": pick_enum("apply_types"),
        "wear_locations": pick_enum("wear_locations"),
        "affected_by_types": affected_by,
        "exit_flags": collect_defines(lambda n: n.startswith("EX_")),
        "attack_types": collect_defines(lambda n: n.startswith("ATCK_")),
        "defense_types": collect_defines(lambda n: n.startswith("DFND_")),
        "condition_types": pick_enum("condition_types", "conditions"),
        "connection_types": pick_enum("connection_types"),
        "sector_types": pick_enum("sector_types"),
        "prog_types": collect_defines(lambda n: n.endswith("_PROG")),
        "npc_race": parse_npc_race(const_c_clean, symbols),
    }

    for cat in CATEGORY_ORDER:
        if not categories.get(cat):
            raise ValueError(f"Captured empty category {cat!r}")

    counts = {cat: len(categories[cat]) for cat in CATEGORY_ORDER}
    return {
        "schema_version": 1,
        "sources": {
            "mud_h": "src/mud.h",
            "const_c": "src/const.c",
        },
        "counts": counts,
        "total_constants": sum(counts.values()),
        "categories": categories,
    }


def verify_against_baseline(
    baseline: dict[str, Any],
    current: dict[str, Any],
) -> tuple[bool, dict[str, Any]]:
    base_cats: dict[str, dict[str, dict[str, Any]]] = baseline.get("categories", {})
    curr_cats: dict[str, dict[str, dict[str, Any]]] = current.get("categories", {})

    failures: list[dict[str, Any]] = []
    category_reports: dict[str, Any] = {}

    for cat in CATEGORY_ORDER:
        if cat not in base_cats:
            failures.append({"category": cat, "error": "missing_from_baseline"})
            continue
        if cat not in curr_cats:
            failures.append({"category": cat, "error": "missing_from_current"})
            continue

        base_entries = base_cats[cat]
        curr_entries = curr_cats[cat]

        surviving_count = 0
        retired_names: list[str] = []
        reserved_names: list[str] = []
        new_names: list[str] = []

        # Map baseline values & bit indices for conflict detection
        base_values_by_slot: dict[int, list[str]] = {}
        for bname, binfo in base_entries.items():
            base_values_by_slot.setdefault(binfo["value"], []).append(bname)

        # 1. Check all baseline entries: surviving must match exact value & bit_index
        surviving_values: set[int] = set()
        for bname, binfo in base_entries.items():
            if bname in curr_entries:
                cinfo = curr_entries[bname]
                if cinfo["value"] != binfo["value"] or cinfo.get("bit_index") != binfo.get("bit_index"):
                    failures.append(
                        {
                            "category": cat,
                            "constant": bname,
                            "error": "value_or_bit_shifted",
                            "baseline": binfo,
                            "current": cinfo,
                        }
                    )
                else:
                    surviving_count += 1
                    surviving_values.add(cinfo["value"])
            else:
                retired_names.append(bname)

        # 2. Check new/renamed constants in current
        for cname, cinfo in curr_entries.items():
            if cname in base_entries:
                continue
            if RESERVED_NAME_RE.match(cname):
                reserved_names.append(cname)
                if cinfo["value"] in surviving_values:
                    failures.append(
                        {
                            "category": cat,
                            "constant": cname,
                            "error": "reserved_slot_conflicts_with_surviving",
                            "current": cinfo,
                        }
                    )
            else:
                new_names.append(cname)
                if cinfo["value"] in base_values_by_slot:
                    failures.append(
                        {
                            "category": cat,
                            "constant": cname,
                            "error": "new_constant_conflicts_with_baseline_slot",
                            "current": cinfo,
                            "conflicting_baseline": base_values_by_slot[cinfo["value"]],
                        }
                    )

        category_reports[cat] = {
            "baseline_count": len(base_entries),
            "current_count": len(curr_entries),
            "surviving_count": surviving_count,
            "retired_count": len(retired_names),
            "reserved_count": len(reserved_names),
            "new_count": len(new_names),
            "retired": retired_names,
            "reserved": reserved_names,
            "new": new_names,
        }

    ok = len(failures) == 0
    return ok, {
        "passed": ok,
        "failure_count": len(failures),
        "failures": failures,
        "categories": category_reports,
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Capture and verify SWRIPMUD ABI enum/bitflag stability.")
    parser.add_argument("--repo", default=None, help="Path to SWRIPMUD repo root")
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--capture", metavar="OUT_JSON", help="Capture ABI baseline JSON to OUT_JSON")
    mode.add_argument("--verify", metavar="BASELINE_JSON", help="Verify current src/ against BASELINE_JSON")
    args = parser.parse_args(argv)

    repo_root = detect_repo_root(args.repo)
    current = capture_snapshot(repo_root)

    if args.capture:
        out_path = Path(args.capture)
        out_path.parent.mkdir(parents=True, exist_ok=True)
        out_path.write_text(json.dumps(current, indent=2) + "\n", encoding="utf-8")
        print(f"Captured ABI baseline ({current['total_constants']} constants across {len(CATEGORY_ORDER)} categories) -> {out_path}")
        for cat in CATEGORY_ORDER:
            print(f"  {cat}: {current['counts'][cat]}")
        return 0

    baseline_path = Path(args.verify)
    if not baseline_path.is_file():
        print(f"ERROR: Baseline file not found: {baseline_path}", file=sys.stderr)
        return 2

    baseline = json.loads(baseline_path.read_text(encoding="utf-8"))
    ok, report = verify_against_baseline(baseline, current)

    status = "PASS" if ok else "FAIL"
    print(f"[{status}] abi_enum_diff against {baseline_path} (failures={report['failure_count']})")
    for cat in CATEGORY_ORDER:
        cr = report["categories"].get(cat, {})
        print(
            f"  {cat}: baseline={cr.get('baseline_count', 0)} current={cr.get('current_count', 0)} "
            f"surviving={cr.get('surviving_count', 0)} retired={cr.get('retired_count', 0)} "
            f"reserved={cr.get('reserved_count', 0)} new={cr.get('new_count', 0)}"
        )

    if not ok:
        print("\nABI Verification Failures:", file=sys.stderr)
        for f in report["failures"]:
            print(f"  - {json.dumps(f)}", file=sys.stderr)
        return 1

    return 0


if __name__ == "__main__":
    sys.exit(main())
