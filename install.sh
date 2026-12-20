#!/usr/bin/env bash
# Linux installation wizard for ToDo-ist: builds from source and installs for the current user.
# Run it from the project folder:  ./install.sh
set -euo pipefail

cd "$(dirname "$0")"

echo "=== ToDo-ist installer (v0.1-alphapancake) ==="
echo

missing=()
for tool in cmake c++ git; do
    command -v "$tool" >/dev/null 2>&1 || missing+=("$tool")
done
if [ ${#missing[@]} -ne 0 ]; then
    echo "Missing tools: ${missing[*]}"
    echo "On Ubuntu/Debian:  sudo apt install build-essential cmake git"
    exit 1
fi

read -r -p "Install to which prefix? The program goes in <prefix>/bin [$HOME/.local]: " prefix
prefix="${prefix:-$HOME/.local}"
prefix="${prefix/#\~/$HOME}"

echo
echo "ToDo-ist will be installed to: $prefix/bin/todoist"
echo "Your tasks will live in:       $HOME/.todoist"
read -r -p "Continue? [Y/n] " answer
case "$answer" in
    [nN]*) echo "Cancelled."; exit 0 ;;
esac

echo
echo "--- Building (the first build downloads the nlohmann/json library) ---"
cmake -S . -B build-linux -DCMAKE_BUILD_TYPE=Release
cmake --build build-linux
cmake --install build-linux --prefix "$prefix"

# Starter task list. Existing tasks are never overwritten.
if [ ! -f "$HOME/.todoist/config.json" ]; then
    mkdir -p "$HOME/.todoist/jobs"
    cp installer/data/config.json "$HOME/.todoist/config.json"
    [ -f "$HOME/.todoist/jobs/default.json" ] || cp installer/data/jobs/default.json "$HOME/.todoist/jobs/default.json"
    echo "Created a fresh task list in $HOME/.todoist"
else
    echo "Kept your existing tasks in $HOME/.todoist"
fi

echo
echo "=== Done! ==="
case ":$PATH:" in
    *":$prefix/bin:"*) echo "Type 'todoist -h' to get started." ;;
    *) echo "Note: $prefix/bin is not on your PATH yet. Add this line to ~/.bashrc, then open a new terminal:"
       echo "    export PATH=\"$prefix/bin:\$PATH\""
       echo "Then type 'todoist -h' to get started." ;;
esac
echo "To uninstall: rm \"$prefix/bin/todoist\"   (your tasks in ~/.todoist stay)"
