#!/usr/bin/env node
/* Clean software renders for the Case 04 component-fit coupons.
 *
 * Flat-shaded painter's-algorithm renders; no per-triangle outlines, so flat
 * faces read as surfaces rather than wireframe. 1600 × 1000 PNGs.
 */
const fs = require('fs');
const path = require('path');
const { createCanvas, loadImage, GlobalFonts } = require(path.resolve(__dirname, '../.tools/mcp/node_modules/@napi-rs/canvas'));

const FONT_R = path.resolve(__dirname, '../.tools/fonts/IBMPlexSans-Regular.ttf');
const FONT_B = path.resolve(__dirname, '../.tools/fonts/IBMPlexSans-SemiBold.ttf');
if (fs.existsSync(FONT_R)) GlobalFonts.registerFromPath(FONT_R, 'Plex');
if (fs.existsSync(FONT_B)) GlobalFonts.registerFromPath(FONT_B, 'Plex SemiBold');

const ROOT = path.resolve(__dirname, '..');
const STL_DIR = path.join(ROOT, 'cad/renders/v4/stl/component_coupons');
const OUT_DIR = path.join(ROOT, 'cad/renders/v4/component_coupons');
fs.mkdirSync(OUT_DIR, { recursive: true });

const W = 1600, H = 1000, SS = 2;
const COL = {
  bone:   [216, 203, 178],
  camera: [146, 184, 199],
  usbsd:  [150, 170, 140],
  battery:[205, 180, 140],
  rtc:    [190, 170, 150],
};

const norm = (v) => { const l = Math.hypot(...v); return v.map(x => x / l); };
const sub = (a, b) => a.map((x, i) => x - b[i]);
const dot = (a, b) => a[0]*b[0] + a[1]*b[1] + a[2]*b[2];
const cross = (a, b) => [a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0]];
const LIGHT = norm([-0.35, 0.75, 0.55]);

function readSTL(file) {
  const txt = fs.readFileSync(file, 'utf8');
  const re = /vertex\s+(-?\d+(?:\.\d*)?(?:[eE][-+]?\d+)?)\s+(-?\d+(?:\.\d*)?(?:[eE][-+]?\d+)?)\s+(-?\d+(?:\.\d*)?(?:[eE][-+]?\d+)?)/g;
  const vs = [];
  let m;
  while ((m = re.exec(txt))) vs.push([+m[1], +m[2], +m[3]]);
  const tris = [];
  for (let i = 0; i < vs.length; i += 3) tris.push([vs[i], vs[i + 1], vs[i + 2]]);
  return tris;
}

function renderJob(job) {
  const tris = readSTL(job.file);
  const min = [Infinity, Infinity, Infinity], max = [-Infinity, -Infinity, -Infinity];
  for (const t of tris) for (const p of t) for (let i = 0; i < 3; i++) {
    min[i] = Math.min(min[i], p[i]);
    max[i] = Math.max(max[i], p[i]);
  }
  const center = min.map((v, i) => (v + max[i]) / 2);
  const eyeDir = norm(job.eye);
  const eye = center.map((v, i) => v + eyeDir[i] * 260);
  const forward = norm(sub(center, eye));
  const right = norm(cross(forward, [0, 0, 1]));
  const up = cross(right, forward);

  const proj = (p) => {
    const r = sub(p, eye);
    return { x: dot(r, right), y: -dot(r, up), d: dot(r, forward) };
  };
  const pp = tris.map(t => t.map(proj));
  let xmin = Infinity, xmax = -Infinity, ymin = Infinity, ymax = -Infinity;
  for (const t of pp) for (const p of t) {
    xmin = Math.min(xmin, p.x); xmax = Math.max(xmax, p.x);
    ymin = Math.min(ymin, p.y); ymax = Math.max(ymax, p.y);
  }
  const pad = 70, top = 125, bottom = 100;
  const scale = Math.min((W - 2*pad) / (xmax - xmin), (H - top - bottom) / (ymax - ymin));
  const ox = (W - (xmax - xmin) * scale) / 2;
  const oy = top + (H - top - bottom - (ymax - ymin) * scale) / 2;

  const canvas = createCanvas(W * SS, H * SS);
  const ctx = canvas.getContext('2d');
  ctx.scale(SS, SS);
  ctx.fillStyle = '#f2efe9';
  ctx.fillRect(0, 0, W, H);

  ctx.fillStyle = '#20241f';
  ctx.font = '600 32px "Plex SemiBold"';
  ctx.fillText(job.title, 48, 56);
  ctx.font = '20px Plex';
  ctx.fillStyle = '#5b6158';
  ctx.fillText(job.subtitle, 48, 88);

  const faces = pp.map((t, i) => {
    const a = tris[i][0], b = tris[i][1], c = tris[i][2];
    const n = norm(cross(sub(b, a), sub(c, a)));
    const cx = (a[0] + b[0] + c[0]) / 3;
    return {
      p: t,
      d: (t[0].d + t[1].d + t[2].d) / 3,
      col: job.color(cx),
      n,
    };
  });
  faces.sort((a, b) => b.d - a.d);
  for (const f of faces) {
    const shade = 0.42 + 0.58 * Math.abs(dot(f.n, LIGHT));
    const c = f.col.map(v => Math.min(255, Math.round(v * shade)));
    ctx.beginPath();
    ctx.moveTo(ox + (f.p[0].x - xmin) * scale, oy + (f.p[0].y - ymin) * scale);
    ctx.lineTo(ox + (f.p[1].x - xmin) * scale, oy + (f.p[1].y - ymin) * scale);
    ctx.lineTo(ox + (f.p[2].x - xmin) * scale, oy + (f.p[2].y - ymin) * scale);
    ctx.closePath();
    ctx.fillStyle = `rgb(${c[0]},${c[1]},${c[2]})`;
    ctx.fill();
  }

  if (job.legend) {
    let lx = 48;
    const ly = H - 46;
    for (const [label, col] of job.legend) {
      ctx.fillStyle = `rgb(${col[0]},${col[1]},${col[2]})`;
      ctx.fillRect(lx, ly - 17, 24, 17);
      ctx.strokeStyle = 'rgba(0,0,0,0.25)';
      ctx.strokeRect(lx, ly - 17, 24, 17);
      ctx.fillStyle = '#20241f';
      ctx.font = '18px Plex';
      ctx.fillText(label, lx + 34, ly - 2);
      lx += 34 + ctx.measureText(label).width + 34;
    }
  } else if (job.note) {
    ctx.fillStyle = '#5b6158';
    ctx.font = '18px Plex';
    ctx.fillText(job.note, 48, H - 42);
  }

  const out = createCanvas(W, H);
  out.getContext('2d').drawImage(canvas, 0, 0, W, H);
  fs.writeFileSync(job.out, out.toBuffer('image/png'));
  console.log(path.relative(ROOT, job.out));
}

const jobs = [
  {
    file: path.join(STL_DIR, 'coupon_oled.stl'),
    out: path.join(OUT_DIR, 'coupon_oled.png'),
    title: 'Component coupon — OLED bay',
    subtitle: '28.17 × 28.51 mm pocket · 23.60 × 12.60 window · four clips',
    note: 'Drop the real OLED in from the pocket side; check corners and clip engagement.',
    eye: [1.0, -1.2, 1.0],
    color: () => COL.bone,
  },
  {
    file: path.join(STL_DIR, 'coupon_camera.stl'),
    out: path.join(OUT_DIR, 'coupon_camera.png'),
    title: 'Component coupon — camera tower',
    subtitle: '13 × 13 mm tower · 8.87 mm square bore (camera is 8.07 mm)',
    note: 'Drop the camera module through the bore from the tower side.',
    eye: [0.9, -1.1, 1.1],
    color: () => COL.camera,
  },
  {
    file: path.join(STL_DIR, 'coupon_usbsd.stl'),
    out: path.join(OUT_DIR, 'coupon_usbsd.png'),
    title: 'Component coupon — USB-C / microSD corner',
    subtitle: '9.05 × 3.25 USB opening · 11.47 × 3.06 SD opening',
    note: 'Test the real cable overmould and a card, from outside the case.',
    eye: [-1.0, -1.0, 0.75],
    color: () => COL.usbsd,
  },
  {
    file: path.join(STL_DIR, 'coupon_battery.stl'),
    out: path.join(OUT_DIR, 'coupon_battery.png'),
    title: 'Component coupon — battery bay',
    subtitle: '35.7 × 52.2 mm bay · 0.9 mm curb · 0.6 mm/side swell',
    note: 'Drop the real cell in; it should not need force or compress the pouch.',
    eye: [1.0, -1.2, 1.0],
    color: () => COL.battery,
  },
  {
    file: path.join(STL_DIR, 'coupon_rtc.stl'),
    out: path.join(OUT_DIR, 'coupon_rtc.png'),
    title: 'Component coupon — RTC frame',
    subtitle: '25.1 × 21.9 mm inner frame · four corner clips',
    note: 'Drop the real RTC board in; it should seat on the plate without forcing.',
    eye: [1.0, -1.2, 0.95],
    color: () => COL.rtc,
  },
  {
    file: path.join(STL_DIR, 'coupon_power_plate.stl'),
    out: path.join(OUT_DIR, 'coupon_power_plate.png'),
    title: 'Component-fit coupons — power plate',
    subtitle: 'battery bay + RTC frame, printed together',
    legend: [
      ['battery bay', COL.battery],
      ['RTC frame', COL.rtc],
    ],
    eye: [1.0, -1.2, 0.95],
    color: (cx) => cx < 10 ? COL.battery : COL.rtc,
  },
  {
    file: path.join(STL_DIR, 'coupon_plate.stl'),
    out: path.join(OUT_DIR, 'coupon_plate.png'),
    title: 'Component-fit coupons — first plate',
    subtitle: 'OLED bay · camera tower · USB/SD corner (battery prints separately)',
    legend: [
      ['OLED bay', COL.bone],
      ['camera tower', COL.camera],
      ['USB/SD corner', COL.usbsd],
    ],
    eye: [1.0, -1.2, 0.95],
    color: (cx) => cx < -4 ? COL.bone : cx < 48 ? COL.camera : COL.usbsd,
  },
];

async function makeContactSheet(images) {
  images = images.filter((f) => fs.existsSync(f));
  const cols = 2, rows = Math.max(1, Math.ceil(images.length / cols)), pw = 800, ph = 500;
  const sheet = createCanvas(cols * pw, rows * ph);
  const ctx = sheet.getContext('2d');
  ctx.fillStyle = '#f2efe9';
  ctx.fillRect(0, 0, sheet.width, sheet.height);
  for (let i = 0; i < images.length; i++) {
    const img = await loadImage(images[i]);
    ctx.drawImage(img, (i % cols) * pw, Math.floor(i / cols) * ph, pw, ph);
  }
  const out = path.join(OUT_DIR, 'component_coupon_contact_sheet.png');
  fs.writeFileSync(out, sheet.toBuffer('image/png'));
  console.log(path.relative(ROOT, out));
}

for (const job of jobs) renderJob(job);

makeContactSheet([
  path.join(OUT_DIR, 'coupon_oled.png'),
  path.join(OUT_DIR, 'coupon_camera.png'),
  path.join(OUT_DIR, 'coupon_usbsd.png'),
  path.join(OUT_DIR, 'coupon_battery.png'),
  path.join(OUT_DIR, 'coupon_rtc.png'),
  path.join(OUT_DIR, 'coupon_plate.png'),
  path.join(OUT_DIR, 'coupon_power_plate.png'),
]).catch((err) => { console.error(err); process.exitCode = 1; });
