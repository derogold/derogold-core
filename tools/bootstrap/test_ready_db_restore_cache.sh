#!/usr/bin/env bash
set -euo pipefail

script=${1:-"$(cd "$(dirname "$0")" && pwd)/derogold-ready-db-restore"}
version=ready-floor-db-h2999561-v1
root=$(mktemp -d)
trap 'rm -rf -- "$root"' EXIT

mkdir -p "$root/fakebin"
cat > "$root/fakebin/curl" <<'CURL'
#!/usr/bin/env bash
exit 1
CURL
chmod 755 "$root/fakebin/curl"

run_restore() {
  local destination=$1 stdout=$2 stderr=$3
  set +e
  PATH="$root/fakebin:$PATH" "$script" "$destination" >"$stdout" 2>"$stderr"
  local status=$?
  set -e
  printf '%s' "$status"
}

# An interrupted run leaves this owned cache behind. The next run must accept
# it and reach the download attempt rather than failing with EEXIST.
parent="$root/resume"
cache="$parent/.derogold-ready-db-cache-$version"
mkdir -p "$cache"
printf 'partial' > "$cache/example.partial"
status=$(run_restore "$parent/node" "$root/resume.out" "$root/resume.err")
[ "$status" -ne 0 ]
grep -q 'failed to download or verify' "$root/resume.err"
[ -d "$cache" ]
[ "$(stat -c %a "$cache")" = 700 ]
[ ! -e "$parent/node" ]
if find "$parent" -maxdepth 1 -name '.node.ready-stage.*' | grep -q .; then
  echo 'staging directory leaked after failed restore' >&2
  exit 1
fi

# A symlink at the persistent cache path must fail before any download.
parent="$root/symlink"
mkdir -p "$parent/elsewhere"
ln -s "$parent/elsewhere" "$parent/.derogold-ready-db-cache-$version"
status=$(run_restore "$parent/node" "$root/symlink.out" "$root/symlink.err")
[ "$status" -eq 1 ]
grep -q 'refusing unsafe ready-DB cache path' "$root/symlink.err"
[ ! -e "$parent/node" ]

printf 'PASS ready-DB cache resume and unsafe-path refusal\n'
