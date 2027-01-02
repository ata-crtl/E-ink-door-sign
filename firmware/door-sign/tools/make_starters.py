"""Draws the signs that come with the firmware, using the phone page's own code. Needs Playwright and Chromium."""
import base64, pathlib
from playwright.sync_api import sync_playwright
here = pathlib.Path(__file__).resolve().parent.parent
SIGNS = [('Come in', 'door', ''), ('Please knock', 'bell', ''), ('Studying', 'book', 'Do not disturb'), ('Sleeping', 'moon', 'Shh...')]
def pack(b):  # the same packing that unpack() in store.cpp undoes
    o, i, n = bytearray(), 0, len(b)
    while i < n:
        r = 1
        while i + r < n and r < 129 and b[i + r] == b[i]: r += 1
        if r >= 3: o += bytes([r + 126, b[i]]); i += r; continue
        j = i
        while j < n and j - i < 128 and not (j + 2 < n and b[j] == b[j + 1] == b[j + 2]): j += 1
        o += bytes([j - i - 1]) + b[i:j]; i = j
    return bytes(o)
out = ['// Made by tools/make_starters.py. Do not edit.', '#pragma once', '#include <stddef.h>', '#include <stdint.h>',
       'struct StarterSign { const char* name; const uint8_t* data; size_t size; };']
with sync_playwright() as p:
    b = p.chromium.launch(); page = b.new_page(); page.goto((here / 'web/page.html').as_uri())
    for i, (text, icon, note) in enumerate(SIGNS):
        raw = base64.b64decode(page.evaluate('''([text,icon,note])=>{FONTS.Made='Poppins';paintStatus(work,{text,icon,note,name:'',font:'Made',swap:false});
            const b=toBits(work);let s='';for(const v of b)s+=String.fromCharCode(v);return btoa(s)}''', [text, icon, note]))
        d = pack(raw); print(text, len(d)); out.append(f'static const uint8_t kStarter{i}[] = {{' + ','.join(map(str, d)) + '};')
    b.close()
out.append('static const StarterSign kStarterSigns[] = {' + ', '.join(f'{{"{s[0]}", kStarter{i}, sizeof kStarter{i}}}' for i, s in enumerate(SIGNS)) + '};')
(here / 'src/starter_signs.h').write_text('\n'.join(out) + '\n')
