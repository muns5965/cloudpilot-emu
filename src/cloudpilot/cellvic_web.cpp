// The browser side of the CellVic emulator (web/cellvic/index.html).
#include <emscripten.h>
#include "cellvic_core.h"

static std::vector<uint8> pixels;  // RGBA of the LCD
static int width, height;

extern "C" {

EMSCRIPTEN_KEEPALIVE uint8* cvAlloc(int size) { return (uint8*)malloc(size); }

// fonts for the next boot from an earlier firmware; 0 if it is not one
EMSCRIPTEN_KEEPALIVE int cvFonts(uint8* data, int size) { return cvFont(data, size); }

// boots and leaves the first setup as cellvic.py does, up to the launcher
EMSCRIPTEN_KEEPALIVE int cvStart(uint8* rom, int size) {
  if (!cvBoot(rom, size)) return 0;
  cvRun(900);
  cvTap(46, 146);
  cvRun(500);
  return 1;
}

EMSCRIPTEN_KEEPALIVE int cvApp(uint8* data, int size) {
  return cvInstall(std::vector<unsigned char>(data, data + size), true);
}

// 0 up, 1 down, 2 the pen moved while down (no interrupt of its own)
EMSCRIPTEN_KEEPALIVE void cvTouch(int state, int x, int y) {
  if (state != 2) return cvPen(state, x, y);
  bool changed = cvProbePenChanged;
  cvPen(true, x, y);
  cvProbePenChanged = changed;
}

// runs for the given time of the emulated device
EMSCRIPTEN_KEEPALIVE void cvFrame(int milliseconds) {
  uint32 left = (uint64_t)gSession->GetClocksPerSecond() * milliseconds / 1000;
  while (left) {
    uint32 done = gSession->RunEmulation(left < 10000 ? left : 10000);
    if (!done) break;
    left = done < left ? left - done : 0;
  }
}

// reads the LCD controller's frame; 0 while there is none
EMSCRIPTEN_KEEPALIVE uint8* cvScreen() {
  uint32 a = EmMemGet32(0xfffffa00);
  unsigned w = EmMemGet16(0xfffffa08), h = EmMemGet16(0xfffffa0a) + 1;
  unsigned bpp = 1 << (EmMemGet8(0xfffffa20) & 3), pitch = EmMemGet8(0xfffffa05) * 2;
  if (!a || !w || w > 320 || h > 320 || pitch < w * bpp / 8 || bpp > 4) return nullptr;
  width = w;
  height = h;
  pixels.resize(w * h * 4);
  uint8* out = pixels.data();
  for (unsigned y = 0; y < h; y++)
    for (unsigned x = 0; x < w; x++) {
      unsigned v = EmMemGet8(a + y * pitch + x * bpp / 8);
      v = (v >> (8 - bpp - (x * bpp % 8))) & ((1 << bpp) - 1);
      uint8 grey = 255 - v * 255 / ((1 << bpp) - 1);
      *out++ = grey;
      *out++ = grey;
      *out++ = grey;
      *out++ = 255;
    }
  return pixels.data();
}

EMSCRIPTEN_KEEPALIVE int cvWidth() { return width; }
EMSCRIPTEN_KEEPALIVE int cvHeight() { return height; }
}
