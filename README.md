# The Misaligned World — plugin source

Source code of the native plugins (`dd_plugins\*.dll`) used by the Darkest Dungeon mod **The Misaligned World**.
The mod itself (art, dungeons, monsters, text and the plugin DLLs) is downloaded from the **Releases** page of this repository:
https://github.com/tester7823/MisalignedWorld/releases
The source code of every plugin is kept here, so anyone can check what the DLL files do.

### Install
1. Close the game.
2. Download the zip from Releases and put the `HazyBorder` folder (keep this folder name) into `DarkestDungeon\mods\`.
3. Run `mods\HazyBorder\install\install.bat` once (installs the plugin loader).
4. Start the game and enable **The Misaligned World** in the mod list. A new estate is recommended.

Some antivirus programs may flag the DLL files because they hook into the game. Run `install\uninstall.bat` to restore the original `SDL2.dll`.

**Updating:** replace the `HazyBorder` folder with the new one (overwrite or delete and copy again). The smith's special trinket storage and unlock records are kept outside the mod folder, in `DarkestDungeon\MisalignedWorld_save\`, so they survive updates. Back up that folder if you want to keep a copy.

## How the plugins are loaded
The game cannot load code from the `mods` folder by itself. `install/install.ps1` keeps the game's
`SDL2.dll` as `SDL2_orig.dll` and puts a small proxy loader `SDL2.dll` in its place.
The loader forwards all SDL calls to the original and loads every `mods\*\dd_plugins\*.dll`.
It is the same loader used by **DD Preset Tools**: https://github.com/tester7823/DD-Preset-Tools
`install/uninstall.ps1` restores the original `SDL2.dll`.

## Plugins
The DLL file names inside the mod keep their original internal names (changing them would break existing saves and settings).

| Folder | DLL in the mod | What it does |
|---|---|---|
| `plugins/core` | hazy_border.dll | Parchment map menu on the Estate, map switching for the gateway quests, fog, sounds, logging |
| `plugins/trinkets` | hb_trinkets.dll | New trinket rarity and trinket effects, the wandering smith's relic window |
| `plugins/rules` | hb_rules.dll | Quest rules (no week advance, summon follow-up effects, transform effects) |
| `plugins/music` | hb_music.dll | Replaces battle music events with .ogg files from `dd_plugins\music` |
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
Some released DLLs may have been patched or rebuilt after this source snapshot; if you find a difference, please open an issue.
The released `hazy_border.dll` is the same build as the development one, with only the mod-title string it looks for changed to `The Misaligned ` (see `ModOn()` in `plugins/core/hazy.cpp`).
Most code comments are in Korean.

---

# 어긋난 세계 — 플러그인 소스

다키스트 던전 모드 **어긋난 세계(The Misaligned World)** 가 쓰는 플러그인 DLL(`dd_plugins\*.dll`)의 소스입니다.
모드 전체(그림·던전·적·글·플러그인 DLL)는 이 저장소의 **Releases** 페이지에서 받습니다: https://github.com/tester7823/MisalignedWorld/releases
DLL 이 무엇을 하는지 누구나 확인할 수 있도록 플러그인 소스도 여기에 함께 올립니다.

- 설치: 게임을 끄고, 받은 zip 안의 `HazyBorder` 폴더(이름 그대로)를 `DarkestDungeon\mods\` 에 넣은 뒤 `mods\HazyBorder\install\install.bat` 을 한 번 실행하고, 게임 모드 목록에서 **The Misaligned World** 를 켭니다. 새 영지로 시작하는 것을 권장합니다.
- 게임 코드에 연결되는 방식이라 일부 백신이 DLL 을 오탐할 수 있습니다.
- 업데이트: 새 `HazyBorder` 폴더로 바꾸면 됩니다(덮어쓰기나 지우고 다시 넣기 모두 괜찮음). 대장간 특수 장신구 보관함과 해금 기록은 모드 폴더 밖 `DarkestDungeon\MisalignedWorld_save\` 에 저장되어 업데이트해도 남습니다. 따로 보관하고 싶으면 이 폴더를 백업하세요.

- 로더: 게임의 `SDL2.dll` 을 `SDL2_orig.dll` 로 보관하고 대리 로더를 넣어 `mods\*\dd_plugins\*.dll` 을 불러옵니다 (DD Preset Tools 와 같은 로더).
- 삭제: `install/uninstall.ps1` 로 원래 `SDL2.dll` 이 돌아옵니다.
- 모드 안의 DLL 파일 이름은 세이브 호환을 위해 예전 내부 이름 그대로입니다.
- 일부 배포된 DLL 은 이 소스 이후 수정되었을 수 있습니다.
