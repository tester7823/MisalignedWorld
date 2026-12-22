// ---------------------------------------------------------------- 우리 소리(ogg)를 게임 효과음으로 쓰기
// 게임은 기술 소리를 "event:/char/enemy/<적>_<기술>" 이름 → GUID(guid_overrides 또는 문자열 뱅크) → FMOD Studio 이벤트로 재생함.
// dd_plugins\sounds\sounds.txt 에 적힌 이벤트 이름은 '가짜 GUID'(HBZS + 이름 해시)로 연결해 두고,
// 그 GUID 로 이벤트를 찾으면 가짜 EventDescription 을 돌려줌. 게임이 그걸로 인스턴스를 만들면 실제로는
// 마스터 뱅크의 쓰이지 않는 'event:/temp_beep' 인스턴스를 만들어 주고, start 할 때 삐 소리 대신 ogg 를 재생함.
// 소리는 FMOD 코어로 'bus:/all_sum/sfx/Verb_grp/char' 채널 그룹에 재생 (게임 효과음 볼륨이 그대로 적용됨).
#pragma once
#include <MinHook.h>
#include <string>
#include <vector>
#include <unordered_map>

namespace hbs {

struct FGUID { uint32_t d1; uint16_t d2, d3; uint8_t d4[8]; };
static bool operator==(const FGUID& a, const FGUID& b) { return memcmp(&a, &b, sizeof a) == 0; }

static uint64_t Fnv64(const char* s) { uint64_t h = 1469598103934665603ULL; while (*s) { h ^= (unsigned char)*s++; h *= 1099511628211ULL; } return h; }
// 가짜 GUID: d1 = 'HBZS', 나머지는 이름 해시 (tools/hb_sound_guid.py 와 같은 계산)
static FGUID FakeGuid(const char* path) {
    FGUID g{}; g.d1 = 0x48425A53; uint64_t h = Fnv64(path);
    g.d2 = (uint16_t)(h >> 48); g.d3 = (uint16_t)(h >> 32);
    for (int i = 0; i < 8; ++i) g.d4[i] = (uint8_t)(h >> (8 * (7 - i)));
    return g;
}

struct Entry { std::string path, file; float vol = 1.0f; FGUID guid{}; void* sound = nullptr; };
static std::vector<Entry> g_entries;
static char g_fakeDesc[64];                   // 가짜 EventDescription 주소 (g_fakeDesc + i)
static void* g_studio = nullptr;              // FMOD::Studio::System*
static void* g_core = nullptr;                // FMOD::System*
static void* g_carrier = nullptr;             // event:/temp_beep 의 EventDescription*
static std::unordered_map<void*, int> g_inst; // 우리 소리용 인스턴스 → 항목 번호
static std::wstring g_dir;
static void (*g_log)(const char*, ...) = nullptr;

static int FakeIndex(const void* p) {
    const char* c = (const char*)p;
    if (c >= g_fakeDesc && c < g_fakeDesc + (int)g_entries.size() && c < g_fakeDesc + sizeof g_fakeDesc) return (int)(c - g_fakeDesc);
    return -1;
}

// ---- 원래 함수들 (x64: this 는 첫 인자)
using FnGetEventByID = int (*)(void* sys, const FGUID* id, void** desc);
using FnLookupID = int (*)(void* sys, const char* path, FGUID* id);
using FnCreateInstance = int (*)(void* desc, void** inst);
using FnDescGetID = int (*)(void* desc, FGUID* id);
using FnDescLoadState = int (*)(void* desc, int* st);
using FnDescCount = int (*)(void* desc, int* n);
using FnDescList = int (*)(void* desc, void** arr, int cap, int* n);
using FnDescReleaseAll = int (*)(void* desc);
using FnInstStart = int (*)(void* inst);
using FnInstRelease = int (*)(void* inst);
using FnGetCore = int (*)(void* sys, void** core);
using FnGetBus = int (*)(void* sys, const char* path, void** bus);
using FnBusLock = int (*)(void* bus);
using FnBusGetCG = int (*)(void* bus, void** cg);
using FnFlush = int (*)(void* sys);
using FnCreateSound = int (*)(void* core, const char* name, unsigned mode, void* exinfo, void** sound);
using FnPlaySound = int (*)(void* core, void* sound, void* cg, bool paused, void** ch);
using FnSetVolume = int (*)(void* chctl, float v);
using FnSetPaused = int (*)(void* chctl, bool p);

static FnGetEventByID o_getEventByID; static FnLookupID o_lookupID;
static FnCreateInstance o_createInstance; static FnDescGetID o_descGetID; static FnDescLoadState o_descLoadState;
static FnDescCount o_descCount; static FnDescList o_descList; static FnDescReleaseAll o_descReleaseAll;
static FnInstStart o_start; static FnInstRelease o_release;
static FnGetCore p_getCore; static FnGetBus p_getBus; static FnBusLock p_busLock; static FnBusGetCG p_busGetCG; static FnFlush p_flush;
static FnCreateSound p_createSound; static FnPlaySound p_playSound; static FnSetVolume p_setVolume; static FnSetPaused p_setPaused;

static const FGUID kBeep = { 0x9bfcaf3a, 0x10c4, 0x454b, { 0xa3, 0xc8, 0x96, 0xc5, 0xbd, 0x7d, 0xff, 0xa5 } };   // event:/temp_beep (master_bank)
static void* g_sfxCG = nullptr; static bool g_busTried = false;

static void* Carrier(void* sys) {
    if (!g_carrier && sys) { void* d = nullptr; if (o_getEventByID(sys, &kBeep, &d) == 0) g_carrier = d; else if (g_log) g_log("소리: temp_beep 이벤트를 못 찾음"); }
    return g_carrier;
}
static int H_getEventByID(void* sys, const FGUID* id, void** desc) {
    g_studio = sys;
    if (id && desc) for (size_t i = 0; i < g_entries.size(); ++i) if (*id == g_entries[i].guid) {
        if (!Carrier(sys)) break;
        *desc = g_fakeDesc + i; return 0;
    }
    return o_getEventByID(sys, id, desc);
}
static int H_lookupID(void* sys, const char* path, FGUID* id) {
    g_studio = sys;
    if (path && id) for (auto& e : g_entries) if (e.path == path) { *id = e.guid; return 0; }
    return o_lookupID(sys, path, id);
}
static int H_createInstance(void* desc, void** inst) {
    int i = FakeIndex(desc);
    if (i < 0) return o_createInstance(desc, inst);
    if (!g_carrier) return 18; // FMOD_ERR_EVENT_NOTFOUND
    int r = o_createInstance(g_carrier, inst);
    if (r == 0 && inst && *inst) g_inst[*inst] = i;
    return r;
}
static int H_descGetID(void* desc, FGUID* id) { int i = FakeIndex(desc); if (i >= 0) { if (id) *id = g_entries[i].guid; return 0; } return o_descGetID(desc, id); }
static int H_descLoadState(void* desc, int* st) { int i = FakeIndex(desc); if (i >= 0) { if (st) *st = 3; return 0; } return o_descLoadState(desc, st); }
static int H_descCount(void* desc, int* n) { int i = FakeIndex(desc); if (i >= 0) { if (n) *n = 0; return 0; } return o_descCount(desc, n); }
static int H_descList(void* desc, void** arr, int cap, int* n) { int i = FakeIndex(desc); if (i >= 0) { if (n) *n = 0; return 0; } return o_descList(desc, arr, cap, n); }
static int H_descReleaseAll(void* desc) { int i = FakeIndex(desc); if (i >= 0) return 0; return o_descReleaseAll(desc); }

static void* SfxGroup() {
    if (g_sfxCG || g_busTried || !g_studio) return g_sfxCG;
    g_busTried = true;
    void* bus = nullptr;
    if (p_getBus && p_getBus(g_studio, "bus:/all_sum/sfx/Verb_grp/char", &bus) == 0 && bus) {
        if (p_busLock) p_busLock(bus);
        if (p_flush) p_flush(g_studio);
        void* cg = nullptr; if (p_busGetCG && p_busGetCG(bus, &cg) == 0) g_sfxCG = cg;
    }
    if (g_log) g_log("소리: 효과음 버스 채널 그룹 %s", g_sfxCG ? "찾음" : "못 찾음 (마스터로 재생)");
    return g_sfxCG;
}
static void Play(int i) {
    Entry& e = g_entries[i];
    if (!g_core && g_studio && p_getCore) p_getCore(g_studio, &g_core);
    if (!g_core || !p_createSound || !p_playSound) { if (g_log) g_log("소리: FMOD 코어 없음"); return; }
    if (!e.sound) {
        std::wstring w = g_dir + L"\\" + std::wstring(e.file.begin(), e.file.end());
        int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
        std::string u(n > 0 ? n - 1 : 0, 0); if (n > 0) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, u.data(), n, nullptr, nullptr);
        int r = p_createSound(g_core, u.c_str(), 0x00000000 /*FMOD_DEFAULT*/ | 0x00000200 /*FMOD_CREATESAMPLE*/, nullptr, &e.sound);
        if (r != 0) { if (g_log) g_log("소리: %s 읽기 실패 (%d)", e.file.c_str(), r); e.sound = nullptr; return; }
    }
    void* ch = nullptr;
    int r = p_playSound(g_core, e.sound, SfxGroup(), true, &ch);
    if (r == 0 && ch) { if (p_setVolume) p_setVolume(ch, e.vol); if (p_setPaused) p_setPaused(ch, false); }
    if (g_log) g_log("소리 재생: %s (%s, %d)", e.path.c_str(), e.file.c_str(), r);
}
static int H_start(void* inst) {
    auto it = g_inst.find(inst);
    if (it == g_inst.end()) return o_start(inst);
    Play(it->second);
    return 0;   // 삐 소리는 재생하지 않음
}
static int H_release(void* inst) { g_inst.erase(inst); return o_release(inst); }

template <class T> static bool Hook(HMODULE m, const char* name, void* det, T* orig) {
    void* p = (void*)GetProcAddress(m, name);
    if (!p) { if (g_log) g_log("소리: %s 없음", name); return false; }
    if (MH_CreateHook(p, det, (void**)orig) != MH_OK || MH_EnableHook(p) != MH_OK) { if (g_log) g_log("소리: 후킹 실패 %s", name); return false; }
    return true;
}
template <class T> static void Get(HMODULE m, const char* name, T* out) { *out = (T)GetProcAddress(m, name); if (!*out && g_log) g_log("소리: %s 없음", name); }

static std::string Trim(std::string s) { while (!s.empty() && (s.back() == ' ' || s.back() == '\r' || s.back() == '\t')) s.pop_back(); size_t i = 0; while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) ++i; return s.substr(i); }

// sounds.txt: 한 줄에 "이벤트 이름 | 파일.ogg | 볼륨(생략 가능)"
static void Install(const std::wstring& pluginDir, void (*log)(const char*, ...)) {
    g_log = log; g_dir = pluginDir + L"\\sounds";
    FILE* f = _wfopen((g_dir + L"\\sounds.txt").c_str(), L"rb");
    if (!f) { log("소리: sounds.txt 없음"); return; }
    char line[1024];
    while (fgets(line, sizeof line, f)) {
        std::string s = line; if (s.size() >= 3 && (unsigned char)s[0] == 0xEF) s = s.substr(3);
        s = Trim(s); if (s.empty() || s[0] == '#') continue;
        size_t a = s.find('|'); if (a == std::string::npos) continue;
        size_t b = s.find('|', a + 1);
        Entry e; e.path = Trim(s.substr(0, a)); e.file = Trim(s.substr(a + 1, b == std::string::npos ? std::string::npos : b - a - 1));
        if (b != std::string::npos) e.vol = (float)atof(Trim(s.substr(b + 1)).c_str());
        e.guid = FakeGuid(e.path.c_str());
        if (g_entries.size() < sizeof g_fakeDesc) g_entries.push_back(e);
    }
    fclose(f);
    HMODULE st = GetModuleHandleW(L"fmodstudio.dll"), co = GetModuleHandleW(L"fmod.dll");
    if (!st || !co) { log("소리: fmodstudio.dll / fmod.dll 이 안 보임"); g_entries.clear(); return; }
    bool ok = true;
    ok &= Hook(st, "?getEventByID@System@Studio@FMOD@@QEBA?AW4FMOD_RESULT@@PEBUFMOD_GUID@@PEAPEAVEventDescription@23@@Z", (void*)&H_getEventByID, &o_getEventByID);
    ok &= Hook(st, "?lookupID@System@Studio@FMOD@@QEBA?AW4FMOD_RESULT@@PEBDPEAUFMOD_GUID@@@Z", (void*)&H_lookupID, &o_lookupID);
    ok &= Hook(st, "?createInstance@EventDescription@Studio@FMOD@@QEBA?AW4FMOD_RESULT@@PEAPEAVEventInstance@23@@Z", (void*)&H_createInstance, &o_createInstance);
    ok &= Hook(st, "?getID@EventDescription@Studio@FMOD@@QEBA?AW4FMOD_RESULT@@PEAUFMOD_GUID@@@Z", (void*)&H_descGetID, &o_descGetID);
    ok &= Hook(st, "?getSampleLoadingState@EventDescription@Studio@FMOD@@QEBA?AW4FMOD_RESULT@@PEAW4FMOD_STUDIO_LOADING_STATE@@@Z", (void*)&H_descLoadState, &o_descLoadState);
    ok &= Hook(st, "?getInstanceCount@EventDescription@Studio@FMOD@@QEBA?AW4FMOD_RESULT@@PEAH@Z", (void*)&H_descCount, &o_descCount);
    ok &= Hook(st, "?getInstanceList@EventDescription@Studio@FMOD@@QEBA?AW4FMOD_RESULT@@PEAPEAVEventInstance@23@HPEAH@Z", (void*)&H_descList, &o_descList);
    ok &= Hook(st, "?releaseAllInstances@EventDescription@Studio@FMOD@@QEAA?AW4FMOD_RESULT@@XZ", (void*)&H_descReleaseAll, &o_descReleaseAll);
    ok &= Hook(st, "?start@EventInstance@Studio@FMOD@@QEAA?AW4FMOD_RESULT@@XZ", (void*)&H_start, &o_start);
    ok &= Hook(st, "?release@EventInstance@Studio@FMOD@@QEAA?AW4FMOD_RESULT@@XZ", (void*)&H_release, &o_release);
    Get(st, "?getCoreSystem@System@Studio@FMOD@@QEBA?AW4FMOD_RESULT@@PEAPEAV13@@Z", &p_getCore);
    Get(st, "?getBus@System@Studio@FMOD@@QEBA?AW4FMOD_RESULT@@PEBDPEAPEAVBus@23@@Z", &p_getBus);
    Get(st, "?lockChannelGroup@Bus@Studio@FMOD@@QEAA?AW4FMOD_RESULT@@XZ", &p_busLock);
    Get(st, "?getChannelGroup@Bus@Studio@FMOD@@QEBA?AW4FMOD_RESULT@@PEAPEAVChannelGroup@3@@Z", &p_busGetCG);
    Get(st, "?flushCommands@System@Studio@FMOD@@QEAA?AW4FMOD_RESULT@@XZ", &p_flush);
    Get(co, "?createSound@System@FMOD@@QEAA?AW4FMOD_RESULT@@PEBDIPEAUFMOD_CREATESOUNDEXINFO@@PEAPEAVSound@2@@Z", &p_createSound);
    Get(co, "?playSound@System@FMOD@@QEAA?AW4FMOD_RESULT@@PEAVSound@2@PEAVChannelGroup@2@_NPEAPEAVChannel@2@@Z", &p_playSound);
    Get(co, "?setVolume@ChannelControl@FMOD@@QEAA?AW4FMOD_RESULT@@M@Z", &p_setVolume);
    Get(co, "?setPaused@ChannelControl@FMOD@@QEAA?AW4FMOD_RESULT@@_N@Z", &p_setPaused);
    log("소리: %d개 등록, 후킹 %s", (int)g_entries.size(), ok ? "OK" : "일부 실패");
    for (auto& e : g_entries) log("  %s → %s (%.2f) {%08X-%04X-%04X-...}", e.path.c_str(), e.file.c_str(), e.vol, e.guid.d1, e.guid.d2, e.guid.d3);
}

} // namespace hbs
