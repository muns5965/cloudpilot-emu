# CellVic in the browser

`sh web/cellvic/build.sh` (needs Emscripten) writes `cellvic.html`, a single file
with the emulator inside. Open it, choose the PDXK 1.5I ROM, or a zip holding it
(kept only in that browser), and then an application (.cvx). No ROM or application is part of this
repository.

Not done: saving the device's state (a reload starts anew), the rest of the silkscreen
(only home, menu, find and number have buttons; the built-in schedule and address
programs can stay white in this emulator), hardware keys,
sound. One application per boot.

Touch: a short tap is sent as a 5 ms pulse (longer ones make the ROM repaint popups
over and over); moving or holding for 350 ms is sent as a pen kept down.

`node web/cellvic/test.js ROM.bin [app.cvx] [outdir]` runs the same build
without a browser.

The large Hangul font and the symbol fonts of the device are in its second
flash, which is not in the ROM image. Optionally, choose the earlier firmware
CVOS 1.1.4 as the font file (kept only in that browser; not part of this
repository): the emulator takes those fonts from it. It is another version, so
they may differ from those of the 1.5I device, and its small symbol fonts have
only the first four rows. Without the file, the large Hangul is made from the
ROM's 8x10 font and the other fonts are missing.

`FONT=firmware.bin node web/cellvic/test.js ...` tests with it.
