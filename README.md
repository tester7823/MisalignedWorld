# The Misaligned World (The Hazy Border) — plugin source

Source code of the native plugins (`dd_plugins\*.dll`) used by the Darkest Dungeon mod
**The Misaligned World** (folder name `HazyBorder`).

The mod itself (art, dungeons, monsters, text) is distributed on Nexus Mods.
This repository only contains the code, so anyone can check what the DLL files do.

## How the plugins are loaded
The game cannot load code from the `mods` folder by itself. `install\install.ps1` keeps the game's
`SDL2.dll` as `SDL2_orig.dll` and puts a small proxy loader `SDL2.dll` in its place.
The loader forwards all SDL calls to the original and loads every `mods\*\dd_plugins\*.dll`.
The loader is the same one used by **DD Preset Tools**: https://github.com/tester7823/DD-Preset-Tools
`install\uninstall.ps1` restores the original `SDL2.dll`.

## Plugins
| Folder | DLL | What it does |
|---|---|---|
| `plugins/hazy_border` | hazy_border.dll | Parchment map menu on the Estate, map switching for the gateway quests, fog, logging |
| `plugins/hb_trinkets` | hb_trinkets.dll | New trinket rarity and trinket effects, the wandering smith's relic window |
| `plugins/hb_rules` | hb_rules.dll | Quest rules (no week advance, summon follow-up effects, transform effects) |
| `plugins/hb_music` | hb_music.dll | Replaces battle music events with .ogg files from `dd_plugins\music` |
| `plugins/hb_sfxlayer` | hb_sfxlayer.dll | Plays extra .ogg sounds on top of original sound events |
| `plugins/hb_castletex` | hb_castletex.dll | Picks Kingdom corridor/room art by quest difficulty |
| `plugins/hb_confessor` | hb_confessor.dll | Confessor boss: 'Prayer' hits 2 random heroes |
| `plugins/hb_wound` | hb_wound.dll | 'Wound' status: extra damage per stack |
| `plugins/hb_ironwall` | hb_ironwall.dll | 'Iron Wall' monsters stay in rank 4 and block movement |
| `plugins/hb_montray` / `hb_fogtray` | *.dll | Status tray icons for monsters / fog |
| `plugins/hb_zquirks` | hb_zquirks.dll | Helpers for the mod's quirks |
| `plugins/hb_dxp` | hb_dxp.dll | Random Kingdom quests give no dungeon XP |
| `plugins/hb_quitguard` | hb_quitguard.dll | Logs and ends a hang when the game window is closed |

Build notes are in each folder (`BUILD*.txt`, `build_hb.sh`). The C plugins are built with llvm-mingw
(x86_64-w64-mingw32), freestanding, linked against an import library made from `kernel32.def`.
Memory addresses are for the 64-bit Steam build of Darkest.exe.

Note: some released DLLs were patched or rebuilt after the last source snapshot here; if you find a
difference, please open an issue.

## Comments
Most code comments are in Korean.

---

# 어긋난 세계 (흐릿한 경계선) — 플러그인 소스

다키스트 던전 모드 **어긋난 세계**(폴더 이름 `HazyBorder`)가 쓰는 플러그인 DLL(`dd_plugins\*.dll`)의 소스입니다.
모드 본체(그림·던전·적·글)는 넥서스 모드에서 배포하고, 여기에는 DLL 이 무엇을 하는지 누구나 확인할 수 있도록 코드만 올립니다.

- 로더: 게임의 `SDL2.dll` 을 `SDL2_orig.dll` 로 보관하고 대리 로더를 넣어 `mods\*\dd_plugins\*.dll` 을 불러옵니다 (DD Preset Tools 와 같은 로더).
- 삭제: `install\uninstall.ps1` 로 원래 `SDL2.dll` 이 돌아옵니다.
- 일부 배포된 DLL 은 이 소스 이후 수정되었을 수 있습니다.
