// 흐릿한 경계선 - 안개 상태 아이콘 플러그인 (hb_fogtray.dll)
// 위치: mods\HazyBorder\dd_plugins\hb_fogtray.dll  (SDL2.dll 플러그인 로더가 자동으로 불러옴)
// 로그: DarkestDungeon\_windows\win64\hb_fogtray.log
//
// 원리 (원작 '진홍의 저주' 상태 아이콘과 같은 방식)
//  - 게임은 원정 시작 때 overlays/tray_quirk.<기벽id>.png 를 모두 읽어 (기벽 해시, 텍스처) 목록을 만든다.
//  - 영웅 상태 줄을 그릴 때 그 목록을 돌며 "영웅 기벽 목록에 같은 해시의 기벽이 있는가"로 아이콘을 보인다.
//  - 마우스를 올리면 기벽 라이브러리의 str_quirk_name_<id> / str_quirk_description_<id> 를 보여 준다.
//  이 플러그인은 그 '있는가' 검사(exe+0x6FC716) 한 곳만 바꿔서,
//  목록 항목이 hb_fog 이면 → 왕국(hb_kingdom) 던전일 때 '있음', 아니면 '없음'으로 답하게 한다.
//  영웅에게 기벽을 실제로 붙이지 않으므로 저장 파일·기벽 목록은 그대로다.
//
// (2026-12-06 추가) 같은 방식으로 상처 아이콘 hb_wound: 영웅의 상처 중첩(hb_wound.dll 참고)이 1 이상이면 보임.
//
// Darkest.exe 빌드(타임스탬프 0x6AE4C882)가 다르거나 원본 바이트가 다르면 아무 것도 바꾸지 않고 로그만 남김.
// 빌드: BUILD_fogtray.txt 참고 (Linux clang 18 + lld, 윈도우 헤더 없이)

typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long long u64;
typedef int BOOL; typedef unsigned long DWORD; typedef void* HANDLE; typedef unsigned long long SIZE_T;
#define WINAPI __stdcall
#define IMP __declspec(dllimport)
typedef struct { u16 y, mo, dw, d, h, mi, s, ms; } SYSTEMTIME_;
typedef struct { void* Base; void* AllocBase; DWORD AllocProt; u16 PartId; SIZE_T Size; DWORD State; DWORD Protect; DWORD Type; } MBI;

IMP void* WINAPI GetModuleHandleW(const u16*);
IMP DWORD WINAPI GetModuleFileNameW(void*, u16*, DWORD);
IMP BOOL  WINAPI DisableThreadLibraryCalls(void*);
IMP void* WINAPI VirtualAlloc(void*, SIZE_T, DWORD, DWORD);
IMP BOOL  WINAPI VirtualProtect(void*, SIZE_T, DWORD, DWORD*);
IMP SIZE_T WINAPI VirtualQuery(const void*, MBI*, SIZE_T);
IMP BOOL  WINAPI FlushInstructionCache(HANDLE, const void*, SIZE_T);
IMP HANDLE WINAPI GetCurrentProcess(void);
IMP HANDLE WINAPI CreateFileW(const u16*, DWORD, DWORD, void*, DWORD, DWORD, HANDLE);
IMP BOOL  WINAPI WriteFile(HANDLE, const void*, DWORD, DWORD*, void*);
IMP BOOL  WINAPI CloseHandle(HANDLE);
IMP void  WINAPI GetLocalTime(SYSTEMTIME_*);

#define EXE_STAMP      0x6AE4C882u
#define RVA_CHECK      0x6FC716u   // mov rcx,[r15+0x1380] / mov rdx,[r15+0x1388]  (영웅 기벽 목록 검사 시작)
#define RVA_CHECK_CONT 0x6FC724u   // 원래 코드 이어서 (cmp rcx,rdx)
#define RVA_SHOW       0x6FC11Au   // mov dil,1  → 아이콘 보임
#define RVA_HIDE       0x6FC11Du   // 아이콘 안 보임 (원래 '못 찾음' 경로)
#define RVA_BATTLE     0x118E2C8u  // Raid*  : +0 던전 정의* → +0x40 해시   (게임 함수 0x3F0FF0 와 같은 방식)
#define RVA_QUEST      0x2A6E678u  // Quest* : +0x110 던전 정의* → +0x40 해시 (Raid* 가 없을 때)
static const u8 kOrig[14] = { 0x49,0x8B,0x8F,0x80,0x13,0x00,0x00, 0x49,0x8B,0x97,0x88,0x13,0x00,0x00 };

static u8* g_base; static int g_tried, g_ready;
static u16 g_log[520];
static volatile u8 g_on;            // 지금 왕국 던전인가 (스텁이 읽음)
static volatile u64 g_obj;          // 상태 줄 텍스처 목록을 가진 객체 (스텁이 기록, 진단용)
static u32 g_fogHash, g_kingdomHash, g_woundHash;

void* memset(void* d, int c, SIZE_T n) { u8* p = d; while (n--) *p++ = (u8)c; return d; }
void* memcpy(void* d, const void* s, SIZE_T n) { u8* a = d; const u8* b = s; while (n--) *a++ = *b++; return d; }
static int s_len(const char* s) { int n = 0; while (s[n]) n++; return n; }
static u32 Hash(const char* s) { u32 h = 0; while (*s) h = h * 0x35 + (u8)*s++; return h; }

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
static void LogHex(const char* a, u64 v) {
    char b[200]; int n = 0; for (; *a && n < 150; a++) b[n++] = *a;
    b[n++] = '0'; b[n++] = 'x'; int k = 60; while (k > 0 && !((v >> k) & 0xF)) k -= 4;
    for (; k >= 0; k -= 4) b[n++] = "0123456789ABCDEF"[(v >> k) & 0xF];
    b[n] = 0; Log(b);
}
static void LogNum(const char* a, u64 v) {
    char b[200]; int n = 0; for (; *a && n < 150; a++) b[n++] = *a;
    char t[24]; int k = 0; do { t[k++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (k) b[n++] = t[--k]; b[n] = 0; Log(b);
}
static int Readable(const void* p, SIZE_T n) {
    MBI m; if (!p || !VirtualQuery(p, &m, sizeof m)) return 0;
    if (m.State != 0x1000 /*MEM_COMMIT*/ || (m.Protect & (0x01 | 0x100))) return 0;
    return (const u8*)p + n <= (const u8*)m.Base + m.Size;
}
static u32 CurDungeonHash(void) {
    u8* raid = *(u8**)(g_base + RVA_BATTLE);
    u8* dd = 0;
    if (raid) { if (!Readable(raid, 8)) return 0; dd = *(u8**)raid; }
    else { u8* q = *(u8**)(g_base + RVA_QUEST); if (!q || !Readable(q + 0x110, 8)) return 0; dd = *(u8**)(q + 0x110); }
    if (!Readable(dd, 0x44)) return 0;
    return *(u32*)(dd + 0x40);
}

// ---------- 스텁 만들기 ----------
static u8* put(u8* p, const void* b, int n) { memcpy(p, b, n); return p + n; }
static u8* put64(u8* p, u64 v) { memcpy(p, &v, 8); return p + 8; }
static u8* put32(u8* p, u32 v) { memcpy(p, &v, 4); return p + 4; }
static u8* jmpAbs(u8* p, u64 to) { static const u8 j[6] = { 0xFF,0x25,0,0,0,0 }; p = put(p, j, 6); return put64(p, to); }

static int Install(void) {
    u8* site = g_base + RVA_CHECK;
    for (int i = 0; i < 14; i++) if (site[i] != kOrig[i]) { LogHex("원본 바이트가 달라 설치 안 함, 위치 +", (u64)i); return 0; }
    u8* stub = (u8*)VirtualAlloc(0, 4096, 0x3000 /*COMMIT|RESERVE*/, 0x40 /*RWX*/);
    if (!stub) { Log("메모리 할당 실패"); return 0; }
    u8* p = stub; u8* j1; u8* j2; u8* j3; u8* j4;
    p = put(p, "\x48\xB8", 2); p = put64(p, (u64)&g_obj);        // mov rax, &g_obj
    p = put(p, "\x4C\x89\x30", 3);                                 // mov [rax], r14
    p = put(p, "\x41\x8B\x00", 3);                                 // mov eax, [r8]   (목록 항목의 기벽 해시)
    p = put(p, "\x3D", 1); p = put32(p, g_fogHash);                // cmp eax, hash("hb_fog")
    p = put(p, "\x75\x00", 2); j1 = p;                             // jne wound
    p = put(p, "\x48\xB8", 2); p = put64(p, (u64)&g_on);           // mov rax, &g_on
    p = put(p, "\x80\x38\x00", 3);                                 // cmp byte [rax], 0
    p = put(p, "\x74\x00", 2); j2 = p;                             // je hide1
    p = jmpAbs(p, (u64)(g_base + RVA_SHOW));                       // 왕국이면 보임
    j2[-1] = (u8)(p - j2);
    p = jmpAbs(p, (u64)(g_base + RVA_HIDE));                       // hide1
    j1[-1] = (u8)(p - j1);
    // wound: 상처 아이콘 (hb_wound) - 영웅 능력치 [actor+0xC90] (torch_increase_percent 합 = 상처 표식) > 0 이면 보임
    p = put(p, "\x3D", 1); p = put32(p, g_woundHash);              // cmp eax, hash("hb_wound")
    p = put(p, "\x75\x00", 2); j3 = p;                             // jne orig
    p = put(p, "\x8B\x86\x90\x0C\x00\x00", 6);                    // mov eax, [rsi+0xC90]  (rsi = 지금 그리는 영웅)
    p = put(p, "\x85\xC0", 2);                                     // test eax, eax
    p = put(p, "\x7E\x00", 2); j4 = p;                             // jle hide2  (0 이하 float)
    p = jmpAbs(p, (u64)(g_base + RVA_SHOW));
    j4[-1] = (u8)(p - j4);
    p = jmpAbs(p, (u64)(g_base + RVA_HIDE));                       // hide2
    j3[-1] = (u8)(p - j3);
    p = put(p, kOrig, 14);                                         // orig: 원래 두 명령
    p = jmpAbs(p, (u64)(g_base + RVA_CHECK_CONT));
    FlushInstructionCache(GetCurrentProcess(), stub, (SIZE_T)(p - stub));

    DWORD old;
    if (!VirtualProtect(site, 14, 0x40, &old)) { Log("코드 쓰기 권한 실패"); return 0; }
    u8 patch[14] = { 0xFF,0x25,0,0,0,0 }; u64 to = (u64)stub; memcpy(patch + 6, &to, 8);
    memcpy(site, patch, 14);
    VirtualProtect(site, 14, old, &old);
    FlushInstructionCache(GetCurrentProcess(), site, 14);
    LogHex("상태 줄 검사 바꿈 완료, 스텁 ", (u64)stub);
    return 1;
}

static void Init(void) {
    g_tried = 1;
    g_base = (u8*)GetModuleHandleW(0);
    u32 lfanew = *(u32*)(g_base + 0x3C);
    u32 stamp = *(u32*)(g_base + lfanew + 8);
    Log("안개 상태 아이콘 플러그인 시작");
    if (stamp != EXE_STAMP) { LogHex("Darkest.exe 빌드가 달라 꺼짐, stamp=", stamp); return; }
    g_fogHash = Hash("hb_fog"); g_kingdomHash = Hash("hb_kingdom"); g_woundHash = Hash("hb_wound");
    g_ready = Install();
    Log(g_ready ? "준비 완료 (왕국 던전에서 영웅 상태 줄에 안개 아이콘)" : "준비 실패 - 아무 것도 바꾸지 않음");
}

// 진단: 원정 중 상태 줄 텍스처 목록에 우리 아이콘(tray_quirk.hb_fog.png)이 실렸는지 한 번 기록
static void Diagnose(void) {
    static u64 lastObj; static int reported, kingdomFrames;
    if (g_on) kingdomFrames++;
    u8* obj = (u8*)g_obj;
    if (obj && (u64)obj != lastObj && Readable(obj + 0x1B0, 16)) {
        lastObj = (u64)obj;
        u8* b = *(u8**)(obj + 0x1B0); u8* e = *(u8**)(obj + 0x1B8);
        u64 n = (b && e > b) ? (u64)(e - b) / 0x18 : 0; int found = 0;
        if (n < 256 && Readable(b, n * 0x18)) for (u64 i = 0; i < n; i++) if (*(u32*)(b + i * 0x18) == g_fogHash) found = 1;
        LogNum("상태 줄 기벽 아이콘 목록: ", n);
        Log(found ? "  안개 아이콘(tray_quirk.hb_fog.png) 실림 - 정상" : "  안개 아이콘이 목록에 없음 → overlays\\tray_quirk.hb_fog.png 를 게임이 못 읽음");
        reported = 1;
    }
    if (!reported && kingdomFrames == 600) {
        Log("왕국 던전인데 상태 줄 기벽 아이콘 검사가 한 번도 안 불림 → tray_quirk 아이콘이 하나도 안 실렸을 수 있음");
        reported = 1;
    }
}

__declspec(dllexport) void DDPLUG_OnFrame(void* window) {
    (void)window;
    if (!g_tried) Init();
    if (!g_ready) return;
    u8 on = CurDungeonHash() == g_kingdomHash;
    if (on != g_on) { g_on = on; Log(on ? "왕국 던전 - 안개 아이콘 켬" : "왕국 밖 - 안개 아이콘 끔"); }
    Diagnose();
}
__declspec(dllexport) int DDPLUG_OnEvent(void* ev) { (void)ev; return 0; }
__declspec(dllexport) void DDPLUG_OnContextDestroyed(void* ctx) { (void)ctx; }

BOOL WINAPI DllMainCRTStartup(void* h, DWORD reason, void* r) {
    (void)r;
    if (reason == 1) {
        DisableThreadLibraryCalls(h);
        GetModuleFileNameW(0, g_log, 500);
        int n = 0; while (g_log[n]) n++;
        while (n && g_log[n - 1] != '\\') n--;
        const char* f = "hb_fogtray.log"; for (int i = 0; f[i]; i++) g_log[n++] = (u16)f[i];
        g_log[n] = 0;
    }
    return 1;
}
