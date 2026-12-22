# The Misaligned World (어긋난 세계) - 플러그인 로더 제거 (원본 SDL2.dll 복원)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$game = Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $here))
if (-not (Test-Path (Join-Path $game '_windows\win64\Darkest.exe'))) {
    $game = Read-Host '게임 폴더 경로(_windows 가 들어 있는 폴더)를 붙여 넣어 주세요'
}
if (Get-Process -Name 'Darkest' -ErrorAction SilentlyContinue) { throw '다키스트 던전을 먼저 종료해 주세요.' }
$win64 = Join-Path $game '_windows\win64'
$orig = Join-Path $win64 'SDL2_orig.dll'
if (-not (Test-Path $orig)) { Write-Host '설치된 로더가 없습니다.'; exit }
Copy-Item $orig (Join-Path $win64 'SDL2.dll') -Force
Remove-Item $orig -Force
Write-Host '원본 SDL2.dll 로 되돌렸습니다. (DD Preset Tools 같은 다른 DLL 모드도 함께 꺼집니다)'
