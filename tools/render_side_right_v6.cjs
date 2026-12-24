#!/usr/bin/env node
/* Software z-buffer renderer for the Case v6 shutter-wall close-up
 * (STL +X, rotated to top) without bezel / lens barrel.
 * Delegates to tools/render_v6_exteriors.cjs.
 *
 * Output: docs/quickstart/assets/renders/side-right-clean.png (1600x1040, no caption)
 */
const { renderView } = require('./render_v6_exteriors.cjs');

renderView('side-right', process.argv[2]);
