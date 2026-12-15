#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
PY_BIN=".venv/bin/python"
[ -x "$PY_BIN" ] || PY_BIN="python3"
"$PY_BIN" FPGA/run_zcu102_fpga_suite.py "$@"
echo "All outputs stored in: $(pwd)/FPGA/FPGA_result/"
