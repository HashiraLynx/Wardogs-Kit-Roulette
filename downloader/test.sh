#!/bin/bash
set -eu
cd "$(dirname "$0")"
temp="$(mktemp -d)"
trap 'rm -rf "$temp"' EXIT
gcc -O2 -Wall -Wextra -Wno-misleading-indentation -fshort-wchar -ffunction-sections -fdata-sections test_downloader.c release.c -Wl,--gc-sections -lcrypto -o "$temp/test"
"$temp/test"
