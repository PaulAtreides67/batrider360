#!/usr/bin/env python3
"""Pack batrider360_web.bin for the Xbox 360 website viewer.

Usage:
    python tools/web/mkweb.py [--allow-untranslated]

Builds 13 museum pages x 2 languages as 1280x720 JPEG tiles, 8 art assets x 3
zoom levels, extracts link rectangles from the same laid-out pages, and writes
work/t34/web/batrider360_web.bin in the BRWB format described in
work/t34/WEB_FORMAT.md.
"""
from __future__ import annotations

import argparse
import io
import json
import math
import os
import posixpath
import re
import struct
import sys
from html.parser import HTMLParser
from pathlib import Path

from PIL import Image

# Allow very large poster while keeping Pillow's decompression-bomb guard active
# at a sane ceiling for this known asset set.
Image.MAX_IMAGE_PIXELS = 200_000_000

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
if str(HERE) not in sys.path:
    sys.path.insert(0, str(HERE))

import render_site as rs  # noqa: E402

ART_DIR = Path(r"C:\New folder\batrider website\art")

# WEB_FORMAT.md page order (13 pages). doc = page * 2 + lang.
WB_PAGES = [
    "index.html",
    "game.html",
    "story.html",
    "chara.html",
    "guest.html",
    "stage.html",
    "enemy.html",
    "secret.html",
    "result.html",
    "result_use.html",
    "result_like.html",
    "result_hate.html",
    "btr_bmps/index.html",
]

# WEB_FORMAT.md art order. doc = 26 + art * 3 + zoom.
WB_ARTS = [
    "Flyer_front",
    "Flyer_back",
    "Poster",
    "InstructionCard1_jap",
    "InstructionCard2_jap",
    "InstructionSticker_engl",
    "InstructionSticker_jap",
    "B-Version_Sticker",
]

CHUNK_W, CHUNK_H = rs.CHUNK_W, rs.CHUNK_H
SCALE = rs.SCALE
TILE_QUALITY = 88
MAX_COLS = 3
MAX_ROWS = 24
MAX_LINKS_PER_DOC = 64
MAX_TILES = 1024
MAX_TILE_BYTES = 1_000_000
MAX_Y = 65535

GALLERY_TARGET = 13

GALLERY_ENTRY = {
    "en": ("Official Arcade Art", "Flyers, poster and instruction cards"),
    "ja": ("公式アート", "チラシ、ポスター、インストカード"),
}


class PackError(RuntimeError):
    pass


def log(msg: str) -> None:
    print(msg, flush=True)


def fail(msg: str) -> "None":
    raise PackError(msg)


def page_doc_index(page_id: str, lang: str) -> int:
    page = WB_PAGES.index(page_id)
    lang_i = 0 if lang == "en" else 1
    return page * 2 + lang_i


def art_doc_index(art_i: int, zoom: int) -> int:
    return 26 + art_i * 3 + zoom


def find_art_path(art_name: str) -> Path:
    # Exact expected name first, then tolerant suffix match.
    exact = ART_DIR / f"APBatrider_{art_name}.jpg"
    if exact.exists():
        return exact
    matches = sorted(ART_DIR.glob(f"*{art_name}*.jpg"))
    if len(matches) == 1:
        return matches[0]
    if not matches:
        fail(f"art not found for {art_name} in {ART_DIR}")
    fail(f"ambiguous art match for {art_name}: {[m.name for m in matches]}")
    raise AssertionError("unreachable")


def inject_gallery_entry(html_text: str, lang: str) -> str:
    title, sub = GALLERY_ENTRY[lang]
    entry = (
        '\n<FONT size="+3"><B><A HREF="gallery.html">'
        f'<FONT color="#FF0000">{title}</FONT></A></B></FONT><BR>\n\n'
        f'<FONT color="#FFFFFF">{sub}</FONT><P>\n'
    )
    # Insert before the last <HR> in the document (the footer separator).
    matches = list(re.finditer(r"<hr\b", html_text, re.I))
    if not matches:
        fail(f"index.html ({lang}): cannot find <HR> for gallery injection")
    m = matches[-1]
    return html_text[: m.start()] + entry + "\n" + html_text[m.start() :]


def build_pages(lang: str, pages: list[str], allow_untranslated: bool) -> dict[str, list[str]]:
    en_obj = rs.load_en_json()
    rs.ensure_build(lang)
    untranslated: dict[str, list[str]] = {}
    for pid in pages:
        src = rs.read_source(pid)
        doc, untr = rs.transform_html(pid, src, lang, en_obj)
        if pid == "index.html":
            doc = inject_gallery_entry(doc, lang)
        rs.write_transformed_page(lang, pid, doc)
        untranslated[pid] = untr
        if lang == "en" and untr and not allow_untranslated:
            fail(
                f"{pid}: untranslated Japanese runs remain ({len(untr)}). "
                "Use --allow-untranslated to override."
            )
    return untranslated


def render_pages(lang: str, pages: list[str]) -> dict[str, tuple[int, int]]:
    dims: dict[str, tuple[int, int]] = {}
    for pid in pages:
        h, n, _ = rs.render_page(lang, pid, pid)
        dims[pid] = (h, n)
        log(f"render {lang} {pid}: height={h} tiles={n}")
    return dims


# ---------- link probe ----------

PROBE_MAGIC = 0x5434
PROBE_COLS = 160
PROBE_ROWS = 90
PROBE_MAX_BYTES = PROBE_COLS * PROBE_ROWS // 8  # 1800


class _DomListParser(HTMLParser):
    def __init__(self) -> None:
        super().__init__(convert_charrefs=True)
        self.links: list[str] = []
        self.anchors: list[dict[str, str | None]] = []

    def handle_starttag(self, tag: str, attrs: list[tuple[str, str | None]]) -> None:
        self._handle(tag, attrs)

    def handle_startendtag(self, tag: str, attrs: list[tuple[str, str | None]]) -> None:
        self._handle(tag, attrs)

    def _handle(self, tag: str, attrs: list[tuple[str, str | None]]) -> None:
        d = {k.lower(): v for k, v in attrs}
        tagl = tag.lower()
        if tagl == "a" and "href" in d:
            self.links.append(d.get("href") or "")
        has_id = "id" in d
        has_name = tagl == "a" and "name" in d
        if has_id or has_name:
            self.anchors.append(
                {
                    "id": d.get("id") if has_id else None,
                    "name": d.get("name") if has_name else None,
                }
            )


def parse_dom_lists(html_text: str) -> tuple[list[str], list[dict[str, str | None]]]:
    # Comments removed, then parse in document order to match querySelectorAll.
    no_comments = re.sub(r"<!--.*?-->", "", html_text, flags=re.S)
    parser = _DomListParser()
    parser.feed(no_comments)
    parser.close()
    return parser.links, parser.anchors


def probe_script() -> str:
    # Strict order: measure first, only then add anything.
    return r"""
<script id="__t34_link_probe">(function(){
  window.addEventListener('load', function(){
    function clampU16(v){ v=Math.round(v); if(v<0) return 0; if(v>65535) return 65535; return v; }
    function rectUnion(node){
      var r=node.getClientRects();
      var left=Infinity, top=Infinity, right=-Infinity, bottom=-Infinity, any=false;
      for(var i=0;i<r.length;i++){
        var c=r[i];
        if(c.width<=0 || c.height<=0) continue;
        any=true;
        if(c.left<left) left=c.left;
        if(c.top<top) top=c.top;
        if(c.right>right) right=c.right;
        if(c.bottom>bottom) bottom=c.bottom;
      }
      var imgs=node.getElementsByTagName('img');
      for(var j=0;j<imgs.length;j++){
        var ir=imgs[j].getClientRects();
        for(var k=0;k<ir.length;k++){
          var c2=ir[k];
          if(c2.width<=0 || c2.height<=0) continue;
          any=true;
          if(c2.left<left) left=c2.left;
          if(c2.top<top) top=c2.top;
          if(c2.right>right) right=c2.right;
          if(c2.bottom>bottom) bottom=c2.bottom;
        }
      }
      if(!any) return [0,0,0,0];
      return [clampU16(left*2), clampU16(top*2), clampU16((right-left)*2), clampU16((bottom-top)*2)];
    }
    var linkEls=document.querySelectorAll('a[href]');
    var anchorEls=document.querySelectorAll('[id],a[name]');
    // test 35 (user): report html width*2 after counts to prove 960px layout.
    var docW=clampU16(document.documentElement.getBoundingClientRect().width*2);
    var vals=[0x5434, linkEls.length, anchorEls.length, docW];
    for(var i=0;i<linkEls.length;i++){
      var rc=rectUnion(linkEls[i]);
      vals.push(rc[0],rc[1],rc[2],rc[3]);
    }
    for(var i=0;i<anchorEls.length;i++){
      vals.push(clampU16(anchorEls[i].getBoundingClientRect().top*2));
    }
    var bytes=new Uint8Array(vals.length*2);
    for(var i=0;i<vals.length;i++){ var v=vals[i]&0xFFFF; bytes[i*2]=(v>>8)&0xFF; bytes[i*2+1]=v&0xFF; }
    var ov=document.createElement('div');
    ov.id='__t34_probe';
    ov.style.cssText='position:fixed;left:0;top:0;width:960px;height:540px;background:#fff;z-index:2147483647;border:0;margin:0;padding:0;overflow:hidden;';
    document.body.appendChild(ov);
    if(bytes.length <= 1800){
      var totalBits=bytes.length*8;
      for(var bit=0;bit<totalBits;bit++){
        var b=(bytes[bit>>3] >> (7-(bit&7))) & 1;
        if(b){
          var cell=document.createElement('div');
          var col=bit%160, row=(bit/160)|0;
          cell.style.cssText='position:absolute;left:'+(col*6)+'px;top:'+(row*6)+'px;width:6px;height:6px;background:#000;';
          ov.appendChild(cell);
        }
      }
    }
  });
})();</script>
"""


def with_link_probe(html_text: str) -> str:
    doc = rs.relax_csp_for_render(html_text)
    probe = probe_script()
    if re.search(r"</body\s*>", doc, re.I):
        return re.sub(r"</body\s*>", lambda m: probe + m.group(0), doc, count=1, flags=re.I)
    return doc + probe


def decode_probe_png(png_path: Path, page_name: str, expected_links: int, expected_anchors: int) -> list[int]:
    with Image.open(png_path) as im:
        im.load()
        im = im.convert("RGB")
        px = im.load()
    # 160x90 cells, 8x8 pixels per cell at scale 4/3, sample center (col*8+4,row*8+4).
    total_bits = PROBE_MAX_BYTES * 8
    bits: list[int] = []
    for bit in range(total_bits):
        col = bit % PROBE_COLS
        row = bit // PROBE_COLS
        x = col * 8 + 4
        y = row * 8 + 4
        r, g, b = px[x, y]
        lum = (int(r) * 299 + int(g) * 587 + int(b) * 114) // 1000
        bits.append(1 if lum < 128 else 0)
    out_bytes = bytearray(PROBE_MAX_BYTES)
    for i, b in enumerate(bits):
        if b:
            out_bytes[i >> 3] |= 1 << (7 - (i & 7))
    # test 35 (user): vals = [magic, nlinks, nanchors, docW*2, ...rects..., ...anchorYs...]
    if len(out_bytes) < 8:
        fail(f"{page_name}: probe too small")
    magic = (out_bytes[0] << 8) | out_bytes[1]
    nlinks = (out_bytes[2] << 8) | out_bytes[3]
    nanchors = (out_bytes[4] << 8) | out_bytes[5]
    docw2 = (out_bytes[6] << 8) | out_bytes[7]
    if magic != PROBE_MAGIC:
        fail(f"{page_name}: probe magic mismatch (got 0x{magic:04X})")
    if nlinks != expected_links or nanchors != expected_anchors:
        fail(
            f"{page_name}: probe count mismatch "
            f"(links {nlinks}!={expected_links}, anchors {nanchors}!={expected_anchors})"
        )
    if abs(docw2 - 1920) > 1:
        fail(f"{page_name}: probe html width*2 {docw2} != 1920")
    need_values = 4 + nlinks * 4 + nanchors
    need_bytes = need_values * 2
    if need_bytes > PROBE_MAX_BYTES:
        fail(f"{page_name}: probe payload too large ({need_bytes} bytes)")
    vals: list[int] = []
    for i in range(need_values):
        off = i * 2
        vals.append((out_bytes[off] << 8) | out_bytes[off + 1])
    return vals


def normalize_href_for_match(href: str, page_id: str) -> str | None:
    # Drop javascript: and empty.
    if not href:
        return None
    h = href.strip()
    if not h:
        return None
    if h.lower().startswith("javascript:"):
        return None
    # Ignore pure anchors on same page? They may point to anchors within target;
    # but href resolution relative to page will keep them as same page + fragment.
    # Split fragment.
    base, frag = (h.split("#", 1) + [""])[:2]
    base = base.strip()
    frag = frag.strip()
    # Resolve relative to the page's directory under museum/prd/batrider.
    page_rel = rs.PAGE_BY_ID[page_id]
    page_dir = page_rel.parent
    if base == "":
        # same-page anchor
        resolved = page_rel.as_posix()
    else:
        # Use posixpath-like normalization on URL-ish href.
        # Handle backslashes just in case.
        base = base.replace("\\", "/")
        resolved = posixpath.normpath(posixpath.join(page_dir.as_posix(), base))
    # Keep only the 13 pages and gallery.html.
    # Normalize to our page ids.
    resolved_name = resolved
    # page ids are like "index.html" or "btr_bmps/index.html"
    # resolved may be "prd/batrider/index.html"? No, page_dir is relative to museum.
    # PAGE_BY_ID gives prd/batrider/..., so resolved is prd/batrider/...
    # Map back to page id by suffix.
    page_id_match = None
    for pid, rel in rs.PAGES:
        relp = rel.as_posix()
        if resolved == relp:
            page_id_match = pid
            break
    if page_id_match is None:
        # gallery.html in same dir as index? task says href "gallery.html".
        # index is prd/batrider/index.html, so gallery resolves to prd/batrider/gallery.html
        if resolved.endswith("/gallery.html") or resolved == "gallery.html" or resolved == "prd/batrider/gallery.html":
            return "gallery.html#" + frag
        return None
    return page_id_match + "#" + frag


def collect_links_for_page(lang: str, page_id: str, win_h: int) -> tuple[list[dict], dict[str, int]]:
    build_page = rs.BUILD / lang / "museum" / rs.PAGE_BY_ID[page_id]
    html_text = build_page.read_text(encoding="utf-8")
    expected_hrefs, expected_anchors = parse_dom_lists(with_link_probe(html_text))
    probe_path = build_page.with_name(build_page.stem + ".__lprobe__.html")
    probe_png = build_page.with_name(build_page.stem + ".__lprobe__.png")
    page_name = f"{lang}/{page_id}"
    try:
        probe_path.write_text(with_link_probe(html_text), encoding="utf-8")
        rs.edge_screenshot(rs.file_url(probe_path), probe_png, page_name, win_w=rs.WIN_W, win_h=win_h)
        vals = decode_probe_png(probe_png, page_name, len(expected_hrefs), len(expected_anchors))
    finally:
        for p in (probe_path, probe_png):
            try:
                if p.exists():
                    p.unlink()
            except Exception:
                pass

    nlinks = vals[1]
    nanchors = vals[2]
    # test 35 (user): vals layout: [magic, nlinks, nanchors, docW*2, ...link rects..., ...anchor ys...]
    link_base = 4
    link_vals = vals[link_base:link_base + nlinks * 4]
    anchor_vals = vals[link_base + nlinks * 4:link_base + nlinks * 4 + nanchors]

    anchors: dict[str, int] = {}
    for i, a in enumerate(expected_anchors):
        if i >= len(anchor_vals):
            break
        yy = int(round(anchor_vals[i] / 2 * SCALE))
        name = a.get("name")
        aid = a.get("id")
        if isinstance(name, str) and name:
            anchors.setdefault(name, yy)
        if isinstance(aid, str) and aid:
            anchors.setdefault(aid, yy)

    out = []
    for i, href in enumerate(expected_hrefs):
        base = link_base + i * 4
        if base + 4 > len(vals):
            break
        vx, vy, vw, vh = vals[base], vals[base + 1], vals[base + 2], vals[base + 3]
        if vw <= 0 or vh <= 0:
            continue
        norm = normalize_href_for_match(href, page_id)
        if norm is None:
            continue
        X = int(round(vx / 2 * SCALE))
        Y = int(round(vy / 2 * SCALE))
        W = int(round(vw / 2 * SCALE))
        H = int(round(vh / 2 * SCALE))
        if W <= 0 or H <= 0:
            continue
        target_pid, frag = (norm.split("#", 1) + [""])[:2]
        if target_pid == "gallery.html":
            target = GALLERY_TARGET
        else:
            if target_pid not in WB_PAGES:
                continue
            target = WB_PAGES.index(target_pid)
        out.append(
            {
                "x": X,
                "y": Y,
                "w": W,
                "h": H,
                "target": target,
                "target_pid": target_pid,
                "frag": frag,
            }
        )
    return out, anchors


# ---------- tiles / art ----------

def encode_jpeg_tile(im: Image.Image) -> bytes:
    if im.size != (CHUNK_W, CHUNK_H):
        fail(f"tile must be {CHUNK_W}x{CHUNK_H}, got {im.size}")
    if im.mode != "RGB":
        im = im.convert("RGB")
    buf = io.BytesIO()
    im.save(buf, format="JPEG", quality=TILE_QUALITY, subsampling=2, progressive=False, optimize=False)
    data = buf.getvalue()
    if len(data) > MAX_TILE_BYTES:
        fail(f"JPEG tile too large: {len(data)} bytes")
    # sanity: baseline JPEG starts with SOI and has SOF0 (0xC0), no SOF2 (progressive)
    if not data.startswith(b"\xff\xd8"):
        fail("JPEG missing SOI")
    if b"\xff\xc2" in data:
        fail("JPEG is progressive")
    return data


def load_page_tiles(lang: str, page_id: str, ntiles: int) -> list[bytes]:
    stem = rs.page_stem(page_id)
    out = []
    for k in range(ntiles):
        png = rs.PREVIEW / lang / f"{stem}_{k + 1:02d}.png"
        if not png.exists():
            fail(f"missing preview tile: {png}")
        with Image.open(png) as im:
            im = im.convert("RGB")
            if im.size != (CHUNK_W, CHUNK_H):
                fail(f"{png}: expected {CHUNK_W}x{CHUNK_H}, got {im.size}")
            out.append(encode_jpeg_tile(im))
    return out


def fit_art(im: Image.Image, box_w: int, box_h: int) -> Image.Image:
    src_w, src_h = im.size
    if src_w <= 0 or src_h <= 0:
        fail("invalid art dimensions")
    scale = min(box_w / src_w, box_h / src_h)
    dst_w = max(1, int(round(src_w * scale)))
    dst_h = max(1, int(round(src_h * scale)))
    dst_w = min(dst_w, box_w)
    dst_h = min(dst_h, box_h)
    resized = im.resize((dst_w, dst_h), Image.LANCZOS)
    canvas = Image.new("RGB", (box_w, box_h), (0, 0, 0))
    ox = (box_w - dst_w) // 2
    oy = (box_h - dst_h) // 2
    canvas.paste(resized, (ox, oy))
    return canvas


def make_art_tiles(art_name: str, zoom: int) -> tuple[list[bytes], int, int, int, int]:
    cols = rows = zoom + 1
    box_w = CHUNK_W * cols
    box_h = CHUNK_H * rows
    path = find_art_path(art_name)
    with Image.open(path) as im:
        im.load()
        im = im.convert("RGB")
        canvas = fit_art(im, box_w, box_h)
    tiles = []
    for row in range(rows):
        for col in range(cols):
            x0 = col * CHUNK_W
            y0 = row * CHUNK_H
            tile_im = canvas.crop((x0, y0, x0 + CHUNK_W, y0 + CHUNK_H))
            tiles.append(encode_jpeg_tile(tile_im))
    return tiles, cols, rows, box_w, box_h


# ---------- pack / verify ----------

def build_bin(allow_untranslated: bool) -> Path:
    # 1. Build and render all pages in both languages.
    all_page_ids = list(WB_PAGES)
    page_dims: dict[tuple[str, str], tuple[int, int]] = {}  # (lang,pid) -> (css_h, ntiles)
    for lang in ("en", "ja"):
        build_pages(lang, all_page_ids, allow_untranslated)
    for lang in ("en", "ja"):
        dims = render_pages(lang, all_page_ids)
        for pid, v in dims.items():
            page_dims[(lang, pid)] = v

    # 2. Collect links and anchors for all pages, same language.
    page_links: dict[tuple[str, str], list[dict]] = {}
    page_anchors: dict[tuple[str, str], dict[str, int]] = {}
    for lang in ("en", "ja"):
        for pid in all_page_ids:
            _css_h, ntiles = page_dims[(lang, pid)]
            win_h = rs.WIN_H * max(1, ntiles)
            links, anchors = collect_links_for_page(lang, pid, win_h=win_h)
            page_links[(lang, pid)] = links
            page_anchors[(lang, pid)] = anchors

    # Resolve target_y against target page anchors in same language.
    for lang in ("en", "ja"):
        for pid in all_page_ids:
            for lk in page_links[(lang, pid)]:
                frag = lk.get("frag", "")
                target_pid = lk.get("target_pid")
                if lk["target"] == GALLERY_TARGET or not frag:
                    lk["target_y"] = 0
                else:
                    targ_anchors = page_anchors.get((lang, target_pid), {})
                    lk["target_y"] = int(targ_anchors.get(frag, 0))
                if lk["target_y"] < 0:
                    lk["target_y"] = 0
                if lk["target_y"] >= MAX_Y:
                    lk["target_y"] = MAX_Y - 1

    # 3. Assemble docs in WEB_FORMAT order.
    docs = []  # list of doc dicts
    tile_blobs: list[bytes] = []

    # Pages 0..25
    for page_i, pid in enumerate(all_page_ids):
        for lang_i, lang in enumerate(("en", "ja")):
            doc_index = page_i * 2 + lang_i
            css_h, ntiles = page_dims[(lang, pid)]
            content_h = int(round(css_h * SCALE))
            max_h = ntiles * CHUNK_H
            if content_h < CHUNK_H:
                content_h = CHUNK_H
            if content_h > max_h:
                content_h = max_h
            tiles = load_page_tiles(lang, pid, ntiles)
            if len(tiles) != ntiles:
                fail(f"{lang}/{pid}: tile count mismatch")
            tile0 = len(tile_blobs)
            tile_blobs.extend(tiles)
            links = page_links[(lang, pid)]
            if len(links) > MAX_LINKS_PER_DOC:
                fail(f"{lang}/{pid}: too many links: {len(links)}")
            # Clamp link rects to doc bounds.
            packed_links = []
            for lk in links:
                x, y, w, h = lk["x"], lk["y"], lk["w"], lk["h"]
                if x < 0:
                    w += x
                    x = 0
                if y < 0:
                    h += y
                    y = 0
                if x >= CHUNK_W or y >= content_h:
                    continue
                if w <= 0 or h <= 0:
                    continue
                if x + w > CHUNK_W:
                    w = CHUNK_W - x
                if y + h > content_h:
                    h = content_h - y
                if w <= 0 or h <= 0:
                    continue
                ty = int(lk["target_y"])
                if ty < 0:
                    ty = 0
                if ty >= MAX_Y:
                    ty = MAX_Y - 1
                packed_links.append({
                    "x": x, "y": y, "w": w, "h": h,
                    "target": int(lk["target"]),
                    "target_y": ty,
                })
            docs.append({
                "doc_index": doc_index,
                "name": f"page:{pid}:{lang}",
                "cols": 1,
                "rows": ntiles,
                "w": CHUNK_W,
                "h": content_h,
                "tile0": tile0,
                "links": packed_links,
            })

    # Art 26..49
    for art_i, art_name in enumerate(WB_ARTS):
        for zoom in range(3):
            doc_index = 26 + art_i * 3 + zoom
            tiles, cols, rows, box_w, box_h = make_art_tiles(art_name, zoom)
            if cols > MAX_COLS or rows > MAX_ROWS:
                fail(f"art {art_name} zoom {zoom}: too many cols/rows {cols}x{rows}")
            tile0 = len(tile_blobs)
            tile_blobs.extend(tiles)
            docs.append({
                "doc_index": doc_index,
                "name": f"art:{art_name}:z{zoom}",
                "cols": cols,
                "rows": rows,
                "w": box_w,
                "h": box_h,
                "tile0": tile0,
                "links": [],
            })

    if len(docs) != 50:
        fail(f"expected 50 docs, got {len(docs)}")
    docs.sort(key=lambda d: d["doc_index"])
    for i, d in enumerate(docs):
        if d["doc_index"] != i:
            fail(f"doc index gap/order: got {d['doc_index']} at position {i}")

    # Assign link0/nlink in final order.
    all_links = []
    for d in docs:
        d["link0"] = len(all_links)
        d["nlink"] = len(d["links"])
        if d["nlink"] > MAX_LINKS_PER_DOC:
            fail(f"{d['name']}: too many links {d['nlink']}")
        all_links.extend(d["links"])

    if len(tile_blobs) > MAX_TILES:
        fail(f"too many tiles: {len(tile_blobs)} > {MAX_TILES}")

    # Layout
    header_size = 32
    docs_size = len(docs) * 32
    links_size = len(all_links) * 16
    tiles_size = len(tile_blobs) * 8
    data_off = header_size + docs_size + links_size + tiles_size

    tile_records = []
    cur = data_off
    for blob in tile_blobs:
        tile_records.append((cur, len(blob)))
        cur += len(blob)
    total_size = cur

    if rs.WORK is None:
        fail("--work not set; call rs.set_work() first")
    out = rs.WORK / "batrider360_web.bin"
    out.parent.mkdir(parents=True, exist_ok=True)
    with open(out, "xb") as f:
        # Header
        f.write(b"BRWB")
        f.write(struct.pack(">IIIIIII", 1, len(docs), len(all_links), len(tile_blobs), 0, 0, 0))
        # Docs
        for d in docs:
            f.write(struct.pack(
                ">HHIIIIIII",
                d["cols"], d["rows"], d["w"], d["h"],
                d["tile0"], d["link0"], d["nlink"], 0, 0
            ))
        # Links
        for lk in all_links:
            f.write(struct.pack(
                ">HHHHHHI",
                lk["x"], lk["y"], lk["w"], lk["h"],
                lk["target"], lk["target_y"], 0
            ))
        # Tiles
        for off, nbytes in tile_records:
            f.write(struct.pack(">II", off, nbytes))
        # Data
        for blob in tile_blobs:
            f.write(blob)

    # 5. Verify
    verify_bin(out)

    # Print report
    for d in docs:
        nbytes = 0
        for t in range(d["tile0"], d["tile0"] + d["cols"] * d["rows"]):
            nbytes += tile_records[t][1]
        kb = nbytes / 1024.0
        log(f"doc {d['doc_index']:2d} {d['name']}: tiles={d['cols']*d['rows']} links={d['nlink']} KB={kb:.1f}")
    log(f"total: {total_size} bytes ({total_size/1024/1024:.2f} MB), docs={len(docs)} links={len(all_links)} tiles={len(tile_blobs)}")
    return out


def verify_bin(path: Path) -> None:
    data = path.read_bytes()
    if len(data) < 32:
        fail("bin too small")
    if data[:4] != b"BRWB":
        fail("bad magic")
    ver, ndocs, nlinks, ntiles, z0, z1, z2 = struct.unpack(">IIIIIII", data[4:32])
    if ver != 1:
        fail(f"bad version {ver}")
    if (z0, z1, z2) != (0, 0, 0):
        fail("header reserved fields not zero")
    if ndocs != 50:
        fail(f"expected ndocs=50, got {ndocs}")
    if ntiles > MAX_TILES:
        fail(f"ntiles {ntiles} > {MAX_TILES}")

    off = 32
    docs = []
    for i in range(ndocs):
        rec = data[off:off + 32]
        if len(rec) < 32:
            fail(f"truncated doc {i}")
        cols, rows, w, h, tile0, link0, nlink, r0, r1 = struct.unpack(">HHIIIIIII", rec)
        docs.append({
            "cols": cols, "rows": rows, "w": w, "h": h,
            "tile0": tile0, "link0": link0, "nlink": nlink,
            "r0": r0, "r1": r1,
        })
        off += 32

    links = []
    for i in range(nlinks):
        rec = data[off:off + 16]
        if len(rec) < 16:
            fail(f"truncated link {i}")
        x, y, w, h, target, target_y, r0 = struct.unpack(">HHHHHHI", rec)
        links.append({"x": x, "y": y, "w": w, "h": h, "target": target, "target_y": target_y, "r0": r0})
        off += 16

    tiles = []
    for i in range(ntiles):
        rec = data[off:off + 8]
        if len(rec) < 8:
            fail(f"truncated tile {i}")
        toff, tbytes = struct.unpack(">II", rec)
        tiles.append((toff, tbytes))
        off += 8

    # Verify docs
    for i, d in enumerate(docs):
        if d["r0"] != 0 or d["r1"] != 0:
            fail(f"doc {i}: reserved not zero")
        if d["cols"] < 1 or d["cols"] > MAX_COLS:
            fail(f"doc {i}: cols {d['cols']}")
        if d["rows"] < 1 or d["rows"] > MAX_ROWS:
            fail(f"doc {i}: rows {d['rows']}")
        if d["w"] > d["cols"] * CHUNK_W:
            fail(f"doc {i}: w {d['w']} > {d['cols']*CHUNK_W}")
        if d["h"] > d["rows"] * CHUNK_H:
            fail(f"doc {i}: h {d['h']} > {d['rows']*CHUNK_H}")
        if d["nlink"] > MAX_LINKS_PER_DOC:
            fail(f"doc {i}: nlink {d['nlink']}")
        tile_count = d["cols"] * d["rows"]
        if d["tile0"] + tile_count > ntiles:
            fail(f"doc {i}: tile range out of bounds")
        if d["link0"] + d["nlink"] > nlinks:
            fail(f"doc {i}: link range out of bounds")

    # Verify links
    for i, lk in enumerate(links):
        if lk["r0"] != 0:
            fail(f"link {i}: reserved not zero")
        if lk["w"] == 0 or lk["h"] == 0:
            fail(f"link {i}: empty rect")
        if lk["target"] > GALLERY_TARGET:
            fail(f"link {i}: bad target {lk['target']}")
        if lk["target_y"] >= MAX_Y:
            fail(f"link {i}: target_y {lk['target_y']}")

    # Verify each link inside its doc
    for di, d in enumerate(docs):
        for j in range(d["nlink"]):
            li = d["link0"] + j
            lk = links[li]
            if lk["x"] + lk["w"] > d["w"] or lk["y"] + lk["h"] > d["h"]:
                fail(f"doc {di} link {li}: outside doc bounds ({lk} in {d['w']}x{d['h']})")

    # Verify tiles
    file_len = len(data)
    for i, (toff, tbytes) in enumerate(tiles):
        if tbytes == 0 or tbytes > MAX_TILE_BYTES:
            fail(f"tile {i}: bad size {tbytes}")
        if toff + tbytes > file_len:
            fail(f"tile {i}: out of file bounds")
        blob = data[toff:toff + tbytes]
        try:
            with Image.open(io.BytesIO(blob)) as im:
                im.load()
                if im.format != "JPEG":
                    fail(f"tile {i}: not JPEG ({im.format})")
                if im.size != (CHUNK_W, CHUNK_H):
                    fail(f"tile {i}: size {im.size}")
                # Baseline check: Pillow exposes 'progressive'
                if getattr(im.info, "get", lambda *_: False)("progressive", False):
                    fail(f"tile {i}: progressive JPEG")
        except PackError:
            raise
        except Exception as e:
            fail(f"tile {i}: decode failed: {e}")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Pack batrider360_web.bin")
    parser.add_argument("--work", required=True,
                        help="Work directory for all outputs (must be inside <repo>/work and must not exist yet)")
    parser.add_argument("--allow-untranslated", action="store_true",
                        help="Allow untranslated Japanese runs in EN pages")
    args = parser.parse_args(argv)
    try:
        rs.set_work(args.work)
        out = build_bin(allow_untranslated=args.allow_untranslated)
        log(f"wrote {out}")
        return 0
    except PackError as e:
        print(f"ERROR: {e}", file=sys.stderr)
        return 2
    except SystemExit as e:
        msg = e.code if isinstance(e.code, str) else str(e)
        if msg and msg != "0":
            print(f"ERROR: {msg}", file=sys.stderr)
        return e.code if isinstance(e.code, int) else 2
    except KeyboardInterrupt:
        print("interrupted", file=sys.stderr)
        return 130


if __name__ == "__main__":
    raise SystemExit(main())
