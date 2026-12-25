// 흐릿한 경계선 - 잊혀진 왕국 장신구 플러그인 (hb_trinkets.dll)
// 위치: mods\HazyBorder\dd_plugins\hb_trinkets.dll   로그: _windows\win64\hb_trinkets.log
//
// 장신구 표식: 장신구 설명 버프가 stat shard_consume_percent(번호 48)에 '비트/65536' 을 더함
//   [영웅+0xB70+48*4] * 65536 = 비트 합
//   (비트/2^20) 1 뒤바뀐 서약 2 금고 열쇠 4 장례 수의 8 신호탄통 16 참회의 종추 32 성문대장의 방패 64 성문잔해
// 기능
//   장례 수의   : 영웅이 피해를 받아 체력이 0이 되면(죽음의 문턱) 잠시 뒤 "HBTK Shroud Stealth" (전투당 1회)
//   신호탄통    : 착용 석궁사수의 조명탄 효과(FlareClear/FlareLight/FlareHealStress/Destealth)를 막고 "HBTK Flare Self" 를 자신에게
//   참회의 종추 : 착용 영웅의 "Stun 1~5" 효과를 "HBTK Clapper Daze 1~5" 로 바꿈
//   성문대장의 방패: 착용 영웅의 "MAA Guard 1"(수호자) 뒤 다른 파티원 모두에게도 "MAA Guard 1"
//   서약 검집   : 착용자 차례 동안 그 클래스 기술의 .type melee<->ranged (기술+0x50 문자열, 규칙 meleeonly 등이 [행동자+0x8E0 현재기술]+0x50 을 비교)
//   금고 열쇠   : 전투마다 한 번 영지 골드(Campaign exe+0x118E138 +0xE50 지갑) 10만당 "HBTK Treasury N"(피해 +N, 최대 5)
//   신호탄통 그림: 착용자 차례 동안만 조명탄 anim/fx 를 야전 붕대로
//   성문잔해    : 전투 중 영웅이 4명이고 철벽 표식(stat 47) 이 없으면 "HBTK Rubble Wall"(이동저항 500%, 1턴) 을 다시 걺
//   상처(몬스터): 몬스터 가상함수표 50번 칸도 감싸 상처 중첩만큼 피해 + (영웅 쪽은 hb_wound.dll)
// 효과 적용 함수(exe+0x4CB4D0)는 hb_confessor.dll 이 이미 jmp 로 가로채고 있으면 그 jmp 대상만 우리 함수로 바꿔 이어 부름.

typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long long u64;
typedef int BOOL; typedef unsigned long DWORD; typedef void* HANDLE; typedef unsigned long long SIZE_T;
#define WINAPI __stdcall
#define IMP __declspec(dllimport)
typedef struct { u16 y, mo, dw, d, h, mi, s, ms; } SYSTEMTIME_;
typedef struct { void* base; void* abase; DWORD aprot; SIZE_T size; DWORD state, prot, type; } MBI_;
IMP void* WINAPI GetModuleHandleW(const u16*);
IMP DWORD WINAPI GetModuleFileNameW(void*, u16*, DWORD);
IMP BOOL  WINAPI DisableThreadLibraryCalls(void*);
IMP void* WINAPI VirtualAlloc(void*, SIZE_T, DWORD, DWORD);
IMP BOOL  WINAPI VirtualProtect(void*, SIZE_T, DWORD, DWORD*);
IMP SIZE_T WINAPI VirtualQuery(const void*, MBI_*, SIZE_T);
IMP BOOL  WINAPI FlushInstructionCache(HANDLE, const void*, SIZE_T);
IMP HANDLE WINAPI GetCurrentProcess(void);
IMP HANDLE WINAPI CreateFileW(const u16*, DWORD, DWORD, void*, DWORD, DWORD, HANDLE);
IMP BOOL  WINAPI WriteFile(HANDLE, const void*, DWORD, DWORD*, void*);
IMP BOOL  WINAPI ReadFile(HANDLE, void*, DWORD, DWORD*, void*);
IMP BOOL  WINAPI CloseHandle(HANDLE);
IMP void  WINAPI GetLocalTime(SYSTEMTIME_*);
IMP void* WINAPI GetModuleHandleA(const char*);
IMP void* WINAPI GetProcAddress(void*, const char*);
IMP HANDLE WINAPI FindFirstFileW(const u16*, void*);
IMP BOOL  WINAPI FindNextFileW(HANDLE, void*);
IMP BOOL  WINAPI FindClose(HANDLE);
IMP void* WINAPI LoadLibraryW(const u16*);
IMP DWORD WINAPI GetEnvironmentVariableW(const u16*, u16*, DWORD);
IMP BOOL  WINAPI CreateDirectoryW(const u16*, void*);

#define EXE_STAMP        0x6AE4C882u
#define RVA_HERO_VT      0xE8A288u
#define RVA_HERO_SLOT50  0xE8A418u
#define RVA_MON_SLOT50   0xEA9610u   // Monster 가상함수표 0xEA9480 + 50*8
#define RVA_MON_DMG      0x5FC3E0u
#define RVA_EFFECT_APPLY 0x4CB4D0u
#define RVA_RAID         0x118E2C8u  // Raid* : +0x8/+0x10 영웅 목록, +0x48D0/+0x48D8 몬스터 목록
#define OFF_HP           0x10A8u
#define OFF_STAT(e)      (0xB70u + 4u * (e))
#define ST_MARK          48
#define ST_WALL          47
#define ST_WOUND         72
#include "common.h"

enum { B_OATH = 1, B_TREASURY = 2, B_SHROUD = 4, B_FLARE = 8, B_CLAPPER = 16, B_CAPTAIN = 32, B_RUBBLE = 64,
       B_CHAIN = 128, B_SPY = 256, B_SHACKLE = 512, B_FANG = 1024, B_ROD = 2048, B_BLOOD = 4096, B_WRIT = 8192, B_WBODY = 16384, B_WGOD = 32768, B_CHALICE = 65536, B_WFORM = 131072 };   // 2026-12-21 B_WFORM = 소환 성전사 전용 기벽 '대열의 우위'   // 2026-12-21 B_WBODY/B_WGOD = 소환 성전사 전용 장신구(단련된 육체/여신의 가호)
#define TURN_BITS (B_OATH | B_FLARE | B_CHAIN | B_SPY | B_TREASURY | B_BLOOD | B_WRIT)   // 2026-12-21: 소집령(처치 감지)   // 2026-12-19: 감자자루·피의 대가도 차례 영웅 기억 필요
typedef void* (*DmgFn)(void* self, void* prng, float dmg, const int* dtype, u32 u, const int* stype, char b, void* src);

static u8* g_base; static int g_tried, g_frames, g_effReady;
static u16 g_log[520]; static u16 g_dir[520];   // g_dir = 이 DLL 이 있는 폴더(dd_plugins\\)
static DmgFn g_heroOrig, g_monOrig;
static EffectApplyFn g_next;
static int g_in;   // 우리 Apply 중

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
static char* addHex(char* p, u64 v) {
    *p++ = '0'; *p++ = 'x'; int k = 60; while (k > 0 && !((v >> k) & 0xF)) k -= 4;
    for (; k >= 0; k -= 4) *p++ = "0123456789ABCDEF"[(v >> k) & 0xF];
    return p;
}
static int g_wao; static void* g_waoHero; static int g_waoRound = -12345;
static void Log2i(const char* a, long long v) { char m[300]; char* p = addStr(m, a); *p++ = ' '; p = addNum(p, v); *p = 0; Log(m); }
static void Log2(const char* a, const char* b) { char m[300]; char* p = addStr(m, a); int n = 0; while (b && b[n] && n < 200) *p++ = b[n++]; *p = 0; Log(m); }

static int Readable(const void* p, SIZE_T n) {
    MBI_ m; if (!p || !VirtualQuery(p, &m, sizeof(m))) return 0;
    if (m.state != 0x1000 || (m.prot & 0x101) || !(m.prot & 0xEE)) return 0;
    return (u8*)p + n <= (u8*)m.base + m.size;
}
static int IsHero(void* a) { return a && Readable(a, 0x1100) && *(u64*)a == (u64)(g_base + RVA_HERO_VT); }
static u32 Bits(void* hero) {
    float f = *(float*)((u8*)hero + OFF_STAT(ST_MARK));
    if (f <= 0.0f || f > 1.0f) return 0;
    float v = f * 1048576.0f;   // 비트/2^20
    // 2026-12-19: 광기의 색채 기벽 shard_hungry(QUIRK_shard_consume +0.1) 가 같은 능력치를 더함 -> 0.1*2^20 = 104857.6 을 빼서 우리 비트만 남김
    { float fr = v - (float)(u32)v; if (v >= 104857.0f && fr > 0.45f && fr < 0.75f) v -= 104857.6f; }
    if (v < 0.5f) return 0;
    u32 r = (u32)(v + 0.5f);
    return r & 0x3FFFFu;   // 우리 장신구 비트는 2^17 까지 (2026-12-21 B_WFORM 131072)
}
static void** Heroes(void*** end) {
    u8* r = *(u8**)(g_base + RVA_RAID); if (!r || !Readable(r, 0x4900)) return 0;
    void** b = *(void***)(r + 0x8); void** e = *(void***)(r + 0x10);
    if (!b || e < b || e - b > 8) return 0; *end = e; return b;
}
static void* g_snap[16]; static int g_snapN;
static int InBattle(void) {
    u8* r = *(u8**)(g_base + RVA_RAID); if (!r || !Readable(r, 0x4900)) return 0;
    void** b = *(void***)(r + 0x48D0); void** e = *(void***)(r + 0x48D8);
    if (!(b && e > b && e - b <= 16)) return 0;
    // 몬스터 목록이 이전과 하나도 안 겹치면 새 전투로 봄 (1 반환 전 2)
    int overlap = 0;
    for (void** p = b; p < e && !overlap; p++) for (int i = 0; i < g_snapN; i++) if (g_snap[i] == *p) { overlap = 1; break; }
    int fresh = (g_snapN == 0 || !overlap);
    g_snapN = 0; for (void** p = b; p < e && g_snapN < 16; p++) g_snap[g_snapN++] = *p;
    return fresh ? 2 : 1;
}
static int HeroCount(void) { void** e; void** b = Heroes(&e); int n = 0; if (!b) return 0; for (void** p = b; p < e; p++) if (IsHero(*p)) n++; return n; }
static int InParty(void* h) { void** e; void** b = Heroes(&e); if (!b) return 0; for (void** p = b; p < e; p++) if (*p == h) return 1; return 0; }

// ---------- 효과 ----------
static void *E_stun[5], *E_daze[5], *E_flare[16], *E_flareSelf, *E_shroud, *E_wall, *E_maaGuard, *E_tStart, *E_tEnd;
static void* E_treasury[5];
static void *E_fangKill, *E_chalice[40];
static int E_flareN;
static void* FE(const char* n) { return ((FindEffectFn)(g_base + RVA_FIND_EFFECT))(0, n); }
static void LookUp(void) {
    if (g_effReady) return;
    char n[64];
    for (int k = 0; k < 5; k++) {
        char* p = addStr(n, "Stun "); p = addNum(p, k + 1); *p = 0; E_stun[k] = FE(n);
        p = addStr(n, "HBTK Clapper Daze "); p = addNum(p, k + 1); *p = 0; E_daze[k] = FE(n);
    }
    E_flareN = 0;
    const char* fl[3] = { "FlareClear ", "FlareLight ", "FlareHealStress " };
    for (int j = 0; j < 3; j++) for (int k = 1; k <= 5; k++) {
        char* p = addStr(n, fl[j]); p = addNum(p, k); *p = 0; void* e = FE(n); if (e) E_flare[E_flareN++] = e;
    }
    void* ds = FE("Destealth"); if (ds) E_flare[E_flareN++] = ds;
    E_tStart = FE("HBTK Turn Start"); E_tEnd = FE("HBTK Turn End"); E_fangKill = FE("HBTK Fang Kill");
    for (int k = 0; k < 40; k++) { char* p = addStr(n, "HBTK Chalice Stress "); p = addNum(p, k + 1); *p = 0; E_chalice[k] = FE(n); }
    for (int k = 0; k < 5; k++) { char* p = addStr(n, "HBTK Treasury "); p = addNum(p, k + 1); *p = 0; E_treasury[k] = FE(n); }
    E_flareSelf = FE("HBTK Flare Self"); E_shroud = FE("HBTK Shroud Stealth"); E_wall = FE("HBTK Rubble Wall"); E_maaGuard = FE("MAA Guard 1");
    if (!E_daze[0] || !E_flareSelf) return;   // 효과 파일이 아직 안 읽혔을 수 있음 - 다음에 다시
    g_effReady = 1;
    char m[200]; char* p = addStr(m, "효과 찾음: 조명탄 "); p = addNum(p, E_flareN); p = addStr(p, "개, 은신 ");
    p = addStr(p, E_shroud ? "O" : "X"); p = addStr(p, ", 철벽 "); p = addStr(p, E_wall ? "O" : "X"); p = addStr(p, ", 수호자 보호 "); p = addStr(p, E_maaGuard ? "O" : "X");
    *p = 0; Log(m);
}
static void ApplyH(void* eff, void* perf, void* targ, int hit);
static void Apply(void* eff, void* perf, void* targ) { ApplyH(eff, perf, targ, 0); }
static void ApplyH(void* eff, void* perf, void* targ, int hit) {
    if (!eff || !g_next) return;
    __attribute__((aligned(16))) u8 res[0x80]; memset(res, 0, sizeof(res));
    void* prng = g_base + RVA_PRNG;
    float roll = ((PrngFloatFn)(g_base + RVA_PRNG_FLOAT))(prng);
    g_in = 1;
    g_next(res, prng, perf, targ, eff, roll, hit, 1.0f, 0, 0, 0, 0);
    g_in = 0;
    ((ResFreeFn)(g_base + RVA_RES_FREE))(res + 8);
}

static void* g_turnHero; static void* g_spyHero; static void TurnStart(void* h); static void TurnEnd(void);
// 다음 프레임에 처리할 일
static void* q_flare[4]; static int q_flareN;
static struct { void* perf; void* targ; } q_cap[4]; static int q_capN;
static struct { void* hero; int wait; } q_shroud[4]; static int q_shroudN;
static void* used_shroud[8]; static int used_shroudN;
static struct { void* hero; int cd; } wall_cd[8];
static int g_logN;

// ---------- 효과음 (2026-12-15) ----------
// 원작 "한 번 재생" 함수 exe+0x2312D0 (경로, ?, std::function 값) - 빈 콜백(0x40 바이트 0)으로 부름. 다음 프레임에 재생.
#define RVA_PLAY_ONESHOT 0x2312D0u
typedef void (*PlayOneShotFn)(const char* path, u64 unused, void* cb);
static const char* q_sfx[8]; static int q_sfxN;
static void QueueSfx(const char* p) { for (int i = 0; i < q_sfxN; i++) if (q_sfx[i] == p) return; if (q_sfxN < 8) q_sfx[q_sfxN++] = p; }
static void FlushSfx(void) {
    for (int i = 0; i < q_sfxN; i++) { u8 cb[0x40]; for (int k = 0; k < 0x40; k++) cb[k] = 0; ((PlayOneShotFn)(g_base + RVA_PLAY_ONESHOT))(q_sfx[i], 0, cb); }
    q_sfxN = 0;
}
#define SFX_DAZE  "/general/status/daze"          // 도살자 서커스 멍해짐 소리
#define SFX_QUIRK "/general/char/act_out_quirk"   // 광기의 색채 가면 증후군 등 기벽 발동 소리
// 흐릿한 경계선 기벽(hb_quirks) 중 패배주의 발동 효과: 실제로 걸리면(결과 목록이 비어있지 않으면) 기벽 소리
static const char* kQuirkFx[] = { "HB Quirk Defeatist Weaken" };   // 2026-12-15 사용자: 패배주의만 소리
#define NQFX (int)(sizeof(kQuirkFx) / sizeof(kQuirkFx[0]))
static void* E_qfx[NQFX]; static int g_qfxDone, g_qfxLog;
static int IsQuirkFx(void* eff) {
    if (!g_qfxDone) { int n = 0; for (int i = 0; i < NQFX; i++) { E_qfx[i] = FE(kQuirkFx[i]); if (E_qfx[i]) n++; } if (n) { g_qfxDone = 1; Log("기벽 효과음: 기벽 효과 찾음"); } else return 0; }
    for (int i = 0; i < NQFX; i++) if (E_qfx[i] && eff == E_qfx[i]) return i + 1;
    return 0;
}
static int ResApplied(void* res) { if (!res) return 0; if (*(u32*)res & 0x100) return 1; u8* b = *(u8**)((u8*)res + 8); u8* e = *(u8**)((u8*)res + 16); return b && e > b; }   // 게임 로그: 걸린 멍해짐 = 결과 256(0x100), 빗나감 = 0
static void ResLog(const char* what, void* res) {
    if (g_qfxLog >= 60) return; g_qfxLog++;
    char m[200]; char* p = addStr(m, what); p = addStr(p, " 결과 "); p = addNum(p, res ? *(u32*)res : -1); p = addStr(p, " / 목록 ");
    p = addNum(p, res ? (long long)((*(u8**)((u8*)res + 16) - *(u8**)((u8*)res + 8)) / 4) : -1); *p = 0; Log(m);
}

static void* q_fang[4]; static int q_fangN; static int g_hlog;
// 세월의 잔: 차례 끝 'HBTK Hourglass Bonus' 가 추가 행동 차례 끝에도 또 붙어 무한 반복 -> 영웅별로 번갈아(주고/막고) 적용.
// 전투 시작 'HBTK Hourglass Reset' 이 그 영웅 번갈이를 '다음 = 줌' 으로 초기화.
static void *E_hgBonus, *E_hgReset; static void* g_hgHero[8]; static u8 g_hgSkip[8]; static int g_hgLog;
static int HgSlot(void* h) {
    for (int i = 0; i < 8; i++) if (g_hgHero[i] == h) return i;
    for (int i = 0; i < 8; i++) if (!g_hgHero[i]) { g_hgHero[i] = h; g_hgSkip[i] = 0; return i; }
    g_hgHero[0] = h; g_hgSkip[0] = 0; return 0;
}
static void* ZeroRes(void* res) { if (res) { *(u32*)res = 0; *(u64*)((u8*)res + 8) = 0; *(u64*)((u8*)res + 16) = 0; *(u64*)((u8*)res + 24) = 0; } return res; }
static int g_frameNo;
static int IsSummon(void* h);
static void QueueFall(void* h);
static void* q_wg[4]; static int q_wgN;   // 2026-12-21 소환 성전사 장신구: 아군 기술(성스러운 가호) 쓴 성전사
static void* E_wAegis; static void* E_wGod; static int g_wgLog;
static void* E_wFormChk; static void* E_wForm; static int MonIsCorpse(u8* m); static void** Monsters(void*** e);
static u32 RankMask(void* a);
typedef float (*MaxHpFn2)(void* p, int n, char b);
#define RVA_MAXHP2 0x4C3F20u
static int EstateGold(void);
static void* E_tbon[5]; static int g_tbonLog; static void* E_restless; static void* E_restAct; static void* E_spyShuf; static int g_spyShLog; static u32 Bsf32(u32 v); static void* g_restH[8]; static int g_restN; static int g_rsLog; static u32 g_rng = 0x1234567u; static void* E_bwRes; static void* E_bwMain; static int g_bwrLog;
static void* g_ktSense; static int g_ktLog; static int g_ktKing; static void KtSignal(void* hero, const char* why); static void KtRestore(const char* why); static int KtIsDodge(void* e); static void* E_ktStress;
static void ApplyH(void* eff, void* perf, void* targ, int hit);
static int IsSummon(void* h); static void QueueFall(void* h); static int g_killLog;
static void* EffHook(void* res, void* prng, void* perf, void* targ, void* eff, float roll, char b1, float mul, int src, u32 u, char b2, char b3) {
    int dz = 0;
    // 2026-12-22 소환 성전사 + 즉사 효과(.kill, 예: 어둠의 심장 '조물주에게 오라' kill_target):
    //   원작 즉사는 피해 함수를 거치지 않고 체력을 바로 0 으로 만듦(exe+0x4C62E9: 효과+0x1F0 .kill > 0 -> 영웅+0x1581=1, 체력 0)
    //   -> 피해 함수의 '체력 1 로 버티고 퇴장' 보호를 건너뛰어 원작 사망 처리(묘지·명부)로 갈 수 있음. 여기서 막고 똑같이 퇴장 처리.
    if (targ && IsSummon(targ) && eff && Readable((u8*)eff + 0x1F0, 4) && *(int*)((u8*)eff + 0x1F0) > 0) {
        float* hp = (float*)((u8*)targ + OFF_HP);
        if (*hp > 1.0f) *hp = 1.0f;
        QueueFall(targ);
        if (g_killLog < 20) { g_killLog++; Log("소집령: 소환 성전사가 즉사 효과를 받음 -> 원작 사망 대신 퇴장"); }
        return ZeroRes(res);
    }
    if (g_ktKing && eff) { if (!E_ktStress) E_ktStress = FE("HB King Trick Stress"); if (eff == E_ktStress) KtRestore("왕이 잔재주를 씀"); }
    if (!g_in && eff && perf && IsHero(perf)) {
        // 03:20 감자자루: 장신구 버프가 공격 추가효과로 "HBTK Treasury Bonus 1~5" 를 모두 부름 -> 영지 골드 10만당 1(최대 5)에 맞는 하나만 통과
        if (!E_tbon[4]) for (int k = 0; k < 5; k++) { char n2[40]; char* p2 = addStr(n2, "HBTK Treasury Bonus "); p2 = addNum(p2, k + 1); *p2 = 0; E_tbon[k] = FE(n2); }
        // 12-19 16:10 갈팡질팡(hb_restless): 효과 확률 10% 가 '이동 저항' 판정이라 실패할 때마다(약 90%) 이동 저항 표시가 뜸
        //   -> 효과는 100% 로 두고 여기서 10% 를 굴림. 실패는 조용히 막고, 통과할 때만 실제 자리 이동(진짜 저항일 때만 표시)
        // 12-19 18:20 갈팡질팡: 기벽 행동(10%, 대사) 효과 "HB Quirk Restless Act" 를 여기서 받아 그 영웅을 '이동 예약'으로 표시만 하고 막음.
        //   실제 이동은 버프 HBQ_RESTLESS 의 차례 끝 효과 "HB Quirk Restless Shuffle"(1000%) - 예약된 영웅만 통과, 나머지는 조용히 막음.
        //   (기벽 행동으로 거는 자리 이동 효과는 게임에서 이동이 안 됐음 - 17:45 판 사용자 확인)
        if (g_ktKing && KtIsDodge(eff)) KtSignal(perf, "효과 적용");
        if (!E_restless) { E_restless = FE("HB Quirk Restless Shuffle"); E_restAct = FE("HB Quirk Restless Act"); }
        if (E_restAct && eff == E_restAct) {
            int i; for (i = 0; i < g_restN; i++) if (g_restH[i] == perf) break;
            if (i == g_restN && g_restN < 8) g_restH[g_restN++] = perf;
            if (g_rsLog < 30) { g_rsLog++; Log("갈팡질팡: 기벽 행동(대사) -> 이번 차례 끝에 자리 이동 예약"); }
            return ZeroRes(res);
        }
        if (E_restless && eff == E_restless) {
            int i; for (i = 0; i < g_restN; i++) if (g_restH[i] == perf) break;
            if (i == g_restN) return ZeroRes(res);
            g_restH[i] = g_restH[--g_restN];
            if (g_rsLog < 30) { g_rsLog++; Log("갈팡질팡: 차례 끝 -> 무작위 자리 이동"); }
            return g_next(res, prng, perf, targ, eff, roll, b1, mul, src, u, b2, b3);
        }
        // 2026-12-24 17:15 이중 첩자의 가면 자리 섞기: 원작 .shuffletarget 은 같은 자리를 뽑으면 안 움직임 (사용자: 반드시 자리 바꾸게)
        //   원작 효과를 먼저 돌린 뒤 이동 예약(영웅+0x108C)이 없거나 지금 자리(+0x1088)와 같으면 다른 아군 자리 중 하나로 예약을 바꿔 넣음
        if (!E_spyShuf) E_spyShuf = FE("HBTK Spy Shuffle");
        if (E_spyShuf && eff == E_spyShuf) {
            void* r = g_next(res, prng, perf, targ, eff, roll, b1, mul, src, u, b2, b3);
            u32 cur = *(u32*)((u8*)perf + 0x1088) & 0xF; u32* pend = (u32*)((u8*)perf + 0x108C); u32 before = *pend;
            int n = 0; void** e; void** b = Heroes(&e);
            if (b) for (void** q = b; q < e; q++) if (IsHero(*q)) n++;
            if (n > 4) n = 4;
            if (cur && n > 1 && (!(*pend & 0xF) || (*pend & 0xF) == cur)) {
                u32 ci = Bsf32(cur), k;
                g_rng = g_rng * 1103515245u + 12345u + (u32)g_frameNo;
                k = (g_rng >> 16) % (u32)(n - 1); if (k >= ci) k++;
                *pend = 1u << k;
            }
            if (g_spyShLog < 40) { g_spyShLog++; char m[120]; char* t = addStr(m, "이중 첩자의 가면: 자리 섞기 지금 "); t = addNum(t, cur); t = addStr(t, ", 원작 예약 "); t = addNum(t, before); t = addStr(t, " -> "); t = addNum(t, *pend); t = addStr(t, ", 아군 "); t = addNum(t, n); *t = 0; Log(m); }
            return r;
        }
        // 12-19 15:30 피의 대가 상처: 약화 판정에서 저항되면 '약화 저항' 표시용 효과(확률 0% 약화)를 이어서 건다
        if (!E_bwRes) { E_bwRes = FE("HBTK Blood Wound Resist Show"); E_bwMain = FE("HBTK Blood Wound"); }
        if (E_bwMain && eff == E_bwMain) {
            void* r = g_next(res, prng, perf, targ, eff, roll, b1, mul, src, u, b2, b3);
            int ok = ResApplied(r);
            if (g_bwrLog < 40) { g_bwrLog++; char m[120]; char* p = addStr(m, "피의 대가 상처: 맞음 "); p = addNum(p, b1); p = addStr(p, ", 결과 "); p = addNum(p, r ? *(u32*)r : -1); p = addStr(p, ok ? " -> 걸림" : " -> 안 걸림"); *p = 0; Log(m); }
            if (b1 && !ok && E_bwRes && targ) ApplyH(E_bwRes, perf, targ, 1);
            return r;
        }
        for (int k = 0; k < 5; k++) if (E_tbon[k] && eff == E_tbon[k]) {
            int gold = EstateGold(); int n = gold < 0 ? 0 : gold / 100000; if (n > 5) n = 5;
            if (k + 1 != n) return ZeroRes(res);
            if (g_tbonLog < 30) { g_tbonLog++; char m[80]; char* p = addStr(m, "왕실 금고 열쇠: 따로 피해 "); p = addNum(p, n); *p = 0; Log(m); }
            return g_next(res, prng, perf, targ, eff, roll, b1, mul, src, u, b2, b3);
        }
        if (!E_hgBonus) { E_hgBonus = FE("HBTK Hourglass Bonus"); E_hgReset = FE("HBTK Hourglass Reset"); }
        if (E_hgReset && eff == E_hgReset) { int i = HgSlot(perf); g_hgSkip[i] = 0; return ZeroRes(res); }
        if (E_hgBonus && eff == E_hgBonus) {
            int i = HgSlot(perf);
            if (g_hgSkip[i]) { g_hgSkip[i] = 0; if (g_hgLog < 40) { g_hgLog++; Log("세월의 잔: 추가 행동 차례 끝 -> 더 안 줌"); } return ZeroRes(res); }
            g_hgSkip[i] = 1; if (g_hgLog < 40) { g_hgLog++; Log("세월의 잔: 기본 차례 끝 -> 추가 행동 1회"); }
            return g_next(res, prng, perf, targ, eff, roll, b1, mul, src, u, b2, b3);
        }
        int qi = IsQuirkFx(eff);
        if (qi) {
            void* r = g_next(res, prng, perf, targ, eff, roll, b1, mul, src, u, b2, b3);
            ResLog(kQuirkFx[qi - 1], r);
            if (ResApplied(r)) QueueSfx(SFX_QUIRK);
            return r;
        }
    }
    if (!g_in && eff && perf && IsHero(perf)) {
        u32 bits = Bits(perf);
        if (bits) {
            LookUp();
            if (eff && E_fangKill && eff == E_fangKill) {
                if ((bits & B_FANG) && q_fangN < 4) q_fang[q_fangN++] = perf;
                if (res) { *(u32*)res = 0; *(u64*)((u8*)res + 8) = 0; *(u64*)((u8*)res + 16) = 0; *(u64*)((u8*)res + 24) = 0; }
                return res;
            }
            if (bits & B_WFORM) {   // 2026-12-21 기벽 '대열의 우위': 차례 시작 더미 효과 -> 살아 있는 아군 수 > 살아 있는 적 수(시체 빼고)면 이번 차례 피해 +20%
                if (!E_wFormChk) { E_wFormChk = FE("HBW Formation Check"); E_wForm = FE("HBW Formation Dmg"); }
                if (E_wFormChk && eff == E_wFormChk) {
                    int nh = 0, nm = 0; void** e; void** b = Heroes(&e);
                    if (b) for (void** q = b; q < e; q++) if (IsHero(*q) && *(float*)((u8*)*q + OFF_HP) > 0.0f) nh++;
                    b = Monsters(&e);
                    if (b) for (void** q = b; q < e; q++) if (*q && Readable(*q, 0x1100) && *(float*)((u8*)*q + OFF_HP) > 0.0f && !MonIsCorpse((u8*)*q)) nm++;
                    if (nh > nm && E_wForm) Apply(E_wForm, perf, perf);
                    if (g_wgLog < 60) { g_wgLog++; char m[96]; char* t = addStr(m, "대열의 우위: 아군 "); t = addNum(t, nh); t = addStr(t, " / 적 "); t = addNum(t, nm); t = addStr(t, nh > nm ? " -> 피해 +20%" : " -> 없음"); *t = 0; Log(m); }
                    if (res) { *(u32*)res = 0; *(u64*)((u8*)res + 8) = 0; *(u64*)((u8*)res + 16) = 0; *(u64*)((u8*)res + 24) = 0; }
                    return res;
                }
            }
            if (eff && (eff == E_tStart || eff == E_tEnd)) {
                if (eff == E_tStart) TurnStart(perf); else { if (perf == g_spyHero) g_spyHero = 0; if (perf == g_turnHero) TurnEnd(); }
                if (res) { *(u32*)res = 0; *(u64*)((u8*)res + 8) = 0; *(u64*)((u8*)res + 16) = 0; *(u64*)((u8*)res + 24) = 0; }
                return res;
            }
            if (bits & B_CLAPPER) {
                for (int k = 0; k < 5; k++) if (E_stun[k] && eff == E_stun[k] && E_daze[k]) {
                    eff = E_daze[k]; dz = 1;
                    if (g_logN < 60) { g_logN++; Log("참회의 종추: 기절 -> 멍해짐"); }
                    break;
                }
            }
            if (bits & B_FLARE) {
                for (int k = 0; k < E_flareN; k++) if (eff == E_flare[k]) {
                    int i; for (i = 0; i < q_flareN; i++) if (q_flare[i] == perf) break;
                    if (i == q_flareN && q_flareN < 4) q_flare[q_flareN++] = perf;
                    if (res) { *(u32*)res = 0; *(u64*)((u8*)res + 8) = 0; *(u64*)((u8*)res + 16) = 0; *(u64*)((u8*)res + 24) = 0; }
                    return res;
                }
            }
            if ((bits & (B_WBODY | B_WGOD)) && IsSummon(perf)) {   // 2026-12-21 단련된 육체/여신의 가호: 성스러운 가호(아군 기술) 시전 -> 프레임에서 처리(한 번만)
                if (!E_wAegis) { E_wAegis = FE("HB Paladin Aegis 1"); E_wGod = FE("HBW Goddess Bless"); }
                if (E_wAegis && eff == E_wAegis) { int i; for (i = 0; i < q_wgN; i++) if (q_wg[i] == perf) break; if (i == q_wgN && q_wgN < 4) q_wg[q_wgN++] = perf; }
            }
            if ((bits & B_CAPTAIN) && E_maaGuard && eff == E_maaGuard && q_capN < 4) {
                q_cap[q_capN].perf = perf; q_cap[q_capN].targ = targ; q_capN++;
            }
        }
    }
    if (dz) { void* r = g_next(res, prng, perf, targ, eff, roll, b1, mul, src, u, b2, b3); ResLog("면죄부 멍해짐", r); if (ResApplied(r)) QueueSfx(SFX_DAZE); return r; }
    return g_next(res, prng, perf, targ, eff, roll, b1, mul, src, u, b2, b3);
}

// ---------- 피해 ----------
static int g_rodFrame, g_rodDone, g_rlog;
static void* q_chal[8]; static int q_chalV[8]; static int q_chalN;
static int IsAttackType(int t) { return t == 4 || t == 5 || t == 7 || t == 19; }
static void** Monsters(void*** end) {
    u8* r = *(u8**)(g_base + RVA_RAID); if (!r || !Readable(r, 0x4900)) return 0;
    void** b = *(void***)(r + 0x48D0); void** e = *(void***)(r + 0x48D8);
    if (!b || e <= b || e - b > 16) return 0; *end = e; return b;
}
// 지금 공격 중인 몬스터의 기술이 범위 공격(.target ~ , 기술+0x3A8 & 0x100)인지
#define RVA_SKILL_VT2 0xE87590u   // ※ 2026-12-15 확인: 이건 ActorClass 가상함수표. 기술(ActorCombatSkill, 0x510)에는 가상함수표가 없음 -> IsSkillPtr 로 판정
static int IsSkillPtr(u8* sk) {
    if (!sk || ((u64)sk & 7) || !Readable(sk, 0x420)) return 0;
    const char* id = (const char*)sk + 8; int n = 0;
    while (n < 64 && id[n]) { char c = id[n]; if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) return 0; n++; }
    if (n == 0 || n >= 64) return 0;
    const char* t = (const char*)sk + 0x50; int m = 0;
    while (m < 32 && t[m]) { char c = t[m]; if (!((c >= 'a' && c <= 'z') || c == '_')) return 0; m++; }
    return m < 32;
}
static void* g_lastAct; static void* g_prevSk[16]; static void* g_prevM[16];
static int AttackIsAoE(void) {
    void** e; void** b = Monsters(&e); if (!b) return 0;
    void* only = 0; int cnt = 0;
    for (void** p = b; p < e; p++) {
        u8* m = *p; if (!m || !Readable(m, 0x8F0)) continue;
        u8* sk = *(u8**)(m + 0x8E0);
        if (IsSkillPtr(sk)) { cnt++; only = m; }
    }
    u8* m = cnt == 1 ? (u8*)only : (u8*)g_lastAct;
    if (!m || !Readable(m, 0x8F0)) return 0;
    u8* sk = *(u8**)(m + 0x8E0);
    if (!IsSkillPtr(sk)) return 0;
    // 2026-12-21 희생의 부적: 4열 전체 범위(.target ~1234 = +0x3A8 이 0x10F 모두)일 때만 (사용자: 일부 광역 말고 4열 전체 광역만). 파서 exe+0x487490: 1/2/4/8 = 1~4열, 0x100 = ~
    int aoe = ((*(u32*)(sk + 0x3A8) & 0x10F) == 0x10F) && !sk[0x90];
    if (g_rlog < 20) { g_rlog++; char t[160]; char* p = addStr(t, "피뢰침 판정: 기술 "); p = addStr(p, (char*)sk + 8); p = addStr(p, aoe ? " 4열 전체 범위" : " 해당 없음"); p = addStr(p, ", 후보 "); p = addNum(p, cnt); *p = 0; Log(t); }
    return aoe;
}
// 03:10 같은 프레임(같은 공격) 안에서 한 적에게 두 번 걸지 않게
static void* g_dtf[16]; static int g_dtfK[16]; static int g_dtfN, g_dtfFrame = -1;
static int DoneThisFrame(void* t, int kind) {
    if (g_dtfFrame != g_frameNo) { g_dtfFrame = g_frameNo; g_dtfN = 0; }
    for (int i = 0; i < g_dtfN; i++) if (g_dtf[i] == t && g_dtfK[i] == kind) return 1;
    if (g_dtfN < 16) { g_dtf[g_dtfN] = t; g_dtfK[g_dtfN] = kind; g_dtfN++; }
    return 0;
}
// 03:10 고정 피해가 진짜 들어갔는지: 건 직후 체력과 2초 뒤 체력을 로그에 남김
static void* g_vfT[8]; static float g_vfHp[8]; static int g_vfN_[8]; static int g_vfAt[8]; static int g_vfN, g_vfLog;
static void VerifyAdd(void* t, float hp, int n) { if (g_vfN < 8) { g_vfT[g_vfN] = t; g_vfHp[g_vfN] = hp; g_vfN_[g_vfN] = n; g_vfAt[g_vfN] = g_frameNo + 120; g_vfN++; } }
static void* RodWearer(void) { void** e; void** b = Heroes(&e); if (!b) return 0; for (void** p = b; p < e; p++) if (IsHero(*p) && (Bits(*p) & B_ROD) && *(float*)((u8*)*p + OFF_HP) > 0.0f) return *p; return 0; }
static int g_inRod;
static void* HeroDmg(void* self, void* prng, float dmg, const int* dtype, u32 u, const int* stype, char b, void* src) {
    // 피뢰침(희생의 부적): 적의 4열 전체 범위 공격은 이 프레임의 첫 한 대만 착용자가 (피해 +30%) 받고 나머지는 0
    if (!g_inRod && self && dtype && dmg > 0.0f && IsAttackType(*dtype)) {
        void* rod = RodWearer();
        if (rod && AttackIsAoE()) {
            if (g_rodFrame != g_frameNo) { g_rodFrame = g_frameNo; g_rodDone = 0; }
            if (!g_rodDone) {
                g_rodDone = 1; g_inRod = 1;
                void* r0 = HeroDmg(rod, prng, dmg * 1.3f, dtype, u, stype, b, src);
                g_inRod = 0;
                if (self == rod) return r0;
            }
            dmg = 0.0f;
        }
    }
    if (self && dmg > 0.0f && IsSummon(self)) {   // 2026-12-21 소환 성전사: 죽을 피해면 원작 사망 처리(묘지·명부·스트레스) 대신 체력 1 로 버티고 잠시 뒤 전장에서 사라짐
        float h0 = *(float*)((u8*)self + OFF_HP);
        if (dmg >= h0) { dmg = h0 > 1.0f ? h0 - 1.0f : 0.0f; QueueFall(self); }
    }
    float hp0 = self ? *(float*)((u8*)self + OFF_HP) : 0.0f;
    u32 bits = self ? Bits(self) : 0;
    // 피 흘리는 성배: 받는 체력 피해의 절반은 스트레스로
    if ((bits & B_CHALICE) && dmg > 0.0f) {
        float half = dmg * 0.5f; dmg -= half;
        int sv = (int)(half + 0.5f); if (sv > 40) sv = 40;
        if (sv > 0 && q_chalN < 8) { q_chal[q_chalN] = self; q_chalV[q_chalN] = sv; q_chalN++; }
    }
    void* r = g_heroOrig(self, prng, dmg, dtype, u, stype, b, src);
    if (self && hp0 > 0.0f && *(float*)((u8*)self + OFF_HP) <= 0.0f && (bits & B_SHROUD)) {
        int used = 0; for (int i = 0; i < used_shroudN; i++) if (used_shroud[i] == self) used = 1;
        if (!used && q_shroudN < 4) { q_shroud[q_shroudN].hero = self; q_shroud[q_shroudN].wait = 20; q_shroudN++; }
    }
    return r;
}
#define OFF_SK_TYPE   0x50
static int g_inTreas, g_tsLog; static void* q_tf[8]; static void* q_tfH[8]; static int q_tfV[8]; static int q_tfN; static void* E_tfix[5];
static void* g_trDone[8]; static int g_trDoneN; static int g_trN[8];
static void* q_bw[8]; static void* q_bwH[8]; static int q_bwN, g_bwLog; static void* E_bloodWound;
static int s_eq64(const char* a, const char* b);
static int IsWoundType(int t) { return t == 4 || t == 5 || t == 7 || t == 17 || t == 19; }
static int g_wlog, g_inSplit, g_inChain, g_clog;
static u32 RankMask(void* a) { return *(u32*)((u8*)a + 0x1088) & 0xF; }
// ---------- 성기사단 소집령 (2026-12-21 실험): 착용자가 적을 처치하면 영웅 쪽 빈 열에 '왕국 성전사' 소환 ----------
// 원작 소환(summon_monsters)은 적 쪽 고정이라 직접 만듦:
//   새 영웅 = Roster::GenerateRandomHero(exe+0x58AA70; 명부, 결과 버퍼 0x15A8, 직업 id(직업+0xD4), 1, 0)  직업 목록 exe+0x2C3C308(.. +0x310)
//   원정 시작 때 영웅마다 하는 일 흉내(Party::OnRaidStart exe+0x602CD0): 열 비트 exe+0x47ED90, 영웅 원정 준비 exe+0x5CD320,
//   그림(스파인) 만들기 exe+0x47BDB0, 능력치 다시 계산 exe+0x480540(영웅,0,0,0)
//   원정대 목록(원정+0x8) 끝에 넣고, 마녀 솥에서 풀려난 영웅 복귀와 같은 자리 정리 exe+0x5B8F80(원정+0x4898, 0.0, 0, 1, 1)
//   영웅 이름 = 영웅+0x8 char[64].  얼굴 방향 영웅+0xA70 = 1.0
// 턴: 원작 기벽 행동 random_command(턴 시작 자동 기술 + 대사 str_random_command_hb_writ_knight) - 위 ActOutEach 에서 소환 영웅에게만 넣음
// 안전: 소환 영웅은 체력 1 아래로 안 내려감(원작 사망 처리 피함). 전투가 끝나거나 진짜 영웅이 없으면 원정대 목록에서 뺌(메모리는 그대로 둠)
#define RVA_CAMPAIGN2   0x118E138u
#define RVA_ROSTERFLAG  0x2A6D4BBu
#define RVA_GENHERO     0x58AA70u
#define RVA_HERO_RINIT  0x5CD320u
#define RVA_SETRANK     0x47ED90u
#define RVA_LOADDISP    0x47BDB0u
#define RVA_RECALC      0x480540u
#define RVA_ARRANGE     0x5B8F80u
#define RVA_VECGROW2    0x239AA0u
typedef void* (*GenHeroFn)(void* roster, void* out, int classId, char b, void* map);
typedef void  (*V1Fn)(void*);
typedef void  (*SetRankFn)(void*, u32);
typedef void  (*RecalcFn)(void*, void*, void*, void*);
typedef void  (*ArrangeFn)(void* battle, float t, void* tl, char a, char b);
typedef void* (*VecGrow2Fn)(void* vec, void* where, void* val);
static void* g_sum[4]; static int g_sumN; static int q_sum, q_sumAt, q_sumMin, g_wlogs;
static void* g_killed[4]; static int g_killN;
static void WritEquip(u8* h, int tier); static void WritQuirks(u8* h);
#define RVA_SPAWNFX   0x778AF0u   // void f(전투 화면 *(exe+0x118E570), 배우, 1 서서히 나타남, 1 등장 이펙트 fx/monster_spawn) - 원작 몬스터 등장(exe+0x5FE1AD)과 같음. 직업+0x3C2(.show_spawn_fx) 켜져 있어야 이펙트
#define RVA_SPAWNDISP 0x118E570u
typedef void (*SpawnFxFn)(void* disp, void* actor, char fade, char fx);
static int IsSummon(void* h) { if (!h) return 0; for (int i = 0; i < g_sumN; i++) if (g_sum[i] == h) return 1; return 0; }
static void* g_fall[4]; static int g_fallAt[4]; static int g_fallN;
static void QueueFall(void* h) { for (int i = 0; i < g_fallN; i++) if (g_fall[i] == h) return; if (g_fallN < 4) { g_fall[g_fallN] = h; g_fallAt[g_fallN] = g_frameNo + 45; g_fallN++; } }
// 던전 등급: 지금 전투 몬스터 직업 id 끝 글자 _A(견습) _B(베테랑) _C(챔피언 이상), _G(성문 소환병 = B 복사) -> 1/2/3
typedef u8* (*GetClsFn)(void*);
// 2026-12-22 보스방(성문대장 _A, 고해집행관 _A, 노란옷의 왕 _A)에서 견습으로 잘못 잡히던 문제 -> 원정 난이도를 먼저 봄.
//   원정 객체 *(exe+0x118E2C8) +0x52C0 = 퀘스트, +0x118 = 난이도(1 견습, 3 베테랑, 5 챔피언, 6 가장어려움)
//   (exe+0x3D8260 이 같은 퀘스트를 그림 읽기 0x75F550 에 넘김 = hb_castletex 가 읽는 값과 같음). 못 읽을 때만 몬스터 이름 끝 글자로.
static int g_tierLog;
static int DungeonTier(void) {
    {
        u8* r = *(u8**)(g_base + RVA_RAID);
        u8* q = (r && Readable(r + 0x52C0, 8)) ? *(u8**)(r + 0x52C0) : 0;
        if (q && Readable(q + 0x118, 4)) {
            int d = *(int*)(q + 0x118);
            if (d >= 1 && d <= 9) {
                int t = d <= 2 ? 1 : d <= 4 ? 2 : 3;
                if (g_tierLog < 50) { g_tierLog++; char m[96]; char* p = addStr(m, "소집령: 원정 난이도 "); p = addNum(p, d); p = addStr(p, " -> 등급 "); p = addNum(p, t); *p = 0; Log(m); }
                return t;
            }
        }
    }
    void** e; void** b = Monsters(&e); int t = 0;
    if (!b) return 1;
    for (void** p = b; p < e; p++) {
        u8* m = *p; if (!m || !Readable(m, 0x1100)) continue;
        u8* cls = ((GetClsFn)((*(void***)m)[6]))(m);
        if (!cls || !Readable(cls, 0x50)) continue;
        const char* n = (const char*)cls + 8; int L = 0; while (L < 63 && n[L]) L++;
        if (L < 3 || n[L - 2] != '_') continue;
        char c = n[L - 1]; int v = c == 'A' ? 1 : (c == 'B' || c == 'G') ? 2 : c == 'C' ? 3 : 0;
        if (v > t) t = v;
    }
    return t ? t : 1;
}
static void WLog(const char* a, long long v) { if (g_wlogs >= 200) return; g_wlogs++; char m[200]; char* p = addStr(m, "소집령: "); p = addStr(p, a); if (v != -999) { p = addStr(p, " "); p = addNum(p, v); } *p = 0; Log(m); }
static int StrEqN(const char* a, const char* b, int n) { for (int i = 0; i < n; i++) { if (a[i] != b[i]) return 0; if (!a[i]) return 1; } return 1; }
static int MonIsCorpse(u8* m) {
    if (!m || !Readable(m, 0x1470)) return 0;
    const char* nm = (const char*)m + 8; for (int i = 0; i < 58 && nm[i]; i++) if (StrEqN(nm + i, "corpse", 6)) return 1;
    u8* cls = *(u8**)(m + 0x1468);
    if (cls && Readable(cls, 0x50)) { const char* cn = (const char*)cls + 8; for (int i = 0; i < 58 && cn[i]; i++) if (StrEqN(cn + i, "corpse", 6)) return 1; }
    return 0;
}
static void GloveKill(void* self, void* h);
static void WritKillCheck(void* self, float hpBefore) {
    if (!self || hpBefore <= 0.0f || *(float*)((u8*)self + OFF_HP) > 0.0f) return;
    void* h = g_turnHero;
    GloveKill(self, h);
    if (!h || !IsHero(h) || IsSummon(h) || !(Bits(h) & B_WRIT)) return;
    if (MonIsCorpse((u8*)self)) { WLog("시체 처치는 소환 안 함", -999); return; }
    if (q_sum < 3) q_sum++;
    // 2026-12-21 사용자: 1.5초 고정 대신 '처치 후 화면 확대가 풀리면 바로' -> 쓰러진 적이 전투 목록에서 빠지거나(시체로 바뀜 포함) 체력 있는 자리로 바뀌면 소환.
    //   혹시 못 알아채면 4초 뒤 그냥 소환(안전장치). 최소 0.2초.
    if (g_killN < 4) g_killed[g_killN++] = self;
    q_sumMin = g_frameNo + 12;
    q_sumAt = g_frameNo + 240;
    WLog("착용자가 적 처치 -> 소환 예약", q_sum);
}
static int WritClassId(void) {
    int alt = *(u8*)(g_base + RVA_ROSTERFLAG);
    u8** b = *(u8***)(g_base + (alt ? 0x2C3C2E8u : 0x2C3C308u));
    u8** e = *(u8***)(g_base + (alt ? 0x2C3C2F0u : 0x2C3C310u));
    if (!b || e <= b || e - b > 200 || !Readable(b, (SIZE_T)((e - b) * 8))) { WLog("직업 목록 못 읽음", -999); return 0; }
    for (u8** p = b; p < e; p++) {
        u8* c = *p; if (!c || !Readable(c, 0xE0)) continue;
        if (StrEqN((char*)c + 8, "hb_writ_paladin", 16) || StrEqN((char*)c + 0x48, "hb_writ_paladin", 16)) return *(int*)(c + 0xD4);
    }
    WLog("소환 전용 직업 hb_writ_paladin 을 못 찾음, 직업 수", e - b);
    return 0;
}
static int PartyReal(int* total) {
    void** e; void** b = Heroes(&e); int n = 0, t = 0; if (!b) { *total = 0; return 0; }
    for (void** p = b; p < e; p++) if (IsHero(*p)) { t++; if (!IsSummon(*p)) n++; }
    *total = t; return n;
}
static void SummonKnight(void) {
    u8* r = *(u8**)(g_base + RVA_RAID); if (!r || !Readable(r, 0x4900)) return;
    int total; int real = PartyReal(&total);
    if (real <= 0) return;
    if (total >= 4) { WLog("빈 열 없음 - 소환 안 함", total); return; }
    int cid = WritClassId(); if (cid == 0) return;
    u8* camp = *(u8**)(g_base + RVA_CAMPAIGN2); if (!camp) return;
    u8* roster = camp + (*(u8*)(g_base + RVA_ROSTERFLAG) ? 0x728 : 0);
    u8* h = (u8*)VirtualAlloc(0, 0x2000, 0x3000, 0x04);   // 0 으로 채워짐 (원작도 0x15A8 을 0 으로 채우고 부름)
    if (!h) return;
    WLog("영웅 만들기 시작, 직업 id", cid);
    {   // 2026-12-23 17:55 행동자 번호 겹침 방지 (17:15 판의 '번호를 0x7FFE0000 으로 바꾸기'는 기술 잠김·후퇴 때 튕김 의심 -> 되돌림)
        //  몬스터 번호 = 만들 때의 명부 다음 번호(+0x58) + 원정 몬스터 카운터(전투 raid+0x4898 +0x2D4, exe 0x5AD463~0x5AD488).
        //  원작 영웅 생성은 번호 = 명부 다음 번호, 그 뒤 +1 -> 이미 나온 적 번호와 겹칠 수 있음(대기열 효과가 소환 성전사에게 감).
        //  만들기 전에 다음 번호를 (카운터 + 16) 만큼 앞당겨, 소환 번호가 지금까지 나온 모든 적 번호보다 크게 함.
        int* pn = (int*)(roster + 0x58); int cnt = 0;
        if (Readable(r + 0x4898 + 0x2D4, 4)) cnt = *(int*)(r + 0x4898 + 0x2D4);
        if (cnt < 0 || cnt > 100000) cnt = 0;
        WLog("명부 다음 번호(전)", *pn); WLog("원정 몬스터 카운터", cnt);
        *pn += cnt + 16;
    }
    ((GenHeroFn)(g_base + RVA_GENHERO))(roster, h, cid, 1, 0);
    WLog("소환 성전사 행동자 번호", *(int*)(h + 0x137C));
    if (*(u64*)h != (u64)(g_base + RVA_HERO_VT) || !*(void**)(h + 0x1320)) { WLog("영웅 만들기 실패 (메모리 버림)", -999); return; }
    // 이름은 원작이 만든 무작위 이름 그대로 (2026-12-21 사용자 요청)
    // 그림이 왕국 성기사 몬스터(왼쪽을 봄)라서 얼굴 방향 -1 (원작 몬스터 쪽 영웅과 같은 값) -> 오른쪽을 보게
    *(u64*)(h + 0xA70) = 0xBF800000u; *(u32*)(h + 0xA78) = 0;
    // 던전 등급별 무기·갑옷 단계 (직업 데이터: 0 = 왕국 성기사 A, 2 = B, 4 = C 수치)
    int tier = DungeonTier();
    WLog("던전 등급(1 견습 2 베테랑 3 챔피언)", tier);
    *(int*)(h + 0x132C) = (tier - 1) * 2;   // weapon_rank
    *(int*)(h + 0x1330) = (tier - 1) * 2;   // armour_rank
    ((SetRankFn)(g_base + RVA_SETRANK))(h, 1u << total);
    WLog("열 지정", total + 1);
    ((V1Fn)(g_base + RVA_HERO_RINIT))(h);
    WLog("원정 준비 끝, 체력", (long long)*(float*)(h + OFF_HP));
    ((V1Fn)(g_base + RVA_LOADDISP))(h);
    WLog("그림 만들기 끝", -999);
    ((RecalcFn)(g_base + RVA_RECALC))(h, 0, 0, 0);
    WritEquip(h, tier);   // 2026-12-21 등급별 전용 장신구 2개 장착
    WritQuirks(h);        // 2026-12-21 전용 기벽 (긍정 3 + 도벽)
    // 원정대 목록(원정+0x8 begin, +0x10 end, +0x18 cap) 끝에 넣기
    u8* vec = r + 0x8;
    void** be = *(void***)(vec + 8); void** cap = *(void***)(vec + 16);
    void* val = h;
    if (be && cap && be < cap) { *be = val; *(void***)(vec + 8) = be + 1; }
    else ((VecGrow2Fn)(g_base + RVA_VECGROW2))(vec, be, &val);
    g_sum[g_sumN++] = h;
    WLog("원정대에 넣음, 영웅 수", total + 1);
    ((ArrangeFn)(g_base + RVA_ARRANGE))(r + 0x4898, 0.0f, 0, 1, 1);
    WLog("자리 정리 끝, 열 비트", *(u32*)(h + 0x1088) & 0xF);
    {   // 2026-12-21 적 등장 이펙트(fx/monster_spawn) + 서서히 나타남
        void* disp = *(void**)(g_base + RVA_SPAWNDISP);
        u8* hc = ((GetClsFn)((*(void***)h)[6]))(h);
        if (disp && hc && Readable(hc + 0x3C2, 1)) { hc[0x3C2] = 1; ((SpawnFxFn)(g_base + RVA_SPAWNFX))(disp, h, 1, 1); WLog("등장 이펙트", -999); }
        else WLog("등장 이펙트 못 씀(화면/직업 없음)", -999);
    }
    {   // 장신구(최대 체력 +30 등) 반영 뒤 체력 가득
        ((RecalcFn)(g_base + RVA_RECALC))(h, 0, 0, 0);
        float mx = ((MaxHpFn2)(g_base + RVA_MAXHP2))(h + 0x768, *(int*)(h + 0x790), 1);
        if (mx > 0.0f && mx < 1000.0f) *(float*)(h + OFF_HP) = mx;
        WLog("장신구 반영 뒤 최대 체력", (long long)mx);
    }
    if (tier >= 2) {
        void* te = FE(tier == 2 ? "HBW Knight Tier 2" : "HBW Knight Tier 3");
        if (te) {
            Apply(te, h, h);
            ((RecalcFn)(g_base + RVA_RECALC))(h, 0, 0, 0);
            float mx = ((MaxHpFn2)(g_base + RVA_MAXHP2))(h + 0x768, *(int*)(h + 0x790), 1);
            if (mx > 0.0f && mx < 1000.0f) *(float*)(h + OFF_HP) = mx;
            WLog("등급 강화 적용, 체력", (long long)*(float*)(h + OFF_HP));
        } else WLog("등급 강화 효과를 못 찾음", tier);
    }
}
static void RemoveOne(void* h, const char* why) {
    u8* r = *(u8**)(g_base + RVA_RAID);
    if (r && Readable(r, 0x4900)) {
        void** b = *(void***)(r + 0x8); void** e = *(void***)(r + 0x10);
        if (b && e >= b && e - b <= 8) {
            void** w = b; int got = 0;
            for (void** p = b; p < e; p++) { if (*p == h) { got = 1; continue; } *w++ = *p; }
            if (got) { *(void***)(r + 0x10) = w; *w = 0; ((ArrangeFn)(g_base + RVA_ARRANGE))(r + 0x4898, 0.0f, 0, 1, 1); }
        }
    }
    for (int i = 0; i < g_sumN; i++) if (g_sum[i] == h) { g_sum[i] = g_sum[g_sumN - 1]; g_sumN--; break; }
    WLog(why, -999);
}
static void RemoveSummons(const char* why, int inBattle) {
    if (!g_sumN) return;
    u8* r = *(u8**)(g_base + RVA_RAID);
    int removed = 0;
    if (r && Readable(r, 0x4900)) {
        void** b = *(void***)(r + 0x8); void** e = *(void***)(r + 0x10);
        if (b && e >= b && e - b <= 8) {
            void** w = b;
            for (void** p = b; p < e; p++) { if (IsSummon(*p)) { removed++; continue; } *w++ = *p; }
            for (void** p = w; p < e; p++) *p = 0;
            *(void***)(r + 0x10) = w;
            if (removed && inBattle) ((ArrangeFn)(g_base + RVA_ARRANGE))(r + 0x4898, 0.0f, 0, 1, 1);
        }
    }
    g_sumN = 0;
    WLog(why, removed);
}
static int g_noBattleN;
static void WritFrame(int battle) {
    // 2026-12-23 13:30: 역병의사 유독 기체 폭발(적 밀어내기) 중 몬스터 목록이 잠깐 비어 '전투 끝'으로 오판 -> 소환 성기사가 전투 중에 빠져 사라지고 턴 멈춤.
    //   원정+0x4B20(전투 상태, 0 = 전투 아님 / 저장 'inbattle')이 0 이 아니면 아직 전투, 상태값이 0 이면 예전처럼 바로 뺌(저장 전에 빼려고).
    if (!battle) {
        u8* rr = *(u8**)(g_base + RVA_RAID);
        int st = (rr && Readable(rr + 0x4B20, 4)) ? *(int*)(rr + 0x4B20) : 0;
        g_noBattleN++;
        if (st != 0 && g_noBattleN < 600) { if (g_sumN && (g_noBattleN == 1 || g_noBattleN == 599)) WLog("몬스터 목록이 비었지만 아직 전투로 봄 (상태값)", st); return; }   // 상태값이 안 풀려도 10초 뒤엔 뺌(명부 저장 방지)
    } else g_noBattleN = 0;
    if (!battle) { q_sum = 0; g_killN = 0; g_fallN = 0; g_waoRound = -12345; g_waoHero = 0; RemoveSummons("전투 끝 -> 소환 성전사 원정대에서 뺌", 0); return; }
    for (int i = 0; i < g_fallN; i++) if (g_frameNo >= g_fallAt[i]) {
        void* h = g_fall[i]; g_fall[i] = g_fall[g_fallN - 1]; g_fallAt[i] = g_fallAt[g_fallN - 1]; g_fallN--; i--;
        if (IsSummon(h)) RemoveOne(h, "소환 성전사 쓰러짐 -> 전장에서 사라짐 (명부·묘지에 안 남음)");
    }
    if (g_sumN) { int t; if (PartyReal(&t) == 0) RemoveSummons("진짜 영웅이 없음 -> 소환 성전사 뺌", 1); }
    int killGone = 0;
    if (q_sum > 0 && g_killN) {   // 쓰러진 적이 목록에서 다 빠졌는지(= 처치 연출 끝)
        void** me; void** mb = Monsters(&me); killGone = 1;
        if (mb) for (int k = 0; k < g_killN; k++) for (void** p = mb; p < me; p++) if (*p == g_killed[k] && Readable(*p, 0x1100) && *(float*)((u8*)*p + OFF_HP) <= 0.0f) killGone = 0;
    }
    if (q_sum > 0 && g_frameNo >= q_sumMin && (killGone || g_frameNo >= q_sumAt)) {
        WLog(killGone ? "쓰러진 적 정리됨(확대 끝) -> 소환" : "4초 지나 소환(정리 못 알아챔)", -999);
        g_killN = 0;
        while (q_sum > 0) { q_sum--; if (g_sumN >= 3) break; SummonKnight(); }
        q_sum = 0;
    }
}
// 액터+0x460 도트 목록(칸 0x418, +0x8 종류 4 중독 / 5 출혈, +0x50 피해) 에서 지금 걸린 종류 수 (hb_wound.c 와 같음)
static int DotKinds(u8* a) {
    if (!Readable(a + 0x460, 16)) return 1;
    u8* b = *(u8**)(a + 0x460); u8* e = *(u8**)(a + 0x468);
    if (!b || e < b || (u64)(e - b) % 0x418 || (u64)(e - b) > 0x418ull * 64 || !Readable(b, (int)(e - b))) return 1;
    int bl = 0, po = 0;
    for (u8* p = b; p < e; p += 0x418) { int t = *(int*)(p + 8); float v = *(float*)(p + 0x50); if (v > 0.0f) { if (t == 5) bl = 1; else if (t == 4) po = 1; } }
    int k = bl + po; return k ? k : 1;
}
static void* MonDmg(void* self, void* prng, float dmg, const int* dtype, u32 u, const int* stype, char b, void* src) {
    u32 tb = (g_turnHero && IsHero(g_turnHero)) ? Bits(g_turnHero) : 0;
    int atk = self && dtype && dmg > 0.0f && IsAttackType(*dtype);
    float base = dmg;
    if (self && dtype && dmg > 0.0f && IsWoundType(*dtype)) {
        float s = *(float*)((u8*)self + OFF_STAT(ST_WOUND));
        int n = (int)(s * 100.0f + 0.5f);
        if (n > 0 && n <= 50) {
            // 2026-12-22 출혈+중독이 같이 있으면 게임이 합쳐서 한 번에 줌(exe+0x47C210) -> 걸린 도트 종류 수만큼 상처를 더함
            int k = (*dtype == 5 || *dtype == 7) ? DotKinds((u8*)self) : 1;
            if (g_wlog < 30) { g_wlog++; char m[120]; char* p = addStr(m, "몬스터 상처: 피해종류 "); p = addNum(p, *dtype); p = addStr(p, ", +"); p = addNum(p, n * k); *p = 0; Log(m); }
            dmg += (float)(n * k);
        }
    }
    // 03:10 감자자루: 효과(.health_damage)로는 몬스터 체력이 안 줄어듦(로그로 확인) -> 상처(+1)와 같은 방식으로 이번 타격 피해에 +N 을 더함
    int trN = 0;
    if (0 && atk && (tb & B_TREASURY) && !g_inChain && !g_inTreas && self) {   // 03:20 롤백: 감자자루는 데이터(원작 추가효과)로만
        for (int i = 0; i < g_trDoneN; i++) if (g_trDone[i] == g_turnHero) trN = g_trN[i];
        if (!(trN > 0 && trN <= 5 && !DoneThisFrame(self, 1))) trN = 0;
    }
    float trHp0 = self ? *(float*)((u8*)self + OFF_HP) : 0.0f;
    void* r = g_monOrig(self, prng, dmg, dtype, u, stype, b, src);
    WritKillCheck(self, trHp0);
    // 03:15 사용자 요청: 합치지 말고 따로 '5' 피해 -> 원작 추가효과처럼 기술 도중 효과를 '맞음(hit=1)'으로 건다
    //   (03:05 테스트: hit=0 으로 걸면 체력이 안 줄었음. 원작 추가효과로 붙었을 땐 숫자 10 이 떴었음)
    if (trN && *(float*)((u8*)self + OFF_HP) > 0.0f) {
        if (!E_tfix[4]) for (int k = 0; k < 5; k++) { char n2[40]; char* p2 = addStr(n2, "HBTK Treasury Fixed "); p2 = addNum(p2, k + 1); *p2 = 0; E_tfix[k] = FE(n2); }
        if (E_tfix[trN - 1]) { g_inTreas = 1; ApplyH(E_tfix[trN - 1], g_turnHero, self, 1); g_inTreas = 0; VerifyAdd(self, *(float*)((u8*)self + OFF_HP), trN); }
    }
    if (trN && g_tsLog < 30) { g_tsLog++; char m[120]; char* p = addStr(m, "왕실 금고 열쇠: 따로 고정 피해 +"); p = addNum(p, trN); p = addStr(p, " (체력 "); p = addNum(p, (int)trHp0); p = addStr(p, " -> "); p = addNum(p, (int)*(float*)((u8*)self + OFF_HP)); p = addStr(p, ")"); *p = 0; Log(m); }
    // 2026-12-19 피의 대가: 원작 melee_attack_additional_effect_ids 는 단일 대상 근접에만 붙고 범위 근접(돌파 등)엔 안 붙음
    //   -> 착용자 차례의 '근접 범위' 공격이 적에게 피해를 주면 그 적에게 HBTK Blood Wound 를 다음 프레임에 붙임
    //   (뒤틀린 고서로 원거리->근접 바뀐 범위 기술도 기술+OFF_SK_TYPE 이 "melee" 라 같이 처리. 단일 근접은 원작이 붙이므로 건드리지 않음)
    if (0 && atk && (tb & B_BLOOD) && !g_inChain) {   // 03:20 롤백: 피의 대가는 원작 단일 근접 추가효과로만
        u8* sk = *(u8**)((u8*)g_turnHero + 0x8E0);
        if (IsSkillPtr(sk) && s_eq64((char*)sk + OFF_SK_TYPE, "melee")) {   // 02:50: 단일도 플러그인이 붙임 (원작 추가효과는 데이터에서 뺌)
            if (!E_bloodWound) E_bloodWound = FE("HBTK Blood Wound");
            if (E_bloodWound && !DoneThisFrame(self, 2)) {
                g_inTreas = 1; Apply(E_bloodWound, g_turnHero, self); g_inTreas = 0;
                if (g_bwLog < 30) { g_bwLog++; Log("피의 대가: 근접 공격 -> 맞은 적에게 상처 (기술 도중 적용)"); }
            }
        }
    }
    // 사슬 처형구: 착용자 차례 공격 피해의 25% 를 맞은 적 바로 옆 칸 적(앞·뒤)에게도
    int single = 0;
    if (atk && (tb & B_CHAIN)) {   // 단일 대상 기술일 때만 (기술+0x3A8 & 0x100 = 범위)
        u8* sk = *(u8**)((u8*)g_turnHero + 0x8E0);
        single = IsSkillPtr(sk) && !(*(u32*)(sk + 0x3A8) & 0x100);
        if (g_clog < 30) { g_clog++; char m[140]; char* p = addStr(m, "가시추 판정: 기술 "); p = addStr(p, IsSkillPtr(sk) ? (char*)sk + 8 : "?"); p = addStr(p, single ? " 단일" : " 범위/없음"); *p = 0; Log(m); }
    }
    if (atk && single && !g_inChain) {
        u32 rm = RankMask(self);
        if (rm) {
            u32 lo = rm & (0u - rm), hi = rm; while (hi & (hi - 1)) hi &= hi - 1;
            u32 adj = ((lo >> 1) | (hi << 1)) & 0xF;
            void** e; void** bb = Monsters(&e);
            if (bb && adj) {
                g_inChain = 1;
                for (void** p = bb; p < e; p++) {
                    void* m = *p; if (!m || m == self || !Readable(m, 0x1100)) continue;
                    if (!(RankMask(m) & adj)) continue;
                    if (*(float*)((u8*)m + OFF_HP) <= 0.0f) continue;
                    g_monOrig(m, prng, base * 0.25f, dtype, u, stype, b, src);
                    if (g_clog < 30) { g_clog++; Log("사슬 처형구: 옆 칸 적에게 25% 피해"); }
                }
                g_inChain = 0;
            }
        }
    }
    return r;
}

// ---------- 치유 (영웅 가상함수표 51번 = exe+0x483C70: self, ?, 양, 치유자, 종류, ...) ----------
#define RVA_HERO_SLOT51 0xE8A420u
#define RVA_MAXHP       0x4C3F20u   // (actor+0x768, [actor+0x790], 1) -> 최대 체력
typedef float (*HealFn)(void* self, void* a2, float amt, void* healer, int type, char b, void* p, char b2);   // 실제 회복량을 xmm0 으로 돌려줌
typedef float (*MaxHpFn)(void* p, int n, char b);
static HealFn g_healOrig; static int g_heallog;
static float HeroHeal(void* self, void* a2, float amt, void* healer, int type, char b, void* p, char b2) {
    u32 bits = (self && IsHero(self)) ? Bits(self) : 0;
    if ((bits & B_FANG) && amt > 0.0f) { if (g_heallog < 20) { g_heallog++; Log("굶주린 자의 송곳니: 치유 막음"); } amt = 0.0f; }
    return g_healOrig(self, a2, amt, healer, type, b, p, b2);
}
// ---------- 변덕의 가면: 기벽 발동 연출 (영웅 가상함수표 52번 = exe+0x5D7F10 ForEachActOutData) ----------
// 원작은 고난(+0xD0)과 기벽 정의+0x1C8 의 행동 데이터를 std::function 으로 하나씩 넘겨줌. 가면 착용자면 우리 기벽(hb_fickle_mask)의
// 행동 데이터를 하나 더 넘겨서, 원작이 턴 시작에 기벽 팝업 + 대사(str_bark_stress_hb_fickle_mask)를 띄우게 함.
#define RVA_HERO_SLOT52 0xE8A428u
#define RVA_QUIRK_LIB   0x118E108u   // -> vector<QuirkDef 0x220>, +0x40 이름 해시, +0x1C8 행동 데이터
typedef void (*ActOutEachFn)(void* hero, u8* fn);
static ActOutEachFn g_aoOrig; static void* g_maskAO; static int g_aolog, g_aoMiss;
static void* MaskActOut(void) {
    if (g_maskAO || g_aoMiss > 600) return g_maskAO;
    u8* v = *(u8**)(g_base + RVA_QUIRK_LIB); if (!v || !Readable(v, 16)) { g_aoMiss++; return 0; }
    u8* b = *(u8**)v; u8* e = *(u8**)(v + 8); if (!b || e <= b) { g_aoMiss++; return 0; }
    u32 h = 0; for (const char* c = "hb_fickle_mask"; *c; c++) h = h * 53 + (u8)*c;
    for (u8* q = b; q + 0x220 <= e; q += 0x220) if (*(u32*)(q + 0x40) == h) { g_maskAO = q + 0x1C8; Log("변덕의 가면: 기벽 행동 데이터 찾음"); return g_maskAO; }
    if (++g_aoMiss == 1) Log("변덕의 가면: 기벽 hb_fickle_mask 를 기벽 목록에서 못 찾음");
    return 0;
}
static int IsSummon(void* h);
static void QueueFall(void* h);
typedef float (*MaxHpFn2)(void* p, int n, char b);
#define RVA_MAXHP2 0x4C3F20u
static void* g_writAO; static int g_writAOMiss;
static void* WritActOut(void) {   // 2026-12-21 소환 성전사: 기벽 hb_writ_knight 의 턴 시작 행동(random_command + 대사)
    if (g_writAO || g_writAOMiss > 600) return g_writAO;
    u8* v = *(u8**)(g_base + RVA_QUIRK_LIB); if (!v || !Readable(v, 16)) { g_writAOMiss++; return 0; }
    u8* b = *(u8**)v; u8* e = *(u8**)(v + 8); if (!b || e <= b) { g_writAOMiss++; return 0; }
    u32 h = 0; for (const char* c = "hb_writ_knight"; *c; c++) h = h * 53 + (u8)*c;
    for (u8* q = b; q + 0x220 <= e; q += 0x220) if (*(u32*)(q + 0x40) == h) { g_writAO = q + 0x1C8; Log("소집령: 기벽 hb_writ_knight 행동 데이터 찾음"); return g_writAO; }
    if (++g_writAOMiss == 1) Log("소집령: 기벽 hb_writ_knight 를 기벽 목록에서 못 찾음");
    return 0;
}
static void ActOutEach(void* hero, u8* fn) {
    if (hero && fn && IsSummon(hero) && InBattle()) {
        void* d = WritActOut(); void** impl = *(void***)(fn + 0x38);
        if (d && impl) {
            typedef void (*CallFn2)(void* self, void* data);
            ((CallFn2)((*(void***)impl)[2]))(impl, d);
            // 2026-12-21 15:10 '간혹 수동으로 바뀜' 원인: 원작은 직전 행동과 같은 종류의 행동을 연달아 안 함(exe+0x4A5640, 원정+0x4FBC = 직전 행동 종류,
            //   막히면 0 으로 되돌림) -> 자동 기술이 한 턴 걸러 한 번만 나왔음. 소환 성기사 차례에는 직전 종류를 지워 매 턴 자동 기술.
            // 2026-12-23 '기술 쓰고 턴이 안 넘어감': 원작은 같은 차례에 이 목록을 한 번 더 부르고(기술 쓴 뒤), 그때 원정+0x4FBC(방금 한 행동)로
            //   두 번째 자동 행동을 막음. 매번 지우면 같은 차례에 자동 행동이 또 걸려 멈춤 -> (영웅, 라운드)가 바뀐 첫 호출에서만 지움.
            //   라운드 = 전투(원정+0x4898)+0xA8 (전투 저장 'round' 칸)
            // 2026-12-23 18:45 직전 행동 기록 지우기는 WritActPre(exe+0x4A5470 입구, 실제 행동자만)로 옮김. 여기는 후보 추가만.
        }
    }
    if (hero && fn && IsHero(hero) && (Bits(hero) & B_SPY) && Readable(hero, 0x1310) && !*((u8*)hero + 0x1306) && InBattle()) {
        void* d = MaskActOut(); void** impl = *(void***)(fn + 0x38);
        if (d && impl) {
            typedef void (*CallFn)(void* self, void* data);
            ((CallFn)((*(void***)impl)[2]))(impl, d);
            if (g_aolog < 20) { g_aolog++; Log("변덕의 가면: 턴 시작 기벽 행동 후보 추가"); }
        }
    }
    g_aoOrig(hero, fn);
}
static void FangHeal(void* h) {
    if (!IsHero(h)) return;
    float mx = ((MaxHpFn)(g_base + RVA_MAXHP))((u8*)h + 0x768, *(int*)((u8*)h + 0x790), 1);
    float* hp = (float*)((u8*)h + OFF_HP);
    if (mx <= 0.0f || mx > 1000.0f) return;
    float v = *hp + mx * 0.3f; if (v > mx) v = mx;
    char m[120]; char* p = addStr(m, "굶주린 자의 송곳니: 처치 회복 "); p = addNum(p, (long long)(*hp)); p = addStr(p, " -> "); p = addNum(p, (long long)v); p = addStr(p, " / "); p = addNum(p, (long long)mx); *p = 0; Log(m);
    *hp = v;
    void* calm = FE("HBTK Fang Calm"); if (calm) Apply(calm, h, h);
}

static int HookSlot(u32 rva, void* fn, void** orig, const char* name) {
    u64* slot = (u64*)(g_base + rva);
    DWORD old;
    if (!VirtualProtect(slot, 8, 0x04, &old)) { Log2("가상함수표 쓰기 실패: ", name); return 0; }
    *orig = (void*)*slot; *slot = (u64)fn;
    VirtualProtect(slot, 8, old, &old);
    char m[200]; char* p = addStr(m, name); p = addStr(p, " 칸 감쌈 (이전 값 "); p = addHex(p, (u64)*orig); p = addStr(p, ")"); *p = 0; Log(m);
    return 1;
}

static const u8 kProlog[15] = { 0x48,0x8B,0xC4, 0x55, 0x53, 0x56, 0x57, 0x41,0x54, 0x41,0x55, 0x41,0x56, 0x41,0x57 };
static int g_effHooked;
static void TryHookEffect(void) {
    u8* fn = g_base + RVA_EFFECT_APPLY;
    DWORD old;
    if (fn[0] == 0xFF && fn[1] == 0x25 && *(u32*)(fn + 2) == 0) {
        g_next = (EffectApplyFn)(void*)*(u64*)(fn + 6);
        if (!VirtualProtect(fn, 15, 0x40, &old)) { Log("코드 쓰기 권한 실패"); g_effHooked = -1; return; }
        *(u64*)(fn + 6) = (u64)(void*)&EffHook;
        VirtualProtect(fn, 15, old, &old);
        FlushInstructionCache(GetCurrentProcess(), fn, 15);
        g_effHooked = 1;
        u8 m[120]; char* p = addStr((char*)m, "효과 적용 함수: 다른 플러그인 뒤에 이어 붙임 ("); p = addHex(p, (u64)g_next); p = addStr(p, ")"); *p = 0; Log((char*)m);
        return;
    }
    for (int i = 0; i < 15; i++) if (fn[i] != kProlog[i]) { Log("효과 적용 함수 앞부분이 예상과 달라 설치 안 함"); g_effHooked = -1; return; }
    if (g_frames < 300) return;   // hb_confessor 가 먼저 설치하도록 잠시 기다림
    u8* t = (u8*)VirtualAlloc(0, 64, 0x3000, 0x40);
    if (!t) { g_effHooked = -1; return; }
    memcpy(t, fn, 15);
    t[15] = 0xFF; t[16] = 0x25; *(u32*)(t + 17) = 0; *(u64*)(t + 21) = (u64)(fn + 15);
    g_next = (EffectApplyFn)(void*)t;
    if (!VirtualProtect(fn, 15, 0x40, &old)) { g_effHooked = -1; return; }
    fn[0] = 0xFF; fn[1] = 0x25; *(u32*)(fn + 2) = 0; *(u64*)(fn + 6) = (u64)(void*)&EffHook; fn[14] = 0xCC;
    VirtualProtect(fn, 15, old, &old);
    FlushInstructionCache(GetCurrentProcess(), fn, 15);
    g_effHooked = 1;
    Log("효과 적용 함수: 직접 가로챔");
}

static int g_ok;

// ================= 2026-12-22 안개 횃불을 원작 혜성 불빛 파일과 분리 =================
// 원작 덮개 'comet_glow_torch' 는 fx/comet_glow/comet_glow.sprite.skel 을 고정으로 읽음 (exe+0x6EF62F lea -> 문자열 exe+0xEC50C8,
// 덮개 클래스 가상함수표 exe+0xEC69A0 의 1번 칸 = 읽기 함수 exe+0x6EF600). 예전엔 우리가 fx/comet_glow 를 통째로 덮어써서
// 같은 파일을 쓰는 다른 모드(서커스 2907399980 등)와 원작 혜성 농장 횃불이 영향을 받았음.
// -> 우리 그림은 fx/hb_fog_glow/hb_fog_glow.sprite.* (원작 혜성 애니 + hb_unlit_loop) 로 따로 두고,
//    읽기 함수가 불릴 때 지금 원정의 횃불 설정(원정+0x84, exe+0x45A021 직렬화로 확인)이 hb_unknown_fog 이면 우리 파일, 아니면 원작 경로를 읽게 함.
//    원정 객체를 못 읽을 때(게임 시작 때 미리 읽기 등)는 원래 경로 (HazyBorder 를 꺼 둔 채 플러그인만 돌 때 없는 파일을 읽지 않게).
#define RVA_CG_LEA   0x6EF62Fu
#define RVA_CG_STR   0xEC50C8u
#define RVA_CG_VTS   0xEC69A8u   // 가상함수표 1번 칸
#define RVA_CG_LOAD  0x6EF600u
typedef u64 (*CgLoadFn)(u64, u64, u64, u64);
static CgLoadFn g_cgOrig; static char* g_cgBuf; static int g_cgState, g_cgLog;
static const char kCgOurs[] = "fx/hb_fog_glow/hb_fog_glow.sprite.skel";
static void cgSet(const char* sp) { int i = 0; for (; sp[i] && i < 95; i++) g_cgBuf[i] = sp[i]; g_cgBuf[i] = 0; }
static u64 CgLoadHook(u64 a, u64 b, u64 c, u64 d) {
    int ours = 0, known = 0;   // 2026-12-22 점검: 원정을 모를 때는 원래 경로 (모드를 꺼 둔 채 플러그인만 돌 때 없는 파일을 읽지 않게)
    u8* r = g_base ? *(u8**)(g_base + RVA_RAID) : 0;
    u8* q = (r && Readable(r + 0x52C0, 8)) ? *(u8**)(r + 0x52C0) : 0;
    if (q && Readable(q + 0x84, 64)) { known = 1; ours = s_eq64((const char*)q + 0x84, "hb_unknown_fog"); }
    cgSet(ours ? kCgOurs : (const char*)(g_base + RVA_CG_STR));
    if (g_cgLog < 40) { g_cgLog++; Log(!known ? "혜성 덮개 읽기: 원정 모름 -> 원래 comet_glow (안개 원정에서 안개 횃불이 안 나오면 이 줄이 원인)" : ours ? "혜성 덮개 읽기: 안개 원정 -> hb_fog_glow" : "혜성 덮개 읽기: 다른 원정 -> 원작/다른 모드 comet_glow"); }
    return g_cgOrig(a, b, c, d);
}
static void InstallCometSplit(void) {
    u8* base = (u8*)GetModuleHandleW(0);
    u32 lfanew = *(u32*)(base + 0x3C);
    if (*(u32*)(base + lfanew + 8) != EXE_STAMP) { g_cgState = -1; return; }
    u8* lea = base + RVA_CG_LEA; u64* slot = (u64*)(base + RVA_CG_VTS);
    static const u8 kLea[7] = { 0x48, 0x8D, 0x15, 0x92, 0x5A, 0x7D, 0x00 };
    for (int i = 0; i < 7; i++) if (lea[i] != kLea[i]) { g_cgState = -2; return; }
    if (*slot != (u64)(base + RVA_CG_LOAD)) { g_cgState = -3; return; }
    // lea 가 닿을 수 있는(±2GB) 곳에 문자열 칸 만들기
    u8* buf = 0;
    for (u64 at = ((u64)base + 0x4000000ull) & ~0xFFFFull; at < (u64)base + 0x70000000ull && !buf; at += 0x10000)
        buf = (u8*)VirtualAlloc((void*)at, 0x1000, 0x3000, 0x04);
    if (!buf) { g_cgState = -4; return; }
    long long disp = (long long)buf - (long long)(lea + 7);
    if (disp > 0x7FFFFFFFLL || disp < -0x80000000LL) { g_cgState = -4; return; }
    g_cgBuf = (char*)buf; g_base = base; cgSet(kCgOurs);
    DWORD old;
    if (!VirtualProtect(lea, 7, 0x40, &old)) { g_cgState = -5; return; }
    *(int*)(lea + 3) = (int)disp;
    VirtualProtect(lea, 7, old, &old); FlushInstructionCache(GetCurrentProcess(), lea, 7);
    if (!VirtualProtect(slot, 8, 0x04, &old)) { g_cgState = -5; return; }
    g_cgOrig = (CgLoadFn)(void*)*slot; *slot = (u64)(void*)&CgLoadHook;
    VirtualProtect(slot, 8, old, &old);
    g_cgState = 1;
}
static void LogCometSplit(void) {
    static const char* m[] = { "", "혜성 덮개 분리: 설치됨 (안개 횃불은 fx/hb_fog_glow 를 씀)", "혜성 덮개 분리: 게임 버전이 달라 안 함", "혜성 덮개 분리: 문자열 읽는 자리가 예상과 달라 안 함 (다른 모드가 고쳤을 수 있음)",
        "혜성 덮개 분리: 가상함수표 칸이 예상과 달라 안 함 (다른 모드가 고쳤을 수 있음)", "혜성 덮개 분리: 가까운 메모리 할당 실패", "혜성 덮개 분리: 코드 쓰기 권한 실패" };
    int k = g_cgState > 0 ? 1 : -g_cgState + 1; if (k >= 1 && k <= 6) Log(m[k]);
}

// ================= 2026-12-22 예전 파일 정리 (사용자 요청: "불필요하면 알아서 지워줘") =================
// 혜성 불빛 분리/횃불 설정 분리 뒤 필요 없어진 우리 옛 파일을 게임 시작 때 한 번 지움.
// 우리가 만든 그 파일(크기까지 같음)일 때만, 그리고 새 파일이 있을 때만 지움. 백업: _RedMountain_work\hazy_border_enemies\backup_oldfiles_*.zip
static int g_cleanLog; static char g_cleanMsg[200];
static int ModPath(u16* out, const char* rel) {   // g_dir = ...\mods\HazyBorder\dd_plugins\  ->  ...\mods\HazyBorder\<rel>
    int n = 0; while (g_dir[n]) { out[n] = g_dir[n]; n++; }
    if (n < 12) return 0;
    n--; while (n > 0 && out[n - 1] != '\\') n--;   // dd_plugins\ 떼기
    for (int i = 0; rel[i]; i++) out[n++] = (u16)(rel[i] == '/' ? '\\' : rel[i]);
    out[n] = 0; return 1;
}
static long long FileSizeW(const u16* path) {
    u8 fd[600]; HANDLE h = FindFirstFileW(path, fd);
    if (h == (HANDLE)(long long)-1) return -1;
    FindClose(h);
    if (*(u32*)fd & 0x10) return -2;   // 폴더
    return ((long long)*(u32*)(fd + 28) << 32) | *(u32*)(fd + 32);
}
static void CleanupOldFiles(void) {
    typedef BOOL (WINAPI *DelFn)(const u16*); typedef BOOL (WINAPI *RmdFn)(const u16*);
    void* k = GetModuleHandleA("kernel32.dll"); if (!k) return;
    DelFn del = (DelFn)GetProcAddress(k, "DeleteFileW"); RmdFn rmd = (RmdFn)GetProcAddress(k, "RemoveDirectoryW");
    if (!del || !rmd) return;
    u16 a[600], b[600];
    int gone = 0, kept = 0;
    // 1) 옛 fx\comet_glow (새 fx\hb_fog_glow 가 있을 때만)
    if (ModPath(a, "fx/hb_fog_glow/hb_fog_glow.sprite.skel") && FileSizeW(a) == 56079) {
        static const struct { const char* f; long long sz; } old[3] = {
            { "fx/comet_glow/comet_glow.sprite.atlas", 4080 }, { "fx/comet_glow/comet_glow.sprite.png", 529680 }, { "fx/comet_glow/comet_glow.sprite.skel", 56079 } };
        for (int i = 0; i < 3; i++) {
            if (!ModPath(b, old[i].f)) continue;
            long long z = FileSizeW(b);
            if (z < 0) continue;
            if (z == old[i].sz && del(b)) gone++; else kept++;
        }
        if (ModPath(b, "fx/comet_glow")) rmd(b);   // 비었을 때만 지워짐
    }
    // 2) 옛 scripts\raid_settings.json (원작 사본 553바이트, 새 hazyborder.raid_settings.json 이 있을 때만)
    if (ModPath(a, "scripts/hazyborder.raid_settings.json") && FileSizeW(a) > 0 && ModPath(b, "scripts/raid_settings.json")) {
        long long z = FileSizeW(b);
        if (z == 553) { if (del(b)) gone++; else kept++; } else if (z > 0) kept++;
    }
    if (gone || kept) { char* q = addStr(g_cleanMsg, "예전 파일 정리: 지움 "); q = addNum(q, gone); q = addStr(q, "개, 남김 "); q = addNum(q, kept); q = addStr(q, "개 (크기가 다르거나 지우기 실패)"); *q = 0; g_cleanLog = 1; }
}
// 2026-12-24 10:20 사용자: 소집령 성기사 차례 중간에 튕김. hazy_border/DDPT 오류 기록 없이 꺼짐(10:10:55) -> 메모리 접근 오류(C0000005)가 아닌 예외(C++ 예외 등)로 추정.
//  모든 예외를 먼저 보는 감시(AddVectoredExceptionHandler)로 종류·위치·C++ 예외 이름·스택의 exe 주소를 남김(처음 30개). 흐름은 안 바꿈(계속 찾기 반환).
typedef void* (__stdcall *AvehFn)(u32, void*);
static int g_vehLog;
// 2026-12-24 12:40 사용자 '전투 후퇴·원정 후퇴 말고 비슷한 곳 더 있을까' -> exe 에서 '원정대 영웅 번호(+0x137C)로 명부(+0x1384) 찾기' 22곳 조사.
//  못 찾았을 때(소환 성기사) 확인 없이 명부 영웅 +0x15B0/+0x15C0 을 바로 읽는 곳 7곳: 아래 표. 이 자리에서 그 레지스터가 0 이라 생기는 읽기 오류만
//  빈 가짜 명부 영웅(0 으로 채운 버퍼)을 가리키게 바꾸고 이어서 실행(상태 0 = 평범 -> 원작이 '못 찾음'과 비슷하게 넘어감). 그 밖의 오류는 건드리지 않음.
static u8 g_dummyRoster[0x2000] __attribute__((aligned(16)));
static const u32 kNullFixRva[] = { 0x438CDA, 0x55DE25, 0x55DE35, 0x56E0DD, 0x58689A, 0x5ADC6A, 0x6104D9, 0x74C52A };
static const u16 kNullFixReg[] = { 0xA0,     0xC0,     0xC0,     0xA8,     0xC0,     0xC0,     0x80,     0xC8 };   // CONTEXT: rbp, r9, r9, rsi, r9, r9, rcx, r10
static int g_nullFixLog;
static long __stdcall VehLog(void* ep) {
    if (!ep) return 0;
    u32* rec = *(u32**)ep; u8* ctx = *(u8**)((u8*)ep + 8);
    if (!rec) return 0;
    if (rec[0] == 0xC0000005u && ctx && g_base) {
        u64 rip = *(u64*)(ctx + 0xF8);
        for (int i = 0; i < (int)(sizeof(kNullFixRva) / 4); i++) if (rip == (u64)g_base + kNullFixRva[i]) {
            u64* reg = (u64*)(ctx + kNullFixReg[i]);
            if (*reg == 0) {
                *reg = (u64)(void*)g_dummyRoster;
                if (g_nullFixLog++ < 20) Log2i("명부에 없는 영웅(소환 성기사) 읽기 오류 막음 -> 빈 명부 영웅으로 이어감, exe 위치", (int)kNullFixRva[i]);
                return -1;   // EXCEPTION_CONTINUE_EXECUTION
            }
        }
    }
    if (g_vehLog >= 30) return 0;
    u32 code = rec[0];
    if (code == 0x406D1388u || code == 0x40010006u || code == 0x4001000Au || code == 0x80000003u) return 0;   // 스레드 이름, 디버그 출력, 중단점
    g_vehLog++;
    u8* base = g_base; u64 sz = base ? *(u32*)(base + *(u32*)(base + 0x3C) + 0x50) : 0;
    u64 addr = *(u64*)((u8*)rec + 0x10);
    char m[700]; char* q = addStr(m, "[예외 감시] 코드 "); q = addHex(q, code);
    if (base && addr >= (u64)base && addr < (u64)base + sz) { q = addStr(q, " 위치 exe+"); q = addHex(q, addr - (u64)base); }
    else { q = addStr(q, " 위치 "); q = addHex(q, addr); }
    u32 np = rec[6];
    if (code == 0xE06D7363u && np >= 4) {   // C++ 예외: [1]=객체 [2]=ThrowInfo(RVA) [3]=모듈 기준
        u64* info = (u64*)((u8*)rec + 0x20);
        u8* mod = (u8*)info[3]; u8* ti = (u8*)info[2];
        if (mod && ti && Readable(ti, 16)) {
            u8* cta = mod + *(u32*)(ti + 12);
            if (Readable(cta, 8) && *(int*)cta > 0) {
                u8* ct = mod + *(u32*)(cta + 4);
                if (Readable(ct, 8)) { u8* td = mod + *(u32*)(ct + 4);
                    if (Readable(td + 16, 64)) { q = addStr(q, " 이름 "); for (int i = 0; i < 60 && td[16 + i]; i++) *q++ = (char)td[16 + i]; } }
            }
        }
    }
    if (ctx && base) {
        u64 rsp = *(u64*)(ctx + 0x98); int n = 0;
        q = addStr(q, " 스택");
        for (int i = 0; i < 400 && n < 14; i++) {
            u64* sp = (u64*)(rsp + 8ull * i); if (!Readable(sp, 8)) break;
            u64 v = *sp; if (v > (u64)base + 0x1000 && v < (u64)base + 0xC00000) { q = addStr(q, " exe+"); q = addHex(q, v - (u64)base); n++; }
        }
    }
    *q = 0; Log(m);
    return 0;
}
static void InstallVeh(void) {
    void* k = GetModuleHandleA("kernel32.dll"); if (!k) return;
    AvehFn f = (AvehFn)GetProcAddress(k, "AddVectoredExceptionHandler");
    if (f && f(1, (void*)&VehLog)) Log("예외 감시 설치 (튕김 원인 기록용, 처음 30개)");
}
static void Init(void) {
    g_tried = 1;
    g_base = (u8*)GetModuleHandleW(0);
    u32 lfanew = *(u32*)(g_base + 0x3C);
    u32 stamp = *(u32*)(g_base + lfanew + 8);
    Log("왕국 장신구 플러그인 시작");
    LogCometSplit();
    if (g_cleanLog) Log(g_cleanMsg);
    if (stamp != EXE_STAMP) { Log("Darkest.exe 빌드가 달라 꺼짐"); return; }
    InstallVeh();
    g_ok = 1;   // 가상함수표 감싸기는 다른 플러그인(hb_wound 등)이 먼저 설치하도록 300프레임 뒤에
}


// ---------- 착용자 차례 동안만: 신호탄통 그림 / 서약 검집 근접<->원거리 ----------
// 장신구 설명 버프의 turn_start/turn_end 추가효과 "HBTK Turn Start"/"HBTK Turn End" 를 효과 적용 함수에서 가로채
// 그 영웅 차례 동안만 영웅 클래스(영웅+0x1320)의 기술 정의를 바꾸고 차례가 끝나면 되돌림 (기술 정의는 클래스 공용)
#define RVA_SKILL_VT  0xE87590u
#define OFF_SK_ID     0x8
#define OFF_SK_ANIM   0x9C
#define OFF_SK_FX     0xDC
#define OFF_SK_TFX    0x11C
#define OFF_HERO_CLS  0x1320
static u8* g_sk[256]; static int g_skN; static u8* g_skCls;
static struct { char* at; char old[64]; } g_sv[200]; static int g_svN;
static int s_eq64(const char* a, const char* b) { for (int i = 0; i < 64; i++) { if (a[i] != b[i]) return 0; if (!a[i]) return 1; } return 1; }
static void cpy64(char* d, const char* s) { int i = 0; for (; i < 63 && s[i]; i++) d[i] = s[i]; for (; i < 64; i++) d[i] = 0; }
static void AddSkill(u8* sk) {
    if (!IsSkillPtr(sk)) return;
    for (int i = 0; i < g_skN; i++) if (g_sk[i] == sk) return;
    if (g_skN < 256) g_sk[g_skN++] = sk;
}
static void CollectSkills(u8* cls) {
    if (cls == g_skCls) return;
    g_skN = 0; g_skCls = cls;
    // 직업(영웅+0x1320)+0xBD0 = 기술 목록(0x18 간격 벡터), 각 벡터 = 단계별 기술 0x510 간격 (원작 기술 설명창 exe+0x682D40 과 같은 구조)
    if (!Readable(cls, 0xBE0)) return;
    u8* lb = *(u8**)(cls + 0xBD0); u8* le = *(u8**)(cls + 0xBD8);
    if (lb && le > lb && (u64)(le - lb) <= 0x18 * 64 && Readable(lb, (SIZE_T)(le - lb)))
        for (u8* L = lb; L < le; L += 0x18) {
            u8* sb = *(u8**)L; u8* se = *(u8**)(L + 8);
            if (!sb || se <= sb || (u64)(se - sb) > 0x510 * 16) continue;
            for (u8* sk = sb; sk + 0x510 <= se; sk += 0x510) AddSkill(sk);
        }
    char m[120]; char* p = addStr(m, "클래스 기술 정의 "); p = addNum(p, g_skN); p = addStr(p, "개 찾음 ("); p = addStr(p, (char*)cls + 0x48); p = addStr(p, ")"); *p = 0; Log(m);
}
static void SaveSet(char* at, const char* v) {
    if (g_svN >= 200) return;
    g_sv[g_svN].at = at; cpy64(g_sv[g_svN].old, at); g_svN++;
    cpy64(at, v);
}
// 기술 바이트/정수 칸 임시 바꾸기 (차례 끝에 되돌림)
static struct { u8* at; u32 old; int sz; } g_svb[32]; static int g_svbN;
static void SaveSetB(u8* at, u32 v, int sz) {
    if (g_svbN >= 32) return;
    g_svb[g_svbN].at = at; g_svb[g_svbN].sz = sz; g_svb[g_svbN].old = sz == 4 ? *(u32*)at : *at; g_svbN++;
    if (sz == 4) *(u32*)at = v; else *at = (u8)v;
}
// 2026-12-24 17:10 게임 닫을 때 멈춤: 원정 도중 창을 닫으면 원작이 기술 정의를 먼저 풀어버린 뒤 우리 되돌리기가 그 자리에 써서
// 메모리 접근 오류(hb_trinkets.dll+0x931B). 되돌릴 자리가 아직 쓸 수 있는 메모리인지 보고, 게임 종료(SDL_QUIT) 뒤엔 아예 안 씀.
static int g_quitting;
static int Writable(const void* p, SIZE_T n) {
    MBI_ m; if (!p || !VirtualQuery(p, &m, sizeof(m))) return 0;
    if (m.state != 0x1000 || (m.prot & 0x101) || !(m.prot & 0xCC)) return 0;
    return (u8*)p + n <= (u8*)m.base + m.size;
}
static void TurnEnd(void) {
    if (!g_quitting) {
        for (int i = g_svN - 1; i >= 0; i--) if (Writable(g_sv[i].at, 64)) cpy64(g_sv[i].at, g_sv[i].old);
        for (int i = g_svbN - 1; i >= 0; i--) { if (!Writable(g_svb[i].at, g_svb[i].sz)) continue; if (g_svb[i].sz == 4) *(u32*)g_svb[i].at = g_svb[i].old; else *g_svb[i].at = (u8)g_svb[i].old; }
    }
    g_svN = 0; g_svbN = 0;
    g_turnHero = 0;
}
static int g_tlog;
static void* E_spyMark;
static void SpyMark(void* h) {
    if (!E_spyMark) E_spyMark = FE("HBTK Spy Mark");
    void** e; void** b = Monsters(&e); if (!b || !E_spyMark) return;
    void* c[16]; int n = 0;
    for (void** p = b; p < e && n < 16; p++) if (*p && Readable(*p, 0x1100) && *(float*)((u8*)*p + OFF_HP) > 0.0f) c[n++] = *p;
    if (!n) return;
    g_rng = g_rng * 1103515245u + 12345u + (u32)g_frameNo;
    void* t = c[(g_rng >> 16) % (u32)n];
    Apply(E_spyMark, h, t);
    if (g_tlog < 40) { g_tlog++; Log("이중 첩자의 가면: 무작위 적에게 표식"); }
}
static int HasTrinketStr(u8* hero, const char* id);
static void TurnStart(void* h) {
    TurnEnd();
    u32 bits = Bits(h);
    if (!(bits & TURN_BITS)) {
        // 2026-12-23 17:55 HB_Tester 테스터 수술 장갑만 낀 영웅도 차례 영웅으로 (GloveKill 이 g_turnHero 로 판단)
        if (HasTrinketStr((u8*)h, "hbt_surgical_glove")) g_turnHero = h;
        return;
    }
    // 2026-12-24 17:10 이중 첩자의 가면 표식이 한 차례에 2~3번: "HBTK Turn Start" 가 장신구 버프마다 + 변덕의 가면 기벽 행동(같은 효과 이름)으로
    // 한 차례에 여러 번 들어옴 -> 같은 영웅의 차례 끝(HBTK Turn End)이 오기 전엔 표식 한 번만
    g_turnHero = h;
    if ((bits & B_SPY) && h != g_spyHero) { g_spyHero = h; SpyMark(h); }
    if (!(bits & (B_FLARE | B_OATH))) return;
    u8* cls = *(u8**)((u8*)h + OFF_HERO_CLS);
    CollectSkills(cls);
    int nf = 0, no = 0;
    for (int i = 0; i < g_skN; i++) {
        u8* sk = g_sk[i]; char* id = (char*)sk + OFF_SK_ID;
        if ((bits & B_FLARE) && s_eq64(id, "flare") && ((char*)sk)[OFF_SK_ANIM]) {
            SaveSet((char*)sk + OFF_SK_ANIM, "attack_bandage"); SaveSet((char*)sk + OFF_SK_FX, "battlefield_bandage"); SaveSet((char*)sk + OFF_SK_TFX, ""); nf++;
            // 대상: 자신만 (.target "" 과 같게: +0x3A8 대상 칸 0, +0x90 아군, +0x91 끔, +0x3AE 자신 전용, +0x3AF 자신 대상 허용)
            SaveSetB(sk + 0x3A8, 0, 4); SaveSetB(sk + 0x90, 1, 1); SaveSetB(sk + 0x91, 0, 1); SaveSetB(sk + 0x3AE, 1, 1); SaveSetB(sk + 0x3AF, 1, 1);
            // 소리: 왕국 중갑쇠뇌병 무기 손질 (기술 +0x29C 맞음, +0x2DC 빗나감, +0x31C 치유 소리 = /char/ally/%s_%s...)
            SaveSet((char*)sk + 0x29C, "/char/enemy/hb_heavy_crossbow_hb_heavy_crossbow_maintain");
            SaveSet((char*)sk + 0x2DC, "/char/enemy/hb_heavy_crossbow_hb_heavy_crossbow_maintain");
            SaveSet((char*)sk + 0x31C, "/char/enemy/hb_heavy_crossbow_hb_heavy_crossbow_maintain");
        }
        if (bits & B_OATH) {
            char* t = (char*)sk + OFF_SK_TYPE;
            if (s_eq64(t, "melee")) { SaveSet(t, "ranged"); no++; }
            else if (s_eq64(t, "ranged")) { SaveSet(t, "melee"); no++; }
        }
    }
    if (g_tlog < 40) { g_tlog++; char m[120]; char* p = addStr(m, "착용자 차례 시작: 조명탄 그림 "); p = addNum(p, nf); p = addStr(p, "개, 공격 방식 반전 "); p = addNum(p, no); p = addStr(p, "개"); *p = 0; Log(m); }
}

// ---------- 왕실 금고 열쇠: 영지 골드 ----------
#define RVA_CAMPAIGN 0x118E138u   // Campaign* : +0xE50 지갑, 지갑 +0x20/+0x28 = 화폐 목록(0x48 간격, +0 양, +0x44 종류 해시)
static u32 HashStr(const char* s) { u32 h = 0; while (*s) h = h * 53u + (u8)*s++; return h; }
static int EstateGold(void) {
    u8* c = *(u8**)(g_base + RVA_CAMPAIGN); if (!c || !Readable(c + 0xE50, 0x30)) return -1;
    u8* b = *(u8**)(c + 0xE70); u8* e = *(u8**)(c + 0xE78);
    if (!b || e <= b || (u64)(e - b) % 0x48 || (u64)(e - b) > 0x48 * 64 || !Readable(b, (SIZE_T)(e - b))) return -1;
    u32 g = HashStr("gold");
    for (u8* p = b; p < e; p += 0x48) if (*(u32*)(p + 0x44) == g) return *(int*)p;
    return -1;
}

static void TreasuryFrame(void) {
    void** e; void** b = Heroes(&e); if (!b) return;
    for (void** p = b; p < e; p++) {
        void* h = *p; if (!IsHero(h) || !(Bits(h) & B_TREASURY)) continue;
        int done = 0; for (int i = 0; i < g_trDoneN; i++) if (g_trDone[i] == h) done = 1;
        if (done || g_trDoneN >= 8) continue;
        g_trDone[g_trDoneN++] = h;
        int gold = EstateGold(); int n = gold < 0 ? 0 : gold / 100000; if (n > 5) n = 5;
        char m[120]; char* q = addStr(m, "왕실 금고 열쇠: 영지 골드 "); q = addNum(q, gold); q = addStr(q, " -> 피해 +"); q = addNum(q, n); *q = 0; Log(m);
        g_trN[g_trDoneN - 1] = n;   // 2026-12-19: 버프를 붙이지 않고 MonDmg 에서 직접 고정 피해 (이어하기 때 버프가 쌓이던 문제)
    }
}


// ---------- 영지 장신구 칸에 왕국 장신구 넣기 (임시: 나중엔 몬스터 드랍) ----------
// 게임의 디버그 실행옵션 -addtrinkets 처리(exe+0x6DDCxx)와 같은 순서로 아이템을 만들어 영지 보관함에 넣음
//   트링킷 라이브러리 exe+0x2C3C570/578 (0x488 간격, +0 id 문자열, +0x40 id 해시, +0x394/+0x39C 정수)
//   아이템 생성 exe+0x5DD530(item[0x5A8], "trinket", id, 1, cls+0x394, cls+0x39C, 0, &빈벡터, &빈틀[0x488])
//   넣기 exe+0x5DFB00(Campaign + (byte exe+0x2A6D4BB ? 0xEF0 : 0xE88), item, 1), 해제 exe+0x3CE100(item)
//   이미 가지고 있는지(보관함+장착, limit 1) exe+0x61DF80(id 해시) -> 1 이면 건너뜀
#define RVA_TLIB_B   0x2C3C570u
#define RVA_TLIB_E   0x2C3C578u
#define RVA_ITEM_NEW 0x5DD530u
#define RVA_INV_ADD  0x5DFB00u
#define RVA_ITEM_DEL 0x3CE100u
#define RVA_ATLIMIT  0x61DF80u   // char f(u32 hash, map* 보유수) - 두 번째 인자 필수!
#define RVA_OWNCOUNT 0x61D8B0u   // void f(map* out, char 1, char 0) - 보유 장신구 수 map 만들기 (exe+0x445686 과 같은 사용법)
#define RVA_TOWNOBJ  0x118E2C8u  // 원정 관리 전역 (영지·로딩 중엔 비어 있음)
#define RVA_MAPFREE  0x385340u   // void f(map*, map*) - 위 map 해제
#define RVA_VEC_DEL  0x243C40u
#define RVA_ALTINV   0x2A6D4BBu
typedef void (*ItemNewFn)(void* item, const char* type, const char* id, int amount, int a5, int a6, char a7, void* vec, void* tmpl);
typedef int  (*InvAddFn)(void* inv, void* item, char b);
typedef void (*ObjFn)(void* p);
typedef char (*AtLimitFn)(u32 hash, void* counts);
typedef void (*OwnCountFn)(void* out, char a, char b);
typedef void (*MapFreeFn)(void* m, void* m2);
static const char* kGive[] = { "hb_tk_turned_oath","hb_tk_paladin_writ","hb_tk_mad_hourglass","hb_tk_hefty_rucksack","hb_tk_treasury_key",
    "hb_tk_funeral_shroud","hb_tk_inquisitor_pincers","hb_tk_flare_case","hb_tk_penance_clapper","hb_tk_warden_boss",
    "hb_tk_lost_glove","hb_tk_captain_shield","hb_tk_blood_price","hb_tk_gate_rubble","hb_tk_book_of_radiance","hb_tk_yellow_hood",
    "hb_tk_chain_flail","hb_tk_spy_mask","hb_tk_shackles","hb_tk_hungry_fang","hb_tk_scapegoat_brand",
    "hb_tk_bleeding_chalice", "hb_tk_relic" };
static u8* FindTrinketClass(u32 h) {
    u8* b = *(u8**)(g_base + RVA_TLIB_B); u8* e = *(u8**)(g_base + RVA_TLIB_E);
    if (!b || e <= b || (u64)(e - b) % 0x488 || (u64)(e - b) > 0x488 * 4000) return 0;
    for (u8* p = b; p < e; p += 0x488) if (*(u32*)(p + 0x40) == h) return p;
    return 0;
}
static __attribute__((aligned(16))) u8 g_item[0x600];
static __attribute__((aligned(16))) u8 g_tmpl[0x4A0];
// 2026-12-21 소환 성전사 전용 장신구 장착 (사용자: 견습 = 문장+사명, 베테랑 = 장갑+어깨갑옷, 챔피언 이상 = 단련된 육체+여신의 가호)
//   영웅 장신구 칸 = 영웅+0x1280 인벤토리(+0x8/+0x10 아이템 0x5A8 간격, 빈 칸은 수량 0, +0x24(영웅+0x12A4) 장착 수)
//   칸 바꾸기 exe+0x5DF8F0(인벤토리, 칸 번호, 아이템*) = 원작 Hero::SwapTrinket(exe+0x5D3590)이 쓰는 것, 이어서 장신구 버프 갱신 exe+0x481A40(영웅)
//   소환 성전사는 사라질 때 메모리만 남기고 원정대에서 빠지므로 장신구도 같이 사라짐(보관함·전리품으로 안 감)
#define RVA_INV_SWAP   0x5DF8F0u
#define RVA_TRINKBUFFS 0x481A40u
typedef void (*InvSwapFn)(void* inv, u32 idx, void* item);
static void WritEquip(u8* h, int tier) {
    static const char* ids[3][2] = { { "hbw_tk_crest", "hbw_tk_orders" }, { "hbw_tk_gloves", "hbw_tk_pauldron" }, { "hbw_tk_body", "hbw_tk_goddess" } };
    if (tier < 1) tier = 1; if (tier > 3) tier = 3;
    u8* ib = *(u8**)(h + 0x1288); u8* ie = *(u8**)(h + 0x1290);
    int slots = (ib && ie >= ib) ? (int)((ie - ib) / 0x5A8) : 0;
    WLog("장신구 칸 수", slots);
    for (int k = 0; k < 2; k++) {
        u8* cls = FindTrinketClass(HashStr(ids[tier - 1][k]));
        if (!cls) { WLog("장신구 데이터 없음 (trinkets/hb_writ.entries)", k); continue; }
        char type[64], id[64]; cpy64(type, "trinket"); cpy64(id, ids[tier - 1][k]);
        u64 vec[3] = { 0, 0, 0 };
        memset(g_item, 0, sizeof(g_item)); memset(g_tmpl, 0, sizeof(g_tmpl));
        ((ItemNewFn)(g_base + RVA_ITEM_NEW))(g_item, type, id, 1, *(int*)(cls + 0x394), *(int*)(cls + 0x39C), 0, vec, g_tmpl);
        ((ObjFn)(g_base + RVA_VEC_DEL))(vec);
        if (k < slots) ((InvSwapFn)(g_base + RVA_INV_SWAP))(h + 0x1280, (u32)k, g_item);
        else { int ok = ((InvAddFn)(g_base + RVA_INV_ADD))(h + 0x1280, g_item, 1); WLog("칸이 없어 넣기로 장착, 결과", ok); }
        ((ObjFn)(g_base + RVA_ITEM_DEL))(g_item);
    }
    ((ObjFn)(g_base + RVA_TRINKBUFFS))(h);
    WLog("장신구 장착 끝, 장착 수", *(int*)(h + 0x12A4));
}
// 2026-12-21 소환 성전사 전용 기벽 (사용자: 긍정 3 = 스트레스 -100% / 아군 수가 적보다 많으면 피해 +20% / 방어 +15%, 부정 = 도벽)
//   기벽 목록 = *(exe+0x118E108) -> {begin,end}, 0x220 간격, +0x40 id 해시 (-f4quirk exe+0x3E0D15 와 같음)
//   기존 기벽 지우기 exe+0x5D0FA0(영웅, 0, 1) 를 영웅+0x1380/+0x1388(0x38 간격) 가 빌 때까지 (-f4quirkcycle 과 같음)
//   붙이기 Hero::AddQuirk exe+0x5CEE30(영웅, 기벽, 0, 0.0f, 1,0,0,1,0, 0) - 플래그는 영웅 생성 쪽(exe+0x3E8F14)과 같게
#define RVA_QUIRK_LIB 0x118E108u
#define RVA_QUIRK_DEL 0x5D0FA0u
#define RVA_QUIRK_ADD 0x5CEE30u
typedef void (*QuirkDelFn)(void* h, u32 idx, char b);
typedef char (*QuirkAddFn)(void* h, void* q, char a, float f, char b1, char b2, char b3, char b4, char b5, void* tl);
static void WritQuirks(u8* h) {
    static const char* ids[4] = { "hbw_q_faith", "hbw_q_formation", "hbw_q_bulwark", "kleptomaniac" };
    u8** lib = *(u8***)(g_base + RVA_QUIRK_LIB);
    if (!lib || !Readable(lib, 16) || !lib[0] || lib[1] < lib[0]) { WLog("기벽 목록 없음", -999); return; }
    int guard = 0;
    while (guard++ < 16) {
        u8* qb = *(u8**)(h + 0x1380); u8* qe = *(u8**)(h + 0x1388);
        if (!qb || qe <= qb) break;
        ((QuirkDelFn)(g_base + RVA_QUIRK_DEL))(h, 0, 1);
    }
    for (int k = 0; k < 4; k++) {
        u32 hk = HashStr(ids[k]); u8* q = 0;
        for (u8* p = lib[0]; p < lib[1]; p += 0x220) if (*(u32*)(p + 0x40) == hk) { q = p; break; }
        if (!q) { WLog("기벽 없음 (번호)", k); continue; }
        char ok = ((QuirkAddFn)(g_base + RVA_QUIRK_ADD))(h, q, 0, 0.0f, 1, 0, 0, 1, 0, 0);
        WLog("기벽 붙임 (번호/결과)", k * 10 + (ok ? 1 : 0));
    }
    WLog("기벽 수", (int)((*(u8**)(h + 0x1388) - *(u8**)(h + 0x1380)) / 0x38));
}
static int g_giveCd, g_giveLog;
static int SLen(const char* s, int cap);
// ================= 노란옷의 왕 특수 아이템 (2026-12-16, 1·2단계) =================
// 공용 보관 파일 dd_plugins\hb_relics.txt (모든 영지 파일이 같이 씀). 형식(한 줄씩, # 은 주석):
//   socket <번호|-1>                                   소켓에 넣은 보관함 칸 번호
//   item <번호0~19> uses=<n> stat=<능력치 키> stat2=<능력치2 키> pen=<패널티 키>  보관함 아이템
//   estate <영지 키> u=<n> s=<n> p=<n>                   영지별로 쓴 변경 횟수(5단계에서 씀)
// 특수 장신구 hb_tk_relic 의 클래스(장신구 라이브러리 0x488 칸)를 실행 중에 소켓 아이템 성능으로 바꿈:
//   라이브러리 칸(0x488) +0x48/+0x50/+0x58 = 버프 해시 vector<u32> (begin/end/cap), +0x39C = quest_uses. (로더는 스택 임시 객체 rbp+0x10 기준이라 +0x58/+0x3AC 로 보였음 - 칸 이동 복사 exe+0x503120 로 확인)
//   데이터의 버프 5칸이 그릇(cap) - end 만 줄여 칸 수를 맞춤(메모리 새로 안 잡음).
// 2026-12-16 20:10 사용자: 능력치 40 / 패널티 30, 수치 5단계(30/25/20/15/10%). 표는 gen_relic_opts.py 가 만든 헤더
#include "hb_relicui_text.h"
#include "hb_relicopts.h"
#define NRS (int)(sizeof(kRelicStat) / sizeof(kRelicStat[0]))
#define NRP (int)(sizeof(kRelicPen) / sizeof(kRelicPen[0]))
typedef struct { int used, uses, stat, pen, stat2, lv1, lv2, lvp; } RelicItem;   // 19:10 4줄: stat2 = 능력치 2 (stat 과 다른 값). 20:10 lv1/lv2/lvp = 수치 단계 1~5
static int RelicStat2Default(int stat) { return stat == 1 ? 2 : 1; }   // 처음 값 명중 (S_ACC), 능력치 1이 명중이면 치명타
static int RelicRollLv(void);
static void RelicPutOpt(char** pp, const RelicOpt* t, int i, int lv) { char* p = *pp; p = addStr(p, t[i].key); *p++ = ':'; *p++ = (char)('0' + (lv < 1 ? 1 : lv > 5 ? 5 : lv)); *p = 0; *pp = p; }
static char g_relicEst[4096]; static int g_relicEstLen;   // 'estate ...' 줄들 원문
static RelicItem g_relic[20]; static int g_relicSocket = -1, g_relicCd, g_relicLog, g_relicChecked, g_relicSig = -1;
static void RelicPath(u16* out, const char* name) { int n = 0; while (g_dir[n]) { out[n] = g_dir[n]; n++; } for (int i = 0; name[i]; i++) out[n++] = (u16)name[i]; out[n] = 0; }
// 2026-12-23 배포 대비: 기록 파일(hb_relics.txt, hb_smith_unlock.txt)은 모드 폴더 밖 <게임 폴더>\MisalignedWorld_save\ 에 둠
//   -> 업데이트 때 모드 폴더를 통째로 바꾸거나 지워도 특수 장신구 보관함·대장장이 해금 기록이 남음.
//   처음 한 번: 새 위치에 파일이 없고 예전 위치(dd_plugins\)에 있으면 복사해 옴(예전 파일은 그대로 둠).
//   폴더를 못 만들면(권한 등) 예전처럼 dd_plugins\ 에 씀.
static u16 g_saveDir[520]; static int g_saveInit;   // 0 = 아직, 1 = 새 위치, 2 = 예전 위치로 대신
static int CopyFileSimple(const u16* from, const u16* to) {
    static __attribute__((aligned(16))) u8 buf[65536];
    HANDLE a = CreateFileW(from, 0x80000000, 1, 0, 3, 0, 0);
    if (a == (HANDLE)(long long)-1) return 0;
    HANDLE b = CreateFileW(to, 0x40000000, 0, 0, 1 /*CREATE_NEW*/, 0, 0);
    if (b == (HANDLE)(long long)-1) { CloseHandle(a); return 0; }
    int ok = 1;
    for (;;) { DWORD rd = 0, wr = 0; if (!ReadFile(a, buf, sizeof(buf), &rd, 0)) { ok = 0; break; } if (!rd) break; if (!WriteFile(b, buf, rd, &wr, 0) || wr != rd) { ok = 0; break; } }
    CloseHandle(a); CloseHandle(b);
    return ok;
}
static void SaveDirInit(void) {
    if (g_saveInit) return;
    g_saveInit = 2;
    u16* d = g_saveDir; d[0] = 0;
    GetModuleFileNameW(0, d, 400);   // <게임>\_windows\win64\Darkest.exe
    int n = 0; while (d[n]) n++;
    for (int up = 0; up < 3 && n; up++) { if (n && d[n - 1] == '\\') n--; while (n && d[n - 1] != '\\') n--; }   // 파일 이름, win64, _windows 떼기
    if (!n) { Log("기록 파일: 게임 폴더를 못 찾음 - dd_plugins 에 그대로 저장"); return; }
    const char* sub = "MisalignedWorld_save\\"; for (int i = 0; sub[i]; i++) d[n++] = (u16)sub[i]; d[n] = 0;
    d[n - 1] = 0; CreateDirectoryW(d, 0); d[n - 1] = '\\';
    static u16 test[540]; { int k = 0; while (d[k]) { test[k] = d[k]; k++; } const char* f = "_write_test.tmp"; for (int i = 0; f[i]; i++) test[k++] = (u16)f[i]; test[k] = 0; }
    HANDLE h = CreateFileW(test, 0x40000000, 0, 0, 2 /*CREATE_ALWAYS*/, 0x04000000 /*DELETE_ON_CLOSE*/, 0);
    if (h == (HANDLE)(long long)-1) { Log("기록 파일: MisalignedWorld_save 폴더에 쓸 수 없음 - dd_plugins 에 그대로 저장"); return; }
    CloseHandle(h);
    g_saveInit = 1;
    const char* names[2] = { "hb_relics.txt", "hb_smith_unlock.txt" };
    for (int f = 0; f < 2; f++) {
        static u16 to[540], from[540]; static __attribute__((aligned(8))) u8 fd[600];
        int k = 0; while (d[k]) { to[k] = d[k]; k++; } for (int i = 0; names[f][i]; i++) to[k++] = (u16)names[f][i]; to[k] = 0;
        HANDLE x = FindFirstFileW(to, fd);
        if (x != (HANDLE)(long long)-1) { FindClose(x); continue; }
        RelicPath(from, names[f]);
        x = FindFirstFileW(from, fd);
        if (x == (HANDLE)(long long)-1) continue;
        FindClose(x);
        char m[140]; char* p = addStr(m, "기록 파일: 예전 위치(dd_plugins)의 "); p = addStr(p, names[f]);
        p = addStr(p, CopyFileSimple(from, to) ? " 을 MisalignedWorld_save 로 복사함" : " 복사 실패"); *p = 0; Log(m);
    }
    Log("기록 파일: <게임 폴더>\\MisalignedWorld_save 사용");
}
static void SavePath(u16* out, const char* name) {
    SaveDirInit();
    if (g_saveInit != 1) { RelicPath(out, name); return; }
    int n = 0; while (g_saveDir[n]) { out[n] = g_saveDir[n]; n++; } for (int i = 0; name[i]; i++) out[n++] = (u16)name[i]; out[n] = 0;
}
static int KeyIdx(const RelicOpt* t, int n, const char* s, int len) {
    for (int i = 0; i < n; i++) { int k = 0; while (k < len && t[i].key[k] && t[i].key[k] == s[k]) k++; if (k == len && !t[i].key[k]) return i; }
    return -1;
}
// 20:10 'KEY:단계' 읽기. 단계 없으면 5. 옛 키(S_ACC5 등)는 새 옵션 5단계
static int OptParse(const RelicOpt* t, int n, const RelicOld* old, int nOld, const char* s, int len, int* lv) {
    int cl = len; for (int i = 0; i < len; i++) if (s[i] == ':') { cl = i; break; }
    *lv = 5; if (cl + 1 < len && s[cl + 1] >= '1' && s[cl + 1] <= '5') *lv = s[cl + 1] - '0';
    int x = KeyIdx(t, n, s, cl); if (x >= 0) return x;
    for (int i = 0; i < nOld; i++) { int k = 0; while (k < cl && old[i].key[k] && old[i].key[k] == s[k]) k++; if (k == cl && !old[i].key[k]) { *lv = 5; return old[i].idx; } }
    return -1;
}
static int ParseInt(const char* s, const char* e) { int v = 0, neg = 0; if (s < e && *s == '-') { neg = 1; s++; } while (s < e && *s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0'); return neg ? -v : v; }
static void RelicWriteDefault(void) {
    u16 p[540]; SavePath(p, "hb_relics.txt");
    HANDLE h = CreateFileW(p, 0x40000000, 1, 0, 1 /*CREATE_NEW*/, 0, 0);
    if (h == (HANDLE)(long long)-1) return;
    const char* t =
        "# 흐릿한 경계선 - 노란옷의 왕 특수 아이템 공용 보관 파일 (모든 영지 파일이 같이 씀)\r\n"
        "# socket <보관함 칸 번호, 없으면 -1>  : 새 영지 시작 때 장신구로 나올 아이템\r\n"
        "# item <칸 0~19> uses=<원정 사용 횟수> stat=<능력치 1> stat2=<능력치 2> pen=<패널티>\r\n"
        "# 값 = <옵션 키>:<수치 단계 1~5>  (옵션 목록은 대장간 NPC 창 '옵션 목록' 또는 gen_relic_opts.py)\r\n"
        "# estate <영지 키> u=<횟수줄 변경 수> s=<능력치1줄> t=<능력치2줄> p=<패널티줄>  (영지별 변경 횟수)\r\n"
        "socket -1\r\n";   // 2026-12-23 배포판: 빈 보관함으로 시작 (예전엔 시험용 아이템 1개 + 소켓 0)
    DWORD w; WriteFile(h, t, (DWORD)SLen(t, 4000), &w, 0); CloseHandle(h);
    Log("특수 아이템: 공용 보관 파일 hb_relics.txt 새로 만듦 (빈 보관함)");
}
static int RelicLoad(void) {
    u16 p[540]; SavePath(p, "hb_relics.txt");
    HANDLE h = CreateFileW(p, 0x80000000, 3, 0, 3, 0, 0);
    if (h == (HANDLE)(long long)-1) { RelicWriteDefault(); h = CreateFileW(p, 0x80000000, 3, 0, 3, 0, 0); if (h == (HANDLE)(long long)-1) return 0; }
    static char buf[8192]; DWORD rd = 0; ReadFile(h, buf, sizeof(buf) - 1, &rd, 0); CloseHandle(h); buf[rd] = 0;
    for (int i = 0; i < 20; i++) g_relic[i].used = 0;
    g_relicSocket = -1; g_relicEstLen = 0;
    char* s = buf; if ((u8)s[0] == 0xEF && (u8)s[1] == 0xBB && (u8)s[2] == 0xBF) s += 3;
    while (*s) {
        char* e = s; while (*e && *e != '\n') e++;
        char* le = e; while (le > s && (le[-1] == '\r' || le[-1] == ' ' || le[-1] == '\t')) le--;
        if (s < le && *s != '#') {
            if (le - s > 7 && s[0]=='e'&&s[1]=='s'&&s[2]=='t'&&s[3]=='a'&&s[4]=='t'&&s[5]=='e'&&s[6]==' ') {   // 영지별 변경 횟수 줄은 그대로 보관(다시 쓸 때 남김)
                int n = (int)(le - s); if (g_relicEstLen + n + 2 < (int)sizeof(g_relicEst)) { for (int i = 0; i < n; i++) g_relicEst[g_relicEstLen++] = s[i]; g_relicEst[g_relicEstLen++] = '\r'; g_relicEst[g_relicEstLen++] = '\n'; }
            }
            else if (le - s > 7 && s[0]=='s'&&s[1]=='o'&&s[2]=='c'&&s[3]=='k'&&s[4]=='e'&&s[5]=='t'&&s[6]==' ') g_relicSocket = ParseInt(s + 7, le);
            else if (le - s > 5 && s[0]=='i'&&s[1]=='t'&&s[2]=='e'&&s[3]=='m'&&s[4]==' ') {
                char* q = s + 5; int idx = ParseInt(q, le);
                if (idx >= 0 && idx < 20) {
                    RelicItem it = { 1, 1, 0, RELIC_PEN_DEFAULT, -1, 5, 5, 5 };
                    while (q < le) {
                        while (q < le && *q != ' ') q++; while (q < le && *q == ' ') q++;
                        char* k = q; while (q < le && *q != '=' && *q != ' ') q++;
                        if (q < le && *q == '=') {
                            char* v = ++q; while (q < le && *q != ' ') q++;
                            if (q - v > 0) {
                                if (k[0]=='u') { it.uses = ParseInt(v, q); if (it.uses < 1) it.uses = 1; if (it.uses > 99) it.uses = 99; }
                                else if (k[0]=='s' && q - k > 5 && k[4]=='2') { int l; int x = OptParse(kRelicStat, NRS, kRelicStatOld, 8, v, (int)(q - v), &l); if (x >= 0) { it.stat2 = x; it.lv2 = l; } }
                                else if (k[0]=='s') { int l; int x = OptParse(kRelicStat, NRS, kRelicStatOld, 8, v, (int)(q - v), &l); if (x >= 0) { it.stat = x; it.lv1 = l; } }
                                else if (k[0]=='p') { int l; int x = OptParse(kRelicPen, NRP, kRelicPenOld, 6, v, (int)(q - v), &l); if (x >= 0 && kRelicPen[x].ok) { it.pen = x; it.lvp = l; } }
                            }
                        }
                    }
                    if (it.stat2 < 0 || it.stat2 == it.stat) { it.stat2 = RelicStat2Default(it.stat); it.lv2 = 5; }   // 옛 줄(stat2 없음) -> 처음 값
                    g_relic[idx] = it;
                }
            }
        }
        s = *e ? e + 1 : e;
    }
    return 1;
}
#define OFF_TC_BUFF_B  0x48
#define OFF_TC_BUFF_E  0x50
#define OFF_TC_BUFF_C  0x58
#define OFF_TC_QUSES   0x39C
static int RelicCheckLayout(void) {   // 성문잔해(quest_uses 3) 로 칸 위치가 맞는지 먼저 확인
    u8* c = FindTrinketClass(HashStr("hb_tk_gate_rubble")); if (!c) return 0;
    u32* b = *(u32**)(c + OFF_TC_BUFF_B); u32* e = *(u32**)(c + OFF_TC_BUFF_E); u32* cap = *(u32**)(c + OFF_TC_BUFF_C);
    int q = *(int*)(c + OFF_TC_QUSES);
    int ok = q == 3 && b && e >= b && cap >= e && e - b >= 1 && e - b <= 40 && Readable(b, 4) && *b == HashStr("HBTK_RUBBLE_WALL");
    char m[160]; char* p = addStr(m, "특수 아이템: 장신구 칸 위치 확인(성문잔해) quest_uses="); p = addNum(p, q); p = addStr(p, " 버프 "); p = addNum(p, b && e >= b ? (long long)(e - b) : -1);
    p = addStr(p, ok ? " -> 맞음" : " -> 다름, 바꾸기 안 함"); *p = 0; Log(m);
    return ok ? 1 : -1;
}
static void RelicApply(void) {
    u8* c = FindTrinketClass(HashStr("hb_tk_relic")); if (!c) return;
    u32* b = *(u32**)(c + OFF_TC_BUFF_B); u32* cap = *(u32**)(c + OFF_TC_BUFF_C);
    if (!b || cap < b || !Readable(b, 4)) return;
    int room = (int)(cap - b);
    RelicItem it = { 1, 1, 0, RELIC_PEN_DEFAULT, 1, 5, 5, 5 };   // 소켓 비면 처음 값 (받는 피해 -5%, 명중 +5, 받는 스트레스 +50%)
    if (g_relicSocket >= 0 && g_relicSocket < 20 && g_relic[g_relicSocket].used) it = g_relic[g_relicSocket];
    int sig = (int)((u32)it.uses * 2654435761u ^ (u32)(it.stat * 50 + it.lv1) * 40503u ^ (u32)(it.stat2 * 50 + it.lv2) * 9973u ^ (u32)(it.pen * 50 + it.lvp));
    u32 hs[8]; int n = 0;
    #define LV_(l) ((l) < 1 ? 0 : (l) > 5 ? 4 : (l) - 1)
    for (int k = 0; k < 2 && kRelicStat[it.stat].buffs[LV_(it.lv1)][k]; k++) hs[n++] = HashStr(kRelicStat[it.stat].buffs[LV_(it.lv1)][k]);
    if (it.stat2 >= 0 && it.stat2 < NRS && it.stat2 != it.stat) for (int k = 0; k < 2 && kRelicStat[it.stat2].buffs[LV_(it.lv2)][k]; k++) hs[n++] = HashStr(kRelicStat[it.stat2].buffs[LV_(it.lv2)][k]);
    for (int k = 0; k < 2 && kRelicPen[it.pen].buffs[LV_(it.lvp)][k]; k++) hs[n++] = HashStr(kRelicPen[it.pen].buffs[LV_(it.lvp)][k]);
    #undef LV_
    hs[n++] = HashStr("HBTK_FLAVOR_RELIC");   // 15:20 사용자: 성능 밑 한 줄 띄우고 플레이버(빨간 글) - 20:10 데이터 버프 칸 8개 (최대 2+2+2+1)
    if (n > room) { Log("특수 아이템: 버프 칸이 모자라 바꾸기 안 함"); return; }
    // 16:05 고침: 새 게임/다른 영지 불러오기 때 게임이 장신구 데이터를 다시 읽어 처음 값으로 돌아가는데,
    //   예전엔 '지난번과 같은 값(sig)'이면 건너뛰어서 옛길 반지가 처음 성능으로 나왔음 -> 실제 칸 내용을 비교
    {
        u32* e = *(u32**)(c + OFF_TC_BUFF_E); int same = (e == b + n) && *(int*)(c + OFF_TC_QUSES) == it.uses;
        for (int i = 0; same && i < n; i++) if (b[i] != hs[i]) same = 0;
        if (same) { g_relicSig = sig; return; }
    }
    for (int i = 0; i < n; i++) b[i] = hs[i];
    *(u32**)(c + OFF_TC_BUFF_E) = b + n;
    *(int*)(c + OFF_TC_QUSES) = it.uses;
    g_relicSig = sig;
    if (g_relicLog < 30) { g_relicLog++; char m[200]; char* p = addStr(m, "특수 아이템 적용: 소켓 "); p = addNum(p, g_relicSocket); p = addStr(p, ", 원정 사용 "); p = addNum(p, it.uses);
        p = addStr(p, "회, 능력치 "); RelicPutOpt(&p, kRelicStat, it.stat, it.lv1); p = addStr(p, " + "); RelicPutOpt(&p, kRelicStat, it.stat2, it.lv2); p = addStr(p, ", 패널티 "); RelicPutOpt(&p, kRelicPen, it.pen, it.lvp); *p = 0; Log(m); }
}
// 3단계: 옛길(튜토리얼 원정) 시작 때 소켓 아이템을 원정 인벤토리(식량 옆)에 넣음. (2026-12-16)
//   파티 인벤토리 = [exe+0x118E2C8]+0x218, 넣기 = exe+0x5DFB00(inv, item, 1) (원작 디버그 "-raidtrinket ... added to the party inventory" exe+0x3E15F8~0x3E1612 와 같은 사용법)
//   옛길 판별: 원작처럼 [원정+0x52C0] 퀘스트의 +0x40 해시 == "tutorial". 이미 가지고 있으면(한도 1) 안 줌.
static u8* g_rrRaid; static int g_rrWait, g_rrDone, g_rrLog;
static int g_ruLast, g_ruCnt; static u8* g_raidUI;
// 2026-12-21 15:20 출정 지도 선택 정리 (사용자: 흐릿한 경계선 지도에서 왕국 원정 고르고 ESC -> 다시 출정 누르면
//   어긋난 세계를 안 열었는데 원래 지도에 왕국 원정이 골라져 있음). 게임은 지도를 다시 열어도 전에 고른 원정 번호를 기억함.
//   지도 종류 = 출정 지도 배치(exe+0x2B8D6A8, std::map 머리 +0x10, 노드 +0x1C 던전 해시, +0x20 지도 x) 에서 hb_kingdom 의 x 가 -5000 이면 원래 지도
//   (hazy_border.dll ApplyLayout 이 숨긴 던전을 -5000 으로 보냄). 고른 번호 = *(exe+0x118E138)+0x1248.
//   지도에서 고른 뒤 지도 종류가 바뀌었는데 같은 번호가 그대로면(보급 화면 중 제외) 선택을 비움(-1).
static int QsFind(u8* head, u8* n, u32 hk, int depth) {   // 트리 전체 훑기 (hazy.cpp ForEachNode 와 같은 방식)
    if (!n || n == head || depth > 64 || !Readable(n, 0x48) || *(n + 0x19)) return 0;
    if (*(u32*)(n + 0x1C) == hk) { float qx = *(float*)(n + 0x20); return qx < -4000.0f ? 1 : 2; }
    int r = QsFind(head, *(u8**)(n + 0x00), hk, depth + 1); if (r) return r;
    return QsFind(head, *(u8**)(n + 0x10), hk, depth + 1);
}
static int QsMode(void) {
    u8* obj = g_base + 0x2B8D6A8u; u8* head = *(u8**)(obj + 0x10);
    if (!head || !Readable(head, 0x20)) return 0;
    return QsFind(head, *(u8**)(head + 0x08), HashStr("hb_kingdom"), 0);
    return 0;
}
static int TownStateVt(void) {   // 1 영지 기본, 2 출정 지도, 3 보급, 0 그 밖
    u8* ctrl = *(u8**)(g_base + 0x118E060u); if (!ctrl || !Readable(ctrl, 0xA8)) return 0;
    int idx = *(int*)(ctrl + 0x18); u8** tbl = *(u8***)(ctrl + 0x90);
    if (idx < 0 || idx >= 17 || !tbl || !Readable(tbl, 17 * 8)) return 0;
    u8* st = tbl[idx]; if (!st || !Readable(st, 8)) return 0;
    u32 vt = (u32)(*(u8**)st - g_base);
    if (vt == 0xE7EEC0u || vt == 0xE7EE88u) return 1;
    if (vt == 0xE7EDE0u) return 2;
    if (vt == 0xE80390u) return 3;
    return 0;
}
static void QsSelFrame(void) {
    static int selMode, selIdx = -1, lg, wasRaid;
    // 2026-12-23 14:50 원정에서 돌아오면(퇴각·완료) 전에 고른 원정 번호를 비움 - 돌아온 뒤 원정 목록 순서가 바뀌어
    //  같은 번호가 다른 원정(예: 어긋난 세계를 안 열었는데 왕국 '가려진 안개 걷어내기')을 가리키는 일이 있었음
    {
        u8* rr = *(u8**)(g_base + RVA_RAID);
        if (rr) wasRaid = 1;
        else if (wasRaid) {
            u8* oo = *(u8**)(g_base + 0x118E138u);
            if (oo && Readable(oo + 0x1220, 0x30)) {
                int* pp = (int*)(oo + 0x1248);
                if (lg < 30) { lg++; char bb[96]; char* q = addStr(bb, "출정 지도: 원정에서 돌아와 전에 고른 원정 선택 비움 (번호 "); q = addNum(q, *pp); q = addStr(q, ")"); *q = 0; Log(bb); }
                *pp = -1; selIdx = -1; wasRaid = 0;
            }
        }
    }
    int st = TownStateVt(); if (st == 0 || st == 3) return;
    int m = QsMode(); if (!m) return;
    u8* o = *(u8**)(g_base + 0x118E138u); if (!o || !Readable(o + 0x1220, 0x30)) return;
    int* pidx = (int*)(o + 0x1248); int idx = *pidx;
    if (selIdx >= 0 && idx == selIdx && m != selMode) {
        *pidx = -1;
        if (lg < 30) { lg++; char b[96]; char* p = addStr(b, "출정 지도: 지도 종류가 바뀌어 전에 고른 원정 선택 비움 (번호 "); p = addNum(p, idx); p = addStr(p, ")"); *p = 0; Log(b); }
        selIdx = -1; return;
    }
    // 2026-12-23 15:00 출정 지도가 열려 있는데 고른 원정의 던전이 지금 지도에서 숨겨진 던전(배치 x < -4000, 예: 어긋난 세계를 안 열었을 때의 hb_kingdom)이면 비움.
    //  게임이 지도를 열 때 0번 원정을 스스로 고르기도 해서(로그 '번호 0'), 원정에서 돌아올 때 비우는 것만으로는 부족했음.
    //  원정 목록 = 캠페인+0x1230/+0x1238 (간격 0x2F0), 원정+0x110 = 던전, 던전+0x40 = 이름 해시 (exe 0x3F1035 과 같은 방식)
    // 2026-12-23 15:05 고른 원정 = 게임과 같은 방식(exe 0x3F1035/0x6E21D1): 0<=번호<개수 -> 목록, 아니면 번호 == 캠페인+0x1220 일 때 캠페인+0x12C0 원정.
    //  영지로 돌아올 때 게임이 번호 = +0x1220 으로 되돌림(exe 0x3DE6EB) -> 14:50 의 '번호>=0' 검사로는 못 잡았음.
    if (st == 2) {
        static int dIdx = -99, dS = -99, dlg;
        int s1220 = *(int*)(o + 0x1220);
        u8* qb = *(u8**)(o + 0x1230); u8* qe = *(u8**)(o + 0x1238);
        long long n = (qb && qe > qb) ? (qe - qb) / 0x2F0 : 0;
        u8* qq = 0; int cur = *pidx;
        if (cur >= 0 && cur < n) qq = qb + (long long)cur * 0x2F0;
        else if (cur == s1220) qq = o + 0x12C0;
        u32 hk = 0; int fr = 0;
        if (qq && Readable(qq + 0x110, 8)) {
            u8* dg = *(u8**)(qq + 0x110);
            if (dg && Readable(dg + 0x40, 4)) {
                hk = *(u32*)(dg + 0x40);
                u8* hobj = g_base + 0x2B8D6A8u; u8* head = *(u8**)(hobj + 0x10);
                if (head && Readable(head, 0x20)) fr = QsFind(head, *(u8**)(head + 0x08), hk, 0);
            }
        }
        if ((cur != dIdx || s1220 != dS) && dlg < 40) {
            dlg++; dIdx = cur; dS = s1220;
            char b3[200]; char* q = addStr(b3, "출정 지도 진단: 번호 "); q = addNum(q, cur); q = addStr(q, ", +1220 "); q = addNum(q, s1220);
            q = addStr(q, ", 원정 수 "); q = addNum(q, (int)n); q = addStr(q, ", 지도 "); q = addNum(q, m);
            q = addStr(q, qq == o + 0x12C0 ? ", 특별 원정칸" : (qq ? ", 목록" : ", 없음"));
            q = addStr(q, ", 던전 숨김 "); q = addNum(q, fr); q = addStr(q, hk == HashStr("hb_kingdom") ? " (hb_kingdom)" : ""); *q = 0; Log(b3);
        }
        if (fr == 1) {
            int nv = (s1220 == -1) ? -1 : -1;   // -1 이 +1220 과 같으면 특별칸이 다시 골라지므로 아래에서 +1220 도 비움
            if (s1220 == -1 && qq == o + 0x12C0) { /* 특별칸 자체가 숨김 던전 - 번호로는 못 비움 */ }
            else {
                if (cur == s1220 && s1220 >= 0) *(int*)(o + 0x1220) = -1;
                *pidx = nv;
                if (lg < 30) { lg++; char b2[120]; char* q = addStr(b2, "출정 지도: 지금 지도에 없는 던전의 원정이 골라져 있어 비움 (번호 "); q = addNum(q, cur); q = addStr(q, ", +1220 "); q = addNum(q, s1220); q = addStr(q, ")"); *q = 0; Log(b2); }
                selIdx = -1; return;
            }
        }
    }
    if (st == 2) { selMode = m; selIdx = *pidx; }
}
static void GloveFrame(void);
static void SmithArrivalMark(int inRaid); static int g_arrInsTown;
static int FindStrIn(u8* b, int n, const char* s) {
    int L = SLen(s, 64);
    for (int i = 0; i + L <= n; i++) { int k = 0; while (k < L && b[i + k] == (u8)s[k]) k++; if (k == L) return i; }
    return -1;
}
// 2026-12-16 09:40 원정 불러오기 직후(로딩 화면 동안)에 넣음 -> 화면이 뜰 때 이미 식량 옆에 있음.
//   원정 시작 함수 exe+0x3D7E80 안의 'call 원정 불러오기(exe+0x60EEE0, persist.raid.json 읽음)' 자리 exe+0x3D7FBE 12바이트
//   (E8 rel32 + mov [r15+0x188B],al) 를 'movabs rax,스텁 / call rax' 로 바꿈. 스텁: 원래 함수 호출 -> [r15+0x188B]=al -> RelicGiveAtLoad(al) -> al 되돌림.
//   옛길 새 파일은 scripts\starting_save\persist.raid.json(식량 2개)을 이 함수로 읽음.
static void RelicNewGameReset(void);
static int g_rlHooked;
static void RelicGiveAtLoad(int okLoad) {
    char m[200]; char* p;
    if (!okLoad) return;
    u8* r = *(u8**)(g_base + RVA_RAID);
    if (!r || !Readable(r, 0x5400)) { Log("특수 아이템: 원정 불러온 직후 원정 객체 못 읽음"); return; }
    u8* q = *(u8**)(r + 0x52C0);
    int tut = (q && Readable(q, 0x110) && q[0x104] && *(u32*)(q + 0x40) == HashStr("tutorial"));
    if (!tut) return;   // 옛길이 아니면 조용히 넘어감
    RelicNewGameReset();   // 5단계-4: 새 게임(옛길) = 이 게임 파일의 3줄 변경 횟수 0 으로
    u32 h = HashStr("hb_tk_relic"); u8* cls = FindTrinketClass(h);
    if (!cls) { Log("특수 아이템: 옛길 - 라이브러리에 hb_tk_relic 없음(모드 꺼진 파일)"); return; }
    if (g_relicChecked != 1) g_relicChecked = RelicCheckLayout();
    if (RelicLoad() && g_relicChecked == 1) RelicApply();   // 파일 지금 읽고 성능도 바로 맞춤
    if (g_relicSocket < 0 || g_relicSocket >= 20 || !g_relic[g_relicSocket].used) { Log("특수 아이템: 옛길이지만 소켓이 비어 있어 지급 안 함"); return; }
    // 이미 가지고 있는지: 파티 인벤토리(+0x218: +8/+0x10 아이템 0x5A8 간격, +0 수량, +0x88 id 해시) + 영지 보관함·영웅 장착(보유 수 함수, 원정 가방 0)
    u8** ib = (u8**)(r + 0x218 + 8);
    if (Readable(ib, 16) && ib[0] && ib[1] > ib[0] && (u64)(ib[1] - ib[0]) % 0x5A8 == 0 && (u64)(ib[1] - ib[0]) <= 0x5A8 * 64)
        for (u8* it = ib[0]; it < ib[1]; it += 0x5A8) if (*(int*)it > 0 && *(u32*)(it + 0x88) == h) { Log("특수 아이템: 옛길 - 이미 인벤토리에 있어 지급 안 함"); return; }
    static __attribute__((aligned(16))) u64 cnt[2]; cnt[0] = 0; cnt[1] = 0;
    ((OwnCountFn)(g_base + RVA_OWNCOUNT))(cnt, 0, 0);
    int lim = ((AtLimitFn)(g_base + RVA_ATLIMIT))(h, cnt) ? 1 : 0;
    ((MapFreeFn)(g_base + RVA_MAPFREE))(cnt, cnt);
    if (lim) { Log("특수 아이템: 옛길 - 이미 가지고 있어 지급 안 함"); return; }
    char type[64], id[64]; cpy64(type, "trinket"); cpy64(id, "hb_tk_relic");
    u64 vec[3] = { 0, 0, 0 };
    memset(g_item, 0, sizeof(g_item)); memset(g_tmpl, 0, sizeof(g_tmpl));
    ((ItemNewFn)(g_base + RVA_ITEM_NEW))(g_item, type, id, 1, *(int*)(cls + 0x394), *(int*)(cls + 0x39C), 0, vec, g_tmpl);
    ((ObjFn)(g_base + RVA_VEC_DEL))(vec);
    int ok = ((InvAddFn)(g_base + RVA_INV_ADD))(r + 0x218, g_item, 1);   // 파티 인벤토리 = 원정+0x218 (원작 디버그 -raidtrinket exe+0x3E160B 와 같음)
    ((ObjFn)(g_base + RVA_ITEM_DEL))(g_item);
    p = addStr(m, "특수 아이템: 옛길 불러오기 직후 파티 인벤토리에 넣음 (결과 "); p = addNum(p, ok); p = addStr(p, ")"); *p = 0; Log(m);
}
static void TryHookRaidLoad(void) {
    u8* site = g_base + 0x3D7FBE;
    static const u8 want[12] = { 0xE8, 0x1D, 0x6F, 0x23, 0x00, 0x41, 0x88, 0x87, 0x8B, 0x18, 0x00, 0x00 };
    for (int i = 0; i < 12; i++) if (site[i] != want[i]) { Log("특수 아이템: 원정 불러오기 자리가 예상과 달라 설치 안 함"); g_rlHooked = -1; return; }
    u8* t = (u8*)VirtualAlloc(0, 128, 0x3000, 0x40); if (!t) { g_rlHooked = -1; return; }
    u8* c = t;
    *c++ = 0x53;                                                   // push rbx
    *c++ = 0x48; *c++ = 0xB8; *(u64*)c = (u64)(g_base + 0x60EEE0); c += 8;   // movabs rax, 원래 함수
    *c++ = 0xFF; *c++ = 0xD0;                                      // call rax
    *c++ = 0x41; *c++ = 0x88; *c++ = 0x87; *(u32*)c = 0x188B; c += 4;        // mov [r15+0x188B], al (원래 다음 명령)
    *c++ = 0x0F; *c++ = 0xB6; *c++ = 0xD8;                         // movzx ebx, al
    *c++ = 0x89; *c++ = 0xD9;                                      // mov ecx, ebx
    *c++ = 0x48; *c++ = 0x83; *c++ = 0xEC; *c++ = 0x20;            // sub rsp, 0x20
    *c++ = 0x48; *c++ = 0xB8; *(u64*)c = (u64)(void*)&RelicGiveAtLoad; c += 8;  // movabs rax, RelicGiveAtLoad
    *c++ = 0xFF; *c++ = 0xD0;                                      // call rax
    *c++ = 0x48; *c++ = 0x83; *c++ = 0xC4; *c++ = 0x20;            // add rsp, 0x20
    *c++ = 0x89; *c++ = 0xD8;                                      // mov eax, ebx
    *c++ = 0x5B;                                                   // pop rbx
    *c++ = 0xC3;                                                   // ret
    DWORD old;
    if (!VirtualProtect(site, 12, 0x40, &old)) { g_rlHooked = -1; return; }
    site[0] = 0x48; site[1] = 0xB8; *(u64*)(site + 2) = (u64)t; site[10] = 0xFF; site[11] = 0xD0;   // movabs rax, 스텁 / call rax
    VirtualProtect(site, 12, old, &old);
    FlushInstructionCache(GetCurrentProcess(), site, 12);
    g_rlHooked = 1;
    Log("특수 아이템: 원정 불러오기 자리 가로챔 (옛길 시작 때 장신구 지급)");
}
// 4단계(2026-12-16): 노란옷의 왕 보상 hb_tk_relic_reward 가 영지 장신구 칸에 들어오면 -> 공용 보관함(hb_relics.txt)에 'item N ...' 한 줄 추가하고
//   영지 칸의 그 아이템은 수량 0 으로 만들어 없앰(원작도 수량 0 이하 칸은 빈 칸으로 셈, exe+0x5D6549). 보관함 20개 꽉 차면 그대로 두고 로그.
// 보관함 파일 전체를 다시 씀 (NPC 창에서 판매·소켓·성능 바꿀 때). 설명 줄 + socket + item + estate 줄
static int RelicSaveAll(void) {
    u16 pth[540]; SavePath(pth, "hb_relics.txt");
    HANDLE h = CreateFileW(pth, 0x40000000, 1, 0, 2 /*CREATE_ALWAYS*/, 0, 0);
    if (h == (HANDLE)(long long)-1) { Log("특수 아이템: hb_relics.txt 다시 쓰기 실패"); return 0; }
    static char t[8192]; char* p = t;
    p = addStr(p, "# 흐릿한 경계선 - 노란옷의 왕 특수 아이템 공용 보관 파일 (모든 영지 파일이 같이 씀, 대장간 NPC 창이 고침)\r\n");
    p = addStr(p, "# socket <보관함 칸 번호, 없으면 -1>  : 새 영지 시작 때 장신구로 나올 아이템\r\n");
    p = addStr(p, "# item <칸 0~19> uses=<원정 사용 횟수> stat=<능력치 1> stat2=<능력치 2> pen=<패널티>\r\n");
    p = addStr(p, "# 값 = <옵션 키>:<수치 단계 1~5>  (옵션 목록은 대장간 NPC 창 '옵션 목록' 또는 gen_relic_opts.py)\r\n");
    p = addStr(p, "# estate <영지 키> u=<횟수줄 변경 수> s=<능력치1줄> t=<능력치2줄> p=<패널티줄>\r\n");
    p = addStr(p, "socket "); p = addNum(p, g_relicSocket); p = addStr(p, "\r\n");
    for (int i = 0; i < 20; i++) if (g_relic[i].used) {
        p = addStr(p, "item "); p = addNum(p, i); p = addStr(p, " uses="); p = addNum(p, g_relic[i].uses);
        p = addStr(p, " stat="); RelicPutOpt(&p, kRelicStat, g_relic[i].stat, g_relic[i].lv1); p = addStr(p, " stat2="); RelicPutOpt(&p, kRelicStat, g_relic[i].stat2, g_relic[i].lv2); p = addStr(p, " pen="); RelicPutOpt(&p, kRelicPen, g_relic[i].pen, g_relic[i].lvp); p = addStr(p, "\r\n");
    }
    for (int i = 0; i < g_relicEstLen; i++) *p++ = g_relicEst[i];
    DWORD w = 0; WriteFile(h, t, (DWORD)(p - t), &w, 0); CloseHandle(h);
    g_relicSig = -1;   // 성능 다시 맞추게
    return w == (DWORD)(p - t);
}
// 영지 골드 더하기 (지갑 = 캠페인+0xE50, 화폐 목록 +0x20/+0x28 0x48 간격, +0 양, +0x44 종류 해시)
static int EstateAddGold(int n) {
    u8* c = *(u8**)(g_base + RVA_CAMPAIGN); if (!c || !Readable(c + 0xE50, 0x30)) return 0;
    u8* b = *(u8**)(c + 0xE70); u8* e = *(u8**)(c + 0xE78);
    if (!b || e <= b || (u64)(e - b) % 0x48 || (u64)(e - b) > 0x48 * 64 || !Readable(b, (SIZE_T)(e - b))) return 0;
    u32 g = HashStr("gold");
    for (u8* q = b; q < e; q += 0x48) if (*(u32*)(q + 0x44) == g) { *(int*)q += n; return 1; }
    return 0;
}
static int RelicAppendItem(int idx) {
    u16 pth[540]; SavePath(pth, "hb_relics.txt");
    HANDLE h = CreateFileW(pth, 4 /*FILE_APPEND_DATA*/, 1, 0, 4 /*OPEN_ALWAYS*/, 0, 0);
    if (h == (HANDLE)(long long)-1) return 0;
    char t[200]; char* p = addStr(t, "\r\nitem "); p = addNum(p, idx); p = addStr(p, " uses=1 stat=S_DMGRECV:5 stat2=S_ACC:5 pen=P_STRESS:5   # 노란옷의 왕 보상\r\n"); *p = 0;
    DWORD w = 0; WriteFile(h, t, (DWORD)(p - t), &w, 0); CloseHandle(h);
    return w == (DWORD)(p - t);
}
static int g_rcLog;
static void RelicConvertFrame(void) {
    // 원정 중엔 안 함. 원정 객체 포인터는 원정이 끝난 뒤 영지에서도 남아 있을 수 있어(10:32 확인) -> 원정 화면이 최근 2초 안에 그려졌는지로 판단
    if (g_ruCnt > 0 && g_frameNo - g_ruLast < 120) return;
    static int dl; int gold = EstateGold();
    if (gold < 0) { if (dl < 3) { dl++; Log("특수 아이템 옮기기: 영지 골드 못 읽음 - 대기"); } return; }
    u8* c = *(u8**)(g_base + RVA_CAMPAIGN); if (!c) return;
    u8* inv = c + (*(u8*)(g_base + RVA_ALTINV) ? 0xEF0 : 0xE88);
    u8** ib = (u8**)(inv + 8);
    if (!Readable(ib, 16) || !ib[0] || ib[1] <= ib[0] || (u64)(ib[1] - ib[0]) % 0x5A8 || (u64)(ib[1] - ib[0]) > 0x5A8 * 20000) { if (dl < 6) { dl++; char m[200]; char* p = addStr(m, "특수 아이템 옮기기: 영지 장신구 칸 목록 못 읽음 c="); p = addHex(p, (u64)c); p = addStr(p, " alt="); p = addNum(p, *(u8*)(g_base + RVA_ALTINV));
        if (Readable(ib, 16)) { p = addStr(p, " b="); p = addHex(p, (u64)ib[0]); p = addStr(p, " e="); p = addHex(p, (u64)ib[1]); p = addStr(p, " n="); p = addNum(p, *(int*)(inv + 0x24)); } else p = addStr(p, " (inv+8 못 읽음)");
        *p = 0; Log(m); } return; }
    u32 h = HashStr("hb_tk_relic_reward");
    int nUsed = *(int*)(inv + 0x24);   // 영지 칸은 9999칸 미리 잡혀 있음(10:42 확인) -> 빈 칸 아닌 것 nUsed 개만 보고 멈춤
    if (dl < 6) { dl++; int n = 0, f = 0; for (u8* it = ib[0]; it < ib[1] && n < nUsed; it += 0x5A8) { if (*(int*)it > 0) n++; if (*(int*)it > 0 && *(u32*)(it + 0x88) == h) f++; }
        char m[120]; char* p = addStr(m, "특수 아이템 옮기기 확인: 영지 장신구 칸 "); p = addNum(p, n); p = addStr(p, "개, 보상 아이템 "); p = addNum(p, f); p = addStr(p, "개"); *p = 0; Log(m); }
    int seen = 0;
    for (u8* it = ib[0]; it < ib[1] && seen < nUsed; it += 0x5A8) {
        if (*(int*)it <= 0) continue;
        seen++;
        if (*(u32*)(it + 0x88) != h) continue;
        RelicLoad();
        int idx = -1; for (int i = 0; i < 20; i++) if (!g_relic[i].used) { idx = i; break; }
        char m[160]; char* p;
        if (idx < 0) { if (g_rcLog < 10) { g_rcLog++; Log("특수 아이템: 보관함 20개 꽉 참 - 보상 아이템을 옮기지 못함(영지 칸에 그대로)"); } return; }
        if (!RelicAppendItem(idx)) { if (g_rcLog < 10) { g_rcLog++; Log("특수 아이템: hb_relics.txt 쓰기 실패 - 보상 아이템 그대로 둠"); } return; }
        *(int*)it = 0;                               // 영지 칸에서 없앰
        if (*(int*)(inv + 0x24) > 0) (*(int*)(inv + 0x24))--;   // 칸 안 빈 아이템 수(+0x24, exe+0x61D807 이 씀)도 맞춤
        RelicLoad();
        // 12:29 확인: 영지 칸에서 뺀 게 저장 안 된 채 게임을 끄면 다음에 다시 살아나 또 옮겨짐(중복) -> 바로 영지 저장
        //   영지 저장 = exe+0x567990(캠페인+0xE50) (원작 저장 작업 exe+0x3F7E86 과 같은 사용법, persist.estate.json - 장신구 칸 포함)
        ((ObjFn)(g_base + 0x567990))(c + 0xE50);
        p = addStr(m, "특수 아이템: 노란옷의 왕 보상을 공용 보관함 칸 "); p = addNum(p, idx); p = addStr(p, " 에 넣고 영지 칸에서 뺌 (영지 저장함)"); *p = 0; Log(m);
    }
}
// 4단계-2(2026-12-16): 공용 보관함이 20개 꽉 차면 노란옷의 왕 원정 보상 목록에서 특수 아이템을 숨기고, 자리가 나면 다시 넣음.
//   영지 원정 목록 = 캠페인+0x1220 (저장 함수 exe+0x57C4B0: +0x10/+0x18 원정 0x2F0 간격), 원정 +0 id 글자, +0x158 완료 보상,
//   보상 아이템 = 인벤토리 원정+0x160 (+8/+0x10 아이템 0x5A8 간격, +0x24 빈 칸 아닌 수) - 저장 함수 exe+0x459350 이 씀.
//   숨김 = 수량 0 + 개수 -1, 다시 보임 = 수량 1 + 개수 +1 (수량 0 칸이 없으면 새로 만들어 넣음).
static const char* kRelicQuests[] = { "plot_hb_king_test", "plot_hb_kingdom_3" };
static int g_rqLog;
static void RelicQuestFrame(void) {
    u8* c = *(u8**)(g_base + RVA_CAMPAIGN); if (!c) return;
    u8** qv = (u8**)(c + 0x1220 + 0x10);
    if (!Readable(qv, 16) || !qv[0] || qv[1] < qv[0] || (u64)(qv[1] - qv[0]) % 0x2F0 || (u64)(qv[1] - qv[0]) > 0x2F0 * 400) return;
    int used = 0; for (int i = 0; i < 20; i++) if (g_relic[i].used) used++;
    int full = used >= 20;
    u32 h = HashStr("hb_tk_relic_reward");
    for (u8* q = qv[0]; q < qv[1]; q += 0x2F0) {
        int mine = 0; for (int k = 0; k < 2; k++) if (s_eq64((const char*)q, kRelicQuests[k])) mine = 1;
        if (!mine) continue;
        u8* inv = q + 0x160; u8** ib = (u8**)(inv + 8);
        if (!Readable(ib, 16)) continue;
        u8* on = 0; u8* off = 0;
        int emptyVec = !ib[0] && !ib[1];
        if (!emptyVec && !(ib[0] && ib[1] >= ib[0] && (u64)(ib[1] - ib[0]) % 0x5A8 == 0 && (u64)(ib[1] - ib[0]) <= 0x5A8 * 64)) continue;   // 모르는 모양이면 손대지 않음
        if (!emptyVec)
            for (u8* it = ib[0]; it < ib[1]; it += 0x5A8) if (*(u32*)(it + 0x88) == h) { if (*(int*)it > 0) on = it; else off = it; }
        char m[160]; char* p;
        if (full && on) {
            *(int*)on = 0; if (*(int*)(inv + 0x24) > 0) (*(int*)(inv + 0x24))--;
            if (g_rqLog < 20) { g_rqLog++; p = addStr(m, "특수 아이템: 보관함 20개 꽉 참 -> 보상 목록에서 숨김 ("); p = addStr(p, (const char*)q); p = addStr(p, ")"); *p = 0; Log(m); }
        } else if (!full && !on) {
            if (off) { *(int*)off = 1; (*(int*)(inv + 0x24))++; }
            else {
                u8* cls = FindTrinketClass(h); if (!cls) continue;
                char type[64], id[64]; cpy64(type, "trinket"); cpy64(id, "hb_tk_relic_reward");
                u64 vec[3] = { 0, 0, 0 };
                memset(g_item, 0, sizeof(g_item)); memset(g_tmpl, 0, sizeof(g_tmpl));
                ((ItemNewFn)(g_base + RVA_ITEM_NEW))(g_item, type, id, 1, *(int*)(cls + 0x394), *(int*)(cls + 0x39C), 0, vec, g_tmpl);
                ((ObjFn)(g_base + RVA_VEC_DEL))(vec);
                ((InvAddFn)(g_base + RVA_INV_ADD))(inv, g_item, 1);
                ((ObjFn)(g_base + RVA_ITEM_DEL))(g_item);
            }
            if (g_rqLog < 20) { g_rqLog++; p = addStr(m, "특수 아이템: 보관함 자리 있음 -> 보상 목록에 넣음 ("); p = addStr(p, (const char*)q); p = addStr(p, off ? ", 숨긴 것 되살림)" : ", 새로 넣음)"); *p = 0; Log(m); }
        }
    }
}
// 5단계 준비(2026-12-16): 대장간 화면을 알아내려고 영지 상태가 바뀔 때마다 상태 번호·vtable·상태 객체 앞부분을 로그에 남김 (진단용, 나중에 줄임)
//   영지 컨트롤러 [exe+0x118E060]: +0x18 현재 상태 번호, +0x90 상태 표(17칸) - hazy_border 의 ReadState 와 같은 방식
static int g_tsIdx = -2; static u64 g_tsVt; static int g_tsLog;
static void TownStateDiag(void) {
    u8* ctrl = *(u8**)(g_base + 0x118E060);
    if (!ctrl || !Readable(ctrl, 0xA8)) return;
    int idx = *(int*)(ctrl + 0x18); u8** tbl = *(u8***)(ctrl + 0x90);
    if (idx < 0 || idx >= 17 || !tbl || !Readable(tbl, 17 * 8)) return;
    u8* st = tbl[idx]; if (!st || !Readable(st, 0x100)) return;
    u64 vt = *(u64*)st - (u64)g_base;
    if (idx == g_tsIdx && vt == g_tsVt) return;
    g_tsIdx = idx; g_tsVt = vt;
    if (g_tsLog >= 200) return; g_tsLog++;
    char m[900]; char* p = addStr(m, "[영지 상태] 번호 "); p = addNum(p, idx); p = addStr(p, " vt exe+"); p = addHex(p, vt); p = addStr(p, " :");
    for (int i = 8; i < 0x100; i += 4) { p = addStr(p, " "); p = addHex(p, *(u32*)(st + i)); }
    *p = 0; Log(m);
}
// 5단계 진단 2(2026-12-16 13:05): 건물 창을 열어도 영지 상태 번호는 그대로(16 Null) -> 전역 포인터 exe+0x118E000~0x118E400 이 가리키는 객체
//   앞 0x400 바이트를 0.5초마다 비교해 바뀐 4바이트를 로그 (칸마다 최대 10번, 전체 최대 800줄). 대장간을 여닫을 때만 바뀌는 칸을 찾으려는 것.
#define WG_N 128
static u32 g_wsnap[WG_N][256]; static u8* g_wobj[WG_N]; static u8 g_wcnt[WG_N][256]; static int g_wlog, g_wtick;
static int g_wready;
static void WatchGlobals(void) {
    // 13:07 1차: 저장 파일 읽는 동안 바뀌는 값으로 800줄이 다 차 버림 -> 영지 골드가 10초 넘게 읽힌 뒤부터 감시 시작(그때 처음 값을 다시 찍음)
    if (EstateGold() < 0) { g_wready = 0; return; }
    if (g_wready < 600) { g_wready++; if (g_wready == 600) { for (int i = 0; i < WG_N; i++) g_wobj[i] = 0; Log("[감시] 시작 (영지 안정됨)"); } return; }
    if (g_wlog >= 3000) return;
    if (++g_wtick < 30) return; g_wtick = 0;
    for (int i = 0; i < WG_N; i++) {
        u8* o = *(u8**)(g_base + 0x118E000 + i * 8);
        if (!o || !Readable(o, 0x400)) { g_wobj[i] = 0; continue; }
        if (o != g_wobj[i]) { g_wobj[i] = o; for (int k = 0; k < 256; k++) { g_wsnap[i][k] = ((u32*)o)[k]; g_wcnt[i][k] = 0; } continue; }
        for (int k = 0; k < 256; k++) {
            u32 v = ((u32*)o)[k];
            if (v == g_wsnap[i][k]) continue;
            if (g_wcnt[i][k] < 10 && g_wlog < 3000) {
                g_wcnt[i][k]++; g_wlog++;
                char m[160]; char* p = addStr(m, "[감시] exe+"); p = addHex(p, 0x118E000 + i * 8); p = addStr(p, " +"); p = addHex(p, k * 4);
                p = addStr(p, " : "); p = addHex(p, g_wsnap[i][k]); p = addStr(p, " -> "); p = addHex(p, v); *p = 0; Log(m);
            } else if (g_wcnt[i][k] < 255) g_wcnt[i][k]++;
            g_wsnap[i][k] = v;
        }
    }
}
// 2026-12-21 오래된 증서(hb_old_deed): 잊혀진 왕국 전용 가보. 원정이 끝나 영지 지갑에 들어오면 같은 수만큼 수정(shard)으로 바꿈.
//   지갑 = 캠페인+0xE50, 화폐 목록 +0x20/+0x28 (0x48 간격, +0 양, +0x44 종류 해시). 화폐 정의 campaign\estate\hazyborder.estate.json
static void OldDeedFrame(void) {
    if (g_ruCnt > 0 && g_frameNo - g_ruLast < 120) return;   // 원정 화면 중엔 안 함
    u8* c = *(u8**)(g_base + RVA_CAMPAIGN); if (!c || !Readable(c + 0xE50, 0x30)) return;
    u8* b = *(u8**)(c + 0xE70); u8* e = *(u8**)(c + 0xE78);
    if (!b || e <= b || (u64)(e - b) % 0x48 || (u64)(e - b) > 0x48 * 64 || !Readable(b, (SIZE_T)(e - b))) return;
    u32 hd = HashStr("hb_old_deed"), hs = HashStr("shard"); int* pd = 0; int* ps = 0;
    for (u8* q = b; q < e; q += 0x48) { u32 t = *(u32*)(q + 0x44); if (t == hd) pd = (int*)q; else if (t == hs) ps = (int*)q; }
    static int lg;
    if (!pd || !ps) { if (lg < 2) { lg++; Log(!pd ? "오래된 증서: 지갑에 증서 칸 없음 (estate 화폐 정의 확인)" : "오래된 증서: 지갑에 수정 칸 없음 (광기의 색 DLC 확인)"); } return; }
    if (lg < 2) { lg = 2; Log("오래된 증서: 지갑 증서·수정 칸 찾음 -> 자동 교환 준비"); }
    int n = *pd; if (n <= 0) return;
    *ps += n; *pd = 0;
    ((ObjFn)(g_base + 0x567990))(c + 0xE50);   // 영지 저장
    char m[120]; char* p = addStr(m, "오래된 증서 "); p = addNum(p, n); p = addStr(p, "장 -> 수정 "); p = addNum(p, n); p = addStr(p, "개로 교환 (지금 수정 "); p = addNum(p, *ps); p = addStr(p, ")"); *p = 0; Log(m);
}
static void RelicFrame(void) {
    if (g_relicCd > 0) { g_relicCd--; return; }
    g_relicCd = 300;   // 약 5초마다 보상 옮기기·원정 목록 확인(메모리만 봄)
    OldDeedFrame();   // 2026-12-21 오래된 증서 -> 수정 (특수 아이템 준비와 무관하게 먼저)
    if (!FindTrinketClass(HashStr("hb_tk_relic"))) return;
    // 15:20 사용자 요청(5번): 5초마다 파일 다시 읽기 없앰 - 처음 한 번만 읽고, 그 뒤엔 NPC 창·보상 옮기기가 메모리와 파일을 같이 고침
    static int loaded; if (!loaded) loaded = RelicLoad();
    if (!g_relicChecked) g_relicChecked = RelicCheckLayout();
    if (g_relicChecked != 1) return;
    RelicApply();   // 바뀐 게 없으면(sig 같음) 바로 돌아감
    RelicConvertFrame();
    if (!(g_ruCnt > 0 && g_frameNo - g_ruLast < 120) && EstateGold() >= 0) RelicQuestFrame();   // 영지에서만
}

static void GiveFrame(void) {
    if (g_giveCd > 0) { g_giveCd--; return; }
    g_giveCd = 600;   // 약 10초마다 확인 (이미 있으면 아무 일 없음)
    static int dlog;
    if (dlog == 0) { dlog++; Log("[지급 진단] 지급 확인 시작"); }
    if (EstateGold() < 0) { if (dlog < 6) { dlog++; Log("[지급 진단] 영지 골드 못 읽음 - 대기"); } return; }   // 저장 파일이 아직 안 읽힘
    u8* c = *(u8**)(g_base + RVA_CAMPAIGN); if (!c) return;
    void* inv = c + (*(u8*)(g_base + RVA_ALTINV) ? 0xEF0 : 0xE88);
    // 보유 수 함수(0x61D8B0, map, 원정포함, b): 두 번째 인자가 1이면 원정(던전) 관리 전역 [exe+0x118E2C8]+0x52C0 의 원정 가방도 셈
    // 영지에선 그 전역이 비어 있어 1로 부르면 튕김 -> 원정 객체가 있을 때만 1, 없으면 0 (영지 보관함+영웅 장착만 셈)
    char withRaid = 0;
    { u8* t = *(u8**)(g_base + RVA_TOWNOBJ);
      if (t && Readable(t, 0x5300) && Readable(*(u8**)(t + 0x52C0), 0x200)) withRaid = 1; }
    int added = 0, missing = 0, limited = 0;
    static __attribute__((aligned(16))) u64 cnt[2];
    cnt[0] = 0; cnt[1] = 0;
    ((OwnCountFn)(g_base + RVA_OWNCOUNT))(cnt, withRaid, 0);   // 영지+영웅 장착(+원정 가방) 보유 수
    for (int i = 0; i < (int)(sizeof(kGive) / sizeof(kGive[0])); i++) {
        if (!s_eq64(kGive[i], "hb_tk_relic")) continue;   // 2026-12-16 시험용: 특수 장신구(hb_tk_relic)만. 3단계(새 영지 지급) 만들면 이 지급은 끔
        u32 h = HashStr(kGive[i]);
        u8* cls = FindTrinketClass(h);
        if (!cls) { missing++; continue; }
        if (((AtLimitFn)(g_base + RVA_ATLIMIT))(h, cnt)) { limited++; continue; }
        char type[64], id[64]; cpy64(type, "trinket"); cpy64(id, kGive[i]);
        u64 vec[3] = { 0, 0, 0 };
        memset(g_item, 0, sizeof(g_item)); memset(g_tmpl, 0, sizeof(g_tmpl));
        ((ItemNewFn)(g_base + RVA_ITEM_NEW))(g_item, type, id, 1, *(int*)(cls + 0x394), *(int*)(cls + 0x39C), 0, vec, g_tmpl);
        ((ObjFn)(g_base + RVA_VEC_DEL))(vec);
        ((InvAddFn)(g_base + RVA_INV_ADD))(inv, g_item, 1);
        ((ObjFn)(g_base + RVA_ITEM_DEL))(g_item);
        added++;
    }
    int ownN = (int)cnt[1];
    ((MapFreeFn)(g_base + RVA_MAPFREE))(cnt, cnt);
    if (dlog < 20) { dlog++; char m[160]; char* p = addStr(m, "[지급 진단] 확인함: 넣음 "); p = addNum(p, added);
        p = addStr(p, " / 이미 보유(한도) "); p = addNum(p, limited); p = addStr(p, " / 라이브러리에 없음 "); p = addNum(p, missing);
        p = addStr(p, " / 보유목록 크기 "); p = addNum(p, ownN); p = addStr(p, withRaid ? " (원정 포함)" : " (영지)"); *p = 0; Log(m); }
    if ((added || missing) && g_giveLog < 20) {
        g_giveLog++;
        char m[160]; char* p = addStr(m, "영지 장신구 칸에 왕국 장신구 "); p = addNum(p, added); p = addStr(p, "개 넣음");
        if (missing) { p = addStr(p, " (라이브러리에 없는 것 "); p = addNum(p, missing); p = addStr(p, "개)"); }
        *p = 0; Log(m);
    }
}

// ---------- 죄수의 수갑: 영웅 줄 재정렬(exe+0x5B0630) 앞에서 착용자 자리 고정 ----------
// hb_ironwall 이 먼저 jmp 로 가로챘으면 그 대상만 바꿔 이어 부름. 영웅+0x1088 지금 열 비트, +0x108C 이동 예약
#define RVA_RERANK 0x5B0630u
typedef u8 (*RerankFn)(void* battle, void* vec, float a, float b, void* timeline, float c, u8 d, u8 e);
static RerankFn g_rrNext; static int g_rrHooked, g_slog;
static u32 Bsf32(u32 v) { u32 i = 0; while (v && !(v & 1)) { v >>= 1; i++; } return i; }
static int g_battleStart;
static u8 RerankHook(void* battle, void* vec, float a, float b, void* tl, float c, u8 d, u8 e) {
    void** me;
    // 전투 중에만, 전투 시작 후 약 5초(기습으로 인한 시작 전 자리 섞기)는 허용
    if (vec && Readable(vec, 16) && Monsters(&me) && g_frameNo - g_battleStart > 300) {
        void** beg = *(void***)vec; void** end = *(void***)((u8*)vec + 8);
        long long n = end - beg;
        if (beg && n > 0 && n <= 8 && Readable(beg, (SIZE_T)(n * 8)) && IsHero(beg[0])) {
            for (long long i = 0; i < n; i++) {
                void* w = beg[i]; if (!IsHero(w) || !(Bits(w) & B_SHACKLE)) continue;
                u32 wr = *(u32*)((u8*)w + 0x1088) & 0xF; if (!wr) continue;
                u32* wp = (u32*)((u8*)w + 0x108C);
                if (*wp && g_slog < 40) { g_slog++; Log("죄수의 수갑: 착용자 이동 막음"); }
                *wp = 0;
                u32 wi = Bsf32(wr);
                for (long long j = 0; j < n; j++) {
                    void* x = beg[j]; if (x == w || !IsHero(x)) continue;
                    u32* pp = (u32*)((u8*)x + 0x108C); if (!*pp) continue;
                    u32 cur = Bsf32(*(u32*)((u8*)x + 0x1088) & 0xF), dst = Bsf32(*pp);
                    u32 lo = cur < dst ? cur : dst, hi = cur < dst ? dst : cur;
                    if (wi >= lo && wi <= hi) { *pp = 0; if (g_slog < 40) { g_slog++; Log("죄수의 수갑: 착용자를 지나가는 아군 이동 막음"); } }
                }
            }
        }
    }
    return g_rrNext(battle, vec, a, b, tl, c, d, e);
}
static void TryHookRerank(void) {
    u8* fn = g_base + RVA_RERANK; DWORD old;
    if (fn[0] == 0xFF && fn[1] == 0x25 && *(u32*)(fn + 2) == 0) {
        g_rrNext = (RerankFn)(void*)*(u64*)(fn + 6);
        if (!VirtualProtect(fn, 15, 0x40, &old)) { g_rrHooked = -1; return; }
        *(u64*)(fn + 6) = (u64)(void*)&RerankHook;
        VirtualProtect(fn, 15, old, &old); FlushInstructionCache(GetCurrentProcess(), fn, 15);
        g_rrHooked = 1; Log("줄 재정렬 함수: 다른 플러그인(철벽) 뒤에 이어 붙임"); return;
    }
    for (int i = 0; i < 15; i++) if (fn[i] != kProlog[i]) { Log("줄 재정렬 함수 앞부분이 달라 수갑 기능 꺼짐"); g_rrHooked = -1; return; }
    if (g_frames < 300) return;
    u8* t = (u8*)VirtualAlloc(0, 64, 0x3000, 0x40); if (!t) { g_rrHooked = -1; return; }
    memcpy(t, fn, 15); t[15] = 0xFF; t[16] = 0x25; *(u32*)(t + 17) = 0; *(u64*)(t + 21) = (u64)(fn + 15);
    g_rrNext = (RerankFn)(void*)t;
    if (!VirtualProtect(fn, 15, 0x40, &old)) { g_rrHooked = -1; return; }
    fn[0] = 0xFF; fn[1] = 0x25; *(u32*)(fn + 2) = 0; *(u64*)(fn + 6) = (u64)(void*)&RerankHook; fn[14] = 0x90;
    VirtualProtect(fn, 15, old, &old); FlushInstructionCache(GetCurrentProcess(), fn, 15);
    g_rrHooked = 1; Log("줄 재정렬 함수: 직접 가로챔");
}

// ---------- 뒤틀린 고서: 기술 설명창의 근접/원거리 표시 (2026-12-15) ----------
// 원작은 기술 설명 글을 게임 시작 때 직업별로 만들어 두고(전역 표 exe+0x2C0C990 / 0x2C0C9A0, 직업 이름 -> +0x38 기술 표 -> 단계마다 0x610 바이트 글 3칸)
// 영웅 기술 설명창 함수 exe+0x682D40(창, 영웅 번호) 가 그 글을 가져다 씀. 고서 착용 영웅이면 그 함수가 도는 동안만
// 그 직업 기술 글의 "근접"(str_melee)·"원거리"(str_ranged) 문구를 서로 바꿨다가 끝나면 되돌림 -> 같은 직업 다른 영웅은 원래대로.
#define RVA_SKILLTIP   0x682D40u
#define RVA_TIPMAP_A   0x2C0C990u
#define RVA_TIPMAP_B   0x2C0C9A0u
#define RVA_TIPFLAG    0x2A6D4BBu
#define RVA_MAPFIND    0x7DEE10u
#define RVA_MAPFIND2   0x7DEC60u
#define RVA_LOC        0x440E60u
typedef u64 (*TipFn)(u64, u64, u64, u64, u64, u64, u64, u64);
typedef void** (*MapFindFn)(void* map, void* out, void* key);
typedef void** (*MapFind2Fn)(void* map, void* key);
typedef char** (*LocFn)(void* out, const char* key);
static TipFn g_tipNext; static int g_tipHooked, g_tiplog;
static char g_locMelee[96], g_locRanged[96];
static u8 g_tipBak[48][0x610]; static u8* g_tipAt[48]; static int g_tipN;
static int SLen(const char* s, int cap) { int n = 0; while (n < cap && s[n]) n++; return n; }
static int SwapWords(char* buf, int cap, const char* a, const char* b) {
    int la = SLen(a, 95), lb = SLen(b, 95); if (!la || !lb) return 0;
    char out[0x200]; int o = 0, i = 0, n = SLen(buf, cap), ch = 0;
    while (i < n) {
        const char* r = 0; int skip = 0;
        if (i + la <= n) { int k = 0; while (k < la && buf[i + k] == a[k]) k++; if (k == la) { r = b; skip = la; } }
        if (!r && i + lb <= n) { int k = 0; while (k < lb && buf[i + k] == b[k]) k++; if (k == lb) { r = a; skip = lb; } }
        if (r) { int lr = SLen(r, 95); if (o + lr >= (int)sizeof(out)) return 0; for (int k = 0; k < lr; k++) out[o++] = r[k]; i += skip; ch = 1; }
        else { if (o + 1 >= (int)sizeof(out)) return 0; out[o++] = buf[i++]; }
    }
    if (!ch || o >= cap) return 0;
    for (int k = 0; k < o; k++) buf[k] = out[k]; buf[o] = 0;
    return ch;
}
static void* TipHeroById(u32 id) {
    u8* c = *(u8**)(g_base + RVA_CAMPAIGN); if (!c) return 0;
    if (*(u8*)(g_base + RVA_TIPFLAG)) c += 0x728;
    if (!Readable(c + 0x20, 16)) return 0;
    u8** b = *(u8***)(c + 0x20); u8** e = *(u8***)(c + 0x28);
    if (!b || e < b || e - b > 4096 || !Readable(b, (SIZE_T)((u8*)e - (u8*)b))) return 0;
    for (u8** p = b; p < e; p++) if (*p && Readable(*p, 8) && *(u32*)*p == id) return *p + 8;
    return 0;
}
static void TipSwap(u8* hero) {
    g_tipN = 0;
    if (!g_locMelee[0]) {
        u8 tmp[64]; char** r = ((LocFn)(g_base + RVA_LOC))(tmp, "str_melee"); if (r && *r) cpy64(g_locMelee, *r);
        r = ((LocFn)(g_base + RVA_LOC))(tmp, "str_ranged"); if (r && *r) cpy64(g_locRanged, *r);
        if (!g_locMelee[0] || !g_locRanged[0]) return;
    }
    u8* cls = *(u8**)(hero + OFF_HERO_CLS); if (!cls || !Readable(cls, 0xBE0)) return;
    void* map = g_base + (*(u8*)(g_base + RVA_TIPFLAG) ? RVA_TIPMAP_B : RVA_TIPMAP_A);
    u8 tmp[64]; void** it = ((MapFindFn)(g_base + RVA_MAPFIND))(map, tmp, cls + 0xD4);
    if (!it || !*it || !Readable(*it, 0x48)) return;
    u8* inner = (u8*)*it + 0x38;
    u8* lb = *(u8**)(cls + 0xBD0); u8* le = *(u8**)(cls + 0xBD8);
    if (!lb || le < lb || (u64)(le - lb) > 0x18 * 64) return;
    for (u8* L = lb; L < le; L += 0x18) {
        u8* sb = *(u8**)L; u8* se = *(u8**)(L + 8);
        if (!sb || se < sb || (u64)(se - sb) > 0x510 * 16) continue;
        if (!Readable(sb, 0x420) || !sb[0x41C]) continue;
        for (u8* sk = sb; sk < se && g_tipN < 48; sk += 0x510) {
            void** a = ((MapFind2Fn)(g_base + RVA_MAPFIND2))(inner, sk + 0x4C);
            if (!a || !*a) continue;
            u8* ent = (u8*)*a + (u64)(*(u32*)(sk + 0x48)) * 0x610;
            if (!Readable(ent, 0x610)) continue;
            for (int k = 0; k < 0x610; k++) g_tipBak[g_tipN][k] = ent[k];
            g_tipAt[g_tipN++] = ent;
            for (int q = 0; q < 3; q++) SwapWords((char*)ent + q * 0x200, 0x200, g_locMelee, g_locRanged);
        }
    }
}
static void TipRestore(void) {
    for (int i = 0; i < g_tipN; i++) for (int k = 0; k < 0x610; k++) g_tipAt[i][k] = g_tipBak[i][k];
    g_tipN = 0;
}
// 영지에서는 장신구 표식 능력치(Bits)가 0 일 수 있어, 영웅 메모리(와 한 단계 아래 포인터)에서 장신구 id 글자를 직접 찾음
static int MemHas(const u8* p, SIZE_T n, const char* id, int L) {
    for (SIZE_T i = 0; i + L + 1 <= n; i++) { if (p[i] != (u8)id[0]) continue; int k = 1; while (k < L && p[i + k] == (u8)id[k]) k++; if (k == L && p[i + L] == 0) return 1; }
    return 0;
}
// 2026-12-23 17:55 HB_Tester 테스터 수술 장갑: 착용자 차례에 적이 쓰러지면(기술이든 추가 피해 100 이든) 모든 영웅 체력 +50, 스트레스 -100.
//   원작 kill_performer 추가효과는 기술로 처치할 때만 걸려서 장갑 추가 피해로 처치하면 안 됐음(사용자 17:48) -> 몬스터 피해 칸에서 직접.
//   효과 "HBT Glove Kill Heal"/"HBT Glove Kill Stress"(HB_Tester effects, 대상 target) 를 원정대 영웅마다 Apply. HB_Tester 를 끄면 효과가 없어 아무 일 없음.
static int HasTrinketStr(u8* hero, const char* id);
static void GloveKill(void* self, void* h) {
    static void* eH; static void* eS; static int tried, lg; static void* lastH; static int lastHas;
    if (!h || !IsHero(h) || IsSummon(h)) return;
    if (MonIsCorpse((u8*)self)) return;
    {   // 같은 적이 한 번 쓰러질 때 피해 함수가 여러 번 불려 4번씩 회복되던 것(17:57 로그) -> 같은 적은 2초 안에 한 번만
        static void* lastM; static int lastF;
        if (self == lastM && g_frameNo - lastF < 120) return;
        lastM = self; lastF = g_frameNo;
    }
    // 2026-12-24 13:20 사용자 '붕괴 상태 성전사가 장갑 끼고 처치했는데 회복 안 됨' + 로그에 아무 줄 없음 -> 이유를 남기고,
    //   효과 못 찾으면 다음 처치 때 다시 찾기, 장갑 착용 여부는 처치마다 다시 확인(영웅 주소 기준 기억 안 함)
    static int why;
    if (!eH || !eS) { eH = FE("HBT Glove Kill Heal"); eS = FE("HBT Glove Kill Stress"); }
    if (!eH && !eS) { if (why++ < 10) Log("테스터 수술 장갑: 효과 'HBT Glove Kill Heal/Stress' 를 못 찾음 (HB_Tester 모드 효과 안 읽힘?)"); return; }
    (void)tried; (void)lastH; (void)lastHas;
    if (!HasTrinketStr((u8*)h, "hbt_surgical_glove")) { if (why++ < 10) Log("테스터 수술 장갑: 처치한 차례 영웅에게서 장갑을 못 찾음"); return; }
    void** e; void** b = Heroes(&e); int n = 0;
    if (!b) return;
    for (void** p = b; p < e; p++) {
        void* x = *p; if (!x || !IsHero(x)) continue;
        // 15:05 죽음의 문턱(체력 0) 영웅도 회복 (사용자: 붕괴/빈사 성전사가 처치했는데 회복 안 됨, 로그 '영웅 0명') - 원정대 목록에 있으면 살아 있는 영웅
        if (eH) Apply(eH, h, x);
        if (eS) Apply(eS, h, x);
        n++;
    }
    if (lg < 30) { lg++; char m[120]; char* q = addStr(m, "테스터 수술 장갑: 적 처치 -> 영웅 "); q = addNum(q, n); q = addStr(q, "명 체력 +50, 스트레스 -100"); *q = 0; Log(m); }
}
static int g_hasHow;
static int HasTrinketStr(u8* hero, const char* id) {
    int L = SLen(id, 63); g_hasHow = 0;
    if (!Readable(hero, 0x1400)) return 0;
    // 2026-12-24 13:40 장착 장신구 칸을 먼저 정확히 봄: 영웅+0x1280 인벤토리, +0x8/+0x10 물건(0x5A8 간격), 물건 +0 개수 +4 종류 +0x48 id
    //   (13:31 로그: 붕괴 상태 성전사에게서 메모리 훑기로 '장갑을 못 찾음' -> 훑기만으로는 놓치는 경우가 있음)
    {
        u8* ib = *(u8**)(hero + 0x1288); u8* ie = *(u8**)(hero + 0x1290);
        if (ib && ie > ib && (u64)(ie - ib) % 0x5A8 == 0 && (u64)(ie - ib) <= 0x5A8 * 8 && Readable(ib, (SIZE_T)(ie - ib))) {
            for (u8* it = ib; it < ie; it += 0x5A8) {
                if (*(int*)it <= 0) continue;
                const char* t = (const char*)it + 0x48; int k = 0;
                while (k < L && t[k] == id[k]) k++;
                if (k == L && t[L] == 0) { g_hasHow = 3; return 1; }
            }
        }
    }
    if (MemHas(hero, 0x1400, id, L)) { g_hasHow = 1; return 1; }
    for (u32 o = 0; o + 8 <= 0x1400; o += 8) {
        u8* q = *(u8**)(hero + o);
        if (!q || ((u64)q & 7) || (u64)q < 0x10000 || q == hero || !Readable(q, 0x40)) continue;
        if (Readable(q, 0x600) && MemHas(q, 0x600, id, L)) { g_hasHow = 2; return 1; }
        for (int j = 0; j < 8; j++) {
            u8* r = *(u8**)(q + j * 8);
            if (!r || ((u64)r & 7) || (u64)r < 0x10000 || !Readable(r, 0x200)) continue;
            if (MemHas(r, 0x200, id, L)) { g_hasHow = 3; return 1; }
        }
    }
    return 0;
}
static u8* g_lkForce;
static u64 SkillTipHook(u64 a, u64 b, u64 c, u64 d, u64 e, u64 f, u64 g, u64 h) {
    // 2026-12-15 21:35: 여기서는 바꾸지 않고 '지금 설명창 영웅'만 알려줌 -> 실제 바꾸기는 0x7D71D0/0x7D72D0 가로채기에서
    u8* hero = (u8*)TipHeroById((u32)b);
    if (g_tiplog < 12) { g_tiplog++; char m[120]; char* p = addStr(m, "기술 설명창(0x682D40): 영웅번호 "); p = addNum(p, (long long)(u32)b); p = addStr(p, hero ? " 찾음" : " 못 찾음"); *p = 0; Log(m); }
    u8* old = g_lkForce; g_lkForce = hero;
    u64 r = g_tipNext(a, b, c, d, e, f, g, h);
    g_lkForce = old; return r;
}
static void TryHookTip(void) {
    u8* fn = g_base + RVA_SKILLTIP; DWORD old;
    for (int i = 0; i < 15; i++) if (fn[i] != kProlog[i]) { Log("기술 설명창 함수 앞부분이 달라 고서 표시 기능 꺼짐"); g_tipHooked = -1; return; }
    if (g_frames < 300) return;
    u8* t = (u8*)VirtualAlloc(0, 64, 0x3000, 0x40); if (!t) { g_tipHooked = -1; return; }
    memcpy(t, fn, 15); t[15] = 0xFF; t[16] = 0x25; *(u32*)(t + 17) = 0; *(u64*)(t + 21) = (u64)(fn + 15);
    g_tipNext = (TipFn)(void*)t;
    if (!VirtualProtect(fn, 15, 0x40, &old)) { g_tipHooked = -1; return; }
    fn[0] = 0xFF; fn[1] = 0x25; *(u32*)(fn + 2) = 0; *(u64*)(fn + 6) = (u64)(void*)&SkillTipHook; fn[14] = 0x90;
    VirtualProtect(fn, 15, old, &old); FlushInstructionCache(GetCurrentProcess(), fn, 15);
    g_tipHooked = 1; Log("기술 설명창 함수 가로챔 (뒤틀린 고서 표시)");
}

// ---------- 뒤틀린 고서: 영웅 정보창 기술 설명 (2026-12-15 21:10) ----------
// 0x682D40 은 영지 영웅 정보창에서 불리지 않았음(20:45 로그). 실제로 캐시 글을 꺼내 쓰는 곳 = exe+0x7D71D0 / 0x7D72D0
// (rcx 창, rdx 직업, r8 기술). 이 둘을 가로채 호출 동안만 그 기술 글의 근접/원거리를 바꿈.
// 어느 영웅 창인지는 인자에 없어서, 스택에서 '직업 포인터(+0x1320)가 같은 영웅 객체'를 찾아 그 영웅이 고서를 끼었는지 봄.
static const u8 kLkProlog[17] = { 0x40,0x53,0x55,0x56,0x57,0x41,0x56,0x48,0x83,0xEC,0x60,0x4C,0x8B,0xF1,0x49,0x8B,0xD9 };
static TipFn g_lk1Next, g_lk2Next; static int g_lkHooked, g_lklog, g_lkSwaps;
static int SwapOneEntry(u8* cls, u8* sk) {
    g_tipN = 0;
    if (!g_locMelee[0]) {
        u8 tmp[64]; char** r = ((LocFn)(g_base + RVA_LOC))(tmp, "str_melee"); if (r && *r) cpy64(g_locMelee, *r);
        r = ((LocFn)(g_base + RVA_LOC))(tmp, "str_ranged"); if (r && *r) cpy64(g_locRanged, *r);
        if (!g_locMelee[0] || !g_locRanged[0]) return 0;
    }
    if (!IsSkillPtr(sk)) return 0;
    void* map = g_base + (*(u8*)(g_base + RVA_TIPFLAG) ? RVA_TIPMAP_B : RVA_TIPMAP_A);
    u8 tmp[64]; void** it = ((MapFindFn)(g_base + RVA_MAPFIND))(map, tmp, cls + 0xD4);
    if (!it || !*it || !Readable(*it, 0x48)) return 0;
    void** a = ((MapFind2Fn)(g_base + RVA_MAPFIND2))((u8*)*it + 0x38, sk + 0x4C);
    if (!a || !*a) return 0;
    u8* ent = (u8*)*a + (u64)(*(u32*)(sk + 0x48)) * 0x610;
    if (!Readable(ent, 0x610)) return 0;
    for (int k = 0; k < 0x610; k++) g_tipBak[0][k] = ent[k];
    g_tipAt[0] = ent; g_tipN = 1;
    g_lkSwaps = 0;
    for (int q = 0; q < 3; q++) g_lkSwaps += SwapWords((char*)ent + q * 0x200, 0x200, g_locMelee, g_locRanged);
    return 1;
}
static u8* g_lkHero; static u8* g_lkCls; static int g_lkOath;
static __attribute__((noinline)) u8* StackHero(u8* cls) {
    if (g_lkForce && IsHero(g_lkForce) && *(u8**)(g_lkForce + OFF_HERO_CLS) == cls) return g_lkForce;
    volatile u64 here = 0; u64* sp = (u64*)&here;
    for (int i = 0; i < 0x400; i++) {
        u8* q = (u8*)sp[i];
        if (!q || ((u64)q & 7) || (u64)q < 0x100000 || (u64)q > 0x7FFFFFFFFFFFull) continue;
        if (q == g_lkHero && *(u8**)(q + OFF_HERO_CLS) == cls) return q;
        if (!Readable(q, 8) || *(u64*)q != (u64)(g_base + RVA_HERO_VT)) continue;   // 영웅 객체(가상함수표)만
        if (!Readable(q + OFF_HERO_CLS, 8)) continue;
        if (*(u8**)(q + OFF_HERO_CLS) == cls && Readable(q, 0x1400)) return q;
    }
    return 0;
}
// 영지 영웅 정보창: 설명 묶음(0x7D6910 의 rsi) +0x18 직업, +0x30 기술, +0x28 = 영웅이 가진 기술 칸(영웅 객체 안) -> 그 주소를 품은 명부 영웅
u64 g_lkRsi;
// UI::Panel::CharacterDisplay::ShowHeroInfo(this, Hero*, HeroClass*, bool) = exe+0x801A30 (RTTI 람다 이름으로 찾음) -> 지금 정보창 영웅 기억
static u8* g_infoHero; static TipFn g_shiNext; static int g_shiHooked, g_shiLog;
static u64 ShowHeroInfoHook(u64 a, u64 b, u64 c, u64 d, u64 e, u64 f, u64 g, u64 h) {
    if (b && Readable((void*)b, 0x1330)) g_infoHero = (u8*)b;
    if (g_shiLog < 6) { g_shiLog++; char m[100]; char* p = addStr(m, "영웅 정보창 열림: 영웅 "); p = addStr(p, g_infoHero == (u8*)b && b ? "기억" : "없음"); *p = 0; Log(m); }
    return g_shiNext(a, b, c, d, e, f, g, h);
}
static void TryHookShowHeroInfo(void) {
    static const u8 pro[16] = { 0x48,0x89,0x5C,0x24,0x18, 0x55,0x56,0x57, 0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57 };
    u8* fn = g_base + 0x801A30u; DWORD old;
    for (int i = 0; i < 16; i++) if (fn[i] != pro[i]) { g_shiHooked = -1; Log("영웅 정보창 함수 앞부분이 달라 못 가로챔"); return; }
    u8* t = (u8*)VirtualAlloc(0, 64, 0x3000, 0x40); if (!t) { g_shiHooked = -1; return; }
    memcpy(t, fn, 16); t[16] = 0xFF; t[17] = 0x25; *(u32*)(t + 18) = 0; *(u64*)(t + 22) = (u64)(fn + 16);
    if (!VirtualProtect(fn, 16, 0x40, &old)) { g_shiHooked = -1; return; }
    fn[0] = 0xFF; fn[1] = 0x25; *(u32*)(fn + 2) = 0; *(u64*)(fn + 6) = (u64)(void*)&ShowHeroInfoHook; fn[14] = 0x90; fn[15] = 0x90;
    VirtualProtect(fn, 16, old, &old); FlushInstructionCache(GetCurrentProcess(), fn, 16);
    g_shiNext = (TipFn)(void*)t; g_shiHooked = 1; Log("영웅 정보창 함수 가로챔 (뒤틀린 고서 표시용)");
}
static int g_dlog;
static u8* DescHero(u8* cls, u8* sk) {
    u8* d = (u8*)g_lkRsi;
    if (!d || ((u64)d & 7) || !Readable(d, 0x78)) return 0;
    if (*(u8**)(d + 0x18) != cls || *(u8**)(d + 0x30) != sk) return 0;
    u8* in = *(u8**)(d + 0x28); if (!in) return 0;
    u8* c = *(u8**)(g_base + RVA_CAMPAIGN); if (!c) return 0;
    if (*(u8*)(g_base + RVA_TIPFLAG)) c += 0x728;
    if (!Readable(c + 0x20, 16)) return 0;
    u8** b = *(u8***)(c + 0x20); u8** e = *(u8***)(c + 0x28);
    if (!b || e <= b || e - b > 4096 || !Readable(b, (SIZE_T)((u8*)e - (u8*)b))) return 0;
    for (u8** q = b; q < e; q++) {
        u8* hh = *q ? *q + 8 : 0; if (!hh) continue;
        if (in >= hh && in < hh + 0x2000) {
            if (g_dlog < 10) { g_dlog++; char m[120]; char* p = addStr(m, "  설명 묶음에서 영웅 찾음: 기술칸 = 영웅+"); p = addNum(p, (long long)(in - hh)); *p = 0; Log(m); }
            return hh;
        }
    }
    if (g_dlog < 10) { g_dlog++; Log("  설명 묶음은 맞는데 +0x28 이 명부 영웅 안이 아님"); }
    return 0;
}
static int LkPre(u64 rdx, u64 r8) {
    u8* cls = (u8*)rdx; u8* sk = (u8*)r8;
    if (!cls || !Readable(cls, 0xBE0)) return 0;
    // 2026-12-15 22:10: 던전에서 매 프레임 불려 느려짐 -> 직업별 결과를 10프레임 동안 기억(스택 훑기/메모리 찾기는 비쌈)
    static struct { u8* cls; u8* info; u8* h; int oath; int fr; } cc[8]; static int ccN;
    u8* h = 0; int oath = 0, hit = -1;
    for (int i = 0; i < ccN; i++) if (cc[i].cls == cls) { hit = i; break; }
    if (hit >= 0 && cc[hit].info == g_infoHero && (u32)(g_frameNo - cc[hit].fr) < 10u) { h = cc[hit].h; oath = cc[hit].oath; }
    else {
        void** me; int battle = Monsters(&me) != 0;
        int infoOk = g_infoHero && Readable(g_infoHero + OFF_HERO_CLS, 8) && *(u8**)(g_infoHero + OFF_HERO_CLS) == cls;
        h = DescHero(cls, sk);
        if (!h && infoOk && !battle) h = g_infoHero;   // 전투 밖(영지 정보창): 정보창 영웅 먼저
        if (!h) h = StackHero(cls);
        if (!h && infoOk) h = g_infoHero;
        if (h) oath = (Bits(h) & B_OATH) ? 9 : HasTrinketStr(h, "hb_tk_turned_oath");
        if (hit < 0) hit = ccN < 8 ? ccN++ : (int)(g_frameNo & 7);
        cc[hit].cls = cls; cc[hit].info = g_infoHero; cc[hit].h = h; cc[hit].oath = oath; cc[hit].fr = g_frameNo;
    }
    static u8* lastH; static u8* lastC; static int lastO = -1;
    int show = (h != lastH || cls != lastC || oath != lastO) && g_lklog < 80;
    if (show) { g_lklog++; lastH = h; lastC = cls; lastO = oath; char m[200]; char* p = addStr(m, "기술 설명 글: 직업 "); p = addStr(p, (char*)cls + 0x48);
        p = addStr(p, h ? ", 영웅 찾음" : ", 영웅 못 찾음"); p = addStr(p, ", 고서 "); p = addNum(p, oath); *p = 0; Log(m); }
    if (!oath) return 0;
    int r = SwapOneEntry(cls, sk);
    if (show) { char m[200]; char* p = addStr(m, "  -> 글 바꿈 "); p = addNum(p, g_lkSwaps); p = addStr(p, "곳, 근접='"); p = addStr(p, g_locMelee); p = addStr(p, "' 원거리='"); p = addStr(p, g_locRanged); p = addStr(p, "'"); *p = 0; Log(m); }
    return r;
}
static u64 Lk1Hook(u64 a, u64 b, u64 c, u64 d, u64 e, u64 f, u64 g, u64 h) {
    int sw = LkPre(b, c); u64 r = g_lk1Next(a, b, c, d, e, f, g, h); if (sw) TipRestore(); return r;
}
static TipFn g_lk3Next; void* g_lk3C;
static u64 Lk3Hook(u64 a, u64 b, u64 c, u64 d, u64 e, u64 f, u64 g, u64 h) {   // exe+0x7D73D0: 기술 글 +0x400 (근접/원거리 줄이 여기)
    int sw = LkPre(b, c); u64 r = g_lk3Next(a, b, c, d, e, f, g, h); if (sw) TipRestore(); return r;
}
static u64 Lk2Hook(u64 a, u64 b, u64 c, u64 d, u64 e, u64 f, u64 g, u64 h) {
    int sw = LkPre(b, c); u64 r = g_lk2Next(a, b, c, d, e, f, g, h); if (sw) TipRestore(); return r;
}
void* g_lk1C; void* g_lk2C;
__asm__(".globl hb_lk1_stub\nhb_lk1_stub:\n  movq %rsi, g_lkRsi(%rip)\n  jmp *g_lk1C(%rip)\n"
        ".globl hb_lk2_stub\nhb_lk2_stub:\n  movq %rsi, g_lkRsi(%rip)\n  jmp *g_lk2C(%rip)\n"
        ".globl hb_lk3_stub\nhb_lk3_stub:\n  movq %rsi, g_lkRsi(%rip)\n  jmp *g_lk3C(%rip)\n");
extern void hb_lk1_stub(void); extern void hb_lk2_stub(void); extern void hb_lk3_stub(void);
static const u8 kLk3Prolog[17] = { 0x44,0x89,0x4C,0x24,0x20, 0x55,0x53,0x56,0x57, 0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57 };
static TipFn HookLk(u32 rva, void* hook) {
    u8* fn = g_base + rva; DWORD old;
    const u8* pro = rva == 0x7D73D0u ? kLk3Prolog : kLkProlog;
    for (int i = 0; i < 17; i++) if (fn[i] != pro[i]) return 0;
    u8* t = (u8*)VirtualAlloc(0, 64, 0x3000, 0x40); if (!t) return 0;
    memcpy(t, fn, 17); t[17] = 0xFF; t[18] = 0x25; *(u32*)(t + 19) = 0; *(u64*)(t + 23) = (u64)(fn + 17);
    if (!VirtualProtect(fn, 17, 0x40, &old)) return 0;
    fn[0] = 0xFF; fn[1] = 0x25; *(u32*)(fn + 2) = 0; *(u64*)(fn + 6) = (u64)hook; fn[14] = 0x90; fn[15] = 0x90; fn[16] = 0x90;
    VirtualProtect(fn, 17, old, &old); FlushInstructionCache(GetCurrentProcess(), fn, 17);
    return (TipFn)(void*)t;
}
static void TryHookLk(void) {
    if (g_frames < 300) return;
    g_lk1C = (void*)&Lk1Hook; g_lk2C = (void*)&Lk2Hook;
    g_lk1Next = HookLk(0x7D71D0u, (void*)&hb_lk1_stub);
    g_lk2Next = HookLk(0x7D72D0u, (void*)&hb_lk2_stub);
    g_lk3C = (void*)&Lk3Hook; g_lk3Next = HookLk(0x7D73D0u, (void*)&hb_lk3_stub);
    if (!g_lk3Next) Log("기술 설명 글 3번째 함수(0x7D73D0) 못 가로챔");
    g_lkHooked = 1;
    if (g_tipHooked == 0) TryHookTip();   // 설명창 영웅 알려주기용 (바꾸기 없음)
    if (g_shiHooked == 0) TryHookShowHeroInfo();
    Log(g_lk1Next && g_lk2Next ? "기술 설명 글 함수 2개 가로챔 (뒤틀린 고서 영웅 정보창)" : "기술 설명 글 함수 앞부분이 달라 일부 못 가로챔");
}

// ---------- 피의 대가: 몬스터 상태 줄에 상처 아이콘 (2026-12-15 21:40) ----------
// 상태 줄 기벽 아이콘 분기 exe+0x6FC6C9 (rsi = 액터, r15 = 영웅이면 영웅/몬스터면 0, r14+0x1B0 아이콘 목록 0x18 간격, r13 번호).
// hb_montray 가 이 자리를 FF25 jmp 로 가로챔 -> 그 뒤에 이어 붙임. 몬스터(r15=0)이고 항목이 hb_wound(0x1DA65716)면
// 상처 표식 능력치(액터+0xC90, ST_WOUND) > 0 일 때 보임(0x6FC11A), 아니면 안 보임(0x6FC11D). 영웅 상처 아이콘은 hb_fogtray 가 처리.
u64 g_mwNext, g_mwShow, g_mwSkip;
__asm__(
    ".globl hb_mwound_stub\n"
    "hb_mwound_stub:\n"
    "  testq %r15, %r15\n"
    "  jne 1f\n"
    "  testq %rsi, %rsi\n"
    "  je 1f\n"
    "  movq 0x1B0(%r14), %rax\n"
    "  movq 0x1B8(%r14), %rdx\n"
    "  leaq (%r13,%r13,2), %rcx\n"
    "  leaq (%rax,%rcx,8), %rcx\n"
    "  cmpq %rdx, %rcx\n"
    "  jae 1f\n"
    "  cmpl $0x1DA65716, (%rcx)\n"
    "  jne 1f\n"
    "  movl 0xC90(%rsi), %eax\n"
    "  testl %eax, %eax\n"
    "  jle 2f\n"
    "  jmp *g_mwShow(%rip)\n"
    "2:\n"
    "  jmp *g_mwSkip(%rip)\n"
    "1:\n"
    "  jmp *g_mwNext(%rip)\n");
extern void hb_mwound_stub(void);
static int g_mwHooked;
static void TryHookMonWound(void) {
    u8* fn = g_base + 0x6FC6C9u; DWORD old;
    if (fn[0] == 0xFF && fn[1] == 0x25 && *(u32*)(fn + 2) == 0) {
        g_mwShow = (u64)(g_base + 0x6FC11Au); g_mwSkip = (u64)(g_base + 0x6FC11Du);
        g_mwNext = *(u64*)(fn + 6);
        if (!VirtualProtect(fn, 14, 0x40, &old)) { g_mwHooked = -1; return; }
        *(u64*)(fn + 6) = (u64)(void*)&hb_mwound_stub;
        VirtualProtect(fn, 14, old, &old); FlushInstructionCache(GetCurrentProcess(), fn, 14);
        g_mwHooked = 1; Log("몬스터 상태 줄: hb_montray 뒤에 이어 붙임 (피의 대가 상처 아이콘)"); return;
    }
    if (g_frames < 1200) return;   // hb_montray 가 먼저 걸 시간
    g_mwHooked = -1; Log("몬스터 상태 줄 자리에 hb_montray 가로채기가 없어 상처 아이콘 꺼짐");
}

// ---------- 피의 대가: 몬스터 상처 아이콘 마우스 설명 (2026-12-15 23:10) ----------
// 상태 줄 아이콘 설명창 함수(exe+0x6FCD60) 안 기벽 분기 exe+0x6FE7D0 (r14 = 영웅/몬스터면 0, rdi = 액터, rsi+0x1B0 아이콘 목록, [rbp+0x1170] 번호).
// hb_montray 가 FF25 로 가로챔 -> 그 앞에 끼움. 몬스터 + hb_wound 면 제목 줄(rbp+0x68 목록), 설명 줄(rbp+0x80 목록)에
// exe+0x23C930(목록, 글) 로 '상처' / '상처 N중첩: ...'(buff_stat_tooltip_torch_increase_percent 의 %d) 넣고 r13b=1, r12b=0 으로 exe+0x6FD26F.
#define RVA_TIPLINE 0x23C930u
typedef void (*TipLineFn)(void*, const char*);
u64 g_mtNext, g_mtDone;
static int g_mtHooked, g_mtLog;
void hb_wound_tip(u8* actor, u8* rbp) {
    float f = *(float*)(actor + OFF_STAT(ST_WOUND)); int n = (int)(f * 100.0f + 0.5f); if (n < 0) n = 0;
    u8 tmp[64]; char** t = ((LocFn)(g_base + RVA_LOC))(tmp, "str_quirk_name_hb_wound");
    ((TipLineFn)(g_base + RVA_TIPLINE))(rbp + 0x68, (t && *t) ? *t : "Wound");
    char** d = ((LocFn)(g_base + RVA_LOC))(tmp, "buff_stat_tooltip_torch_increase_percent");
    char out[400]; char* o = out; const char* src = (d && *d) ? *d : "%d";
    while (*src && o < out + 360) { if (src[0] == '%' && src[1] == 'd') { o = addNum(o, n); src += 2; } else *o++ = *src++; }
    *o = 0;
    ((TipLineFn)(g_base + RVA_TIPLINE))(rbp + 0x80, out);
    if (g_mtLog < 5) { g_mtLog++; char m[80]; char* p = addStr(m, "몬스터 상처 설명창: "); p = addNum(p, n); p = addStr(p, "중첩"); *p = 0; Log(m); }
}
__asm__(
    ".globl hb_mwtip_stub\n"
    "hb_mwtip_stub:\n"
    "  testq %r14, %r14\n"
    "  jne 1f\n"
    "  testq %rdi, %rdi\n"
    "  je 1f\n"
    "  movq 0x1B0(%rsi), %rdx\n"
    "  movq 0x1B8(%rsi), %rax\n"
    "  movl 0x1170(%rbp), %ecx\n"
    "  leaq (%rcx,%rcx,2), %rcx\n"
    "  leaq (%rdx,%rcx,8), %rcx\n"
    "  cmpq %rax, %rcx\n"
    "  jae 1f\n"
    "  cmpl $0x1DA65716, (%rcx)\n"
    "  jne 1f\n"
    "  subq $0x20, %rsp\n"
    "  movq %rdi, %rcx\n"
    "  movq %rbp, %rdx\n"
    "  call hb_wound_tip\n"
    "  addq $0x20, %rsp\n"
    "  movb $1, %r13b\n"
    "  xorb %r12b, %r12b\n"
    "  jmp *g_mtDone(%rip)\n"
    "1:\n"
    "  jmp *g_mtNext(%rip)\n");
extern void hb_mwtip_stub(void);
static void TryHookMonWoundTip(void) {
    u8* fn = g_base + 0x6FE7D0u; DWORD old;
    if (fn[0] == 0xFF && fn[1] == 0x25 && *(u32*)(fn + 2) == 0) {
        g_mtDone = (u64)(g_base + 0x6FD26Fu); g_mtNext = *(u64*)(fn + 6);
        if (!VirtualProtect(fn, 14, 0x40, &old)) { g_mtHooked = -1; return; }
        *(u64*)(fn + 6) = (u64)(void*)&hb_mwtip_stub;
        VirtualProtect(fn, 14, old, &old); FlushInstructionCache(GetCurrentProcess(), fn, 14);
        g_mtHooked = 1; Log("몬스터 아이콘 설명창: hb_montray 앞에 끼움 (상처 중첩 표시)"); return;
    }
    if (g_frames < 1200) return;
    g_mtHooked = -1; Log("몬스터 아이콘 설명창 자리에 hb_montray 가로채기가 없어 상처 설명 꺼짐");
}


// (2026-12-25 깃헙 공개 때 보급 되팔기·가방 클릭 진단 기록 기능 삭제 - 사용자 지시. 원인은 다른 모드 Lectern Of Time 이었음)
// ---------- 낡은 자루: 던전에서 버리면(Shift+클릭) 고급 장신구 3개 전리품 창 (2026-12-15 23:20) ----------
// 원정 가방 버리기 = exe+0x737070 (rcx = {가방**, 칸 번호 u32 @+8, ...}, 마우스) / 패드 확인 람다 exe+0x737C20 (가상함수표 칸 exe+0xECABF8,
// rdx = 가방**, r8 = &칸 번호). 가방 +8 = 물건 목록(0x5A8 간격): +0 개수, +4 종류("trinket"), +0x48 id.
// 버린 게 hb_tk_shackles(낡은 자루)면 다음 프레임에 'HBTK Sack Loot 1~3'(.gain_loot HBTK_SACK_1~3, 고급=uncommon 장신구 1개씩)을 파티 영웅에게 적용.
typedef u64 (*DiscFn)(u64, u64, u64, u64, u64, u64, u64, u64);
static DiscFn g_disc1Next; static u64 g_disc2Orig; static int g_discHooked, g_sackPending, g_sackLog;
static int IsSackAt(u8* inv, u32 idx) {
    if (!inv || !Readable(inv, 0x18)) return 0;
    u8* b = *(u8**)(inv + 8); u8* e = *(u8**)(inv + 0x10);
    if (!b || e <= b || (u64)(e - b) > 0x5A8 * 64) return 0;
    if ((u64)idx >= (u64)(e - b) / 0x5A8) return 0;
    u8* it = b + (u64)idx * 0x5A8;
    return s_eq64((char*)it + 4, "trinket") && s_eq64((char*)it + 0x48, "hb_tk_shackles");
}
static u64 Disc1Hook(u64 a, u64 b, u64 c, u64 d, u64 e, u64 f, u64 g, u64 h) {
    int sack = 0;
    if (a && Readable((void*)a, 0x10)) sack = IsSackAt(*(u8**)a, *(u32*)(a + 8));
    u64 r = g_disc1Next(a, b, c, d, e, f, g, h);
    if (sack) { g_sackPending = 1; if (g_sackLog < 10) { g_sackLog++; Log("낡은 자루 버림 (마우스) -> 고급 장신구 3개 준비"); } }
    return r;
}
static u64 Disc2Hook(u64 a, u64 b, u64 c, u64 d, u64 e, u64 f, u64 g, u64 h) {
    int sack = 0;
    if (b && c && Readable((void*)b, 8) && Readable((void*)c, 4)) sack = IsSackAt(*(u8**)b, *(u32*)c);
    u64 r = ((DiscFn)g_disc2Orig)(a, b, c, d, e, f, g, h);
    if (sack) { g_sackPending = 1; if (g_sackLog < 10) { g_sackLog++; Log("낡은 자루 버림 (패드) -> 고급 장신구 3개 준비"); } }
    return r;
}
static void TryHookDiscard(void) {
    static const u8 pro[16] = { 0x40,0x53,0x48,0x83,0xEC,0x60,0x48,0x8B,0xD1,0x48,0x8B,0x19,0x48,0x8B,0x4B,0x08 };
    u8* fn = g_base + 0x737070u; DWORD old;
    g_discHooked = 1;
    int ok = 1; for (int i = 0; i < 16; i++) if (fn[i] != pro[i]) ok = 0;
    if (ok) {
        u8* t = (u8*)VirtualAlloc(0, 64, 0x3000, 0x40);
        if (t && VirtualProtect(fn, 16, 0x40, &old)) {
            memcpy(t, fn, 16); t[16] = 0xFF; t[17] = 0x25; *(u32*)(t + 18) = 0; *(u64*)(t + 22) = (u64)(fn + 16);
            g_disc1Next = (DiscFn)(void*)t;
            fn[0] = 0xFF; fn[1] = 0x25; *(u32*)(fn + 2) = 0; *(u64*)(fn + 6) = (u64)(void*)&Disc1Hook; fn[14] = 0x90; fn[15] = 0x90;
            VirtualProtect(fn, 16, old, &old); FlushInstructionCache(GetCurrentProcess(), fn, 16);
        } else ok = 0;
    }
    u64* slot = (u64*)(g_base + 0xECABF8u);
    int ok2 = 0;
    if (*slot == (u64)(g_base + 0x737C20u) && VirtualProtect(slot, 8, 0x04, &old)) {
        g_disc2Orig = *slot; *slot = (u64)(void*)&Disc2Hook; VirtualProtect(slot, 8, old, &old); ok2 = 1;
    }
    char m[120]; char* p = addStr(m, "버리기 함수 가로챔: 마우스 "); p = addStr(p, ok ? "O" : "X"); p = addStr(p, ", 패드 "); p = addStr(p, ok2 ? "O" : "X"); *p = 0; Log(m);
}
// 23:40 고침: .gain_loot 효과는 전투 밖에선 무시됨(4C82BA: 원정 상태 +0x4B20==0). 전리품 줄에 직접 넣고 전리품 창을 연다.
//  - 전리품 줄 = 원정 객체(exe+0x118E2C8) +0x5140, 넣기 exe+0x444F90(줄, &종류{"battle"} = exe+0x109D600, char[32] 표 이름)
//  - 원정 화면 객체 = 화면 갱신 가상함수(exe+0x75BA90, 표 칸 exe+0xED3468) 의 rcx. 그 +0x2F10 = 전리품 창 상태(0 쉼, 4 = 줄 확인 후 열기, 1 열림)
typedef void (*LootQFn)(void*, void*, void*);
typedef u64 (*RaidUpdFn)(u64, u64, u64, u64);
static RaidUpdFn g_ruOrig; static int g_ruHooked;   // g_raidUI 는 위 옛길 지급 부분에 선언
static int g_ruDummy;   // (g_ruLast/g_ruCnt 는 위 옛길 지급 부분에 선언) 원정 화면이 실제로 그려진 마지막 프레임 / 연속 횟수 (옛길 지급을 로딩 끝난 뒤로 미루는 데 씀)
static u64 RaidUpdHook(u64 a, u64 b, u64 c, u64 d) { g_raidUI = (u8*)a; if (g_frameNo - g_ruLast > 30) g_ruCnt = 0; g_ruLast = g_frameNo; g_ruCnt++; return g_ruOrig(a, b, c, d); }
static void TryHookRaidUpd(void) {
    u64* slot = (u64*)(g_base + 0xED3468u); DWORD old; g_ruHooked = -1;
    if (*slot != (u64)(g_base + 0x75BA90u)) { Log("원정 화면 갱신 칸이 달라 낡은 자루 전리품 창 꺼짐"); return; }
    if (!VirtualProtect(slot, 8, 0x04, &old)) return;
    g_ruOrig = (RaidUpdFn)(void*)*slot; *slot = (u64)(void*)&RaidUpdHook; VirtualProtect(slot, 8, old, &old); g_ruHooked = 1;
    Log("원정 화면 갱신 가로챔 (낡은 자루 전리품 창)");
}
static void SackFrame(void) {
    if (!g_sackPending) return;
    { void** me; if (Monsters(&me)) return; }                   // 전투 중이면 끝나고 (InBattle 은 새 전투 판정이 있어 여기선 안 씀)
    u8* raid = *(u8**)(g_base + RVA_TOWNOBJ);
    if (!raid || !Readable(raid, 0x5300) || !g_raidUI || !Readable(g_raidUI + 0x2F10, 4)) { if (++g_sackPending > 600) { g_sackPending = 0; Log("낡은 자루: 원정 화면을 못 찾아 취소"); } return; }
    if (*(u32*)(g_raidUI + 0x2F10) != 0) return;                // 다른 전리품 창이 열려 있으면 기다림
    g_sackPending = 0;
    for (int k = 1; k <= 3; k++) {
        static __attribute__((aligned(16))) char code[32];
        for (int i = 0; i < 32; i++) code[i] = 0;
        char* p = addStr(code, "HBTK_SACK_"); p = addNum(p, k); *p = 0;
        ((LootQFn)(g_base + 0x444F90u))(raid + 0x5140, g_base + 0x109D600u, code);
    }
    // 23:45 고침: 상태 4 로 바꾸면 줄은 굴리지만 창 열기(exe+0x7AEB80) 없이 상태 1 이 돼 안 보임.
    // 줄을 직접 굴리고(exe+0x445180) 상태는 0 그대로 -> 다음 갱신에서 [줄+0x124]>0 이면 원래 경로(0x7159E3)로 창을 열고 소리도 냄.
    ((void (*)(void*))(g_base + 0x445180u))(raid + 0x5140);
    if (g_sackLog < 20) { g_sackLog++; char m[120]; char* p = addStr(m, "낡은 자루: 전리품 줄 넣고 굴림, 전리품 수 "); p = addNum(p, *(u32*)(raid + 0x5140 + 0x124)); *p = 0; Log(m); }
}

// ---------- 성문잔해: 영웅 상태 줄에 철벽 아이콘 (2026-12-15) ----------
// 상태 줄 기벽 아이콘 반복 exe+0x6FC716 (r15 = 영웅, r8 -> 아이콘 목록 항목 기벽 해시). hb_fogtray 가 이 자리를 jmp 로 가로챔 -> 그 뒤에 이어 붙임.
// 항목이 hb_ironwall(overlays\tray_quirk.hb_ironwall.png, hb_montray 기벽)이고 영웅 철벽 표식(능력치 47, 영웅+0xC2C) > 0 이면 exe+0x6FC11A(보임)로.
#define RVA_TRAYQ      0x6FC716u
#define RVA_TRAYQ_SHOW 0x6FC11Au
u64 g_trayNext, g_trayShow;
__asm__(
    ".globl hb_tray_stub\n"
    "hb_tray_stub:\n"
    "  cmpl $0x9ED267FD, (%r8)\n"
    "  jne 1f\n"
    "  movl 0xC2C(%r15), %eax\n"
    "  testl %eax, %eax\n"
    "  jle 1f\n"
    "  jmp *g_trayShow(%rip)\n"
    "1:\n"
    "  jmp *g_trayNext(%rip)\n");
extern void hb_tray_stub(void);
static int g_trayHooked;
static void TryHookTray(void) {
    u8* fn = g_base + RVA_TRAYQ; DWORD old;
    g_trayShow = (u64)(g_base + RVA_TRAYQ_SHOW);
    if (fn[0] == 0xFF && fn[1] == 0x25 && *(u32*)(fn + 2) == 0) {
        g_trayNext = *(u64*)(fn + 6);
        if (!VirtualProtect(fn, 14, 0x40, &old)) { g_trayHooked = -1; return; }
        *(u64*)(fn + 6) = (u64)(void*)&hb_tray_stub;
        VirtualProtect(fn, 14, old, &old); FlushInstructionCache(GetCurrentProcess(), fn, 14);
        g_trayHooked = 1; Log("상태 줄 기벽 아이콘: 다른 플러그인(안개 표시) 뒤에 이어 붙임 (성문잔해 철벽 아이콘)"); return;
    }
    static const u8 orig[14] = { 0x49,0x8B,0x8F,0x80,0x13,0x00,0x00, 0x49,0x8B,0x97,0x88,0x13,0x00,0x00 };
    for (int i = 0; i < 14; i++) if (fn[i] != orig[i]) { Log("상태 줄 기벽 아이콘 자리가 달라 철벽 아이콘 꺼짐"); g_trayHooked = -1; return; }
    if (g_frames < 900) return;   // 안개 표시 플러그인이 먼저 걸 시간
    u8* t = (u8*)VirtualAlloc(0, 64, 0x3000, 0x40); if (!t) { g_trayHooked = -1; return; }
    memcpy(t, fn, 14); t[14] = 0xFF; t[15] = 0x25; *(u32*)(t + 16) = 0; *(u64*)(t + 20) = (u64)(fn + 14);
    g_trayNext = (u64)t;
    if (!VirtualProtect(fn, 14, 0x40, &old)) { g_trayHooked = -1; return; }
    fn[0] = 0xFF; fn[1] = 0x25; *(u32*)(fn + 2) = 0; *(u64*)(fn + 6) = (u64)(void*)&hb_tray_stub;
    VirtualProtect(fn, 14, old, &old); FlushInstructionCache(GetCurrentProcess(), fn, 14);
    g_trayHooked = 1; Log("상태 줄 기벽 아이콘: 직접 가로챔 (성문잔해 철벽 아이콘)");
}

// ---------- 잊혀진 왕국: 기습당한 전투는 화면 색을 어둡게 (2026-12-23) ----------
// 색보정 고르는 함수 exe+0x7782A0(렌더, 출력A, 출력B, 섞는비율*) 를 가로채 원래 함수 실행 후,
// 횃불 설정이 hb_unknown_fog(왕국)이고 전투 중(원정+0x4B20 != 0)이며 원정대가 기습당함(전투 원정+0x4898 의 +0x12C == 1)이면
// 출력B 를 횃불 0단계 색보정(렌더+0x3FB0 = dungeons\hb_kingdom\colour_grade_0.png, 왕국에선 횃불이 안 줄어 평소엔 안 쓰임)으로 바꾸고 비율을 서서히 1로.
// 야영 기습(렌더+0x4108 > 0) 중엔 건드리지 않음. 앞 20바이트: 13바이트 그대로 + mov rax,[exe+0x118E2C8](rip 상대라 절대주소로 바꿔 씀)
#define RVA_GRADESEL 0x7782A0u
typedef void (*GradeSelFn)(u8* rnd, void* outA, void* outB, float* blend);
typedef void (*HandleSetFn)(void* dst, const void* src);
static GradeSelFn g_gsNext; static int g_gsHooked, g_gsLog; static float g_gsK; static int g_gsFrame = -1;
static const u8 kGsProlog[20] = { 0x40,0x53,0x55,0x41,0x54,0x41,0x56,0x41,0x57,0x48,0x83,0xEC,0x40,0x48,0x8B,0x05,0x14,0x60,0xA1,0x00 };
static void GradeSelHook(u8* rnd, void* outA, void* outB, float* blend) {
    g_gsNext(rnd, outA, outB, blend);
    int want = 0;
    u8* r = *(u8**)(g_base + RVA_RAID);
    if (r && Readable(r, 0x5300) && rnd && Readable(rnd, 0x4110)) {
        u8* q = Readable(r + 0x52C0, 8) ? *(u8**)(r + 0x52C0) : 0;
        if (q && Readable(q + 0x84, 64) && s_eq64((const char*)q + 0x84, "hb_unknown_fog")
            && *(int*)(r + 0x4B20) != 0 && *(int*)(r + 0x4898 + 0x12C) == 1 && !(*(float*)(rnd + 0x4108) > 0.0f)) want = 1;
    }
    if (g_gsFrame != g_frameNo) {   // 한 프레임에 한 번만 비율 움직임 (약 0.5초에 다 바뀜)
        g_gsFrame = g_frameNo;
        if (want) { g_gsK += 0.035f; if (g_gsK > 1.0f) g_gsK = 1.0f; }
        else { g_gsK -= 0.035f; if (g_gsK < 0.0f) g_gsK = 0.0f; }
        if (want && g_gsLog < 20 && g_gsK >= 1.0f) { g_gsLog++; Log("왕국 기습 전투: 어두운 색보정(colour_grade_0) 적용"); }
    }
    if (g_gsK <= 0.0f || !blend || !outB) return;
    if (!(*(int*)(rnd + 0x3FB0) >= 0 && *(int*)(rnd + 0x3FB4) >= 0)) return;
    if (!r || !Readable(r, 0x5300) || *(float*)(rnd + 0x4108) > 0.0f) return;
    ((HandleSetFn)(void*)(g_base + 0x24C500u))(outB, rnd + 0x3FB0);
    *blend = g_gsK;
}
static void TryHookGradeSel(void) {
    u8* fn = g_base + RVA_GRADESEL; DWORD old;
    if (g_frames < 300) return;
    if (fn[0] == 0xFF && fn[1] == 0x25 && *(u32*)(fn + 2) == 0) {
        g_gsNext = (GradeSelFn)(void*)*(u64*)(fn + 6);
        if (!VirtualProtect(fn, 14, 0x40, &old)) { g_gsHooked = -1; return; }
        *(u64*)(fn + 6) = (u64)(void*)&GradeSelHook;
        VirtualProtect(fn, 14, old, &old); FlushInstructionCache(GetCurrentProcess(), fn, 14);
        g_gsHooked = 1; Log("색보정 선택 함수: 다른 플러그인 뒤에 이어 붙임"); return;
    }
    for (int i = 0; i < 20; i++) if (fn[i] != kGsProlog[i]) { Log("색보정 선택 함수 앞부분이 달라 기습 어둡게 기능 꺼짐"); g_gsHooked = -1; return; }
    u8* t = (u8*)VirtualAlloc(0, 64, 0x3000, 0x40); if (!t) { g_gsHooked = -1; return; }
    memcpy(t, fn, 13);
    t[13] = 0x48; t[14] = 0xA1; *(u64*)(t + 15) = (u64)(g_base + RVA_RAID);      // mov rax, [abs]
    t[23] = 0xFF; t[24] = 0x25; *(u32*)(t + 25) = 0; *(u64*)(t + 29) = (u64)(fn + 20);
    g_gsNext = (GradeSelFn)(void*)t;
    if (!VirtualProtect(fn, 20, 0x40, &old)) { g_gsHooked = -1; return; }
    fn[0] = 0xFF; fn[1] = 0x25; *(u32*)(fn + 2) = 0; *(u64*)(fn + 6) = (u64)(void*)&GradeSelHook;
    for (int i = 14; i < 20; i++) fn[i] = 0x90;
    VirtualProtect(fn, 20, old, &old); FlushInstructionCache(GetCurrentProcess(), fn, 20);
    g_gsHooked = 1; Log("색보정 선택 함수: 직접 가로챔 (왕국 기습 전투 어둡게)");
}

// ---------- 선조의 저택(횃불 설정 hb_manor_notorch): 복도 되돌아갈 때 새 전투·굶주림 안 생기게 (2026-12-23) ----------
// 원작 shared\rules.json 'corridor_return_content' (전역 map exe+0x2ADD8E8, 노드 +0x20 이름 char[32], +0x40 base_chance float,
//  +0x48 어둠 표). 되돌아간 복도에 exe+0x770464 에서 이 표로 내용물을 굴림. 저택 원정 중에만 ac_battle/ac_hunger 의 base_chance 를 0,
//  다른 원정이면 원래 값으로 되돌림. (어둠 표 값은 횃불 75 초과면 0 - 저택은 횃불이 안 줄어 그대로 둠)
#define RVA_CORRRET 0x2ADD8E8u
static u8* g_crNode[8]; static float g_crOrig[8]; static int g_crN, g_crState = -1, g_crLog;
static void CrCollect(u8* n, int depth) {
    if (!n || depth > 20 || !Readable(n, 0x50) || n[0x19]) return;
    CrCollect(*(u8**)n, depth + 1);
    const char* k = (const char*)n + 0x20;
    if (g_crN < 8 && (s_eq64(k, "ac_battle") || s_eq64(k, "ac_hunger"))) { g_crNode[g_crN] = n; g_crOrig[g_crN] = *(float*)(n + 0x40); g_crN++; }
    CrCollect(*(u8**)(n + 0x10), depth + 1);
}
// 2026-12-23 14:50 저택 횃불 없애기: 원정이 쓰는 횃불 설정 = 원정+0x5CD0..0x5CE8 4칸 중 마지막으로 비지 않은 칸 (exe 0x6155F0 횃불 바꾸기 함수가 이렇게 고름)
//  횃불 설정(exe 0x4FC1D0 읽기): +0 name[0x80], +0x80 id, +0x100 is_dynamic, +0x101 burn_down_enabled, +0x168/+0x170 overlays (원소 char[0x80])
//  저택 안에서만: burn_down_enabled = 0 (횃불 안 줄어듦 -> 다시 채울 일 없음 -> 선조 대사 반복 없음), overlays 에서 이름에 torch 가 든 것을 뺌(위쪽 횃불 표시)
//  저택을 나가면 원래 값·원래 overlays 바이트로 되돌림 (다른 던전과 같이 쓰는 설정일 수 있어서)
static u8* g_tsObj; static u8 g_tsBurn; static u8* g_tsOvEnd; static u8 g_tsOvSave[0x80 * 16]; static int g_tsOvN, g_tsLog;
static void TorchSetRestore(void) {
    if (!g_tsObj) return;
    if (Readable(g_tsObj, 0x180)) {
        g_tsObj[0x101] = g_tsBurn;
        u8* b = *(u8**)(g_tsObj + 0x168);
        if (b && g_tsOvN > 0) { memcpy(b, g_tsOvSave, (SIZE_T)g_tsOvN * 0x80); *(u8**)(g_tsObj + 0x170) = g_tsOvEnd; }
    }
    if (g_tsLog++ < 20) Log("선조의 저택 아님: 횃불 설정 원래대로");
    g_tsObj = 0; g_tsOvN = 0;
}
static void TorchSetFrame(int want, u8* r) {
    if (!want || !r || !Readable(r + 0x5CD0, 0x20)) { TorchSetRestore(); return; }
    u8* A = 0; for (int i = 3; i >= 0; i--) { u8* p = *(u8**)(r + 0x5CD0 + i * 8); if (p) { A = p; break; } }
    if (!A || !Readable(A, 0x180)) return;
    if (A == g_tsObj) { if (A[0x101]) A[0x101] = 0; return; }
    TorchSetRestore();
    g_tsObj = A; g_tsBurn = A[0x101]; A[0x101] = 0;
    u8* b = *(u8**)(A + 0x168); u8* e = *(u8**)(A + 0x170);
    char m[300]; char* p = addStr(m, "선조의 저택: 횃불 설정 '"); for (int i = 0; i < 40 && A[i]; i++) *p++ = (char)A[i];
    p = addStr(p, "' 줄어듦 끔, 표시:");
    if (b && e > b && (e - b) % 0x80 == 0 && (e - b) / 0x80 <= 16 && Readable(b, (SIZE_T)(e - b))) {
        g_tsOvN = (int)((e - b) / 0x80); g_tsOvEnd = e; memcpy(g_tsOvSave, b, (SIZE_T)(e - b));
        u8* w = b;
        for (int k = 0; k < g_tsOvN; k++) {
            u8* el = g_tsOvSave + k * 0x80; int torch = 0;
            *p++ = ' '; for (int i = 0; i < 24 && el[i]; i++) *p++ = (char)el[i];
            for (int i = 0; i + 5 <= 0x80 && el[i]; i++) if (el[i] == 't' && el[i + 1] == 'o' && el[i + 2] == 'r' && el[i + 3] == 'c' && el[i + 4] == 'h') { torch = 1; break; }
            if (torch) { *p++ = '('; *p++ = 'x'; *p++ = ')'; continue; }
            memcpy(w, el, 0x80); w += 0x80;
        }
        *(u8**)(A + 0x170) = w;
    }
    *p = 0; Log(m);
}
static void ManorFrame(void) {
    u8* r = *(u8**)(g_base + RVA_RAID); int want = 0;
    if (r && Readable(r + 0x52C0, 8)) {
        u8* q = *(u8**)(r + 0x52C0);
        if (q && Readable(q + 0x84, 64) && s_eq64((const char*)q + 0x84, "hb_manor_notorch")) want = 1;
        // 횃불 설정을 넣기 전에 만들어진 저택 원정(이미 진행 중인 세이브)도 잡으려고 던전 이름 해시도 봄: 퀘스트+0x110 = 던전, +0x40 = 이름 해시(h*53+c)
        if (!want && q && Readable(q + 0x110, 8)) {
            u8* dg = *(u8**)(q + 0x110); u32 h = 0; for (const char* c = "hb_manor"; *c; c++) h = h * 53 + (u8)*c;
            if (dg && Readable(dg + 0x40, 4) && *(u32*)(dg + 0x40) == h) want = 1;
        }
    }
    // 2026-12-23 14:30 횃불: 원정 퀘스트의 횃불 설정 이름(퀘스트+0x84, char[64])을 hb_manor_notorch 로 바꿔 넣음
    //  (세이브에 예전에 만들어진 저택 퀘스트는 이 이름이 비어 있어 횃불이 줄고 위쪽 횃불 표시가 나옴). 바뀐 이름은 원정 세이브에도 남음.
    //  밝기(원정+0x5F14, 세이브 'torchlight')는 원정마다 한 번 100 으로, 그 뒤엔 76 아래로 떨어졌을 때만 100 (매 프레임 올리면 선조 대사가 반복됨)
    if (want && r && Readable(r + 0x52C0, 8)) {
        static u8* lastR; static int lg;
        u8* q = *(u8**)(r + 0x52C0);
        (void)q; (void)lg;   // 14:50 퀘스트 횃불 이름 덮어쓰기는 진행 중 원정에 효과 없어 뺌 (TorchSetFrame 이 대신함)
        if (Readable(r + 0x5F14, 4)) {
            float* tl = (float*)(r + 0x5F14);
            if (r != lastR) { lastR = r; if (*tl >= 0.0f && *tl < 100.0f) { Log2i("선조의 저택: 원정 시작 횃불 100 으로 (이전 값)", (int)*tl); *tl = 100.0f; } }
            else if (*tl >= 0.0f && *tl < 76.0f) { if (lg++ < 10) Log2i("선조의 저택: 횃불이 76 아래로 떨어져 다시 100 (이전 값)", (int)*tl); *tl = 100.0f; }
        }
    }
    TorchSetFrame(want, r);
    if (want == g_crState) return;
    if (g_crN == 0) {
        u8* head = *(u8**)(g_base + RVA_CORRRET);
        if (!head || !Readable(head, 0x20)) return;
        CrCollect(*(u8**)(head + 8), 0);
        if (g_crN == 0) { if (g_crLog++ < 3) Log("선조의 저택: 복도 되돌아감 표(corridor_return_content)에서 ac_battle/ac_hunger 못 찾음"); return; }
    }
    for (int i = 0; i < g_crN; i++) *(float*)(g_crNode[i] + 0x40) = want ? 0.0f : g_crOrig[i];
    g_crState = want;
    Log2i(want ? "선조의 저택: 되돌아간 복도 새 전투·굶주림 끔 (항목 수)" : "선조의 저택 아님: 되돌아간 복도 전투·굶주림 원래대로 (항목 수)", g_crN);
}

// 2026-12-24 10:10 사용자: 닼던1 프레임 제한 안 걸려 GPU 혹사(디시 글) -> AMD 설정 앱이 안 보여 직접 못 함 -> 모드에서 제한.
//  매 프레임 Frame() 끝에서 모니터 주사율(EnumDisplaySettingsW dmDisplayFrequency, 못 얻으면 60)보다 빨리 돌면 남은 시간만큼 쉼.
//  수직동기화가 이미 걸려 있으면 프레임 간격이 이미 길어서 쉬지 않음(영향 없음). 실제 프레임 수를 처음 몇 번 로그.
typedef BOOL (__stdcall *QpcFn)(long long*); typedef void (__stdcall *SleepFn)(DWORD); typedef u32 (__stdcall *TbpFn)(u32);
typedef BOOL (__stdcall *EdsFn)(const u16*, DWORD, void*);
static int g_fpsInit, g_fpsHz, g_fpsLog; static long long g_fpsFreq, g_fpsNext, g_fpsT0; static int g_fpsCnt, g_fpsSlept;
static QpcFn g_qpc; static SleepFn g_sleep;
static void FpsLimit(void) {
    if (g_fpsInit < 0) return;
    if (!g_fpsInit) {
        g_fpsInit = -1;
        void* k = GetModuleHandleA("kernel32.dll"); if (!k) return;
        QpcFn qpf = (QpcFn)GetProcAddress(k, "QueryPerformanceFrequency");
        g_qpc = (QpcFn)GetProcAddress(k, "QueryPerformanceCounter"); g_sleep = (SleepFn)GetProcAddress(k, "Sleep");
        if (!qpf || !g_qpc || !g_sleep || !qpf(&g_fpsFreq) || g_fpsFreq <= 0) return;
        static const u16 wm[] = { 'w','i','n','m','m','.','d','l','l',0 };
        void* w = LoadLibraryW(wm); TbpFn tbp = w ? (TbpFn)GetProcAddress(w, "timeBeginPeriod") : 0; if (tbp) tbp(1);
        int hz = 0; void* u = GetModuleHandleA("user32.dll");
        EdsFn eds = u ? (EdsFn)GetProcAddress(u, "EnumDisplaySettingsW") : 0;
        if (eds) { static u8 dm[256]; for (int i = 0; i < 256; i++) dm[i] = 0; *(u16*)(dm + 68) = 220;
                   if (eds(0, (DWORD)-1, dm)) hz = (int)*(DWORD*)(dm + 184); }
        if (hz < 30 || hz > 500) hz = 60;
        g_fpsHz = hz; g_fpsInit = 1; g_qpc(&g_fpsT0); g_fpsNext = g_fpsT0;
        Log2i("프레임 제한: 모니터 주사율에 맞춤 (초당 프레임)", hz);
    }
    long long now; g_qpc(&now);
    long long iv = g_fpsFreq / g_fpsHz;
    g_fpsNext += iv;
    if (g_fpsNext > now) {
        long long left = g_fpsNext - now;
        long long ms = left * 1000 / g_fpsFreq;
        if (ms >= 2) g_sleep((DWORD)(ms - 1));
        do { g_qpc(&now); } while (now < g_fpsNext);
        g_fpsSlept++;
    } else if (now - g_fpsNext > iv * 2) g_fpsNext = now;   // 많이 늦으면 따라잡기 안 함
    g_fpsCnt++;
    if (now - g_fpsT0 >= g_fpsFreq * 10) {
        if (g_fpsLog < 12) { g_fpsLog++; char m[160]; char* q = addStr(m, "프레임 제한: 최근 10초 평균 초당 프레임 ");
            q = addNum(q, (int)((long long)g_fpsCnt * g_fpsFreq / (now - g_fpsT0))); q = addStr(q, ", 쉬어서 맞춘 프레임 ");
            q = addNum(q, g_fpsSlept); q = addStr(q, "/"); q = addNum(q, g_fpsCnt); *q = 0; Log(m); }
        g_fpsT0 = now; g_fpsCnt = 0; g_fpsSlept = 0;
    }
}
static int g_slots;
static void Frame(void) {
    if (!g_slots && g_frames >= 300) {
        g_slots = 1;
        HookSlot(RVA_HERO_SLOT50, (void*)&HeroDmg, (void**)&g_heroOrig, "영웅 피해");
        if (*(u64*)(g_base + RVA_MON_SLOT50) != (u64)(g_base + RVA_MON_DMG)) Log("몬스터 피해 칸이 이미 바뀌어 있음 - 그대로 이어 감쌈");
        HookSlot(RVA_MON_SLOT50, (void*)&MonDmg, (void**)&g_monOrig, "몬스터 피해");
        HookSlot(RVA_HERO_SLOT51, (void*)&HeroHeal, (void**)&g_healOrig, "영웅 치유");
        HookSlot(RVA_HERO_SLOT52, (void*)&ActOutEach, (void**)&g_aoOrig, "영웅 행동(고난/기벽) 목록");
    }
    g_frameNo++;
    FpsLimit();
    if (g_rrHooked == 0) TryHookRerank();
    if (g_lkHooked == 0) TryHookLk();   // 0x682D40 가로채기는 안 씀(영지 정보창에서 안 불림, 겹쳐 바꾸면 되돌아감)
    if (g_trayHooked == 0) TryHookTray();
    if (g_mwHooked == 0) TryHookMonWound();
    if (g_mtHooked == 0) TryHookMonWoundTip();
    if (g_effHooked == 0) TryHookEffect();
    if (g_rlHooked == 0) TryHookRaidLoad();
    // 2026-12-24 02:10 사용자: 흑백은 야영 기습만 -> 왕국 기습 전투 어둡게(colour_grade_0) 끔
    // if (g_gsHooked == 0) TryHookGradeSel();
    if (g_frames >= 300) {
        u8* r = *(u8**)(g_base + RVA_RAID); int fight = 0;
        if (r && Readable(r, 0x4900)) { void** b = *(void***)(r + 0x48D0); void** e = *(void***)(r + 0x48D8); fight = b && e > b; }
        // if (!fight) GiveFrame();   // 2026-12-16 00:50 영지 자동 지급 끔 - 3단계: 옛길(plot_tutorial_crypts) 추가 보급품으로 지급
        RelicFrame();
        ManorFrame();
        GloveFrame();
        QsSelFrame();   // 2026-12-21 지도 종류 바뀌면 전 선택 비움
        // TownStateDiag(); WatchGlobals();   // 13:15 진단 끝 - 대장간은 화면 픽셀로 판단(hb_relicui.c)
    }
    if (g_discHooked == 0 && g_frames >= 300) TryHookDiscard();
    if (g_ruHooked == 0 && g_frames >= 300) TryHookRaidUpd();
    if (g_effHooked != 1) return;
    SackFrame();
    if (q_sfxN) FlushSfx();
    int battle = InBattle();
    if (battle != 1) { used_shroudN = 0; for (int i = 0; i < 8; i++) wall_cd[i].hero = 0; }
    WritFrame(battle);
    if (!battle) { g_spyHero = 0; if (g_turnHero || g_svN) TurnEnd(); g_snapN = 0; g_trDoneN = 0; q_shroudN = 0; q_flareN = 0; q_capN = 0; q_wgN = 0; q_fangN = 0; q_chalN = 0; q_bwN = 0; q_tfN = 0; g_vfN = 0; g_restN = 0; g_lastAct = 0; return; }
    if (battle == 2) g_battleStart = g_frameNo;
    { void** e; void** b = Monsters(&e); int i = 0;   // 피뢰침: 기술 포인터가 바뀐 몬스터 = 최근 행동
      if (b) for (void** p = b; p < e && i < 16; p++, i++) { u8* m = *p; if (!m || !Readable(m, 0x8F0)) continue; void* sk = *(void**)(m + 0x8E0);
          if (g_prevM[i] == m && sk && sk != g_prevSk[i]) g_lastAct = m; g_prevM[i] = m; g_prevSk[i] = sk; } }
    if (g_turnHero && !InParty(g_turnHero)) TurnEnd();
    LookUp();
    if (!g_effReady) return;
    TreasuryFrame();
    for (int i = 0; i < q_fangN; i++) FangHeal(q_fang[i]);
    q_fangN = 0;
    for (int i = 0; i < q_chalN; i++) { int v = q_chalV[i]; if (IsHero(q_chal[i]) && v >= 1 && v <= 40 && E_chalice[v - 1]) Apply(E_chalice[v - 1], q_chal[i], q_chal[i]); }
    q_chalN = 0;
    if (q_bwN) {
        if (!E_bloodWound) E_bloodWound = FE("HBTK Blood Wound");
        for (int i = 0; i < q_bwN; i++) if (E_bloodWound && IsHero(q_bwH[i]) && q_bw[i] && Readable(q_bw[i], 0x1100) && *(float*)((u8*)q_bw[i] + OFF_HP) > 0.0f) {
            Apply(E_bloodWound, q_bwH[i], q_bw[i]);
            if (g_bwLog < 30) { g_bwLog++; Log("피의 대가: 근접 공격 -> 맞은 적에게 상처"); }
        }
        q_bwN = 0;
    }
    if (q_tfN) {
        if (!E_tfix[4]) for (int k = 0; k < 5; k++) { char n2[40]; char* p2 = addStr(n2, "HBTK Treasury Fixed "); p2 = addNum(p2, k + 1); *p2 = 0; E_tfix[k] = FE(n2); }
        for (int i = 0; i < q_tfN; i++) { void* e2 = E_tfix[q_tfV[i] - 1];
            if (e2 && IsHero(q_tfH[i]) && q_tf[i] && Readable(q_tf[i], 0x1100) && *(float*)((u8*)q_tf[i] + OFF_HP) > 0.0f) {
                Apply(e2, q_tfH[i], q_tf[i]);
                if (g_tsLog < 30) { g_tsLog++; char m[80]; char* p = addStr(m, "왕실 금고 열쇠: 고정 피해 효과 +"); p = addNum(p, q_tfV[i]); *p = 0; Log(m); }
            } }
        q_tfN = 0;
    }
    for (int i = 0; i < g_vfN; i++) if (g_frameNo >= g_vfAt[i]) {
        void* t = g_vfT[i]; float now = (t && Readable(t, 0x1100)) ? *(float*)((u8*)t + OFF_HP) : -1.0f;
        if (g_vfLog < 30) { g_vfLog++; char m[120]; char* p = addStr(m, "고정 피해 확인: 걸 때 체력 "); p = addNum(p, (int)g_vfHp[i]); p = addStr(p, " -> 2초 뒤 "); p = addNum(p, (int)now); p = addStr(p, " (기대 -"); p = addNum(p, g_vfN_[i]); p = addStr(p, ")"); *p = 0; Log(m); }
        g_vfT[i] = g_vfT[g_vfN - 1]; g_vfHp[i] = g_vfHp[g_vfN - 1]; g_vfN_[i] = g_vfN_[g_vfN - 1]; g_vfAt[i] = g_vfAt[g_vfN - 1]; g_vfN--; i--;
    }
    // 신호탄통
    for (int i = 0; i < q_flareN; i++) if (IsHero(q_flare[i])) { Apply(E_flareSelf, q_flare[i], q_flare[i]); if (g_logN < 60) { g_logN++; Log("신호탄통: 조명탄 대신 자신 강화"); } }
    q_flareN = 0;
    // 성문대장의 방패
    for (int i = 0; i < q_capN; i++) {
        void* perf = q_cap[i].perf; if (!IsHero(perf)) continue;
        void** e; void** b = Heroes(&e); int n = 0;
        if (b) for (void** p = b; p < e; p++) if (IsHero(*p) && *p != perf && *p != q_cap[i].targ) { Apply(E_maaGuard, perf, *p); n++; }
        if (g_logN < 60) { g_logN++; char m[100]; char* p = addStr(m, "성문대장의 방패: 추가 보호 "); p = addNum(p, n); p = addStr(p, "명"); *p = 0; Log(m); }
    }
    q_capN = 0;
    // 2026-12-21 소환 성전사 장신구: 단련된 육체(1열 아군 보호, 시전자가 1열이면 안 함) / 여신의 가호(아군 모두 강화)
    for (int i = 0; i < q_wgN; i++) {
        void* perf = q_wg[i]; if (!IsHero(perf) || !IsSummon(perf)) continue;
        u32 wb = Bits(perf);
        void** e; void** b = Heroes(&e); if (!b) continue;
        if ((wb & B_WBODY) && E_maaGuard && !(RankMask(perf) & 1)) {
            for (void** p = b; p < e; p++) if (IsHero(*p) && *p != perf && (RankMask(*p) & 1) && *(float*)((u8*)*p + OFF_HP) > 0.0f) {
                Apply(E_maaGuard, perf, *p); if (g_wgLog < 40) { g_wgLog++; Log("단련된 육체: 1열 아군 보호"); } break;
            }
        }
        if ((wb & B_WGOD) && E_wGod) {
            int n = 0; for (void** p = b; p < e; p++) if (IsHero(*p) && *(float*)((u8*)*p + OFF_HP) > 0.0f) { Apply(E_wGod, perf, *p); n++; }
            if (g_wgLog < 40) { g_wgLog++; char m[80]; char* q = addStr(m, "여신의 가호: 아군 강화 "); q = addNum(q, n); q = addStr(q, "명"); *q = 0; Log(m); }
        }
    }
    q_wgN = 0;
    // 장례 수의
    for (int i = 0; i < q_shroudN; ) {
        if (--q_shroud[i].wait > 0) { i++; continue; }
        void* h = q_shroud[i].hero;
        if (IsHero(h) && InParty(h) && *(float*)((u8*)h + OFF_HP) <= 0.0f && E_shroud) {
            Apply(E_shroud, h, h);
            if (used_shroudN < 8) used_shroud[used_shroudN++] = h;
            Log("장례 수의: 죽음의 문턱 -> 은신");
        }
        q_shroud[i] = q_shroud[--q_shroudN];
    }
    // 성문잔해
    if (E_wall) {
        int cnt = HeroCount();
        void** e; void** b = Heroes(&e);
        if (b && cnt >= 4) for (void** p = b; p < e; p++) {
            void* h = *p; if (!IsHero(h) || !(Bits(h) & B_RUBBLE)) continue;
            if (*(float*)((u8*)h + OFF_STAT(ST_WALL)) > 0.0f) continue;
            int s = (int)(p - b); if (s < 0 || s >= 8) continue;
            if (wall_cd[s].hero == h && wall_cd[s].cd > 0) { wall_cd[s].cd--; continue; }
            wall_cd[s].hero = h; wall_cd[s].cd = 30;
            Apply(E_wall, h, h);
            if (g_logN < 60) { g_logN++; Log("성문잔해: 철벽 걺"); }
        }
    }
}

// 2026-12-17 사용자: 장갑 한 짝을 대장장이 골동품(hb_glove_seeker) 가운데 칸에 끌어 놓아 증표와 맞바꿈. 손(조사)은 막음.
//   원작: 골동품에 아이템 쓰기 가능 판정 exe+0x428FE0(type, id) = 보급품(supply)·[0x2625244] 종류는 항상, quest_item 은 골동품에
//   맞는 상호작용이 있을 때만, 나머지(장신구 trinket)는 거절. 상호작용 찾기 exe+0x4B12E0(골동품 정의, 키, type, id):
//   정의 +0x208 상호작용 목록에서 +0x90 == type 인 것의 가상함수[1](obj, 키, id) 가 참이면 그 번호.
//   CSV 'Item Interactions' 줄은 보급품 종류로 만들어짐(추정 -> 로그로 확인) -> 장신구면 supply 로 한 번 더 찾게 함.
//   두 함수를 같은 동작의 C 함수로 바꿈(장신구일 때만 추가 동작). 조사 시작 exe+0x7111E0(골동품 창) 은 대장장이 골동품이면 안 함.
#define RVA_ITEM_CLEAR  0x5DE910u
#define RVA_CANUSE      0x428FE0u
#define RVA_FINDINTER   0x4B12E0u
#define RVA_INVESTIGATE 0x7111E0u
#define RVA_PROPLIB     0x118E100u
#define RVA_CURIODEF    0x4E59C0u
#define RVA_RAIDDISP    0x118E570u
#define H_TRINKET 0xEB74712Du
#define H_SUPPLY  0x6A930E79u
typedef char (*InterMatchFn)(void* obj, void* key, u32 id);
typedef u8* (*CurioDefFn)(void* lib, u32 hash);
static int g_cuLog, g_cuHooked;
static int __attribute__((ms_abi)) FindInterRepl(u8* def, void* key, u32 type, u32 id) {
    for (int pass = 0; pass < 2; pass++) {
        u32 t = pass ? H_SUPPLY : type;
        if (pass && type != H_TRINKET) break;
        u8** b = *(u8***)(def + 0x208); u8** e = *(u8***)(def + 0x210);
        for (int i = 0; b + i < e; i++) {
            u8* o = b[i];
            if (*(u32*)(o + 0x90) != t) continue;
            InterMatchFn f = (*(InterMatchFn**)o)[1];
            if (f(o, key, id)) {
                
                return i;
            }
            b = *(u8***)(def + 0x208); e = *(u8***)(def + 0x210);
        }
    }
    return -1;
}
static char __attribute__((ms_abi)) CanUseRepl(void* unused, u32 type, u32 id) {
    (void)unused;
    u32 S = *(u32*)(g_base + 0x26251E8u), J = *(u32*)(g_base + 0x2625244u), Q = *(u32*)(g_base + 0x26252A4u);
    if (type == S || type == J) return 1;
    if (type != Q && type != H_TRINKET) return 0;
    u8* p = *(u8**)(g_base + RVA_RAIDDISP); if (!p) return 0;
    u8* d = *(u8**)(p + 0x2758); if (!d) return 0;
    int st = *(int*)(p + 0x2E40); if ((unsigned)(st - 1) > 1u) return 0;
    u8* def = *(u8**)(d + 0xD0); int r = -1;
    if (def) r = FindInterRepl(def, d + 0x125, type, id);
    if (type == H_TRINKET) { static int last = -2; if ((r >= 0) != last && g_cuLog < 30) { g_cuLog++; last = r >= 0; Log(r >= 0 ? "장갑 전달: 골동품에 장신구 쓰기 허락" : "장갑 전달: 이 골동품은 이 장신구를 안 받음"); } }
    return r >= 0;
}
static u8* g_gloveDef;
static int g_cuLog2, g_cuLog3, g_glvLootPending;
static int IsGlovePanel(u8* panel) {
    if (!panel || !Readable(panel + 0x6A0, 8)) return 0;
    u8* c = *(u8**)(panel + 0x6A0); if (!c || !Readable(c + 0xD0, 8)) return 0;
    if (!g_gloveDef) { void* lib = *(void**)(g_base + RVA_PROPLIB); if (lib) g_gloveDef = ((CurioDefFn)(g_base + RVA_CURIODEF))(lib, HashStr("hb_glove_seeker")); }
    return g_gloveDef && *(u8**)(c + 0xD0) == g_gloveDef;
}
// 손 버튼(exe+0x714360, rcx = 버튼, [rcx+8] = 골동품 창): 대장장이면 아무것도 안 함(창 그대로)
static int __attribute__((ms_abi)) HandBlock(u8* btn) {
    if (!btn || !Readable(btn + 8, 8)) return 0;
    if (!IsGlovePanel(*(u8**)(btn + 8))) return 0;
    if (g_cuLog2++ < 20) Log("장갑 전달: 대장장이 골동품 손(조사) 버튼을 막음");
    return 1;
}
static void InvDropItem(u8* inv, u8* it);
// 아이템 쓰기 실행(exe+0x712E40, rcx = 골동품 창, rdx = 아이템): 대장장이 + 장갑이면 원작 흐름(받은 뒤 멈춤) 대신
//   파티 인벤토리에 증표 넣고 -> 장갑 빼고 -> '지나가기'(X) 와 같은 창 닫기(exe+0x714270) 로 끝냄. 1 = 원래 함수 안 부름
static int __attribute__((ms_abi)) GloveUse(u8* panel, u8* item) {
    // 14:35 사용자: 원작 골동품처럼(노란 빛 + 골동품 보상 창). 넘어오는 item 은 끌고 있는 복사본(14:28 로그: 가방 범위 밖, 장갑은 이미 가방에서 빠짐).
    //   복사본의 종류를 trinket -> supply 로 바꿔 원래 함수로 넘김 -> 원작 보급품 쓰기와 똑같이 흘러가 CSV 상호작용(Loot HB_GLOVE_TOKEN)이 실행됨.
    if (!item || *(u32*)(item + 0x44) != H_TRINKET || !IsGlovePanel(panel)) return 0;
    if (*(u32*)(item + 0x88) != HashStr("hb_tk_lost_glove")) return 1;   // 다른 장신구: 아무 일 없음
    cpy64((char*)item + 4, "supply"); *(u32*)(item + 0x44) = H_SUPPLY;
    if (g_cuLog3++ < 20) Log("장갑 전달: 장갑을 보급품처럼 넘김 -> 원작 골동품 흐름");
    return 0;
}
static int PatchJmp(u32 rva, const u8* want, int n, void* to, const char* name) {
    u8* s = g_base + rva;
    for (int i = 0; i < n; i++) if (s[i] != want[i]) { Log2("장갑 전달: 원래 코드가 달라 가로채지 않음 - ", name); return 0; }
    DWORD old; if (!VirtualProtect(s, 12, 0x40, &old)) return 0;
    s[0] = 0x48; s[1] = 0xB8; *(u64*)(s + 2) = (u64)to; s[10] = 0xFF; s[11] = 0xE0;   // movabs rax,to / jmp rax
    VirtualProtect(s, 12, old, &old); FlushInstructionCache(GetCurrentProcess(), s, 12);
    return 1;
}
static void TryHookCurioUse(void) {
    g_cuHooked = -1;
    static const u8 wCan[12]  = { 0x48,0x83,0xEC,0x28, 0x3B,0x15,0xFE,0xC1,0x1F,0x02, 0x45,0x8B };
    static const u8 wFind[12] = { 0x40,0x55,0x56,0x57,0x41,0x56,0x48,0x83,0xEC,0x28,0x4C,0x8B };
    static const u8 wHand[13] = { 0x48,0x89,0x5C,0x24,0x10,0x57,0x48,0x83,0xEC,0x70,0x48,0x8B,0xF9 };
    static const u8 wUse[12]  = { 0x40,0x53,0x55,0x56,0x57,0x48,0x81,0xEC,0xD8,0x00,0x00,0x00 };
    for (int i = 0; i < 12; i++) if ((g_base + RVA_CANUSE)[i] != wCan[i] || (g_base + RVA_FINDINTER)[i] != wFind[i] || (g_base + 0x712E40u)[i] != wUse[i]) { Log("장갑 전달: 골동품 아이템 함수가 예상과 달라 설치 안 함"); return; }
    for (int i = 0; i < 13; i++) if ((g_base + 0x714360u)[i] != wHand[i]) { Log("장갑 전달: 손 버튼 함수가 예상과 달라 설치 안 함"); return; }
    // 스텁: push rcx / push rdx / sub rsp,28 / call C(rcx,rdx) / add / pop rdx / pop rcx / test eax / jz cont / [mov al,1] / ret / cont: 원래 바이트 / movabs r11,돌아갈 곳 / jmp r11
    u8* t = (u8*)VirtualAlloc(0, 256, 0x3000, 0x40); if (!t) return;
    u8* stubs[2]; const u8* orig[2] = { wHand, wUse }; int on[2] = { 13, 12 }; u32 rv[2] = { 0x714360u, 0x712E40u };
    void* fn[2] = { (void*)&HandBlock, (void*)&GloveUse };
    u8* c = t;
    for (int k = 0; k < 2; k++) {
        stubs[k] = c;
        *c++ = 0x51; *c++ = 0x52; *c++ = 0x48; *c++ = 0x83; *c++ = 0xEC; *c++ = 0x28;
        *c++ = 0x48; *c++ = 0xB8; *(u64*)c = (u64)fn[k]; c += 8; *c++ = 0xFF; *c++ = 0xD0;
        *c++ = 0x48; *c++ = 0x83; *c++ = 0xC4; *c++ = 0x28; *c++ = 0x5A; *c++ = 0x59;
        *c++ = 0x85; *c++ = 0xC0;
        if (k == 1) { *c++ = 0x74; *c++ = 0x03; *c++ = 0xB0; *c++ = 0x01; *c++ = 0xC3; }
        else { *c++ = 0x74; *c++ = 0x01; *c++ = 0xC3; }
        for (int i = 0; i < on[k]; i++) *c++ = orig[k][i];
        *c++ = 0x49; *c++ = 0xBB; *(u64*)c = (u64)(g_base + rv[k] + on[k]); c += 8; *c++ = 0x41; *c++ = 0xFF; *c++ = 0xE3;
        c = (u8*)(((u64)c + 15) & ~15ull);
    }
    if (!PatchJmp(RVA_CANUSE, wCan, 12, (void*)&CanUseRepl, "아이템 쓰기 판정")) return;
    if (!PatchJmp(RVA_FINDINTER, wFind, 12, (void*)&FindInterRepl, "상호작용 찾기")) return;
    if (!PatchJmp(0x714360u, wHand, 13, stubs[0], "손 버튼")) return;
    if (!PatchJmp(0x712E40u, wUse, 12, stubs[1], "아이템 쓰기 실행")) return;
    g_cuHooked = 1;
    Log("장갑 전달: 골동품 아이템 판정·상호작용 찾기·손 버튼·아이템 쓰기 가로챔 (대장장이 골동품에 장갑 놓기)");
    // 확인용: 대장장이 골동품 상호작용 종류 로그
    void* lib = *(void**)(g_base + RVA_PROPLIB);
    if (lib) { u8* def = ((CurioDefFn)(g_base + RVA_CURIODEF))(lib, HashStr("hb_glove_seeker"));
        if (def) { g_gloveDef = def; u8** b = *(u8***)(def + 0x208); u8** e = *(u8***)(def + 0x210); int n = (int)(e - b);
            char m[200]; char* q = addStr(m, "장갑 전달: 대장장이 골동품 상호작용 "); q = addNum(q, n); q = addStr(q, "개, 종류");
            for (int i = 0; i < n && i < 6; i++) { q = addStr(q, " "); q = addHex(q, *(u32*)(b[i] + 0x90)); }
            q = addStr(q, " (supply=6A930E79)"); *q = 0; Log(m); }
        else Log("장갑 전달: 대장장이 골동품 정의를 아직 못 찾음"); }
}
//   혹시 게임이 장신구를 인벤토리에서 안 빼면: 증표가 들어왔는데 파티 인벤토리에 장갑이 남아 있으면 뺌 (원작 버리기 exe+0x7370B2 순서)
static void InvDropItem(u8* inv, u8* it) {
    *(int*)it = 0;
    ((ObjFn)(g_base + RVA_ITEM_CLEAR))(it);
    u8** ib = (u8**)(inv + 8); int n = 0;
    for (u8* q = ib[0]; q < ib[1]; q += 0x5A8) if (*(int*)q > 0) n++;
    *(int*)(inv + 0x24) = n;
}

// 2026-12-17 15:20 대장장이의 삽(hb_tk_smith_token): 장애물 치우기 버튼(exe+0x70FF50, 원작 '삽 쓰기 / 없으면 no_shovel_confirm') 에서
//   파티 영웅이 이 장신구를 차고 있거나 파티 가방에 있으면 삽 개수 확인·삽 1개 빼기를 건너뛰고 바로 치움(exe+0x70FFE7) -> 삽 안 씀, 패널티 없음.
//   버튼 rcx: [rcx]=골동품 창, +0x4C 종류 해시, +0x90 id 해시 (supply / shovel)
static int g_shHooked, g_shLog;
static int SmithShovelOwned(void) {
    u32 h = HashStr("hb_tk_smith_token");
    u8* r = *(u8**)(g_base + RVA_RAID);
    if (r && Readable(r, 0x5400)) {
        u8** ib = (u8**)(r + 0x218 + 8);
        if (Readable(ib, 16) && ib[0] && ib[1] > ib[0] && (u64)(ib[1] - ib[0]) % 0x5A8 == 0 && (u64)(ib[1] - ib[0]) <= 0x5A8 * 64)
            for (u8* it = ib[0]; it < ib[1]; it += 0x5A8) if (*(int*)it > 0 && *(u32*)(it + 0x88) == h) return 2;
    }
    void** e; void** b = Heroes(&e);
    if (b) for (void** q = b; q < e; q++) if (IsHero(*q) && HasTrinketStr((u8*)*q, "hb_tk_smith_token")) return 1;
    return 0;
}
// 2026-12-23 18:00 진단: 사용자 '퀘스트 완료 삽(대장장이의 삽)이 장애물에 효과 없음' - 오늘 로그에 ShovelOk 줄이 없음 -> 버튼 함수가 불리는지, 창 상태·버튼 종류 기록
static void ShovelDiag(u8* btn) {
    static int n;
    if (n >= 40 || !btn || !Readable(btn, 0xA0)) return;
    n++;
    u8* vt = *(u8**)btn; int st = (vt && Readable(vt + 0xD88, 4)) ? *(int*)(vt + 0xD88) : -1;
    char m[200]; char* q = addStr(m, "대장장이의 삽 진단: 장애물 버튼 함수 불림, 창 상태(2여야 진행) "); q = addNum(q, st);
    q = addStr(q, ", 종류 supply? "); q = addNum(q, *(u32*)(btn + 0x4C) == HashStr("supply"));
    q = addStr(q, ", 이름 shovel? "); q = addNum(q, *(u32*)(btn + 0x90) == HashStr("shovel")); *q = 0; Log(m);
}
// 2026-12-23 18:10 사용자: 손(상호작용)으로 치울 때, 상호작용하는 영웅이 장착했을 때만 패널티 없이. 가방에 있는 건 효과 없음.
//   상호작용 영웅 = 창+0xD78 (없으면 원정+0x438) - 원작 손 처리 exe+0x711227 과 같음
static int g_forceShovel;
static u8* PanelHero(u8* panel) {
    u8* h = (panel && Readable(panel + 0xD78, 8)) ? *(u8**)(panel + 0xD78) : 0;
    if (!h) { u8* r = *(u8**)(g_base + RVA_RAID); if (r && Readable(r + 0x438, 8)) h = *(u8**)(r + 0x438); }
    return (h && IsHero(h)) ? h : 0;
}
static int ShovelOk(u8* btn) {
    if (!btn || !Readable(btn, 0xA0)) return 0;
    if (*(u32*)(btn + 0x90) != HashStr("shovel") || *(u32*)(btn + 0x4C) != HashStr("supply")) return 0;
    if (g_forceShovel) return 1;
    u8* h = PanelHero(*(u8**)btn);
    int own = h && HasTrinketStr(h, "hb_tk_smith_token");
    if (g_shLog++ < 30) Log(own ? "대장장이의 삽: 삽 버튼 - 상호작용 영웅이 장착, 보급품 삽 안 씀"
                                : "대장장이의 삽: 삽 버튼 - 상호작용 영웅이 미장착, 원래대로");
    return own;
}
// 2026-12-23 18:15 고침: 18:10 판은 골동품 손 버튼(exe+0x714360)에 붙여 장애물에선 안 불림(로그 없음).
//   장애물 창(exe+0x70F3C0)의 '손으로 치우기'(툴팁 obstacle_tooltip_clear_by_hand) 버튼은 exe+0x714770 (rcx=버튼, [rcx+8]=장애물 창) -> 여기에 붙임
// 손 버튼: 장애물이고 상호작용 영웅이 대장장이의 삽 장착 -> 가짜 삽 버튼으로 0x70FF50 을 불러
//   원작 '삽 쓰기' 흐름(삽 아이템 만들어 쓰기 -> 패널티 없이 치움)으로 보냄. 보급품 삽 개수 확인·차감은 건너뜀.
typedef void (*BtnFn)(void*);
static int __attribute__((ms_abi)) ShovelHand(u8* btn) {
    if (g_shHooked != 1 || !btn || !Readable(btn + 8, 8)) return 0;
    u8* panel = *(u8**)(btn + 8); if (!panel || !Readable(panel + 0xD70, 0x20)) return 0;
    if (*(int*)(panel + 0xD88) != 2) return 0;
    u8* h = PanelHero(panel);
    if (!h || !HasTrinketStr(h, "hb_tk_smith_token")) {
        if (g_shLog++ < 30) Log("대장장이의 삽: 손으로 장애물 - 상호작용 영웅이 미장착, 원래대로(패널티)");
        return 0;
    }
    static u8 fb[0x100];
    for (int i = 0; i < 0x100; i++) fb[i] = 0;
    *(u8**)fb = panel; cpy64((char*)fb + 0xC, "supply"); *(u32*)(fb + 0x4C) = H_SUPPLY;
    cpy64((char*)fb + 0x50, "shovel"); *(u32*)(fb + 0x90) = HashStr("shovel");
    g_forceShovel = 1; ((BtnFn)(g_base + 0x70FF50u))(fb); g_forceShovel = 0;
    if (g_shLog++ < 30) Log("대장장이의 삽: 손으로 장애물 - 상호작용 영웅이 장착, 삽 없이 패널티 없이 치움");
    return 1;
}
// 2026-12-23 18:45 사용자: '자동 행동 기록 지우기는 우리 성기사 차례에만' + '무작위 기술은 직전 기술 말고'
//  (1) exe+0x4A5470 = 차례 시작 자동 행동(고난/기벽) 판정, 유일한 호출 exe+0x768400 (r8 = 지금 행동하는 배우). 입구에서 소환 성기사면
//      그 배우의 그 차례 첫 호출에만 원정+0x430 / +0x4FBC(직전 자동 행동 종류) 를 0 -> random_command 가 '연달아 금지'에 안 막힘. 진짜 영웅 차례엔 안 건드림.
//      (같은 차례 두 번째 호출은 그대로 -> 기술 쓴 뒤 두 번째 자동 행동은 원작처럼 막힘)
//  (2) exe+0x768C40: random_command 깃발(영웅+0x1310) 차례의 기술 고르기 = exe+0x5AAE30(전투 원정+0x4898, 0) -> rbx = 행동 배우.
//      소환 성기사면 직전에 쓴 기술과 같으면 다시 고름(최대 12번, 쓸 수 있는 기술이 하나뿐이면 그대로)
static int g_wpHooked, g_wpLog;
static void* wpH[8]; static int wpK[8]; static void* wpLast[8];
static int WritSlot(void* h) {
    for (int i = 0; i < 8; i++) if (wpH[i] == h) return i;
    for (int i = 0; i < 8; i++) if (!wpH[i] || !IsSummon(wpH[i])) { wpH[i] = h; wpK[i] = -1; wpLast[i] = 0; return i; }
    wpH[0] = h; wpK[0] = -1; wpLast[0] = 0; return 0;
}
static void __attribute__((ms_abi)) WritActPre(void* actor) {
    if (!actor || !IsSummon(actor)) return;
    u8* rd = *(u8**)(g_base + RVA_RAID); if (!rd || !Readable(rd + 0x4898, 0x800)) return;
    int key = *(int*)(rd + 0x4940) * 64 + (int)*(u32*)(rd + 0x4938);
    int sl = WritSlot(actor);
    if (wpK[sl] == key) { if (g_wpLog < 80) { g_wpLog++; Log2i("소집령: 같은 차례 자동 행동 판정 다시 - 기록 그대로 (라운드*64+차례)", key); } return; }
    wpK[sl] = key;
    u32 a = *(u32*)(rd + 0x4FBC), b = *(u32*)(rd + 0x430);
    *(u32*)(rd + 0x4FBC) = 0; *(u32*)(rd + 0x430) = 0;
    if (g_wpLog < 80) { g_wpLog++; char m[200]; char* q = addStr(m, "소집령: 소환 성기사 차례 자동 행동 판정 - 직전 행동 기록 지움 (라운드*64+차례) "); q = addNum(q, key);
        q = addStr(q, ", 지우기 전 0x4FBC="); q = addNum(q, a); q = addStr(q, " 0x430="); q = addNum(q, b); *q = 0; Log(m); }
}
typedef void* (*PickSkFn)(void* battle, char dl);
static void* __attribute__((ms_abi)) WritPick(void* battle, void* actor) {
    PickSkFn f = (PickSkFn)(g_base + 0x5AAE30u);
    void* sk = f(battle, 0);
    if (!sk || !actor || !IsSummon(actor)) return sk;
    int sl = WritSlot(actor); void* last = wpLast[sl]; int n = 0;
    while (sk == last && n < 12) { void* s2 = f(battle, 0); n++; if (s2) sk = s2; }
    wpLast[sl] = sk;
    if (g_wpLog < 80) { g_wpLog++; Log2i(sk == last ? "소집령: 무작위 기술 - 쓸 수 있는 기술이 직전 기술뿐이라 그대로 (다시 고른 횟수)" : "소집령: 무작위 기술 - 직전과 다른 기술 (다시 고른 횟수)", n); }
    return sk;
}
// 2026-12-24 02:25 사용자: 견습 고정맵 원정 완료 -> 검은 화면 멈춤 후 튕김 (12-23 17:46 후퇴 튕김과 같은 자리)
//  예외 exe+0x2968D5 (트윈 대상 포인터 0 읽기) <- exe+0x79EFAD RaidResultsDisplay::InitCampaignAnimTweens.
//  exe+0x79EEEB~0x79EF11: 결과 화면 칸(r15, 행동자 번호 +0x98)의 번호를 원정 결과 영웅 기록(0x44바이트, 번호 +0x40)에서 찾아 rbx = 표시물.
//  못 찾으면 rbx = 0 인 채로 트윈 생성 -> 튕김. 소집령 소환 성기사(전투 끝에 원정대에서 뺌) 번호가 한쪽에만 남는 것으로 추정.
//  exe+0x79EF97 22바이트(movss xmm3/xmm2, mov rdx,rbx, call [rax+0x18])를 스텁으로: rbx == 0 이면 로그 후 exe+0x79EFE2 로(rbx 쓰는 트윈 2개 건너뜀).
static int g_rgHooked, g_rgLog;
static void __attribute__((ms_abi)) ResultsSkip(u8* slot) {
    if (g_rgLog++ < 20) Log2i("원정 결과 화면: 영웅 기록 못 찾은 칸 -> 그 칸 애니메이션 건너뜀(튕김 방지), 칸 번호(+0x98)",
                             (slot && Readable(slot + 0x98, 4)) ? *(int*)(slot + 0x98) : -1);
}
static void TryHookResults(void) {
    g_rgHooked = -1;
    static const u8 w[22] = { 0xF3,0x0F,0x10,0x1D,0x65,0x31,0x45,0x02, 0xF3,0x0F,0x10,0x15,0x59,0x31,0x45,0x02, 0x48,0x8B,0xD3, 0xFF,0x50,0x18 };
    for (int i = 0; i < 22; i++) if ((g_base + 0x79EF97u)[i] != w[i]) { Log("원정 결과 화면 보호: 자리가 예상과 달라 설치 안 함"); return; }
    u8* t = (u8*)VirtualAlloc(0, 256, 0x3000, 0x40); if (!t) return;
    u8* c = t;
    *c++ = 0x48; *c++ = 0x85; *c++ = 0xDB;                       // test rbx,rbx
    *c++ = 0x74; u8* jz = c++;                                    // jz skip
    *c++ = 0x49; *c++ = 0xBB; *(u64*)c = (u64)(g_base + 0x2BF2104u); c += 8;   // mov r11, &xmm3 값
    *c++ = 0xF3; *c++ = 0x41; *c++ = 0x0F; *c++ = 0x10; *c++ = 0x1B;          // movss xmm3,[r11]
    *c++ = 0x49; *c++ = 0xBB; *(u64*)c = (u64)(g_base + 0x2BF2100u); c += 8;   // mov r11, &xmm2 값
    *c++ = 0xF3; *c++ = 0x41; *c++ = 0x0F; *c++ = 0x10; *c++ = 0x13;          // movss xmm2,[r11]
    *c++ = 0x48; *c++ = 0x8B; *c++ = 0xD3;                       // mov rdx,rbx
    *c++ = 0xFF; *c++ = 0x50; *c++ = 0x18;                       // call [rax+0x18]
    u8* back = c;
    *c++ = 0x49; *c++ = 0xBB; *(u64*)c = (u64)(g_base + 0x79EFADu); c += 8; *c++ = 0x41; *c++ = 0xFF; *c++ = 0xE3;
    *jz = (u8)(c - (jz + 1));
    *c++ = 0x48; *c++ = 0x83; *c++ = 0xEC; *c++ = 0x20;          // sub rsp,20
    *c++ = 0x4C; *c++ = 0x89; *c++ = 0xF9;                       // mov rcx,r15
    *c++ = 0x48; *c++ = 0xB8; *(u64*)c = (u64)(void*)&ResultsSkip; c += 8; *c++ = 0xFF; *c++ = 0xD0;
    *c++ = 0x48; *c++ = 0x83; *c++ = 0xC4; *c++ = 0x20;          // add rsp,20
    // rbx 를 쓰는 트윈이 exe+0x79EFDC 에 하나 더 있음 -> 둘 다 건너뛰고 exe+0x79EFE2 로
    *c++ = 0x49; *c++ = 0xBB; *(u64*)c = (u64)(g_base + 0x79EFE2u); c += 8; *c++ = 0x41; *c++ = 0xFF; *c++ = 0xE3;
    (void)back;
    if (!PatchJmp(0x79EF97u, w, 22, t, "원정 결과 화면 보호")) return;
    g_rgHooked = 1; Log("원정 결과 화면 보호: 영웅 기록 없는 칸 애니메이션 건너뛰기 설치");
}
// 2026-12-24 12:30 사용자: 소집령 성기사 3명 두고 후퇴 -> 멈추고 튕김. 12:22:31 예외 exe+0x74C52A [r10+0x15B0] 읽기, r10 = 0.
//  exe+0x74C4D4~0x74C546: 원정대 영웅마다 행동자 번호(+0x137C)로 명부(exe+0x556520 결과 +0x20 목록, 번호 +0x1384)에서 같은 영웅을 찾고
//  그 영웅 상태(+0x15B0)를 봄. 소환 성기사는 명부에 없어 못 찾음 -> r10 = 0 -> 튕김.
//  exe+0x74C52A 21바이트를 스텁으로: r10 == 0 이면 그 영웅은 건너뜀(exe+0x74C53F 다음 영웅으로).
static int g_rtHooked, g_rtLog;
static void __attribute__((ms_abi)) RetreatSkipLog(void) { if (g_rtLog++ < 10) Log("후퇴 확인: 명부에 없는 영웅(소환 성기사) 건너뜀 (튕김 방지)"); }
static void TryHookRetreatChk(void) {
    g_rtHooked = -1;
    static const u8 w[21] = { 0x41,0x8B,0x82,0xB0,0x15,0x00,0x00, 0x83,0xE8,0x05, 0x40,0x0F,0xB6,0xFF, 0x41,0x3B,0xC7, 0x41,0x0F,0x46,0xFF };
    for (int i = 0; i < 21; i++) if ((g_base + 0x74C52Au)[i] != w[i]) { Log("후퇴 확인 보호: 자리가 예상과 달라 설치 안 함"); return; }
    u8* t = (u8*)VirtualAlloc(0, 256, 0x3000, 0x40); if (!t) return;
    u8* c = t;
    *c++ = 0x4D; *c++ = 0x85; *c++ = 0xD2;            // test r10,r10
    *c++ = 0x74; u8* jz = c++;                         // jz skip
    for (int i = 0; i < 21; i++) *c++ = w[i];
    u8* back = c;
    // 2026-12-24 13:00 고침: 12:30 판은 mov r11,주소 / jmp r11 로 돌아가서 r11(이 반복문의 명부 포인터)을 망가뜨림 -> exe+0x74C510 에서 튕김.
    //   jmp [rip+0] + 8바이트 주소로 돌아감(레지스터 안 건드림)
    *c++ = 0xFF; *c++ = 0x25; *(u32*)c = 0; c += 4; *(u64*)c = (u64)(g_base + 0x74C53Fu); c += 8;
    *jz = (u8)(c - (jz + 1));
    // skip: 레지스터 보존하고 로그 한 줄 (rax/rcx/rdx/r8~r11 저장)
    *c++ = 0x50; *c++ = 0x51; *c++ = 0x52; *c++ = 0x41; *c++ = 0x50; *c++ = 0x41; *c++ = 0x51; *c++ = 0x41; *c++ = 0x52; *c++ = 0x41; *c++ = 0x53;  // 7 push (56)
    *c++ = 0x48; *c++ = 0x83; *c++ = 0xEC; *c++ = 0x28;   // sub rsp,28 -> 정렬(본체 rsp 16배수 + 56 + 40 = 96)
    *c++ = 0x48; *c++ = 0xB8; *(u64*)c = (u64)(void*)&RetreatSkipLog; c += 8; *c++ = 0xFF; *c++ = 0xD0;
    *c++ = 0x48; *c++ = 0x83; *c++ = 0xC4; *c++ = 0x28;
    *c++ = 0x41; *c++ = 0x5B; *c++ = 0x41; *c++ = 0x5A; *c++ = 0x41; *c++ = 0x59; *c++ = 0x41; *c++ = 0x58; *c++ = 0x5A; *c++ = 0x59; *c++ = 0x58;
    *c++ = 0xEB; *c = (u8)(back - (c + 1)); c++;
    if (!PatchJmp(0x74C52Au, w, 21, t, "후퇴 확인 보호")) return;
    g_rtHooked = 1; Log("후퇴 확인 보호: 명부에 없는 영웅 건너뛰기 설치");
}
static void TryHookWrit(void) {
    g_wpHooked = -1;
    static const u8 wA[12] = { 0x48,0x89,0x5C,0x24,0x08, 0x55, 0x56, 0x57, 0x41,0x54, 0x41,0x55 };
    static const u8 wP[22] = { 0x33,0xD2, 0x4C,0x8D,0xAE,0x98,0x48,0x00,0x00, 0x49,0x8B,0xCD, 0xE8,0xDF,0x21,0xE4,0xFF, 0xE9,0xE2,0x00,0x00,0x00 };
    for (int i = 0; i < 12; i++) if ((g_base + 0x4A5470u)[i] != wA[i]) { Log("소집령: 자동 행동 판정 함수가 예상과 달라 설치 안 함"); return; }
    for (int i = 0; i < 22; i++) if ((g_base + 0x768C40u)[i] != wP[i]) { Log("소집령: 무작위 기술 고르기 자리가 예상과 달라 설치 안 함"); return; }
    u8* t = (u8*)VirtualAlloc(0, 512, 0x3000, 0x40); if (!t) return;
    u8* c = t;
    // 스텁 A: push rcx,rdx,r8,r9 / sub rsp,28 / mov rcx,r8 / call WritActPre / add / pop / 원래 12바이트 / jmp 0x4A547C
    u8* sA = c;
    *c++ = 0x51; *c++ = 0x52; *c++ = 0x41; *c++ = 0x50; *c++ = 0x41; *c++ = 0x51; *c++ = 0x48; *c++ = 0x83; *c++ = 0xEC; *c++ = 0x28;
    *c++ = 0x4C; *c++ = 0x89; *c++ = 0xC1;                                  // mov rcx,r8
    *c++ = 0x48; *c++ = 0xB8; *(u64*)c = (u64)(void*)&WritActPre; c += 8; *c++ = 0xFF; *c++ = 0xD0;
    *c++ = 0x48; *c++ = 0x83; *c++ = 0xC4; *c++ = 0x28; *c++ = 0x41; *c++ = 0x59; *c++ = 0x41; *c++ = 0x58; *c++ = 0x5A; *c++ = 0x59;
    for (int i = 0; i < 12; i++) *c++ = wA[i];
    *c++ = 0x49; *c++ = 0xBB; *(u64*)c = (u64)(g_base + 0x4A547Cu); c += 8; *c++ = 0x41; *c++ = 0xFF; *c++ = 0xE3;
    c = (u8*)(((u64)c + 15) & ~15ull);
    // 스텁 P: lea r13,[rsi+4898] / mov rcx,r13 / mov rdx,rbx / sub rsp,20 / call WritPick / add rsp,20 / jmp 0x768D38 (rax = 기술)
    u8* sP = c;
    *c++ = 0x4C; *c++ = 0x8D; *c++ = 0xAE; *(u32*)c = 0x4898; c += 4;
    *c++ = 0x49; *c++ = 0x8B; *c++ = 0xCD;
    *c++ = 0x48; *c++ = 0x8B; *c++ = 0xD3;
    *c++ = 0x48; *c++ = 0x83; *c++ = 0xEC; *c++ = 0x20;
    *c++ = 0x48; *c++ = 0xB8; *(u64*)c = (u64)(void*)&WritPick; c += 8; *c++ = 0xFF; *c++ = 0xD0;
    *c++ = 0x48; *c++ = 0x83; *c++ = 0xC4; *c++ = 0x20;
    *c++ = 0x49; *c++ = 0xBB; *(u64*)c = (u64)(g_base + 0x768D38u); c += 8; *c++ = 0x41; *c++ = 0xFF; *c++ = 0xE3;
    if (!PatchJmp(0x4A5470u, wA, 12, sA, "자동 행동 판정")) return;
    if (!PatchJmp(0x768C40u, wP, 22, sP, "무작위 기술 고르기")) return;
    g_wpHooked = 1;
    Log("소집령: 자동 행동 판정 입구·무작위 기술 고르기 가로챔 (소환 성기사 차례만 기록 지움, 직전 기술 피함)");
}
static void TryHookShovel(void) {
    g_shHooked = -1;
    static const u8 want[13] = { 0x48,0x89,0x5C,0x24,0x10, 0x57, 0x48,0x81,0xEC,0x80,0x00,0x00,0x00 };
    static const u8 nxt[3] = { 0x48,0x8B,0xD9 };
    u8* s = g_base + 0x70FF50u;
    for (int i = 0; i < 3; i++) if (s[13 + i] != nxt[i]) { Log("대장장이의 삽: 장애물 버튼 함수가 예상과 달라 설치 안 함"); return; }
    if (*(u32*)(g_base + 0x70FF63u) != 0x0D88B883u) { Log("대장장이의 삽: 장애물 버튼 함수 안쪽이 예상과 달라 설치 안 함"); return; }
    u8* t = (u8*)VirtualAlloc(0, 512, 0x3000, 0x40); if (!t) return;
    u8* c = t;
    for (int i = 0; i < 13; i++) *c++ = want[i];                       // 원래 앞부분 (스택 모양 같게)
    *c++ = 0x48; *c++ = 0x8B; *c++ = 0xD9;                             // mov rbx,rcx
    *c++ = 0x48; *c++ = 0xB8; *(u64*)c = (u64)(void*)&ShovelDiag; c += 8; *c++ = 0xFF; *c++ = 0xD0;   // call ShovelDiag(rcx=버튼) 2026-12-23 진단
    *c++ = 0x48; *c++ = 0x8B; *c++ = 0xCB;                             // mov rcx,rbx
    *c++ = 0x48; *c++ = 0x8B; *c++ = 0x01;                             // mov rax,[rcx]
    *c++ = 0x83; *c++ = 0xB8; *(u32*)c = 0xD88; c += 4; *c++ = 0x02;   // cmp dword [rax+0xD88],2
    *c++ = 0x74; *c++ = 0x0D;                                          // je +13
    *c++ = 0x49; *c++ = 0xBB; *(u64*)c = (u64)(g_base + 0x710108u); c += 8; *c++ = 0x41; *c++ = 0xFF; *c++ = 0xE3;   // 창 상태가 2 가 아니면 원래 끝으로
    *c++ = 0x48; *c++ = 0x8B; *c++ = 0xCB;                             // mov rcx,rbx
    *c++ = 0x48; *c++ = 0xB8; *(u64*)c = (u64)(void*)&ShovelOk; c += 8; *c++ = 0xFF; *c++ = 0xD0;   // call ShovelOk
    *c++ = 0x85; *c++ = 0xC0;                                          // test eax,eax
    *c++ = 0x75; *c++ = 0x10;                                          // jnz +16
    // 2026-12-18 21:20 고침: ShovelOk(C 함수)가 rcx 를 망가뜨림. 원래 코드 0x70FF77/0x70FF7B 가 rcx(버튼)로 삽 개수를 세므로
    //   rcx 를 되돌리지 않으면 엉뚱한 아이템 개수(0)를 세서 삽이 있어도 '삽 없음' 확인창이 뜸 (장신구 없을 때만)
    *c++ = 0x48; *c++ = 0x8B; *c++ = 0xCB;                             // mov rcx,rbx
    *c++ = 0x49; *c++ = 0xBB; *(u64*)c = (u64)(g_base + 0x70FF70u); c += 8; *c++ = 0x41; *c++ = 0xFF; *c++ = 0xE3;   // 원래대로 (삽 개수 확인부터)
    *c++ = 0x49; *c++ = 0xBB; *(u64*)c = (u64)(g_base + 0x70FFE7u); c += 8; *c++ = 0x41; *c++ = 0xFF; *c++ = 0xE3;   // 삽 빼기 건너뛰고 치우기
    if (!PatchJmp(0x70FF50u, want, 13, t, "장애물 치우기 버튼")) return;
    g_shHooked = 1;
    {   // 장애물 손으로 치우기 버튼 exe+0x714770
        static const u8 wH[13] = { 0x48,0x89,0x5C,0x24,0x10,0x57,0x48,0x83,0xEC,0x70,0x48,0x8B,0xF9 };
        u8* hs = g_base + 0x714770u; int ok = 1;
        for (int i = 0; i < 13; i++) if (hs[i] != wH[i]) ok = 0;
        if (!ok) Log("대장장이의 삽: 장애물 손 버튼 함수가 예상과 달라 설치 안 함");
        else {
            u8* c2 = t + 0x100; c = c2;   // 같은 메모리 뒤쪽 (VirtualAlloc 은 한 페이지)
            *c++ = 0x51; *c++ = 0x52; *c++ = 0x48; *c++ = 0x83; *c++ = 0xEC; *c++ = 0x28;
            *c++ = 0x48; *c++ = 0xB8; *(u64*)c = (u64)(void*)&ShovelHand; c += 8; *c++ = 0xFF; *c++ = 0xD0;
            *c++ = 0x48; *c++ = 0x83; *c++ = 0xC4; *c++ = 0x28; *c++ = 0x5A; *c++ = 0x59;
            *c++ = 0x85; *c++ = 0xC0; *c++ = 0x74; *c++ = 0x01; *c++ = 0xC3;
            for (int i = 0; i < 13; i++) *c++ = wH[i];
            *c++ = 0x49; *c++ = 0xBB; *(u64*)c = (u64)(hs + 13); c += 8; *c++ = 0x41; *c++ = 0xFF; *c++ = 0xE3;
            if (PatchJmp(0x714770u, wH, 13, c2, "장애물 손 버튼")) Log("대장장이의 삽: 장애물 손으로 치우기 버튼 가로챔 (장착 영웅이면 패널티 없이)");
        }
    }
    Log("대장장이의 삽: 장애물 치우기 버튼 가로챔 (장신구가 있으면 삽 대신)");
}

// 2026-12-17 16:05 사용자: 원작 성녀 파일(heroes\vestal\vestal.info.darkest)을 통째로 덮지 말고 DLL 로.
//   기벽 '은총의 여운'(hb_divine_mend): 성녀 '신성한 은총'(divine_grace) 모든 단계 효과 목록 끝에 "HB Quirk Divine Mend HoT" 를 붙임
//   (예전 파일과 같은 결과. 버프 HBQ_MEND_HOT 는 기벽 보유자에게만 걸리는 규칙).
//   기술(0x510) +0x3C8/+0x3D0/+0x3D8 = Effect* 벡터 (원작 기술 읽기 exe+0x488689: 끝에 붙이고 꽉 차면 exe+0x239AA0 으로 늘림)
//   직업 = 영웅+0x1320, +0x48 직업 이름, +0xBD0 기술 목록. 영웅은 원정대(원정+0x8) 와 영지 명부(캠페인+0x20, 항목+8) 에서 찾음.
typedef void* (*VecGrowFn)(void* vec, void* where, void* val);
static u8* g_vsCls[4]; static int g_vsN, g_vsLog;
static void VestalPatchCls(u8* cls) {
    for (int i = 0; i < g_vsN; i++) if (g_vsCls[i] == cls) return;
    if (g_vsN >= 4) return;
    g_vsCls[g_vsN++] = cls;
    void* eff = FE("HB Quirk Divine Mend HoT");
    if (!eff) { Log("성녀 은총의 여운: 효과 'HB Quirk Divine Mend HoT' 를 못 찾음 (붙이지 않음)"); return; }
    if (!Readable(cls, 0xBE0)) return;
    u8* lb = *(u8**)(cls + 0xBD0); u8* le = *(u8**)(cls + 0xBD8);
    if (!lb || le <= lb || (u64)(le - lb) > 0x18 * 64 || !Readable(lb, (SIZE_T)(le - lb))) return;
    int added = 0, had = 0;
    for (u8* L = lb; L < le; L += 0x18) {
        u8* sb = *(u8**)L; u8* se = *(u8**)(L + 8);
        if (!sb || se <= sb || (u64)(se - sb) > 0x510 * 16) continue;
        for (u8* sk = sb; sk + 0x510 <= se; sk += 0x510) {
            if (!IsSkillPtr(sk) || !s_eq64((char*)sk + 8, "divine_grace")) continue;
            void*** v = (void***)(sk + 0x3C8);
            void** b = v[0]; void** e = v[1]; void** cap = v[2];
            if (e < b || (b && !Readable(b, (SIZE_T)((u8*)e - (u8*)b))) || e - b > 64) continue;
            int dup = 0; for (void** q = b; q < e; q++) if (*q == eff) dup = 1;
            if (dup) { had++; continue; }
            if (e && e < cap) { *e = eff; v[1] = e + 1; }
            else { void* val = eff; ((VecGrowFn)(g_base + 0x239AA0u))(sk + 0x3C8, e, &val); }
            added++;
        }
    }
    char m[160]; char* q = addStr(m, "성녀 은총의 여운: 신성한 은총 단계 "); q = addNum(q, added); q = addStr(q, "개에 효과 붙임 (이미 있음 "); q = addNum(q, had); q = addStr(q, ")"); *q = 0; Log(m);
}
static void VestalCheckHero(u8* h) {
    if (!IsHero(h)) return;
    u8* cls = *(u8**)(h + OFF_HERO_CLS);
    if (!cls || !Readable(cls, 0x90)) return;
    if (s_eq64((char*)cls + 0x48, "vestal")) VestalPatchCls(cls);
}
static void VestalFrame(void) {   // GloveFrame(15프레임마다) 안에서 -> 약 1초마다
    static int cd; if (++cd < 4) return; cd = 0;
    if (g_vsN > 0) return;   // 직업 정의는 게임 내내 하나 -> 한 번 붙이면 끝
    // 2026-12-25 02:36 영지 불러오다 튕김: 게임의 불러오기 스레드가 영웅 직업 기술을 읽는 그 순간 여기서 효과 목록을 늘려(옛 버퍼 해제)
    //   그 스레드가 풀린 메모리를 읽음(ucrtbase+0x33D60, 스택 exe+0x45A1A1/0x238720...). 영지가 다 불러와진 뒤(영지 골드가 약 12초 이상 계속 읽힘)에만 붙임.
    static int stable;
    if (EstateGold() < 0) { stable = 0; return; }
    if (stable < 3) { stable++; return; }
    void** e; void** b = Heroes(&e);
    if (b) for (void** p = b; p < e; p++) VestalCheckHero((u8*)*p);
    if (g_vsN > 0) return;
    u8* c = *(u8**)(g_base + RVA_CAMPAIGN); if (!c || !Readable(c + 0x20, 16)) return;
    u8** rb = *(u8***)(c + 0x20); u8** re = *(u8***)(c + 0x28);
    if (!rb || re < rb || re - rb > 4096 || !Readable(rb, (SIZE_T)((u8*)re - (u8*)rb))) return;
    for (u8** p = rb; p < re && g_vsN == 0; p++) if (*p && Readable(*p, 0x10)) VestalCheckHero(*p + 8);
}

// 2026-12-17 20:58 사용자: 노란옷의 왕 '그딴 잔재주가 통할 것 같느냐'가 조련사 회피 버프에도 안 나옴
//   -> 영웅이 회피 버프나 보호(guard) 기술을 쓰면 바로 알아채게. 효과 적용 가로채기 대신 '기술 자체'에 표식 효과를 붙임.
//   왕 전투 중(영웅 능력치 합 [영웅+0xB70+82*4] = HB_KING_EYE > 0.005)에만, 원정대 영웅 직업의 기술 중
//   아래 원작 효과(회피 +, guard)를 가진 기술의 모든 단계 효과 목록 끝에 "HB King Trick Sense"(시전자 표식) 를 붙이고,
//   왕 전투가 끝나면(표식 버프 없음) 다시 뺌.
static const char* kKtDodge[] = {
    "Dodge 1",
    "Dodge 2",
    "Dodge 3",
    "Dodge 4",
    "Dodge 5",
    "Guard 1",
    "Antiq Cower 1",
    "Antiq Cower 2",
    "Antiq Cower 3",
    "Antiq Cower 4",
    "Antiq Cower 5",
    "Antiq Dodge 1",
    "Antiq Dodge 2",
    "Antiq Dodge 3",
    "Antiq Dodge 4",
    "Antiq Dodge 5",
    "Antiq ProtectMe Guard",
    "Antiq DefBuff 1",
    "Antiq DefBuff 2",
    "Antiq DefBuff 3",
    "Antiq DefBuff 4",
    "Antiq DefBuff 5",
    "GR Dodge 1",
    "GR Dodge 2",
    "GR Dodge 3",
    "GR Dodge 4",
    "GR Dodge 5",
    "Shadow Blood 1",
    "Shadow Blood 2",
    "Shadow Blood 3",
    "Shadow Blood 4",
    "Shadow Blood 5",
    "HM Guard 1",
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
    "MAA Guard 1",
    "Bolster 1",
    "Bolster 2",
    "Bolster 3",
    "Bolster 4",
    "Bolster 5",
    "Snake Guard 1"
};
#define KT_N (int)(sizeof(kKtDodge)/sizeof(kKtDodge[0]))
static void* g_ktSet[KT_N]; static void* g_ktSense; static int g_ktLooked, g_ktLog;
static u8* g_ktCls[8]; static int g_ktClsN;
static int KtIsDodge(void* e) { for (int i = 0; i < KT_N; i++) if (g_ktSet[i] && g_ktSet[i] == e) return 1; return 0; }
static int KtPatchCls(u8* cls, int add) {
    if (!Readable(cls, 0xBE0)) return 0;
    u8* lb = *(u8**)(cls + 0xBD0); u8* le = *(u8**)(cls + 0xBD8);
    if (!lb || le <= lb || (u64)(le - lb) > 0x18 * 64 || !Readable(lb, (SIZE_T)(le - lb))) return 0;
    int n = 0;
    for (u8* L = lb; L < le; L += 0x18) {
        u8* sb = *(u8**)L; u8* se = *(u8**)(L + 8);
        if (!sb || se <= sb || (u64)(se - sb) > 0x510 * 16) continue;
        for (u8* sk = sb; sk + 0x510 <= se; sk += 0x510) {
            if (!IsSkillPtr(sk)) continue;
            void*** v = (void***)(sk + 0x3C8);
            void** b = v[0]; void** e = v[1]; void** cap = v[2];
            if (!b || e < b || e - b > 64 || !Readable(b, (SIZE_T)((u8*)e - (u8*)b))) continue;
            if (add) {
                int has = 0, dodge = 0;
                for (void** q = b; q < e; q++) { if (*q == g_ktSense) has = 1; else if (KtIsDodge(*q)) dodge = 1; }
                if (!dodge || has) continue;
                if (e < cap) { *e = g_ktSense; v[1] = e + 1; }
                else { void* val = g_ktSense; ((VecGrowFn)(g_base + 0x239AA0u))(sk + 0x3C8, e, &val); }
                n++;
            } else {
                void** w = b; int rm = 0;
                for (void** q = b; q < e; q++) { if (*q == g_ktSense) { rm++; continue; } *w++ = *q; }
                if (rm) { for (void** q = w; q < e; q++) *q = 0; v[1] = w; n++; }
            }
        }
    }
    return n;
}


// 12-25 12:20 0.00123 은 메모리에 16개 이상 흔함 -> 두뇌 표식 값을 0.000731957 로 바꿈.
// 12-25 12:10 문자열 옆 찾기 실패(로그 '못 찾음') -> 문자열 상관없이 쓰기 가능한 메모리 전체에서 0.00123 값(float 또는 double)을 모두 찾아 바꿈.
static void* g_ktDesP[16]; static u8 g_ktDesD[16]; static int g_ktDesN; static int g_ktScanned, g_ktOn;
static int KtNear(double v) { return v > 0.00073195 && v < 0.00073196; }
static void KtFindDesire(void) {
    g_ktDesN = 0; u8* a = (u8*)0x10000; MBI_ m; int regions = 0, nf = 0, nd = 0;
    while ((u64)a < 0x7FFFFFFF0000ull && VirtualQuery(a, &m, sizeof(m))) {
        u8* rb = (u8*)m.base; SIZE_T rs = m.size;
        if (m.state == 0x1000 && (m.prot == 0x04 || m.prot == 0x40 || m.prot == 0x08) && !(m.prot & 0x100) && rs < (SIZE_T)1024 * 1024 * 1024) {
            regions++;
            for (SIZE_T k = 0; k + 8 <= rs && g_ktDesN < 16; k += 4) {
                float f = *(float*)(rb + k);
                if (f == 0.000731957f) { g_ktDesP[g_ktDesN] = rb + k; g_ktDesD[g_ktDesN++] = 0; nf++; continue; }
                if ((k & 7) == 0 && *(double*)(rb + k) == 0.000731957) { g_ktDesP[g_ktDesN] = rb + k; g_ktDesD[g_ktDesN++] = 1; nd++; k += 4; }
            }
        }
        a = rb + rs; if (!rs) break;
    }
    if (g_ktLog < 80) { g_ktLog++; char msg[200]; char* q = addStr(msg, "왕 잔재주: 0.000731957 값 float "); q = addNum(q, nf); q = addStr(q, "개, double "); q = addNum(q, nd); q = addStr(q, "개 찾음 (메모리 구역 "); q = addNum(q, regions); q = addStr(q, ")"); *q = 0; Log(msg); }
}
static void KtSet(int on) {
    int ok = 0;
    if (g_ktDesN > 6) { if (g_ktLog < 80) { g_ktLog++; Log("왕 잔재주: 표식 값이 너무 많아(6개 초과) 안전상 안 바꿈"); } return; }
    for (int i = 0; i < g_ktDesN; i++) {
        void* p = g_ktDesP[i]; if (!Readable(p, 8)) continue;
        if (g_ktDesD[i]) { double* d = (double*)p; if (KtNear(*d) || *d == 100000.0) { *d = on ? 100000.0 : 0.000731957; ok++; } }
        else { float* f = (float*)p; if (KtNear(*f) || *f == 100000.0f) { *f = on ? 100000.0f : 0.000731957f; ok++; } }
    }
    g_ktOn = on && ok;
    if (g_ktLog < 80) { g_ktLog++; char m[120]; char* q = addStr(m, on ? "왕 잔재주 신호 켬: 값 " : "왕 잔재주 신호 끔: 값 "); q = addNum(q, ok); q = addStr(q, "개 바꿈"); *q = 0; Log(m); }
}
static void KtSignal(void* hero, const char* why) {
    (void)hero; if (g_ktOn) return;
    if (g_ktDesN == 0 && g_ktScanned < 3) { g_ktScanned++; KtFindDesire(); }
    if (!g_ktDesN) return;
    if (g_ktLog < 80) { g_ktLog++; char m[200]; char* q = addStr(m, "왕 전투: 영웅이 회피/보호 기술 ("); q = addStr(q, why); q = addStr(q, ") -> 왕 다음 차례에 잔재주"); *q = 0; Log(m); }
    KtSet(1);
}
static void KtRestore(const char* why) {
    if (!g_ktOn) return;
    if (g_ktLog < 80) { g_ktLog++; char m[160]; char* q = addStr(m, "왕 잔재주 신호 되돌림 ("); q = addStr(q, why); q = addStr(q, ")"); *q = 0; Log(m); }
    KtSet(0);
}
static void KingTrickFrame(void) {
    // 2026-12-21: 게임 시작 직후엔 효과 목록이 아직 없어 0개로 끝나던 것 -> 찾을 때까지 다시 시도 (약 1초마다)
    if (!g_ktLooked) {
        static int cd2, tries; if (++cd2 < 4) return; cd2 = 0;
        int f = 0;
        for (int i = 0; i < KT_N; i++) { g_ktSet[i] = FE(kKtDodge[i]); if (g_ktSet[i]) f++; }
        g_ktSense = FE("HB King Trick Sense");
        tries++;
        if (f > 0 && g_ktSense) g_ktLooked = 1;
        if (g_ktLooked || tries == 1 || tries % 300 == 0) {
            char m[160]; char* q = addStr(m, "왕 잔재주 감지: 회피/보호 효과 "); q = addNum(q, f); q = addStr(q, "개, 표식 효과 ");
            q = addStr(q, g_ktSense ? "있음" : "없음"); q = addStr(q, g_ktLooked ? " -> 준비 완료" : " -> 나중에 다시 찾음"); *q = 0; Log(m);
        }
        if (!g_ktLooked) return;
    }
    if (!g_ktSense) return;
    void** e; void** b = Heroes(&e);
    int king = 0;
    if (b) for (void** p = b; p < e; p++) if (IsHero(*p)) { float eye = *(float*)((u8*)*p + 0xB70u + 82u * 4u); if (eye > 0.005f && eye < 100.0f) king = 1; }
    // 2026-12-25 11:00 사용자: 조련사 단일 회피 버프에도 잔재주 반응 없음. 로그에 '왕 전투:' 가 한 번도 없음 = 위 눈 능력치로 왕 전투를 못 알아봄.
    //   전투 몬스터 직업 id(몬스터+0x1468 -> +8)가 hb_king 으로 시작하면 왕 전투로 봄.
    if (!king && b) {
        void** me; void** mb = Monsters(&me);
        if (mb) for (void** p = mb; p < me; p++) {
            u8* m = (u8*)*p; if (!m || !Readable(m, 0x1470)) continue;
            u8* cls = *(u8**)(m + 0x1468); if (!cls || !Readable(cls, 0x20)) continue;
            if (StrEqN((const char*)cls + 8, "hb_king", 7)) { king = 1; break; }
        }
    }
    if (king && !g_ktKing && g_ktDesN == 0 && g_ktScanned < 3) { g_ktScanned++; KtFindDesire(); }   // 전투 시작 때 미리 찾아 둠
    if (king) {
        // 2026-12-25 12:00 사용자: 화상 신호는 싫음(다른 화상과 섞임) -> 성문대장처럼 조건이 되면 왕이 바로 그 기술을 고르게.
        //   두뇌 hb_king_A 의 잔재주 욕구를 specific_skill(기본 0.00123 = 사실상 안 씀)로 바꾸고, 영웅이 회피/보호 기술을 쓰면
        //   그 값을 메모리에서 100000 으로 올림 -> 왕 다음 차례에 잔재주. 왕이 쓰면(HB King Trick Stress) 또는 전투 끝나면 되돌림.
        //   신호: 효과 적용 가로채기에서 회피/보호 효과를 영웅이 걸 때, 또는 영웅 현재 기술(+0x8E0)이 회피/보호 기술로 바뀔 때.
        static void* s_ktPrevSk[8]; static void* s_ktPrevH[8];
        int hi = 0;
        for (void** p = b; p < e && hi < 8; p++, hi++) {
            if (!IsHero(*p)) continue;
            u8* sk = *(u8**)((u8*)*p + 0x8E0);
            if (s_ktPrevH[hi] == *p && sk != s_ktPrevSk[hi] && IsSkillPtr(sk)) {
                void*** v = (void***)(sk + 0x3C8); void** vb = v[0]; void** ve = v[1]; int dz = 0;
                if (vb && ve > vb && ve - vb <= 64 && Readable(vb, (SIZE_T)((u8*)ve - (u8*)vb))) for (void** q = vb; q < ve; q++) if (KtIsDodge(*q)) dz = 1;
                if (dz) KtSignal(*p, (char*)sk + 8);
            }
            s_ktPrevH[hi] = *p; s_ktPrevSk[hi] = sk;
        }
        for (void** p = b; p < e; p++) {
            if (!IsHero(*p)) continue;
            u8* cls = *(u8**)((u8*)*p + OFF_HERO_CLS); if (!cls) continue;
            int seen = 0; for (int i = 0; i < g_ktClsN; i++) if (g_ktCls[i] == cls) seen = 1;
            if (seen || g_ktClsN >= 8) continue;
            g_ktCls[g_ktClsN++] = cls;
            int n = 0;   // 12-25 12:00 기술에 화상 표식 붙이기 그만 (예전 판이 붙인 게 남아 있으면 아래 '전투 끝'에서 뗌)
            if (g_ktLog < 60) { g_ktLog++; char m[160]; char* q = addStr(m, "왕 전투: "); q = addStr(q, Readable(cls + 0x48, 8) ? (char*)cls + 0x48 : "?"); q = addStr(q, " 감시 시작"); (void)n; *q = 0; Log(m); }
        }
    }
    if (!king && g_ktKing) KtRestore("왕 전투 끝");
    g_ktKing = king;
    if (!king && g_ktClsN > 0) {
        int n = 0; for (int i = 0; i < g_ktClsN; i++) n += KtPatchCls(g_ktCls[i], 0);
        g_ktClsN = 0;
        if (g_ktLog < 60) { g_ktLog++; char m[100]; char* q = addStr(m, "왕 전투 끝: 표식 뗌 "); q = addNum(q, n); q = addStr(q, "개"); *q = 0; Log(m); }
    }
}
static int g_glvLog; static u8* g_glvTok;
static void GloveFrame(void) {
    static int cd; if (++cd < 15) return; cd = 0;
    if (g_cuHooked == 0) TryHookCurioUse();
    if (g_shHooked == 0) TryHookShovel();
    if (g_wpHooked == 0) TryHookWrit();
    if (g_rgHooked == 0) TryHookResults();
    if (g_rtHooked == 0) TryHookRetreatChk();
    VestalFrame();
    KingTrickFrame();
    if (!(g_ruCnt > 0 && g_frameNo - g_ruLast < 120)) { g_glvTok = 0; return; }
    g_arrInsTown = 0;   // 원정을 다녀오면 다음 영지 방문부터 대장장이
    u8* r = *(u8**)(g_base + RVA_RAID);
    if (!r || !Readable(r, 0x5400)) return;
    u8* inv = r + 0x218; u8** ib = (u8**)(inv + 8);
    if (!Readable(ib, 16) || !ib[0] || ib[1] <= ib[0] || (u64)(ib[1] - ib[0]) % 0x5A8 || (u64)(ib[1] - ib[0]) > 0x5A8 * 64) return;
    u32 hT = HashStr("hb_tk_smith_token"), hG = HashStr("hb_tk_lost_glove");
    u8* tok = 0; u8* glv = 0;
    for (u8* it = ib[0]; it < ib[1]; it += 0x5A8) {
        if (*(int*)it <= 0) continue;
        u32 h = *(u32*)(it + 0x88);
        if (h == hT && !tok) tok = it; else if (h == hG && !glv) glv = it;
    }
    if (tok && tok != g_glvTok) {   // 새로 들어온 증표
        g_glvTok = tok;
        if (glv) { InvDropItem(inv, glv); if (g_glvLog++ < 20) Log("장갑 전달: 증표가 들어왔는데 가방에 장갑이 남아 있어 뺌"); }
        else if (g_glvLog++ < 20) Log("장갑 전달: 증표 들어옴 (장갑은 게임이 가져감)");
        SmithArrivalMark(1);
    }
    if (!tok) g_glvTok = 0;
}

#include "hb_relicui.c"   // 2026-12-16 대장간 특수 아이템 NPC 창
__declspec(dllexport) void DDPLUG_OnFrame(void* window) {
    if (!g_tried) Init();
    if (!g_ok) return;
    g_frames++;
    Frame();
    if (g_frames >= 300) RelicUiFrame(window);
}
__declspec(dllexport) int DDPLUG_OnEvent(void* ev) { if (ev && *(u32*)ev == 0x100) g_quitting = 1; if (!g_ok) return 0; return RelicUiEvent(ev); }
__declspec(dllexport) void DDPLUG_OnContextDestroyed(void* ctx) { (void)ctx; }

BOOL WINAPI DllMainCRTStartup(void* h, DWORD reason, void* r) {
    (void)r;
    if (reason == 1) {
        DisableThreadLibraryCalls(h);
        GetModuleFileNameW(h, g_dir, 500);
        { int k = 0; while (g_dir[k]) k++; while (k && g_dir[k - 1] != '\\') k--; g_dir[k] = 0; }
        GetModuleFileNameW(0, g_log, 500);
        int n = 0; while (g_log[n]) n++;
        while (n && g_log[n - 1] != '\\') n--;
        const char* f = "hb_trinkets.log"; for (int i = 0; f[i]; i++) g_log[n++] = (u16)f[i];
        g_log[n] = 0;
        CleanupOldFiles();     // 2026-12-22 옛 파일 정리 (게임이 파일을 읽기 전에)
        InstallCometSplit();   // 2026-12-22 게임이 덮개 그림을 읽기 전에 (DLL 불릴 때) 설치
    }
    return 1;
}
