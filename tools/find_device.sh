#!/usr/bin/env bash
# Locate the Quest Camera on the LAN and set QUESTCAM_URL for the device suite.
#
# One command to run the tests:
#   ./tools/find_device.sh run                          # -> pytest tests/device -q
#   ./tools/find_device.sh run --allow-destructive      # extra args pass through
#
# Just discover and export the URL into your shell:
#   source tools/find_device.sh
#   echo "$QUESTCAM_URL"
#
# Resolution order:
#   1. $QUESTCAM_URL, if already set (use --force to re-discover)
#   2. resolve questcam.local (mDNS) to its IP  ->  http://<ip>
#   3. fall back to http://questcam.local when no IP can be found

set -uo pipefail

HOST="${QUESTCAM_HOST:-questcam.local}"
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

# True (0) when executed directly; false (1) when sourced.
if [[ "${BASH_SOURCE[0]}" == "${0}" ]]; then SOURCED=0; else SOURCED=1; fi

# Resolve questcam.local to an IPv4 address without hanging.
# (ping resolves through the system mDNS resolver and exits on its own.)
resolve_ip() {
  local out ip
  out="$(ping -c 1 -t 2 "$HOST" 2>/dev/null)" || return 1
  ip="$(printf '%s\n' "$out" \
    | sed -nE 's/.*\(([0-9]{1,3}(\.[0-9]{1,3}){3})\).*/\1/p' \
    | head -1)"
  [[ -n "$ip" ]] && printf '%s' "$ip"
}

force=0
if [[ "${1:-}" == "--force" ]]; then force=1; shift; fi

URL="${QUESTCAM_URL:-}"
if [[ -n "$URL" && "$force" -eq 0 ]]; then
  echo "questcam: using existing QUESTCAM_URL=$URL" >&2
elif IP="$(resolve_ip)"; then
  URL="http://$IP"
  echo "questcam: found device at $IP -> $URL" >&2
else
  URL="http://$HOST"
  echo "questcam: no IP found; falling back to $URL" >&2
fi

export QUESTCAM_URL="$URL"

if [[ "${1:-}" == "run" ]]; then
  shift
  PYT="$ROOT/.venv/bin/pytest"
  if [[ ! -x "$PYT" ]]; then
    PYT="$(command -v pytest)" || {
      echo "questcam: pytest not found (activate .venv or install pytest)" >&2
      [[ "$SOURCED" -eq 0 ]] && exit 1 || return 1
    }
  fi
  if [[ "$SOURCED" -eq 0 ]]; then
    exec "$PYT" tests/device -q --device-url "$URL" "$@"
  fi
  "$PYT" tests/device -q --device-url "$URL" "$@"
  return 0
fi

echo "$URL"
