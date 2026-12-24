#!/usr/bin/env node
/* Contact sheet for the v4 fit-fix / right-hand case views. */
const fs = require('fs');
const path = require('path');
const { createCanvas, loadImage, GlobalFonts } = require(path.resolve(__dirname, '../.tools/mcp/node_modules/@napi-rs/canvas'));

GlobalFonts.registerFromPath(path.resolve(__dirname, '../.tools/fonts/IBMPlexSans-Regular.ttf'), 'Plex');
GlobalFonts.registerFromPath(path.resolve(__dirname, '../.tools/fonts/IBMPlexSans-SemiBold.ttf'), 'Plex SemiBold');

const SRC = path.resolve(__dirname, 'renders/v4/final');
const OUT = path.join(SRC, 'contact-sheet.png');
const W = 2400, H = 1800, CW = 800, CH = 600;

const views = [
  ['hero-back34.png', 0, 0],
  ['back.png', 800, 0],
  ['front.png', 1600, 0],
  ['hero-front34.png', 0, 600],
  ['left-usb.png', 800, 600],
  ['open-internal.png', 1600, 600],
  ['split-assembly.png', 0, 1200],
];

(async () => {
  const sheet = createCanvas(W, H);
  const ctx = sheet.getContext('2d');
  ctx.fillStyle = '#e9e3d8';
  ctx.fillRect(0, 0, W, H);

  for (const [file, x, y] of views) {
    const img = await loadImage(path.join(SRC, file));
    ctx.drawImage(img, x + 2, y + 2, CW - 4, CH - 4);
    ctx.strokeStyle = 'rgba(80,74,66,0.18)';
    ctx.lineWidth = 1;
    ctx.strokeRect(x + 2.5, y + 2.5, CW - 5, CH - 5);
  }

  // Spec / title card fills the remaining two cells on the last row.
  const x = 800, y = 1200, w = 1600, h = 600;
  ctx.fillStyle = '#2c3231';
  ctx.fillRect(x + 2, y + 2, w - 4, h - 4);

  ctx.fillStyle = '#b87333';
  ctx.fillRect(x + 76, y + 92, 54, 4);

  ctx.fillStyle = '#efe9de';
  ctx.font = '600 82px "Plex SemiBold"';
  ctx.fillText('QUEST CAMERA', x + 74, y + 214);
  ctx.fillStyle = '#d9642c';
  ctx.fillText('CASE 04', x + 74, y + 306);

  ctx.fillStyle = 'rgba(239,233,222,0.72)';
  ctx.font = '400 28px "Plex"';
  ctx.fillText('Fit-fix / right-hand pass — the screen now faces the photographer.', x + 76, y + 368);

  const specs = [
    ['BACK', 'OLED faces you  ·  right-hand shutter + thumb grip'],
    ['FRONT', 'Stack/lens front-right  ·  aperture badge  ·  RTC behind the grip'],
    ['BODY', '76 × 72 × 21.6 mm  ·  24.6 mm over the lens  ·  51 × 34.5 mm cell'],
    ['FINISH', 'Bone shell  ·  ink visor/grip/bezel  ·  copper accents  ·  orange shutter'],
  ];
  let yy = y + 406;
  for (const [k, v] of specs) {
    ctx.fillStyle = 'rgba(184,115,51,0.9)';
    ctx.font = '600 17px "Plex SemiBold"';
    ctx.fillText(k, x + 76, yy);
    ctx.fillStyle = 'rgba(239,233,222,0.78)';
    ctx.font = '400 20px "Plex"';
    ctx.fillText(v, x + 176, yy);
    yy += 34;
  }

  ctx.fillStyle = 'rgba(239,233,222,0.38)';
  ctx.font = '400 16px "Plex"';
  ctx.fillText('CONCEPT / FIT-CHECK  ·  NOT PRINT-TESTED', x + 76, y + h - 26);

  fs.writeFileSync(OUT, sheet.toBuffer('image/png'));
  console.log('wrote', OUT);
})();
