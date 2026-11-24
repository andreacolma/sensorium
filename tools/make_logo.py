#!/usr/bin/env python3
"""Genera il logo di Sensorium (emblema a tre onde + scritta Allura convertita in tracciati).
Uso: make_logo.py Allura-Regular.ttf > logo_template.svg
Il risultato contiene i segnaposto {RING} {W1} {W2} {TEXT} per i colori del tema.
La scritta e' un tracciato: il logo non dipende da font installati.
Allura: SIL Open Font License 1.1 - The Allura Project Authors."""
import sys, re
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen

font = TTFont(sys.argv[1])
gs, cmap, hmtx = font.getGlyphSet(), font.getBestCmap(), font['hmtx']
upm = font['head'].unitsPerEm
SIZE = 62.0                      # corpo della scritta, in unita' del viewBox
s = SIZE / upm
x, parts = 0.0, []
BASE = 66                        # linea di base
X0 = 96                          # la scritta inizia dopo l'emblema
for ch in "Sensorium":
    g = cmap[ord(ch)]
    pen = SVGPathPen(gs)
    gs[g].draw(TransformPen(pen, (s, 0, 0, -s, X0 + x * s, BASE)))
    parts.append(pen.getCommands())
    x += hmtx[g][0]
d = " ".join(parts)
d = re.sub(r"-?\d+\.\d+", lambda m: str(round(float(m.group()), 1)).rstrip('0').rstrip('.'), d)
width = int(X0 + x * s + 10)
SINE = "M0,20C10,4 20,4 30,20S50,36 60,20S80,4 90,20S110,36 120,20"
svg = f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width} 88" role="img" aria-label="Sensorium"><defs><linearGradient id="w" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="{{W1}}"/><stop offset="1" stop-color="{{W2}}"/></linearGradient><clipPath id="c"><circle cx="44" cy="44" r="33"/></clipPath></defs><circle cx="44" cy="44" r="35" fill="none" stroke="{{RING}}" stroke-width="2"/><g clip-path="url(#c)"><g fill="none" stroke="url(#w)" stroke-width="2.6" stroke-linecap="round" transform="translate(6,6)"><path transform="translate(-22,6)" d="{SINE}"/><path transform="translate(-7,18)" d="{SINE}"/><path transform="translate(-37,30)" d="{SINE}"/></g></g><path fill="{{TEXT}}" d="{d}"/></svg>'''
print(svg)
