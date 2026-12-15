#!/usr/bin/env bash
# Run the room actor editor from anywhere.
set -euo pipefail
here="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
exec python3 "$here/server.py" "$@"
