#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Generate both DEV 0.25 field manuals from the maintained Markdown.
Requires Pillow and reportlab. No network, system fonts or hardware access.
"""
from pathlib import Path
import html
import re
from PIL import Image as PILImage
from reportlab.lib import colors
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.platypus import (
    SimpleDocTemplate, Paragraph, Spacer, Image, Table, TableStyle,
    PageBreak, KeepTogether,
)

ROOT = Path(__file__).resolve().parents[1]
DOCS = ROOT / "docs"
for name, suffix in (("Body", "Medium"), ("Bold", "Bold")):
    pdfmetrics.registerFont(TTFont(name, str(ROOT / "assets/fonts" /
        f"BarlowSemiCondensed-{suffix}.ttf")))
pdfmetrics.registerFontFamily("Body", normal="Body", bold="Bold",
                              italic="Body", boldItalic="Bold")
W, H = A4
BG = colors.HexColor("#101014")
RED = colors.HexColor("#ff5262")
WHITE = colors.HexColor("#f2f1f0")
GRAY = colors.HexColor("#a9a7af")
DIM = colors.HexColor("#303039")
styles = {
    "body": ParagraphStyle("body", fontName="Body", fontSize=13,
                           leading=18, textColor=WHITE, spaceAfter=12),
    "heading": ParagraphStyle("heading", fontName="Bold", fontSize=27,
                              leading=32, textColor=WHITE, spaceAfter=18),
    "caption": ParagraphStyle("caption", fontName="Body", fontSize=10,
                              leading=13, textColor=GRAY, spaceAfter=8),
    "cell": ParagraphStyle("cell", fontName="Body", fontSize=12,
                           leading=15, textColor=WHITE),
    "header": ParagraphStyle("header", fontName="Bold", fontSize=12,
                             leading=15, textColor=RED),
}

def para(s, kind="body"):
    # Keep meaningful link labels in the printed manual; retain destinations in Markdown.
    s = re.sub(r"\[([^\]]+)\]\([^\n)]*\)", r"\1", s)
    s = html.escape(s)
    s = re.sub(r"\*\*(.*?)\*\*", r"<b>\1</b>", s)
    s = re.sub(r"`([^`]+)`", r"<b>\1</b>", s)
    return Paragraph(s, styles[kind])

def page(c, doc, lang):
    c.setFillColor(BG)
    c.rect(0, 0, W, H, fill=1, stroke=0)
    c.setFillColor(RED)
    c.rect(0, H-8, W, 8, fill=1, stroke=0)
    c.setFont("Body", 10)
    c.setFillColor(GRAY)
    c.drawString(40, H-29, "SOEDOKU / FM-1   //   FIELD MANUAL")
    c.drawRightString(W-40, H-29, "DEV 0.25 / " + lang)
    c.setStrokeColor(DIM)
    c.line(40, 36, W-40, 36)
    c.drawString(40, 21, "UNDERGROUND GROOVEBOX / EXPERIMENTAL")
    c.drawRightString(W-40, 21, f"{doc.page:02d}")

def cover(c, doc, lang, logo_path):
    page(c, doc, lang)
    with PILImage.open(logo_path) as im:
        scale = min((W-100)/im.width, 290/im.height)
        iw, ih = im.width*scale, im.height*scale
    c.drawImage(str(logo_path), (W-iw)/2, 410+(290-ih)/2, iw, ih, mask="auto")
    c.setFillColor(WHITE)
    c.setFont("Bold", 44)
    c.drawString(40, 322, "FIELD MANUAL" if lang == "EN" else "HANDLEIDING")
    c.drawString(40, 269, "SOEDOKU")
    c.setFillColor(RED)
    c.setFont("Bold", 19)
    c.drawString(40, 226, "DEV 0.25 / PERFORMANCE PROFILER")
    c.setFillColor(GRAY)
    c.setFont("Body", 15)
    c.drawString(40, 195, "Hardtek. Tribe. Gabber. / M-VAVE FM-1")

def make(lang, source, output, logo):
    md = source.read_text(encoding="utf-8")
    intro, *chapters = re.split(r"^## ", md, flags=re.M)
    intro_lines = [l.strip() for l in intro.splitlines()
                   if l.strip() and not l.startswith("#")]
    story = [Spacer(1, 1), PageBreak(), para("DEV 0.25 / " + lang, "heading")]
    story.extend(para(line) for line in intro_lines)
    for section in chapters:
        title, body = section.split("\n", 1)
        story.extend([PageBreak(), para(title, "heading")])
        lines = body.splitlines()
        i = 0
        while i < len(lines):
            line = lines[i].strip()
            i += 1
            if not line:
                continue
            if line.startswith("|"):
                rows = [line]
                while i < len(lines) and lines[i].lstrip().startswith("|"):
                    rows.append(lines[i].strip())
                    i += 1
                data = [[para(cell.strip(), "header" if j == 0 else "cell")
                         for cell in row.strip("|").split("|")]
                        for j, row in enumerate(rows) if j != 1]
                widths = [110, 150, W-80-260] if len(data[0]) == 3 else None
                table = Table(data, colWidths=widths, repeatRows=1, hAlign="LEFT")
                table.setStyle(TableStyle([
                    ("BACKGROUND", (0,0), (-1,0), DIM),
                    ("VALIGN", (0,0), (-1,-1), "TOP"),
                    ("TOPPADDING", (0,0), (-1,-1), 8),
                    ("BOTTOMPADDING", (0,0), (-1,-1), 8),
                    ("LINEBELOW", (0,0), (-1,-1), .4, DIM),
                ]))
                story.extend([table, Spacer(1, 12)])
                continue
            if line.startswith("!["):
                pairs = re.findall(r"!\[(.*?)\]\((.*?)\)", line)
                if not pairs:
                    raise ValueError(f"Invalid image line: {line}")
                for label, src in pairs:
                    fp = (DOCS / src).resolve()
                    if DOCS not in fp.parents or not fp.is_file():
                        raise ValueError(f"Missing or invalid image: {src}")
                    with PILImage.open(fp) as im:
                        w = min(216, im.width)
                        h = w * im.height / im.width
                    story.append(KeepTogether([
                        Image(str(fp), width=w, height=h, hAlign="LEFT"),
                        para(label + " / SIMULATOR", "caption"),
                    ]))
                continue
            story.append(para(line))
    doc = SimpleDocTemplate(str(output), pagesize=A4,
        leftMargin=40, rightMargin=40, topMargin=55, bottomMargin=50,
        title="SOEDOKU FM-1 - DEV 0.25 / " + lang, author="SOEDOKU")
    doc.build(story, onFirstPage=lambda c,d: cover(c,d,lang,logo),
              onLaterPages=lambda c,d: page(c,d,lang))
    print("Generated:", output)

def main():
    build = ROOT / "build"
    build.mkdir(exist_ok=True)
    logo = build / "soedoku-manual-logo.png"
    with PILImage.open(ROOT / "assets/soedoku-logo-original.webp") as im:
        im.convert("RGBA").save(logo)
    make("EN", DOCS / "SOEDOKU-MANUAL-EN.md", DOCS / "SOEDOKU-MANUAL-EN.pdf", logo)
    make("NL", DOCS / "HANDLEIDING-SOEDOKU.md", DOCS / "HANDLEIDING-SOEDOKU.pdf", logo)

if __name__ == "__main__":
    main()
