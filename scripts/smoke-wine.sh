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
attach_log="$game_dir/evasion_log.txt"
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
        if [[ -f "$backup_dir/evasion_log.txt" ]]; then
            cp -a -- "$backup_dir/evasion_log.txt" "$attach_log"
        else
            rm -f -- "$attach_log"
        fi
    fi
    rm -f -- "$backup_dir/version.dll" \
        "$backup_dir/AwesomeWotlkLib.dll" "$backup_dir/skia.dll" \
        "$backup_dir/evasion_log.txt"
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
if [[ -e "$attach_log" || -L "$attach_log" ]]; then
    if [[ ! -f "$attach_log" ]]; then
        fail "$attach_log exists but is not a regular file"
    fi
    cp -a -- "$attach_log" "$backup_dir/evasion_log.txt"
fi
backups_ready=true

cp -- "$build_dir/version.dll" "$game_dir/version.dll"
if "$without_lib"; then
    rm -f -- "$game_dir/AwesomeWotlkLib.dll" "$game_dir/skia.dll"
else
    cp -- "$build_dir/AwesomeWotlkLib.dll" "$game_dir/AwesomeWotlkLib.dll"
    cp -- "$build_dir/skia.dll" "$game_dir/skia.dll"
fi

mkdir -p -- "$prefix"
rm -f -- "$attach_log"
set +e
(
    cd -- "$game_dir"
    WINEPREFIX="$prefix" \
        WINEDEBUG=+loaddll \
        WINEDLLOVERRIDES="version=n,b" \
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

    if [[ ! -f "$attach_log" ]] ||
       ! grep -Fq "OnAttach: Detour transaction committed (status=0)" "$attach_log"; then
        fail "OnAttach detour transaction was not confirmed in $attach_log"
    fi
    if ! grep -Fq "AttachThread: OnAttach completed" "$attach_log"; then
        fail "AttachThread did not complete successfully; see $attach_log"
    fi
    if grep -Fq "AttachThread: EXCEPTION CAUGHT" "$attach_log"; then
        fail "AttachThread caught an exception; see $attach_log"
    fi
    if ! grep -Eq "CVars_Initialize_hk: processed=|ensureCustomCVarsRegistered: total=" "$attach_log"; then
        fail "Custom CVar registration was not confirmed in $attach_log"
    fi
fi

echo "SMOKE PASS"
