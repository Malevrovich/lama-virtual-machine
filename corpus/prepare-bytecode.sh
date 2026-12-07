#!/usr/bin/env bash
set -euo pipefail
shopt -s nullglob globstar

corpus_dir="$1"
output_dir="$2"

command -v lamac >/dev/null || {
  echo "lamac not found; run the bytecode tests inside the Lama devcontainer." >&2
  exit 1
}

sources=("$corpus_dir"/examples/**/*.lama "$corpus_dir"/lama/cases/**/*.lama)
if (( ${#sources[@]} == 0 )); then
  echo "No Lama sources found in $corpus_dir." >&2
  exit 1
fi

mkdir -p -- "$(dirname -- "$output_dir")"
staging_dir="$(mktemp -d -- "$output_dir.XXXXXX")"
trap 'rm -rf -- "$staging_dir"' EXIT

for source in "${sources[@]}"; do
  relative="${source#"$corpus_dir"/}"
  case_dir="$staging_dir/${relative%/*}"
  mkdir -p -- "$case_dir"
  cp -- "$source" "$case_dir/"
done

# Each list names the library modules whose interfaces are needed, in import order.
for interfaces in "$corpus_dir"/lama/cases/**/interfaces.txt; do
  relative="${interfaces#"$corpus_dir"/}"
  case_dir="$staging_dir/${relative%/*}"
  while IFS= read -r module; do
    echo "Compiling interface ${relative%/*}/$module"
    (cd -- "$case_dir" && lamac -c -I . "./$module")
    rm -- "$case_dir/${module%.lama}.o" "$case_dir/${module%.lama}.s"
  done < "$interfaces"
done

for source in "${sources[@]}"; do
  relative="${source#"$corpus_dir"/}"
  case_dir="$staging_dir/${relative%/*}"
  source_name="${relative##*/}"

  echo "Compiling $relative"
  (cd -- "$case_dir" && lamac -b -I . "./$source_name")
  rm -- "$case_dir/$source_name"
  test -f "$case_dir/${source_name%.lama}.bc"
done

for interface in "$staging_dir"/lama/cases/**/*.i; do
  rm -- "$interface"
done

for bytecode in "$corpus_dir"/bytecode/*.bc; do
  relative="${bytecode#"$corpus_dir"/}"
  mkdir -p -- "$staging_dir/${relative%/*}"
  cp -- "$bytecode" "$staging_dir/$relative"
done

rm -rf -- "$output_dir"
mv -- "$staging_dir" "$output_dir"
