// 흐릿한 경계선 - '철벽' 플러그인 (hb_ironwall.dll)
// 위치: mods\HazyBorder\dd_plugins\hb_ironwall.dll (SDL2.dll 플러그인 로더가 자동으로 불러옴)
// 설정: 같은 폴더 hb_ironwall.txt  — 철벽 몬스터 클래스 id 한 줄에 하나 (예: hb_gate)
// 로그: DarkestDungeon\_windows\win64\hb_ironwall.log
//
// 철벽 효과 (전투 중 몬스터 쪽에 철벽 몬스터가 있을 때만)
//  1) 철벽 몬스터는 항상 몬스터 줄의 맨 끝(4열)에 선다. 밀치기·당기기·자리바꾸기로 움직이지 않음
//  2) 다른 몬스터는 어떤 이동이든 철벽 앞 칸(최대 3열)까지만 갈 수 있음
//  ※ 이동저항 500% 는 철벽 몬스터 info 파일 stats 의 .move_resist 500% 로 줌 (데이터 쪽)
//  ※ 다키스트 던전은 열 사이 빈칸을 만들지 않으므로, 앞쪽 몬스터 수가 줄면 철벽도 '맨 끝' 열로 당겨짐
//     → 4열 유지는 빈 열 더미(시체처럼 .can_be_summon_rank True)로 칸을 채워서 함
//
// 원리: 몬스터·영웅 줄 재정렬 함수 Party rerank (exe+0x5B0630, MonstersRerank 가 부름) 앞을 가로챔
//   인자: rcx=Battle*, rdx=vector<Actor*>* (몬스터 줄이면 Battle+0x38)
//   Actor+0x1088 = 지금 차지한 열 비트(1=1열,2=2열,4=3열,8=4열), Actor+0x108C = 가려는 열 비트(이동 예약)
//   몬스터 클래스 = Monster+0x1468, 클래스 크기(칸 수) = 클래스+0xD8, 클래스 id(폴더 이름) = 클래스+0x48 (char[])
//   원래 함수 앞에서: 철벽을 줄 맨 끝으로 옮기고, 철벽의 이동 예약은 지우고,
//   다른 몬스터의 이동 예약이 철벽 자리에 닿으면 바로 앞 칸으로 잘라 냄
//
// Darkest.exe 빌드(타임스탬프 0x6AE4C882)가 다르거나 함수 첫 바이트가 다르면 아무 것도 바꾸지 않음.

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
IMP BOOL  WINAPI ReadFile(HANDLE, void*, DWORD, DWORD*, void*);
IMP BOOL  WINAPI WriteFile(HANDLE, const void*, DWORD, DWORD*, void*);
IMP BOOL  WINAPI CloseHandle(HANDLE);
IMP void  WINAPI GetLocalTime(SYSTEMTIME_*);

#define EXE_STAMP     0x6AE4C882u
#define RVA_RERANK    0x5B0630u      // Party rerank
#define PROLOGUE_LEN  15             // mov rax,rsp / push rbp,rbx,rsi,rdi,r12,r13,r14,r15
#define OFF_RANK      0x1088u
#define OFF_PENDING   0x108Cu
#define OFF_MCLASS    0x1468u
#define OFF_CSIZE     0xD8u
#define OFF_CID       0x48u
static const u8 kPrologue[PROLOGUE_LEN] = { 0x48,0x8B,0xC4, 0x55, 0x53, 0x56, 0x57, 0x41,0x54, 0x41,0x55, 0x41,0x56, 0x41,0x57 };

typedef u8 (*RerankFn)(void* battle, void* vec, float a, float b, void* timeline, float c, u8 d, u8 e);

static u8* g_base; static int g_tried, g_ready, g_logged;
static u16 g_log[520], g_cfg[520];
static RerankFn g_tramp;
#define MAXIDS 8
static char g_ids[MAXIDS][64]; static int g_nids;

int _fltused = 0;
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
static char* addHex(char* p, u64 v) {
    *p++ = '0'; *p++ = 'x'; int k = 60; while (k > 0 && !((v >> k) & 0xF)) k -= 4;
    for (; k >= 0; k -= 4) *p++ = "0123456789ABCDEF"[(v >> k) & 0xF]; return p;
}
static char* addId(char* p, const char* s) { for (int i = 0; i < 48 && s[i]; i++) *p++ = (s[i] >= 32 && s[i] < 127) ? s[i] : '?'; return p; }

static void LoadConfig(void) {
    HANDLE h = CreateFileW(g_cfg, 0x80000000 /*GENERIC_READ*/, 1, 0, 3 /*OPEN_EXISTING*/, 0, 0);
    if (h == (HANDLE)(long long)-1) { memcpy(g_ids[0], "hb_gate", 8); g_nids = 1; Log("설정 파일 없음 → 기본 철벽 id: hb_gate"); return; }
    char buf[1024]; DWORD r = 0; ReadFile(h, buf, sizeof buf - 1, &r, 0); CloseHandle(h); buf[r] = 0;
    int i = 0;
    while (buf[i] && g_nids < MAXIDS) {
        while (buf[i] == '\r' || buf[i] == '\n' || buf[i] == ' ' || buf[i] == '\t') i++;
        if (!buf[i]) break;
        if (buf[i] == '#') { while (buf[i] && buf[i] != '\n') i++; continue; }
        int k = 0; while (buf[i] && buf[i] != '\r' && buf[i] != '\n' && buf[i] != ' ' && buf[i] != '\t' && k < 63) g_ids[g_nids][k++] = buf[i++];
        g_ids[g_nids][k] = 0; if (k) g_nids++;
        while (buf[i] && buf[i] != '\n') i++;
    }
    char m[600]; char* p = addStr(m, "철벽 몬스터 id: ");
    for (int k = 0; k < g_nids; k++) { if (k) p = addStr(p, ", "); p = addStr(p, g_ids[k]); }
    *p = 0; Log(m);
}

static void* ClassOf(void* a) { return *(void**)((u8*)a + OFF_MCLASS); }
static u32 SizeOf(void* a) { void* c = ClassOf(a); if (!c) return 1; u32 s = *(u32*)((u8*)c + OFF_CSIZE); return (s >= 1 && s <= 4) ? s : 1; }
static int IsIronWall(void* a) {
    void* c = ClassOf(a); if (!c) return 0;
    const char* id = (const char*)c + OFF_CID;
    for (int k = 0; k < g_nids; k++) {
        const char* w = g_ids[k]; int i = 0;
        while (w[i] && id[i] == w[i]) i++;
        if (!w[i] && id[i] == 0) return 1;
    }
    return 0;
}
static u32 MaskAt(u32 start, u32 size) { u32 m = 0; for (u32 i = 0; i < size; i++) m |= 1u << (start + i); return m; }
static u32 Bsf(u32 v) { u32 i = 0; while (!(v & 1)) { v >>= 1; i++; } return i; }

static u8 Hook(void* battle, void* vec, float a, float b, void* tl, float c, u8 d, u8 e) {
    if (battle && vec == (u8*)battle + 0x38) {
        void** beg = *(void***)vec; void** end = *(void***)((u8*)vec + 8);
        long long n = end - beg;
        if (beg && n > 0 && n <= 8) {
            long long wi = -1;
            for (long long i = 0; i < n; i++) if (beg[i] && IsIronWall(beg[i])) { wi = i; break; }
            if (wi >= 0) {
                void* w = beg[wi];
                // 철벽을 줄 맨 끝으로 (나머지 순서는 그대로)
                for (long long i = wi; i < n - 1; i++) beg[i] = beg[i + 1];
                beg[n - 1] = w;
                u32 total = 0; for (long long i = 0; i < n; i++) if (beg[i]) total += SizeOf(beg[i]);
                u32 wsz = SizeOf(w), top = total > wsz ? total - wsz : 0;
                u32* wp = (u32*)((u8*)w + OFF_PENDING);
                if (*wp) {
                    if (g_logged < 60) { g_logged++; char m[200]; char* p = addStr(m, "철벽: 철벽 이동 막음 (가려던 열 비트 "); p = addHex(p, *wp); p = addStr(p, ")"); *p = 0; Log(m); }
                    *wp = 0;
                }
                for (long long i = 0; i < n - 1; i++) {
                    void* x = beg[i]; if (!x) continue;
                    u32* pp = (u32*)((u8*)x + OFF_PENDING);
                    u32 pm = *pp; if (!pm) continue;
                    u32 sz = SizeOf(x), st = Bsf(pm);
                    if (st + sz > top) {
                        u32 ns = top >= sz ? top - sz : 0, nm = MaskAt(ns, sz);
                        if (g_logged < 60) {
                            g_logged++; char m[300]; char* p = addStr(m, "철벽: ");
                            p = addId(p, (const char*)ClassOf(x) + OFF_CID);
                            p = addStr(p, " 이동을 "); p = addNum(p, st + 1); p = addStr(p, "열 → "); p = addNum(p, ns + 1); p = addStr(p, "열로 제한");
                            *p = 0; Log(m);
                        }
                        *pp = nm;
                    }
                }
            }
        }
    }
    return g_tramp(battle, vec, a, b, tl, c, d, e);
}

static void Init(void) {
    g_tried = 1;
    g_base = (u8*)GetModuleHandleW(0);
    u32 lfanew = *(u32*)(g_base + 0x3C);
    u32 stamp = *(u32*)(g_base + lfanew + 8);
    Log("철벽 플러그인 시작");
    if (stamp != EXE_STAMP) { char m[80]; char* p = addStr(m, "Darkest.exe 빌드가 달라 꺼짐, stamp="); p = addHex(p, stamp); *p = 0; Log(m); return; }
    LoadConfig();
    u8* t = g_base + RVA_RERANK;
    for (int i = 0; i < PROLOGUE_LEN; i++) if (t[i] != kPrologue[i]) { Log("열 재정렬 함수 첫 바이트가 예상과 달라 설치 안 함"); return; }
    u8* tr = (u8*)VirtualAlloc(0, 64, 0x3000 /*COMMIT|RESERVE*/, 0x40 /*EXECUTE_READWRITE*/);
    if (!tr) { Log("트램펄린 메모리 실패"); return; }
    memcpy(tr, t, PROLOGUE_LEN);
    tr[PROLOGUE_LEN] = 0xFF; tr[PROLOGUE_LEN + 1] = 0x25; *(u32*)(tr + PROLOGUE_LEN + 2) = 0;
    *(u64*)(tr + PROLOGUE_LEN + 6) = (u64)(t + PROLOGUE_LEN);
    g_tramp = (RerankFn)(void*)tr;
    DWORD old;
    if (!VirtualProtect(t, PROLOGUE_LEN, 0x40, &old)) { Log("코드 쓰기 권한 실패"); return; }
    u8 patch[PROLOGUE_LEN]; patch[0] = 0xFF; patch[1] = 0x25; *(u32*)(patch + 2) = 0; *(u64*)(patch + 6) = (u64)(void*)&Hook;
    for (int i = 14; i < PROLOGUE_LEN; i++) patch[i] = 0x90;
    memcpy(t, patch, PROLOGUE_LEN);
    VirtualProtect(t, PROLOGUE_LEN, old, &old);
    FlushInstructionCache(GetCurrentProcess(), t, PROLOGUE_LEN);
    g_ready = 1;
    Log("준비 완료 (철벽 몬스터는 맨 끝 열 고정, 다른 몬스터는 그 앞 칸까지만 이동)");
}

__declspec(dllexport) void DDPLUG_OnFrame(void* window) { (void)window; if (!g_tried) Init(); }
__declspec(dllexport) int DDPLUG_OnEvent(void* ev) { (void)ev; return 0; }
__declspec(dllexport) void DDPLUG_OnContextDestroyed(void* ctx) { (void)ctx; }

static void SetPath(u16* dst, void* mod, const char* file) {
    GetModuleFileNameW(mod, dst, 500);
    int n = 0; while (dst[n]) n++;
    while (n && dst[n - 1] != '\\') n--;
    for (int i = 0; file[i]; i++) dst[n++] = (u16)file[i];
    dst[n] = 0;
}
BOOL WINAPI DllMainCRTStartup(void* h, DWORD reason, void* r) {
    (void)r;
    if (reason == 1) {
        DisableThreadLibraryCalls(h);
        SetPath(g_log, 0, "hb_ironwall.log");      // 게임 exe 폴더
        SetPath(g_cfg, h, "hb_ironwall.txt");      // 이 dll 폴더
    }
    return 1;
}
