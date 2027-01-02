#!/bin/sh
# Builds web/cellvic/cellvic.html, one file holding the whole emulator (no ROM).
set -e
here=$(cd "$(dirname "$0")" && pwd)
src=$here/../../src
make -C "$src/common" -j8 CELLVIC=1 emscripten
make -C "$src/cloudpilot" -j8 CELLVIC=1 emscripten
python3 - "$here/index.html" "$src/cloudpilot/cellvic_web.js" "$here/cellvic.html" <<'P'
import sys
page, js, out = sys.argv[1:]
code = open(js).read().replace('</script', '<\\/script')
tag = '<script src="../../src/cloudpilot/cellvic_web.js"></script>'
text = open(page).read()
assert tag in text
open(out, 'w').write(text.replace(tag, '<script>' + code + '</script>'))
P
