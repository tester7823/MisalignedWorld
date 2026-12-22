// 흐릿한 경계선 - '상처' 상태이상 플러그인 (hb_wound.dll)
// 위치: mods\HazyBorder\dd_plugins\hb_wound.dll  (SDL2.dll 플러그인 로더가 자동으로 불러옴)
// 로그: DarkestDungeon\_windows\win64\hb_wound.log
//
// 상처: 근접·원거리(공격, 반격) / 출혈 / 중독 / 화상으로 받는 피해를 중첩당 +1 (출혈·중독이 같이 있으면 각각 +1, 2026-12-22)
// [2026-12-08 추가] 아이언메이든(captor) 매 턴 피해(종류 8)를 받을 때 30% 확률로 효과 "HB Confessor Wound" 적용(상처 1중첩)
//
// 원리
//  - 데이터 쪽: 버프 HB_WOUND (shared\buffs\hazyborder.buffs.json)
//      stat_type torch_increase_percent, amount 0.01 (원작에서 아무 데도 안 쓰는 능력치를 '표식'으로 빌림)
//      force_negative true  → 약화 디버프 취급, 약화 저항으로 막힘
//      중첩 n개면 그 능력치 합계 = 0.01 × n  → 툴팁 buff_stat_tooltip_torch_increase_percent 의 %d = n
//  - 이 플러그인: 영웅(Hero) 가상함수표 50번 칸 Actor::ApplyHealthDamageInternal 을 가로챔
//      영웅 능력치 배열 [영웅+0xB70 + 72*4] (= torch_increase_percent 합계) 에서 중첩 n을 읽고
//      피해 종류가 attack(4)/bleed(5)/poisoned(7)/riposte(17)/burn(19) 이고 피해 > 0 이면 피해 + n
//
// Darkest.exe 빌드(타임스탬프 0x6AE4C882)가 다르거나 원래 함수 주소가 다르면 아무 것도 바꾸지 않음.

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

#define EXE_STAMP        0x6AE4C882u
#define RVA_HERO_SLOT50  0xE8A418u   // Hero 가상함수표 + 50*8
#define RVA_APPLY_DMG    0x4836A0u   // Actor::ApplyHealthDamageInternal
#define OFF_WOUND_STAT   (0xB70u + 72u * 4u)   // torch_increase_percent 합계 (float)
#include "common.h"
#define CAPTOR_WOUND_CHANCE 0.30f

typedef void* (*ApplyFn)(void* self, void* prng, float dmg, const int* dtype, u32 u, const int* stype, char b, void* src);

static u8* g_base; static int g_tried, g_ready, g_logged;
static u16 g_log[520];
static ApplyFn g_orig;

void* memset(void* d, int c, SIZE_T n) { u8* p = d; while (n--) *p++ = (u8)c; return d; }
void* memcpy(void* d, const void* s, SIZE_T n) { u8* a = d; const u8* b = s; while (n--) *a++ = *b++; return d; }
static int s_len(const char* s) { int n = 0; while (s[n]) n++; return n; }

static void Log(const char* msg) {
    HANDLE h = CreateFileW(g_log, 4 /*FILE_APPEND_DATA*/, 3, 0, 4 /*OPEN_ALWAYS*/, 0, 0);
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

static void* g_woundEff; static int g_capLogged;
static void ApplyEffect(void* actor, void* eff) {
    u8 res[0x80]; memset(res, 0, sizeof(res));
    void* prng = g_base + RVA_PRNG;
    float roll = ((PrngFloatFn)(g_base + RVA_PRNG_FLOAT))(prng);
    ((EffectApplyFn)(g_base + RVA_EFFECT_APPLY))(res, prng, actor, actor, eff, roll, 0, 1.0f, 0, 0, 0, 0);
    ((ResFreeFn)(g_base + RVA_RES_FREE))(res + 8);
}
static int IsWoundType(int t) { return t == 4 || t == 5 || t == 7 || t == 17 || t == 19; }
// 2026-12-22 출혈+중독이 같이 있으면 게임이 둘을 합쳐 피해를 '한 번' 줌(exe+0x47C210 반복: 액터+0x460 도트 목록, 칸 0x418, +0x8 종류 4 중독/5 출혈, +0x50 피해)
//   -> 상처가 한 번만 더해지던 문제. 출혈/중독 피해일 때는 지금 걸린 도트 종류 수(출혈 1 + 중독 1)만큼 곱해서 더함.
static int DotKinds(u8* a) {
    u8* b = *(u8**)(a + 0x460); u8* e = *(u8**)(a + 0x468);
    if (!b || e < b || (u64)(e - b) % 0x418 || (u64)(e - b) > 0x418ull * 64) return 1;
    int bl = 0, po = 0;
    for (u8* p = b; p < e; p += 0x418) { int t = *(int*)(p + 8); float v = *(float*)(p + 0x50); if (v > 0.0f) { if (t == 5) bl = 1; else if (t == 4) po = 1; } }
    int k = bl + po; return k ? k : 1;
}

static void* Hook(void* self, void* prng, float dmg, const int* dtype, u32 u, const int* stype, char b, void* src) {
    if (self && dtype && dmg > 0.0f && IsWoundType(*dtype)) {
        float s = *(float*)((u8*)self + OFF_WOUND_STAT);
        int n = (int)(s * 100.0f + 0.5f);
        if (n > 0 && n <= 50) {
            if (g_logged < 30) {
                g_logged++;
                char m[160]; char* p = addStr(m, "상처 적용: 피해종류 ");
                p = addNum(p, *dtype); p = addStr(p, ", 원래 피해 x100 ");
                p = addNum(p, (long long)(dmg * 100.0f)); p = addStr(p, ", 중첩 +"); p = addNum(p, n); *p = 0;
                Log(m);
            }
            int k = (*dtype == 5 || *dtype == 7) ? DotKinds((u8*)self) : 1;
            if (k > 1 && g_logged < 60) { g_logged++; Log("상처: 출혈+중독 같이 걸려 있음 -> 상처 두 번 더함"); }
            dmg += (float)(n * k);
        }
    }
    int captor = (self && dtype && *dtype == 8 && dmg > 0.0f);
    void* r = g_orig(self, prng, dmg, dtype, u, stype, b, src);
    if (captor) {
        if (!g_woundEff) g_woundEff = ((FindEffectFn)(g_base + RVA_FIND_EFFECT))(0, "HB Confessor Wound");
        float roll = ((PrngFloatFn)(g_base + RVA_PRNG_FLOAT))(g_base + RVA_PRNG);
        int hit = g_woundEff && roll < CAPTOR_WOUND_CHANCE;
        if (g_capLogged < 30) {
            g_capLogged++;
            char m[160]; char* p = addStr(m, "갇힌 영웅 매 턴 피해 x100 "); p = addNum(p, (long long)(dmg * 100.0f));
            p = addStr(p, hit ? " -> 상처 시도" : (g_woundEff ? " -> 이번엔 상처 없음" : " -> 효과 HB Confessor Wound 를 못 찾음")); *p = 0; Log(m);
        }
        if (hit) ApplyEffect(self, g_woundEff);
    }
    return r;
}

static void Init(void) {
    g_tried = 1;
    g_base = (u8*)GetModuleHandleW(0);
    u32 lfanew = *(u32*)(g_base + 0x3C);
    u32 stamp = *(u32*)(g_base + lfanew + 8);
    Log("상처 플러그인 시작");
    if (stamp != EXE_STAMP) { LogHex("Darkest.exe 빌드가 달라 꺼짐, stamp=", stamp); return; }
    u64* slot = (u64*)(g_base + RVA_HERO_SLOT50);
    if (*slot != (u64)(g_base + RVA_APPLY_DMG)) { LogHex("영웅 피해 함수 칸이 예상과 달라 설치 안 함: ", *slot); return; }
    DWORD old;
    if (!VirtualProtect(slot, 8, 0x04 /*READWRITE*/, &old)) { Log("가상함수표 쓰기 권한 실패"); return; }
    g_orig = (ApplyFn)(void*)*slot;
    *slot = (u64)(void*)&Hook;
    VirtualProtect(slot, 8, old, &old);
    g_ready = 1;
    Log("준비 완료 (영웅이 받는 공격·반격·출혈·중독·화상 피해에 상처 중첩만큼 +)");
}

__declspec(dllexport) void DDPLUG_OnFrame(void* window) { (void)window; if (!g_tried) Init(); }
__declspec(dllexport) int DDPLUG_OnEvent(void* ev) { (void)ev; return 0; }
__declspec(dllexport) void DDPLUG_OnContextDestroyed(void* ctx) { (void)ctx; }

BOOL WINAPI DllMainCRTStartup(void* h, DWORD reason, void* r) {
    (void)r;
    if (reason == 1) {
        DisableThreadLibraryCalls(h);
        GetModuleFileNameW(0, g_log, 500);
        int n = 0; while (g_log[n]) n++;
        while (n && g_log[n - 1] != '\\') n--;
        const char* f = "hb_wound.log"; for (int i = 0; f[i]; i++) g_log[n++] = (u16)f[i];
        g_log[n] = 0;
    }
    return 1;
}
