// 흐릿한 경계선 - 기벽 보조 플러그인 (hb_zquirks.dll)
// 위치: mods\HazyBorder\dd_plugins\hb_zquirks.dll  (SDL2.dll 플러그인 로더가 불러옴, 이름을 z로 시작해 hb_wound 뒤에 설치)
// 로그: DarkestDungeon\_windows\win64\hb_zquirks.log
//
// 기능 1: '피의 대가' 기벽의 턴마다 체력 2% 감소가 체력을 1 아래로 떨어뜨리지 않게 함
//   - 데이터: effects\hb_quirks.effects.darkest 의 "HB Quirk Blood Price Drain"
//       .health_damage_percent 2% 에 .damage_type "ddexit" 을 붙여 둠 (전투 중 다른 곳에선 안 쓰는 피해 종류)
//   - 이 플러그인: 영웅 가상함수표 50번 칸(Actor::ApplyHealthDamageInternal)을 감싸서
//       피해 종류가 ddexit(9) 이면, (받는 피해 배율 적용 뒤) 체력이 1 미만이 되지 않게 피해를 줄임.
//       이미 체력 1 이하(죽음의 문턱 포함)면 피해 0.
//   - hb_wound 가 먼저 같은 칸을 바꿔 뒀으면 그 함수를 이어서 부름(둘 다 작동).
// 기능 2: '금괴 수집가' 기벽 - 원정대에 이 기벽 영웅 1명당 시트린(gem/citrine) 겹침 한도 +2 (4명이면 +8)
//   - 인벤토리 칸 겹침 한도 함수(exe+0x5E1710, 인벤토리*, 칸*)를 통째로 같은 동작으로 다시 구현해 덮어씀
//       원래 동작: 기본 한도(아이템정의+0x88) + (겹침 조절 가능(+0x99)이면) 추가 한도 질의(인벤토리+0x60 의 가상함수 +0x10)
//     여기에 시트린이면 + 2 x (원정대(exe+0x118E2C8 → +0x8/+0x10 영웅 목록) 중 기벽 목록(영웅+0x1380, 0x38씩)에
//       hb_gold_hoarder(기벽정의+0x40 해시) 가진 영웅 수)
// Darkest.exe 빌드(타임스탬프 0x6AE4C882)가 다르면 아무 것도 바꾸지 않음.

typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long long u64;
typedef int BOOL; typedef unsigned long DWORD; typedef void* HANDLE; typedef unsigned long long SIZE_T;
#define WINAPI __stdcall
#define IMP __declspec(dllimport)
typedef struct { u16 y, mo, dw, d, h, mi, s, ms; } SYSTEMTIME_;

IMP void* WINAPI GetModuleHandleW(const u16*);
IMP DWORD WINAPI GetModuleFileNameW(void*, u16*, DWORD);
IMP BOOL  WINAPI DisableThreadLibraryCalls(void*);
IMP BOOL  WINAPI VirtualProtect(void*, SIZE_T, DWORD, DWORD*);
IMP HANDLE WINAPI CreateFileW(const u16*, DWORD, DWORD, void*, DWORD, DWORD, HANDLE);
IMP BOOL  WINAPI WriteFile(HANDLE, const void*, DWORD, DWORD*, void*);
IMP BOOL  WINAPI CloseHandle(HANDLE);
IMP void  WINAPI GetLocalTime(SYSTEMTIME_*);
typedef struct { void* BaseAddress; void* AllocationBase; DWORD AllocationProtect; DWORD pad1; SIZE_T RegionSize; DWORD State; DWORD Protect; DWORD Type; DWORD pad2; } MBI_;
IMP SIZE_T WINAPI VirtualQuery(const void*, MBI_*, SIZE_T);
IMP BOOL  WINAPI FlushInstructionCache(HANDLE, const void*, SIZE_T);
IMP HANDLE WINAPI GetCurrentProcess(void);


#define EXE_STAMP        0x6AE4C882u
#define RVA_HERO_SLOT50  0xE8A418u   // Hero 가상함수표 + 50*8
#define OFF_HP           0x10A8u     // 현재 체력 (float)
#define OFF_DMG_RECV     0xBE0u      // 받는 피해 배율 합계 (float, 피해 함수가 1+이 값 을 곱함)
#define DTYPE_DDEXIT     9
#define RVA_STACKLIMIT   0x5E1710u   // 인벤토리 칸 겹침 한도 함수
#define RVA_INVLIB       0x118E0F8u  // 인벤토리 라이브러리*
#define RVA_RAID         0x118E2C8u  // Raid*/Battle* : +0x8/+0x10 원정대 영웅 vector<Hero*>
#define OFF_HERO_QUIRKS  0x1380u
#define QUIRK_ENTRY      0x38u

typedef void* (*ApplyFn)(void* self, void* prng, float dmg, const int* dtype, u32 u, const int* stype, char b, void* src);

int _fltused = 0;
static u8* g_base; static int g_tried, g_frames, g_logged;
static u16 g_log[520];
static ApplyFn g_orig;

void* memset(void* d, int c, SIZE_T n) { u8* p = d; while (n--) *p++ = (u8)c; return d; }
void* memcpy(void* d, const void* s, SIZE_T n) { u8* a = d; const u8* b = s; while (n--) *a++ = *b++; return d; }
static int s_len(const char* s) { int n = 0; while (s[n]) n++; return n; }

static void Log(const char* msg) {
    HANDLE h = CreateFileW(g_log, 4, 3, 0, 4, 0, 0);
    if (h == (HANDLE)(long long)-1) return;
    SYSTEMTIME_ st; GetLocalTime(&st);
    char t[16]; int n = 0, v[3] = { st.h, st.mi, st.s };
    t[n++] = '[';
    for (int i = 0; i < 3; i++) { t[n++] = (char)('0' + v[i] / 10); t[n++] = (char)('0' + v[i] % 10); t[n++] = i < 2 ? ':' : ']'; }
    t[n++] = ' ';
    DWORD w; WriteFile(h, t, n, &w, 0); WriteFile(h, msg, s_len(msg), &w, 0); WriteFile(h, "\r\n", 2, &w, 0);
    CloseHandle(h);
}
static char* addStr(char* p, const char* s) { while (*s) *p++ = *s++; return p; }
static char* addNum(char* p, long long v) {
    if (v < 0) { *p++ = '-'; v = -v; }
    char t[24]; int k = 0; do { t[k++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (k) *p++ = t[--k]; return p;
}
static void LogHex(const char* a, u64 v) {
    char b[200]; char* p = addStr(b, a); *p++ = '0'; *p++ = 'x';
    int k = 60; while (k > 0 && !((v >> k) & 0xF)) k -= 4;
    for (; k >= 0; k -= 4) *p++ = "0123456789ABCDEF"[(v >> k) & 0xF];
    *p = 0; Log(b);
}

static void* Hook(void* self, void* prng, float dmg, const int* dtype, u32 u, const int* stype, char b, void* src) {
    if (self && dtype && *dtype == DTYPE_DDEXIT && dmg > 0.0f) {
        float hp = *(float*)((u8*)self + OFF_HP);
        float m  = 1.0f + *(float*)((u8*)self + OFF_DMG_RECV);
        if (m < 0.01f) m = 0.01f;
        // 피해 함수가 roundf(피해 x 배율) 만큼 깎으므로, 반올림 뒤에도 체력이 1 이상 남게 정수 기준으로 자름
        float allowed = (float)(int)(hp - 1.0f);   // 남겨도 되는 최대 피해(정수)
        float before = dmg;
        if (allowed < 1.0f) dmg = 0.0f;
        else if (dmg * m > allowed) dmg = (allowed / m) * 0.999f;
        if (g_logged < 40) {
            g_logged++;
            char msg[200]; char* p = addStr(msg, "피의 대가 체력 감소: 체력x100 ");
            p = addNum(p, (long long)(hp * 100.0f)); p = addStr(p, ", 원래 피해x100 ");
            p = addNum(p, (long long)(before * 100.0f)); p = addStr(p, ", 적용 피해x100 ");
            p = addNum(p, (long long)(dmg * 100.0f)); *p = 0;
            Log(msg);
        }
    }
    return g_orig(self, prng, dmg, dtype, u, stype, b, src);
}


static u32 HashS(const char* s) { u32 h = 0; while (*s) h = h * 0x35u + (u8)*s++; return h; }
static int Readable(const void* p, SIZE_T n) {
    if (!p) return 0;
    MBI_ m; if (!VirtualQuery(p, &m, sizeof m)) return 0;
    if (m.State != 0x1000 || (m.Protect & 0x101) || !(m.Protect & 0xEE)) return 0;
    return (u8*)p + n <= (u8*)m.BaseAddress + m.RegionSize;
}
static u32 g_hGem, g_hCitrine, g_hHoarder; static int g_stackLogged;
typedef int (*QueryFn)(void* q, const u32* type, const u32* id);

static int CountHoarders(void) {
    u8* raid = *(u8**)(g_base + RVA_RAID);
    if (!Readable(raid, 0x18)) return 0;
    u8** hb = *(u8***)(raid + 0x8); u8** he = *(u8***)(raid + 0x10);
    if (!hb || he < hb || he - hb > 8 || !Readable(hb, (SIZE_T)((u8*)he - (u8*)hb))) return 0;
    int n = 0;
    for (u8** it = hb; it < he; ++it) {
        u8* hero = *it; if (!Readable(hero + OFF_HERO_QUIRKS, 0x18)) continue;
        u8* b = *(u8**)(hero + OFF_HERO_QUIRKS); u8* e = *(u8**)(hero + OFF_HERO_QUIRKS + 8);
        if (!b || e <= b) continue;
        SIZE_T cnt = (SIZE_T)(e - b) / QUIRK_ENTRY; if (cnt > 64 || !Readable(b, cnt * QUIRK_ENTRY)) continue;
        for (SIZE_T i = 0; i < cnt; i++) {
            u8* def = *(u8**)(b + i * QUIRK_ENTRY);
            if (!Readable(def, 0x44)) continue;
            int same = 1; const char* w = "hb_gold_hoarder";
            for (int k = 0; k < 16; k++) { if (def[k] != (u8)w[k]) { same = 0; break; } if (!w[k]) break; }
            if (*(u32*)(def + 0x40) == g_hHoarder || same) { n++; break; }   // 기벽정의 +0 이름 / +0x40 해시
        }
    }
    return n;
}

// 원래 함수(exe+0x5E1710)와 같은 순서로 계산 + 시트린 보너스
static int MyStackLimit(u8* inv, u8* slot) {
    u32 key = *(u32*)(inv + 0x20);
    u8* lib = *(u8**)(g_base + RVA_INVLIB);
    u8* head = *(u8**)(lib + 0x18);
    u8* r8 = head; u8* x = *(u8**)(head + 8);
    while (!x[0x19]) { if (*(u32*)(x + 0x1C) < key) x = *(u8**)(x + 0x10); else { r8 = x; x = *(u8**)x; } }
    if (r8[0x19] || key < *(u32*)(r8 + 0x1C)) r8 = head;
    u32 t = *(u32*)(slot + 0x44), id = *(u32*)(slot + 0x88);
    u8* def = 0;
    for (u8** p = *(u8***)lib; p != *(u8***)(lib + 8); ++p) { u8* d = *p; if (*(u32*)(d + 0x40) == t && *(u32*)(d + 0x84) == id) { def = d; break; } }
    if (r8 == head || !def) return 0x7FFFFFFF;
    if (!r8[0x68]) return 0x7FFFFFFF;
    int lim = *(int*)(def + 0x88);
    if (def[0x99]) {
        void* q = *(void**)(inv + 0x60);
        if (q) { u32 qt = *(u32*)(def + 0x40), qi = *(u32*)(def + 0x84); lim += (*(QueryFn*)(*(u8**)q + 0x10))(q, &qt, &qi); }
        if (*(u32*)(def + 0x40) == g_hGem && *(u32*)(def + 0x84) == g_hCitrine) {
            int n = CountHoarders();
            if (n > 0) {
                lim += 2 * n;
                if (g_stackLogged < 20) {
                    g_stackLogged++;
                    char m[120]; char* p = addStr(m, "금괴 수집가: 영웅 "); p = addNum(p, n); p = addStr(p, "명, 시트린 겹침 한도 "); p = addNum(p, lim); *p = 0; Log(m);
                }
            }
        }
    }
    return lim;
}

static void InstallStackHook(void) {
    g_hGem = HashS("gem"); g_hCitrine = HashS("citrine"); g_hHoarder = HashS("hb_gold_hoarder");
    u8* t = g_base + RVA_STACKLIMIT;
    static const u8 sig[10] = {0x48,0x89,0x5C,0x24,0x10,0x57,0x48,0x83,0xEC,0x40};
    for (int i = 0; i < 10; i++) if (t[i] != sig[i]) { Log("겹침 한도 함수 모양이 달라 금괴 수집가 설치 안 함"); return; }
    DWORD old;
    if (!VirtualProtect(t, 12, 0x40, &old)) { Log("겹침 한도 함수 쓰기 권한 실패"); return; }
    u64 a = (u64)(void*)&MyStackLimit;
    t[0] = 0x48; t[1] = 0xB8; for (int i = 0; i < 8; i++) t[2 + i] = (u8)(a >> (8 * i));
    t[10] = 0xFF; t[11] = 0xE0;   // mov rax, MyStackLimit ; jmp rax
    VirtualProtect(t, 12, old, &old);
    FlushInstructionCache(GetCurrentProcess(), t, 12);
    Log("금괴 수집가 준비 완료 (기벽 영웅 1명당 시트린 겹침 +2)");
}

static void Init(void) {
    g_tried = 1;
    g_base = (u8*)GetModuleHandleW(0);
    u32 lfanew = *(u32*)(g_base + 0x3C);
    u32 stamp = *(u32*)(g_base + lfanew + 8);
    Log("기벽 보조 플러그인 시작");
    if (stamp != EXE_STAMP) { LogHex("Darkest.exe 빌드가 달라 꺼짐, stamp=", stamp); return; }
    u64* slot = (u64*)(g_base + RVA_HERO_SLOT50);
    if (*slot == 0) { Log("영웅 피해 함수 칸이 비어 있어 설치 안 함"); return; }
    LogHex("영웅 피해 함수 칸 현재 값: ", *slot);
    DWORD old;
    if (!VirtualProtect(slot, 8, 0x04, &old)) { Log("가상함수표 쓰기 권한 실패"); return; }
    g_orig = (ApplyFn)(void*)*slot;
    *slot = (u64)(void*)&Hook;
    VirtualProtect(slot, 8, old, &old);
    Log("준비 완료 (피해 종류 ddexit 는 체력을 1 아래로 못 떨어뜨림)");
    InstallStackHook();
}

// 다른 플러그인(hb_wound)이 먼저 같은 칸을 바꾸도록 120프레임 뒤에 설치
__declspec(dllexport) void DDPLUG_OnFrame(void* window) { (void)window; if (!g_tried && ++g_frames > 120) Init(); }
__declspec(dllexport) int DDPLUG_OnEvent(void* ev) { (void)ev; return 0; }
__declspec(dllexport) void DDPLUG_OnContextDestroyed(void* ctx) { (void)ctx; }

BOOL WINAPI DllMainCRTStartup(void* h, DWORD reason, void* r) {
    (void)r;
    if (reason == 1) {
        DisableThreadLibraryCalls(h);
        GetModuleFileNameW(0, g_log, 500);
        int n = 0; while (g_log[n]) n++;
        while (n && g_log[n - 1] != '\\') n--;
        const char* f = "hb_zquirks.log"; for (int i = 0; f[i]; i++) g_log[n++] = (u16)f[i];
        g_log[n] = 0;
    }
    return 1;
}
