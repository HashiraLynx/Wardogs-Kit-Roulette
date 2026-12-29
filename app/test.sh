#!/bin/bash
set -eu
cd "$(dirname "$0")"
temp="$(mktemp -d)"
trap 'rm -rf "$temp"' EXIT
gcc -O2 -Wall -Wextra engine.c test_engine.c -o "$temp/engine_test"
"$temp/engine_test"
gcc -O2 -Wall -Wextra engine.c test_presets.c -o "$temp/preset_test"
"$temp/preset_test"
python3 - "$temp" <<'PY'
import json,sys
from pathlib import Path
p=Path(sys.argv[1])
s=Path("catalog.csv").read_text()
(p/"catalog.c").write_text("const char builtin_catalog[] =\n"+"\n".join(json.dumps(x+"\n",ensure_ascii=True) for x in s.splitlines())+";\n")
PY
gcc -O2 -Wall -Wextra engine.c test_ui_logic.c "$temp/catalog.c" -o "$temp/ui_test"
"$temp/ui_test"
