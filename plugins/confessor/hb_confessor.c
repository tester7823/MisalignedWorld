// 흐릿한 경계선 - 고해집행관 '기도' 무작위 2명 + 노란옷의 왕 회피버프 감지 플러그인 (hb_confessor.dll)
// 위치: mods\HazyBorder\dd_plugins\hb_confessor.dll   로그: _windows\win64\hb_confessor.log
//
// 기도(hb_confessor_pray)는 데이터상 1~4열 전체 대상. 그 효과 2개
//   "HB Confessor Pray Vuln" / "HB Confessor Pray Stress"
// 가 원작 효과 적용 함수(exe+0x4CB4D0)로 들어오면 바로 적용하지 않고 모아 둔다.
// 다음 화면 갱신(DDPLUG_OnFrame)에서 모인 대상 중 무작위 2명(대상이 2명 이하면 전부)에게만 두 효과를 적용한다.
// Darkest.exe 빌드(0x6AE4C882)나 함수 앞부분 바이트가 다르면 아무 것도 바꾸지 않음 (그때는 4명 모두 맞음).

typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long long u64;
typedef int BOOL; typedef unsigned long DWORD; typedef void* HANDLE; typedef unsigned long long SIZE_T;
#define WINAPI __stdcall
#define IMP __declspec(dllimport)
typedef struct { u16 y, mo, dw, d, h, mi, s, ms; } SYSTEMTIME_;
IMP void* WINAPI GetModuleHandleW(const u16*);
IMP DWORD WINAPI GetModuleFileNameW(void*, u16*, DWORD);
IMP BOOL  WINAPI DisableThreadLibraryCalls(void*);
IMP void* WINAPI VirtualAlloc(void*, SIZE_T, DWORD, DWORD);
IMP BOOL  WINAPI VirtualProtect(void*, SIZE_T, DWORD, DWORD*);
IMP BOOL  WINAPI FlushInstructionCache(HANDLE, const void*, SIZE_T);
IMP HANDLE WINAPI GetCurrentProcess(void);
IMP HANDLE WINAPI CreateFileW(const u16*, DWORD, DWORD, void*, DWORD, DWORD, HANDLE);
IMP BOOL  WINAPI WriteFile(HANDLE, const void*, DWORD, DWORD*, void*);
IMP BOOL  WINAPI CloseHandle(HANDLE);
IMP void  WINAPI GetLocalTime(SYSTEMTIME_*);

#define EXE_STAMP 0x6AE4C882u
#include "common.h"
#define PICK 2
static const u8 kProlog[15] = { 0x48,0x8B,0xC4, 0x55, 0x53, 0x56, 0x57, 0x41,0x54, 0x41,0x55, 0x41,0x56, 0x41,0x57 };

static u8* g_base; static int g_tried, g_ready, g_logged;
static u16 g_log[520];
static EffectApplyFn g_tramp;
static void* g_vuln; static void* g_stress; static int g_lookedUp;
typedef struct { void* perf; void* targ; } Hit;
static Hit g_buf[16]; static int g_n; static int g_inApply;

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
static char* addNum(char* p, long long v) { if (v < 0) { *p++ = '-'; v = -v; } char t[24]; int k = 0; do { t[k++] = (char)('0' + v % 10); v /= 10; } while (v); while (k) *p++ = t[--k]; return p; }

static void LookUp(void) {
    if (g_lookedUp) return;
    FindEffectFn f = (FindEffectFn)(g_base + RVA_FIND_EFFECT);
    g_vuln = f(0, "HB Confessor Pray Vuln");
    g_stress = f(0, "HB Confessor Pray Stress");
    g_lookedUp = 1;
    Log(g_vuln && g_stress ? "기도 효과 2개 찾음" : "기도 효과를 못 찾음 (effects 확인) - 4명 모두 맞음");
}

static void Apply(void* perf, void* targ, void* eff) {
    u8 res[0x80]; memset(res, 0, sizeof(res));
    void* prng = g_base + RVA_PRNG;
    float roll = ((PrngFloatFn)(g_base + RVA_PRNG_FLOAT))(prng);
    g_inApply = 1;
    g_tramp(res, prng, perf, targ, eff, roll, 0, 1.0f, 0, 0, 0, 0);
    g_inApply = 0;
    ((ResFreeFn)(g_base + RVA_RES_FREE))(res + 8);
}


// ---- [2026-12-11] 노란옷의 왕 '그딴 잔재주가 통할거 같느냐' 감지 ----
// 왕(hb_king_A)이 살아 있는 동안 영웅에게 버프 HB_KING_EYE (quirk_tag_evolution_duration 0.0123) 가 붙음
//   → 영웅 능력치 합 [영웅+0xB70 + 82*4] > 0.005 이면 '왕 전투 중'
// 그 상태에서 영웅이 원작 회피 버프 효과(아래 목록)를 적용하면, 다음 프레임에 그 영웅에게 "HB King Trick Mark"(표식) 적용
// → 왕 두뇌가 표식 있는 영웅을 보고(effect_key_status_skill tagged) 다음 차례에 hb_king_trick 사용 (전투당 1회는 데이터 .per_battle_limit 1)
#define OFF_KING_EYE (0xB70u + 82u * 4u)
static const char* kDodge[] = {
    "Antiq Cower 1",
    "Antiq Cower 2",
    "Antiq Cower 3",
    "Antiq Cower 4",
    "Antiq Cower 5",
    "Antiq DefBuff 1",
    "Antiq DefBuff 2",
    "Antiq DefBuff 3",
    "Antiq DefBuff 4",
    "Antiq DefBuff 5",
    "Antiq Dodge 1",
    "Antiq Dodge 2",
    "Antiq Dodge 3",
    "Antiq Dodge 4",
    "Antiq Dodge 5",
    "Bolster 1",
    "Bolster 2",
    "Bolster 3",
    "Bolster 4",
    "Bolster 5",
    "GR Dodge 1",
    "GR Dodge 2",
    "GR Dodge 3",
    "GR Dodge 4",
    "GR Dodge 5",
    "Hound Protect 1",
    "Hound Protect 2",
    "Hound Protect 3",
    "Hound Protect 4",
    "Hound Protect 5",
    "Jester Spotlight 1",
    "Jester Spotlight 2",
    "Jester Spotlight 3",
    "Jester Spotlight 4",
    "Jester Spotlight 5",
    "Shadow Blood 1",
    "Shadow Blood 2",
    "Shadow Blood 3",
    "Shadow Blood 4",
    "Shadow Blood 5",
    "Dodge 1",
    "Dodge 2",
    "Dodge 3",
    "Dodge 4",
    "Dodge 5"
};
#define NDODGE (int)(sizeof(kDodge)/sizeof(kDodge[0]))
static void* g_dodge[NDODGE]; static void* g_kingMark; static int g_kingLooked, g_kingLogged;
static void* g_kq[8]; static int g_kn;
static void KingLookUp(void) {
    if (g_kingLooked) return;
    FindEffectFn f = (FindEffectFn)(g_base + RVA_FIND_EFFECT);
    int found = 0;
    for (int i = 0; i < NDODGE; i++) { g_dodge[i] = f(0, kDodge[i]); if (g_dodge[i]) found++; }
    g_kingMark = f(0, "HB King Trick Mark");
    g_kingLooked = 1;
    char m[160]; char* p = addStr(m, "왕: 회피 버프 효과 "); p = addNum(p, found); p = addStr(p, "개 찾음, 표식 효과 ");
    p = addStr(p, g_kingMark ? "있음" : "없음(effects 확인)"); *p = 0; Log(m);
}
static int IsDodge(void* eff) { for (int i = 0; i < NDODGE; i++) if (g_dodge[i] && g_dodge[i] == eff) return 1; return 0; }
static void KingCheck(void* perf, void* eff) {
    KingLookUp();
    if (!g_kingMark || !perf || !IsDodge(eff)) return;
    float eye = *(float*)((u8*)perf + OFF_KING_EYE);
    if (!(eye > 0.005f && eye < 100.0f)) return;
    for (int i = 0; i < g_kn; i++) if (g_kq[i] == perf) return;
    if (g_kn < 8) g_kq[g_kn++] = perf;
}
static void KingFlush(void) {
    int n = g_kn; if (!n) return;
    void* q[8]; for (int i = 0; i < n; i++) q[i] = g_kq[i];
    g_kn = 0;
    for (int i = 0; i < n; i++) Apply(q[i], q[i], g_kingMark);
    if (g_kingLogged < 40) { g_kingLogged++; char m[100]; char* p = addStr(m, "왕 전투: 회피 버프 감지 -> 표식 "); p = addNum(p, n); p = addStr(p, "명"); *p = 0; Log(m); }
}

static void* Hook(void* res, void* prng, void* perf, void* targ, void* eff, float roll, char b1, float mul, int src, u32 u, char b2, char b3) {
    if (!g_inApply && eff) {
        KingCheck(perf, eff);
        LookUp();
        if (g_vuln && (eff == g_vuln || eff == g_stress)) {
            int i; for (i = 0; i < g_n; i++) if (g_buf[i].targ == targ) break;
            if (i == g_n && g_n < 16) { g_buf[g_n].perf = perf; g_buf[g_n].targ = targ; g_n++; }
            if (res) { *(u32*)res = 0; *(u64*)((u8*)res + 8) = 0; *(u64*)((u8*)res + 16) = 0; *(u64*)((u8*)res + 24) = 0; }
            return res;
        }
    }
    return g_tramp(res, prng, perf, targ, eff, roll, b1, mul, src, u, b2, b3);
}

static void Flush(void) {
    int n = g_n; if (!n) return;
    Hit h[16]; for (int i = 0; i < n; i++) h[i] = g_buf[i];
    g_n = 0;
    int k = n < PICK ? n : PICK;
    PrngFloatFn rf = (PrngFloatFn)(g_base + RVA_PRNG_FLOAT);
    for (int i = 0; i < k; i++) {   // 부분 섞기
        int j = i + (int)(rf(g_base + RVA_PRNG) * (float)(n - i)); if (j >= n) j = n - 1;
        Hit t = h[i]; h[i] = h[j]; h[j] = t;
        Apply(h[i].perf, h[i].targ, g_vuln);
        Apply(h[i].perf, h[i].targ, g_stress);
    }
    if (g_logged < 40) { g_logged++; char m[120]; char* p = addStr(m, "기도: 대상 "); p = addNum(p, n); p = addStr(p, "명 중 "); p = addNum(p, k); p = addStr(p, "명에게 적용"); *p = 0; Log(m); }
}

static void Init(void) {
    g_tried = 1;
    g_base = (u8*)GetModuleHandleW(0);
    u32 lfanew = *(u32*)(g_base + 0x3C);
    u32 stamp = *(u32*)(g_base + lfanew + 8);
    Log("고해집행관 기도 플러그인 시작");
    if (stamp != EXE_STAMP) { Log("Darkest.exe 빌드가 달라 꺼짐"); return; }
    u8* fn = g_base + RVA_EFFECT_APPLY;
    for (int i = 0; i < 15; i++) if (fn[i] != kProlog[i]) { Log("효과 적용 함수 앞부분이 예상과 달라 설치 안 함 (다른 플러그인이 먼저 고쳤을 수 있음)"); return; }
    u8* t = (u8*)VirtualAlloc(0, 64, 0x3000, 0x40);
    if (!t) { Log("메모리 할당 실패"); return; }
    memcpy(t, fn, 15);
    t[15] = 0xFF; t[16] = 0x25; *(u32*)(t + 17) = 0; *(u64*)(t + 21) = (u64)(fn + 15);
    g_tramp = (EffectApplyFn)(void*)t;
    DWORD old;
    if (!VirtualProtect(fn, 15, 0x40, &old)) { Log("코드 쓰기 권한 실패"); return; }
    fn[0] = 0xFF; fn[1] = 0x25; *(u32*)(fn + 2) = 0; *(u64*)(fn + 6) = (u64)(void*)&Hook; fn[14] = 0xCC;
    VirtualProtect(fn, 15, old, &old);
    FlushInstructionCache(GetCurrentProcess(), fn, 15);
    g_ready = 1;
    Log("준비 완료 (기도 효과는 대상 중 무작위 2명에게만)");
}

__declspec(dllexport) void DDPLUG_OnFrame(void* window) { (void)window; if (!g_tried) Init(); if (g_ready) { Flush(); KingFlush(); } }
__declspec(dllexport) int DDPLUG_OnEvent(void* ev) { (void)ev; return 0; }
__declspec(dllexport) void DDPLUG_OnContextDestroyed(void* ctx) { (void)ctx; }

BOOL WINAPI DllMainCRTStartup(void* h, DWORD reason, void* r) {
    (void)r;
    if (reason == 1) {
        DisableThreadLibraryCalls(h);
        GetModuleFileNameW(0, g_log, 500);
        int n = 0; while (g_log[n]) n++;
        while (n && g_log[n - 1] != '\\') n--;
        const char* f = "hb_confessor.log"; for (int i = 0; f[i]; i++) g_log[n++] = (u16)f[i];
        g_log[n] = 0;
    }
    return 1;
}
