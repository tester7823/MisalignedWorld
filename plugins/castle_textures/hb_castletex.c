// 흐릿한 경계선 - 왕국 복도·방 그림 난이도별 분리 (hb_castletex.dll)
// 위치: mods\HazyBorder\dd_plugins\hb_castletex.dll   로그: _windows\win64\hb_castletex.log
//
// 원작은 던전 폴더의 corridor_wall.*.png / room_wall.*.png 를 전부 읽어 무작위·지정 그림 후보로 쓴다.
// 이 플러그인은 던전 그림을 읽는 함수(exe+0x75F550, 인자: this, 던전이름, 원정)를 가로채
// 던전이 hb_kingdom 일 때 원정 난이도에 따라 읽는 파일 이름 규칙(정규식)을 바꾼다.
//   견습·베테랑(난이도 1~4): castle_ 로 시작하는 복도·방 그림 제외 (단 room_wall.castle_entry 는 포함)
//   챔피언 이후(난이도 5 이상): 복도는 corridor_wall.castle_* 만, 방은 room_wall.castle_* / arch / confessor 만
//   (성 내부일 때 복도 문 = corridor_door.castle, 막다른 끝 = endhall.castle, 시작방 = entrance_room_wall.castle,
//    복도 위 배경 = corridor_mid.castle / corridor_bg.castle 도 사용)
// 다른 던전은 원래 규칙 그대로. exe 빌드(0x6AE4C882)나 코드 바이트가 다르면 아무 것도 바꾸지 않음.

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
IMP BOOL  WINAPI ReadFile(HANDLE, void*, DWORD, DWORD*, void*);

#define EXE_STAMP 0x6AE4C882u
#define RVA_LOADTEX  0x75F550u
#define Q_DIFF 0x118
#define CASTLE_MIN_DIFF 5

static const u8 kProlog[14] = { 0x48,0x89,0x5C,0x24,0x10, 0x55, 0x56, 0x57, 0x41,0x54, 0x41,0x55, 0x41,0x56 };
// 바꿀 곳: lea 명령 위치, 원래 문자열 위치, 원래 문자열, 도시용, 성 내부용
typedef struct { u32 lea; u32 str; const char* orig; const char* town; const char* castle; } Site;
static const Site kSites[] = {
    { 0x75F8A8, 0xED1798, "corridor_wall\\..*\\.png", "corridor_wall\\.[^c].*\\.png", "corridor_wall\\.castle_.*\\.png" },
    { 0x75FC6D, 0xED17E0, "room_wall\\..*\\.png", "room_wall\\.([^c].*|c[^a].*|castle_entry)\\.png", "room_wall\\.(castle_.*|arch|confessor)\\.png" },
    { 0x75FDBC, 0xED17E0, "room_wall\\..*\\.png", "room_wall\\.([^c].*|c[^a].*|castle_entry)\\.png", "room_wall\\.(castle_.*|arch|confessor)\\.png" },
    { 0x75F76A, 0xED0F40, "corridor_door\\..*\\.png", "corridor_door\\.[^c].*\\.png", "corridor_door\\.castle\\.png" },
    { 0x75FF44, 0xED1808, "%s%s.endhall.01.png", "%s%s.endhall.01.png", "%s%s.endhall.castle.png" },
    { 0x76047F, 0xED1738, "entrance_room_wall", "entrance_room_wall", "entrance_room_wall.castle" },
    { 0x760127, 0xED16B0, ".*%s%s.corridor_mid[\\.0-9]*\\.png", ".*%s%s.corridor_mid[\\.0-9]*\\.png", ".*%s%s.corridor_mid\\.castle\\.png" },
    { 0x760250, 0xED16D8, ".*%s%s.corridor_bg[\\.0-9]*\\.png", ".*%s%s.corridor_bg[\\.0-9]*\\.png", ".*%s%s.corridor_bg\\.castle\\.png" },
};
#define NSITE (int)(sizeof(kSites) / sizeof(kSites[0]))
// 복도 양끝 기본 문 소품 이름 = 던전접두어 + "door" (exe+0x5A2AFF 의 lea, 문자열 0xE91D9C "door").
// 성 내부 원정을 읽은 뒤에는 "door_castle" 로 바꿔 hb_kingdom_door_castle 소품(작은 성문)을 쓰게 함.
// 이 값은 다음 던전 그림 읽기 전까지 유지된다(문 소품은 그림 읽기 뒤에 만들어짐).
#define DOOR_LEA 0x5A2AFFu
#define DOOR_STR 0xE91D9Cu
static char* g_door;

typedef u64 (*LoadFn)(u64, u64, u64, u64, u64, u64, u64, u64);
static u8* g_base; static int g_tried, g_ready, g_logged;
static u16 g_log[520];
static LoadFn g_tramp;
static char* g_buf[NSITE];

void* memset(void* d, int c, SIZE_T n) { u8* p = d; while (n--) *p++ = (u8)c; return d; }
void* memcpy(void* d, const void* s, SIZE_T n) { u8* a = d; const u8* b = s; while (n--) *a++ = *b++; return d; }
static int s_len(const char* s) { int n = 0; while (s[n]) n++; return n; }
static int s_eq(const char* a, const char* b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static void s_cpy(char* d, const char* s) { while ((*d++ = *s++)); }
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
// 2026-12-18 21:50: 세이브를 이어하기로 바로 원정에 들어가면 문 소품이 던전 그림 읽기(Hook)보다 먼저 만들어져
//   챔피언 이상인데도 도시 문(hb_kingdom_door)이 나옴. -> 마지막 왕국 모드(1 도시 / 2 성)를 파일에 적어 두고, 시작할 때 그 값으로 문 이름을 정함.
static u16 g_modePath[520];
static void SaveMode(int mode) {
    HANDLE h = CreateFileW(g_modePath, 0x40000000, 1, 0, 2, 0, 0);
    if (h == (HANDLE)(long long)-1) return;
    char c = (char)('0' + mode); DWORD w; WriteFile(h, &c, 1, &w, 0); CloseHandle(h);
}
static int LoadMode(void) {
    HANDLE h = CreateFileW(g_modePath, 0x80000000, 1, 0, 3, 0, 0);
    if (h == (HANDLE)(long long)-1) return 0;
    char c = 0; DWORD r = 0; ReadFile(h, &c, 1, &r, 0); CloseHandle(h);
    return (r == 1 && c >= '0' && c <= '2') ? c - '0' : 0;
}
static char* addStr(char* p, const char* s) { while (*s) *p++ = *s++; return p; }
static char* addNum(char* p, long long v) { if (v < 0) { *p++ = '-'; v = -v; } char t[24]; int k = 0; do { t[k++] = (char)('0' + v % 10); v /= 10; } while (v); while (k) *p++ = t[--k]; return p; }
static char* addSafe(char* p, const char* s, int max) { for (int i = 0; i < max && s[i]; i++) { char c = s[i]; *p++ = (c >= 32 && c < 127) ? c : '?'; } return p; }

static void SetMode(int mode) {
    for (int i = 0; i < NSITE; i++) s_cpy(g_buf[i], mode == 2 ? kSites[i].castle : mode == 1 ? kSites[i].town : kSites[i].orig);
}

static u64 Hook(u64 self, u64 dungeon, u64 quest, u64 a4, u64 a5, u64 a6, u64 a7, u64 a8) {
    const char* dn = (const char*)dungeon;
    int mode = 0, diff = -1;   // 0 원래, 1 도시, 2 성 내부
    if (dn && s_eq(dn, "hb_kingdom")) {
        if (quest) { diff = *(int*)((u8*)quest + Q_DIFF); mode = (diff >= CASTLE_MIN_DIFF) ? 2 : 1; }
        else mode = 1;
    }
    SetMode(mode);
    if (g_door) s_cpy(g_door, mode == 2 ? "door_castle" : "door");
    if (mode) SaveMode(mode);
    if (mode && g_logged < 200) {
        g_logged++;
        char m[240]; char* p = addStr(m, "왕국 그림 읽기: 원정 ");
        p = quest ? addSafe(p, (const char*)quest, 60) : addStr(p, "(없음)");
        p = addStr(p, " / 난이도 "); p = addNum(p, diff);
        p = addStr(p, mode == 2 ? " -> 성 내부 (복도·문·막다른끝·시작방·방·윗배경·작은 성문)" : " -> 왕국 도시 (복도·문·방)"); *p = 0; Log(m);
    }
    u64 r = g_tramp(self, dungeon, quest, a4, a5, a6, a7, a8);
    SetMode(0);
    return r;
}

static int PatchLea(u8* ins, u8* expectTarget, u8* newTarget) {
    int disp = *(int*)(ins + 3);
    if (ins + 7 + disp != expectTarget) return 0;
    long long nd = (long long)(newTarget - (ins + 7));
    if (nd > 0x7FFFFFFFLL || nd < -0x80000000LL) return 0;
    DWORD old;
    if (!VirtualProtect(ins + 3, 4, 0x40, &old)) return 0;
    *(int*)(ins + 3) = (int)nd;
    VirtualProtect(ins + 3, 4, old, &old);
    FlushInstructionCache(GetCurrentProcess(), ins, 7);
    return 1;
}

static void Init(void) {
    g_tried = 1;
    g_base = (u8*)GetModuleHandleW(0);
    u32 lfanew = *(u32*)(g_base + 0x3C);
    u32 stamp = *(u32*)(g_base + lfanew + 8);
    u32 sizeImg = *(u32*)(g_base + lfanew + 24 + 56);
    Log("왕국 복도·방 그림 난이도 분리 플러그인 시작");
    if (stamp != EXE_STAMP) { Log("Darkest.exe 빌드가 달라 꺼짐"); return; }
    u8* fn = g_base + RVA_LOADTEX;
    for (int i = 0; i < 14; i++) if (fn[i] != kProlog[i]) { Log("그림 읽기 함수 앞부분이 예상과 달라 설치 안 함"); return; }
    for (int i = 0; i < NSITE; i++) if (!s_eq((char*)(g_base + kSites[i].str), kSites[i].orig)) { Log("문자열이 예상과 달라 설치 안 함"); return; }
    int doorOk = s_eq((char*)(g_base + DOOR_STR), "door");
    u8* near = 0;
    for (u64 a = ((u64)(g_base + sizeImg) + 0x10000) & ~0xFFFFull; a < (u64)g_base + 0x70000000ull; a += 0x10000) {
        near = (u8*)VirtualAlloc((void*)a, 0x1000, 0x3000, 0x04);
        if (near) break;
    }
    if (!near) { Log("가까운 메모리 할당 실패"); return; }
    for (int i = 0; i < NSITE; i++) g_buf[i] = (char*)near + 0x100 * i;
    SetMode(0);
    u8* t = (u8*)VirtualAlloc(0, 64, 0x3000, 0x40);
    if (!t) { Log("메모리 할당 실패"); return; }
    memcpy(t, fn, 14);
    t[14] = 0xFF; t[15] = 0x25; *(u32*)(t + 16) = 0; *(u64*)(t + 20) = (u64)(fn + 14);
    g_tramp = (LoadFn)(void*)t;
    int olds[NSITE]; int done = 0, ok = 1;
    for (int i = 0; i < NSITE && ok; i++) {
        u8* l = g_base + kSites[i].lea; olds[i] = *(int*)(l + 3);
        ok = PatchLea(l, g_base + kSites[i].str, (u8*)g_buf[i]);
        if (ok) done++;
    }
    if (!ok) {
        DWORD o2;
        for (int i = 0; i < done; i++) { u8* l = g_base + kSites[i].lea; VirtualProtect(l + 3, 4, 0x40, &o2); *(int*)(l + 3) = olds[i]; VirtualProtect(l + 3, 4, o2, &o2); }
        Log("문자열 위치 고치기 실패 - 설치 안 함"); return;
    }
    if (doorOk) {
        char* db = (char*)near + 0xF00; s_cpy(db, "door");
        if (PatchLea(g_base + DOOR_LEA, g_base + DOOR_STR, (u8*)db)) g_door = db;
        if (g_door && LoadMode() == 2) { s_cpy(g_door, "door_castle"); Log("지난번 왕국이 성 내부(챔피언 이상) -> 시작부터 문 소품 = 작은 성문 (이어하기 대비)"); }
    }
    if (!g_door) Log("문 소품 이름 바꾸기는 설치 못 함 (그림 분리는 계속)");
    DWORD old;
    if (!VirtualProtect(fn, 14, 0x40, &old)) { Log("코드 쓰기 권한 실패"); return; }
    fn[0] = 0xFF; fn[1] = 0x25; *(u32*)(fn + 2) = 0; *(u64*)(fn + 6) = (u64)(void*)&Hook;
    VirtualProtect(fn, 14, old, &old);
    FlushInstructionCache(GetCurrentProcess(), fn, 14);
    g_ready = 1;
    Log("준비 완료 v5 (왕국: 견습·베테랑 = 도시 그림, 챔피언 이후 = 성 내부 복도·문·막다른끝·시작방·방·윗배경 + 작은 성문 소품)");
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
        const char* f = "hb_castletex.log"; for (int i = 0; f[i]; i++) g_log[n++] = (u16)f[i];
        g_log[n] = 0;
        for (int i = 0; i < n; i++) g_modePath[i] = g_log[i];
        { int m = n; while (m && g_modePath[m - 1] != '\\') m--; const char* f2 = "hb_castletex_mode.txt"; for (int i = 0; f2[i]; i++) g_modePath[m++] = (u16)f2[i]; g_modePath[m] = 0; }
    }
    return 1;
}
