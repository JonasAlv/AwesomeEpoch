#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 1 ]]; then
    echo "Usage: $0 <build-directory>" >&2
    exit 2
fi

build_dir=$1
library="$build_dir/AwesomeWotlkLib.dll"

fail() {
    echo "FAIL: $1" >&2
    exit 1
}

is_pe32_i386_dll() {
    local description
    description=$(file "$1")
    [[ "$description" == *"PE32"* && "$description" == *"(DLL)"* ]] &&
        grep -qE 'Intel (i386|80386)' <<<"$description"
}

if [[ ! -f "$library" ]]; then
    fail "AwesomeWotlkLib.dll missing"
fi

if ! is_pe32_i386_dll "$library"; then
    fail "AwesomeWotlkLib.dll is not a PE32 i386 DLL"
fi

headers=$(llvm-objdump -p "$library")
if ! grep -qiE 'DLL Name: skia\.dll' <<<"$headers"; then
    fail "AwesomeWotlkLib.dll does not import skia.dll"
fi
if grep -qiE 'DLL Name: (MSVCR[^[:space:]]*|VCRUNTIME[^[:space:]]*)' <<<"$headers"; then
    fail "AwesomeWotlkLib.dll imports a dynamic MSVC CRT"
fi
if [[ ! -f "$build_dir/skia.dll" ]]; then
    fail "skia.dll missing"
fi

if [[ -f "$build_dir/version.dll" ]]; then
    if ! is_pe32_i386_dll "$build_dir/version.dll"; then
        fail "version.dll is not a PE32 i386 DLL"
    fi

    proxy_headers=$(llvm-objdump -p "$build_dir/version.dll")
    expected_exports=(
        GetFileVersionInfoA
        GetFileVersionInfoByHandle
        GetFileVersionInfoExA
        GetFileVersionInfoExW
        GetFileVersionInfoSizeA
        GetFileVersionInfoSizeExA
        GetFileVersionInfoSizeExW
        GetFileVersionInfoSizeW
        GetFileVersionInfoW
        VerFindFileA
        VerFindFileW
        VerInstallFileA
        VerInstallFileW
        VerLanguageNameA
        VerLanguageNameW
        VerQueryValueA
        VerQueryValueW
    )
    export_count=$(grep -cE '^[[:space:]]+[0-9]+[[:space:]]+0x[[:xdigit:]]+[[:space:]]+[[:alnum:]_]+$' <<<"$proxy_headers" || true)
    if [[ "$export_count" -ne "${#expected_exports[@]}" ]]; then
        fail "version.dll exports $export_count names, expected ${#expected_exports[@]}"
    fi
    for symbol in "${expected_exports[@]}"; do
        if ! grep -Eq "^[[:space:]]+[0-9]+[[:space:]]+0x[[:xdigit:]]+[[:space:]]+$symbol$" <<<"$proxy_headers"; then
            fail "version.dll missing export $symbol"
        fi
    done
    proxy_imports=$(sed -n '/^The Import Tables:/,/^Export Table:/p' <<<"$proxy_headers")
    if grep -qiE 'DLL Name: (version\.dll|AwesomeWotlkLib\.dll|skia\.dll)' <<<"$proxy_imports"; then
        fail "version.dll has an unexpected static import"
    fi
fi

echo "PASS"
