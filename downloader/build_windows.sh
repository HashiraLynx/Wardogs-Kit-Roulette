#!/bin/bash
set -eu
cd "$(dirname "$0")"
out="$(realpath -m "${1:-../release_assets/Wardogs_Kit_Downloader.exe}")"
mkdir -p "$(dirname "$out")"
temp="$(mktemp -d)"
trap 'rm -rf "$temp"' EXIT
flags=(-mabi=ms -fshort-wchar -Os -fpie -ffreestanding -fno-builtin -fno-stack-protector -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-ident -fno-jump-tables -fno-tree-loop-distribute-patterns -I.)
for x in release downloader; do
 gcc "${flags[@]}" -c "$x.c" -o "$temp/$x.elf.o"
 python3 ../app/elf_to_coff.py "$temp/$x.elf.o" "$temp/$x.o"
done
python3 - "$temp" <<'PY'
from pathlib import Path
import sys
p=Path(sys.argv[1]); libs={
'kernel32':'GetModuleHandleA GetEnvironmentVariableA GetFullPathNameA GetFileAttributesA GetLastError GetTempFileNameA CreateDirectoryA MoveFileExA DeleteFileA CloseHandle CreateFileA WriteFile FlushFileBuffers CreateThread CreateToolhelp32Snapshot Process32First Process32Next ExitProcess',
'user32':'GetSystemMetrics CreateWindowExA RegisterClassA LoadCursorA ShowWindow UpdateWindow GetMessageA TranslateMessage IsDialogMessageA DispatchMessageA DefWindowProcA SendMessageA PostQuitMessage PostMessageA EnableWindow SetWindowTextA GetWindowTextA MessageBoxA InvalidateRect FillRect DrawTextA BeginPaint EndPaint',
'gdi32':'CreateSolidBrush CreateFontA SelectObject DeleteObject SetBkMode SetTextColor SetBkColor',
'shell32':'ShellExecuteA','comdlg32':'GetOpenFileNameA',
'winhttp':'WinHttpOpen WinHttpConnect WinHttpOpenRequest WinHttpSetTimeouts WinHttpSendRequest WinHttpReceiveResponse WinHttpQueryHeaders WinHttpReadData WinHttpCloseHandle',
'bcrypt':'BCryptOpenAlgorithmProvider BCryptHash BCryptCloseAlgorithmProvider',
'msvcrt':'fopen fread fwrite fclose ferror sprintf strlen strcmp strncmp strstr strcpy strcat memset memcpy malloc free'}
for lib,s in libs.items():
 names=s.split();(p/(lib+".def")).write_text("EXPORTS\n"+"\n".join(names)+"\n")
 (p/(lib+".c")).write_text("\n".join("void "+x+"(void){}" for x in names))
PY
for lib in kernel32 user32 gdi32 shell32 comdlg32 winhttp bcrypt msvcrt; do
 gcc "${flags[@]}" -c "$temp/$lib.c" -o "$temp/$lib.elf.o"
 python3 ../app/elf_to_coff.py "$temp/$lib.elf.o" "$temp/$lib.o"
 ld -mi386pep --dll --entry 0 --out-implib "$temp/lib$lib.a" -o "$temp/$lib.dll" "$temp/$lib.o" "$temp/$lib.def"
done
ld -mi386pep --subsystem windows --major-subsystem-version 6 --minor-subsystem-version 0 --entry start --image-base 0x140000000 --dynamicbase --nxcompat -s -o "$out" "$temp/downloader.o" "$temp/release.o" -L"$temp" -luser32 -lgdi32 -lshell32 -lcomdlg32 -lwinhttp -lbcrypt -lmsvcrt -lkernel32
file "$out"
