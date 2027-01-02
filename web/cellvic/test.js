// node web/cellvic/test.js ROM.bin [app.cvx] [outdir]: the wasm build without a browser
const fs = require('fs');
const Module = require('../../src/cloudpilot/cellvic_web.js');
const [rom, app, out = '.'] = process.argv.slice(2);

Module.onRuntimeInitialized = () => {
  const give = (f) => {
    const d = fs.readFileSync(f);
    const p = Module._cvAlloc(d.length);
    Module.HEAPU8.set(d, p);
    return [p, d.length];
  };
  const shot = (name) => {
    const p = Module._cvScreen();
    if (!p) return console.log(name, 'no screen');
    const w = Module._cvWidth(), h = Module._cvHeight();
    const grey = Buffer.from(Module.HEAPU8.subarray(p, p + w * h * 4).filter((_, i) => i % 4 === 0));
    fs.writeFileSync(`${out}/${name}.pgm`, Buffer.concat([Buffer.from(`P5\n${w} ${h}\n255\n`), grey]));
    console.log(name, w, h, new Set(grey).size, 'greys');
  };
  if (process.env.FONT) console.log('fonts', Module._cvFonts(...give(process.env.FONT)));
  let t = Date.now();
  console.log('boot', Module._cvStart(...give(rom)), Date.now() - t, 'ms');
  shot('launcher');
  if (app) {
    console.log('install', Module._cvApp(...give(app)));
    t = Date.now();
    Module._cvFrame(3000);
    console.log('3 s of the device in', Date.now() - t, 'ms');
    shot('app');
  }
  process.exit(0);
};
