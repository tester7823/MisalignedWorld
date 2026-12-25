@echo off
chcp 65001 >nul
setlocal EnableExtensions
rem The Misaligned World - remove the plugin loader (puts the game's original SDL2.dll back). Windows batch only.
set "HERE=%~dp0"
for %%I in ("%HERE%..\..\..") do set "GAME=%%~fI"
set "W64=%GAME%\_windows\win64"
if not exist "%W64%\Darkest.exe" (
  echo [ERROR] Darkest.exe not found: "%W64%"
  echo [오류] 게임 폴더를 찾지 못했습니다.
  goto :end
)
tasklist /FI "IMAGENAME eq Darkest.exe" 2>nul | find /I "Darkest.exe" >nul && (
  echo [ERROR] Close Darkest Dungeon first. / 다키스트 던전을 먼저 종료해 주세요.
  goto :end
)
if not exist "%W64%\SDL2_orig.dll" (
  echo No loader installed. / 설치된 로더가 없습니다.
  goto :end
)
copy /Y "%W64%\SDL2_orig.dll" "%W64%\SDL2.dll" >nul || (
  echo [ERROR] Could not copy. Try "Run as administrator". / 복사 실패 - 관리자 권한으로 실행해 주세요.
  goto :end
)
del /F "%W64%\SDL2_orig.dll"
echo Original SDL2.dll restored. Other DLL mods such as DD Preset Tools are turned off too.
echo 원본 SDL2.dll 로 되돌렸습니다. (DD Preset Tools 같은 다른 DLL 모드도 함께 꺼집니다)
:end
echo.
pause
