#!/usr/bin/env bash
# UCRT64: repair an existing development runtime or stage a clean release.
set -euo pipefail
[[ "${MSYSTEM:-}" == UCRT64 ]] || { echo 'Run in MSYS2 UCRT64.' >&2; exit 1; }
[[ $# == 2 ]] || { echo 'Usage: bundle-windows-runtime.sh EXE DESTINATION' >&2; exit 1; }
root="$(cd "$(dirname "$0")/.." && pwd)"
exe="$(realpath "$1")"; dest="$(realpath "$2")"
private=""
if [[ -n "${LOCALAPPDATA:-}" ]]; then private="$(cygpath -u "$LOCALAPPDATA")/Eleeveon/Runtime/Python314/python.exe"; fi
if [[ -n "$private" && -x "$private" ]]; then PY=("$private")
elif command -v python3 >/dev/null 2>&1; then PY=(python3)
elif command -v python >/dev/null 2>&1; then PY=(python)
elif command -v py >/dev/null 2>&1; then PY=(py -3)
else echo 'Python 3 is required for runtime packaging. Run Install-EleeveonHub.cmd or install Python 3.' >&2; exit 1; fi
objdump=/ucrt64/bin/objdump.exe
[[ -x "$objdump" ]] || { echo 'UCRT64 objdump is missing (install mingw-w64-ucrt-x86_64-binutils).' >&2; exit 1; }
system="$(cygpath -u "${SYSTEMROOT:-C:\\Windows}")/System32"
"${PY[@]}" "$root/scripts/windows_runtime.py" "$exe" "$dest" --objdump "$objdump" --system "$system" --search /ucrt64/bin
