#!/usr/bin/env python3
"""Composite the exact 1-bit OLED screen art onto the Case v6 rear render.

Maps ``docs/quickstart/assets/screens/quest-q005.png`` (1024x512, 8x 128x64
Adafruit GFX art) into the recessed OLED active area of
``docs/quickstart/assets/renders/back34-clean.png`` (1600x1040), producing
``docs/quickstart/assets/renders/back34-lit.png``.

Pure Python + Pillow (no numpy required). Run from the repository root:

    .venv/bin/python tools/composite_lit_screen.py
"""

from __future__ import annotations

import argparse
from pathlib import Path
from typing import Iterable, Sequence

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_BASE = ROOT / "docs" / "quickstart" / "assets" / "renders" / "back34-clean.png"
DEFAULT_SCREEN = ROOT / "docs" / "quickstart" / "assets" / "screens" / "quest-q005.png"
DEFAULT_OUT = ROOT / "docs" / "quickstart" / "assets" / "renders" / "back34-lit.png"

# Exact Case v6 OLED palette from tools/render_quickstart.py / quest-q005.png.
GLASS_BG = (11, 20, 33)  # #0B1421
PIXEL_FG = (244, 239, 228)  # #F4EFE4

# Case v6 physical OLED aperture and JMD0.96 active area (mm) in the landscape
# rear 3/4 view (+X up / shutter on top):
#   horizontal (u, STL +Y, 128 px axis): 23.5 mm window, 21.74 mm active
#   vertical   (v, STL -X,  64 px axis): 16.5 mm window, 10.86 mm active
OLED_WIN_W_MM = 23.5
OLED_WIN_H_MM = 16.5
OLED_ACT_W_MM = 21.74
OLED_ACT_H_MM = 10.86

# Exact projected quads (TL, TR, BR, BL) from tools/render_back34_v6.cjs
# (dir=[-0.36, 0.44, -1.0], fov=26, margin=0.78, ndcOffsetY=0.03, 1600x1040).
# Outer back-face cutout at STL Z = 0.0 mm.
OUTER_QUAD: list[tuple[float, float]] = [
    (775.412, 302.222),  # TL (outer face)
    (1018.805, 328.004),  # TR (outer face)
    (1012.235, 497.140),  # BR (outer face)
    (776.126, 466.388),  # BL (outer face)
]

# Full unclipped inner-plane quad at the recessed pocket step (STL Z = 1.15 mm).
INNER_PLANE_QUAD: list[tuple[float, float]] = [
    (779.662, 298.855),  # TL (behind outer top wall, on inner left edge)
    (1022.020, 324.390),  # TR (behind outer top-right wall)
    (1015.384, 492.834),  # BR (behind outer right wall, on inner bottom edge)
    (780.249, 462.367),  # BL (visible inner corner)
]

# Visible recessed cavity quad (TL, TR, BR, BL): exact 2D intersection of
# OUTER_QUAD and INNER_PLANE_QUAD, preserving the visible left and bottom
# inner shell bevel walls while clipping to the outer top and right edges.
CAVITY_QUAD: list[tuple[float, float]] = [
    (779.676, 302.674),  # TL (inner left x outer top)
    (1018.805, 328.004),  # TR (outer right x outer top)
    (1012.417, 492.449),  # BR (outer right x inner bottom)
    (780.249, 462.367),  # BL (inner left x inner bottom)
]


def solve_linear_system(a: list[list[float]], b: list[float]) -> list[float]:
    """Solve Ax = b using Gaussian elimination with partial pivoting."""
    n = len(b)
    mat = [row[:] + [rhs] for row, rhs in zip(a, b)]
    for col in range(n):
        pivot = max(range(col, n), key=lambda r: abs(mat[r][col]))
        if abs(mat[pivot][col]) < 1e-12:
            raise ValueError("Singular matrix in perspective solve")
        mat[col], mat[pivot] = mat[pivot], mat[col]
        piv_val = mat[col][col]
        for j in range(col, n + 1):
            mat[col][j] /= piv_val
        for r in range(n):
            if r != col:
                factor = mat[r][col]
                for j in range(col, n + 1):
                    mat[r][j] -= factor * mat[col][j]
    return [mat[i][n] for i in range(n)]


def find_perspective_coeffs(
    dst_pts: Sequence[tuple[float, float]],
    src_pts: Sequence[tuple[float, float]],
) -> tuple[float, ...]:
    """Return 8 Pillow PERSPECTIVE coefficients mapping dst (x, y) -> src (X, Y)."""
    matrix: list[list[float]] = []
    rhs: list[float] = []
    for (x, y), (X, Y) in zip(dst_pts, src_pts):
        matrix.append([x, y, 1.0, 0.0, 0.0, 0.0, -X * x, -X * y])
        rhs.append(X)
        matrix.append([0.0, 0.0, 0.0, x, y, 1.0, -Y * x, -Y * y])
        rhs.append(Y)
    return tuple(solve_linear_system(matrix, rhs))


def apply_homography(
    coeffs: Sequence[float], pt: tuple[float, float]
) -> tuple[float, float]:
    """Evaluate a projective transform (a..h, with i=1) at (x, y)."""
    a, b, c, d, e, f, g, h = coeffs
    x, y = pt
    w = g * x + h * y + 1.0
    return ((a * x + b * y + c) / w, (d * x + e * y + f) / w)


def compute_active_quad(
    plane_quad: Sequence[tuple[float, float]] = INNER_PLANE_QUAD,
) -> list[tuple[float, float]]:
    """Return the perspective quad (TL, TR, BR, BL) of the OLED active area."""
    unit = [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)]
    u2img = find_perspective_coeffs(unit, plane_quad)

    du = (OLED_WIN_W_MM - OLED_ACT_W_MM) / (2.0 * OLED_WIN_W_MM)
    dv = (OLED_WIN_H_MM - OLED_ACT_H_MM) / (2.0 * OLED_WIN_H_MM)
    uv_corners = [
        (du, dv),
        (1.0 - du, dv),
        (1.0 - du, 1.0 - dv),
        (du, 1.0 - dv),
    ]
    return [apply_homography(u2img, uv) for uv in uv_corners]


def scale_pts(
    pts: Iterable[tuple[float, float]], scale: float, ox: float = 0.0, oy: float = 0.0
) -> list[tuple[float, float]]:
    return [((x - ox) * scale, (y - oy) * scale) for x, y in pts]


def composite_lit_screen(
    base_path: Path = DEFAULT_BASE,
    screen_path: Path = DEFAULT_SCREEN,
    out_path: Path = DEFAULT_OUT,
    zoom_path: Path | None = None,
    supersample: int = 4,
    rotation: int = 0,
) -> dict[str, object]:
    """Composite the 1-bit screen art into the recessed OLED window."""
    base = Image.open(base_path).convert("RGB")
    screen = Image.open(screen_path).convert("RGB")

    # In the landscape rear 3/4 view (+X up, shutter on top-right), the OLED
    # active area is horizontal (128 px along 21.74 mm, 64 px along 10.86 mm),
    # so rotation=0 maps quest-q005.png directly right-side-up left-to-right.
    if rotation == 90:
        art = screen.transpose(Image.Transpose.ROTATE_90)
    elif rotation == 270:
        art = screen.transpose(Image.Transpose.ROTATE_270)
    elif rotation == 0:
        art = screen
    elif rotation == 180:
        art = screen.transpose(Image.Transpose.ROTATE_180)
    else:
        raise ValueError(f"Unsupported rotation: {rotation}")

    active_quad = compute_active_quad(INNER_PLANE_QUAD)

    # Work inside a tight bounding box around the cavity at supersample resolution
    # so the cavity edge is anti-aliased and the 1-bit pixel grid stays crisp.
    xs = [p[0] for p in CAVITY_QUAD]
    ys = [p[1] for p in CAVITY_QUAD]
    x0 = max(0, int(min(xs)) - 8)
    y0 = max(0, int(min(ys)) - 8)
    x1 = min(base.width, int(max(xs)) + 9)
    y1 = min(base.height, int(max(ys)) + 9)
    roi_w, roi_h = x1 - x0, y1 - y0
    ss_w, ss_h = roi_w * supersample, roi_h * supersample

    # 1. Start with the dark OLED glass fill across the ROI.
    glass_ss = Image.new("RGB", (ss_w, ss_h), GLASS_BG)

    # 2. Warp the rotated 1-bit screen art onto the exact active-area quad using
    #    NEAREST inside the supersampled buffer to preserve crisp 1-bit pixels.
    aw, ah = art.size
    src_art_quad = [(0.0, 0.0), (float(aw), 0.0), (float(aw), float(ah)), (0.0, float(ah))]
    dst_art_ss = scale_pts(active_quad, supersample, x0, y0)
    coeffs = find_perspective_coeffs(dst_art_ss, src_art_quad)
    warped_ss = art.transform(
        (ss_w, ss_h),
        Image.Transform.PERSPECTIVE,
        coeffs,
        resample=Image.Resampling.NEAREST,
        fillcolor=GLASS_BG,
    )

    # Paste warped art strictly inside the active-area polygon mask.
    art_mask_ss = Image.new("L", (ss_w, ss_h), 0)
    ImageDraw.Draw(art_mask_ss).polygon(dst_art_ss, fill=255)
    glass_ss.paste(warped_ss, (0, 0), art_mask_ss)

    # 3. Clip to the visible recessed cavity polygon (preserving the left and
    #    bottom printed shell bevel walls and the outer top/right cutout edges).
    cav_mask_ss = Image.new("L", (ss_w, ss_h), 0)
    cav_ss = scale_pts(CAVITY_QUAD, supersample, x0, y0)
    ImageDraw.Draw(cav_mask_ss).polygon(cav_ss, fill=255)

    # Downsample to 1x using BOX so each output pixel averages its subpixel grid
    # cleanly without haloing or muddy blur.
    if supersample > 1:
        glass_roi = glass_ss.resize((roi_w, roi_h), Image.Resampling.BOX)
        cav_mask = cav_mask_ss.resize((roi_w, roi_h), Image.Resampling.BOX)
    else:
        glass_roi = glass_ss
        cav_mask = cav_mask_ss

    out = base.copy()
    out.paste(glass_roi, (x0, y0), cav_mask)

    out_path.parent.mkdir(parents=True, exist_ok=True)
    out.save(out_path, optimize=True)

    if zoom_path is not None:
        oxs = [p[0] for p in OUTER_QUAD]
        oys = [p[1] for p in OUTER_QUAD]
        pad = 44
        crop = out.crop((
            max(0, int(min(oxs)) - pad),
            max(0, int(min(oys)) - pad),
            min(out.width, int(max(oxs)) + pad),
            min(out.height, int(max(oys)) + pad),
        ))
        crop.save(zoom_path)

    return {
        "out_path": str(out_path),
        "size": out.size,
        "rotation_ccw_deg": rotation,
        "outer_quad": OUTER_QUAD,
        "cavity_quad": CAVITY_QUAD,
        "inner_plane_quad": INNER_PLANE_QUAD,
        "active_quad": [(round(x, 2), round(y, 2)) for x, y in active_quad],
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--base", type=Path, default=DEFAULT_BASE)
    parser.add_argument("--screen", type=Path, default=DEFAULT_SCREEN)
    parser.add_argument("--out", type=Path, default=DEFAULT_OUT)
    parser.add_argument("--zoom", type=Path, default=None)
    parser.add_argument("--supersample", type=int, default=4)
    parser.add_argument("--rotation", type=int, default=0, choices=(0, 90, 180, 270))
    args = parser.parse_args()

    info = composite_lit_screen(
        base_path=args.base,
        screen_path=args.screen,
        out_path=args.out,
        zoom_path=args.zoom,
        supersample=args.supersample,
        rotation=args.rotation,
    )
    print(f"Wrote {info['out_path']} ({info['size'][0]}x{info['size'][1]})")
    print(f"Rotation: {info['rotation_ccw_deg']} deg CCW")
    print(f"Cavity quad (TL, TR, BR, BL): {info['cavity_quad']}")
    print(f"Active quad (TL, TR, BR, BL): {info['active_quad']}")


if __name__ == "__main__":
    main()
