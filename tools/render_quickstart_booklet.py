#!/usr/bin/env python3
"""Render a US-Letter saddle-stitch booklet proof of the quick start.

Reads ``docs/quickstart/pages/*.md``, lays each page out at half-letter
(5.5 × 8.5 in — a folded Letter sheet), then imposes them for duplex
printing:

  Sheet 1 front: 16 | 1
  Sheet 1 back:   2 | 15
  ...
  Sheet 4 back:   8 | 9

Print the output PDF duplex on Letter, flip on the short edge, fold in
half, and staple on the fold.

Usage (from repo root):
    .venv/bin/python tools/render_quickstart_booklet.py
"""

from __future__ import annotations

import argparse
import base64
import html
import mimetypes
import re
import tempfile
from dataclasses import dataclass
from pathlib import Path

from playwright.sync_api import sync_playwright
from pypdf import PdfReader, PdfWriter, Transformation
from pypdf.generic import RectangleObject

ROOT = Path(__file__).resolve().parents[1]
PAGES_DIR = ROOT / "docs" / "quickstart" / "pages"
PROOF_DIR = ROOT / "docs" / "quickstart" / "proof"
FONT_DIR = ROOT / ".tools" / "fonts"
FONT_SANS = FONT_DIR / "IBMPlexSans-Regular.ttf"
FONT_SANS_SB = FONT_DIR / "IBMPlexSans-SemiBold.ttf"
FONT_MONO = FONT_DIR / "IBMPlexMono-Regular.ttf"

INK = "#262C2B"
PAPER = "#FFFFFF"
COPPER = "#B87333"
RULE = "#D4D4D4"
MUTED = "#6B6B6B"

# Half-letter page (folded US Letter). Slightly larger than final A6 trim.
PAGE_W_IN = 5.5
PAGE_H_IN = 8.5
LETTER_W_PT = 11 * 72  # landscape Letter width
LETTER_H_PT = 8.5 * 72
HALF_W_PT = 5.5 * 72


@dataclass
class PageDoc:
    number: int
    title: str
    body_md: str
    path: Path


def ensure_fonts() -> None:
    if FONT_SANS.exists() and FONT_MONO.exists():
        return
    # Reuse the quickstart font downloader if fonts are missing.
    from render_quickstart import ensure_fonts as _ensure

    _ensure()


def parse_frontmatter(text: str) -> tuple[dict[str, str], str]:
    if not text.startswith("---"):
        return {}, text
    end = text.find("\n---", 3)
    if end < 0:
        return {}, text
    fm_raw = text[3:end].strip()
    body = text[end + 4 :].lstrip("\n")
    meta: dict[str, str] = {}
    for line in fm_raw.splitlines():
        if ":" not in line:
            continue
        key, val = line.split(":", 1)
        meta[key.strip()] = val.strip().strip('"')
    # Drop HTML layout comments from body.
    body = re.sub(r"<!--.*?-->", "", body, flags=re.S).strip() + "\n"
    return meta, body


def load_pages() -> list[PageDoc]:
    pages: list[PageDoc] = []
    for path in sorted(PAGES_DIR.glob("*.md")):
        meta, body = parse_frontmatter(path.read_text(encoding="utf-8"))
        pages.append(
            PageDoc(
                number=int(meta.get("page", path.stem.split("-")[0])),
                title=meta.get("title", path.stem),
                body_md=body,
                path=path,
            )
        )
    pages.sort(key=lambda p: p.number)
    if len(pages) != 16:
        raise SystemExit(f"expected 16 pages, found {len(pages)}")
    return pages


def md_inline(text: str) -> str:
    text = html.escape(text)
    text = re.sub(r"`([^`]+)`", r'<code class="mono">\1</code>', text)
    text = re.sub(r"\*\*([^*]+)\*\*", r"<strong>\1</strong>", text)
    text = re.sub(r"(?<!\*)\*([^*]+)\*(?!\*)", r"<em>\1</em>", text)
    return text


def resolve_asset(page_path: Path, rel: str) -> Path:
    return (page_path.parent / rel).resolve()


def data_uri(path: Path) -> str:
    mime = mimetypes.guess_type(path.name)[0] or "application/octet-stream"
    payload = base64.b64encode(path.read_bytes()).decode("ascii")
    return f"data:{mime};base64,{payload}"


def md_to_html(page: PageDoc) -> str:
    lines = page.body_md.splitlines()
    out: list[str] = []
    i = 0
    in_ul = False
    in_ol = False
    table_rows: list[list[str]] = []

    def close_lists() -> None:
        nonlocal in_ul, in_ol
        if in_ul:
            out.append("</ul>")
            in_ul = False
        if in_ol:
            out.append("</ol>")
            in_ol = False

    def flush_table() -> None:
        nonlocal table_rows
        if not table_rows:
            return
        # Drop markdown separator row.
        rows = [r for r in table_rows if not all(re.fullmatch(r":?-+:?", c.strip()) for c in r)]
        if not rows:
            table_rows = []
            return
        out.append('<table class="spec">')
        for ri, row in enumerate(rows):
            tag = "th" if ri == 0 else "td"
            out.append("<tr>")
            for cell in row:
                # Allow explicit <br> breaks used in bank grid cells.
                cell_html = md_inline(cell.strip().replace("<br>", "\n"))
                cell_html = cell_html.replace("\n", "<br/>")
                out.append(f"<{tag}>{cell_html}</{tag}>")
            out.append("</tr>")
        out.append("</table>")
        table_rows = []

    while i < len(lines):
        line = lines[i]
        stripped = line.strip()

        if stripped.startswith("|") and stripped.endswith("|"):
            close_lists()
            cells = [c.strip() for c in stripped.strip("|").split("|")]
            table_rows.append(cells)
            i += 1
            continue
        else:
            flush_table()

        if not stripped:
            close_lists()
            i += 1
            continue

        if stripped == "---":
            close_lists()
            out.append('<hr class="rule"/>')
            i += 1
            continue

        img = re.match(r"!\[([^\]]*)\]\(([^)]+)\)", stripped)
        if img:
            close_lists()
            alt, rel = img.group(1), img.group(2)
            asset = resolve_asset(page.path, rel)
            if asset.exists():
                out.append(
                    f'<figure class="fig"><img src="{data_uri(asset)}" alt="{html.escape(alt)}"/></figure>'
                )
            else:
                out.append(f'<p class="missing">[missing asset: {html.escape(rel)}]</p>')
            i += 1
            continue

        if stripped.startswith("# "):
            close_lists()
            out.append(f"<h1>{md_inline(stripped[2:])}</h1>")
            i += 1
            continue
        if stripped.startswith("## "):
            close_lists()
            out.append(f"<h2>{md_inline(stripped[3:])}</h2>")
            i += 1
            continue

        ol = re.match(r"^(\d+)\.\s+(.*)$", stripped)
        if ol:
            if in_ul:
                out.append("</ul>")
                in_ul = False
            if not in_ol:
                out.append("<ol>")
                in_ol = True
            out.append(f"<li>{md_inline(ol.group(2))}</li>")
            i += 1
            continue

        if stripped.startswith("- "):
            if in_ol:
                out.append("</ol>")
                in_ol = False
            if not in_ul:
                out.append("<ul>")
                in_ul = True
            out.append(f"<li>{md_inline(stripped[2:])}</li>")
            i += 1
            continue

        close_lists()
        # Caption lines often start with *Fig.
        if stripped.startswith("*") and stripped.endswith("*") and stripped.startswith("*Fig"):
            out.append(f'<p class="caption">{md_inline(stripped.strip("*"))}</p>')
        else:
            out.append(f"<p>{md_inline(stripped)}</p>")
        i += 1

    flush_table()
    close_lists()
    return "\n".join(out)


def page_html(page: PageDoc, is_cover: bool) -> str:
    body = md_to_html(page)
    cover_class = " cover" if is_cover else ""
    footer = f'{page.number:02d} · {html.escape(page.title)}'
    return f"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8"/>
<style>
@font-face {{
  font-family: "Plex";
  src: url("{FONT_SANS.as_uri()}") format("truetype");
  font-weight: 400;
}}
@font-face {{
  font-family: "Plex";
  src: url("{FONT_SANS_SB.as_uri()}") format("truetype");
  font-weight: 600;
}}
@font-face {{
  font-family: "PlexMono";
  src: url("{FONT_MONO.as_uri()}") format("truetype");
  font-weight: 400;
}}
* {{ box-sizing: border-box; }}
@page {{
  size: {PAGE_W_IN}in {PAGE_H_IN}in;
  margin: 0;
}}
html, body {{
  margin: 0; padding: 0;
  width: {PAGE_W_IN}in;
  height: {PAGE_H_IN}in;
  background: {PAPER};
  color: {INK};
  font-family: "Plex", sans-serif;
  -webkit-font-smoothing: antialiased;
  print-color-adjust: exact;
  -webkit-print-color-adjust: exact;
}}
.page {{
  width: {PAGE_W_IN}in;
  height: {PAGE_H_IN}in;
  padding: 0.42in 0.40in 0.48in;
  position: relative;
  overflow: hidden;
  background: {PAPER};
}}
.page.cover {{
  display: flex;
  flex-direction: column;
  justify-content: space-between;
  padding-top: 0.55in;
  padding-bottom: 0.55in;
}}
.page.cover h1 {{
  font-size: 28pt;
  letter-spacing: 0.04em;
  margin: 0 0 0.15in;
  font-weight: 600;
}}
.page.cover .tag {{
  color: {MUTED};
  font-size: 11pt;
  margin: 0 0 0.25in;
}}
.page.cover .fig {{
  flex: 1;
  display: flex;
  align-items: center;
  justify-content: center;
  margin: 0.1in 0;
}}
.page.cover .fig img {{
  max-height: 4.6in;
  width: auto;
  max-width: 100%;
}}
.page.cover .footblock {{
  display: flex;
  justify-content: space-between;
  align-items: baseline;
  border-top: 1.5pt solid {COPPER};
  padding-top: 0.18in;
  margin-top: 0.1in;
  font-family: "PlexMono", monospace;
  font-size: 9pt;
  letter-spacing: 0.08em;
}}
.content {{
  height: 100%;
  overflow: hidden;
}}
h1 {{
  font-size: 16pt;
  font-weight: 600;
  margin: 0 0 0.14in;
  line-height: 1.15;
}}
h2 {{
  font-size: 10pt;
  font-weight: 600;
  margin: 0.16in 0 0.06in;
  color: {COPPER};
  letter-spacing: 0.04em;
  text-transform: uppercase;
}}
p {{
  font-size: 8.2pt;
  line-height: 1.35;
  margin: 0 0 0.08in;
}}
p.caption {{
  font-size: 7pt;
  color: {MUTED};
  margin: 0.02in 0 0.10in;
}}
ul, ol {{
  margin: 0 0 0.10in;
  padding-left: 0.22in;
  font-size: 8.2pt;
  line-height: 1.35;
}}
li {{ margin: 0 0 0.03in; }}
code, .mono {{
  font-family: "PlexMono", monospace;
  font-size: 0.92em;
}}
strong {{ font-weight: 600; }}
hr.rule {{
  border: none;
  border-top: 1pt solid {RULE};
  margin: 0.14in 0;
}}
figure.fig {{
  margin: 0.06in 0 0.08in;
  text-align: center;
}}
figure.fig img {{
  max-width: 100%;
  max-height: 2.35in;
  height: auto;
  object-fit: contain;
}}
/* Dense image pages: shrink figures a bit more when several appear. */
.page.dense figure.fig img {{ max-height: 1.55in; }}
.page.screens figure.fig img {{ max-height: 0.85in; }}
table.spec {{
  width: 100%;
  border-collapse: collapse;
  font-size: 7pt;
  margin: 0.06in 0 0.10in;
}}
table.spec th, table.spec td {{
  border-top: 0.6pt solid {RULE};
  padding: 0.04in 0.05in;
  text-align: left;
  vertical-align: top;
}}
table.spec th {{
  font-weight: 600;
  border-top: 1.5pt solid {COPPER};
  font-family: "PlexMono", monospace;
  font-size: 6.5pt;
  letter-spacing: 0.03em;
}}
table.spec td:first-child {{
  width: 38%;
  font-family: "PlexMono", monospace;
  font-size: 6.5pt;
}}
.page-num {{
  position: absolute;
  left: 0.40in;
  right: 0.40in;
  bottom: 0.22in;
  font-family: "PlexMono", monospace;
  font-size: 7pt;
  color: {MUTED};
  display: flex;
  justify-content: space-between;
}}
.missing {{ color: #b00020; font-size: 8pt; }}
</style>
</head>
<body>
  <div class="page{cover_class}" id="page">
    <div class="content">
      {body}
    </div>
    {'' if is_cover else f'<div class="page-num"><span>QC-QS-001</span><span>{footer}</span></div>'}
  </div>
</body>
</html>
"""


def classify_density(page: PageDoc) -> str:
    imgs = len(re.findall(r"!\[", page.body_md))
    if page.number == 1:
        return "cover"
    if page.number in (7, 8):
        return "screens" if imgs >= 3 else "dense"
    if imgs >= 3:
        return "dense"
    return "normal"


def prepare_html(doc: PageDoc) -> str:
    density = classify_density(doc)
    html_doc = page_html(doc, is_cover=(doc.number == 1))
    if density == "dense":
        html_doc = html_doc.replace('class="page"', 'class="page dense"', 1)
    elif density == "screens":
        html_doc = html_doc.replace('class="page"', 'class="page screens"', 1)
    if doc.number == 1:
        html_doc = html_doc.replace(
            "<p>QUICK START</p>\n<p><code class=\"mono\">QC-01</code></p>",
            '<div class="footblock"><span>QUICK START</span><span>QC-01</span></div>',
        )
        html_doc = html_doc.replace(
            "<p>One prompt a day.</p>",
            '<p class="tag">One prompt a day.</p>',
        )
    return html_doc


def render_page_pdfs(pages: list[PageDoc], tmp_dir: Path) -> list[Path]:
    """Render each half-letter page as a vector PDF (sharp type, full-res images)."""
    paths: list[Path] = []
    with sync_playwright() as playwright:
        browser = playwright.chromium.launch()
        # Large viewport so layout CSS inches resolve cleanly before PDF print.
        context = browser.new_context(
            viewport={"width": 1200, "height": 1800},
            device_scale_factor=2,
        )
        page = context.new_page()
        for doc in pages:
            html_doc = prepare_html(doc)
            page.set_content(html_doc, wait_until="load")
            page.evaluate("document.fonts.ready")
            page.wait_for_timeout(200)
            out = tmp_dir / f"page-{doc.number:02d}.pdf"
            page.pdf(
                path=str(out),
                width=f"{PAGE_W_IN}in",
                height=f"{PAGE_H_IN}in",
                print_background=True,
                margin={"top": "0", "right": "0", "bottom": "0", "left": "0"},
                prefer_css_page_size=False,
            )
            paths.append(out)
            print(f"page {doc.number:02d}: {doc.title}")
        browser.close()
    return paths


def impose_booklet_pdf(page_pdfs: list[Path], out_path: Path) -> None:
    """Saddle-stitch impose half-letter pages onto Letter landscape duplex sheets."""
    n = len(page_pdfs)
    if n % 4 != 0:
        raise SystemExit(f"booklet page count must be multiple of 4, got {n}")

    readers = [PdfReader(str(p)) for p in page_pdfs]
    writer = PdfWriter()
    sheet_count = n // 4

    for s in range(sheet_count):
        front_left = n - 2 * s
        front_right = 1 + 2 * s
        back_left = 2 + 2 * s
        back_right = n - 1 - 2 * s

        def add_sheet(left_num: int, right_num: int) -> None:
            sheet = writer.add_blank_page(width=LETTER_W_PT, height=LETTER_H_PT)
            left = readers[left_num - 1].pages[0]
            right = readers[right_num - 1].pages[0]
            # Normalize mediabox in case Chromium rounds sizes.
            left.mediabox = RectangleObject((0, 0, HALF_W_PT, LETTER_H_PT))
            right.mediabox = RectangleObject((0, 0, HALF_W_PT, LETTER_H_PT))
            sheet.merge_transformed_page(left, Transformation().translate(0, 0))
            sheet.merge_transformed_page(right, Transformation().translate(HALF_W_PT, 0))

        add_sheet(front_left, front_right)
        add_sheet(back_left, back_right)
        print(
            f"sheet {s + 1}: front {front_left:02d}|{front_right:02d}  "
            f"back {back_left:02d}|{back_right:02d}"
        )

    out_path.parent.mkdir(parents=True, exist_ok=True)
    with out_path.open("wb") as fh:
        writer.write(fh)


def write_instructions(path: Path) -> None:
    path.write_text(
        """Quest Camera Quick Start — Letter booklet proof
=================================================

File: quickstart-booklet-letter.pdf

How to print
------------
1. Open the PDF.
2. Print on US Letter, double-sided (duplex).
3. Flip on the SHORT edge (important — sheets are landscape).
4. Print all pages in order (4 sheets / 8 PDF pages).
5. Stack the sheets, fold in half along the center guide.
6. Staple on the fold (two staples). Page 1 is the cover.

Result
------
A 16-page half-letter booklet (~5.5 × 8.5 in). The final product trim is
A6 (105 × 148 mm); this proof is larger so it fills a folded Letter sheet
and reads like a small electronics guide.

CUPS example (this machine)
---------------------------
lp -d Brother_MFC_L3780CDW_series -o media=Letter -o sides=two-sided-short-edge \\
  docs/quickstart/proof/quickstart-booklet-letter.pdf

Regenerate
----------
.venv/bin/python tools/render_quickstart_booklet.py

Notes
-----
Pages are vector PDF (Chromium print) with embedded full-resolution images,
then imposed onto Letter landscape. Preview and print should stay sharp.
""",
        encoding="utf-8",
    )


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--out",
        type=Path,
        default=PROOF_DIR / "quickstart-booklet-letter.pdf",
        help="output PDF path",
    )
    args = parser.parse_args()

    ensure_fonts()
    pages = load_pages()
    print(f"rendering {len(pages)} vector pages…")
    with tempfile.TemporaryDirectory(prefix="qc-booklet-") as tmp:
        page_pdfs = render_page_pdfs(pages, Path(tmp))
        print("imposing saddle-stitch booklet…")
        impose_booklet_pdf(page_pdfs, args.out)
    write_instructions(args.out.with_name("PRINT.txt"))
    size_mb = args.out.stat().st_size / (1024 * 1024)
    print(f"wrote {args.out} ({size_mb:.1f} MB)")
    print(f"wrote {args.out.with_name('PRINT.txt')}")


if __name__ == "__main__":
    main()
