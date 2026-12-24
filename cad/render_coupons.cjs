#!/usr/bin/env node
/* Software z-buffer renders for the Case 04 snap coupons.
 *
 * Reads the ASCII STLs exported by coupons_v4.scad, shades flat triangles
 * with a soft three-light rig, and writes 1600 × 1000 PNGs. No GPU, no
 * browser, no native GL.
 *
 * Main renders:
 *   coupon_snap_wall.png
 *   coupon_snap_wall_hole.png
 *   coupon_snap_tab.png
 *   coupon_snap_plate.png
 *
 * Optional section renders (if the preview STLs exist):
 *   coupon_snap_assembled_section.png
 *   coupon_snap_assembled_hole_section.png
 *
 * Export the sections first with:
 *   .tools/openscad/bin/openscad --backend=manifold \
 *     -o .tools/openscad/out/coupon_section_exact.stl \
 *     -D 'part="assembled_section"' cad/coupons_v4.scad
 *   .tools/openscad/bin/openscad --backend=manifold \
 *     -o .tools/openscad/out/coupon_section_hole.stl \
 *     -D 'part="assembled_hole_section"' cad/coupons_v4.scad
 */
const fs = require('fs');
const path = require('path');
const { createCanvas, loadImage, GlobalFonts } = require(path.resolve(__dirname, '../.tools/mcp/node_modules/@napi-rs/canvas'));

const FONT_R = path.resolve(__dirname, '../.tools/fonts/IBMPlexSans-Regular.ttf');
const FONT_B = path.resolve(__dirname, '../.tools/fonts/IBMPlexSans-SemiBold.ttf');
if (fs.existsSync(FONT_R)) GlobalFonts.registerFromPath(FONT_R, 'Plex');
if (fs.existsSync(FONT_B)) GlobalFonts.registerFromPath(FONT_B, 'Plex SemiBold');

const ROOT = path.resolve(__dirname, '..');
const STL_DIR = path.join(ROOT, 'cad/renders/v4/stl/coupons');
const PREVIEW_DIR = path.join(ROOT, '.tools/openscad/out');
const OUT_DIR = path.join(ROOT, 'cad/renders/v4/coupons');
fs.mkdirSync(OUT_DIR, { recursive: true });

const W = 1600, H = 1000, SS = 2;
const COL = {
  bone: [216, 203, 178],
  hole: [146, 184, 199],
  tab:  [74, 84, 81],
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

function componentInfo(tris) {
  const parent = new Map();
  const key = (p) => p.map(v => Math.round(v * 10000)).join(',');
  const find = (x) => {
    while (parent.get(x) !== x) {
      parent.set(x, parent.get(parent.get(x)));
      x = parent.get(x);
    }
    return x;
  };
  const union = (a, b) => {
    const ra = find(a), rb = find(b);
    if (ra !== rb) parent.set(ra, rb);
  };
  for (const t of tris) for (const p of t) {
    const k = key(p);
    if (!parent.has(k)) parent.set(k, k);
  }
  for (const t of tris) {
    const ks = t.map(key);
    union(ks[0], ks[1]);
    union(ks[1], ks[2]);
  }
  const roots = new Map();
  const comp = tris.map((t) => {
    const r = find(key(t[0]));
    if (!roots.has(r)) roots.set(r, { n: 0, sum: [0, 0, 0], min: [Infinity, Infinity, Infinity], max: [-Infinity, -Infinity, -Infinity] });
    const c = roots.get(r);
    c.n++;
    for (const p of t) for (let i = 0; i < 3; i++) {
      c.sum[i] += p[i];
      c.min[i] = Math.min(c.min[i], p[i]);
      c.max[i] = Math.max(c.max[i], p[i]);
    }
    return r;
  });
  const ids = new Map([...roots.keys()].map((r, i) => [r, i]));
  const centroids = [...roots.values()].map(c => c.sum.map(v => v / (c.n * 3)));
  return { comp: comp.map(r => ids.get(r)), centroids, count: roots.size };
}

function renderJob(job) {
  const tris = readSTL(job.file);
  const { comp, centroids } = componentInfo(tris);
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
  const boundsTris = job.focus
    ? (() => {
        const b = job.focus;
        const pts = [];
        for (const x of [b.min[0], b.max[0]])
          for (const y of [b.min[1], b.max[1]])
            for (const z of [b.min[2], b.max[2]])
              pts.push(proj([x, y, z]));
        return [pts];
      })()
    : pp;
  for (const t of boundsTris) for (const p of t) {
    xmin = Math.min(xmin, p.x); xmax = Math.max(xmax, p.x);
    ymin = Math.min(ymin, p.y); ymax = Math.max(ymax, p.y);
  }
  const pad = 70, top = job.focus ? 170 : 120, bottom = job.focus ? 95 : 100;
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
    return {
      p: t,
      d: (t[0].d + t[1].d + t[2].d) / 3,
      col: job.color(comp[i], centroids, n, tris[i]),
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
    ctx.strokeStyle = 'rgba(0,0,0,0.14)';
    ctx.lineWidth = 0.55;
    ctx.stroke();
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

const wallColor = () => COL.bone;
const holeColor = () => COL.hole;
const tabColor = () => COL.tab;
const plateColor = (ci, centroids) => {
  const cx = centroids[ci][0];
  return cx < -45 ? COL.bone : cx < -10 ? COL.hole : COL.tab;
};
const sectionColor = (ci, centroids, n, tri) => {
  const c = [
    (tri[0][0] + tri[1][0] + tri[2][0]) / 3,
    (tri[0][1] + tri[1][1] + tri[2][1]) / 3,
    (tri[0][2] + tri[1][2] + tri[2][2]) / 3,
  ];
  if (c[2] > 18.45 || c[0] > 0.02) return COL.tab;
  if (Math.hypot(c[0] - 0.05, c[2] - 17.41) < 0.50) return COL.tab;
  return COL.bone;
};

const jobs = [
  {
    file: path.join(STL_DIR, 'coupon_snap_wall.stl'),
    out: path.join(OUT_DIR, 'coupon_snap_wall.png'),
    title: 'Snap coupon — v4 pocket wall',
    subtitle: '0.50 mm deep · 4.0 × 0.8 mm slot · exact left-wall interface',
    note: 'Print upright, foot on the bed. No supports.',
    eye: [1.0, -1.15, 0.62],
    color: wallColor,
  },
  {
    file: path.join(STL_DIR, 'coupon_snap_wall_hole.stl'),
    out: path.join(OUT_DIR, 'coupon_snap_wall_hole.png'),
    title: 'Snap coupon — Ø1.0 hole wall',
    subtitle: 'candidate socket · same face and bump centre as v4',
    note: 'Print upright, foot on the bed. No supports.',
    eye: [1.0, -1.15, 0.62],
    color: holeColor,
  },
  {
    file: path.join(STL_DIR, 'coupon_snap_tab.stl'),
    out: path.join(OUT_DIR, 'coupon_snap_tab.png'),
    title: 'Snap coupon — lid tab',
    subtitle: '1.2 × 12 × 2.0 mm tab · Ø1.2 spherical bump',
    note: 'Print plate-flat, tab up — the real lid_print orientation.',
    eye: [-1.0, -1.1, 0.58],
    color: tabColor,
  },
  {
    file: path.join(STL_DIR, 'coupon_snap_plate.stl'),
    out: path.join(OUT_DIR, 'coupon_snap_plate.png'),
    title: 'Case 04 snap coupons — one plate',
    subtitle: 'v4 pocket  ·  candidate Ø1.0 hole  ·  tab with Ø1.2 ball',
    legend: [
      ['v4 pocket (exact)', COL.bone],
      ['Ø1.0 hole (candidate)', COL.hole],
      ['tab + Ø1.2 ball', COL.tab],
    ],
    eye: [1.0, -1.15, 0.72],
    color: plateColor,
  },
];

const sectionJobs = [
  {
    file: path.join(PREVIEW_DIR, 'coupon_detail_exact.stl'),
    out: path.join(OUT_DIR, 'coupon_snap_detail_v4.png'),
    title: 'Snap detail — v4 pocket',
    subtitle: 'section at Y = 0 · lid plate removed for clarity',
    note: 'Ø1.2 ball against a 0.50 mm deep, 0.8 mm tall pocket.',
    eye: [0.05, 1.0, 0.02],
    focus: { min: [-2.2, -0.1, 16.0], max: [2.0, 0.0, 18.7] },
    color: sectionColor,
    legend: [['body wall', COL.bone], ['tab + ball', COL.tab]],
  },
  {
    file: path.join(PREVIEW_DIR, 'coupon_detail_hole.stl'),
    out: path.join(OUT_DIR, 'coupon_snap_detail_hole.png'),
    title: 'Snap detail — candidate Ø1.0 hole',
    subtitle: 'section at Y = 0 · same tab and ball, round socket',
    note: 'The ball can enter the through-hole instead of bottoming out.',
    eye: [0.05, 1.0, 0.02],
    focus: { min: [-2.2, -0.1, 16.0], max: [2.0, 0.0, 18.7] },
    color: sectionColor,
    legend: [['body wall', COL.bone], ['tab + ball', COL.tab]],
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
  const out = path.join(OUT_DIR, 'coupon_snap_contact_sheet.png');
  fs.writeFileSync(out, sheet.toBuffer('image/png'));
  console.log(path.relative(ROOT, out));
}

for (const job of jobs) renderJob(job);
for (const job of sectionJobs) {
  if (fs.existsSync(job.file)) renderJob(job);
  else console.log(`skip (missing ${path.relative(ROOT, job.file)})`);
}

makeContactSheet([
  path.join(OUT_DIR, 'coupon_snap_wall.png'),
  path.join(OUT_DIR, 'coupon_snap_wall_hole.png'),
  path.join(OUT_DIR, 'coupon_snap_tab.png'),
  path.join(OUT_DIR, 'coupon_snap_plate.png'),
  path.join(OUT_DIR, 'coupon_snap_detail_v4.png'),
  path.join(OUT_DIR, 'coupon_snap_detail_hole.png'),
]).catch((err) => { console.error(err); process.exitCode = 1; });
