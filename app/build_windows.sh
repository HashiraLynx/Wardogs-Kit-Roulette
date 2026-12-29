#!/bin/bash
set -eu
cd "$(dirname "$0")"
out="$(realpath -m "${1:-../build/Wardogs_Kit_Roulette.exe}")"
mkdir -p "$(dirname "$out")"
temp="$(mktemp -d)"
trap 'rm -rf "$temp"' EXIT
python3 - "$temp" <<'PY'
import json,sys
from pathlib import Path
t=Path(sys.argv[1]); data=Path("catalog.csv").read_text()
(t/"catalog.c").write_text("const char builtin_catalog[] =\n"+"\n".join(json.dumps(line+"\n",ensure_ascii=True) for line in data.splitlines())+";\n")
PY
flags=(-mabi=ms -Os -fpie -ffreestanding -fno-builtin -fno-stack-protector -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-ident -fno-jump-tables -fno-tree-loop-distribute-patterns -I.)
for x in engine windows; do
 gcc "${flags[@]}" -c "$x.c" -o "$temp/$x.elf.o"
 python3 elf_to_coff.py "$temp/$x.elf.o" "$temp/$x.o"
done
gcc "${flags[@]}" -c "$temp/catalog.c" -o "$temp/catalog.elf.o"
python3 elf_to_coff.py "$temp/catalog.elf.o" "$temp/catalog.o"
# Generate temporary import libraries; these dummy DLLs are NEVER delivered.
# Only the named system DLL imports are used by the resulting executable.
python3 - "$temp" <<'PY'
from pathlib import Path
import sys
p=Path(sys.argv[1]); libs={
'kernel32':'GetModuleHandleA GetModuleFileNameA GetTickCount ExitProcess MoveFileExA DeleteFileA GlobalAlloc GlobalLock GlobalUnlock GlobalFree',
'user32':'GetSystemMetrics CreateWindowExA RegisterClassA LoadCursorA ShowWindow UpdateWindow GetMessageA TranslateMessage DispatchMessageA DefWindowProcA PostQuitMessage SendMessageA SetWindowTextA SetFocus MessageBoxA InvalidateRect GetWindowTextA EnableWindow GetClientRect FillRect FrameRect DrawTextA DrawFocusRect IsDialogMessageA MoveWindow ScreenToClient BeginPaint EndPaint OpenClipboard EmptyClipboard SetClipboardData CloseClipboard',
'gdi32':'CreateSolidBrush SetTextColor SetBkColor SetBkMode CreateFontA DeleteObject GetStockObject SelectObject CreatePen CreateCompatibleDC CreateCompatibleBitmap DeleteDC BitBlt RoundRect MoveToEx LineTo',
'shell32':'ShellExecuteA',
'comdlg32':'ChooseColorA',
'dwmapi':'DwmSetWindowAttribute',
'msvcrt':'fopen fread fwrite fclose sprintf strlen strcmp strncmp strcpy strcat memset memcpy'}
for lib,s in libs.items():
 names=s.split();(p/(lib+".def")).write_text("EXPORTS\n"+"\n".join(names)+"\n")
 (p/(lib+".c")).write_text("\n".join("void "+x+"(void){}" for x in names))
PY
for lib in kernel32 user32 gdi32 shell32 comdlg32 dwmapi msvcrt; do
 gcc "${flags[@]}" -c "$temp/$lib.c" -o "$temp/$lib.elf.o"
 python3 elf_to_coff.py "$temp/$lib.elf.o" "$temp/$lib.o"
 ld -mi386pep --dll --entry 0 --out-implib "$temp/lib$lib.a" -o "$temp/$lib.dll" "$temp/$lib.o" "$temp/$lib.def"
done
ld -mi386pep --subsystem windows --major-subsystem-version 6 --minor-subsystem-version 0 --entry start --image-base 0x140000000 --dynamicbase --nxcompat -s -o "$out" "$temp/windows.o" "$temp/engine.o" "$temp/catalog.o" -L"$temp" -luser32 -lgdi32 -lshell32 -lcomdlg32 -ldwmapi -lmsvcrt -lkernel32
file "$out"
