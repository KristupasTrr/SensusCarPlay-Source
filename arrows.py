#!/usr/bin/env python3
"""The arrows for the directions under the map (src/under.h), drawn here and written down as PNGs in src/arrows.h.
usage: python3 arrows.py [picture of all of them]     It needs rsvg-convert."""
import subprocess, sys
from pathlib import Path
here = Path(__file__).resolve().parent
LINE = 'fill="none" stroke="#fff" stroke-width="7" stroke-linecap="round" stroke-linejoin="round"'
def head(x, y, turn): return f'<path transform="translate({x} {y}) rotate({turn})" d="M-11 11L0 0L11 11" {LINE}/>'
def line(d): return f'<path d="{d}" {LINE}/>'
def mirror(s): return f'<g transform="translate(52 0) scale(-1 1)">{s}</g>'
right = line('M14 46V28Q14 20 22 20H42')+head(43, 20, 90)
slight = line('M18 46V32Q18 27 22 23L36 9')+head(37, 8, 45)
sharp = line('M14 46V12L37 35')+head(38, 36, 135)
back = line('M40 46V20Q40 7 27.500 7Q15 7 15 20V37')+head(15, 38, 180)
ring = '<circle cx="26" cy="22" r="14" fill="none" stroke="#fff" stroke-width="6"/>'+line('M26 38V47')
def exit_(n): return ring+(f'<text x="26" y="29" text-anchor="middle" font-family="Helvetica,Arial,sans-serif" font-weight="700" font-size="20" fill="#fff">{n}</text>' if n else '')
goal = line('M14 47V7')+'<path d="M14 7H42L34 17L42 27H14Z" fill="#fff"/>'
# In the order of guide.h
ALL = [line('M26 46V8')+head(26, 7, 0), mirror(right), right, mirror(slight), slight, mirror(sharp), sharp, back, goal]+[exit_(n) for n in range(10)]
def svg(s): return f'<svg xmlns="http://www.w3.org/2000/svg" width="72" height="72"><g transform="translate(16 10)">{s}</g></svg>'
def main():
    out = ['#pragma once', '// The arrows for the directions under the map, 72 x 72, PNGs. Made by arrows.py.']
    names = []
    for i, s in enumerate(ALL):
        png = subprocess.run(['rsvg-convert', '-f', 'png'], input=svg(s).encode(), stdout=subprocess.PIPE, check=True).stdout
        names.append((i, len(png))); values = list(map(str, png))
        out.append(f'static const unsigned char Arrow{i}[]={{'); out += [','.join(values[k:k+40])+',' for k in range(0, len(values), 40)]; out.append('};')
    out.append('static const struct { const unsigned char *at; unsigned size; } Arrows[]={'+','.join(f'{{Arrow{i},sizeof Arrow{i}}}' for i, _ in names)+'};')
    (here/'src/arrows.h').write_text('\n'.join(out)+'\n')
    if len(sys.argv) > 1:
        all_ = ''.join(f'<g transform="translate({16+i%10*72} {10+i//10*72})">{s}</g>' for i, s in enumerate(ALL))
        sheet = f'<svg xmlns="http://www.w3.org/2000/svg" width="720" height="144"><rect width="720" height="144" fill="#121b45"/>{all_}</svg>'
        subprocess.run(['rsvg-convert', '-o', sys.argv[1]], input=sheet.encode(), check=True)
    print(len(names), 'arrows,', sum(n for _, n in names), 'bytes')
main()
