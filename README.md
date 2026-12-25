# The Misaligned World (어긋난 세계)

A Darkest Dungeon (1) mod that adds a second map beyond the fog: **The Misaligned World**, with its own dungeons,
monsters, bosses, trinkets and a wandering smith.

- **Download:** the mod zip is on the **[Releases](https://github.com/tester7823/MisalignedWorld/releases)** page.
- **This repository:** the source code of every plugin DLL the mod uses (`plugins/`) and the install batch files (`install/`),
  so anyone can check what the DLL files do.

[한국어 설명은 아래에 있습니다 ↓](#어긋난-세계-한국어)

---

## Install

1. Close the game.
2. Download `MisalignedWorld_vX.Y.zip` from [Releases](https://github.com/tester7823/MisalignedWorld/releases) and unzip it.
3. Put the `HazyBorder` folder (**keep this folder name**) into `DarkestDungeon\mods\`
   (e.g. `C:\Program Files (x86)\Steam\steamapps\common\DarkestDungeon\mods\HazyBorder`).
4. Run `mods\HazyBorder\install\install.bat` once. It installs the small plugin loader
   (the game's `SDL2.dll` is kept as `SDL2_orig.dll` and the loader `SDL2.dll` is put in its place).
5. Start the game and enable **The Misaligned World** in the mod list. **A new estate is recommended.**

- 64-bit Steam version of the game only.
- Run `install.bat` again after a game update or "Verify integrity of game files".
- Some antivirus programs may flag the DLL files — see [About antivirus warnings](#about-antivirus-warnings).

### Update
Replace the `HazyBorder` folder with the new one (overwrite, or delete it and copy the new one).

### Uninstall
Run `mods\HazyBorder\install\uninstall.bat` (restores the original `SDL2.dll`), then delete the `HazyBorder` folder.

## Save data (important)

Besides the game's normal save files, the mod creates its own save folder **inside your Darkest Dungeon folder**:

```
DarkestDungeon\MisalignedWorld_save\
    hb_relics.txt        the smith's special trinket storage (shared by all estates)
    hb_smith_unlock.txt  which estates have unlocked the wandering smith
```

- This folder is **outside the mod folder**, so updating or reinstalling the mod does not erase it.
- Uninstalling the mod does **not** delete it either. Delete the folder yourself if you want a clean start.
- Back up this folder together with your game saves if you want to keep your progress.

## How to play

1. **The Ancestor's Manor** — after enabling the mod, a new story expedition appears on the expedition map. Finish it.
2. **The rift** — a town event then reveals the entrance to **The Misaligned World** on the map.
   Select it and press **Prepare for Expedition**: you cross to the parchment map of The Misaligned World right away (no provisioning).
   Selecting the return entrance on that map and pressing Prepare for Expedition takes you back to the normal map.
3. **The Forgotten Kingdom** — clear the Apprentice story map first. After that, the Kingdom's other expeditions
   (Apprentice to Champion, short / medium / long) and the boss story maps
   (Gate Captain → Confessor → The King in Yellow) become available.
4. **Rewards** — Kingdom trinkets (new rarity *Forgotten Kingdom*), and after defeating **The King in Yellow**
   a special item that is kept in `MisalignedWorld_save` and can be carried into new estates
   (it is placed in your inventory at the start of the Old Road). The wandering smith (button under the Blacksmith)
   lets you customise it.

Problems: please open an [issue](https://github.com/tester7823/MisalignedWorld/issues) and attach
`DarkestDungeon\_windows\win64\hazy_border.log` and `hb_trinkets.log`.

## About antivirus warnings
The mod needs features the game cannot do with data files alone, so it ships small plugin DLLs.
Some antivirus programs may warn about them. They are not malware — this is exactly what each part does:

| File | What it does | Why an antivirus might warn |
|---|---|---|
| `install\SDL2.dll` | Plugin loader. `install.bat` copies it to `<game>\_windows\win64` and keeps the game's own `SDL2.dll` as `SDL2_orig.dll`. It forwards every call to the original and loads `mods\*\dd_plugins\*.dll`. | Replacing a DLL is a common modding method, but it looks like "DLL hijacking". |
| `dd_plugins\*.dll` | The mod's features. They patch the game's code in memory while it runs (new skills, effects, UI). | Changing another program's code in memory is also what cheats/malware do. |
| `install\install.bat`, `uninstall.bat` | Plain Windows batch files (no PowerShell). They only copy/rename `SDL2.dll` inside `<game>\_windows\win64`. Open them in Notepad to check. | Scripts downloaded from the internet get a Windows warning. |

- The DLLs do **not** use the internet and do **not** start other programs. Their only imports are `KERNEL32` (plus the C runtime / OpenGL / SDL for `hazy_border.dll` and the loader).
- Files the mod writes: logs in `<game>\_windows\win64` and the save folder `<game>\MisalignedWorld_save`. Outside the game folder it only **reads** the game's own save folder (Steam `userdata` or `Documents\Darkest`) to tell estates apart.
- The SHA-256 of every DLL is listed on each release page, so you can check your files are the released ones. You can also upload the zip to [VirusTotal](https://www.virustotal.com) yourself.
- If your antivirus removes a DLL, restore it and add the `DarkestDungeon` folder as an exception, or build the DLLs yourself from `plugins/`.

## How the plugins are loaded
The game cannot load code from the `mods` folder by itself. `install/install.bat` keeps the game's
`SDL2.dll` as `SDL2_orig.dll` and puts a small proxy loader `SDL2.dll` in its place.
The loader forwards all SDL calls to the original and loads every `mods\*\dd_plugins\*.dll`.
It is the same loader used by **DD Preset Tools**: https://github.com/tester7823/DD-Preset-Tools
`install/uninstall.bat` restores the original `SDL2.dll`.

## Plugins
The DLL file names inside the mod keep their original internal names (changing them would break existing saves and settings).

| Folder | DLL in the mod | What it does |
|---|---|---|
| `plugins/core` | hazy_border.dll | Second parchment map, switching between the maps from the entrance expeditions, fog, sounds, logging |
| `plugins/trinkets` | hb_trinkets.dll | New trinket rarity and trinket effects, King in Yellow boss behaviour, the wandering smith's relic window, save folder |
| `plugins/rules` | hb_rules.dll | Quest rules (no week advance, summon follow-up effects, transform effects) |
| `plugins/music` | hb_music.dll | Replaces battle music / narration events with .ogg files from `dd_plugins\music` |
| `plugins/sound_layer` | hb_sfxlayer.dll | Plays extra .ogg sounds on top of original sound events |
| `plugins/castle_textures` | hb_castletex.dll | Picks Kingdom corridor/room art by quest difficulty |
| `plugins/confessor` | hb_confessor.dll | Confessor boss: 'Prayer' hits 2 random heroes |
| `plugins/wound` | hb_wound.dll | 'Wound' status: extra damage per stack |
| `plugins/iron_wall` | hb_ironwall.dll | 'Iron Wall' monsters stay in rank 4 and block movement |
| `plugins/monster_tray` / `fog_tray` | hb_montray.dll / hb_fogtray.dll | Status tray icons for monsters / fog |
| `plugins/quirks` | hb_zquirks.dll | Helpers for the mod's quirks |
| `plugins/dungeon_xp` | hb_dxp.dll | Random Kingdom quests give no dungeon XP |
| `plugins/quit_guard` | hb_quitguard.dll | Logs and ends a hang when the game window is closed |

Build notes are in each folder (`BUILD*.txt`, `build_hb.sh`). The C plugins are built with llvm-mingw
(x86_64-w64-mingw32), freestanding, linked against an import library made from `kernel32.def`.
Memory addresses are for the 64-bit Steam build of Darkest.exe.
The released `hazy_border.dll` is the same build as the development one, with only the mod-title string it looks for changed to `The Misaligned ` (see `ModOn()` in `plugins/core/hazy.cpp`).
Most code comments are in Korean.

## Credits
- Battle music "Lost Place4" by PeriTune (http://peritune.com/) — CC BY 4.0
- Battle music "Epic Battle (Loop)" by FSCM Productions (https://fscmproductions.bandcamp.com) — CC BY 4.0
- Darkest Dungeon © Red Hook Studios. Some art is based on or edited from the original game art.
- Some background and item images were generated with AI (Google Gemini) and then edited by hand to match the original art style.

---

# 어긋난 세계 (한국어)

다키스트 던전 1편 모드입니다. 안개 너머의 두 번째 지도 **어긋난 세계**와 새 던전·적·보스·장신구·떠돌이 대장장이를 추가합니다.

- **내려받기:** 모드 zip 은 **[Releases](https://github.com/tester7823/MisalignedWorld/releases)** 페이지에 있습니다.
- **이 저장소:** 모드가 쓰는 플러그인 DLL 의 소스(`plugins/`)와 설치 배치 파일(`install/`)입니다. DLL 이 무엇을 하는지 누구나 확인할 수 있습니다.

## 설치 방법

1. 게임을 끕니다.
2. [Releases](https://github.com/tester7823/MisalignedWorld/releases) 에서 `MisalignedWorld_vX.Y.zip` 을 받아 압축을 풉니다.
3. 안에 있는 `HazyBorder` 폴더를 **이름 그대로** `DarkestDungeon\mods\` 안에 넣습니다.
   (예: `C:\Program Files (x86)\Steam\steamapps\common\DarkestDungeon\mods\HazyBorder`)
4. `mods\HazyBorder\install\install.bat` 을 한 번 실행합니다. 플러그인 로더가 설치됩니다
   (게임의 `SDL2.dll` 은 `SDL2_orig.dll` 로 보관되고 로더 `SDL2.dll` 이 들어갑니다).
5. 게임을 켜고 모드 목록에서 **The Misaligned World** 를 켭니다. **새 영지로 시작하는 것을 권장합니다.**

- 스팀 64비트판 전용입니다.
- 게임 업데이트나 '게임 파일 무결성 검사' 뒤에는 `install.bat` 을 다시 실행해 주세요.
- 일부 백신이 DLL 을 오탐할 수 있습니다. 아래 '백신 경고에 대해'를 보세요.

### 업데이트
새 `HazyBorder` 폴더로 바꾸면 됩니다 (덮어쓰기, 또는 지우고 다시 넣기 모두 괜찮음).

### 삭제
`mods\HazyBorder\install\uninstall.bat` 을 실행해 원래 `SDL2.dll` 을 되돌린 뒤 `HazyBorder` 폴더를 지웁니다.

## 세이브 파일 (중요)

게임 원래 세이브와 별도로, 모드가 **다키스트 던전 폴더 안에 따로 세이브 폴더를 만들어** 값을 저장합니다.

```
DarkestDungeon\MisalignedWorld_save\
    hb_relics.txt        대장간 특수 장신구 보관함 (모든 영지 파일이 같이 씀)
    hb_smith_unlock.txt  영지별 떠돌이 대장장이 해금 기록
```

- 이 폴더는 **모드 폴더 밖**에 있어서 모드를 업데이트하거나 다시 설치해도 지워지지 않습니다.
- 모드를 삭제해도 이 폴더는 **남습니다**. 처음부터 다시 하고 싶으면 직접 지워 주세요.
- 진행 기록을 보관하려면 게임 세이브와 함께 이 폴더도 백업하세요.

## 사용법 (진행 순서)

1. **선조의 저택** — 모드를 켜면 출정 지도에 새 이야기 원정이 나옵니다. 먼저 이 원정을 마칩니다.
2. **균열** — 그 뒤 마을 사건으로 지도에 **어긋난 세계** 입구가 나타납니다.
   입구를 고르고 **원정 준비**를 누르면 보급 화면 없이 곧바로 어긋난 세계의 양피지 지도로 넘어갑니다.
   그 지도의 귀환 입구를 고르고 원정 준비를 누르면 원래 지도로 돌아옵니다.
3. **잊혀진 왕국** — 견습 이야기 원정을 먼저 마치면, 왕국의 다른 원정(견습~챔피언, 짧음·보통·긺)과
   보스 이야기 원정(성문대장 → 고해집행관 → 노란옷의 왕)이 열립니다.
4. **보상** — 새 등급 '잊혀진 왕국' 장신구들, 그리고 **노란옷의 왕**을 처치하면 특수 아이템을 얻습니다.
   특수 아이템은 `MisalignedWorld_save` 에 보관되어 새 영지에서도 옛길 시작 때 인벤토리에 들어 있습니다.
   대장간 화면 아래의 떠돌이 대장장이 버튼에서 꾸밀 수 있습니다.

문제가 생기면 [이슈](https://github.com/tester7823/MisalignedWorld/issues)에
`DarkestDungeon\_windows\win64\hazy_border.log` 와 `hb_trinkets.log` 를 첨부해 주세요.

## 백신 경고에 대해
데이터 파일만으로 안 되는 기능 때문에 작은 플러그인 DLL 을 씁니다. 일부 백신이 경고할 수 있지만 악성 코드가 아닙니다.

- `install\SDL2.dll` — 플러그인 로더. `install.bat` 이 `<게임>\_windows\win64` 에 넣고, 게임 원래 `SDL2.dll` 은 `SDL2_orig.dll` 로 보관합니다. 모든 호출을 원본에 넘기고 `mods\*\dd_plugins\*.dll` 을 불러옵니다. (흔한 모드 방식이지만 백신이 'DLL 하이재킹'처럼 볼 수 있음)
- `dd_plugins\*.dll` — 모드 기능. 게임이 실행되는 동안 메모리 안의 게임 코드를 고쳐 새 기술·효과·화면을 넣습니다. (치트·악성 코드와 같은 방식이라 의심받을 수 있음)
- `install\install.bat`, `uninstall.bat` — PowerShell 을 쓰지 않는 일반 배치 파일. `<게임>\_windows\win64` 의 `SDL2.dll` 을 복사·이름 바꾸기만 합니다. 메모장으로 열어 확인할 수 있습니다.
- DLL 은 인터넷을 쓰지 않고 다른 프로그램을 실행하지 않습니다. 쓰는 파일은 `<게임>\_windows\win64` 의 로그와 `<게임>\MisalignedWorld_save` 뿐이고, 게임 폴더 밖에서는 영지를 구별하려고 게임 세이브 폴더(스팀 `userdata` 또는 `문서\Darkest`)를 읽기만 합니다.
- 릴리스 페이지마다 DLL 별 SHA-256 이 있어 받은 파일이 배포본과 같은지 확인할 수 있고, zip 을 [VirusTotal](https://www.virustotal.com)에 직접 올려 볼 수도 있습니다.
- 백신이 DLL 을 지웠다면 복원하고 `DarkestDungeon` 폴더를 예외로 추가하거나, `plugins/` 소스로 직접 빌드하세요.

## 플러그인
- 로더: 게임의 `SDL2.dll` 을 `SDL2_orig.dll` 로 보관하고 대리 로더를 넣어 `mods\*\dd_plugins\*.dll` 을 불러옵니다 (DD Preset Tools 와 같은 로더).
- 모드 안의 DLL 파일 이름은 세이브 호환을 위해 예전 내부 이름 그대로입니다. 각 DLL 이 하는 일은 위 영어 표를 보세요.
- 코드 주석은 대부분 한국어입니다.
