#!/usr/bin/env bash
# Format every C/C++ source in the repo with .clang-format, three passes, since one pass
# does not always settle (aligned comments can move again after a line rewraps).
# Uses $CLANG_FORMAT, else clang-format on PATH, else the copy bundled with the VS Code
# C/C++ extension. Runs on Windows from Git Bash.
set -euo pipefail
cd "$(dirname "$0")"

cf="${CLANG_FORMAT:-$(command -v clang-format || true)}"
if [[ -z "$cf" ]]; then
  cf="$(ls -d "$HOME"/.vscode*/extensions/ms-vscode.cpptools-*/LLVM/bin/clang-format{,.exe} 2>/dev/null |
    sort -V | tail -n 1 || true)"
fi
if [[ -z "$cf" || ! -x "$cf" ]]; then
  echo "clang-format not found: install it or set CLANG_FORMAT" >&2
  exit 1
fi

# Tracked and new files, skipping whatever .gitignore skips (.pio and the like).
mapfile -t files < <(git ls-files --cached --others --exclude-standard -- \
  '*.c' '*.cpp' '*.h' '*.hpp')
if [[ ${#files[@]} -eq 0 ]]; then
  echo "no C/C++ files found"
  exit 0
fi

for pass in 1 2 3; do
  "$cf" -i --style=file "${files[@]}"
done
echo "formatted ${#files[@]} files with $cf"
