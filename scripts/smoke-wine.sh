#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 1 || $# -gt 2 ]]; then
    echo "Usage: $0 <game-directory> [--without-lib]" >&2
    exit 2
fi

game_dir=$(realpath -- "$1")
without_lib=false
if [[ $# -eq 2 ]]; then
    if [[ "$2" != "--without-lib" ]]; then
        echo "Usage: $0 <game-directory> [--without-lib]" >&2
        exit 2
    fi
    without_lib=true
fi

repo_root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
build_dir="$repo_root/build/Release"
prefix="$repo_root/build/smoke-prefix"
log_file="$repo_root/build/smoke-wine.log"
game_exe="$game_dir/Wow.exe"
dlls=(version.dll AwesomeWotlkLib.dll skia.dll)
for name in "${dlls[@]}"; do
    if [[ ! -f "$build_dir/$name" ]]; then
        echo "SMOKE FAIL: build artifact missing: $build_dir/$name" >&2
        exit 1
    fi
done
if [[ ! -f "$game_exe" ]]; then
    echo "SMOKE FAIL: Wow.exe not found in $game_dir" >&2
    exit 1
fi

backup_dir=$(mktemp -d "$repo_root/build/smoke-backup.XXXXXX")
backups_ready=false

fail() {
    echo "SMOKE FAIL: $1" >&2
    exit 1
}

restore_game_files() {
    local name
    if "$backups_ready"; then
        for name in "${dlls[@]}"; do
            if [[ -f "$backup_dir/$name" ]]; then
                cp -a -- "$backup_dir/$name" "$game_dir/$name"
            else
                rm -f -- "$game_dir/$name"
            fi
        done
    fi
    rm -f -- "$backup_dir/version.dll" \
        "$backup_dir/AwesomeWotlkLib.dll" "$backup_dir/skia.dll"
    rmdir -- "$backup_dir"
}
trap restore_game_files EXIT

for name in "${dlls[@]}"; do
    if [[ -e "$game_dir/$name" || -L "$game_dir/$name" ]]; then
        if [[ ! -f "$game_dir/$name" ]]; then
            fail "$game_dir/$name exists but is not a regular file"
        fi
        cp -a -- "$game_dir/$name" "$backup_dir/$name"
    fi
done
backups_ready=true

cp -- "$build_dir/version.dll" "$game_dir/version.dll"
if "$without_lib"; then
    rm -f -- "$game_dir/AwesomeWotlkLib.dll" "$game_dir/skia.dll"
else
    cp -- "$build_dir/AwesomeWotlkLib.dll" "$game_dir/AwesomeWotlkLib.dll"
    cp -- "$build_dir/skia.dll" "$game_dir/skia.dll"
fi

mkdir -p -- "$prefix"
find "$prefix/drive_c/users" -type f -iname evasion_log.txt -delete 2>/dev/null || true
set +e
(
    cd -- "$game_dir"
    WINEPREFIX="$prefix" \
        WINEDEBUG=+loaddll \
        WINEDLLOVERRIDES="version=n,b" \
        AWESOME_VERBOSE=1 \
        timeout 60 wine Wow.exe
) >"$log_file" 2>&1
wine_status=$?
set -e

if ! grep -qiE 'Loaded .*version\.dll.*: native' "$log_file"; then
    fail "Wine did not load version.dll as native; see $log_file"
fi

if "$without_lib"; then
    if [[ $wine_status -ne 124 ]]; then
        fail "Wow.exe exited before the 60-second timeout (status=$wine_status); see $log_file"
    fi
else
    for name in AwesomeWotlkLib.dll skia.dll; do
        if ! grep -qiE "Loaded .*$name.*: native" "$log_file"; then
            fail "Wine did not load $name as native; see $log_file"
        fi
    done

    attach_log=$(find "$prefix/drive_c/users" -type f -iname evasion_log.txt -print -quit 2>/dev/null || true)
    if [[ -z "$attach_log" ]] ||
       ! grep -Fq "OnAttach: Detour transaction committed (status=0)" "$attach_log"; then
        fail "OnAttach detour transaction was not confirmed in the Wine temp log"
    fi
fi

echo "SMOKE PASS"
