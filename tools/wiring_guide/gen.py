# Draws the stage wiring as one SVG per build step: earlier steps grey, this step in colour.
W, H = 1600, 1360
BX0, BX1 = 40, 360          # board
PX = 360                    # pin stub x
RP, RN = 480, 540           # + and - rails
MX0, MX1 = 920, 1560        # module boxes
RX = 780                    # resistor centre

C = dict(red="#d8323c", black="#222", orange="#ee7a12", green="#43a047", blue="#2b8be6",
         dred="#b71c1c", dgreen="#1b6e2a", purple="#6a3fb5", teal="#11897a", grey="#c8c8c8", greyt="#9a9a9a")

# Each part: step, title, colour, box y0,y1, rows: (y, label, kind, src, colour, resistor)
#  kind: 'pin' (from board pin src) | 'pos' (from + rail) | 'neg' (from - rail) | 'none'
PARTS = [
  dict(step=2, name="Servo (Santa's arm)", note="points at NICE (~155) or NAUGHTY (~25)", col=C["orange"], y0=255, y1=395,
       rows=[(290,"orange (signal)","pin","D9",C["orange"],False),(325,"red (+)","pos",None,C["red"],False),(360,"brown (-)","neg",None,C["black"],False)]),
  dict(step=3, name="RGB LED module", note="flashes while scanning, then green or red", col="#c62828", y0=425, y1=615,
       rows=[(455,"R","pin","D3",C["red"],True),(500,"G","pin","D5",C["green"],True),(545,"B","pin","D6",C["blue"],True),(590,"-","neg",None,C["black"],False)]),
  dict(step=4, name="Two-colour LED (red/green)", note="flashes opposite, twinkles when idle", col="#2e7d32", y0=645, y1=790,
       rows=[(675,"R","pin","D10",C["dred"],True),(720,"G","pin","D11",C["dgreen"],True),(765,"-","neg",None,C["black"],False)]),
  dict(step=5, name="7-colour flash LED", note="on the + rail, NOT a pin; no code", col="#6a1b9a", y0=820, y1=920,
       rows=[(850,"S","pos",None,C["red"],False),(890,"-","neg",None,C["black"],False)]),
  dict(step=6, name="Big sound sensor", note="hears the room cheer (EVENT loud)", col="#283593", y0=950, y1=1100,
       rows=[(980,"A0","pin","A1",C["purple"],False),(1015,"+","pos",None,C["red"],False),(1050,"G","neg",None,C["black"],False),(1085,"D0 (not used)","none",None,None,False)]),
  dict(step=7, name="Button (optional)", note="press: Claude says something", col="#00695c", y0=1130, y1=1260,
       rows=[(1160,"S","pin","D2",C["teal"],False),(1195,"+","pos",None,C["red"],False),(1230,"-","neg",None,C["black"],False)]),
]
POWER_STEP = 1

def esc(s): return s.replace("&","&amp;").replace("<","&lt;").replace(">","&gt;")

def svg(step, title, subtitle):
    o = []
    a = o.append
    a(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" font-family="Inter, Arial, sans-serif">')
    a(f'<rect width="{W}" height="{H}" fill="#fbf8f2"/><rect width="{W}" height="12" fill="#c8102e"/>')
    a(f'<text x="{W/2}" y="62" font-size="38" font-weight="700" fill="#1b5e20" text-anchor="middle">{esc(title)}</text>')
    a(f'<text x="{W/2}" y="98" font-size="21" fill="#555" text-anchor="middle">{esc(subtitle)}</text>')
    # board
    a(f'<rect x="{BX0}" y="125" width="{BX1-BX0}" height="1150" rx="26" fill="#00838f" stroke="#006064" stroke-width="4"/>')
    a(f'<text x="{BX0+28}" y="172" font-size="28" font-weight="700" fill="#fff">Arduino</text><text x="{BX0+28}" y="206" font-size="28" font-weight="700" fill="#fff">UNO R4 WiFi</text>')
    a(f'<text x="{BX0+28}" y="250" font-size="16" fill="#e0f7fa">Find each pin by the label</text><text x="{BX0+28}" y="272" font-size="16" fill="#e0f7fa">printed on the board.</text>')
    # LED grid
    for r in range(8):
        for c in range(12):
            a(f'<circle cx="{BX0+30+c*14}" cy="{1120+r*14}" r="4.5" fill="#004d55"/>')
    a(f'<text x="{BX0+30}" y="1103" font-size="15" fill="#e0f7fa">built-in LED grid</text>')
    a(f'<text x="{(BX0+BX1)/2}" y="1265" font-size="15" fill="#e0f7fa" text-anchor="middle">USB-C to the laptop (plug in LAST)</text>')
    # rails
    a(f'<rect x="{RP-30}" y="125" width="{RN-RP+60}" height="1150" rx="10" fill="#eeeeee" stroke="#ccc"/>')
    pc = C["red"] if step >= POWER_STEP else C["grey"]; nc = C["black"] if step >= POWER_STEP else C["grey"]
    a(f'<line x1="{RP}" y1="140" x2="{RP}" y2="1260" stroke="{pc}" stroke-width="8" stroke-linecap="round" opacity="{1 if step>=POWER_STEP else .7}"/>')
    a(f'<line x1="{RN}" y1="140" x2="{RN}" y2="1260" stroke="{nc}" stroke-width="8" stroke-linecap="round" opacity="{1 if step>=POWER_STEP else .7}"/>')
    a(f'<text x="{RP}" y="1305" font-size="34" font-weight="700" fill="{C["red"]}" text-anchor="middle">+</text>')
    a(f'<text x="{RN}" y="1303" font-size="34" font-weight="700" fill="#222" text-anchor="middle">-</text>')
    a(f'<text x="{(RP+RN)/2}" y="1328" font-size="17" fill="#666" text-anchor="middle">breadboard rails</text>')

    def pinlabel(y, txt, used):
        fill = "#004d55"
        a(f'<rect x="{PX-92}" y="{y-20}" width="80" height="40" rx="6" fill="{fill}"/>')
        a(f'<text x="{PX-52}" y="{y+8}" font-size="22" font-weight="700" fill="#fff" text-anchor="middle">{txt}</text>')
        a(f'<rect x="{PX-10}" y="{y-8}" width="20" height="16" fill="#ddd" stroke="#999"/>')

    def wire(x1, y, x2, col, state, width=6):
        if state == "todo": return
        c = col if state in ("now", "full") else C["grey"]
        if state == "now":
            a(f'<line x1="{x1}" y1="{y}" x2="{x2}" y2="{y}" stroke="#ffeb3b" stroke-width="{width+12}" stroke-linecap="round" opacity=".55"/>')
        a(f'<line x1="{x1}" y1="{y}" x2="{x2}" y2="{y}" stroke="{c}" stroke-width="{width}" stroke-linecap="round"/>')

    def dot(x, y, col, state):
        if state == "todo": return
        a(f'<circle cx="{x}" cy="{y}" r="11" fill="{col if state in ("now","full") else C["grey"]}" stroke="#fff" stroke-width="3"/>')

    def resistor(y, state):
        if state == "todo": return
        on = state in ("now", "full")
        f = "#f0d9a8" if on else "#e6e6e6"; s = "#8d6e3f" if on else "#bbb"
        a(f'<rect x="{RX-50}" y="{y-17}" width="100" height="34" rx="16" fill="{f}" stroke="{s}" stroke-width="3"/>')
        bands = ["#6d3b1f", "#111", "#d32f2f"] if on else ["#bbb"]*3
        for i, b in enumerate(bands):
            a(f'<rect x="{RX-28+i*18}" y="{y-17}" width="9" height="34" fill="{b}"/>')
        a(f'<text x="{RX+70}" y="{y-22}" font-size="18" font-weight="700" fill="{"#8d6e3f" if on else "#bbb"}">1k</text>')

    # power wires
    pst = "now" if step == POWER_STEP else ("done" if step > POWER_STEP else "todo")
    if step == 8: pst = "full"
    pinlabel(170, "5V", True); pinlabel(215, "GND", True)
    wire(PX, 170, RP, C["red"], pst); dot(RP, 170, C["red"], pst)
    wire(PX, 215, RN, C["black"], pst); dot(RN, 215, C["black"], pst)

    for p in PARTS:
        st = "now" if p["step"] == step else ("done" if p["step"] < step else "todo")
        if step == 8: st = "full"
        # module box
        if st == "todo":
            bc, tc, op, fill = "#d0d0d0", "#b0b0b0", .55, "#fbf8f2"
        elif st == "done":
            bc, tc, op, fill = "#bdbdbd", "#9e9e9e", 1, "#f4f4f4"
        else:
            bc, tc, op, fill = p["col"], p["col"], 1, "#ffffff"
        if st == "full": st_box = "now"
        a(f'<g opacity="{op}">')
        a(f'<rect x="{MX0}" y="{p["y0"]}" width="{MX1-MX0}" height="{p["y1"]-p["y0"]}" rx="18" fill="{fill}" stroke="{bc}" stroke-width="{5 if st in ("now","full") else 3}" {"stroke-dasharray=\"10 8\"" if st=="todo" else ""}/>')
        a(f'<text x="{MX0+215}" y="{p["y0"]+42}" font-size="28" font-weight="700" fill="{tc}">{esc(p["name"])}</text>')
        a(f'<text x="{MX0+215}" y="{p["y0"]+76}" font-size="19" fill="{"#555" if st in ("now","full") else tc}">{esc(p["note"])}</text>')
        if st == "todo" and p["y1"] - p["y0"] >= 120:
            a(f'<text x="{MX0+215}" y="{p["y0"]+108}" font-size="18" font-style="italic" fill="#b0b0b0">later: step {p["step"]}</text>')
        if st == "now":
            a(f'<rect x="{MX1-120}" y="{p["y0"]-18}" width="104" height="36" rx="18" fill="#c8102e"/><text x="{MX1-68}" y="{p["y0"]+7}" font-size="20" font-weight="800" fill="#fff" text-anchor="middle">NEW</text>')
        for (y, lab, kind, src, col, res) in p["rows"]:
            a(f'<rect x="{MX0-10}" y="{y-9}" width="20" height="18" fill="#ddd" stroke="#999"/>')
            a(f'<text x="{MX0+22}" y="{y+8}" font-size="21" font-weight="600" fill="{"#222" if st in ("now","full") else tc}">{esc(lab)}</text>')
        a('</g>')
        for (y, lab, kind, src, col, res) in p["rows"]:
            if kind == "pin":
                pinlabel(y, src, st != "todo")
                wire(PX, y, MX0, col, st)
                if res: resistor(y, st)
            elif kind == "pos":
                wire(RP, y, MX0, col, st); dot(RP, y, C["red"], st)
            elif kind == "neg":
                wire(RN, y, MX0, col, st); dot(RN, y, C["black"], st)
    # legend
    a(f'<text x="40" y="1352" font-size="17" fill="#444">Coloured + glowing = connect now   |   grey = already done   |   dashed = later   |   dot = joined to the rail   |   1k resistor = brown-black-red</text>')
    a('</svg>')
    return "\n".join(o)

steps = [
 (0, "Before you start: what goes where", "Nothing connected yet. USB cable UNPLUGGED. Dashed boxes are the parts you'll add, in this order."),
 (1, "Step 1 of 7: power rails", "Board 5V to the + rail, board GND to the - rail. Every part takes its power from these rails."),
 (2, "Step 2 of 7: the servo (Santa's arm)", "Orange to D9, red to +, brown to -."),
 (3, "Step 3 of 7: the RGB LED", "R, G and B each go through a 1k resistor to D3, D5 and D6. - to the - rail."),
 (4, "Step 4 of 7: the two-colour LED", "R through a 1k resistor to D10, G through a 1k resistor to D11. - to the - rail."),
 (5, "Step 5 of 7: the 7-colour flash LED", "S to the + rail (not a board pin!), - to the - rail. No resistor, no code."),
 (6, "Step 6 of 7: the big sound sensor", "A0 to board A1, + to +, G to -. Leave D0 empty."),
 (7, "Step 7 of 7: the button (optional)", "S to D2, + to +, - to -."),
 (8, "Done: the full stage wiring", "Check every wire against this picture, THEN plug in the USB cable."),
]
for n, t, s in steps:
    open(f"step{n}.svg", "w").write(svg(n, t, s))
print("ok")
