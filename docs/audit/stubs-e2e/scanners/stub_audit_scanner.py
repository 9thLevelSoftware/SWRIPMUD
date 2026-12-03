#!/usr/bin/env python3
"""Phase 0 static stub-audit scanner for SWRIPMUD.

Strictly read-only over the repository (`src/`, `area/`, `system/`, `space/`,
`planets/`, `clans/`, `boards/`, `tests/e2e/manifest.py`). Reuses parsing helpers
from `tests/e2e/static_scanners.py` and emits 5 JSON lead inventories under
`docs/audit/stubs-e2e/scanners/`:

1. empty_and_short_functions.json
2. enum_switch_and_flag_coverage.json
3. command_skill_help_matrix.json
4. struct_field_persistence_matrix.json
5. data_and_test_stub_scan.json
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from collections import defaultdict
from pathlib import Path
from typing import Any

# Allow importing tests/e2e/static_scanners.py without mutating repo
SCRIPT_PATH = Path(__file__).resolve()


def _import_static_scanners(repo: Path):
    e2e_dir = str(repo / "tests" / "e2e")
    if e2e_dir not in sys.path:
        sys.path.insert(0, e2e_dir)
    import static_scanners as ss  # type: ignore

    return ss


# ---------------------------------------------------------------------------
# Generic C/C++ tokenization & statement helpers
# ---------------------------------------------------------------------------

STUB_MARKER_PATTERNS: list[tuple[str, re.Pattern[str]]] = [
    ("TODO", re.compile(r"\bTODO\b", re.IGNORECASE)),
    ("FIXME", re.compile(r"\bFIXME\b", re.IGNORECASE)),
    ("HACK", re.compile(r"\bHACK\b", re.IGNORECASE)),
    ("XXX", re.compile(r"\bXXX\b", re.IGNORECASE)),
    ("not implemented", re.compile(r"\bnot\s+implemented\b", re.IGNORECASE)),
    ("unavailable", re.compile(r"\bunavailable\b", re.IGNORECASE)),
    ("disabled", re.compile(r"\bdisabled\b", re.IGNORECASE)),
    ("under construction", re.compile(r"\bunder\s+construction\b", re.IGNORECASE)),
    ("placeholder", re.compile(r"\bplaceholder\b", re.IGNORECASE)),
]

EXTRA_STUB_PHRASES: list[tuple[str, re.Pattern[str]]] = [
    ("coming soon", re.compile(r"\bcoming\s+soon\b", re.IGNORECASE)),
    ("unimplemented", re.compile(r"\bunimplemented\b", re.IGNORECASE)),
]


def _classify_line_regions(raw_text: str) -> list[tuple[int, str, str]]:
    """Return per-line `(lineno, comment_text, string_text)` preserving exact line numbers."""
    lines_comments: list[list[str]] = []
    lines_strings: list[list[str]] = []
    for _ in raw_text.splitlines():
        lines_comments.append([])
        lines_strings.append([])
    if not lines_comments:
        return []

    n = len(raw_text)
    i = 0
    line_idx = 0
    state = "NORMAL"

    def ensure_line(idx: int) -> None:
        while len(lines_comments) <= idx:
            lines_comments.append([])
            lines_strings.append([])

    while i < n:
        ch = raw_text[i]
        nxt = raw_text[i + 1] if i + 1 < n else ""
        if state == "NORMAL":
            if ch == "\n":
                line_idx += 1
                ensure_line(line_idx)
                i += 1
            elif ch == "/" and nxt == "/":
                i += 2
                state = "LINE_COMMENT"
            elif ch == "/" and nxt == "*":
                i += 2
                state = "BLOCK_COMMENT"
            elif ch == '"':
                i += 1
                state = "STRING"
            elif ch == "'":
                i += 1
                state = "CHAR"
            else:
                i += 1
        elif state == "LINE_COMMENT":
            if ch == "\n":
                line_idx += 1
                ensure_line(line_idx)
                state = "NORMAL"
            else:
                lines_comments[line_idx].append(ch)
            i += 1
        elif state == "BLOCK_COMMENT":
            if ch == "*" and nxt == "/":
                i += 2
                state = "NORMAL"
            elif ch == "\n":
                line_idx += 1
                ensure_line(line_idx)
                i += 1
            else:
                lines_comments[line_idx].append(ch)
                i += 1
        elif state == "STRING":
            if ch == "\\" and i + 1 < n:
                nxt_ch = raw_text[i + 1]
                if nxt_ch == "\n":
                    line_idx += 1
                    ensure_line(line_idx)
                else:
                    lines_strings[line_idx].append(ch + nxt_ch)
                i += 2
            elif ch == '"':
                state = "NORMAL"
                i += 1
            elif ch == "\n":
                line_idx += 1
                ensure_line(line_idx)
                i += 1
            else:
                lines_strings[line_idx].append(ch)
                i += 1
        elif state == "CHAR":
            if ch == "\\" and i + 1 < n:
                if raw_text[i + 1] == "\n":
                    line_idx += 1
                    ensure_line(line_idx)
                i += 2
            elif ch == "'":
                state = "NORMAL"
                i += 1
            elif ch == "\n":
                line_idx += 1
                ensure_line(line_idx)
                i += 1
            else:
                i += 1

    return [
        (idx + 1, "".join(lines_comments[idx]), "".join(lines_strings[idx]))
        for idx in range(len(lines_comments))
    ]


def _split_top_level_statements(body_masked: str, body_unmasked: str) -> list[str]:
    """Split a C/C++ function body into top-level statement texts (excluding pp lines)."""
    # Remove preprocessor directive lines while preserving character positions is not needed here;
    # filter lines starting with '#' after optional whitespace.
    filtered_m_lines: list[str] = []
    filtered_u_lines: list[str] = []
    for ml, ul in zip(body_masked.splitlines(), body_unmasked.splitlines()):
        if re.match(r"^\s*#", ul):
            continue
        filtered_m_lines.append(ml)
        filtered_u_lines.append(ul)

    bm = "\n".join(filtered_m_lines)
    bu = "\n".join(filtered_u_lines)

    stmts: list[str] = []
    paren_depth = 0
    brace_depth = 0
    start = 0
    i = 0
    n = len(bm)
    while i < n:
        ch = bm[i]
        if ch == "(":
            paren_depth += 1
        elif ch == ")":
            paren_depth = max(0, paren_depth - 1)
        elif ch == "{":
            brace_depth += 1
        elif ch == "}":
            brace_depth = max(0, brace_depth - 1)
            if brace_depth == 0 and paren_depth == 0:
                seg = bu[start : i + 1].strip()
                if seg:
                    stmts.append(seg)
                start = i + 1
        elif ch == ";" and paren_depth == 0 and brace_depth == 0:
            seg = bu[start : i + 1].strip()
            if seg:
                stmts.append(seg)
            start = i + 1
        i += 1
    tail = bu[start:].strip()
    if tail:
        stmts.append(tail)
    return stmts


def _extract_if0_blocks(raw_text: str) -> list[dict[str, Any]]:
    """Find `#if 0` preprocessor blocks with matching `#endif` line numbers."""
    lines = raw_text.splitlines()
    blocks: list[dict[str, Any]] = []
    stack: list[tuple[int, bool, str]] = []
    for idx, line in enumerate(lines, start=1):
        s = line.strip()
        if re.match(r"^#\s*if\s+0\b", s):
            stack.append((idx, True, line.rstrip()))
        elif re.match(r"^#\s*if(?:def|ndef)?\b", s):
            stack.append((idx, False, line.rstrip()))
        elif re.match(r"^#\s*endif\b", s):
            if stack:
                start_ln, is_if0, header_line = stack.pop()
                if is_if0:
                    preview = "\n".join(lines[start_ln - 1 : min(idx, start_ln + 4)])
                    blocks.append(
                        {
                            "kind": "#if 0",
                            "start_line": start_ln,
                            "end_line": idx,
                            "line_count": idx - start_ln + 1,
                            "header": header_line,
                            "preview": preview,
                        }
                    )
    return blocks


# ---------------------------------------------------------------------------
# Scanner 1: empty_and_short_functions.json
# ---------------------------------------------------------------------------


def build_empty_and_short_functions(repo: Path, ss: Any, files: list[Any]) -> dict[str, Any]:
    c_files = [sf for sf in files if not sf.is_header]
    h_files = [sf for sf in files if sf.is_header]

    all_functions: list[dict[str, Any]] = []
    zero_stmt_funcs: list[dict[str, Any]] = []
    trivial_return_funcs: list[dict[str, Any]] = []
    single_msg_stub_funcs: list[dict[str, Any]] = []
    if0_blocks: list[dict[str, Any]] = []
    dead_if_false_blocks: list[dict[str, Any]] = []
    excluded_mud_fmt_check_count = 0
    marker_hits: list[dict[str, Any]] = []

    trivial_target_returns = {"", "0", "FALSE", "false", "rNONE", "NULL", "nullptr"}
    trivial_other_returns = {"TRUE", "true", "1", "-1"}

    msg_call_re = re.compile(
        r"^(?:send_to_char|send_to_char_color|send_to_pager|send_to_pager_color|"
        r"ch_printf|ch_printf_color|pager_printf|pager_printf_color|"
        r"bug|log_string|act|write_to_buffer|send_to_desc)\s*\(",
        re.DOTALL,
    )

    for sf in files:
        # 1. Function spans from active_text (exact line numbers preserved)
        spans = ss.extract_function_spans(sf.active_text)
        active_masked = ss.mask_string_and_char_literals(sf.active_text)
        raw_offsets = ss.make_newline_offsets(sf.raw)

        for fname, params, bo, bc in spans:
            start_line = ss.line_of_offset(sf.newline_offsets, bo)
            end_line = ss.line_of_offset(sf.newline_offsets, bc)
            body_u = sf.active_text[bo + 1 : bc]
            body_m = active_masked[bo + 1 : bc]
            stmts = _split_top_level_statements(body_m, body_u)
            stmt_count = len(stmts)
            line_count = end_line - start_line + 1

            raw_body = sf.raw[bo + 1 : bc] if bc <= len(sf.raw) else body_u
            has_raw_ifdef = bool(re.search(r"^\s*#\s*if", raw_body, re.MULTILINE))

            fn_entry = {
                "file": sf.rel_path,
                "is_header": sf.is_header,
                "function": fname,
                "params": " ".join(params.split()),
                "start_line": start_line,
                "end_line": end_line,
                "line_count": line_count,
                "statement_count": stmt_count,
                "has_preprocessor_inside": has_raw_ifdef,
            }
            all_functions.append(fn_entry)

            if stmt_count == 0:
                zero_stmt_funcs.append(
                    {
                        **fn_entry,
                        "raw_body_preview": raw_body.strip()[:240],
                    }
                )
            elif stmt_count == 1:
                s0 = stmts[0].strip()
                m_ret = re.match(r"^return(?:\s+(.*?))?\s*;$", s0, re.DOTALL)
                if m_ret:
                    expr = (m_ret.group(1) or "").strip()
                    is_target = expr in trivial_target_returns
                    is_other = expr in trivial_other_returns
                    if is_target or is_other:
                        trivial_return_funcs.append(
                            {
                                **fn_entry,
                                "return_expr": expr if expr else "<void>",
                                "is_target_trivial_return": is_target,
                                "statement": s0,
                            }
                        )
                elif msg_call_re.match(s0):
                    single_msg_stub_funcs.append(
                        {
                            **fn_entry,
                            "pattern": "single_message_no_return",
                            "statements": stmts,
                        }
                    )
            elif stmt_count == 2:
                s0, s1 = stmts[0].strip(), stmts[1].strip()
                m_ret = re.match(r"^return(?:\s+(.*?))?\s*;$", s1, re.DOTALL)
                if msg_call_re.match(s0) and m_ret:
                    single_msg_stub_funcs.append(
                        {
                            **fn_entry,
                            "pattern": "single_message_then_return",
                            "return_expr": (m_ret.group(1) or "<void>").strip(),
                            "statements": stmts,
                        }
                    )
            elif stmt_count <= 4 and line_count <= 20:
                # Check for short guard + single message + return (common MUD stub)
                msg_stmts = [s for s in stmts if msg_call_re.match(s.strip())]
                ret_stmts = [s for s in stmts if re.match(r"^return\b", s.strip())]
                has_stub_word = any(
                    re.search(
                        r"\b(?:not\s+implemented|unavailable|disabled|under\s+construction|coming\s+soon|placeholder|stub)\b",
                        s,
                        re.IGNORECASE,
                    )
                    for s in stmts
                )
                if (len(msg_stmts) == 1 and len(ret_stmts) >= 1 and has_stub_word) or (
                    len(msg_stmts) == 1
                    and stmt_count == 3
                    and re.match(r"^if\s*\(", stmts[0].strip())
                    and bool(ret_stmts)
                    and "return;" in stmts[0]
                ):
                    single_msg_stub_funcs.append(
                        {
                            **fn_entry,
                            "pattern": "guarded_single_message_stub",
                            "statements": stmts,
                        }
                    )

        # 2. #if 0 blocks
        for blk in _extract_if0_blocks(sf.raw):
            if0_blocks.append({"file": sf.rel_path, **blk})

        # 3. if (0) / if (false) blocks in comment-stripped text (excluding mud_fmt_check)
        cs_offsets = ss.make_newline_offsets(sf.comment_stripped)
        cs_lines = sf.comment_stripped.splitlines()
        for m in re.finditer(r"\bif\s*\(\s*(0|false)\s*\)", sf.comment_stripped):
            ln = ss.line_of_offset(cs_offsets, m.start())
            ctx_window = " ".join(cs_lines[max(0, ln - 1) : min(len(cs_lines), ln + 2)])
            if "mud_fmt_check" in ctx_window:
                excluded_mud_fmt_check_count += 1
                continue
            dead_if_false_blocks.append(
                {
                    "file": sf.rel_path,
                    "kind": f"if ({m.group(1)})",
                    "line": ln,
                    "snippet": cs_lines[ln - 1].strip() if ln - 1 < len(cs_lines) else "",
                }
            )

        # 4. TODO/FIXME/HACK/XXX/not implemented/unavailable/disabled/under construction/placeholder
        for lineno, c_text, s_text in _classify_line_regions(sf.raw):
            raw_line = sf.raw.splitlines()[lineno - 1] if lineno - 1 < len(sf.raw.splitlines()) else ""
            for label, pat in STUB_MARKER_PATTERNS + EXTRA_STUB_PHRASES:
                in_comment = bool(c_text and pat.search(c_text))
                in_string = bool(s_text and pat.search(s_text))
                in_raw = bool(pat.search(raw_line))
                if in_comment or in_string or in_raw:
                    # Skip noisy false positive on mud_fmt_check or standard #ifndef
                    scope = "comment" if in_comment else ("string_literal" if in_string else "code_or_identifier")
                    marker_hits.append(
                        {
                            "file": sf.rel_path,
                            "line": lineno,
                            "marker": label,
                            "is_primary_marker": any(lbl == label for lbl, _ in STUB_MARKER_PATTERNS),
                            "scope": scope,
                            "snippet": raw_line.strip()[:220],
                        }
                    )

    primary_marker_counts: dict[str, int] = defaultdict(int)
    for mh in marker_hits:
        if mh["is_primary_marker"]:
            primary_marker_counts[mh["marker"]] += 1

    trivial_target_only = [f for f in trivial_return_funcs if f["is_target_trivial_return"]]

    return {
        "scanner": "empty_and_short_functions",
        "files_scanned": {
            "total": len(files),
            "c_files": len(c_files),
            "h_files": len(h_files),
            "paths": [sf.rel_path for sf in files],
        },
        "summary": {
            "total_function_spans": len(all_functions),
            "zero_statement_functions_count": len(zero_stmt_funcs),
            "trivial_return_target_count": len(trivial_target_only),
            "trivial_return_all_count": len(trivial_return_funcs),
            "single_message_stub_functions_count": len(single_msg_stub_funcs),
            "if0_blocks_count": len(if0_blocks),
            "dead_if_zero_or_false_count": len(dead_if_false_blocks),
            "excluded_mud_fmt_check_count": excluded_mud_fmt_check_count,
            "marker_hits_total_count": len(marker_hits),
            "primary_marker_hits_count": sum(primary_marker_counts.values()),
            "primary_marker_breakdown": dict(sorted(primary_marker_counts.items())),
        },
        "zero_statement_functions": zero_stmt_funcs,
        "trivial_return_functions": trivial_return_funcs,
        "single_message_stub_functions": single_msg_stub_funcs,
        "if0_blocks": if0_blocks,
        "dead_if_zero_or_false_blocks": dead_if_false_blocks,
        "marker_hits": marker_hits,
        "all_function_spans": all_functions,
    }


# ---------------------------------------------------------------------------
# Scanner 2: enum_switch_and_flag_coverage.json
# ---------------------------------------------------------------------------

TARGET_PREFIXES = (
    "ITEM_",
    "APPLY_",
    "WEAR_",
    "ROOM_",
    "EX_",
    "ACT_",
    "PLR_",
    "AFF_",
    "SHIP_",
    "TAR_",
    "SECT_",
    "CON_",
)

PREFIX_REGEX = re.compile(r"^(ITEM|APPLY|WEAR|ROOM|EX|ACT|PLR|AFF|SHIP|TAR|SECT|CON)_[A-Z0-9_]+$")


def _extract_header_constants(h_files: list[Any], ss: Any) -> list[dict[str, Any]]:
    constants: dict[str, dict[str, Any]] = {}

    for sf in h_files:
        text = sf.active_text
        offsets = sf.newline_offsets

        # 1. Enum definitions: typedef enum [tag] { ... } [alias]; or enum [tag] { ... };
        for m in re.finditer(r"\b(?:typedef\s+)?enum\b(?:\s+[A-Za-z_]\w*)?\s*\{", text):
            open_idx = m.end() - 1
            close_idx = ss.find_matching_brace(text, open_idx)
            tail = text[close_idx + 1 : close_idx + 80]
            m_alias = re.match(r"^\s*([A-Za-z_]\w*)\s*;", tail)
            enum_name = m_alias.group(1) if m_alias else "<anonymous>"
            body = text[open_idx + 1 : close_idx]
            # Strip preprocessor lines inside enum body
            body_clean = "\n".join(
                ln if not re.match(r"^\s*#", ln) else "" for ln in body.splitlines()
            )
            for item_m in re.finditer(r"\b([A-Za-z_][A-Za-z0-9_]*)\b(?:\s*=\s*[^,}]+)?", body_clean):
                sym = item_m.group(1)
                if PREFIX_REGEX.match(sym):
                    ln = ss.line_of_offset(offsets, open_idx + 1 + item_m.start())
                    prefix = sym.split("_", 1)[0] + "_"
                    constants.setdefault(
                        sym,
                        {
                            "name": sym,
                            "prefix": prefix,
                            "kind": "enum",
                            "enum_type": enum_name,
                            "file": sf.rel_path,
                            "line": ln,
                            "is_sentinel": sym.endswith("_MAX") or sym.startswith("MAX_") or sym.endswith("_NONE") or sym.endswith("_NULL"),
                            "is_vnum_or_limit": "_VNUM_" in sym or "_START_" in sym or sym.startswith("ROOM_AUTH_"),
                        },
                    )

        # 2. #define constants in headers (non-function-like)
        for ln_no, line in enumerate(sf.comment_stripped.splitlines(), start=1):
            m_def = re.match(r"^\s*#\s*define\s+([A-Za-z_][A-Za-z0-9_]*)(?:\s+(.*))?$", line)
            if not m_def:
                continue
            sym = m_def.group(1)
            # Ignore function-like macros (`#define FOO(x)`)
            after_sym = line[m_def.end(1) :]
            if after_sym.startswith("("):
                continue
            if PREFIX_REGEX.match(sym):
                prefix = sym.split("_", 1)[0] + "_"
                constants.setdefault(
                    sym,
                    {
                        "name": sym,
                        "prefix": prefix,
                        "kind": "define",
                        "enum_type": None,
                        "file": sf.rel_path,
                        "line": ln_no,
                        "is_sentinel": sym.endswith("_MAX") or sym.startswith("MAX_") or sym.endswith("_NONE") or sym.endswith("_NULL"),
                        "is_vnum_or_limit": "_VNUM_" in sym or "_START_" in sym or sym.startswith("ROOM_AUTH_"),
                    },
                )

    return sorted(constants.values(), key=lambda c: (c["prefix"], c["file"], c["line"], c["name"]))


def build_enum_switch_and_flag_coverage(ss: Any, files: list[Any]) -> dict[str, Any]:
    h_files = [sf for sf in files if sf.is_header]
    c_files = [sf for sf in files if not sf.is_header]

    constants = _extract_header_constants(h_files, ss)
    const_map = {c["name"]: c for c in constants}
    all_names_re = re.compile(
        r"\b((?:ITEM|APPLY|WEAR|ROOM|EX|ACT|PLR|AFF|SHIP|TAR|SECT|CON)_[A-Z0-9_]+)\b"
    )

    stats: dict[str, dict[str, Any]] = {}
    for c in constants:
        stats[c["name"]] = {
            **c,
            "definition_count": 1,
            "case_count": 0,
            "write_count": 0,
            "read_count": 0,
            "tables_c_refs": 0,
            "total_c_refs": 0,
            "non_table_c_refs": 0,
            "files_referencing": set(),
            "sample_locations": [],
        }

    write_bit_macros = {
        "BV_SET_BIT", "BV_REMOVE_BIT", "BV_TOGGLE_BIT",
        "SET_BIT", "REMOVE_BIT", "TOGGLE_BIT",
        "xSET_BIT", "xREMOVE_BIT", "xTOGGLE_BIT",
    }
    read_bit_macros = {
        "BV_IS_SET", "IS_SET", "xIS_SET", "IN_ROOM_FLAG",
    }
    empty_case_arms: list[dict[str, Any]] = []
    empty_case_re = re.compile(
        r"\bcase\s+((?:ITEM|APPLY|WEAR|ROOM|EX|ACT|PLR|AFF|SHIP|TAR|SECT|CON)_[A-Z0-9_]+)\s*:\s*break\s*;"
    )

    for sf in c_files:
        masked = ss.mask_string_and_char_literals(sf.active_text)
        for em in empty_case_re.finditer(masked):
            ln_no = ss.line_of_offset(sf.newline_offsets, em.start())
            empty_case_arms.append(
                {
                    "name": em.group(1),
                    "file": sf.rel_path,
                    "line": ln_no,
                }
            )
        lines = masked.splitlines()
        is_tables = sf.rel_path == "src/tables.c"

        for ln_no, line in enumerate(lines, start=1):
            if not line.strip():
                continue
            for m in all_names_re.finditer(line):
                sym = m.group(1)
                if sym not in stats:
                    continue
                st = stats[sym]
                st["total_c_refs"] += 1
                st["files_referencing"].add(sf.rel_path)
                if len(st["sample_locations"]) < 5:
                    st["sample_locations"].append(f"{sf.rel_path}:{ln_no}")
                if is_tables:
                    st["tables_c_refs"] += 1
                else:
                    st["non_table_c_refs"] += 1

                # Classify occurrence: case, write, or read
                prefix_ctx = line[: m.start()]
                suffix_ctx = line[m.end() :]
                is_case = bool(re.search(r"\bcase\s+$", prefix_ctx) and re.match(r"^\s*:", suffix_ctx))
                if is_case:
                    st["case_count"] += 1
                    continue

                # Check write patterns: `= SYM` (not `==`) or `SET_BIT(..., SYM)`
                is_assign = bool(re.search(r"(?<![=!<>])=\s*$", prefix_ctx))
                is_bit_write = False
                is_bit_read = False
                for wm in write_bit_macros:
                    if re.search(rf"\b{wm}\s*\([^;)]*$", prefix_ctx):
                        is_bit_write = True
                        break
                if not is_bit_write:
                    for rm in read_bit_macros:
                        if re.search(rf"\b{rm}\s*\([^;)]*$", prefix_ctx):
                            is_bit_read = True
                            break

                if is_assign or is_bit_write:
                    st["write_count"] += 1
                elif is_bit_read or not is_tables:
                    st["read_count"] += 1

        # Count additional header definitions if defined multiple times across headers
    for sf in h_files:
        masked = ss.mask_string_and_char_literals(sf.active_text)
        # Count occurrences in headers beyond the first definition
        for sym, st in stats.items():
            pass

    entries: list[dict[str, Any]] = []
    unhandled_non_sentinel: list[dict[str, Any]] = []
    write_only_non_sentinel: list[dict[str, Any]] = []
    by_prefix: dict[str, dict[str, int]] = defaultdict(
        lambda: {"total": 0, "unhandled_non_sentinel": 0, "write_only_non_sentinel": 0, "with_case_arm": 0}
    )

    for sym in sorted(stats.keys(), key=lambda k: (stats[k]["prefix"], stats[k]["line"], k)):
        st = stats[sym]
        st["files_referencing"] = sorted(st["files_referencing"])
        entries.append(st)

        bp = by_prefix[st["prefix"]]
        bp["total"] += 1
        if st["case_count"] > 0:
            bp["with_case_arm"] += 1

        if not st["is_sentinel"] and not st["is_vnum_or_limit"]:
            if st["non_table_c_refs"] == 0:
                bp["unhandled_non_sentinel"] += 1
                unhandled_non_sentinel.append(
                    {
                        "name": st["name"],
                        "prefix": st["prefix"],
                        "kind": st["kind"],
                        "file": st["file"],
                        "line": st["line"],
                        "tables_c_refs": st["tables_c_refs"],
                    }
                )
            elif st["write_count"] > 0 and st["read_count"] == 0 and st["case_count"] == 0:
                bp["write_only_non_sentinel"] += 1
                write_only_non_sentinel.append(
                    {
                        "name": st["name"],
                        "prefix": st["prefix"],
                        "file": st["file"],
                        "line": st["line"],
                        "write_count": st["write_count"],
                        "tables_c_refs": st["tables_c_refs"],
                        "sample_locations": st["sample_locations"],
                    }
                )

    return {
        "scanner": "enum_switch_and_flag_coverage",
        "prefixes_audited": list(TARGET_PREFIXES),
        "summary": {
            "total_constants_extracted": len(entries),
            "unhandled_non_sentinel_count": len(unhandled_non_sentinel),
            "write_only_non_sentinel_count": len(write_only_non_sentinel),
            "empty_case_arms_count": len(empty_case_arms),
            "by_prefix": dict(sorted(by_prefix.items())),
        },
        "unhandled_non_sentinel_constants": unhandled_non_sentinel,
        "write_only_non_sentinel_constants": write_only_non_sentinel,
        "empty_case_arms": empty_case_arms,
        "constants": entries,
    }


# ---------------------------------------------------------------------------
# Scanner 3: command_skill_help_matrix.json
# ---------------------------------------------------------------------------


def _parse_help_are(path: Path) -> list[dict[str, Any]]:
    if not path.is_file():
        return []
    lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
    topics: list[dict[str, Any]] = []
    in_helps = False
    i = 0
    while i < len(lines):
        s = lines[i].strip()
        if s == "#HELPS":
            in_helps = True
            i += 1
            continue
        if in_helps and s.startswith("#$") or (in_helps and s == "#0"):
            break
        if not in_helps:
            i += 1
            continue
        if not s:
            i += 1
            continue
        # Help header line: `<level> <keywords...>` ending in `~` (possibly spanning multiple lines, usually 1)
        m_hdr = re.match(r"^(-?\d+)\s+(.*)$", s)
        if m_hdr:
            level = int(m_hdr.group(1))
            hdr_rest = m_hdr.group(2)
            hdr_line = i + 1
            while not hdr_rest.rstrip().endswith("~") and i + 1 < len(lines):
                i += 1
                hdr_rest += " " + lines[i].strip()
            kw_raw = hdr_rest.rstrip()
            if kw_raw.endswith("~"):
                kw_raw = kw_raw[:-1].strip()
            if level == 0 and kw_raw == "$":
                break
            # Tokenize quoted and unquoted keywords
            keywords: list[str] = []
            for km in re.finditer(r'"([^"]+)"|\'([^\']+)\'|(\S+)', kw_raw):
                tok = km.group(1) or km.group(2) or km.group(3)
                if tok:
                    keywords.append(tok.strip())
            # Read body until a line ending with ~ (or standalone ~)
            body_lines: list[str] = []
            i += 1
            while i < len(lines):
                bl = lines[i]
                if bl.rstrip().endswith("~"):
                    stripped_tail = bl.rstrip()[:-1]
                    if stripped_tail:
                        body_lines.append(stripped_tail)
                    break
                body_lines.append(bl)
                i += 1
            body_text = "\n".join(body_lines).strip()
            topics.append(
                {
                    "line": hdr_line,
                    "level": level,
                    "raw_keywords": kw_raw,
                    "keywords": keywords,
                    "body_len": len(body_text),
                    "body_preview": body_text[:180],
                    "is_placeholder_body": len(body_text) == 0
                    or body_text.strip() in {".", "None", "TBD", "TODO"}
                    or bool(re.search(r"\b(?:not implemented|under construction|coming soon|placeholder)\b", body_text, re.IGNORECASE)),
                }
            )
        i += 1
    return topics


def _parse_spec_wiring(special_sf: Any) -> tuple[dict[str, str], dict[str, str], dict[str, int]]:
    declared_c: dict[str, int] = {}
    spec_fwd: dict[str, str] = {}
    spec_rev: dict[str, str] = {}
    if not special_sf:
        return spec_fwd, spec_rev, declared_c

    for m in re.finditer(r"\bDECLARE_SPEC_FUN\s*\(\s*([A-Za-z0-9_]+)\s*\)", special_sf.active_text):
        declared_c[m.group(1)] = special_sf.newline_offsets and 0 or 0
        # line lookup
    offsets = special_sf.newline_offsets
    for m in re.finditer(r"\bDECLARE_SPEC_FUN\s*\(\s*([A-Za-z0-9_]+)\s*\)", special_sf.active_text):
        declared_c[m.group(1)] = (
            len(special_sf.active_text[: m.start()].splitlines())
        )

    for m in re.finditer(
        r'!\s*str_cmp\s*\(\s*\w+\s*,\s*"([^"]+)"\s*\)\s*\)\s*return\s+([A-Za-z0-9_]+)\s*;',
        special_sf.active_text,
    ):
        spec_fwd[m.group(1)] = m.group(2)
    for m in re.finditer(
        r'==\s*([A-Za-z0-9_]+)\s*\)\s*return\s+"([^"]+)"\s*;',
        special_sf.active_text,
    ):
        spec_rev[m.group(1)] = m.group(2)
    return spec_fwd, spec_rev, declared_c


def build_command_skill_help_matrix(repo: Path, ss: Any, mk: Any, files: list[Any]) -> dict[str, Any]:
    h_files = [sf for sf in files if sf.is_header]
    c_files = [sf for sf in files if not sf.is_header]

    # 1. Header declarations (DECLARE_DO_FUN, DECLARE_SPELL_FUN, DECLARE_SPEC_FUN)
    declared_do: dict[str, list[str]] = defaultdict(list)
    declared_spell: dict[str, list[str]] = defaultdict(list)
    declared_spec_hdr: dict[str, list[str]] = defaultdict(list)

    for sf in h_files:
        for ln_no, line in enumerate(sf.active_text.splitlines(), start=1):
            if re.match(r"^\s*#\s*define\b", line):
                continue
            for m in re.finditer(r"\bDECLARE_DO_FUN\s*\(\s*([A-Za-z0-9_]+)\s*\)", line):
                declared_do[m.group(1)].append(f"{sf.rel_path}:{ln_no}")
            for m in re.finditer(r"\bDECLARE_SPELL_FUN\s*\(\s*([A-Za-z0-9_]+)\s*\)", line):
                declared_spell[m.group(1)].append(f"{sf.rel_path}:{ln_no}")
            for m in re.finditer(r"\bDECLARE_SPEC_FUN\s*\(\s*([A-Za-z0-9_]+)\s*\)", line):
                declared_spec_hdr[m.group(1)].append(f"{sf.rel_path}:{ln_no}")

    # 2. C definitions
    defined_do: dict[str, str] = {}
    defined_spell: dict[str, str] = {}
    defined_spec: dict[str, str] = {}
    non_command_helpers = {
        "do_game",
        "do_end_game",
        "do_look_str",
        "do_note",
        "do_showstatistic_web",
        "do_craft_build",
        "do_mudprog",
    }

    for sf in c_files:
        for fname, params, bo, _bc in ss.extract_function_spans(sf.active_text):
            ln_no = ss.line_of_offset(sf.newline_offsets, bo)
            loc = f"{sf.rel_path}:{ln_no}"
            if fname.startswith("do_") and fname not in non_command_helpers and "CHAR_DATA" in params:
                defined_do[fname] = loc
            elif fname.startswith("spell_") and "int" in params:
                defined_spell[fname] = loc
            elif fname.startswith("spec_") and "CHAR_DATA" in params and fname not in {"spec_lookup"}:
                defined_spec[fname] = loc

    # 3. tables.c & special.c mappings
    tables_sf = next((f for f in files if f.rel_path == "src/tables.c"), None)
    wiring = (
        ss._extract_tables_c_wiring(tables_sf, mk, "post-remediation")
        if tables_sf
        else {"skill_fwd": {}, "skill_rev": {}, "spell_fwd": {}, "spell_rev": {}}
    )
    special_sf = next((f for f in files if f.rel_path == "src/special.c"), None)
    spec_fwd, spec_rev, declared_spec_c = _parse_spec_wiring(special_sf)

    # 4. Data files: commands.dat, skills.dat, craft_recipes.dat, socials.dat
    cmds = ss._parse_tilde_stanzas(repo / "system" / "commands.dat", "#COMMAND")
    skills = ss._parse_tilde_stanzas(repo / "system" / "skills.dat", "#SKILL")
    crafts = ss._parse_tilde_stanzas(repo / "system" / "craft_recipes.dat", "#CRAFT")
    socials = ss._parse_tilde_stanzas(repo / "system" / "socials.dat", "#SOCIAL")

    cmds_by_code: dict[str, list[dict[str, Any]]] = defaultdict(list)
    cmd_names: set[str] = set()
    for c in cmds:
        cname = (c.get("name") or "").strip()
        if cname:
            cmd_names.add(cname.lower())
        code = (c.get("code") or "").strip()
        if code:
            cmds_by_code[code].append({"name": cname, "level": c.get("level"), "line": c.get("line")})

    skills_by_code: dict[str, list[dict[str, Any]]] = defaultdict(list)
    skill_names: set[str] = set()
    skill_gsns: set[str] = set()
    for sk in skills:
        sname = (sk.get("name") or "").strip()
        if sname:
            skill_names.add(sname.lower())
        if sk.get("gsn"):
            skill_gsns.add(sk["gsn"].strip().lower())
        code = (sk.get("code") or "").strip()
        if code:
            skills_by_code[code].append({"name": sname, "type": sk.get("type"), "line": sk.get("line")})

    craft_by_gsn: dict[str, list[dict[str, Any]]] = defaultdict(list)
    craft_names: set[str] = set()
    for cr in crafts:
        crname = (cr.get("name") or "").strip()
        if crname:
            craft_names.add(crname.lower())
        gsn = (cr.get("gsn") or "").strip()
        if gsn:
            craft_by_gsn[gsn].append({"name": crname, "output_mode": cr.get("output_mode"), "disabled": cr.get("disabled", False), "line": cr.get("line")})

    social_names = {(so.get("name") or "").strip().lower() for so in socials if so.get("name")}

    # 5. Help topics in area/help.are
    help_topics = _parse_help_are(repo / "area" / "help.are")
    help_kw_index: dict[str, list[dict[str, Any]]] = defaultdict(list)
    for t in help_topics:
        for kw in t["keywords"]:
            help_kw_index[kw.lower()].append({"line": t["line"], "level": t["level"], "raw_keywords": t["raw_keywords"]})

    # Build symbol matrices
    all_do = sorted(
        set(declared_do.keys())
        | set(defined_do.keys())
        | set(wiring["skill_fwd"].values())
        | set(wiring["skill_rev"].keys())
        | {k for k in cmds_by_code.keys() if k.startswith("do_")}
        | {k for k in skills_by_code.keys() if k.startswith("do_")}
    )
    do_matrix: list[dict[str, Any]] = []
    do_orphans: list[dict[str, Any]] = []
    for sym in all_do:
        in_dat_cmds = cmds_by_code.get(sym, [])
        in_dat_skills = skills_by_code.get(sym, [])
        in_tables_fwd = sym in wiring["skill_fwd"].values()
        in_tables_rev = sym in wiring["skill_rev"]
        help_matches: list[str] = []
        for entry in in_dat_cmds + in_dat_skills:
            nm = entry["name"].lower()
            if nm in help_kw_index:
                help_matches.append(entry["name"])
        row = {
            "symbol": sym,
            "declared_in_headers": declared_do.get(sym, []),
            "defined_in_c": defined_do.get(sym),
            "in_tables_fwd": in_tables_fwd,
            "in_tables_rev": in_tables_rev,
            "commands_dat": in_dat_cmds,
            "skills_dat": in_dat_skills,
            "help_topics_matched": sorted(set(help_matches)),
            "has_help_topic": len(help_matches) > 0,
        }
        do_matrix.append(row)
        if not in_dat_cmds and not in_dat_skills:
            do_orphans.append(row)
        elif not declared_do.get(sym) or not defined_do.get(sym) or not in_tables_fwd or not in_tables_rev:
            do_orphans.append(row)

    all_spell = sorted(
        set(declared_spell.keys())
        | set(defined_spell.keys())
        | set(wiring["spell_fwd"].values())
        | set(wiring["spell_rev"].keys())
        | {k for k in skills_by_code.keys() if k.startswith("spell_")}
    )
    spell_matrix: list[dict[str, Any]] = []
    spell_orphans: list[dict[str, Any]] = []
    for sym in all_spell:
        in_dat_skills = skills_by_code.get(sym, [])
        in_tables_fwd = sym in wiring["spell_fwd"].values()
        in_tables_rev = sym in wiring["spell_rev"]
        help_matches = [entry["name"] for entry in in_dat_skills if entry["name"].lower() in help_kw_index]
        row = {
            "symbol": sym,
            "declared_in_headers": declared_spell.get(sym, []),
            "defined_in_c": defined_spell.get(sym),
            "in_tables_fwd": in_tables_fwd,
            "in_tables_rev": in_tables_rev,
            "skills_dat": in_dat_skills,
            "help_topics_matched": sorted(set(help_matches)),
            "has_help_topic": len(help_matches) > 0,
        }
        spell_matrix.append(row)
        if not in_dat_skills or not in_tables_fwd or not in_tables_rev or not declared_spell.get(sym) or not defined_spell.get(sym):
            spell_orphans.append(row)

    all_spec = sorted(
        set(declared_spec_hdr.keys())
        | set(declared_spec_c.keys())
        | set(defined_spec.keys())
        | set(spec_fwd.values())
        | set(spec_rev.keys())
    )
    spec_matrix: list[dict[str, Any]] = []
    spec_orphans: list[dict[str, Any]] = []
    for sym in all_spec:
        in_fwd = sym in spec_fwd.values()
        in_rev = sym in spec_rev
        row = {
            "symbol": sym,
            "declared_in_headers": declared_spec_hdr.get(sym, []),
            "declared_in_special_c": f"src/special.c:{declared_spec_c[sym]}" if sym in declared_spec_c else None,
            "defined_in_c": defined_spec.get(sym),
            "in_spec_lookup": in_fwd,
            "in_lookup_spec": in_rev,
        }
        spec_matrix.append(row)
        if not defined_spec.get(sym) or not in_fwd or not in_rev:
            spec_orphans.append(row)

    # Commands and skills missing help topics
    commands_missing_help: list[dict[str, Any]] = []
    for c in cmds:
        nm = (c.get("name") or "").strip()
        if not nm:
            continue
        # Skip single-punctuation shorthand commands like ', ., :, ;, !
        if len(nm) == 1 and not nm.isalpha():
            continue
        if nm.lower() not in help_kw_index:
            commands_missing_help.append(
                {
                    "name": nm,
                    "code": c.get("code"),
                    "level": c.get("level"),
                    "line": c.get("line"),
                }
            )

    skills_missing_help: list[dict[str, Any]] = []
    for sk in skills:
        nm = (sk.get("name") or "").strip()
        if not nm or nm.lower() == "reserved":
            continue
        if nm.lower() not in help_kw_index:
            skills_missing_help.append(
                {
                    "name": nm,
                    "type": sk.get("type"),
                    "code": sk.get("code"),
                    "line": sk.get("line"),
                }
            )

    # Help topics that appear to document commands/skills/make* not present in live dat tables
    known_live_names = cmd_names | skill_names | craft_names | social_names | skill_gsns
    retired_make_names = {n.replace("do_", "", 1) for n in ss.RETIRED_DO_MAKE_NAMES}
    help_topics_referencing_missing: list[dict[str, Any]] = []
    help_placeholder_topics: list[dict[str, Any]] = []
    for t in help_topics:
        if t["is_placeholder_body"]:
            help_placeholder_topics.append(
                {
                    "line": t["line"],
                    "level": t["level"],
                    "raw_keywords": t["raw_keywords"],
                    "body_preview": t["body_preview"],
                }
            )
        kws_lower = [k.lower() for k in t["keywords"]]
        body_l = t["body_preview"].lower()
        has_syntax = "syntax" in body_l
        matched_retired = [k for k in kws_lower if k in retired_make_names]
        # Flag topics with Syntax: line whose keywords don't match any live cmd/skill/craft/social,
        # OR topics explicitly matching retired make* commands.
        if matched_retired or (
            has_syntax
            and kws_lower
            and not any(k in known_live_names for k in kws_lower)
        ):
            help_topics_referencing_missing.append(
                {
                    "line": t["line"],
                    "level": t["level"],
                    "keywords": t["keywords"],
                    "matched_retired_make": matched_retired,
                    "body_preview": t["body_preview"],
                }
            )

    craft_matrix = [
        {
            "name": cr.get("name"),
            "display_name": cr.get("display_name"),
            "gsn": cr.get("gsn"),
            "output_mode": cr.get("output_mode"),
            "result_vnum": cr.get("result_vnum"),
            "disabled": cr.get("disabled", False),
            "gsn_in_skills_dat": (cr.get("gsn") or "").strip().lower() in skill_names,
            "has_help_topic": (cr.get("name") or "").strip().lower() in help_kw_index
            or (cr.get("gsn") or "").strip().lower() in help_kw_index,
            "line": cr.get("line"),
        }
        for cr in crafts
    ]

    return {
        "scanner": "command_skill_help_matrix",
        "summary": {
            "do_functions_total": len(do_matrix),
            "do_functions_not_in_commands_or_skills_dat": sum(
                1 for r in do_matrix if not r["commands_dat"] and not r["skills_dat"]
            ),
            "do_orphans_or_incomplete_wiring_count": len(do_orphans),
            "spell_functions_total": len(spell_matrix),
            "spell_orphans_or_incomplete_wiring_count": len(spell_orphans),
            "spec_functions_total": len(spec_matrix),
            "spec_orphans_or_incomplete_wiring_count": len(spec_orphans),
            "commands_dat_count": len(cmds),
            "skills_dat_count": len(skills),
            "craft_recipes_dat_count": len(crafts),
            "help_topics_count": len(help_topics),
            "commands_missing_help_count": len(commands_missing_help),
            "skills_missing_help_count": len(skills_missing_help),
            "help_topics_referencing_missing_or_retired_count": len(help_topics_referencing_missing),
            "help_placeholder_topics_count": len(help_placeholder_topics),
        },
        "do_orphans_or_incomplete": do_orphans,
        "spell_orphans_or_incomplete": spell_orphans,
        "spec_orphans_or_incomplete": spec_orphans,
        "commands_missing_help": commands_missing_help,
        "skills_missing_help": skills_missing_help,
        "help_topics_referencing_missing_or_retired": help_topics_referencing_missing,
        "help_placeholder_topics": help_placeholder_topics,
        "craft_recipes_matrix": craft_matrix,
        "do_matrix": do_matrix,
        "spell_matrix": spell_matrix,
        "spec_matrix": spec_matrix,
    }


# ---------------------------------------------------------------------------
# Scanner 4: struct_field_persistence_matrix.json
# ---------------------------------------------------------------------------

CORE_PERSISTED_STRUCTS: list[str] = [
    "char_data",
    "pc_data",
    "obj_data",
    "obj_index_data",
    "room_index_data",
    "area_data",
    "ship_data",
    "planet_data",
    "clan_data",
    "shop_data",
    "board_data",
    "CraftRecipe",
]

STRUCT_SERIALIZER_MAP: dict[str, dict[str, list[str]]] = {
    "char_data": {
        "writers": ["fwrite_char", "fwrite_mobile", "fwrite_vendor"],
        "readers": ["fread_char", "fread_mobile", "fread_vendor", "load_char_obj"],
        "builders": ["oset", "mset", "olc_mobile"],
    },
    "pc_data": {
        "writers": ["fwrite_char", "fwrite_comments"],
        "readers": ["fread_char", "fread_comment", "load_char_obj"],
        "builders": ["mset"],
    },
    "obj_data": {
        "writers": ["fwrite_obj"],
        "readers": ["fread_obj_versioned", "fread_obj"],
        "builders": ["oset", "olc_object"],
    },
    "obj_index_data": {
        "writers": ["fold_area_file", "fold_area"],
        "readers": ["load_objects"],
        "builders": ["oset"],
    },
    "room_index_data": {
        "writers": ["fold_area_file", "fold_area"],
        "readers": ["load_rooms"],
        "builders": ["rset"],
    },
    "area_data": {
        "writers": ["fold_area_file", "fold_area"],
        "readers": ["load_area", "load_area_file"],
        "builders": ["aset"],
    },
    "ship_data": {
        "writers": ["save_ship_file"],
        "readers": ["fread_ship_internal", "fread_ship", "load_ship_file"],
        "builders": ["do_setship"],
    },
    "planet_data": {
        "writers": ["save_planet_file"],
        "readers": ["fread_planet", "load_planet_file"],
        "builders": ["do_setplanet"],
    },
    "clan_data": {
        "writers": ["save_clan_file"],
        "readers": ["fread_clan", "load_clan_file"],
        "builders": ["do_setclan"],
    },
    "shop_data": {
        "writers": ["fold_area_file", "fold_area"],
        "readers": ["load_shops", "load_repairs"],
        "builders": ["do_shops", "do_shopset", "do_repairset"],
    },
    "board_data": {
        "writers": ["write_boards_txt", "write_board"],
        "readers": ["read_board", "read_note", "load_boards"],
        "builders": ["do_bset"],
    },
    "CraftRecipe": {
        "writers": ["save_one_craft_recipe", "save_craft_recipes"],
        "readers": ["load_one_craft_recipe", "load_craft_recipes"],
        "builders": [],
    },
}


def _split_top_level_commas(text: str) -> list[str]:
    parts: list[str] = []
    angle = 0
    paren = 0
    start = 0
    for i, ch in enumerate(text):
        if ch == "<":
            angle += 1
        elif ch == ">":
            angle = max(0, angle - 1)
        elif ch == "(":
            paren += 1
        elif ch == ")":
            paren = max(0, paren - 1)
        elif ch == "," and angle == 0 and paren == 0:
            parts.append(text[start:i].strip())
            start = i + 1
    tail = text[start:].strip()
    if tail:
        parts.append(tail)
    return [p for p in parts if p]


def _parse_struct_fields_enhanced(files: list[Any], ss: Any) -> dict[str, dict[str, str]]:
    """Parse target structs cleanly, preserving fields after public:/private: and template commas."""
    db = ss.parse_struct_db(files)
    result: dict[str, dict[str, str]] = {s: dict(db.structs.get(s, {})) for s in CORE_PERSISTED_STRUCTS}

    # Re-parse target structs directly so `public:`/`private:` prefixes or template commas don't drop fields
    target_set = set(CORE_PERSISTED_STRUCTS)
    for sf in files:
        if not sf.is_header:
            continue
        text = sf.active_text
        for m in re.finditer(r"\b(?:typedef\s+)?(struct|class)\s+([A-Za-z_]\w*)(?:\s*:\s*[^{;]+)?\s*\{", text):
            name = m.group(2)
            if name not in target_set:
                continue
            open_idx = m.end() - 1
            close_idx = ss.find_matching_brace(text, open_idx)
            body = text[open_idx + 1 : close_idx]
            fields: dict[str, str] = {}
            depth = 0
            stmt_start = 0
            i = 0
            bn = len(body)
            while i < bn:
                c = body[i]
                if c == "{":
                    depth += 1
                elif c == "}":
                    depth = max(0, depth - 1)
                elif c == ";" and depth == 0:
                    stmt = body[stmt_start:i].strip()
                    stmt_start = i + 1
                    stmt = re.sub(r"^\s*(?:public|private|protected)\s*:\s*", "", stmt)
                    if not stmt or stmt.startswith("#") or "(" in stmt or stmt.startswith(("friend ", "using ", "typedef ")):
                        i += 1
                        continue
                    stmt_clean = re.sub(r"\s*=\s*[^,;]+", "", stmt)
                    stmt_clean = re.sub(r"\s*:\s*\d+", "", stmt_clean)
                    parts = _split_top_level_commas(stmt_clean)
                    if parts:
                        first = parts[0]
                        mf = re.match(r"^(.*?)([*&]*\s*[A-Za-z_]\w*)(?:\s*\[[^\]]*\])*$", first)
                        if mf and mf.group(1).strip():
                            base_t = mf.group(1).strip()
                            d0 = mf.group(2).strip()
                            ptr = "*" * d0.count("*")
                            n0 = re.sub(r"[*&\s]+", "", d0)
                            arr = " []" if "[" in first else ""
                            fields[n0] = (base_t + (" *" if ptr else "") + arr).strip()
                            for p in parts[1:]:
                                mp = re.match(r"^([*&]*)\s*([A-Za-z_]\w*)(?:\s*\[[^\]]*\])*$", p)
                                if mp:
                                    stars = "*" * mp.group(1).count("*")
                                    arr_p = " []" if "[" in p else ""
                                    fields[mp.group(2)] = (base_t + (" *" if stars else "") + arr_p).strip()
                i += 1
            if fields:
                result[name] = fields
    return result


def _extract_olc2_schemas(olc2_sf: Any, ss: Any) -> dict[str, dict[str, list[str]]]:
    """Map struct_name -> field_name -> list of OLC2 schema keys."""
    mapping: dict[str, dict[str, list[str]]] = defaultdict(lambda: defaultdict(list))
    if not olc2_sf:
        return mapping
    text = olc2_sf.active_text
    # Map OLC2 struct types to canonical struct names
    type_aliases = {
        "ROOM_INDEX_DATA": "room_index_data",
        "OBJ_DATA": "obj_data",
        "CHAR_DATA": "char_data",
        "SHOP_DATA": "shop_data",
        "CraftRecipe": "CraftRecipe",
    }
    # Match make_olc_*<TYPE>( "key", &TYPE::member, ... )
    for m in re.finditer(
        r'make_olc_\w+\s*(?:<\s*([A-Za-z_]\w*)\s*>)?\s*\(\s*"([^"]+)"\s*,\s*&([A-Za-z_]\w*)::([A-Za-z_]\w*)',
        text,
    ):
        schema_key = m.group(2)
        cpp_type = m.group(3)
        member = m.group(4)
        canon = type_aliases.get(cpp_type, cpp_type)
        mapping[canon][member].append(schema_key)
    return mapping


def build_struct_field_persistence_matrix(ss: Any, files: list[Any]) -> dict[str, Any]:
    c_files = [sf for sf in files if not sf.is_header]
    struct_fields = _parse_struct_fields_enhanced(files, ss)

    # Index all function bodies in src/*.c by function name
    fn_bodies_by_name: dict[str, list[tuple[str, str]]] = defaultdict(list)
    masked_c_texts: list[tuple[str, str]] = []
    for sf in c_files:
        masked = ss.mask_string_and_char_literals(sf.active_text)
        masked_c_texts.append((sf.rel_path, masked))
        for fname, _params, bo, bc in ss.extract_function_spans(sf.active_text):
            body_masked = ss.mask_string_and_char_literals(sf.active_text[bo + 1 : bc])
            fn_bodies_by_name[fname].append((sf.rel_path, body_masked))

    olc2_sf = next((f for f in files if f.rel_path == "src/olc2.c"), None)
    olc2_map = _extract_olc2_schemas(olc2_sf, ss)

    structs_out: dict[str, Any] = {}
    anomalies_olc2_unpersisted: list[dict[str, Any]] = []
    anomalies_write_only: list[dict[str, Any]] = []
    anomalies_load_only: list[dict[str, Any]] = []
    anomalies_unused: list[dict[str, Any]] = []

    total_fields = 0
    for sname in CORE_PERSISTED_STRUCTS:
        fields = struct_fields.get(sname, {})
        spec = STRUCT_SERIALIZER_MAP[sname]
        writer_bodies = [b for fn in spec["writers"] for _, b in fn_bodies_by_name.get(fn, [])]
        reader_bodies = [b for fn in spec["readers"] for _, b in fn_bodies_by_name.get(fn, [])]
        builder_bodies = [b for fn in spec["builders"] for _, b in fn_bodies_by_name.get(fn, [])]

        field_rows: list[dict[str, Any]] = []
        counts_by_status: dict[str, int] = defaultdict(int)

        for fname, ftype in fields.items():
            total_fields += 1
            mem_re = re.compile(rf"(?:->|\.|::)\s*{re.escape(fname)}\b")
            writer_refs = sum(len(mem_re.findall(b)) for b in writer_bodies)
            reader_refs = sum(len(mem_re.findall(b)) for b in reader_bodies)
            builder_refs = sum(len(mem_re.findall(b)) for b in builder_bodies)
            total_c_refs = sum(len(mem_re.findall(mt)) for _, mt in masked_c_texts)
            olc2_keys = olc2_map.get(sname, {}).get(fname, [])

            is_link_or_runtime = fname in {"next", "prev", "next_in_room", "prev_in_room", "next_content", "prev_content", "first_content", "last_content", "game"} or ftype.endswith("*") and fname.startswith(("first_", "last_", "next_", "prev_"))

            if total_c_refs == 0:
                status = "unused_in_c"
            elif writer_refs > 0 and reader_refs > 0:
                status = "persisted_symmetric"
            elif writer_refs > 0 and reader_refs == 0:
                status = "write_only_in_serializer"
            elif reader_refs > 0 and writer_refs == 0:
                status = "load_only_in_serializer"
            elif olc2_keys:
                status = "olc2_editable_not_persisted"
            elif builder_refs > 0:
                status = "builder_editable_not_persisted"
            else:
                status = "runtime_only_or_unpersisted"

            counts_by_status[status] += 1
            row = {
                "field": fname,
                "type": ftype,
                "writer_refs": writer_refs,
                "reader_refs": reader_refs,
                "builder_refs": builder_refs,
                "olc2_schema_keys": olc2_keys,
                "total_c_member_refs": total_c_refs,
                "is_link_or_runtime_hint": is_link_or_runtime,
                "status": status,
            }
            field_rows.append(row)

            if status == "olc2_editable_not_persisted":
                anomalies_olc2_unpersisted.append({"struct": sname, **row})
            elif status == "write_only_in_serializer":
                anomalies_write_only.append({"struct": sname, **row})
            elif status == "load_only_in_serializer":
                anomalies_load_only.append({"struct": sname, **row})
            elif status == "unused_in_c":
                anomalies_unused.append({"struct": sname, **row})

        structs_out[sname] = {
            "serializers": spec,
            "field_count": len(field_rows),
            "status_counts": dict(sorted(counts_by_status.items())),
            "fields": field_rows,
        }

    return {
        "scanner": "struct_field_persistence_matrix",
        "summary": {
            "structs_audited": len(CORE_PERSISTED_STRUCTS),
            "total_fields_audited": total_fields,
            "olc2_editable_not_persisted_count": len(anomalies_olc2_unpersisted),
            "write_only_in_serializer_count": len(anomalies_write_only),
            "load_only_in_serializer_count": len(anomalies_load_only),
            "unused_in_c_count": len(anomalies_unused),
        },
        "anomalies": {
            "olc2_editable_not_persisted": anomalies_olc2_unpersisted,
            "write_only_in_serializer": anomalies_write_only,
            "load_only_in_serializer": anomalies_load_only,
            "unused_in_c": anomalies_unused,
        },
        "structs": structs_out,
    }


# ---------------------------------------------------------------------------
# Scanner 5: data_and_test_stub_scan.json
# ---------------------------------------------------------------------------


def _scan_area_stubs(repo: Path, ss: Any) -> dict[str, Any]:
    area_dir = repo / "area"
    active_names = ss._read_list_file(area_dir / "area.lst")
    active_set = set(active_names)

    all_area_files = sorted(
        p.name
        for p in area_dir.iterdir()
        if p.is_file()
        and p.name not in {"area.lst", "help.are", "shutdown.txt"}
        and not p.name.endswith(".bak")
    )
    unreferenced = sorted(f for f in all_area_files if f not in active_set)

    if_rand_zero: list[dict[str, Any]] = []
    unavailable_protos: list[dict[str, Any]] = []
    placeholder_descs: list[dict[str, Any]] = []

    placeholder_values = {"none", "tbd", "todo", "placeholder", "under construction", "not implemented", "coming soon"}

    scan_files = sorted(
        p for p in area_dir.iterdir()
        if p.is_file() and p.name not in {"area.lst", "shutdown.txt"} and not p.name.endswith(".bak")
    )
    for p in scan_files:
        text = p.read_text(encoding="utf-8", errors="replace")
        lines = text.splitlines()
        cur_section = ""
        cur_vnum = ""
        is_active = p.name in active_set or p.name == "help.are"

        for idx, line in enumerate(lines, start=1):
            s = line.strip()
            if s.startswith("#") and s[1:].isalpha():
                cur_section = s
            elif re.match(r"^#\d+$", s):
                cur_vnum = s

            if re.search(r"\bif\s+rand\s*\(\s*0\s*\)", s, re.IGNORECASE):
                if_rand_zero.append(
                    {
                        "file": f"area/{p.name}",
                        "active": is_active,
                        "line": idx,
                        "section": cur_section,
                        "vnum": cur_vnum,
                        "snippet": s,
                    }
                )

            if "Unavailable prototype" in line or re.match(r"^\*\s*(?:Unavailable|DISABLED|TODO)\b", s, re.IGNORECASE):
                unavailable_protos.append(
                    {
                        "file": f"area/{p.name}",
                        "active": is_active,
                        "line": idx,
                        "snippet": s,
                    }
                )

        # Check placeholder/empty descriptions in #ROOMS / #MOBILES / #OBJECTS (active non-help areas)
        if p.name != "help.are":
            i = 0
            while i < len(lines):
                s = lines[i].strip()
                if re.match(r"^#(\d+)$", s) and s != "#0":
                    vnum = int(s[1:])
                    # Look ahead a few lines for tilde strings containing placeholder words
                    for j in range(i + 1, min(len(lines), i + 15)):
                        lj = lines[j].strip()
                        if lj.endswith("~"):
                            val = lj[:-1].strip()
                            if val.lower() in placeholder_values:
                                placeholder_descs.append(
                                    {
                                        "file": f"area/{p.name}",
                                        "active": is_active,
                                        "line": j + 1,
                                        "vnum": vnum,
                                        "value": val,
                                    }
                                )
                            elif re.search(r"\b(?:TODO|TBD|placeholder|under construction|not implemented)\b", val, re.IGNORECASE):
                                placeholder_descs.append(
                                    {
                                        "file": f"area/{p.name}",
                                        "active": is_active,
                                        "line": j + 1,
                                        "vnum": vnum,
                                        "value": val[:120],
                                    }
                                )
                        if re.match(r"^#\d+$", lj):
                            break
                i += 1

    return {
        "active_area_count": len(active_names),
        "unreferenced_area_files": unreferenced,
        "if_rand_zero_count": len(if_rand_zero),
        "if_rand_zero": if_rand_zero,
        "unavailable_prototype_count": len(unavailable_protos),
        "unavailable_prototypes": unavailable_protos,
        "placeholder_description_count": len(placeholder_descs),
        "placeholder_descriptions": placeholder_descs,
    }


def _scan_dir_assets(repo: Path, ss: Any) -> dict[str, Any]:
    zero_byte_files: list[str] = []
    empty_list_files: list[dict[str, Any]] = []

    dirs_to_scan = ["space", "planets", "clans", "boards", "system"]
    inventory: dict[str, Any] = {}

    for dname in dirs_to_scan:
        dpath = repo / dname
        if not dpath.is_dir():
            continue
        files_info: list[dict[str, Any]] = []
        for p in sorted(dpath.iterdir()):
            if not p.is_file():
                continue
            sz = p.stat().st_size
            rel = f"{dname}/{p.name}"
            files_info.append({"file": rel, "bytes": sz})
            if sz == 0:
                zero_byte_files.append(rel)
            if p.suffix in {".lst", ".txt"} or p.name == "boards.txt":
                raw = p.read_text(encoding="utf-8", errors="replace").strip()
                if raw in {"", "$", "#END"}:
                    empty_list_files.append({"file": rel, "content": raw})
        inventory[dname] = {"file_count": len(files_info), "zero_byte_count": sum(1 for f in files_info if f["bytes"] == 0)}

    # Unreferenced assets checks
    ship_lst = set(ss._read_list_file(repo / "space" / "ship.lst"))
    space_lst = set(ss._read_list_file(repo / "space" / "space.lst"))
    all_space_files = {p.name for p in (repo / "space").iterdir() if p.is_file()} if (repo / "space").is_dir() else set()
    space_manifests = {"ship.lst", "space.lst"}
    unreferenced_space_files = sorted(
        f for f in all_space_files - space_manifests - ship_lst - space_lst
    )

    planet_lst = set(ss._read_list_file(repo / "planets" / "planet.lst"))
    all_planet_files = {p.name for p in (repo / "planets").iterdir() if p.is_file()} if (repo / "planets").is_dir() else set()
    unreferenced_planet_files = sorted(all_planet_files - {"planet.lst"} - planet_lst)

    clan_lst = set(ss._read_list_file(repo / "clans" / "clan.lst"))
    clan_expected = clan_lst | {f"{c}.mem" for c in clan_lst}
    all_clan_files = {p.name for p in (repo / "clans").iterdir() if p.is_file()} if (repo / "clans").is_dir() else set()
    unreferenced_clan_files = sorted(all_clan_files - {"clan.lst"} - clan_expected)

    boards_stanzas = ss._read_boards_txt_stanzas(repo / "boards" / "boards.txt")
    board_note_files = {b["filename"] for b in boards_stanzas if "filename" in b}
    all_board_files = {p.name for p in (repo / "boards").iterdir() if p.is_file()} if (repo / "boards").is_dir() else set()
    unreferenced_board_files = sorted(all_board_files - {"boards.txt"} - board_note_files)

    return {
        "directory_summary": inventory,
        "zero_byte_files": zero_byte_files,
        "empty_list_files": empty_list_files,
        "space": {
            "ship_lst_count": len(ship_lst),
            "space_lst_count": len(space_lst),
            "total_files": len(all_space_files),
            "unreferenced_files_count": len(unreferenced_space_files),
            "unreferenced_files": unreferenced_space_files,
        },
        "planets": {
            "planet_lst_count": len(planet_lst),
            "unreferenced_files_count": len(unreferenced_planet_files),
            "unreferenced_files": unreferenced_planet_files,
        },
        "clans": {
            "clan_lst_count": len(clan_lst),
            "unreferenced_files_count": len(unreferenced_clan_files),
            "unreferenced_files": unreferenced_clan_files,
        },
        "boards": {
            "boards_txt_entries_count": len(boards_stanzas),
            "unreferenced_files_count": len(unreferenced_board_files),
            "unreferenced_files": unreferenced_board_files,
        },
    }


def _scan_manifest_py(repo: Path) -> dict[str, Any]:
    mpath = repo / "tests" / "e2e" / "manifest.py"
    ns: dict[str, Any] = {}
    exec(compile(mpath.read_text(encoding="utf-8", errors="replace"), str(mpath), "exec"), ns)
    expected_cases: dict[str, tuple[int, str]] = ns.get("EXPECTED_CASES", {})
    excluded_cases: dict[str, str] = ns.get("EXCLUDED_CASES", {})

    excluded_list: list[dict[str, Any]] = []
    for cid, reason in sorted(excluded_cases.items()):
        m = re.match(r"^T(\d+)-(?:(F\d+)-)?(\d+)$", cid)
        tier = int(m.group(1)) if m else None
        feature = m.group(2) if m and m.group(2) else None
        excluded_list.append(
            {
                "id": cid,
                "tier": tier,
                "feature": feature,
                "reason": reason,
            }
        )

    return {
        "file": "tests/e2e/manifest.py",
        "expected_cases_count": len(expected_cases),
        "excluded_cases_count": len(excluded_list),
        "excluded_cases": excluded_list,
    }


def build_data_and_test_stub_scan(repo: Path, ss: Any) -> dict[str, Any]:
    area_scan = _scan_area_stubs(repo, ss)
    dir_scan = _scan_dir_assets(repo, ss)
    manifest_scan = _scan_manifest_py(repo)

    return {
        "scanner": "data_and_test_stub_scan",
        "summary": {
            "area_unreferenced_files_count": len(area_scan["unreferenced_area_files"]),
            "area_if_rand_zero_count": area_scan["if_rand_zero_count"],
            "area_unavailable_prototype_count": area_scan["unavailable_prototype_count"],
            "area_placeholder_description_count": area_scan["placeholder_description_count"],
            "zero_byte_files_count": len(dir_scan["zero_byte_files"]),
            "empty_list_files_count": len(dir_scan["empty_list_files"]),
            "space_unreferenced_files_count": dir_scan["space"]["unreferenced_files_count"],
            "planets_unreferenced_files_count": dir_scan["planets"]["unreferenced_files_count"],
            "clans_unreferenced_files_count": dir_scan["clans"]["unreferenced_files_count"],
            "boards_unreferenced_files_count": dir_scan["boards"]["unreferenced_files_count"],
            "e2e_expected_cases_count": manifest_scan["expected_cases_count"],
            "e2e_excluded_cases_count": manifest_scan["excluded_cases_count"],
        },
        "area_scan": area_scan,
        "asset_directories": dir_scan,
        "e2e_manifest": manifest_scan,
    }


# ---------------------------------------------------------------------------
# Entrypoint
# ---------------------------------------------------------------------------


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Phase 0 static stub-audit scanner")
    parser.add_argument("--repo", default=str(SCRIPT_PATH.parents[4]), help="Repository root path")
    parser.add_argument(
        "--out-dir",
        default=str(SCRIPT_PATH.parent),
        help="Directory to write the 5 JSON lead files",
    )
    args = parser.parse_args(argv)

    repo = Path(args.repo).resolve()
    out_dir = Path(args.out_dir).resolve()
    out_dir.mkdir(parents=True, exist_ok=True)

    ss = _import_static_scanners(repo)
    mk, files, _ = ss.load_source_corpus(repo, mode="post-remediation")

    outputs = {
        "empty_and_short_functions.json": build_empty_and_short_functions(repo, ss, files),
        "enum_switch_and_flag_coverage.json": build_enum_switch_and_flag_coverage(ss, files),
        "command_skill_help_matrix.json": build_command_skill_help_matrix(repo, ss, mk, files),
        "struct_field_persistence_matrix.json": build_struct_field_persistence_matrix(ss, files),
        "data_and_test_stub_scan.json": build_data_and_test_stub_scan(repo, ss),
    }

    for fname, payload in outputs.items():
        p = out_dir / fname
        p.write_text(json.dumps(payload, indent=2), encoding="utf-8")
        print(f"WROTE {fname}: summary={json.dumps(payload['summary'])}")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
