#pragma once

#include <stddef.h>

// Pure URL/path helpers for the static file server. Kept free of <FS.h> so the
// traversal rules can be unit tested on the host.

namespace questcam {

constexpr size_t kMaxStaticPathBytes = 96;

// Normalizes a decoded request URI into a static path:
//   "/"        -> "/index.html"
//   "/dir/"    -> "/dir/index.html"
//   "/a//b"    -> "/a/b"
// Returns false for anything containing "..", a backslash, a colon, a
// non-allowlisted byte, or a path longer than kMaxStaticPathBytes.
bool sanitizeStaticPath(const char* uri, char* out, size_t capacity);

// Content type for a static path; "application/octet-stream" when unknown.
const char* contentTypeForPath(const char* path);

// Human-readable auth mode for /api/networks/scan (WiFiAuthMode values).
const char* authModeName(unsigned int authMode);

}  // namespace questcam
