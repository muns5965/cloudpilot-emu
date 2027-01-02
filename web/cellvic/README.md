# CellVic in the browser

`sh web/cellvic/build.sh` (needs Emscripten) writes `cellvic.html`, a single file
with the emulator inside. Open it, choose the PDXK 1.5I ROM, or a zip holding it
(kept only in that browser), and then an application (.cvx). No ROM or application is part of this
repository.

Not done: saving the device's state (a reload starts anew), the rest of the silkscreen
(only home, menu, find and number have buttons; the built-in schedule and address
programs can stay white in this emulator), hardware keys,
sound. One application per boot.

`node web/cellvic/test.js ROM.bin [app.cvx] [outdir]` runs the same build
without a browser.
