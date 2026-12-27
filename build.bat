@echo off
rem Builds ddraw.dll (32-bit) with Visual Studio 2022.
setlocal
for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
call "%VS%\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist build mkdir build
if not exist build\imgui.obj cl /nologo /c /MP /utf-8 /std:c++17 /EHsc /MT /O2 /DNDEBUG /Ivendor\include /Ivendor\include\imgui /Fobuild\ vendor\include\imgui\imgui.cpp vendor\include\imgui\imgui_draw.cpp vendor\include\imgui\imgui_tables.cpp vendor\include\imgui\imgui_widgets.cpp vendor\include\imgui\imgui_impl_opengl3.cpp || exit /b 1
rc /nologo /fo build\h3hd.res src\h3hd.rc || exit /b 1
cl /nologo /c /MP /utf-8 /std:c++17 /EHsc /MT /W3 /wd4244 /wd4267 /wd4305 /wd4996 /O2 /DNDEBUG /Zi /Ivendor\include /Ivendor\include\imgui /Fobuild\ /Fdbuild\ src\*.cpp || exit /b 1
if not exist build\test mkdir build\test
del /q build\objs.txt 2>nul
for %%f in (src\*.cpp) do if not %%~nf==test echo build\%%~nf.obj>>build\objs.txt
for %%f in (imgui imgui_draw imgui_tables imgui_widgets imgui_impl_opengl3) do echo build\%%f.obj>>build\objs.txt
set LINK_IT=link /nologo /DLL @build\objs.txt build\h3hd.res /DEF:src\ddraw.def /DEBUG /RELEASE /OPT:REF /OPT:ICF vendor\lib\glew32s.lib opengl32.lib user32.lib gdi32.lib winmm.lib ole32.lib dxguid.lib
rem the players' one, and the same with the test tool in it (tools\h3.py starts that one)
%LINK_IT% /OUT:build\ddraw.dll || exit /b 1
%LINK_IT% build\test.obj /OUT:build\test\ddraw.dll || exit /b 1
echo built build\ddraw.dll
