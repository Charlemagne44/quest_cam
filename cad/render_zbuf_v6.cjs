#!/usr/bin/env node
/* Software z-buffer renderer for the Quest Camera case (v6).
 * Reads the per-part STLs exported through the OpenSCAD MCP server, shades
 * flat triangles with a simple 3-light rig, and writes presentation PNGs.
 * No GPU, no browser, no native GL.
 */
const fs = require('fs');
const path = require('path');
const { createCanvas, GlobalFonts } = require(path.resolve(__dirname, '../.tools/mcp/node_modules/@napi-rs/canvas'));

const FONT_R = path.resolve(__dirname, '../.tools/fonts/IBMPlexSans-Regular.ttf');
const FONT_B = path.resolve(__dirname, '../.tools/fonts/IBMPlexSans-SemiBold.ttf');
if (fs.existsSync(FONT_R)) GlobalFonts.registerFromPath(FONT_R, 'Plex');
if (fs.existsSync(FONT_B)) GlobalFonts.registerFromPath(FONT_B, 'Plex SemiBold');

const STL_DIR = path.resolve(__dirname, 'renders/v6/stl');
const OUT_DIR = path.resolve(__dirname, 'renders/v6/final');
fs.mkdirSync(OUT_DIR, { recursive: true });

const OUT_W = 1600, OUT_H = 1200;
const SS = 1.5;
const RW = Math.round(OUT_W * SS), RH = Math.round(OUT_H * SS);
const PX = RW * RH;

// ---------------------------------------------------------------------------
// Materials
// ---------------------------------------------------------------------------
const M = {
  body:           { c: [0.862, 0.828, 0.760], gloss: 0.05, spec: 0.06 },
  lid:            { c: [0.862, 0.828, 0.760], gloss: 0.05, spec: 0.06 },
  cradle:         { c: [0.905, 0.875, 0.800], gloss: 0.05, spec: 0.06 },
  bezel:          { c: [0.150, 0.172, 0.169], gloss: 0.10, spec: 0.12 },
  visor:          { c: [0.150, 0.172, 0.169], gloss: 0.10, spec: 0.12 },
  back_panel:     { c: [0.150, 0.172, 0.169], gloss: 0.10, spec: 0.12 },
  rear_bezel:     { c: [0.150, 0.172, 0.169], gloss: 0.10, spec: 0.12 },
  rear_accent:    { c: [0.722, 0.451, 0.200], gloss: 0.65, spec: 0.65 },
  front_badge:    { c: [0.722, 0.451, 0.200], gloss: 0.65, spec: 0.65 },
  back_badge:     { c: [0.722, 0.451, 0.200], gloss: 0.65, spec: 0.65 },
  grip:           { c: [0.205, 0.205, 0.192], gloss: 0.03, spec: 0.05 },
  accent:         { c: [0.722, 0.451, 0.200], gloss: 0.65, spec: 0.65 },
  accent_top:     { c: [0.722, 0.451, 0.200], gloss: 0.65, spec: 0.65 },
  stack:          { c: [0.106, 0.227, 0.176], gloss: 0.10, spec: 0.12 },
  stack_metal:    { c: [0.745, 0.760, 0.780], gloss: 0.60, spec: 0.60 },
  sd_card:        { c: [0.105, 0.145, 0.235], gloss: 0.18, spec: 0.20 },
  usb_inner:      { c: [0.055, 0.058, 0.062], gloss: 0.10, spec: 0.10 },
  camera:         { c: [0.090, 0.098, 0.106], gloss: 0.20, spec: 0.22 },
  lens_barrel:    { c: [0.070, 0.076, 0.080], gloss: 0.35, spec: 0.35 },
  lens_glass:     { c: [0.045, 0.080, 0.130], gloss: 0.95, spec: 1.05 },
  oled:           { c: [0.094, 0.192, 0.153], gloss: 0.10, spec: 0.10 },
  oled_glass:     { c: [0.030, 0.037, 0.050], gloss: 0.90, spec: 0.90 },
  battery:        { c: [0.718, 0.753, 0.788], gloss: 0.08, spec: 0.10 },
  battery_label:  { c: [0.914, 0.894, 0.855], gloss: 0.02, spec: 0.04 },
  rtc:            { c: [0.122, 0.294, 0.220], gloss: 0.10, spec: 0.12 },
  rtc_metal:      { c: [0.816, 0.675, 0.282], gloss: 0.55, spec: 0.55 },
  shutter:        { c: [0.851, 0.392, 0.173], gloss: 0.18, spec: 0.22 },
  shutter_cap:    { c: [0.220, 0.220, 0.210], gloss: 0.12, spec: 0.14 },
  switch:         { c: [0.070, 0.070, 0.070], gloss: 0.10, spec: 0.10 },
  switch_legs:    { c: [0.780, 0.635, 0.290], gloss: 0.55, spec: 0.55 },
  antenna:        { c: [0.490, 0.322, 0.157], gloss: 0.10, spec: 0.12 },
  antenna_trace:  { c: [0.816, 0.675, 0.282], gloss: 0.50, spec: 0.50 },
  feet:           { c: [0.310, 0.310, 0.295], gloss: 0.04, spec: 0.06 },
  flex:           { c: [0.770, 0.570, 0.235], gloss: 0.45, spec: 0.45 },
  oled_ribbon:    { c: [0.770, 0.570, 0.235], gloss: 0.45, spec: 0.45 },
  ribbon:         { c: [0.905, 0.886, 0.843], gloss: 0.02, spec: 0.04 },
  battery_wires:  { c: [0.557, 0.200, 0.173], gloss: 0.05, spec: 0.06 },
  shutter_wire:   { c: [0.110, 0.110, 0.110], gloss: 0.05, spec: 0.06 },
};

const PARTS = ['body', 'lid', 'bezel'];
// Exploded/open-view components exported separately into stl/open/.
const OPEN_STL_DIR = path.resolve(__dirname, 'renders/v6/stl/open');
// lens_barrel omitted: cosmetic hood that only seats on the snap-on bezel;
// built camera shows the module + lens glass poking through the lid bore.
const OPEN_PARTS = [
  'battery', 'rtc', 'rtc_metal', 'oled', 'oled_glass',
  'shutter', 'shutter_cap', 'switch', 'switch_legs',
  'camera', 'lens_glass',
  'stack', 'stack_metal', 'sd_card', 'antenna', 'antenna_trace',
  'cradle',
];
const LID_GROUP = new Set(['lid', 'bezel']);
const OPEN_HIDE = new Set([...LID_GROUP, 'flex', 'ribbon']);
const LID_FRONT_HIDE = new Set(['visor', 'grip', 'accent', 'front_badge', 'lens_barrel', 'lens_glass']);
const CAM = { x: 21.75, y: 23.0, z: 23.48 };
const OLED = { x: 21.0, y: 46.5 };

// ---------------------------------------------------------------------------
// Binary STL loading
// ---------------------------------------------------------------------------
function readSTL(name, dir = STL_DIR) {
  const b = fs.readFileSync(path.join(dir, name + '.stl'));
  if (b.toString('utf8', 0, 5).toLowerCase() === 'solid') {
    const text = b.toString('utf8');
    const vals = [];
    const re = /vertex\s+([-+0-9.eE]+)\s+([-+0-9.eE]+)\s+([-+0-9.eE]+)/g;
    let m;
    while ((m = re.exec(text))) {
      vals.push(Number(m[1]), Number(m[2]), Number(m[3]));
    }
    return { verts: new Float32Array(vals), tris: vals.length / 9 };
  }
  const n = b.readUInt32LE(80);
  const verts = new Float32Array(n * 9);
  let o = 84;
  for (let i = 0; i < n; i++) {
    o += 12;
    for (let v = 0; v < 3; v++) {
      verts[i * 9 + v * 3] = b.readFloatLE(o);
      verts[i * 9 + v * 3 + 1] = b.readFloatLE(o + 4);
      verts[i * 9 + v * 3 + 2] = b.readFloatLE(o + 8);
      o += 12;
    }
    o += 2;
  }
  return { verts, tris: n };
}

const GEOM = {};
for (const p of PARTS) GEOM[p] = readSTL(p);
const OPEN_GEOM = {};
for (const p of OPEN_PARTS) OPEN_GEOM[p] = readSTL(p, OPEN_STL_DIR);

// ---------------------------------------------------------------------------
// Tiny vector helpers
// ---------------------------------------------------------------------------
const v3 = (x, y, z) => [x, y, z];
const sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
const add = (a, b) => [a[0] + b[0], a[1] + b[1], a[2] + b[2]];
const mul = (a, s) => [a[0] * s, a[1] * s, a[2] * s];
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
const norm = (a) => { const l = Math.hypot(...a) || 1; return [a[0] / l, a[1] / l, a[2] / l]; };
const lerp = (a, b, t) => a + (b - a) * t;

// ---------------------------------------------------------------------------
// Scene assembly
// ---------------------------------------------------------------------------
function makeScene(mode, onlyParts = null) {
  const parts = [];
  let min = [Infinity, Infinity, Infinity], max = [-Infinity, -Infinity, -Infinity];
  const only = onlyParts ? new Set(onlyParts)
    : process.env.ONLY ? new Set(process.env.ONLY.split(',')) : null;
  for (const name of PARTS) {
    if (only && !only.has(name)) continue;
    if (mode === 'open' && OPEN_HIDE.has(name)) continue;
    if (mode === 'exploded' && (name === 'flex' || name === 'ribbon')) continue;
    let off = [0, 0, 0];
    const g = GEOM[name];
    let verts = g.verts;
    if (mode === 'split') {
      if (name === 'flex' || name === 'ribbon') continue;
      if (LID_FRONT_HIDE.has(name)) continue;
      if (LID_GROUP.has(name)) {
        // Flip the lid 180 degrees about Y so its inside faces the camera,
        // then place it to the right of the tray.
        const v = new Float32Array(g.verts.length);
        for (let i = 0; i < g.verts.length; i += 3) {
          v[i] = -g.verts[i] + 44;
          v[i + 1] = g.verts[i + 1];
          v[i + 2] = (21.6 - g.verts[i + 2]) + 8;
        }
        verts = v;
      } else {
        off = [-44, 0, 0];
      }
    } else if (mode === 'exploded' && LID_GROUP.has(name)) off = [0, 10, 34];
    else if (LID_GROUP.has(name)) off = [0, 0, 0.06];
    for (let i = 0; i < verts.length; i += 3) {
      const x = verts[i] + off[0], y = verts[i + 1] + off[1], z = verts[i + 2] + off[2];
      if (x < min[0]) min[0] = x; if (x > max[0]) max[0] = x;
      if (y < min[1]) min[1] = y; if (y > max[1]) max[1] = y;
      if (z < min[2]) min[2] = z; if (z > max[2]) max[2] = z;
    }
    parts.push({ name, verts, off, mat: M[name] });
  }
  const solidVisible = new Set(['camera', 'lens_glass', 'shutter', 'switch', 'switch_legs']);
  const visibleComponents = mode === 'open'
    ? OPEN_PARTS.filter((name) => !only || only.has(name))
    : mode === 'solid' ? [...solidVisible] : [];
  for (const name of visibleComponents) {
    const g = OPEN_GEOM[name];
    const verts = g.verts;
    const off = [0, 0, 0];
    for (let i = 0; i < verts.length; i += 3) {
      const x = verts[i], y = verts[i + 1], z = verts[i + 2];
      if (x < min[0]) min[0] = x; if (x > max[0]) max[0] = x;
      if (y < min[1]) min[1] = y; if (y > max[1]) max[1] = y;
      if (z < min[2]) min[2] = z; if (z > max[2]) max[2] = z;
    }
    parts.push({ name, verts, off, mat: M[name] });
  }
  return { parts, bbox: { min, max } };
}

// ---------------------------------------------------------------------------
// Camera
// ---------------------------------------------------------------------------
function makeCamera(dir, bbox, fov = 28, margin = 0.86) {
  const center = [
    (bbox.min[0] + bbox.max[0]) / 2,
    (bbox.min[1] + bbox.max[1]) / 2,
    (bbox.min[2] + bbox.max[2]) / 2,
  ];
  const radius = 0.5 * Math.hypot(
    bbox.max[0] - bbox.min[0],
    bbox.max[1] - bbox.min[1],
    bbox.max[2] - bbox.min[2],
  );
  const d = norm(dir);
  const upHint = Math.abs(d[1]) > 0.92 ? [0, 0, d[1] > 0 ? -1 : 1] : [0, 1, 0];
  let dist = radius / Math.sin((fov * Math.PI / 180) / 2) * 1.15;
  let eye, forward, right, up;

  const corners = [];
  for (const x of [bbox.min[0], bbox.max[0]])
    for (const y of [bbox.min[1], bbox.max[1]])
      for (const z of [bbox.min[2], bbox.max[2]]) corners.push([x, y, z]);

  const build = () => {
    eye = add(center, mul(d, dist));
    forward = norm(sub(center, eye));
    right = norm(cross(forward, upHint));
    up = norm(cross(right, forward));
  };
  const projectNDC = (p) => {
    const q = sub(p, eye);
    const zc = dot(q, forward);
    const xc = dot(q, right);
    const yc = dot(q, up);
    const aspect = RW / RH;
    const ty = Math.tan((fov * Math.PI / 180) / 2);
    return [xc / (zc * ty * aspect), yc / (zc * ty), zc];
  };

  for (let i = 0; i < 7; i++) {
    build();
    let mx = 0, my = 0;
    for (const c of corners) {
      const p = projectNDC(c);
      mx = Math.max(mx, Math.abs(p[0]));
      my = Math.max(my, Math.abs(p[1]));
    }
    const f = Math.max(mx, my) / margin;
    dist *= Math.max(0.55, Math.min(1.8, f));
  }
  build();
  return { eye, forward, right, up, fov, center, dist };
}

function projectPoint(cam, p) {
  const q = sub(p, cam.eye);
  const zc = dot(q, cam.forward);
  const xc = dot(q, cam.right);
  const yc = dot(q, cam.up);
  const aspect = RW / RH;
  const ty = Math.tan((cam.fov * Math.PI / 180) / 2);
  const nx = xc / (zc * ty * aspect);
  const ny = yc / (zc * ty);
  return [(nx + 1) * RW / 2, (1 - ny) * RH / 2, zc];
}

// ---------------------------------------------------------------------------
// Shading
// ---------------------------------------------------------------------------
const LIGHTS = [
  { d: norm([-0.55, 0.82, 0.72]), c: [1.00, 0.955, 0.885], i: 0.98 },
  { d: norm([0.82, 0.28, 0.45]), c: [0.82, 0.900, 1.00], i: 0.38 },
  { d: norm([0.10, 0.45, -0.90]), c: [0.78, 0.865, 1.00], i: 0.30 },
];

function shade(mat, n, viewDir) {
  let r = 0.48 * mat.c[0], g = 0.48 * mat.c[1], b = 0.48 * mat.c[2];
  for (const L of LIGHTS) {
    const ndl = Math.max(0, dot(n, L.d));
    r += mat.c[0] * ndl * L.c[0] * L.i;
    g += mat.c[1] * ndl * L.c[1] * L.i;
    b += mat.c[2] * ndl * L.c[2] * L.i;
    if (mat.gloss > 0.01) {
      const h = norm(add(L.d, viewDir));
      const s = Math.pow(Math.max(0, dot(n, h)), 18 + mat.gloss * 55) * mat.spec * mat.gloss;
      r += s * L.c[0]; g += s * L.c[1]; b += s * L.c[2];
    }
  }
  // gentle shoulder, keep highlights from clipping too hard
  const tone = (v) => 1 - Math.exp(-v * 1.28);
  return [
    Math.round(Math.min(1, tone(r)) * 255),
    Math.round(Math.min(1, tone(g)) * 255),
    Math.round(Math.min(1, tone(b)) * 255),
  ];
}

// ---------------------------------------------------------------------------
// Rasteriser
// ---------------------------------------------------------------------------
function renderScene(scene, cam) {
  const color = new Uint8ClampedArray(PX * 4);
  const z = new Float32Array(PX);
  const pid = new Uint8Array(PX);
  const aspect = RW / RH;
  const ty = Math.tan((cam.fov * Math.PI / 180) / 2);

  const project = (p, off) => {
    const q = sub(add(p, off), cam.eye);
    const zc = dot(q, cam.forward);
    const xc = dot(q, cam.right);
    const yc = dot(q, cam.up);
    const nx = xc / (zc * ty * aspect);
    const ny = yc / (zc * ty);
    return [(nx + 1) * RW / 2, (1 - ny) * RH / 2, zc];
  };

  let dbgT=0,dbgF=0,dbgP=0,dbgA=0;
  scene.parts.forEach((part, partIndex) => {
    const { verts, off, mat } = part;
    const id = partIndex + 1;
    for (let t = 0; t < verts.length; t += 9) {
      const a = [verts[t], verts[t + 1], verts[t + 2]];
      const b = [verts[t + 3], verts[t + 4], verts[t + 5]];
      const c = [verts[t + 6], verts[t + 7], verts[t + 8]];

      dbgT++;
      // world-space face normal (outward by STL winding)
      let n = norm(cross(sub(b, a), sub(c, a)));
      const cen = [(a[0] + b[0] + c[0]) / 3 + off[0],
                   (a[1] + b[1] + c[1]) / 3 + off[1],
                   (a[2] + b[2] + c[2]) / 3 + off[2]];
      const viewDir = norm(sub(cam.eye, cen));
      // OpenSCAD STL winding is outward; cull back faces.
      if (dot(n, viewDir) < 0) n = mul(n, -1);

      dbgF++;
      const pa = project(a, off), pb = project(b, off), pc = project(c, off);
      if (pa[2] < 1 || pb[2] < 1 || pc[2] < 1) continue;

      const ax = pa[0], ay = pa[1], bx = pb[0], by = pb[1], cx = pc[0], cy = pc[1];
      dbgP++;
      const area = (bx - ax) * (cy - ay) - (cx - ax) * (by - ay);


      dbgA++;
      const invA = 1 / pa[2], invB = 1 / pb[2], invC = 1 / pc[2];
      const rgb = shade(mat, n, viewDir);

      let minX = Math.max(0, Math.floor(Math.min(ax, bx, cx)));
      let maxX = Math.min(RW - 1, Math.ceil(Math.max(ax, bx, cx)));
      let minY = Math.max(0, Math.floor(Math.min(ay, by, cy)));
      let maxY = Math.min(RH - 1, Math.ceil(Math.max(ay, by, cy)));
      if (minX > maxX || minY > maxY) continue;

      for (let y = minY; y <= maxY; y++) {
        const py = y + 0.5;
        for (let x = minX; x <= maxX; x++) {
          const px = x + 0.5;
          const w0 = ((by - cy) * (px - cx) + (cx - bx) * (py - cy)) / area;
          const w1 = ((cy - ay) * (px - cx) + (ax - cx) * (py - cy)) / area;
          const w2 = 1 - w0 - w1;
          if (w0 < -1e-5 || w1 < -1e-5 || w2 < -1e-5) continue;
          const iz = w0 * invA + w1 * invB + w2 * invC;
          const idx = y * RW + x;
          if (iz <= z[idx]) continue;
          z[idx] = iz;
          pid[idx] = id;
          const o = idx * 4;
          color[o] = rgb[0]; color[o + 1] = rgb[1]; color[o + 2] = rgb[2]; color[o + 3] = 255;
        }
      }
    }
  });

  // Edge drawing from depth / part discontinuities
  for (let y = 1; y < RH - 1; y++) {
    for (let x = 1; x < RW - 1; x++) {
      const idx = y * RW + x;
      const iz = z[idx];
      if (iz <= 0) continue;
      const zz = 1 / iz;
      let edge = 0;
      for (const [dx, dy] of [[1, 0], [0, 1]]) {
        const j = idx + dy * RW + dx;
        if (z[j] <= 0) { edge = Math.max(edge, 1); continue; }
        const dz = Math.abs(zz - 1 / z[j]);
        if (dz > 0.55) edge = Math.max(edge, 1);
        else if (pid[j] !== pid[idx] && dz > 0.02) edge = Math.max(edge, 2);
      }
      if (!edge) continue;
      const o = idx * 4;
      const k = edge === 1 ? 0.70 : 0.86;
      color[o] = Math.round(color[o] * k);
      color[o + 1] = Math.round(color[o + 1] * k);
      color[o + 2] = Math.round(color[o + 2] * k);
    }
  }

  if (process.env.DBG) { let nz=0; for (let i=0;i<z.length;i++) if (z[i]>0) nz++; console.log('tris',dbgT,'front',dbgF,'proj',dbgP,'areaok',dbgA,'z px', nz); }
  return { color, z, pid };
}

// ---------------------------------------------------------------------------
// Composite
// ---------------------------------------------------------------------------
function shadowEllipse(ctx, cam, bbox) {
  const bottom = bbox.min[1];
  const cx = (bbox.min[0] + bbox.max[0]) / 2;
  const cz = (bbox.min[2] + bbox.max[2]) / 2;
  const s = OUT_W / RW;
  const [sx0, sy0] = projectPoint(cam, [cx, bottom, cz]);
  const [lx0] = projectPoint(cam, [bbox.min[0], bottom, cz]);
  const [rx0] = projectPoint(cam, [bbox.max[0], bottom, cz]);
  const sx = sx0 * s, sy = sy0 * s;
  const w = Math.abs(rx0 - lx0) * 1.18 * s + 110;
  const h = Math.max(46, w * 0.15);
  ctx.save();
  ctx.translate(sx, sy + h * 0.12);
  ctx.scale(1, h / w);
  const g = ctx.createRadialGradient(0, 0, 0, 0, 0, w / 2);
  g.addColorStop(0, 'rgba(42,36,28,0.30)');
  g.addColorStop(0.5, 'rgba(42,36,28,0.17)');
  g.addColorStop(1, 'rgba(42,36,28,0)');
  ctx.fillStyle = g;
  ctx.beginPath();
  ctx.arc(0, 0, w / 2, 0, Math.PI * 2);
  ctx.fill();
  ctx.restore();
}

function drawCaption(ctx, title, sub) {
  ctx.save();
  ctx.strokeStyle = 'rgba(82,76,67,0.35)';
  ctx.lineWidth = 1;
  ctx.beginPath();
  ctx.moveTo(64, OUT_H - 100);
  ctx.lineTo(98, OUT_H - 100);
  ctx.stroke();
  ctx.fillStyle = '#4f4a42';
  ctx.font = '23px "Plex SemiBold"';
  ctx.fillText(title, 64, OUT_H - 66);
  ctx.fillStyle = 'rgba(79,74,66,0.62)';
  ctx.font = '15px "Plex"';
  ctx.fillText(sub, 64, OUT_H - 40);
  ctx.restore();
}

function projectOut(cam, p) {
  const s = OUT_W / RW;
  const [x, y] = projectPoint(cam, p);
  return [x * s, y * s];
}

function drawLensHighlight(ctx, cam) {
  const [x, y] = projectOut(cam, [CAM.x, CAM.y, CAM.z]);
  const [ex] = projectOut(cam, [CAM.x + 3.8, CAM.y, CAM.z]);
  const r = Math.max(12, Math.abs(ex - x) * 1.05);
  const g = ctx.createRadialGradient(x - r * 0.25, y - r * 0.30, 0, x, y, r);
  g.addColorStop(0, 'rgba(218,238,255,0.42)');
  g.addColorStop(0.30, 'rgba(170,205,240,0.18)');
  g.addColorStop(1, 'rgba(120,160,210,0)');
  ctx.save();
  ctx.globalCompositeOperation = 'screen';
  ctx.fillStyle = g;
  ctx.beginPath();
  ctx.arc(x, y, r, 0, Math.PI * 2);
  ctx.fill();
  ctx.restore();
}

function drawOLEDReflection(ctx, cam) {
  // Rear window, inset slightly so the highlight stays inside the bezel.
  const hw = 21.0 / 2, hh = 10.2 / 2;
  const z = 0.61;
  const pts = [
    projectOut(cam, [OLED.x - hw, OLED.y - hh, z]),
    projectOut(cam, [OLED.x + hw, OLED.y - hh, z]),
    projectOut(cam, [OLED.x + hw, OLED.y + hh, z]),
    projectOut(cam, [OLED.x - hw, OLED.y + hh, z]),
  ];
  ctx.save();
  ctx.beginPath();
  ctx.moveTo(pts[0][0], pts[0][1]);
  for (let i = 1; i < 4; i++) ctx.lineTo(pts[i][0], pts[i][1]);
  ctx.closePath();
  ctx.clip();
  const x0 = Math.min(...pts.map(p => p[0])), x1 = Math.max(...pts.map(p => p[0]));
  const y0 = Math.min(...pts.map(p => p[1])), y1 = Math.max(...pts.map(p => p[1]));
  const g = ctx.createLinearGradient(x0, y0, x1, y1);
  g.addColorStop(0, 'rgba(120,158,205,0.14)');
  g.addColorStop(0.45, 'rgba(90,120,165,0.04)');
  g.addColorStop(1, 'rgba(0,0,0,0)');
  ctx.fillStyle = g;
  ctx.fillRect(x0, y0, x1 - x0, y1 - y0);
  ctx.restore();
}

function render(mode, dir, name, opts = {}) {
  const scene = makeScene(mode, opts.onlyParts || null);
  const cam = makeCamera(dir, scene.bbox, 27.5, opts.margin ?? 0.86);
  if (process.env.DBG) console.log('bbox', scene.bbox, 'eye', cam.eye, 'dist', cam.dist, 'center', cam.center);
  const { color } = renderScene(scene, cam);
  if (process.env.DBG) { let nz=0; for (let i=3;i<color.length;i+=4) if (color[i]) nz++; console.log('px', nz); }

  const model = createCanvas(RW, RH);
  const mctx = model.getContext('2d');
  const img = mctx.createImageData(RW, RH);
  img.data.set(color);
  mctx.putImageData(img, 0, 0);

  const out = createCanvas(OUT_W, OUT_H);
  const ctx = out.getContext('2d');
  const g = ctx.createLinearGradient(0, 0, 0, OUT_H);
  g.addColorStop(0, '#f8f5ee');
  g.addColorStop(0.52, '#efeae0');
  g.addColorStop(1, '#e5dfd3');
  ctx.fillStyle = g;
  ctx.fillRect(0, 0, OUT_W, OUT_H);

  // large soft glow behind the subject
  const rg = ctx.createRadialGradient(OUT_W * 0.58, OUT_H * 0.40, 0,
    OUT_W * 0.58, OUT_H * 0.40, OUT_W * 0.68);
  rg.addColorStop(0, 'rgba(255,255,255,0.45)');
  rg.addColorStop(1, 'rgba(255,255,255,0)');
  ctx.fillStyle = rg;
  ctx.fillRect(0, 0, OUT_W, OUT_H);

  // body bbox for the shadow
  const body = scene.parts.find((p) => p.name === 'body');
  let sb = scene.bbox;
  if (body) {
    let mn = [Infinity, Infinity, Infinity], mx = [-Infinity, -Infinity, -Infinity];
    for (let i = 0; i < body.verts.length; i += 3) {
      for (let k = 0; k < 3; k++) {
        const v = body.verts[i + k] + body.off[k];
        if (v < mn[k]) mn[k] = v;
        if (v > mx[k]) mx[k] = v;
      }
    }
    sb = { min: mn, max: mx };
  }
  if (!opts.noShadow) shadowEllipse(ctx, cam, sb);
  if (mode === 'split') {
    let mn = [Infinity, Infinity, Infinity], mx = [-Infinity, -Infinity, -Infinity];
    for (const p of scene.parts) {
      if (!LID_GROUP.has(p.name)) continue;
      for (let i = 0; i < p.verts.length; i += 3) {
        for (let k = 0; k < 3; k++) {
          const v = p.verts[i + k] + p.off[k];
          if (v < mn[k]) mn[k] = v;
          if (v > mx[k]) mx[k] = v;
        }
      }
    }
    shadowEllipse(ctx, cam, { min: mn, max: mx });
  }

  ctx.save();
  ctx.imageSmoothingEnabled = true;
  ctx.imageSmoothingQuality = 'high';
  ctx.drawImage(model, 0, 0, RW, RH, 0, 0, OUT_W, OUT_H);
  ctx.restore();

  if (opts.oled) drawOLEDReflection(ctx, cam);
  if (opts.lens) drawLensHighlight(ctx, cam);

  // subtle vignette
  const vg = ctx.createRadialGradient(OUT_W / 2, OUT_H / 2, OUT_W * 0.35,
    OUT_W / 2, OUT_H / 2, OUT_W * 0.72);
  vg.addColorStop(0, 'rgba(0,0,0,0)');
  vg.addColorStop(1, 'rgba(38,32,24,0.06)');
  ctx.fillStyle = vg;
  ctx.fillRect(0, 0, OUT_W, OUT_H);

  if (opts.caption) drawCaption(ctx, opts.caption[0], opts.caption[1]);
  fs.writeFileSync(path.join(OUT_DIR, name + '.png'), out.toBuffer('image/png'));
  console.log('wrote', name);
}

// ---------------------------------------------------------------------------
// Views
// ---------------------------------------------------------------------------
const jobs = [
  ['solid', [0.82, 0.52, 1.0], 'hero-front34', {
    caption: ['QUEST CAMERA \u2014 CASE 06', 'Front three-quarter  \u00b7  camera-first face  \u00b7  right-hand pack'],
    margin: 0.84,
  }],
  ['solid', [0.0, 0.03, 1.0], 'front', {
    caption: ['FRONT / SUBJECT SIDE', 'Case 06  \u00b7  lens on the front-right  \u00b7  OLED window beside the stack'],
    margin: 0.88,
  }],
  ['solid', [0.35, 1.0, 0.42], 'top34', {
    caption: ['TOP THREE-QUARTER', 'Case 06  \u00b7  plain lid  \u00b7  through-wall snap hooks'],
    margin: 0.82,
  }],
  ['solid', [0.72, 0.48, -1.0], 'back34', {
    caption: ['REAR THREE-QUARTER', 'Case 06  \u00b7  rear OLED window  \u00b7  USB-C through the +X wall'],
    margin: 0.84,
  }],
  ['open', [-0.78, 0.55, 0.95], 'open-rtc', {
    caption: ['OPEN TRAY \u2014 BATTERY / RTC', 'Battery entry opened  \u00b7  RTC carried at one end + mid-pouch'],
    margin: 0.88,
  }],
  ['open', [0.95, 0.45, 0.82], 'open-shutter', {
    caption: ['OPEN TRAY \u2014 SHUTTER / OLED', 'Top lips + flanged cap  \u00b7  saddle clears OLED rear pins'],
    margin: 0.88,
  }],
  ['open', [-0.72, 0.48, 0.82], 'detail-rtc', {
    caption: ['RTC SUPPORT \u2014 MID-POUCH', 'N-end shell foot removed  \u00b7  wall gusset carries the -X rail'],
    margin: 0.78,
    noShadow: true,
    onlyParts: ['cradle', 'battery', 'rtc'],
  }],
  ['open', [-0.55, 0.85, 0.55], 'detail-antenna', {
    caption: ['ANTENNA (TAPE-DOWN)', 'No PLA tray  \u00b7  flex taped to pouch/curb  \u00b7  clear of RTC in Y'],
    margin: 0.72,
    noShadow: true,
    onlyParts: ['body', 'antenna', 'antenna_trace', 'battery'],
  }],
  ['open', [1.05, 0.35, 0.55], 'detail-shutter', {
    caption: ['SHUTTER SADDLE + FLANGED CAP', 'Cheek top lips  \u00b7  back-stop  \u00b7  outer counterbore flange'],
    margin: 0.70,
    noShadow: true,
    onlyParts: ['body', 'switch', 'switch_legs', 'shutter', 'shutter_cap', 'oled'],
  }],
];

const only = process.argv[2];
for (const [mode, dir, name, opts] of jobs) {
  if (!only || name === only) render(mode, dir, name, opts);
}
