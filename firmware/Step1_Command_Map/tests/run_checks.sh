#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
g++ -std=c++11 -Wall -Wextra -Werror tests/model_test.cpp -o "$build/model"
"$build/model"
for role in 0 1 2; do
 g++ -std=c++11 -Wall -Wextra -Wno-unused-function -Wno-unused-variable -Itests/stubs -DDEVICE_ROLE="$role" -fsyntax-only -x c++ CommandMap/CommandMap.ino
 echo "PASS role $role syntax against host API stubs (not Arduino board compile)"
done
g++ -std=c++11 -Itests/stubs tests/robot_test.cpp -o "$build/robot"
"$build/robot"
python3 - <<'PY'
from pathlib import Path
import re, subprocess
s=Path('CommandMap/Dashboard.h').read_text();js=re.search(r'<script>(.*?)</script>',s,re.S).group(1)
subprocess.run(['node','--check','-'],input=js,text=True,check=True)
print('PASS dashboard JavaScript syntax')
PY
