#!/usr/bin/env python3
"""Render Armed Police Batrider museum pages for the official website previews.

Reads the Shift_JIS museum pages, writes transformed
UTF-8 work copies, and renders 1280x720 preview chunks with headless Edge.

Commands:
  python tools/web/render_site.py extract [page ...]
  python tools/web/render_site.py render --lang ja|en [page ...]
"""
from __future__ import annotations

import argparse
import html
import json
import math
import os
import re
import shutil
import subprocess
import sys
import time
from html.parser import HTMLParser
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
SITE = Path(r"C:\New folder\batrider website\site\museum")
EN_JSON = HERE / "en.json"
SHMUP_MAP = HERE / "shmup_map.json"

# Set by set_work(); no output paths are computed at import time.
WORK: Path | None = None
BUILD: Path | None = None
PREVIEW: Path | None = None
PROFILE: Path | None = None
RUNS_JSON: Path | None = None


def _require_work() -> Path:
    if WORK is None:
        raise SystemExit("--work DIR is required and must be set before use")
    return WORK


def set_work(path: str | Path) -> Path:
    """Set work directory. DIR must resolve inside <repo>/work and must NOT exist yet."""
    global WORK, BUILD, PREVIEW, PROFILE, RUNS_JSON
    p = Path(path)
    if not p.is_absolute():
        p = (Path.cwd() / p).resolve()
    else:
        p = p.resolve()
    work_root = (REPO / "work").resolve()
    try:
        p.relative_to(work_root)
    except ValueError:
        raise SystemExit(f"--work must resolve inside {work_root}: {p}")
    if p == work_root:
        raise SystemExit(f"--work must resolve inside {work_root}, not the work root itself: {p}")
    if p.exists():
        raise SystemExit(f"--work already exists, refusing to touch anything: {p}")
    p.mkdir(parents=True, exist_ok=False)
    WORK = p
    BUILD = WORK / "build"
    PREVIEW = WORK / "preview"
    PROFILE = WORK / "profile"
    RUNS_JSON = WORK / "runs.json"
    return WORK
SHMUP_SOURCE_DIR = Path(r"C:\New folder\batrider website\translations")
EDGE = r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"

CHUNK_W, CHUNK_H = 1280, 720
WIN_W, WIN_H = 960, 540
SCALE = 4 / 3
EDGE_TIMEOUT = 60

CSP = (
    "<meta http-equiv=\"Content-Security-Policy\" "
    "content=\"default-src 'none'; img-src file: data:; style-src 'unsafe-inline'\">"
)
# Temp probe files need an inline script to measure height; network is still
# blocked by --host-resolver-rules and no external resources are referenced.
RENDER_CSP = (
    "<meta http-equiv=\"Content-Security-Policy\" "
    "content=\"default-src 'none'; img-src file: data:; style-src 'unsafe-inline'; script-src 'unsafe-inline'\">"
)

# 13 pages, in stable order. (page-id, relative path under museum)
PAGES = [
    ("index.html", Path("prd/batrider/index.html")),
    ("story.html", Path("prd/batrider/story.html")),
    ("game.html", Path("prd/batrider/game.html")),
    ("chara.html", Path("prd/batrider/chara.html")),
    ("stage.html", Path("prd/batrider/stage.html")),
    ("enemy.html", Path("prd/batrider/enemy.html")),
    ("secret.html", Path("prd/batrider/secret.html")),
    ("guest.html", Path("prd/batrider/guest.html")),
    ("result.html", Path("prd/batrider/result.html")),
    ("result_use.html", Path("prd/batrider/result_use.html")),
    ("result_like.html", Path("prd/batrider/result_like.html")),
    ("result_hate.html", Path("prd/batrider/result_hate.html")),
    ("btr_bmps/index.html", Path("prd/batrider/btr_bmps/index.html")),
]
PAGE_BY_ID = {pid: rel for pid, rel in PAGES}
PAGE_BY_STEM = {}
for pid, rel in PAGES:
    # unique stem: plain stem, but disambiguate collisions by using path-ish stem
    stem = rel.with_suffix("").as_posix().replace("prd/batrider/", "").replace("/", "_")
    PAGE_BY_STEM[pid] = stem

SCRIPT_RE = re.compile(r"<script\b[^>]*>.*?</script\s*>", re.I | re.S)
# text runs between tags
TEXT_RUN_RE = re.compile(r">([^<]*)<")
NON_ASCII_RE = re.compile(r"[^\x00-\x7F]")


class PageFailure(SystemExit):
    pass


def log(msg: str) -> None:
    print(msg, flush=True)


def fail(page: str, msg: str) -> "None":
    raise PageFailure(f"{page}: {msg}")


def page_stem(pid: str) -> str:
    return PAGE_BY_STEM[pid]


def resolve_pages(args_pages: list[str] | None) -> list[str]:
    if not args_pages:
        return [pid for pid, _ in PAGES]
    out = []
    for arg in args_pages:
        pid = resolve_page(arg)
        if pid not in out:
            out.append(pid)
    return out


def resolve_page(arg: str) -> str:
    a = arg.strip().replace("\\", "/")
    if not a:
        raise SystemExit(f"empty page argument")
    # direct id
    if a in PAGE_BY_ID:
        return a
    # basename or relative forms
    candidates = []
    for pid, rel in PAGES:
        rels = rel.as_posix()
        stem = page_stem(pid)
        plain_stem = Path(pid).stem
        base = Path(pid).name
        if a in {rels, "museum/" + rels, pid.lstrip("./"), base, plain_stem, stem}:
            candidates.append(pid)
        elif rels.endswith("/" + a) or a.endswith("/" + rels):
            candidates.append(pid)
        elif Path(a).name == base and ("btr_bmps" in a) == ("btr_bmps" in pid):
            candidates.append(pid)
    # unique by basename if unambiguous
    if not candidates:
        # try by file name only when unique
        base = Path(a).name
        same = [pid for pid, _ in PAGES if Path(pid).name == base]
        if len(same) == 1:
            return same[0]
        raise SystemExit(f"unknown page: {arg}")
    if len(set(candidates)) == 1:
        return candidates[0]
    # ambiguous basename like index.html - prefer exact/longer match
    for pid in candidates:
        if a == pid or a == page_stem(pid):
            return pid
    raise SystemExit(f"ambiguous page: {arg} -> {sorted(set(candidates))}")


def source_path(pid: str) -> Path:
    return SITE / PAGE_BY_ID[pid]


def read_source(pid: str) -> str:
    p = source_path(pid)
    try:
        data = p.read_bytes()
    except Exception as e:
        fail(pid, f"cannot read source: {e}")
    try:
        return data.decode("cp932")
    except Exception as e:
        fail(pid, f"cannot decode cp932: {e}")


def normalize_run(text: str) -> str:
    # decode entities, collapse whitespace except U+3000, trim
    s = html.unescape(text)
    # collapse whitespace not including U+3000
    s = re.sub(r"[^\S\u3000]+", " ", s)
    # also collapse ASCII whitespace sequences including newlines/tabs
    s = re.sub(r"[ \t\r\n\f\v]+", " ", s)
    return s.strip(" \t\r\n\f\v")


def extract_runs_from_html(page_html: str) -> list[str]:
    # remove scripts before extraction? scripts contain non-visible text; spec defines
    # visible text as text runs between tags; removing scripts is also a transform.
    # Extract from the source as visible text; better remove script contents first.
    no_script = SCRIPT_RE.sub("", page_html)
    runs = []
    seen = set()
    for m in TEXT_RUN_RE.finditer(no_script):
        raw = m.group(1)
        norm = normalize_run(raw)
        if not norm:
            continue
        if not NON_ASCII_RE.search(norm):
            continue
        if norm not in seen:
            seen.add(norm)
            runs.append(norm)
    return runs


def load_en_json() -> dict:
    if not EN_JSON.exists():
        return {}
    try:
        obj = json.loads(EN_JSON.read_text(encoding="utf-8"))
    except Exception as e:
        raise SystemExit(f"invalid {EN_JSON}: {e}")
    if not isinstance(obj, dict):
        raise SystemExit(f"invalid {EN_JSON}: top-level must be object")
    return obj


def page_translation_map(en_obj: dict, pid: str) -> dict[str, str]:
    out: dict[str, str] = {}
    shared = en_obj.get("*", {})
    page = en_obj.get(pid, {})
    # also accept basename key for convenience
    if not page:
        page = en_obj.get(Path(pid).name, {})
    for src_map in (shared, page):
        if not isinstance(src_map, dict):
            continue
        for k, v in src_map.items():
            if isinstance(k, str) and isinstance(v, str):
                out[normalize_run(k)] = v
    return out


def ensure_meta_charset(doc: str) -> str:
    # ensure UTF-8 meta charset exists; replace existing content-type/charset meta
    # Insert after <head> if possible, else at top.
    meta = '<meta charset="UTF-8">'
    # remove existing charset declarations
    doc2 = re.sub(
        r"<meta\b[^>]*charset\s*=\s*[\"']?[^\"'\s>/]+[^>]*>\s*",
        "",
        doc,
        flags=re.I,
    )
    doc2 = re.sub(
        r"<meta\b[^>]*http-equiv\s*=\s*[\"']?Content-Type[\"']?[^>]*>\s*",
        "",
        doc2,
        flags=re.I,
    )
    if re.search(r"<head\b[^>]*>", doc2, re.I):
        return re.sub(r"(<head\b[^>]*>)", r"\1\n" + meta, doc2, count=1, flags=re.I)
    return meta + "\n" + doc2


def inject_head(doc: str, extra: str) -> str:
    if re.search(r"</head>", doc, re.I):
        return re.sub(r"</head>", lambda m: extra + "\n" + m.group(0), doc, count=1, flags=re.I)
    if re.search(r"<head\b[^>]*>", doc, re.I):
        return re.sub(r"(<head\b[^>]*>)", r"\1\n" + extra, doc, count=1, flags=re.I)
    return extra + "\n" + doc


# ---- test 35 (user): shmuplations English blocks ----

_SHMUP_MAP_CACHE: dict | None = None
_SHMUP_PARAS_CACHE: dict[str, list[str]] = {}


class _ShmupPParser(HTMLParser):
    def __init__(self) -> None:
        super().__init__(convert_charrefs=True)
        self.paras: list[str] = []
        self._in_p = False
        self._buf: list[str] = []
        self._ignore_depth = 0
        self._ignore_tags = {"script", "style", "button", "svg"}
        self._footnote_a_depth = 0

    def _is_footnote_print_only(self, attrs: list[tuple[str, str | None]]) -> bool:
        for k, v in attrs:
            if k.lower() == "class" and v:
                return "footnote-print-only" in v.split()
        return False

    def handle_starttag(self, tag: str, attrs: list[tuple[str, str | None]]) -> None:
        t = tag.lower()
        if t in self._ignore_tags:
            self._ignore_depth += 1
            return
        if self._ignore_depth:
            return
        if t == "a" and self._is_footnote_print_only(attrs):
            self._footnote_a_depth += 1
            return
        if self._footnote_a_depth:
            return
        if t == "p":
            self._in_p = True
            self._buf = []
        elif t == "br" and self._in_p:
            self._buf.append(" ")

    def handle_endtag(self, tag: str) -> None:
        t = tag.lower()
        if t in self._ignore_tags:
            if self._ignore_depth > 0:
                self._ignore_depth -= 1
            return
        if self._ignore_depth:
            return
        if t == "a" and self._footnote_a_depth:
            self._footnote_a_depth -= 1
            return
        if self._footnote_a_depth:
            return
        if t == "p" and self._in_p:
            text = re.sub(r"\s+", " ", "".join(self._buf)).strip()
            self.paras.append(text)
            self._in_p = False
            self._buf = []

    def handle_startendtag(self, tag: str, attrs: list[tuple[str, str | None]]) -> None:
        t = tag.lower()
        if t in self._ignore_tags or self._ignore_depth:
            return
        if t == "a" and self._is_footnote_print_only(attrs):
            return
        if self._footnote_a_depth:
            return
        if t == "br" and self._in_p:
            self._buf.append(" ")

    def handle_data(self, data: str) -> None:
        if self._ignore_depth or self._footnote_a_depth or not self._in_p:
            return
        self._buf.append(data)


def load_shmup_map() -> dict:
    global _SHMUP_MAP_CACHE
    if _SHMUP_MAP_CACHE is not None:
        return _SHMUP_MAP_CACHE
    if not SHMUP_MAP.exists():
        raise SystemExit(f"missing shmup map: {SHMUP_MAP}")
    try:
        obj = json.loads(SHMUP_MAP.read_text(encoding="utf-8"))
    except Exception as e:
        raise SystemExit(f"invalid shmup map {SHMUP_MAP}: {e}")
    if not isinstance(obj, dict):
        raise SystemExit(f"invalid shmup map {SHMUP_MAP}: top-level must be object")
    _SHMUP_MAP_CACHE = obj
    return obj


def shmup_source_paragraphs(map_obj: dict) -> list[str]:
    src_name = map_obj.get("source")
    if not isinstance(src_name, str) or not src_name:
        raise SystemExit("shmup map: missing/invalid 'source'")
    if src_name in _SHMUP_PARAS_CACHE:
        return _SHMUP_PARAS_CACHE[src_name]
    src_path = SHMUP_SOURCE_DIR / src_name
    if not src_path.exists():
        raise SystemExit(f"shmup source file not found: {src_path}")
    try:
        text = src_path.read_text(encoding="utf-8", errors="replace")
    except Exception as e:
        raise SystemExit(f"cannot read shmup source {src_path}: {e}")
    parser = _ShmupPParser()
    parser.feed(text)
    parser.close()
    _SHMUP_PARAS_CACHE[src_name] = parser.paras
    return parser.paras


def _shmup_fail(pid: str, runs: list, prefix, msg: str) -> "None":
    raise SystemExit(f"shmup block {pid} runs={runs} prefix={prefix!r}: {msg}")


def _shmup_pick_paragraph(paras: list[str], prefix: str, pid: str, runs: list) -> str:
    matches = [p for p in paras if p.startswith(prefix)]
    if len(matches) != 1:
        _shmup_fail(pid, runs, prefix, f"expected exactly 1 paragraph starting with prefix, got {len(matches)}")
    return matches[0]


def _shmup_apply_text_ops(text: str, block: dict, pid: str, runs: list, prefix) -> str:
    drops = block.get("drop")
    if drops is not None:
        if not isinstance(drops, list):
            _shmup_fail(pid, runs, prefix, "'drop' must be a list")
        for d in drops:
            if not isinstance(d, str):
                _shmup_fail(pid, runs, prefix, "'drop' entries must be strings")
            if text.startswith(d):
                text = text[len(d):]
    after = block.get("after")
    if after is not None:
        if not isinstance(after, str):
            _shmup_fail(pid, runs, prefix, "'after' must be a string")
        idx = text.find(after)
        if idx < 0:
            _shmup_fail(pid, runs, prefix, f"'after' not found: {after!r}")
        text = text[idx + len(after):]
    frm = block.get("from")
    if frm is not None:
        if not isinstance(frm, str):
            _shmup_fail(pid, runs, prefix, "'from' must be a string")
        idx = text.find(frm)
        if idx < 0:
            _shmup_fail(pid, runs, prefix, f"'from' not found: {frm!r}")
        text = text[idx:]
    return text


def _shmup_apply_replace(text: str, block: dict, pid: str, runs: list) -> str:
    # test 35 (user): replace [[old,new],...] on the block's final text, before links are searched.
    reps = block.get("replace")
    if reps is None:
        return text
    if not isinstance(reps, list):
        _shmup_fail(pid, runs, None, "'replace' must be a list")
    for rep in reps:
        if not (isinstance(rep, list) and len(rep) == 2 and isinstance(rep[0], str) and isinstance(rep[1], str)):
            _shmup_fail(pid, runs, None, "'replace' entries must be [old, new] strings")
        old, new = rep[0], rep[1]
        n = text.count(old)
        if n != 1:
            _shmup_fail(pid, runs, old, f"'replace' old must occur exactly once, got {n}")
        text = text.replace(old, new, 1)
    return text


def resolve_shmup_block_text(block: dict, paras: list[str], pid: str) -> str:
    runs = block.get("runs")
    if "text" in block:
        val = block["text"]
        if not isinstance(val, str):
            _shmup_fail(pid, runs, None, "'text' must be a string")
        return _shmup_apply_replace(val, block, pid, runs)
    if "p" in block:
        p = block["p"]
        prefixes = [p] if isinstance(p, str) else p
        if not isinstance(prefixes, list) or not all(isinstance(x, str) for x in prefixes):
            _shmup_fail(pid, runs, None, "'p' must be a string or list of strings")
        parts = []
        for pref in prefixes:
            para = _shmup_pick_paragraph(paras, pref, pid, runs)
            para = _shmup_apply_text_ops(para, block, pid, runs, pref)
            parts.append(para)
        text = " ".join(parts)
        return _shmup_apply_replace(text, block, pid, runs)
    _shmup_fail(pid, runs, None, "block must have 'text' or 'p'")
    return ""


def _shmup_link_positions(text: str, block: dict, pid: str, runs: list) -> list[tuple[int, int, str]]:
    links = block.get("links")
    if links is None:
        return []
    if not isinstance(links, list) or not all(isinstance(x, str) for x in links):
        _shmup_fail(pid, runs, None, "'links' must be a list of strings")
    pos = 0
    link_after = block.get("link_after")
    if link_after is not None:
        if not isinstance(link_after, str):
            _shmup_fail(pid, runs, None, "'link_after' must be a string")
        idx = text.find(link_after)
        if idx < 0:
            _shmup_fail(pid, runs, None, f"'link_after' not found: {link_after!r}")
        pos = idx + len(link_after)
    out = []
    for s in links:
        idx = text.find(s, pos)
        if idx < 0:
            _shmup_fail(pid, runs, None, f"link substring not found: {s!r}")
        out.append((idx, idx + len(s), s))
        pos = idx + len(s)
    return out


_TAG_RE = re.compile(r"<(/?)([a-zA-Z0-9]+)([^>]*)>")


def _shmup_balance_span(span: str, pid: str, runs: list) -> tuple[str, str]:
    # fail on forbidden content in span
    if re.search(r"<img\b", span, re.I):
        _shmup_fail(pid, runs, None, "span contains IMG")
    if re.search(r"<td\b|<tr\b|<table\b", span, re.I):
        _shmup_fail(pid, runs, None, "span contains TD/TR/TABLE")
    if re.search(r"<a\b[^>]*\bname\s*=", span, re.I):
        _shmup_fail(pid, runs, None, "span contains <A NAME>")

    # balance inline tags with no partner inside span
    stack: list[str] = []
    unpaired_closers: list[tuple[str, str]] = []  # (name, raw)
    for m in _TAG_RE.finditer(span):
        closing = m.group(1) == "/"
        name = m.group(2).lower()
        raw = m.group(0)
        # ignore self-closing markers in raw? e.g. <br/> has no group(1) slash but endswith />
        self_closing = raw.rstrip().endswith("/>")
        if self_closing and not closing:
            continue
        if name in {"br", "img", "meta", "hr", "area", "base", "col", "embed", "input", "link", "param", "source", "track", "wbr"}:
            continue
        if closing:
            # find partner in stack
            for i in range(len(stack) - 1, -1, -1):
                if stack[i] == name:
                    del stack[i]
                    break
            else:
                unpaired_closers.append((name, raw))
        else:
            stack.append(name)
    # stack has unpaired openers in order; we need their original opening tags
    # reconstruct openers after text: find the actual opening tag strings for unpaired openers.
    # Easier: second pass collecting opener tag strings that remain unpaired.
    stack2: list[tuple[str, str]] = []  # (name, raw)
    for m in _TAG_RE.finditer(span):
        closing = m.group(1) == "/"
        name = m.group(2).lower()
        raw = m.group(0)
        self_closing = raw.rstrip().endswith("/>")
        if self_closing and not closing:
            continue
        if name in {"br", "img", "meta", "hr", "area", "base", "col", "embed", "input", "link", "param", "source", "track", "wbr"}:
            continue
        if closing:
            for i in range(len(stack2) - 1, -1, -1):
                if stack2[i][0] == name:
                    del stack2[i]
                    break
            else:
                pass
        else:
            stack2.append((name, raw))
    before_closers = {"b", "i", "em", "strong"}
    before = "".join(raw for name, raw in unpaired_closers if name in before_closers)
    after_closers = "".join(raw for name, raw in unpaired_closers if name not in before_closers)
    after = after_closers + "".join(raw for _, raw in stack2)
    return before, after


def _shmup_escape_with_links(text: str, link_positions: list[tuple[int, int, str]], a_tags: list[str], pid: str, runs: list) -> str:
    if len(link_positions) != len(a_tags):
        _shmup_fail(pid, runs, None, f"link count mismatch: {len(link_positions)} links vs {len(a_tags)} <A> tags in span")
    if not link_positions:
        return html.escape(text, quote=True)
    # build by segments
    out: list[str] = []
    pos = 0
    for (s, e, stext), a_open in zip(link_positions, a_tags):
        if s < pos or e > len(text):
            _shmup_fail(pid, runs, None, "overlapping/invalid link positions")
        out.append(html.escape(text[pos:s], quote=True))
        out.append(a_open)
        out.append(html.escape(stext, quote=True))
        out.append("</A>")
        pos = e
    out.append(html.escape(text[pos:], quote=True))
    return "".join(out)


def _shmup_collect_a_tags(span: str) -> list[str]:
    # collect opening tags for <A ...>...</A> pairs in document order
    tags: list[str] = []
    for m in re.finditer(r"<a\b[^>]*>", span, re.I):
        raw = m.group(0)
        # skip <A NAME=...> only? spec says "span containing ... <A NAME> fails", so no NAME anchors here.
        tags.append(raw)
    # but only A tags that are actual links? "the k-th <A ...>...</A> that lies inside the replaced span"
    # count <A ...> occurrences; </A> count should match in well-formed span, but we just need opening tags.
    return tags


def apply_shmup_blocks(pid: str, no_script_doc: str, lang: str) -> tuple[str, str | None, set[str]]:
    # test 35 (user): apply shmuplations English blocks before per-run translation.
    if lang != "en":
        return no_script_doc, None, set()
    map_obj = load_shmup_map()
    pages = map_obj.get("pages", {})
    if not isinstance(pages, dict) or pid not in pages:
        return no_script_doc, None, set()
    page_spec = pages[pid]
    if not isinstance(page_spec, dict):
        raise SystemExit(f"shmup map: page {pid} spec must be object")
    blocks = page_spec.get("blocks", [])
    if not isinstance(blocks, list):
        raise SystemExit(f"shmup map: page {pid} blocks must be list")
    paras = shmup_source_paragraphs(map_obj)

    # find run matches in no_script_doc
    matches = list(TEXT_RUN_RE.finditer(no_script_doc))
    run_matches = []  # (match_index_in_TEXT_RUN_RE, m)
    for m in matches:
        norm = normalize_run(m.group(1))
        if norm.strip() and NON_ASCII_RE.search(norm.strip()):
            run_matches.append(m)

    # validate and prepare replacements
    repls = []  # (start, end, html)
    block_text_norms: set[str] = set()
    prev_last = -1
    for bi, block in enumerate(blocks):
        if not isinstance(block, dict):
            raise SystemExit(f"shmup map: {pid} block {bi} not object")
        runs = block.get("runs")
        if not (isinstance(runs, list) and len(runs) == 2 and all(isinstance(x, int) for x in runs)):
            _shmup_fail(pid, runs, None, "'runs' must be [first,last]")
        first, last = runs[0], runs[1]
        if first < 0 or last < first or last >= len(run_matches):
            _shmup_fail(pid, runs, None, f"run range out of bounds (have {len(run_matches)} non-ascii runs)")
        if first <= prev_last:
            _shmup_fail(pid, runs, None, "blocks overlap or out of order")
        prev_last = last

        text = resolve_shmup_block_text(block, paras, pid)
        block_text_norms.add(normalize_run(text))
        link_positions = _shmup_link_positions(text, block, pid, runs)
        # test 35 (user): linked blocks split into multiple text runs; protect all segments.
        if link_positions:
            pos = 0
            for s, e, _lt in link_positions:
                seg = text[pos:s]
                if seg:
                    block_text_norms.add(normalize_run(seg))
                block_text_norms.add(normalize_run(text[s:e]))
                pos = e
            tail = text[pos:]
            if tail:
                block_text_norms.add(normalize_run(tail))

        m_first = run_matches[first]
        m_last = run_matches[last]
        span_start = m_first.start(1)
        span_end = m_last.end(1)
        span = no_script_doc[span_start:span_end]

        before, after = _shmup_balance_span(span, pid, runs)
        a_tags = _shmup_collect_a_tags(span)
        inner_html = _shmup_escape_with_links(text, link_positions, a_tags, pid, runs)

        width = page_spec.get("width")
        if width is not None and first != last:
            if not isinstance(width, int):
                raise SystemExit(f"shmup map: {pid} width must be int")
            inner_html = f'<span style="display:inline-block;vertical-align:top;max-width:{width}px">{inner_html}</span>'

        replacement = before + inner_html + after
        repls.append((span_start, span_end, replacement))

    # apply right-to-left
    out = no_script_doc
    for start, end, replacement in reversed(repls):
        out = out[:start] + replacement + out[end:]

    # test 35 (user): pages[pid].credit, when present, replaces map.credit on that page.
    credit = page_spec.get("credit", map_obj.get("credit"))
    if not isinstance(credit, str) or not credit:
        raise SystemExit(f"shmup map: missing/invalid credit for {pid}")
    credit_html = f'<P><FONT size="-1" color="#FFFFFF">{html.escape(credit, quote=True)}</FONT></P>'
    hrs = list(re.finditer(r"<hr\b", out, re.I))
    if not hrs:
        raise SystemExit(f"shmup mapped page {pid}: cannot find <HR> for credit")
    mhr = hrs[-1]
    out = out[:mhr.start()] + credit_html + "\n" + out[mhr.start():]
    return out, credit, block_text_norms


def transform_html(pid: str, src: str, lang: str, en_obj: dict) -> tuple[str, list[str]]:
    tr = page_translation_map(en_obj, pid) if lang == "en" else {}
    doc = src

    # remove every <script>...</script>
    doc = SCRIPT_RE.sub("", doc)

    # test 35 (user): shmuplations blocks on EN mapped pages, before head injection.
    doc, _shmup_credit, shmup_block_norms = apply_shmup_blocks(pid, doc, lang)

    # add CSP meta
    doc = inject_head(doc, CSP)

    # hidden scrollbars + font CSS
    if lang == "ja":
        font_family = '"MS PGothic","ＭＳ Ｐゴシック",sans-serif'
    else:
        font_family = "Arial,sans-serif"
    # test 35 (user): pin html to 960px so Edge's 936px layout viewport does
    # not shift centred content 12 CSS px left in screenshots/probes.
    css = (
        "<style id=\"t34-web-css\">"
        "html{width:960px !important;min-width:960px !important;max-width:960px !important;}"
        "html,body{scrollbar-width:none !important;}"
        "html::-webkit-scrollbar,body::-webkit-scrollbar{width:0 !important;height:0 !important;display:none !important;}"
        f"body,td,th,p,div,span,a,li,font,b,i,small,big,center,h1,h2,h3,h4,h5,h6{{font-family:{font_family} !important;}}"
        "</style>"
    )
    doc = inject_head(doc, css)

    doc = ensure_meta_charset(doc)

    untranslated: list[str] = []

    def repl(m: re.Match) -> str:
        raw = m.group(1)
        norm = normalize_run(raw)
        if not norm:
            return m.group(0)
        if lang != "en":
            return m.group(0)
        if not NON_ASCII_RE.search(norm):
            return m.group(0)
        # test 35 (user): block text must not be translated again or reported untranslated.
        if norm in shmup_block_norms:
            return m.group(0)
        if norm not in tr:
            untranslated.append(norm)
            return m.group(0)
        val = tr[norm]
        if val == "":
            # delete the run; preserve surrounding ><
            return "><"
        escaped = html.escape(val, quote=True)
        return ">" + escaped + "<"

    doc = TEXT_RUN_RE.sub(repl, doc)
    # dedupe untranslated in order, skip runs made only of U+3000 and punctuation
    # (no kana, kanji or fullwidth letters)
    seen = set()
    uniq_untr = []
    for u in untranslated:
        if u in seen:
            continue
        # keep if contains hiragana, katakana, CJK ideographs, or fullwidth letters
        if re.search(r"[\u3040-\u309F\u30A0-\u30FF\u4E00-\u9FFF\uFF21-\uFF3A\uFF41-\uFF5A]", u):
            seen.add(u)
            uniq_untr.append(u)
    return doc, uniq_untr


def ensure_build(lang: str) -> Path:
    dst = BUILD / lang / "museum"
    if dst.exists():
        raise RuntimeError(f"build destination already exists: {dst}")
    dst.parent.mkdir(parents=True, exist_ok=True)
    shutil.copytree(SITE, dst)
    return dst


def write_transformed_page(lang: str, pid: str, doc: str) -> Path:
    out = BUILD / lang / "museum" / PAGE_BY_ID[pid]
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(doc, encoding="utf-8")
    return out


def edge_args(url: str, out_png: Path | None = None, dump_dom: bool = False, win_w: int = WIN_W, win_h: int = WIN_H) -> list[str]:
    args = [
        EDGE,
        "--headless=new",
        "--disable-gpu",
        "--hide-scrollbars",
        "--no-first-run",
        "--no-default-browser-check",
        "--disable-background-networking",
        "--host-resolver-rules=MAP * ~NOTFOUND",
        f"--user-data-dir={PROFILE}",
        f"--force-device-scale-factor={SCALE}",
        f"--window-size={win_w},{win_h}",
    ]
    if dump_dom:
        args.append("--dump-dom")
    else:
        if out_png is None:
            raise ValueError("out_png required")
        args.append(f"--screenshot={out_png}")
    args.append(url)
    return args


def run_edge(args: list[str], timeout: int = EDGE_TIMEOUT) -> subprocess.CompletedProcess:
    PROFILE.mkdir(parents=True, exist_ok=True)
    kwargs = {
        "stdout": subprocess.PIPE,
        "stderr": subprocess.PIPE,
    }
    if os.name == "nt":
        kwargs["creationflags"] = subprocess.CREATE_NEW_PROCESS_GROUP  # type: ignore[attr-defined]
    else:
        kwargs["start_new_session"] = True
    proc = subprocess.Popen(args, **kwargs)
    try:
        out, err = proc.communicate(timeout=timeout)
        return subprocess.CompletedProcess(args, proc.returncode, out, err)
    except subprocess.TimeoutExpired:
        try:
            if os.name == "nt":
                subprocess.call(
                    ["taskkill", "/F", "/T", "/PID", str(proc.pid)],
                    stdout=subprocess.DEVNULL,
                    stderr=subprocess.DEVNULL,
                )
            else:
                try:
                    os.killpg(proc.pid, 9)
                except Exception:
                    proc.kill()
        finally:
            try:
                proc.communicate(timeout=5)
            except Exception:
                try:
                    proc.kill()
                except Exception:
                    pass
                try:
                    proc.communicate(timeout=5)
                except Exception:
                    pass
        raise


def edge_screenshot(url: str, out_png: Path, page_name: str, win_w: int = WIN_W, win_h: int = WIN_H) -> None:
    if out_png.exists():
        out_png.unlink()
    last_err = None
    for attempt in range(4):
        try:
            cp = run_edge(edge_args(url, out_png=out_png, win_w=win_w, win_h=win_h), timeout=EDGE_TIMEOUT)
        except subprocess.TimeoutExpired as e:
            last_err = f"Edge timeout after {EDGE_TIMEOUT}s"
            # cleanup already attempted in run_edge
            if attempt < 3:
                time.sleep(1 + attempt)
                continue
            fail(page_name, last_err)
        except Exception as e:
            last_err = f"Edge failed: {e}"
            if attempt < 3:
                time.sleep(1 + attempt)
                continue
            fail(page_name, last_err)
        if out_png.exists() and out_png.stat().st_size > 0:
            return
        err = (cp.stderr or b"").decode("utf-8", "replace").strip()
        out = (cp.stdout or b"").decode("utf-8", "replace").strip()
        last_err = f"Edge produced no screenshot (rc={cp.returncode}) {err or out}".strip()
        if attempt < 3:
            time.sleep(1 + attempt)
    fail(page_name, last_err or "Edge produced no screenshot")


PROBE_HTML = """<style id="__t34_probe_css">html,body{overflow:visible !important;}</style><div id="__t34_bar" style="position:fixed;left:0;top:0;width:256px;height:16px;background:#fff;z-index:2147483647"></div>
<script>(function(){window.addEventListener('load',function(){var h=Math.max(document.documentElement.scrollHeight,document.body.scrollHeight,document.documentElement.offsetHeight,document.body.offsetHeight);var b=document.getElementById('__t34_bar');for(var i=0;i<16;i++){var d=document.createElement('div');d.style.cssText='position:absolute;left:'+(16*i)+'px;top:0;width:16px;height:16px;background:'+(((h>>(15-i))&1)?'#000':'#fff');b.appendChild(d);} });})();</script>"""


def relax_csp_for_render(page_html: str) -> str:
    # Allow inline scripts only in local temp render/probe files; network remains
    # blocked by Edge --host-resolver-rules.
    if CSP in page_html:
        return page_html.replace(CSP, RENDER_CSP, 1)
    return re.sub(
        r"<meta\b[^>]*http-equiv\s*=\s*[\"']?Content-Security-Policy[\"']?[^>]*>",
        RENDER_CSP,
        page_html,
        count=1,
        flags=re.I,
    )


def with_probe(page_html: str) -> str:
    doc = relax_csp_for_render(page_html)
    if re.search(r"</body\s*>", doc, re.I):
        return re.sub(r"</body\s*>", lambda m: PROBE_HTML + m.group(0), doc, count=1, flags=re.I)
    return doc + PROBE_HTML


def file_url(path: Path) -> str:
    return path.resolve().as_uri()


def page_height(page_html_path: Path, page_name: str) -> int:
    html_text = page_html_path.read_text(encoding="utf-8")
    probe_path = page_html_path.with_name(page_html_path.stem + ".__probe__.html")
    probe_png = page_html_path.with_name(page_html_path.stem + ".__probe__.png")
    try:
        probe_path.write_text(with_probe(html_text), encoding="utf-8")
        edge_screenshot(file_url(probe_path), probe_png, page_name)
        im = Image.open(probe_png).convert("L")
        h = 0
        for i in range(16):
            x = int((16 * i + 8) * SCALE)
            y = int(8 * SCALE)
            x = min(max(x, 0), im.width - 1)
            y = min(max(y, 0), im.height - 1)
            bit = 1 if im.getpixel((x, y)) < 128 else 0
            h = (h << 1) | bit
        if h < WIN_H:
            h = WIN_H
        return h
    finally:
        for p in (probe_path, probe_png):
            try:
                if p.exists():
                    p.unlink()
            except Exception:
                pass


def render_page(lang: str, pid: str, page_name: str) -> tuple[int, int, list[str]]:
    build_page = BUILD / lang / "museum" / PAGE_BY_ID[pid]
    if not build_page.exists():
        fail(page_name, f"missing build page: {build_page}")
    page_html = build_page.read_text(encoding="utf-8")
    h = page_height(build_page, page_name)
    n = max(1, math.ceil(h / WIN_H))

    out_dir = PREVIEW / lang
    out_dir.mkdir(parents=True, exist_ok=True)
    stem = page_stem(pid)

    untranslated: list[str] = []
    if lang == "en":
        en_obj = load_en_json()
        _, untranslated = transform_html(pid, read_source(pid), "en", en_obj)

    full_html_path = build_page.with_name(build_page.stem + ".__full__.html")
    full_png = build_page.with_name(build_page.stem + ".__full__.png")
    try:
        # screenshot file keeps the strict one (no CSP relaxation)
        full_html_path.write_text(page_html, encoding="utf-8")
        edge_screenshot(file_url(full_html_path), full_png, page_name, win_w=WIN_W, win_h=WIN_H * n)
        im = Image.open(full_png).convert("RGB")
        expected_w = CHUNK_W
        expected_h = CHUNK_H * n
        if abs(im.width - expected_w) > 2 or abs(im.height - expected_h) > 2:
            fail(page_name, f"screenshot size {im.width}x{im.height}, expected {expected_w}x{expected_h} (allow 2px rounding)")
        # crop/pad to exact expected if within rounding
        if im.size != (expected_w, expected_h):
            canvas = Image.new("RGB", (expected_w, expected_h), (0, 0, 0))
            canvas.paste(im.crop((0, 0, min(im.width, expected_w), min(im.height, expected_h))), (0, 0))
            im = canvas
        for k in range(n):
            top = k * CHUNK_H
            bottom = top + CHUNK_H
            chunk_im = im.crop((0, top, CHUNK_W, bottom))
            out_png = out_dir / f"{stem}_{k + 1:02d}.png"
            chunk_im.save(out_png)
    finally:
        for p in (full_html_path, full_png):
            try:
                if p.exists():
                    p.unlink()
            except Exception:
                pass

    return h, n, untranslated


def cmd_extract(pages: list[str]) -> int:
    result: dict[str, dict[str, str]] = {}
    for pid in pages:
        page_name = pid
        try:
            src = read_source(pid)
            runs = extract_runs_from_html(src)
            result[pid] = {r: "" for r in runs}
        except PageFailure as e:
            print(str(e), file=sys.stderr)
            return 2
        except Exception as e:
            print(f"{page_name}: {e}", file=sys.stderr)
            return 2
    RUNS_JSON.parent.mkdir(parents=True, exist_ok=True)
    RUNS_JSON.write_text(json.dumps(result, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    log(f"wrote {RUNS_JSON}")
    return 0


def cmd_render(lang: str, pages: list[str]) -> int:
    if lang not in {"ja", "en"}:
        print(f"invalid --lang: {lang}", file=sys.stderr)
        return 2
    try:
        en_obj = load_en_json()
    except SystemExit as e:
        print(str(e), file=sys.stderr)
        return 2

    # build work copy for this lang
    try:
        ensure_build(lang)
    except Exception as e:
        print(f"build copy failed: {e}", file=sys.stderr)
        return 2

    for pid in pages:
        page_name = pid
        try:
            src = read_source(pid)
            doc, _ = transform_html(pid, src, lang, en_obj)
            write_transformed_page(lang, pid, doc)
        except PageFailure as e:
            print(str(e), file=sys.stderr)
            return 2
        except Exception as e:
            print(f"{page_name}: {e}", file=sys.stderr)
            return 2

    for pid in pages:
        page_name = pid
        try:
            h, n, untranslated = render_page(lang, pid, page_name)
            log(f"{pid}: height={h} chunks={n}")
            if lang == "en":
                log(f"{pid}: untranslated={json.dumps(untranslated, ensure_ascii=False)}")
        except PageFailure as e:
            print(str(e), file=sys.stderr)
            return 2
        except Exception as e:
            print(f"{page_name}: {e}", file=sys.stderr)
            return 2
    return 0


def build_parser() -> argparse.ArgumentParser:
    p = argparse.ArgumentParser(description="Render batrider museum site previews")
    p.add_argument("--work", required=True, help="Work directory for all outputs (must be inside <repo>/work and must not exist yet)")
    sub = p.add_subparsers(dest="cmd", required=True)

    pe = sub.add_parser("extract", help="extract Japanese runs to runs.json")
    pe.add_argument("pages", nargs="*", help="page ids/names; default all 13")

    pr = sub.add_parser("render", help="render preview chunks")
    pr.add_argument("--lang", required=True, choices=["ja", "en"])
    pr.add_argument("pages", nargs="*", help="page ids/names; default all 13")
    return p


def main(argv: list[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        set_work(args.work)
        pages = resolve_pages(getattr(args, "pages", None))
    except SystemExit as e:
        print(str(e), file=sys.stderr)
        return 2
    if args.cmd == "extract":
        return cmd_extract(pages)
    if args.cmd == "render":
        return cmd_render(args.lang, pages)
    parser.error("unknown command")
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
