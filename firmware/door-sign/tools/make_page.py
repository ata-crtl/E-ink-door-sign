"""Packs web/page.html into src/page.h. Run it after changing the page:  python3 tools/make_page.py"""
import gzip, pathlib
here = pathlib.Path(__file__).resolve().parent.parent
data = gzip.compress((here / 'web/page.html').read_bytes(), 9, mtime=0)
body = ','.join(map(str, data))
(here / 'src/page.h').write_text('// Made by tools/make_page.py from web/page.html. Do not edit.\n#pragma once\n#include <stdint.h>\n'
    f'static const uint8_t kPage[] = {{{body}}};\n')
print(len(data), 'bytes')
