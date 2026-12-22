// 흐릿한 경계선 - 원작 효과음 위에 ogg 를 "덧붙여" 재생 (hb_sfxlayer.dll)
// 위치: mods\HazyBorder\dd_plugins\hb_sfxlayer.dll   설정: dd_plugins\hb_sfxlayer.txt   소리: dd_plugins\sounds\
// 로그: _windows\win64\hb_sfxlayer.log
//
// hazy_border.dll 의 sounds.txt 는 이벤트 소리를 ogg 로 "바꿔치기" 한다(원래 소리 안 남).
// 이 플러그인은 게임의 이벤트 생성 함수(exe+0x231390, 인자: 경로 "/char/enemy/..", 바로재생여부, 출력)를 가로채
// 원래 함수를 그대로 부른 뒤(원래 소리 그대로 남), 경로가 설정에 있으면 ogg 를 효과음 버스에 함께 재생한다.
// exe 빌드(0x6AE4C882)나 함수 앞부분 바이트가 다르면 아무 것도 바꾸지 않음.

typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long long u64;
typedef int BOOL; typedef unsigned long DWORD; typedef void* HANDLE; typedef unsigned long long SIZE_T;
#define WINAPI __stdcall
#define IMP __declspec(dllimport)
typedef struct { u16 y, mo, dw, d, h, mi, s, ms; } SYSTEMTIME_;
IMP void* WINAPI GetModuleHandleW(const u16*);
IMP void* WINAPI GetModuleHandleA(const char*);
IMP void* WINAPI GetProcAddress(void*, const char*);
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
IMP int   WINAPI WideCharToMultiByte(u32, DWORD, const u16*, int, char*, int, const char*, BOOL*);

#define EXE_STAMP 0x6AE4C882u
#define RVA_MAKEEVENT 0x231390u
#define RVA_STUDIO    0x1185220u
#define PROLOG_LEN 18
static const u8 kProlog[PROLOG_LEN] = { 0x40,0x55, 0x53, 0x56, 0x57, 0x41,0x54, 0x41,0x55, 0x41,0x56, 0x41,0x57, 0x48,0x8D,0x6C,0x24,0xB8 };

typedef int (*FnGetCore)(void*, void**);
typedef int (*FnGetBus)(void*, const char*, void**);
typedef int (*FnBus0)(void*);
typedef int (*FnBusCG)(void*, void**);
typedef int (*FnFlush)(void*);
typedef int (*FnCreateSound)(void*, const char*, u32, void*, void**);
typedef int (*FnPlaySound)(void*, void*, void*, BOOL, void**);
typedef int (*FnSetVolume)(void*, float);
typedef u64 (*MakeFn)(u64, u64, u64, u64, u64, u64, u64, u64);

#define MAXE 32
typedef struct { char path[160]; char file[96]; float vol; void* snd; int tried; } Entry;
static Entry g_e[MAXE]; static int g_n;
static u8* g_base; static int g_tried; static MakeFn g_tramp;
static u16 g_log[520]; static u16 g_dir[520]; static char g_dirA[1040];
static FnGetCore pGetCore; static FnGetBus pGetBus; static FnBus0 pLock; static FnBusCG pGetCG; static FnFlush pFlush;
static FnCreateSound pCreate; static FnPlaySound pPlay; static FnSetVolume pVol;
static void* g_core; static void* g_cg; static int g_fmodTried;

void* memset(void* d, int c, SIZE_T n) { u8* p = d; while (n--) *p++ = (u8)c; return d; }
void* memcpy(void* d, const void* s, SIZE_T n) { u8* a = d; const u8* b = s; while (n--) *a++ = *b++; return d; }
static int s_len(const char* s) { int n = 0; while (s[n]) n++; return n; }
static int s_eq(const char* a, const char* b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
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

static void trim(char** s, char** e) { while (*s < *e && (**s == ' ' || **s == '\t')) (*s)++; while (*e > *s && ((*e)[-1] == ' ' || (*e)[-1] == '\t' || (*e)[-1] == '\r')) (*e)--; }
static float parseF(const char* s, const char* e) { float v = 0, f = 0.1f; int dot = 0; for (; s < e; s++) { if (*s == '.') dot = 1; else if (*s >= '0' && *s <= '9') { if (!dot) v = v * 10 + (*s - '0'); else { v += (*s - '0') * f; f *= 0.1f; } } } return v; }

static void LoadConfig(void) {
    u16 p[520]; int n = 0; while (g_dir[n]) { p[n] = g_dir[n]; n++; }
    const char* f = "hb_sfxlayer.txt"; for (int i = 0; f[i]; i++) p[n++] = (u16)f[i]; p[n] = 0;
    HANDLE h = CreateFileW(p, 0x80000000, 1, 0, 3, 0, 0);
    if (h == (HANDLE)(long long)-1) { Log("설정 파일 hb_sfxlayer.txt 없음"); return; }
    static char buf[16384]; DWORD rd = 0; ReadFile(h, buf, sizeof(buf) - 1, &rd, 0); CloseHandle(h); buf[rd] = 0;
    char* s = buf; if ((u8)s[0] == 0xEF && (u8)s[1] == 0xBB && (u8)s[2] == 0xBF) s += 3;
    while (*s && g_n < MAXE) {
        char* le = s; while (*le && *le != '\n') le++;
        char* a = s; char* b = le; trim(&a, &b);
        if (a < b && *a != '#') {
            char* f1 = a; while (f1 < b && *f1 != '|') f1++;
            char* f2 = f1 < b ? f1 + 1 : b; while (f2 < b && *f2 != '|') f2++;
            Entry* e = &g_e[g_n];
            char* x = a; char* y = f1; trim(&x, &y);
            if (y - x > 0 && y - x < 159) {
                if (y - x > 6 && x[0]=='e' && x[1]=='v' && x[2]=='e' && x[3]=='n' && x[4]=='t' && x[5]==':') x += 6;
                memcpy(e->path, x, y - x); e->path[y - x] = 0;
                x = f1 < b ? f1 + 1 : b; y = f2; trim(&x, &y);
                if (y - x > 0 && y - x < 95) { memcpy(e->file, x, y - x); e->file[y - x] = 0;
                    x = f2 < b ? f2 + 1 : b; y = b; trim(&x, &y); e->vol = (y > x) ? parseF(x, y) : 1.0f; g_n++; }
            }
        }
        s = *le ? le + 1 : le;
    }
    char m[64]; char* q = addStr(m, "설정 읽음: "); q = addNum(q, g_n); q = addStr(q, "개"); *q = 0; Log(m);
}

static int InitFmod(void) {
    if (g_fmodTried) return g_core != 0;
    void* studio = *(void**)(g_base + RVA_STUDIO);
    if (!studio) return 0;
    g_fmodTried = 1;
    void* ms = GetModuleHandleA("fmodstudio.dll"); void* mc = GetModuleHandleA("fmod.dll");
    if (!ms || !mc) { Log("FMOD 모듈 못 찾음"); return 0; }
    pGetCore = (FnGetCore)GetProcAddress(ms, "?getCoreSystem@System@Studio@FMOD@@QEBA?AW4FMOD_RESULT@@PEAPEAV13@@Z");
    pGetBus = (FnGetBus)GetProcAddress(ms, "?getBus@System@Studio@FMOD@@QEBA?AW4FMOD_RESULT@@PEBDPEAPEAVBus@23@@Z");
    pLock = (FnBus0)GetProcAddress(ms, "?lockChannelGroup@Bus@Studio@FMOD@@QEAA?AW4FMOD_RESULT@@XZ");
    pGetCG = (FnBusCG)GetProcAddress(ms, "?getChannelGroup@Bus@Studio@FMOD@@QEBA?AW4FMOD_RESULT@@PEAPEAVChannelGroup@3@@Z");
    pFlush = (FnFlush)GetProcAddress(ms, "?flushCommands@System@Studio@FMOD@@QEAA?AW4FMOD_RESULT@@XZ");
    pCreate = (FnCreateSound)GetProcAddress(mc, "?createSound@System@FMOD@@QEAA?AW4FMOD_RESULT@@PEBDIPEAUFMOD_CREATESOUNDEXINFO@@PEAPEAVSound@2@@Z");
    pPlay = (FnPlaySound)GetProcAddress(mc, "?playSound@System@FMOD@@QEAA?AW4FMOD_RESULT@@PEAVSound@2@PEAVChannelGroup@2@_NPEAPEAVChannel@2@@Z");
    pVol = (FnSetVolume)GetProcAddress(mc, "?setVolume@ChannelControl@FMOD@@QEAA?AW4FMOD_RESULT@@M@Z");
    if (!pGetCore || !pCreate || !pPlay) { Log("FMOD 함수 못 찾음"); return 0; }
    if (pGetCore(studio, &g_core) != 0 || !g_core) { Log("FMOD 코어 없음"); g_core = 0; return 0; }
    void* bus = 0;
    if (pGetBus && pGetBus(studio, "bus:/all_sum/sfx/Verb_grp/char", &bus) == 0 && bus) {
        if (pLock) pLock(bus);
        if (pFlush) pFlush(studio);
        if (pGetCG) pGetCG(bus, &g_cg);
    }
    Log(g_cg ? "FMOD 준비 (효과음 버스)" : "FMOD 준비 (효과음 버스 못 찾아 마스터로)");
    return 1;
}

static void PlayEntry(Entry* e) {
    if (!InitFmod()) return;
    if (!e->snd && !e->tried) {
        e->tried = 1;
        char full[1200]; char* p = addStr(full, g_dirA); p = addStr(p, "sounds\\"); p = addStr(p, e->file); *p = 0;
        int r = pCreate(g_core, full, 0, 0, &e->snd);
        char m[300]; char* q = addStr(m, r == 0 ? "소리 읽음: " : "소리 읽기 실패: "); q = addStr(q, e->file); *q = 0; Log(m);
        if (r != 0) e->snd = 0;
    }
    if (!e->snd) return;
    void* ch = 0;
    if (pPlay(g_core, e->snd, g_cg, 0, &ch) == 0 && ch && pVol) pVol(ch, e->vol);
    char m[260]; char* q = addStr(m, "덧붙여 재생: "); q = addStr(q, e->path); q = addStr(q, " + "); q = addStr(q, e->file); *q = 0; Log(m);
}

static u64 Hook(u64 path, u64 start, u64 out, u64 a4, u64 a5, u64 a6, u64 a7, u64 a8) {
    u64 r = g_tramp(path, start, out, a4, a5, a6, a7, a8);
    if (path && (u8)start) {   // 2026-12-15: 게임에 없는 이벤트(r=0, 예: /general/status/daze 는 원래 투기장 전용)도 ogg 재생
        const char* s = (const char*)path;
        for (int i = 0; i < g_n; i++) if (s_eq(s, g_e[i].path)) { PlayEntry(&g_e[i]); break; }
    }
    return r;
}

static void Init(void) {
    g_tried = 1;
    g_base = (u8*)GetModuleHandleW(0);
    u32 lfanew = *(u32*)(g_base + 0x3C);
    u32 stamp = *(u32*)(g_base + lfanew + 8);
    Log("효과음 덧붙이기 플러그인 시작");
    if (stamp != EXE_STAMP) { Log("Darkest.exe 빌드가 달라 꺼짐"); return; }
    u8* fn = g_base + RVA_MAKEEVENT;
    for (int i = 0; i < PROLOG_LEN; i++) if (fn[i] != kProlog[i]) { Log("이벤트 함수 앞부분이 예상과 달라 설치 안 함"); return; }
    LoadConfig();
    if (!g_n) { Log("등록된 소리가 없어 설치 안 함"); return; }
    u8* t = (u8*)VirtualAlloc(0, 64, 0x3000, 0x40);
    if (!t) { Log("메모리 할당 실패"); return; }
    memcpy(t, fn, PROLOG_LEN);
    t[PROLOG_LEN] = 0xFF; t[PROLOG_LEN + 1] = 0x25; *(u32*)(t + PROLOG_LEN + 2) = 0; *(u64*)(t + PROLOG_LEN + 6) = (u64)(fn + PROLOG_LEN);
    g_tramp = (MakeFn)(void*)t;
    DWORD old;
    if (!VirtualProtect(fn, PROLOG_LEN, 0x40, &old)) { Log("코드 쓰기 권한 실패"); return; }
    fn[0] = 0xFF; fn[1] = 0x25; *(u32*)(fn + 2) = 0; *(u64*)(fn + 6) = (u64)(void*)&Hook;
    for (int i = 14; i < PROLOG_LEN; i++) fn[i] = 0x90;
    VirtualProtect(fn, PROLOG_LEN, old, &old);
    FlushInstructionCache(GetCurrentProcess(), fn, PROLOG_LEN);
    Log("준비 완료 v2");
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
        const char* f = "hb_sfxlayer.log"; for (int i = 0; f[i]; i++) g_log[n++] = (u16)f[i];
        g_log[n] = 0;
        GetModuleFileNameW(h, g_dir, 500);
        n = 0; while (g_dir[n]) n++;
        while (n && g_dir[n - 1] != '\\') n--;
        g_dir[n] = 0;
        WideCharToMultiByte(65001, 0, g_dir, -1, g_dirA, 1000, 0, 0);   // UTF-8 (FMOD createSound 경로)
    }
    return 1;
}
