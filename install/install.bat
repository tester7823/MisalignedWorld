@echo off
chcp 65001 >nul
setlocal EnableExtensions
rem ============================================================
rem  The Misaligned World - plugin loader install (Windows batch only, no PowerShell)
rem  What it does: in <game>\_windows\win64 it renames the game's SDL2.dll to SDL2_orig.dll
rem  and copies the loader SDL2.dll from this folder in its place. Nothing else is changed.
rem  The loader forwards every SDL call to SDL2_orig.dll and loads mods\*\dd_plugins\*.dll.
rem  Source: https://github.com/tester7823/MisalignedWorld
rem ============================================================
set "HERE=%~dp0"
for %%I in ("%HERE%..\..\..") do set "GAME=%%~fI"
set "W64=%GAME%\_windows\win64"
set "SDL=%W64%\SDL2.dll"
set "ORIG=%W64%\SDL2_orig.dll"
set "NEW=%HERE%SDL2.dll"
set "LOG=%W64%\hb_install.log"

if not exist "%W64%\Darkest.exe" (
  echo [ERROR] Darkest.exe not found: "%W64%"
  echo         Put the HazyBorder folder in DarkestDungeon\mods\ and run this again.
  echo [오류] 게임 폴더를 찾지 못했습니다. HazyBorder 폴더를 DarkestDungeon\mods\ 안에 넣고 다시 실행해 주세요.
  goto :end
)
tasklist /FI "IMAGENAME eq Darkest.exe" 2>nul | find /I "Darkest.exe" >nul && (
  echo [ERROR] Close Darkest Dungeon first. / 다키스트 던전을 먼저 종료해 주세요.
  goto :end
)
echo Game folder / 게임 폴더: %GAME%

if not exist "%SDL%" goto :nosdl
findstr /M /C:"DDPLUG_OnFrame" "%SDL%" >nul && goto :isloader
findstr /M /C:"SDL2_orig" "%SDL%" >nul && goto :othermod
findstr /M /C:"SDL_GL_SwapWindow" "%SDL%" >nul || goto :othermod
for %%A in ("%SDL%") do if %%~zA LSS 1000000 goto :othermod

rem --- game's original SDL2.dll: keep it as SDL2_orig.dll, put the loader in its place
copy /Y "%SDL%" "%ORIG%" >nul || goto :copyfail
copy /Y "%NEW%" "%SDL%" >nul || goto :copyfail
call :note "Original SDL2.dll kept as SDL2_orig.dll, plugin loader installed."
echo 원본 SDL2.dll 을 SDL2_orig.dll 로 보관하고 플러그인 로더를 설치했습니다.
goto :done

:isloader
fc /B "%SDL%" "%NEW%" >nul && (
  call :note "Plugin loader is already installed."
  echo 플러그인 로더가 이미 설치되어 있습니다.
  goto :done
)
call :note "Another plugin loader (e.g. DD Preset Tools) is already installed - kept as is. It loads this mod's plugins too."
echo 다른 플러그인 로더(DD Preset Tools 등)가 이미 있어 그대로 둡니다. 이 모드 플러그인도 그 로더로 불러와집니다.
goto :done

:othermod
call :note "SDL2.dll from another mod found - install stopped so that mod is not broken. (MW-E07)"
echo 다른 모드가 넣은 SDL2.dll 이 있어 설치를 멈췄습니다. 그 모드를 지우거나 스팀 '게임 파일 무결성 검사' 후 다시 실행해 주세요. (MW-E07)
goto :end

:nosdl
if not exist "%ORIG%" (
  echo [ERROR] SDL2.dll and SDL2_orig.dll are both missing. Verify game files in Steam, then run this again.
  echo [오류] SDL2.dll 과 SDL2_orig.dll 이 모두 없습니다. 스팀에서 게임 파일 무결성 검사 후 다시 실행해 주세요.
  goto :end
)
copy /Y "%NEW%" "%SDL%" >nul || goto :copyfail
call :note "Plugin loader installed (original already in SDL2_orig.dll)."
echo 플러그인 로더를 설치했습니다.
goto :done

:copyfail
echo [ERROR] Could not copy the file. If the game is in Program Files, right-click install.bat and choose "Run as administrator".
echo [오류] 파일을 복사하지 못했습니다. install.bat 을 오른쪽 클릭해 '관리자 권한으로 실행' 해 주세요.
goto :end

:done
echo.
echo Done. Start the game and enable "The Misaligned World" in the mod list.
echo 완료. 게임을 켜고 모드 목록에서 The Misaligned World 를 켜 주세요.
echo Run this again after a game update or "Verify integrity of game files".
echo 게임 업데이트나 파일 검사 후에는 한 번 더 실행해 주세요.
:end
echo.
pause
exit /b

:note
echo %~1
>>"%LOG%" echo [%date% %time%] %~1
exit /b
