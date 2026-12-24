#!/usr/bin/env node
/* Software z-buffer renderer for the Case v6 caption-free exterior quick-start
 * plates. Matches the built camera:
 *   - omits bezel.stl (snap-on front lens bezel is not installed)
 *   - omits lens_barrel.stl (cosmetic hood that only seats on the bezel)
 *   - shows the camera module + lens glass poking straight through the lid bore
 *   - rotates the assembly +90 deg about Z so the +X wall (shutter, microSD,
 *     USB-C) sits on top, matching tools/render_back34_v6.cjs
 *
 * Reuses the exact material palette, lighting rig, shading, and background
 * gradient from cad/render_zbuf_v6.cjs without modifying it.
 *
 * Outputs (1600x1040, no caption) in docs/quickstart/assets/renders/:
 *   - side-right-clean.png
 *   - hero-front34-clean.png
 *   - front-clean.png
 *   - top34-clean.png
 *
 * Usage:
 *   node tools/render_v6_exteriors.cjs                # render all four views
 *   node tools/render_v6_exteriors.cjs front top34    # render selected views
 */
const fs = require('fs');
const path = require('path');
const zlib = require('zlib');

const STL_DIR = path.resolve(__dirname, '../cad/renders/v6/stl');
const OPEN_STL_DIR = path.resolve(__dirname, '../cad/renders/v6/stl/open');
const OUT_DIR = path.resolve(__dirname, '../docs/quickstart/assets/renders');

// Final canvas matches the other clean quick-start plates (1600x1040).
// GRAD_H = 1200 matches the full-plate gradient in cad/render_zbuf_v6.cjs so
// background tone matches the cropped (0, 0, 1600, 1040) clean plates.
const OUT_W = 1600, OUT_H = 1040;
const GRAD_H = 1200;
const SS = 2;
const RW = Math.round(OUT_W * SS), RH = Math.round(OUT_H * SS);
const PX = RW * RH;

// ---------------------------------------------------------------------------
// Materials (exact match to cad/render_zbuf_v6.cjs)
// ---------------------------------------------------------------------------
const M = {
  body:        { c: [0.862, 0.828, 0.760], gloss: 0.05, spec: 0.06 },
  lid:         { c: [0.862, 0.828, 0.760], gloss: 0.05, spec: 0.06 },
  camera:      { c: [0.090, 0.098, 0.106], gloss: 0.20, spec: 0.22 },
  lens_glass:  { c: [0.045, 0.080, 0.130], gloss: 0.95, spec: 1.05 },
  shutter:     { c: [0.851, 0.392, 0.173], gloss: 0.18, spec: 0.22 },
  shutter_cap: { c: [0.220, 0.220, 0.210], gloss: 0.12, spec: 0.14 },
  switch:      { c: [0.070, 0.070, 0.070], gloss: 0.10, spec: 0.10 },
  switch_legs: { c: [0.780, 0.635, 0.290], gloss: 0.55, spec: 0.55 },
  stack:       { c: [0.106, 0.227, 0.176], gloss: 0.10, spec: 0.12 },
  stack_metal: { c: [0.745, 0.760, 0.780], gloss: 0.60, spec: 0.60 },
  sd_card:     { c: [0.105, 0.145, 0.235], gloss: 0.18, spec: 0.20 },
  oled:        { c: [0.094, 0.192, 0.153], gloss: 0.10, spec: 0.10 },
};

// bezel.stl and lens_barrel.stl are intentionally omitted.
const PARTS = ['body', 'lid'];
const LID_GROUP = new Set(['lid']);
const SOLID_COMPONENTS = [
  'camera', 'lens_glass',
  'shutter', 'switch', 'switch_legs',
];

// 90 deg CW as seen from -Z looking toward +Z (same as render_back34_v6.cjs):
// world (X, Y, Z) = (-y, x, z). STL +X (shutter wall) becomes world +Y (top).
const stlToWorld = ([x, y, z]) => [-y, x, z];

// Camera views in rotated world coords (shutter on top).
// framed directly in 1600x1040 so the subject is centered with room for its shadow.
const VIEWS = {
  'side-right': {
    // Look down at the shutter / microSD / USB-C wall (now +Y top face).
    file: 'side-right-clean.png',
    dir: [0.12, 1.0, 0.22],
    fov: 24,
    margin: 0.80,
    yBias: 0.0,
  },
  'hero-front34': {
    // Front three-quarter from above-right so the shutter reads on the top edge
    // and the camera module on the front face.
    file: 'hero-front34-clean.png',
    dir: [0.55, 0.48, 1.0],
    fov: 27.5,
    margin: 0.82,
    yBias: 0.02,
  },
  'front': {
    file: 'front-clean.png',
    dir: [0.0, 0.03, 1.0],
    fov: 27.5,
    margin: 0.78,
    yBias: 0.02,
  },
  'top34': {
    // Elevated view of the shutter wall with a bit of the front face.
    file: 'top34-clean.png',
    dir: [0.35, 1.0, 0.42],
    fov: 27.5,
    margin: 0.80,
    yBias: 0.01,
  },
};

// ---------------------------------------------------------------------------
// Binary / ASCII STL loading
// ---------------------------------------------------------------------------
function readSTL(name, dir) {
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

// ---------------------------------------------------------------------------
// Tiny vector helpers
// ---------------------------------------------------------------------------
const sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
const add = (a, b) => [a[0] + b[0], a[1] + b[1], a[2] + b[2]];
const mul = (a, s) => [a[0] * s, a[1] * s, a[2] * s];
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
const norm = (a) => { const l = Math.hypot(...a) || 1; return [a[0] / l, a[1] / l, a[2] / l]; };

// ---------------------------------------------------------------------------
// Scene assembly (rotated solid exterior without bezel / lens barrel)
// ---------------------------------------------------------------------------
let cachedScene = null;
function getScene() {
  if (cachedScene) return cachedScene;
  const parts = [];
  const min = [Infinity, Infinity, Infinity];
  const max = [-Infinity, -Infinity, -Infinity];
  const include = (name, dir, stlOff) => {
    const g = readSTL(name, dir);
    const verts = new Float32Array(g.verts.length);
    for (let i = 0; i < g.verts.length; i += 3) {
      const [wx, wy, wz] = stlToWorld([
        g.verts[i] + stlOff[0],
        g.verts[i + 1] + stlOff[1],
        g.verts[i + 2] + stlOff[2],
      ]);
      verts[i] = wx; verts[i + 1] = wy; verts[i + 2] = wz;
      if (wx < min[0]) min[0] = wx; if (wx > max[0]) max[0] = wx;
      if (wy < min[1]) min[1] = wy; if (wy > max[1]) max[1] = wy;
      if (wz < min[2]) min[2] = wz; if (wz > max[2]) max[2] = wz;
    }
    parts.push({ name, verts, off: [0, 0, 0], mat: M[name] });
  };
  for (const name of PARTS) {
    include(name, STL_DIR, LID_GROUP.has(name) ? [0, 0, 0.06] : [0, 0, 0]);
  }
  for (const name of SOLID_COMPONENTS) {
    include(name, OPEN_STL_DIR, [0, 0, 0]);
  }

  // body+lid bbox for ground shadow
  const smin = [Infinity, Infinity, Infinity];
  const smax = [-Infinity, -Infinity, -Infinity];
  for (const p of parts) {
    if (p.name !== 'body' && p.name !== 'lid') continue;
    for (let i = 0; i < p.verts.length; i += 3) {
      for (let k = 0; k < 3; k++) {
        const v = p.verts[i + k];
        if (v < smin[k]) smin[k] = v;
        if (v > smax[k]) smax[k] = v;
      }
    }
  }

  cachedScene = { parts, bbox: { min, max }, shadowBbox: { min: smin, max: smax } };
  return cachedScene;
}

// ---------------------------------------------------------------------------
// Camera
// ---------------------------------------------------------------------------
function makeCamera(dir, bbox, fov = 24, margin = 0.78, yBias = 0) {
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

  for (let i = 0; i < 8; i++) {
    build();
    let minX = Infinity, maxX = -Infinity, minY = Infinity, maxY = -Infinity;
    for (const c of corners) {
      const p = projectNDC(c);
      if (p[0] < minX) minX = p[0]; if (p[0] > maxX) maxX = p[0];
      if (p[1] < minY) minY = p[1]; if (p[1] > maxY) maxY = p[1];
    }
    const spanX = (maxX - minX) / 2;
    const spanY = (maxY - minY) / 2;
    const f = Math.max(spanX, spanY) / margin;
    dist *= Math.max(0.55, Math.min(1.8, f));
    // Re-center look target so the projected silhouette sits centered in frame
    // (positive yBias lifts the subject slightly upward to balance ground shadow).
    const aspect = RW / RH;
    const ty = Math.tan((fov * Math.PI / 180) / 2);
    const shiftX = ((minX + maxX) / 2) * dist * ty * aspect;
    const shiftY = ((minY + maxY) / 2 - yBias) * dist * ty;
    center[0] += right[0] * shiftX + up[0] * shiftY;
    center[1] += right[1] * shiftX + up[1] * shiftY;
    center[2] += right[2] * shiftX + up[2] * shiftY;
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
// Shading (exact 3-light rig & tone curve from cad/render_zbuf_v6.cjs)
// ---------------------------------------------------------------------------
const LIGHTS = [
  { d: norm([-0.55, 0.82, 0.72]), c: [1.00, 0.955, 0.885], i: 0.98 },
  { d: norm([0.82, 0.28, 0.45]),  c: [0.82, 0.900, 1.00],  i: 0.38 },
  { d: norm([0.10, 0.45, -0.90]), c: [0.78, 0.865, 1.00],  i: 0.30 },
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

  scene.parts.forEach((part, partIndex) => {
    const { verts, off, mat } = part;
    const id = partIndex + 1;
    for (let t = 0; t < verts.length; t += 9) {
      const a = [verts[t], verts[t + 1], verts[t + 2]];
      const b = [verts[t + 3], verts[t + 4], verts[t + 5]];
      const c = [verts[t + 6], verts[t + 7], verts[t + 8]];

      let n = norm(cross(sub(b, a), sub(c, a)));
      const cen = [
        (a[0] + b[0] + c[0]) / 3 + off[0],
        (a[1] + b[1] + c[1]) / 3 + off[1],
        (a[2] + b[2] + c[2]) / 3 + off[2],
      ];
      const viewDir = norm(sub(cam.eye, cen));
      if (dot(n, viewDir) < 0) n = mul(n, -1);

      const pa = project(a, off), pb = project(b, off), pc = project(c, off);
      if (pa[2] < 1 || pb[2] < 1 || pc[2] < 1) continue;

      const ax = pa[0], ay = pa[1], bx = pb[0], by = pb[1], cx = pc[0], cy = pc[1];
      const area = (bx - ax) * (cy - ay) - (cx - ax) * (by - ay);
      if (Math.abs(area) < 1e-8) continue;

      const invA = 1 / pa[2], invB = 1 / pb[2], invC = 1 / pc[2];
      const rgb = shade(mat, n, viewDir);

      const minX = Math.max(0, Math.floor(Math.min(ax, bx, cx)));
      const maxX = Math.min(RW - 1, Math.ceil(Math.max(ax, bx, cx)));
      const minY = Math.max(0, Math.floor(Math.min(ay, by, cy)));
      const maxY = Math.min(RH - 1, Math.ceil(Math.max(ay, by, cy)));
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

  return { color, z, pid };
}

// ---------------------------------------------------------------------------
// Zero-dependency 8-bit RGB PNG encoder
// ---------------------------------------------------------------------------
const CRC_TABLE = (() => {
  const t = new Uint32Array(256);
  for (let n = 0; n < 256; n++) {
    let c = n;
    for (let k = 0; k < 8; k++) c = (c & 1) ? (0xedb88320 ^ (c >>> 1)) : (c >>> 1);
    t[n] = c >>> 0;
  }
  return t;
})();

function crc32(buf) {
  let c = 0xffffffff;
  for (let i = 0; i < buf.length; i++) c = CRC_TABLE[(c ^ buf[i]) & 0xff] ^ (c >>> 8);
  return (c ^ 0xffffffff) >>> 0;
}

function pngChunk(type, data) {
  const len = Buffer.alloc(4);
  len.writeUInt32BE(data.length, 0);
  const tb = Buffer.from(type, 'ascii');
  const crc = Buffer.alloc(4);
  crc.writeUInt32BE(crc32(Buffer.concat([tb, data])), 0);
  return Buffer.concat([len, tb, data, crc]);
}

function encodePNG(width, height, rgb) {
  const sig = Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]);
  const ihdr = Buffer.alloc(13);
  ihdr.writeUInt32BE(width, 0);
  ihdr.writeUInt32BE(height, 4);
  ihdr[8] = 8; // bit depth
  ihdr[9] = 2; // RGB
  const stride = width * 3;
  const raw = Buffer.alloc(height * (stride + 1));
  for (let y = 0; y < height; y++) {
    raw[y * (stride + 1)] = 0; // filter: None
    rgb.copy(raw, y * (stride + 1) + 1, y * stride, (y + 1) * stride);
  }
  const idat = zlib.deflateSync(raw, { level: 6 });
  return Buffer.concat([
    sig,
    pngChunk('IHDR', ihdr),
    pngChunk('IDAT', idat),
    pngChunk('IEND', Buffer.alloc(0)),
  ]);
}

// ---------------------------------------------------------------------------
// Composite (exact visual match to cad/render_zbuf_v6.cjs, zero native deps)
// ---------------------------------------------------------------------------
function computeShadowParams(cam, bbox) {
  const bottom = bbox.min[1];
  const s = OUT_W / RW;
  let minX = Infinity, maxX = -Infinity, maxY = -Infinity;
  for (const bx of [bbox.min[0], bbox.max[0]]) {
    for (const bz of [bbox.min[2], bbox.max[2]]) {
      const [px, py] = projectPoint(cam, [bx, bottom, bz]);
      if (px < minX) minX = px;
      if (px > maxX) maxX = px;
      if (py > maxY) maxY = py;
    }
  }
  const w = (maxX - minX) * 1.15 * s + 90;
  const h = Math.max(38, w * 0.13);
  return {
    cx: ((minX + maxX) / 2) * s,
    cy: maxY * s - h * 0.08,
    rx: w / 2,
    ry: h / 2,
  };
}

function renderView(name, outPathOverride) {
  const spec = VIEWS[name];
  if (!spec) {
    throw new Error(`Unknown view "${name}". Expected one of: ${Object.keys(VIEWS).join(', ')}`);
  }
  const outPath = outPathOverride || path.join(OUT_DIR, spec.file);
  fs.mkdirSync(path.dirname(outPath), { recursive: true });

  const scene = getScene();
  const cam = makeCamera(spec.dir, scene.bbox, spec.fov, spec.margin, spec.yBias || 0);
  const { color } = renderScene(scene, cam);
  const sh = computeShadowParams(cam, scene.shadowBbox);

  const rgb = Buffer.alloc(OUT_W * OUT_H * 3);
  const glowX = OUT_W * 0.58, glowY = GRAD_H * 0.40, glowR = OUT_W * 0.68;
  const vigX = OUT_W / 2, vigY = GRAD_H / 2, vigR0 = OUT_W * 0.35, vigR1 = OUT_W * 0.72;
  const invSamples = 1 / (SS * SS);

  for (let y = 0; y < OUT_H; y++) {
    const py = y + 0.5;
    // Vertical background gradient (#f8f5ee -> #efeae0 @ 0.52 -> #e5dfd3 @ 1.0 over GRAD_H)
    const gt = Math.min(1, py / GRAD_H);
    let br, bg, bb;
    if (gt <= 0.52) {
      const u = gt / 0.52;
      br = 248 + (239 - 248) * u;
      bg = 245 + (234 - 245) * u;
      bb = 238 + (224 - 238) * u;
    } else {
      const u = (gt - 0.52) / 0.48;
      br = 239 + (229 - 239) * u;
      bg = 234 + (223 - 234) * u;
      bb = 224 + (211 - 224) * u;
    }

    for (let x = 0; x < OUT_W; x++) {
      const px = x + 0.5;
      let r = br, g = bg, b = bb;

      // Soft radial glow behind subject
      const gd = Math.hypot(px - glowX, py - glowY) / glowR;
      if (gd < 1) {
        const ga = 0.45 * (1 - gd);
        r = r * (1 - ga) + 255 * ga;
        g = g * (1 - ga) + 255 * ga;
        b = b * (1 - ga) + 255 * ga;
      }

      // Ground shadow ellipse
      const su = Math.hypot((px - sh.cx) / sh.rx, (py - sh.cy) / sh.ry);
      if (su < 1) {
        const sa = su <= 0.5
          ? 0.28 + (0.15 - 0.28) * (su / 0.5)
          : 0.15 * (1 - (su - 0.5) / 0.5);
        r = r * (1 - sa) + 42 * sa;
        g = g * (1 - sa) + 36 * sa;
        b = b * (1 - sa) + 28 * sa;
      }

      // Box-filter downsample supersampled model buffer & composite premultiplied over bg
      let pr = 0, pg = 0, pb = 0, pa = 0;
      const sy0 = y * SS, sx0 = x * SS;
      for (let dy = 0; dy < SS; dy++) {
        let o = ((sy0 + dy) * RW + sx0) * 4;
        for (let dx = 0; dx < SS; dx++, o += 4) {
          const a = color[o + 3] / 255;
          if (a > 0) {
            pr += color[o] * a;
            pg += color[o + 1] * a;
            pb += color[o + 2] * a;
            pa += a;
          }
        }
      }
      if (pa > 0) {
        const avgA = pa * invSamples;
        r = r * (1 - avgA) + pr * invSamples;
        g = g * (1 - avgA) + pg * invSamples;
        b = b * (1 - avgA) + pb * invSamples;
      }

      // Subtle vignette
      const vd = Math.hypot(px - vigX, py - vigY);
      if (vd > vigR0) {
        const vt = Math.min(1, (vd - vigR0) / (vigR1 - vigR0));
        const va = 0.06 * vt;
        r = r * (1 - va) + 38 * va;
        g = g * (1 - va) + 32 * va;
        b = b * (1 - va) + 24 * va;
      }

      const dst = (y * OUT_W + x) * 3;
      rgb[dst] = Math.round(r);
      rgb[dst + 1] = Math.round(g);
      rgb[dst + 2] = Math.round(b);
    }
  }

  fs.writeFileSync(outPath, encodePNG(OUT_W, OUT_H, rgb));
  console.log(`wrote ${outPath} (${OUT_W}x${OUT_H}, dir=[${spec.dir.join(', ')}], fov=${spec.fov}, margin=${spec.margin})`);
  return outPath;
}

if (require.main === module) {
  const args = process.argv.slice(2);
  const targets = args.length > 0 ? args : Object.keys(VIEWS);
  for (const name of targets) {
    renderView(name);
  }
}

module.exports = { VIEWS, OUT_W, OUT_H, renderView };
