# The Misaligned World (어긋난 세계) - 플러그인 로더 설치
# 게임 폴더 _windows\win64 의 SDL2.dll 을 SDL2_orig.dll 로 보관하고, 플러그인 로더 SDL2.dll 을 넣습니다.
# 로더는 mods\*\dd_plugins\*.dll 과 창작마당 모드의 dd_plugins\*.dll 을 자동으로 불러옵니다.
# (DD Preset Tools 의 dd_preset_tools.dll 도 그대로 불러옵니다.)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path

function Test-Proxy($path) {
    if (-not (Test-Path $path)) { return $false }
    $t = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($path))
    return $t.Contains('SDL2_orig')
}
function Test-PluginLoader($path) {
    if (-not (Test-Path $path)) { return $false }
    $t = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($path))
    return $t.Contains('DDPLUG_OnFrame')
}
function Test-Game($g) { return ($g -and (Test-Path (Join-Path $g '_windows\win64\Darkest.exe'))) }

function Find-Game {
    # 1) 이 모드가 mods 폴더 안에 있을 때: <게임>\mods\HazyBorder\install
    $g = Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $here))
    if (Test-Game $g) { return $g }
    # 2) 스팀 라이브러리에서 찾기 (창작마당 구독일 때)
    $roots = @()
    foreach ($k in 'HKCU:\Software\Valve\Steam', 'HKLM:\SOFTWARE\WOW6432Node\Valve\Steam', 'HKLM:\SOFTWARE\Valve\Steam') {
        try { $p = Get-ItemProperty $k -ErrorAction Stop; if ($p.SteamPath) { $roots += $p.SteamPath }; if ($p.InstallPath) { $roots += $p.InstallPath } } catch {}
    }
    $libs = @()
    foreach ($r in ($roots | Select-Object -Unique)) {
        $r = $r -replace '/', '\'
        $libs += $r
        $vdf = Join-Path $r 'steamapps\libraryfolders.vdf'
        if (Test-Path $vdf) { foreach ($m in [regex]::Matches((Get-Content $vdf -Raw), '"path"\s+"([^"]+)"')) { $libs += ($m.Groups[1].Value -replace '\\\\', '\') } }
    }
    foreach ($l in ($libs | Select-Object -Unique)) {
        $g = Join-Path $l 'steamapps\common\DarkestDungeon'
        if (Test-Game $g) { return $g }
    }
    return $null
}

$game = Find-Game
if (-not $game) { $game = Read-Host '다키스트 던전 폴더를 찾지 못했습니다. 게임 폴더 경로(_windows 가 들어 있는 폴더)를 붙여 넣어 주세요' }
if (-not (Test-Game $game)) { throw "Darkest.exe 를 찾지 못했습니다: $game" }
Write-Host "게임 폴더: $game"
if (Get-Process -Name 'Darkest' -ErrorAction SilentlyContinue) { throw '다키스트 던전을 먼저 종료해 주세요.' }

$win64 = Join-Path $game '_windows\win64'
$sdl = Join-Path $win64 'SDL2.dll'
$orig = Join-Path $win64 'SDL2_orig.dll'
$new = Join-Path $here 'SDL2.dll'
$logf = Join-Path $win64 'hb_install.log'
function Note($m) { Write-Host $m; try { Add-Content -Path $logf -Value ("[" + (Get-Date).ToString('yyyy-MM-dd HH:mm:ss') + "] " + $m) -Encoding UTF8 } catch {} }

# 2026-12-21 다른 모드와 꼬이지 않게:
#  - 같은 계열 로더(DD Preset Tools / 어긋난 세계)는 '알려진 로더 목록'에서 더 옛날 것일 때만 새 것으로 바꿈.
#    목록에 없는 로더(다른 모드가 넣은 더 새 로더일 수 있음)는 그대로 둠 → 서로 덮어써서 옛날 로더로 돌아가는 일 방지.
#  - 우리 로더가 아닌 다른 모드의 SDL2.dll(가짜 SDL2)이 있으면 덮어쓰지 않고 멈춤 → 그 모드가 망가지는 일 방지.
#  - 바꾸기 전에 지금 파일을 SDL2_loader_backup.dll 로 보관.
#  알려진 로더 sha256 (오래된 것 -> 새 것 순서). 로더를 새로 만들면 맨 끝에 추가할 것.
$KNOWN = @(
    '0617574C9CF946EFBB85EB6DF6AEE3A509BDC786D8FBE2AFEBC31266DE0DF06D'
)
function Test-RealSdl($path) {
    # 게임 원본 SDL2: SDL 함수가 진짜로 들어 있고(크기 1MB 이상) 다른 SDL2 를 불러오지 않음
    if (-not (Test-Path $path)) { return $false }
    $b = [IO.File]::ReadAllBytes($path)
    $t = [Text.Encoding]::ASCII.GetString($b)
    return ($b.Length -gt 1000000 -and -not $t.Contains('SDL2_orig') -and $t.Contains('SDL_GL_SwapWindow'))
}
$newHash = (Get-FileHash $new).Hash
$newIdx = [array]::IndexOf($KNOWN, $newHash)

if (Test-PluginLoader $sdl) {
    $curHash = (Get-FileHash $sdl).Hash
    $curIdx = [array]::IndexOf($KNOWN, $curHash)
    if ($curHash -eq $newHash) { Note '플러그인 로더가 이미 설치되어 있습니다.' }
    elseif ($curIdx -ge 0 -and $newIdx -gt $curIdx) {
        Copy-Item $sdl (Join-Path $win64 'SDL2_loader_backup.dll') -Force
        Copy-Item $new $sdl -Force
        Note '플러그인 로더를 새 버전으로 바꿨습니다. (예전 로더는 SDL2_loader_backup.dll)'
    }
    else { Note '이미 다른(더 새것일 수 있는) 플러그인 로더가 설치되어 있어 그대로 둡니다. 어긋난 세계 플러그인도 이 로더로 불러와집니다.' }
} elseif (Test-RealSdl $sdl) {
    # 게임 원본 SDL2.dll (새로 설치했거나, 게임 업데이트/파일 검사로 원래대로 돌아간 경우)
    Copy-Item $sdl $orig -Force
    Note '원본 SDL2.dll 을 SDL2_orig.dll 로 보관했습니다.'
    Copy-Item $new $sdl -Force
    Note '플러그인 로더를 설치했습니다.'
} elseif (Test-Path $sdl) {
    Note '다른 모드가 넣은 SDL2.dll 이 있어 설치를 멈췄습니다 (덮어쓰면 그 모드가 망가짐).'
    Note '그 모드를 먼저 제거하거나, 스팀에서 게임 파일 무결성 검사로 원본 SDL2.dll 을 되돌린 뒤 다시 실행해 주세요. (진단 코드 MW-E07)'
    exit 1
} else {
    if (-not (Test-Path $orig)) { throw 'SDL2.dll 과 SDL2_orig.dll 이 모두 없습니다. 스팀에서 게임 파일 무결성 검사 후 다시 실행해 주세요.' }
    Copy-Item $new $sdl -Force
    Note '플러그인 로더를 설치했습니다. (원본은 이미 SDL2_orig.dll 에 있음)'
}
if (-not (Test-RealSdl $orig)) { Note '주의: SDL2_orig.dll 이 게임 원본이 아닌 것 같습니다. 게임이 안 켜지면 스팀 파일 검사 후 다시 실행해 주세요.' }
Write-Host ''
Write-Host '완료. 게임을 켜고 모드 목록(파란 망치)에서 The Misaligned World 를 켜 주세요.'
Write-Host '게임 업데이트나 파일 검사 후에는 이 설치를 한 번 더 실행해 주세요.'
