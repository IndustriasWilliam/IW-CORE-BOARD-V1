#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Gerador de datasheet (formato Industrias William).
Uso:
    python3 generate_datasheet.py config.json

Le os dados da placa de um arquivo JSON e produz <product>_Datasheet.pdf
no mesmo diretorio. Veja config_example.json para o formato.

Dependencias: reportlab, pillow, e LibreOffice (soffice) para rasterizar
o diagrama de blocos e a logo transparente. Todos disponiveis neste ambiente.
"""
import sys, os, json, subprocess, collections
from reportlab.lib.pagesizes import A4
from reportlab.lib.units import mm
from reportlab.lib import colors
from reportlab.lib.enums import TA_RIGHT, TA_CENTER, TA_JUSTIFY
from reportlab.platypus import (BaseDocTemplate, PageTemplate, Frame, Paragraph, Spacer,
    Table, TableStyle, Image, NextPageTemplate, PageBreak, Flowable)
from reportlab.lib.styles import ParagraphStyle
from PIL import Image as PILImage

# ---------------------------------------------------------------- helpers
def md(t):
    """Converte **bold** simples em <b>...</b> para os Paragraphs."""
    import re
    return re.sub(r"\*\*(.+?)\*\*", r"<b>\1</b>", str(t))

def run(cmd):
    subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)

# ---------------------------------------------------------------- asset prep
def prep_logo(src, outdir):
    """Recorta a logo pela bounding box do alfa (preserva transparencia)."""
    out = os.path.join(outdir, "_logo_clean.png")
    im = PILImage.open(src).convert("RGBA")
    a = im.split()[-1]
    bb = a.getbbox()
    if bb:
        m = 30
        l, t, r, b = bb
        im = im.crop((max(0, l-m), max(0, t-m), min(im.size[0], r+m), min(im.size[1], b+m)))
    im.save(out)
    return out

def build_block_diagram(cfg, outdir):
    """Gera um diagrama de blocos radial a partir de cfg['block_diagram'].
    Retorna o caminho do PNG, ou None."""
    bd = cfg.get("block_diagram")
    if not bd:
        return None
    if isinstance(bd, str):  # caminho de imagem pronta
        return os.path.join(outdir, bd)
    if bd.get("image"):
        return os.path.join(outdir, bd["image"])

    core = bd.get("core", {"title": cfg.get("product", "CORE"), "lines": []})
    blocks = bd.get("blocks", [])
    left = [b for b in blocks if b.get("side") == "left"]
    right = [b for b in blocks if b.get("side") == "right"]
    top = [b for b in blocks if b.get("side") == "top"]
    bottom = [b for b in blocks if b.get("side") == "bottom"]

    W, H = 780, 360
    cx0, cy0, cw, ch = 305, 130, 170, 100
    def card(x, y, w, h, title, sub):
        s = (f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="8" fill="#f4f6f8" '
             f'stroke="#d4dae1" stroke-width="1.2" filter="url(#sh)"/>')
        s += f'<text x="{x+w/2}" y="{y+(h/2-2 if sub else h/2+3)}" text-anchor="middle" fill="#1b2733" font-size="11" font-weight="bold">{title}</text>'
        if sub:
            s += f'<text x="{x+w/2}" y="{y+h/2+12}" text-anchor="middle" fill="#5b6573" font-size="9">{sub}</text>'
        return s
    def arrow(x1, y1, x2, y2, power):
        col = "#C0392B" if power else "#5b6573"
        mk = "url(#ap)" if power else "url(#ad)"
        wd = 1.8 if power else 1.5
        return f'<path d="M{x1},{y1} L{x2},{y2}" stroke="{col}" stroke-width="{wd}" fill="none" marker-end="{mk}"/>'

    svg = [f'<svg viewBox="0 0 {W} {H}" width="{W*2}" height="{H*2}" xmlns="http://www.w3.org/2000/svg" font-family="Arial, sans-serif">',
        '<defs>',
        '<marker id="ad" markerWidth="9" markerHeight="9" refX="6.5" refY="3" orient="auto"><path d="M0,0 L6.5,3 L0,6 z" fill="#5b6573"/></marker>',
        '<marker id="ap" markerWidth="9" markerHeight="9" refX="6.5" refY="3" orient="auto"><path d="M0,0 L6.5,3 L0,6 z" fill="#C0392B"/></marker>',
        '<linearGradient id="core" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#26456e"/><stop offset="1" stop-color="#16263d"/></linearGradient>',
        '<filter id="sh" x="-20%" y="-20%" width="140%" height="140%"><feDropShadow dx="0" dy="1.5" stdDeviation="2" flood-color="#9aa3ad" flood-opacity="0.5"/></filter>',
        '</defs>',
        f'<rect width="{W}" height="{H}" fill="#ffffff"/>']
    # core
    svg.append(f'<rect x="{cx0}" y="{cy0}" width="{cw}" height="{ch}" rx="10" fill="url(#core)" filter="url(#sh)"/>')
    svg.append(f'<text x="{cx0+cw/2}" y="{cy0+28}" text-anchor="middle" fill="#fff" font-weight="bold" font-size="15">{core.get("title","")}</text>')
    for i, ln in enumerate(core.get("lines", [])):
        svg.append(f'<text x="{cx0+cw/2}" y="{cy0+46+i*16}" text-anchor="middle" fill="#cdd8e6" font-size="9.5">{ln}</text>')

    cw_card, ch_card = 160, 46
    cxc = cx0 + cw/2
    # left column
    def col_positions(n, x):
        gap = 18
        total = n*ch_card + (n-1)*gap
        y0 = (H-total)/2
        return [(x, y0+i*(ch_card+gap)) for i in range(n)]
    for (x, y), b in zip(col_positions(len(left), 40), left):
        svg.append(card(x, y, cw_card, ch_card, b.get("title",""), b.get("sub","")))
        svg.append(arrow(x+cw_card, y+ch_card/2, cx0, cy0+ch/2, b.get("flow")=="power"))
    for (x, y), b in zip(col_positions(len(right), W-40-cw_card), right):
        svg.append(card(x, y, cw_card, ch_card, b.get("title",""), b.get("sub","")))
        svg.append(arrow(x, y+ch_card/2, cx0+cw, cy0+ch/2, b.get("flow")=="power"))
    # top / bottom (centered)
    for i, b in enumerate(top):
        x = cxc - cw_card/2 + (i-(len(top)-1)/2)*(cw_card+20)
        y = 30
        svg.append(card(x, y, cw_card, ch_card, b.get("title",""), b.get("sub","")))
        svg.append(arrow(x+cw_card/2, cy0, x+cw_card/2, y+ch_card, b.get("flow")=="power"))
        # actually arrow from block down to core top - fix direction
    for i, b in enumerate(bottom):
        x = cxc - cw_card/2 + (i-(len(bottom)-1)/2)*(cw_card+20)
        y = H-30-ch_card
        svg.append(card(x, y, cw_card, ch_card, b.get("title",""), b.get("sub","")))
        svg.append(arrow(x+cw_card/2, y, x+cw_card/2, cy0+ch, b.get("flow")=="power"))
    svg.append('</svg>')

    svgpath = os.path.join(outdir, "_block.svg")
    with open(svgpath, "w") as f:
        f.write("\n".join(svg))
    run(["soffice", "--headless", "--convert-to", "png", "--outdir", outdir, svgpath])
    return os.path.join(outdir, "_block.png")

# ---------------------------------------------------------------- main render
def generate(config_path):
    outdir = os.path.dirname(os.path.abspath(config_path)) or "."
    with open(config_path, encoding="utf-8") as f:
        cfg = json.load(f)

    product = cfg.get("product", "Board")
    OUT = os.path.join(outdir, f"{product}_Datasheet.pdf")
    assets = cfg.get("assets", {})
    logo_src = os.path.join(outdir, assets.get("logo", "")) if assets.get("logo") else None
    logo = prep_logo(logo_src, outdir) if logo_src and os.path.exists(logo_src) else None
    block_png = build_block_diagram(cfg, outdir)
    board_view = os.path.join(outdir, assets["board_view"]) if assets.get("board_view") else None

    # palette
    INK = colors.HexColor("#14171C"); GRAPH = colors.HexColor("#2B3440")
    ACC = colors.HexColor("#26456E"); ACC2 = colors.HexColor("#3E6CA6")
    MUT = colors.HexColor("#5B6573"); LINE = colors.HexColor("#D4DAE1")
    ZEB = colors.HexColor("#F4F6F8"); HEADBG = colors.HexColor("#1B2733")
    LIGHT = colors.HexColor("#EAF0F6")
    PAGE_W, PAGE_H = A4
    LM = RM = 16*mm; TM = 14*mm; BM = 15*mm
    CW = PAGE_W-LM-RM
    F = "Helvetica"; FB = "Helvetica-Bold"; FI = "Helvetica-Oblique"

    body = ParagraphStyle('body', fontName=F, fontSize=9.3, leading=13.2, alignment=TA_JUSTIFY, textColor=INK, spaceAfter=5)
    note = ParagraphStyle('note', fontName=FI, fontSize=7.6, leading=10, textColor=MUT, spaceBefore=2, spaceAfter=4)
    cell = ParagraphStyle('cell', fontName=F, fontSize=8.5, leading=11, textColor=INK)
    hcell = ParagraphStyle('hcell', fontName=FB, fontSize=8.6, leading=11, textColor=colors.white)
    feat = ParagraphStyle('feat', fontName=F, fontSize=9, leading=12.5, textColor=INK)
    subh = ParagraphStyle('subh', fontName=FB, fontSize=10, leading=13, textColor=ACC, spaceBefore=7, spaceAfter=1)
    stat_num = ParagraphStyle('sn', fontName=FB, fontSize=12.5, leading=14, textColor=colors.white, alignment=TA_CENTER)
    stat_lbl = ParagraphStyle('sl', fontName=F, fontSize=7.2, leading=8.6, textColor=colors.HexColor("#C7D2DF"), alignment=TA_CENTER)
    title_sub = ParagraphStyle('ts', fontName=F, fontSize=10, leading=13, textColor=MUT)
    meta = ParagraphStyle('meta', fontName=F, fontSize=8.3, leading=11.5, textColor=GRAPH, alignment=TA_RIGHT)
    metab = ParagraphStyle('metab', fontName=FB, fontSize=8.3, leading=11.5, textColor=INK, alignment=TA_RIGHT)
    pill = ParagraphStyle('pill', fontName=FB, fontSize=8.4, leading=10, textColor=ACC, alignment=TA_CENTER)

    counter = {"n": 0}
    def secnum():
        counter["n"] += 1
        return f"{counter['n']}."

    class SectionBar(Flowable):
        def __init__(self, num, title, w=CW, h=20):
            super().__init__(); self.num=num; self.title=title; self.w=w; self.h=h
        def wrap(self, aw, ah): return (self.w, self.h)
        def draw(self):
            c=self.canv
            c.setFillColor(INK); c.roundRect(0,0,self.w,self.h,2,fill=1,stroke=0)
            c.setFillColor(ACC2); c.rect(0,0,4.5,self.h,fill=1,stroke=0)
            c.setFillColor(colors.HexColor("#7FA8D6")); c.setFont(FB,11)
            c.drawString(12,self.h/2-4,self.num)
            c.setFillColor(colors.white); c.setFont(FB,11)
            c.drawString(12+c.stringWidth(self.num,FB,11)+6, self.h/2-4, self.title)
    def section(title): return SectionBar(secnum(), title)

    class HRule(Flowable):
        def __init__(self, w=CW, color=LINE, th=0.8, pad=2):
            super().__init__(); self.w=w; self.color=color; self.th=th; self.pad=pad
        def wrap(self, aw, ah): return (self.w, self.pad*2)
        def draw(self):
            self.canv.setStrokeColor(self.color); self.canv.setLineWidth(self.th)
            self.canv.line(0,self.pad,self.w,self.pad)

    def img_flow(path, target_w):
        iw, ih = PILImage.open(path).size
        return Image(path, width=target_w, height=target_w*ih/iw)

    def data_table(headers, rows, colw):
        data=[[Paragraph(md(h), hcell) for h in headers]]
        for r in rows:
            data.append([x if isinstance(x, Paragraph) else Paragraph(md(x), cell) for x in r])
        t=Table(data, colWidths=colw, repeatRows=1)
        sty=[('BACKGROUND',(0,0),(-1,0),HEADBG),('LINEBELOW',(0,0),(-1,0),0.8,HEADBG),
             ('GRID',(0,1),(-1,-1),0.5,LINE),('LINEABOVE',(0,1),(-1,1),0.5,LINE),
             ('VALIGN',(0,0),(-1,-1),'MIDDLE'),
             ('TOPPADDING',(0,0),(-1,-1),4),('BOTTOMPADDING',(0,0),(-1,-1),4),
             ('LEFTPADDING',(0,0),(-1,-1),7),('RIGHTPADDING',(0,0),(-1,-1),7)]
        for i in range(1,len(data)):
            if i%2==0: sty.append(('BACKGROUND',(0,i),(-1,i),ZEB))
        t.setStyle(TableStyle(sty)); return t

    def header_footer(canvas, doc, cover=False):
        canvas.saveState()
        canvas.setStrokeColor(LINE); canvas.setLineWidth(0.8)
        canvas.line(LM,BM-4, PAGE_W-RM, BM-4)
        canvas.setFont(F,7.5); canvas.setFillColor(MUT)
        canvas.drawString(LM,BM-12, f"{product}  -  {cfg.get('subtitle_short', cfg.get('family',''))}  -  Rev. {cfg.get('rev','')}")
        canvas.drawRightString(PAGE_W-RM,BM-12, f"{cfg.get('company','Industrias William')}   |   Pagina {doc.page}")
        if not cover:
            canvas.setFont(FB,8); canvas.setFillColor(GRAPH); canvas.drawString(LM,PAGE_H-TM+4,product)
            canvas.setFont(F,8); canvas.setFillColor(MUT)
            canvas.drawRightString(PAGE_W-RM,PAGE_H-TM+4, cfg.get('header_right','Datasheet'))
            canvas.setStrokeColor(LINE); canvas.line(LM,PAGE_H-TM, PAGE_W-RM, PAGE_H-TM)
        canvas.restoreState()

    fc = Frame(LM, BM, CW, PAGE_H-BM-TM+6, id='cov', leftPadding=0, rightPadding=0, topPadding=0, bottomPadding=0)
    fb = Frame(LM, BM, CW, PAGE_H-BM-(TM+6), id='bod', leftPadding=0, rightPadding=0, topPadding=0, bottomPadding=0)
    doc = BaseDocTemplate(OUT, pagesize=A4, leftMargin=LM, rightMargin=RM, topMargin=TM, bottomMargin=BM)
    doc.addPageTemplates([
        PageTemplate(id='Cover', frames=[fc], onPage=lambda c,d: header_footer(c,d,True)),
        PageTemplate(id='Body', frames=[fb], onPage=lambda c,d: header_footer(c,d,False)),
    ])

    S = []
    # cover
    if logo:
        lg = img_flow(logo, CW*0.46); lg.hAlign='CENTER'
        S += [Spacer(1,4), lg, Spacer(1,10)]
    left_cell = [Paragraph(f"<font size=22><b>{product}</b></font>", ParagraphStyle('t', fontName=FB, fontSize=22, leading=24, textColor=INK)),
                 Spacer(1,3), Paragraph(md(cfg.get("subtitle","")), title_sub)]
    right_cell = [Paragraph(f"Datasheet&nbsp;&nbsp;|&nbsp;&nbsp;Rev. {cfg.get('rev','')}", metab),
                  Paragraph(cfg.get("doc_date",""), meta),
                  Paragraph(cfg.get("hw_date",""), meta),
                  Paragraph(cfg.get("family",""), meta)]
    tr = Table([[left_cell, right_cell]], colWidths=[CW*0.58, CW*0.42])
    tr.setStyle(TableStyle([('VALIGN',(0,0),(-1,-1),'BOTTOM'),('LEFTPADDING',(0,0),(-1,-1),0),('RIGHTPADDING',(0,0),(-1,-1),0)]))
    S += [tr, Spacer(1,3), HRule(CW,INK,2,2), Spacer(1,8)]

    # ribbon
    ribbon = cfg.get("ribbon", [])
    if ribbon:
        def stat(num, lbl):
            inner=Table([[Paragraph(num,stat_num)],[Paragraph(lbl,stat_lbl)]], colWidths=[(CW-3*6)/len(ribbon)])
            inner.setStyle(TableStyle([('TOPPADDING',(0,0),(-1,-1),5),('BOTTOMPADDING',(0,0),(-1,-1),0),
                ('BOTTOMPADDING',(0,1),(-1,1),7),('LEFTPADDING',(0,0),(-1,-1),4),('RIGHTPADDING',(0,0),(-1,-1),4),
                ('BACKGROUND',(0,0),(-1,-1),ACC),('ROUNDEDCORNERS',[4,4,4,4]),('VALIGN',(0,0),(-1,-1),'MIDDLE')]))
            return inner
        rib = Table([[stat(a,b) for a,b in ribbon]], colWidths=[CW/len(ribbon)]*len(ribbon))
        rib.setStyle(TableStyle([('LEFTPADDING',(0,0),(-1,-1),3),('RIGHTPADDING',(0,0),(-1,-1),3),
            ('TOPPADDING',(0,0),(-1,-1),0),('BOTTOMPADDING',(0,0),(-1,-1),0)]))
        S += [rib, Spacer(1,12)]
    S.append(NextPageTemplate('Body'))

    # overview
    if cfg.get("overview"):
        S.append(section(cfg.get("overview_title","Visao Geral"))); S.append(Spacer(1,5))
        for p in cfg["overview"]:
            S.append(Paragraph(md(p), body))
        S.append(Spacer(1,4))

    # features
    if cfg.get("features"):
        S.append(section(cfg.get("features_title","Caracteristicas Principais"))); S.append(Spacer(1,5))
        fpairs = cfg["features"]
        rows=[]
        for i in range(0,len(fpairs),2):
            r=[]
            for j in (i,i+1):
                if j<len(fpairs):
                    lab,val=fpairs[j]
                    r.append(Paragraph(f"<font color='#26456E'><b>{lab}</b></font> {md(val)}", feat))
                else:
                    r.append(Paragraph("", feat))
            rows.append(r)
        ft=Table(rows, colWidths=[CW/2,CW/2])
        ft.setStyle(TableStyle([('VALIGN',(0,0),(-1,-1),'TOP'),
            ('LEFTPADDING',(0,0),(0,-1),2),('LEFTPADDING',(1,0),(1,-1),10),
            ('RIGHTPADDING',(0,0),(-1,-1),8),('TOPPADDING',(0,0),(-1,-1),2.5),('BOTTOMPADDING',(0,0),(-1,-1),2.5),
            ('LINEBELOW',(0,0),(-1,-2),0.4,colors.HexColor("#ECEFF3"))]))
        S += [ft, Spacer(1,6)]

    # block diagram
    if block_png and os.path.exists(block_png):
        S.append(section(cfg.get("block_title","Diagrama de Blocos"))); S.append(Spacer(1,5))
        S.append(img_flow(block_png, CW))
        if cfg.get("block_note"): S.append(Paragraph(md(cfg["block_note"]), note))

    # board view
    if board_view and os.path.exists(board_view):
        S.append(PageBreak())
        S.append(section(cfg.get("board_title","Vista da Placa e Identificacao de Componentes"))); S.append(Spacer(1,5))
        if cfg.get("board_intro"): S.append(Paragraph(md(cfg["board_intro"]), body))
        bv = img_flow(board_view, CW*0.74); bv.hAlign='CENTER'; S.append(bv)
        if cfg.get("board_caption"): S.append(Paragraph(md(cfg["board_caption"]), note))

    def add_table_section(key, title_default, widths_fracs, center_cols=()):
        blk = cfg.get(key)
        if not blk: return
        S.append(Spacer(1,8)); S.append(section(blk.get("title", title_default))); S.append(Spacer(1,5))
        if blk.get("intro"): S.append(Paragraph(md(blk["intro"]), body))
        widths=[CW*f for f in widths_fracs]; widths[-1]=CW-sum(widths[:-1])
        rows=[]
        for r in blk["rows"]:
            row=[]
            for ci,val in enumerate(r):
                if ci in center_cols:
                    row.append(Paragraph(f"<para alignment='center'>{md(val)}</para>", cell))
                else:
                    row.append(val)
            rows.append(row)
        S.append(data_table(blk["headers"], rows, widths))
        if blk.get("note"): S.append(Paragraph(md(blk["note"]), note))

    # electrical
    add_table_section("electrical", "Especificacoes Eletricas", [0.34,0.10,0.10,0.10,0.36], center_cols=(1,2,3))
    # power
    if cfg.get("power"):
        p=cfg["power"]; S.append(Spacer(1,6)); S.append(section(p.get("title","Gestao de Energia"))); S.append(Spacer(1,5))
        if p.get("intro"): S.append(Paragraph(md(p["intro"]), body))
        S.append(data_table(p["headers"], p["rows"], [CW*0.30, CW*0.70]))

    # peripherals
    if cfg.get("peripherals"):
        S.append(Spacer(1,6)); S.append(section(cfg.get("peripherals_title","Perifericos Integrados")))
        for per in cfg["peripherals"]:
            S.append(Paragraph(md(per["title"]), subh))
            S.append(Paragraph(md(per["text"]), body))

    # pinout
    if cfg.get("pinout"):
        S.append(PageBreak()); S.append(section(cfg.get("pinout",{}).get("title","Mapa de Pinos"))); S.append(Spacer(1,5))
        po=cfg["pinout"]
        if po.get("intro"): S.append(Paragraph(md(po["intro"]), body))
        ncols=len(po["headers"])
        fracs=po.get("col_fracs", [1.0/ncols]*ncols)
        widths=[CW*f for f in fracs]; widths[-1]=CW-sum(widths[:-1])
        center=set(po.get("center_cols", []))
        rows=[]
        for r in po["rows"]:
            row=[]
            for ci,val in enumerate(r):
                if ci in center: row.append(Paragraph(f"<para alignment='center'>{md(val)}</para>", cell))
                else: row.append(val)
            rows.append(row)
        S.append(data_table(po["headers"], rows, widths))
        if po.get("note"): S.append(Paragraph(md(po["note"]), note))

    # buttons
    add_table_section("buttons", "Botoes e Controles", [0.22,0.24,0.54])

    # applications
    if cfg.get("applications"):
        S.append(Spacer(1,6)); S.append(section(cfg.get("applications_title","Aplicacoes"))); S.append(Spacer(1,6))
        apps=cfg["applications"]; cells=[Paragraph(md(a.upper()),pill) for a in apps]
        while len(cells)%3: cells.append(Paragraph("",pill))
        grid=[cells[i:i+3] for i in range(0,len(cells),3)]
        at=Table(grid, colWidths=[CW/3]*3)
        at.setStyle(TableStyle([('BACKGROUND',(0,0),(-1,-1),LIGHT),('GRID',(0,0),(-1,-1),3,colors.white),
            ('VALIGN',(0,0),(-1,-1),'MIDDLE'),('TOPPADDING',(0,0),(-1,-1),7),('BOTTOMPADDING',(0,0),(-1,-1),7),
            ('LEFTPADDING',(0,0),(-1,-1),6),('RIGHTPADDING',(0,0),(-1,-1),6)]))
        S.append(at)
        if cfg.get("applications_note"): S += [Spacer(1,6), Paragraph(md(cfg["applications_note"]), body)]

    # mechanical
    add_table_section("mechanical", "Informacoes Mecanicas e Ambientais", [0.34,0.66])
    # versions
    add_table_section("versions", "Identificacao das Versoes", [0.22,0.30,0.48])

    if cfg.get("footer_note"):
        S += [Spacer(1,8), HRule(CW,LINE,0.8,2), Paragraph(md(cfg["footer_note"]), note)]

    doc.build(S)
    print("OK ->", OUT)

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("uso: python3 generate_datasheet.py config.json"); sys.exit(1)
    generate(sys.argv[1])
