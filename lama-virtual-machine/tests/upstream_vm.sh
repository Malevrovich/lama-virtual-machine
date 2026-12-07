#!/usr/bin/env bash
set -euo pipefail
shopt -s nullglob

# Expose the modules from each upstream -I directory beside the main .bc.
while [[ "${1:-}" == -I ]]; do
  library_dir="$(realpath -- "$2")"
  for library in "$library_dir"/*.bc; do
    filename="${library##*/}"
    if [[ ! -e "$filename" ]]; then
      ln -s -- "$library" "$filename"
    fi
  done
  shift 2
done

exec "$LAMA_VM" "$@"
