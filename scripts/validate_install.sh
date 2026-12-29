#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
exec python3 scripts/validate_install.py --build "${1:-build-vision}"
