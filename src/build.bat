@echo off
rem build.bat help: 配布版の確認に使う観察用 DLL（訳を入れず、試験の仕掛けだけ。配布しない）
rem 引数なし: 配布版 ..\build\version.dll ／ build.bat test: 試験版 ..\build\test\version.dll（配布しない）
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
set O=..\build\release
set OUT=..\build\version.dll
set DEF=
if "%1"=="test" (
  set O=..\build\test
  set OUT=..\build\test\version.dll
  set DEF=/DTDJP_TEST
)
if "%1"=="help" (
  set O=..\build\help
  set OUT=..\build\help\tdjp_help.dll
  set DEF=/DTDJP_TEST /DTDJP_HELP
)
if not exist %O% mkdir %O%
rc /nologo %DEF% /fo %O%\tdjp.res tdjp.rc || exit /b 1
set MH=minhook\src\hook.c minhook\src\buffer.c minhook\src\trampoline.c minhook\src\hde\hde64.c
cl /nologo /utf-8 /O2 /MT /W3 /MP /LD /D_CRT_SECURE_NO_WARNINGS /Iminhook\include %DEF% /Fo%O%\ proxy.c main.c il2.c game.c test.c %MH% %O%\tdjp.res /Fe%OUT% /link /DEF:version.def kernel32.lib user32.lib gdi32.lib dxguid.lib || exit /b 1
