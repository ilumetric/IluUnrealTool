#!/bin/bash
# Run a Python script inside the editor (PythonScriptingTools.execute_python, UE 5.9+) and print the decoded result.
# The script may use top-level await and calls tools with `await call_tool('<Toolset>.<Tool>', **args)`;
# the value of its final expression is printed. `print` goes to the Output Log (LogPython), not here.
# Выполнить Python-скрипт в редакторе (PythonScriptingTools.execute_python, UE 5.9+) и напечатать результат.
# В скрипте доступен await на верхнем уровне, инструменты зовутся через `await call_tool('<Toolset>.<Tool>', **args)`;
# печатается значение последнего выражения скрипта. `print` уходит в Output Log (LogPython), не сюда.
#
# usage: run.sh <script.py>
set -euo pipefail

if [ $# -lt 1 ]; then
	echo "usage: run.sh <script.py>" >&2
	exit 2
fi

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ARGS="$(mktemp)"
trap 'rm -f "$ARGS"' EXIT

python - "$1" "$ARGS" <<'PY'
import json,sys
json.dump({'script':{'content':open(sys.argv[1],encoding='utf-8').read(),'language':'Python'}},open(sys.argv[2],'w',encoding='utf-8'))
PY

"$HERE/mcp.sh" editor_toolset.toolsets.python_scripting.PythonScriptingTools execute_python "$ARGS" < /dev/null | python -c "
import sys,json
t=sys.stdin.read(); t=t[t.find('{'):]
try:
    x=json.loads(t)['result']['content'][0]['text']
    try:
        x=json.loads(x)['returnValue']
        if not isinstance(x,str): x=json.dumps(x,indent=1,ensure_ascii=False)
    except Exception: pass
    print(x)
except Exception as e: print('RAW',t[:2000])
"
