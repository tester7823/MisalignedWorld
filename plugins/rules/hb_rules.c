// 흐릿한 경계선 규칙 플러그인 (hb_rules.dll)
// 위치: mods\HazyBorder\dd_plugins\hb_rules.dll  (SDL2.dll 플러그인 로더가 자동으로 불러옴)
// 설정: 같은 폴더의 hb_rules.txt
//
// 기능
//  1) no_week_advance  : 지정한 퀘스트(퀘스트 id 또는 map_name)를 끝내고 돌아오면 주차가 넘어가지 않음
//                        (농장 '무한한 수확'과 같은 방식: 영지 방문 시작 함수의 '주차 넘김' 값을 끔)
//  2) summon_follow    : 지정한 소환 효과로 몬스터가 생기면, 그 몬스터에게 바로 보호/버프 효과를 걺
//                        - 소환 수 = 그 순간 아군 쪽 시체 수
//                        - 시전자가 아직 보호받지 않으면 첫 소환체에 보호 효과 + 버프
//                        - 이미 보호받고 있으면 버프만
//  3) transform_fx     : 죽음 변신(death_class)으로 지정한 몬스터가 될 때
//                        소환될 때와 같은 등장 효과(서서히 나타남 + monster_spawn 연기)를 보여 줌
//
// Darkest.exe 빌드(타임스탬프 0x6AE4C882)가 다르면 아무 것도 하지 않고 로그만 남김.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include "MinHook.h"

#define EXE_STAMP 0x6AE4C882u
// RVA (Darkest.exe 0x6AE4C882)
#define RVA_TOWN_VISIT_START   0x556FB0  // void (bool advanceWeek)
#define RVA_RAIDFINISH_RET     0x3E2500  // RaidFinish 경로에서 TownVisitStart 호출 다음 주소
#define RVA_RAID_QUEST         0x2A6E678 // Quest* (shared_ptr) : +0 id[68], +0x44 map_name[64], +0x2F1 advance week
#define RVA_EFFECT_CORE        0x4C5050  // 효과 1개를 대상 1명에게 적용 (rng, performer, target, effect, ...)
#define RVA_ACTOR_ADDED        0x615EC0  // 전투에 몬스터가 새로 추가될 때 (ui, actor)
#define RVA_APPLY_EFFECT       0x4CB4D0  // ApplyEffect(out, rng, performer, target, effect, f, b, f, i, i, b, b)
#define RVA_VEC_FREE           0x243C40
#define RVA_EFFECT_LOOKUP      0x4F3E50  // EffectClass* (rcx 무시, rdx=name)
#define RVA_RNG                0x2ADD250
#define RVA_BATTLE             0x118E2C8 // Battle* : +0x48D0/+0x48D8 몬스터 목록
#define OFF_EFF_SUMMON_COUNT   0x240
#define OFF_EFF_SWAP           0x3E0
#define OFF_ACTOR_BUFF_BEGIN   0x460
#define OFF_ACTOR_BUFF_END     0x468
#define BUFF_ENTRY_SIZE        0x418
#define OFF_BUFF_GUARD_GUID    0x14C
#define VF_GUID                (0x28/8)
#define VF_IS_CORPSE           (0x158/8)
#define VF_CLASS               (0x30/8)
#define RVA_SET_CLASS          0x5FD930  // Monster 클래스 바꾸기 (actor, params{cls, flags})
#define RVA_SPAWN_FLAG         0x2A70724 // params.flags 중 '등장 효과' 비트 (전역 상수)

static HMODULE g_self;
static uint8_t* g_base;
static int g_ready, g_tried;
static wchar_t g_dir[MAX_PATH];   // dll 폴더
static wchar_t g_log[MAX_PATH];

// ---------- 작은 문자열/파일 도우미 (CRT 없이) ----------
void* memset(void* d, int c, size_t n) { uint8_t* p = d; while (n--) *p++ = (uint8_t)c; return d; }
void* memcpy(void* d, const void* s, size_t n) { uint8_t* a = d; const uint8_t* b = s; while (n--) *a++ = *b++; return d; }
static int s_len(const char* s) { int n = 0; while (s[n]) n++; return n; }
static int s_eq(const char* a, const char* b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static int s_eqn(const char* a, const char* b, int max) { for (int i = 0; i < max; i++) { if (a[i] != b[i]) return 0; if (!a[i]) return 1; } return 1; }
static void w_cat(wchar_t* d, const wchar_t* s) { while (*d) d++; while ((*d++ = *s++)); }

static void Log(const char* msg) {
    HANDLE h = CreateFileW(g_log, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_ALWAYS, 0, 0);
    if (h == INVALID_HANDLE_VALUE) return;
    SYSTEMTIME st; GetLocalTime(&st);
    char t[32]; int n = 0;
    t[n++] = '['; int v[3] = { st.wHour, st.wMinute, st.wSecond };
    for (int i = 0; i < 3; i++) { t[n++] = '0' + v[i] / 10; t[n++] = '0' + v[i] % 10; t[n++] = i < 2 ? ':' : ']'; }
    t[n++] = ' ';
    DWORD w; WriteFile(h, t, n, &w, 0); WriteFile(h, msg, s_len(msg), &w, 0); WriteFile(h, "\r\n", 2, &w, 0);
    CloseHandle(h);
}
static void Log2(const char* a, const char* b) {
    char buf[300]; int n = 0;
    for (; *a && n < 150; a++) buf[n++] = *a;
    for (; b && *b && n < 298; b++) buf[n++] = *b;
    buf[n] = 0; Log(buf);
}
static void LogNum(const char* a, uint64_t v) {
    char buf[200]; int n = 0; for (; *a && n < 150; a++) buf[n++] = *a;
    char tmp[24]; int k = 0; do { tmp[k++] = '0' + (char)(v % 10); v /= 10; } while (v && k < 20);
    while (k) buf[n++] = tmp[--k];
    buf[n] = 0; Log(buf);
}

// ---------- 설정 ----------
#define MAXN 16
static char g_noWeek[MAXN][68]; static int g_noWeekN;
typedef struct { char raise[64]; char guard[64]; char buffs[4][64]; int nbuff; } Follow;
static Follow g_follow[MAXN]; static int g_followN;
static char g_tfx[MAXN][64]; static int g_tfxN;

static void trim(char* s) {
    int n = s_len(s); while (n && (s[n-1] == ' ' || s[n-1] == '\t' || s[n-1] == '\r' || s[n-1] == '\n')) s[--n] = 0;
    int i = 0; while (s[i] == ' ' || s[i] == '\t') i++;
    if (i) { int j = 0; while ((s[j] = s[j + i])) j++; }
}
static void copyn(char* d, const char* s, int n, int cap) { if (n > cap - 1) n = cap - 1; for (int i = 0; i < n; i++) d[i] = s[i]; d[n] = 0; trim(d); }

static void ParseLine(char* ln) {
    trim(ln);
    if (!ln[0] || ln[0] == '#') return;
    char* eq = ln; while (*eq && *eq != '=') eq++;
    if (!*eq) return;
    *eq = 0; char* key = ln; char* val = eq + 1; trim(key); trim(val);
    if (s_eq(key, "no_week_advance") && g_noWeekN < MAXN) {
        copyn(g_noWeek[g_noWeekN++], val, s_len(val), 68);
        Log2("설정: 주차 안 넘김 = ", val);
    } else if (s_eq(key, "summon_follow") && g_followN < MAXN) {
        // 소환효과 | 보호효과 | 버프1, 버프2
        Follow* f = &g_follow[g_followN]; memset(f, 0, sizeof(*f));
        char* p = val; int part = 0;
        while (part < 3) {
            char* e = p; while (*e && *e != '|') e++;
            int n = (int)(e - p);
            if (part == 0) copyn(f->raise, p, n, 64);
            else if (part == 1) copyn(f->guard, p, n, 64);
            else {
                char* q = p;
                while (q < e && f->nbuff < 4) {
                    char* c = q; while (c < e && *c != ',') c++;
                    copyn(f->buffs[f->nbuff], q, (int)(c - q), 64);
                    if (f->buffs[f->nbuff][0]) f->nbuff++;
                    q = c + 1;
                }
            }
            if (!*e) break;
            p = e + 1; part++;
        }
        if (f->raise[0]) { g_followN++; Log2("설정: 소환 후속 = ", f->raise); }
    } else if (s_eq(key, "transform_fx") && g_tfxN < MAXN) {
        copyn(g_tfx[g_tfxN++], val, s_len(val), 64);
        Log2("설정: 등장 효과 = ", val);
    }
}

static void LoadConfig(void) {
    wchar_t path[MAX_PATH]; path[0] = 0; w_cat(path, g_dir); w_cat(path, L"\\hb_rules.txt");
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
    if (h == INVALID_HANDLE_VALUE) { Log("설정 파일 hb_rules.txt 없음 - 기능 꺼짐"); return; }
    static char buf[16384]; DWORD r = 0; ReadFile(h, buf, sizeof(buf) - 1, &r, 0); CloseHandle(h); buf[r] = 0;
    char* p = buf; if ((uint8_t)p[0] == 0xEF && (uint8_t)p[1] == 0xBB && (uint8_t)p[2] == 0xBF) p += 3;
    while (*p) { char* e = p; while (*e && *e != '\n') e++; char c = *e; *e = 0; ParseLine(p); if (!c) break; p = e + 1; }
}

// ---------- 게임 함수 ----------
typedef void (*TownVisitStart_t)(uint8_t);
typedef uint64_t (*EffectCore_t)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
typedef void (*ActorAdded_t)(void*, void*);
typedef void* (*ApplyEffect_t)(void* out, void* rng, void* perf, void* tgt, void* eff, float f1, uint8_t b1, float f2, int i1, int i2, uint8_t b2, uint8_t b3);
typedef void (*VecFree_t)(void*);
typedef void* (*EffectLookup_t)(void*, const char*);

static TownVisitStart_t o_Town;
static EffectCore_t o_Core;
static ActorAdded_t o_Added;

static int QuestNoWeek(void) {
    uint8_t* q = *(uint8_t**)(g_base + RVA_RAID_QUEST);
    if (!q) return 0;
    for (int i = 0; i < g_noWeekN; i++)
        if (s_eqn((char*)q, g_noWeek[i], 68) || s_eqn((char*)q + 0x44, g_noWeek[i], 64)) return 1;
    return 0;
}

static void Hook_Town(uint8_t advance) {
    if (advance && (uint8_t*)__builtin_return_address(0) == g_base + RVA_RAIDFINISH_RET && QuestNoWeek()) {
        uint8_t* q = *(uint8_t**)(g_base + RVA_RAID_QUEST);
        Log2("주차 넘김 막음: ", (char*)q + 0x44);
        q[0x2F1] = 0;
        advance = 0;
    }
    o_Town(advance);
}

// 소환 후속 처리
static Follow* g_cur;      // 지금 처리 중인 소환 효과
static void* g_perf;       // 시전자
static void* g_new[8]; static int g_newN;
static int g_inFollow;

static void Hook_Added(void* ui, void* actor) {
    o_Added(ui, actor);
    if (g_cur && g_newN < 8 && actor) g_new[g_newN++] = actor;
}

static void** Monsters(void*** endOut) {
    uint8_t* battle = *(uint8_t**)(g_base + RVA_BATTLE);
    if (!battle) return 0;
    *endOut = *(void***)(battle + 0x48D8);
    return *(void***)(battle + 0x48D0);
}
static uint32_t Guid(void* a) { void** vt = *(void***)a; return ((uint32_t (*)(void*))vt[VF_GUID])(a); }
static int IsCorpse(void* a) { void** vt = *(void***)a; return ((uint8_t (*)(void*))vt[VF_IS_CORPSE])(a) != 0; }

static int CountCorpses(void) {
    void** e; void** b = Monsters(&e); int n = 0;
    if (!b) return 0;
    for (void** p = b; p < e; p++) if (*p && IsCorpse(*p)) n++;
    return n;
}
static int IsGuarded(void* who) {
    void** e; void** b = Monsters(&e);
    if (!b || !who) return 0;
    uint8_t* bb = *(uint8_t**)((uint8_t*)who + OFF_ACTOR_BUFF_BEGIN);
    uint8_t* be = *(uint8_t**)((uint8_t*)who + OFF_ACTOR_BUFF_END);
    if (!bb || be <= bb) return 0;
    for (void** p = b; p < e; p++) {
        if (!*p || *p == who || IsCorpse(*p)) continue;
        uint32_t g = Guid(*p);
        for (uint8_t* x = bb; x + BUFF_ENTRY_SIZE <= be; x += BUFF_ENTRY_SIZE)
            if (*(uint32_t*)(x + OFF_BUFF_GUARD_GUID) == g) return 1;
    }
    return 0;
}

static void Apply(const char* name, void* perf, void* tgt) {
    if (!name || !name[0]) return;
    void* eff = ((EffectLookup_t)(g_base + RVA_EFFECT_LOOKUP))(0, name);
    if (!eff) { Log2("효과 없음: ", name); return; }
    __attribute__((aligned(16))) uint8_t out[0x40]; memset(out, 0, sizeof(out));
    ((ApplyEffect_t)(g_base + RVA_APPLY_EFFECT))(out, g_base + RVA_RNG, perf, tgt, eff, 1.0f, 0, 1.0f, 0, 0, 0, 0);
    ((VecFree_t)(g_base + RVA_VEC_FREE))(out + 8);
}

static uint64_t Hook_Core(uint64_t rng, uint64_t perf, uint64_t tgt, uint64_t eff, uint64_t a5, uint64_t a6, uint64_t a7,
                          uint64_t a8, uint64_t a9, uint64_t a10, uint64_t a11, uint64_t a12, uint64_t a13) {
    Follow* f = 0;
    if (!g_inFollow && !g_cur && eff) {
        for (int i = 0; i < g_followN; i++) if (s_eqn((char*)eff, g_follow[i].raise, 64)) { f = &g_follow[i]; break; }
    }
    if (!f) return o_Core(rng, perf, tgt, eff, a5, a6, a7, a8, a9, a10, a11, a12, a13);

    // 시전자 (보호 효과의 기준). 소환 효과는 swap 없이 performer 대상
    void* performer = (void*)(*((uint8_t*)eff + OFF_EFF_SWAP) ? tgt : perf);
    int* cnt = (int*)((uint8_t*)eff + OFF_EFF_SUMMON_COUNT);
    int oldCnt = *cnt, corpses = CountCorpses();
    if (corpses > 0) *cnt = corpses;
    g_cur = f; g_perf = performer; g_newN = 0;
    uint64_t r = o_Core(rng, perf, tgt, eff, a5, a6, a7, a8, a9, a10, a11, a12, a13);
    *cnt = oldCnt;
    g_cur = 0;

    if (g_newN) {
        LogNum("소환 후속: 새 몬스터 수 ", (uint64_t)g_newN);
        g_inFollow = 1;
        for (int i = 0; i < g_newN; i++) {
            void* a = g_new[i];
            if (f->guard[0] && !IsGuarded(performer)) { Apply(f->guard, performer, a); Log2("  보호: ", f->guard); }
            for (int k = 0; k < f->nbuff; k++) Apply(f->buffs[k], performer, a);
        }
        g_inFollow = 0;
    }
    g_newN = 0;
    return r;
}

// ---------- 3) 변신 등장 효과 ----------
#define MAXCLS 64
static void* g_clsPtr[MAXCLS]; static int8_t g_clsHit[MAXCLS]; static int g_clsN;
typedef void (*SetClass_t)(void*, void*);
static SetClass_t o_SetClass;
static int Readable(const void* p, size_t n) {
    MEMORY_BASIC_INFORMATION mi;
    const uint8_t* a = p; const uint8_t* e = a + n;
    while (a < e) {
        if (!VirtualQuery(a, &mi, sizeof(mi)) || mi.State != MEM_COMMIT || (mi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return 0;
        a = (const uint8_t*)mi.BaseAddress + mi.RegionSize;
    }
    return 1;
}
// q 에 있는 문자열이 g_tfx 중 하나(기본 이름 hb_x 또는 hb_x_A 처럼 변형 글자가 붙은 것)와 같은가
static int NameAt(const uint8_t* q) {
    for (int i = 0; i < g_tfxN; i++) {
        int n = s_len(g_tfx[i]); int k = 0; while (k < n && q[k] == (uint8_t)g_tfx[i][k]) k++;
        if (k < n) continue;
        if (q[n] == 0) return 1;
        if (q[n] == '_' && q[n + 1] >= 'A' && q[n + 1] <= 'Z' && q[n + 2] == 0) return 1;
    }
    return 0;
}
static int ClassIsTarget(void* cls) {
    for (int i = 0; i < g_clsN; i++) if (g_clsPtr[i] == cls) return g_clsHit[i];
    int hit = 0;
    const uint8_t* c = cls;
    if (Readable(c, 0x800)) {
        if (NameAt(c + 0x48)) hit = 1;   // ActorClass+0x48 = 기본 이름 (anim 경로에 쓰는 값)
        for (int off = 0; off < 0x800 - 72 && !hit; off += 8) {
            if (NameAt(c + off)) { hit = 1; break; }
            const uint8_t* p = *(const uint8_t* const*)(c + off);
            if ((uintptr_t)p > 0x10000 && ((uintptr_t)p >> 48) == 0 && Readable(p, 72) && NameAt(p)) hit = 1;
        }
    }
    if (g_clsN < MAXCLS) { g_clsPtr[g_clsN] = cls; g_clsHit[g_clsN] = (int8_t)hit; g_clsN++; }
    if (hit) Log("등장 효과 대상 클래스 찾음");
    return hit;
}
// 몬스터 클래스 바꾸기(죽음 변신 등): params = { ActorClass* 새 클래스, uint32 flags, ... }
// flags 에 '등장 효과' 비트가 있으면 게임이 소환 때와 같은 효과(서서히 나타남 + 연기)를 보여 줌
static void Hook_SetClass(void* actor, void* params) {
    if (params) {
        void* cls = *(void**)params;
        if (cls && ClassIsTarget(cls)) {
            uint32_t mask = *(uint32_t*)(g_base + RVA_SPAWN_FLAG);
            uint32_t* fl = (uint32_t*)((uint8_t*)params + 8);
            if (mask && !(*fl & mask)) { *fl |= mask; Log("변신: 등장 효과 켬"); }
        }
    }
    o_SetClass(actor, params);
}

static int MakeHook(uint32_t rva, void* det, void** orig, const char* name) {
    void* t = g_base + rva;
    if (MH_CreateHook(t, det, orig) != MH_OK || MH_EnableHook(t) != MH_OK) { Log2("후킹 실패: ", name); return 0; }
    return 1;
}

static void Init(void) {
    g_tried = 1;
    g_base = (uint8_t*)GetModuleHandleW(0);
    IMAGE_DOS_HEADER* dos = (IMAGE_DOS_HEADER*)g_base;
    IMAGE_NT_HEADERS64* nt = (IMAGE_NT_HEADERS64*)(g_base + dos->e_lfanew);
    Log("흐릿한 경계선 규칙 플러그인 시작");
    if (nt->FileHeader.TimeDateStamp != EXE_STAMP) { LogNum("Darkest.exe 빌드가 달라 꺼짐, stamp=", nt->FileHeader.TimeDateStamp); return; }
    LoadConfig();
    if (!g_noWeekN && !g_followN && !g_tfxN) return;
    if (MH_Initialize() != MH_OK) { Log("MinHook 초기화 실패"); return; }
    int ok = 1;
    if (g_noWeekN) ok &= MakeHook(RVA_TOWN_VISIT_START, (void*)Hook_Town, (void**)&o_Town, "TownVisitStart");
    if (g_followN) {
        ok &= MakeHook(RVA_ACTOR_ADDED, (void*)Hook_Added, (void**)&o_Added, "ActorAdded");
        ok &= MakeHook(RVA_EFFECT_CORE, (void*)Hook_Core, (void**)&o_Core, "EffectCore");
    }
    if (g_tfxN) ok &= MakeHook(RVA_SET_CLASS, (void*)Hook_SetClass, (void**)&o_SetClass, "SetClass");
    g_ready = ok;
    Log(ok ? "준비 완료" : "일부 기능 준비 실패");
}

__declspec(dllexport) void DDPLUG_OnFrame(void* window) {
    (void)window; if (!g_tried) Init();
}
__declspec(dllexport) int DDPLUG_OnEvent(void* ev) { (void)ev; return 0; }
__declspec(dllexport) void DDPLUG_OnContextDestroyed(void* ctx) { (void)ctx; }

BOOL WINAPI DllMainCRTStartup(HINSTANCE h, DWORD reason, LPVOID r) {
    (void)r;
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = h;
        DisableThreadLibraryCalls(h);
        GetModuleFileNameW(h, g_dir, MAX_PATH);
        int n = 0; while (g_dir[n]) n++;
        while (n && g_dir[n - 1] != L'\\' && g_dir[n - 1] != L'/') n--;
        if (n) g_dir[n - 1] = 0;
        // 로그: 게임 실행 폴더(_windows\win64)\hb_rules.log
        GetModuleFileNameW(0, g_log, MAX_PATH);
        n = 0; while (g_log[n]) n++;
        while (n && g_log[n - 1] != L'\\') n--;
        g_log[n] = 0; w_cat(g_log, L"hb_rules.log");
    }
    return TRUE;
}
