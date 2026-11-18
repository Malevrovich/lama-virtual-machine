#!/usr/bin/env bash
set -euo pipefail
shopt -s nullglob

examples_dir="$1"
output_dir="$2"

command -v lamac >/dev/null || {
  echo "lamac not found; run the bytecode tests inside the Lama devcontainer." >&2
  exit 1
}

sources=("$examples_dir"/*/*.lama)
if (( ${#sources[@]} == 0 )); then
  echo "No Lama examples found in $examples_dir." >&2
  exit 1
fi

mkdir -p -- "$(dirname -- "$output_dir")"
staging_dir="$(mktemp -d -- "$output_dir.XXXXXX")"
trap 'rm -rf -- "$staging_dir"' EXIT

for source in "${sources[@]}"; do
  relative="${source#"$examples_dir"/}"
  case_dir="$staging_dir/${relative%/*}"
  source_name="${relative##*/}"

  echo "Compiling $relative"
  mkdir -p -- "$case_dir"
  cp -- "$source" "$case_dir/$source_name"
  (cd -- "$case_dir" && lamac -b "./$source_name")
  rm -- "$case_dir/$source_name"
  test -f "$case_dir/${source_name%.lama}.bc"
done

rm -rf -- "$output_dir"
mv -- "$staging_dir" "$output_dir"
