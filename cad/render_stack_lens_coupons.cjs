#!/usr/bin/env node
/* Clean renders for the XIAO-stack and lens-seat coupons. */
const fs = require('fs');
const path = require('path');
const { createCanvas, loadImage, GlobalFonts } = require(path.resolve(__dirname, '../.tools/mcp/node_modules/@napi-rs/canvas'));

const FONT_R = path.resolve(__dirname, '../.tools/fonts/IBMPlexSans-Regular.ttf');
const FONT_B = path.resolve(__dirname, '../.tools/fonts/IBMPlexSans-SemiBold.ttf');
if (fs.existsSync(FONT_R)) GlobalFonts.registerFromPath(FONT_R, 'Plex');
if (fs.existsSync(FONT_B)) GlobalFonts.registerFromPath(FONT_B, 'Plex SemiBold');

const ROOT = path.resolve(__dirname, '..');
const STL_DIR = path.join(ROOT, 'cad/renders/v4/stl/stack_lens_coupons');
const PREVIEW_DIR = path.join(ROOT, '.tools/openscad/out');
const OUT_DIR = path.join(ROOT, 'cad/renders/v4/stack_lens_coupons');
fs.mkdirSync(OUT_DIR, { recursive: true });

const W = 1600, H = 1000, SS = 2;
const COL = {
  bone:   [216, 203, 178],
  gauge:  [146, 184, 199],
  barrel: [74, 84, 81],
  nose:   [200, 186, 164],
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
    const cc = [(a[0] + b[0] + c[0]) / 3, (a[1] + b[1] + c[1]) / 3, (a[2] + b[2] + c[2]) / 3];
    return { p: t, d: (t[0].d + t[1].d + t[2].d) / 3, col: job.color(cc), n };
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
    file: path.join(STL_DIR, 'coupon_xiao_bay.stl'),
    out: path.join(OUT_DIR, 'coupon_xiao_bay.png'),
    title: 'Stack coupon — XIAO bay',
    subtitle: 'four standoffs · USB/SD wall references · four camera-gauge posts',
    note: 'Place the real stack on the four standoffs; check USB and SD alignment.',
    eye: [1.0, -1.2, 0.85],
    color: () => COL.bone,
  },
  {
    file: path.join(STL_DIR, 'coupon_camera_gauge.stl'),
    out: path.join(OUT_DIR, 'coupon_camera_gauge.png'),
    title: 'Stack coupon — camera gauge',
    subtitle: '13 × 13 tower · 8.87 mm bore · four 3.4 mm post holes',
    note: 'Flip it over and drop it on the XIAO bay posts; the camera should enter the bore.',
    eye: [1.0, -1.2, 0.9],
    color: () => COL.gauge,
  },
  {
    file: path.join(STL_DIR, 'coupon_stack_plate.stl'),
    out: path.join(OUT_DIR, 'coupon_stack_plate.png'),
    title: 'Stack coupons — print plate',
    subtitle: 'XIAO bay + camera gauge (printed separately, used together)',
    legend: [
      ['XIAO bay', COL.bone],
      ['camera gauge', COL.gauge],
    ],
    eye: [1.0, -1.2, 0.9],
    color: (c) => c[0] < 40 ? COL.bone : COL.gauge,
  },
  {
    file: path.join(PREVIEW_DIR, 'coupon_stack_assembled.stl'),
    out: path.join(OUT_DIR, 'coupon_stack_assembled.png'),
    title: 'Stack coupon — gauge seated',
    subtitle: 'camera gauge on the four posts at the lid seam height',
    note: 'The camera module on the stack should pass into the 8.87 mm bore.',
    eye: [1.0, -1.2, 0.6],
    color: () => COL.bone,
  },
  {
    file: path.join(STL_DIR, 'coupon_lens_nose.stl'),
    out: path.join(OUT_DIR, 'coupon_lens_nose.png'),
    title: 'Lens coupon — nose front',
    subtitle: '2.5 mm nose stub · Ø17.1 front · Ø8.0–8.97 bore',
    note: 'Front face printed on the bed, like the real lid nose-down print.',
    eye: [1.0, -1.2, 0.8],
    color: () => COL.nose,
  },
  {
    file: path.join(STL_DIR, 'coupon_lens_barrel.stl'),
    out: path.join(OUT_DIR, 'coupon_lens_barrel.png'),
    title: 'Lens coupon — printed barrel',
    subtitle: 'v4 barrel · Ø20.25 outer · Ø8.5 inner · 2.75 mm tall',
    note: 'Print back face down; this is the barrel that seats on the nose front.',
    eye: [1.0, -1.2, 0.8],
    color: () => COL.barrel,
  },
  {
    file: path.join(STL_DIR, 'coupon_lens_plate.stl'),
    out: path.join(OUT_DIR, 'coupon_lens_plate.png'),
    title: 'Lens coupons — print plate',
    subtitle: 'nose front + barrel, printed separately',
    legend: [
      ['nose front', COL.nose],
      ['barrel', COL.barrel],
    ],
    eye: [1.0, -1.2, 0.8],
    color: (c) => c[0] < 0 ? COL.nose : COL.barrel,
  },
  {
    file: path.join(PREVIEW_DIR, 'coupon_lens_assembled.stl'),
    out: path.join(OUT_DIR, 'coupon_lens_assembled.png'),
    title: 'Lens coupon — barrel on the nose',
    subtitle: 'barrel back face against the nose front face',
    note: 'Check flatness, centring, and whether the barrel covers the nose face.',
    eye: [1.0, -1.0, 0.45],
    color: (c) => c[2] < 0 ? COL.barrel : COL.nose,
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
  const out = path.join(OUT_DIR, 'stack_lens_contact_sheet.png');
  fs.writeFileSync(out, sheet.toBuffer('image/png'));
  console.log(path.relative(ROOT, out));
}

for (const job of jobs) renderJob(job);

makeContactSheet([
  path.join(OUT_DIR, 'coupon_xiao_bay.png'),
  path.join(OUT_DIR, 'coupon_camera_gauge.png'),
  path.join(OUT_DIR, 'coupon_stack_assembled.png'),
  path.join(OUT_DIR, 'coupon_stack_plate.png'),
  path.join(OUT_DIR, 'coupon_lens_nose.png'),
  path.join(OUT_DIR, 'coupon_lens_barrel.png'),
  path.join(OUT_DIR, 'coupon_lens_assembled.png'),
  path.join(OUT_DIR, 'coupon_lens_plate.png'),
]).catch((err) => { console.error(err); process.exitCode = 1; });
