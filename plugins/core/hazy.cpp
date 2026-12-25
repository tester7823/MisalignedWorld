// 흐릿한 경계선 (The Hazy Border) - DD 플러그인 DLL
// 로더(SDL2.dll)가 mods\<모드>\dd_plugins\*.dll 을 불러와 DDPLUG_OnFrame / DDPLUG_OnEvent 를 부름.
// 1) 영지 배경의 폐허 저택에 마우스를 올리면 "흐릿한 경계선" 이름표, 누르면 출정 지도를 "흐릿한 경계선 모드"로 엶
// 2) 흐릿한 경계선 모드: 원래 던전은 지도 밖으로 치우고 우리 던전(hb_*)만 보이게, 배경은 양피지 지도로 바꿔 그림
// 3) 평소 출정 지도에서는 우리 던전을 숨김
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include <algorithm>
#include <unordered_map>
#include <unordered_set>
#include "SDL2/SDL.h"
#include "MinHook.h"
#include "hb_sound.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#include "stb_image.h"

#ifndef GL_BGRA
#define GL_BGRA 0x80E1
#define GL_BGR 0x80E0
#endif
#ifndef GL_TEXTURE_BINDING_2D
#define GL_TEXTURE_BINDING_2D 0x8069
#endif
#define GL_FRAMEBUFFER 0x8D40
#define GL_FRAMEBUFFER_BINDING 0x8CA6
#define GL_CURRENT_PROGRAM 0x8B8D
#define GL_ARRAY_BUFFER_BINDING 0x8894
#define GL_ARRAY_BUFFER 0x8892
#define GL_VERTEX_ARRAY_BINDING 0x85B5
#define GL_ACTIVE_TEXTURE 0x84E0
#define GL_TEXTURE0 0x84C0

// ---------------------------------------------------------------- 게임 빌드 정보 (2026-10-30 빌드, stamp 0x6AE4C882)
constexpr DWORD kStamp          = 0x6AE4C882;
constexpr DWORD RVA_TownCtrl    = 0x118E060;   // TownController* (현재 상태 번호 +0x18, 상태 표 +0x90)
constexpr DWORD RVA_QSLayout    = 0x2B8D6A8;   // 출정 지도 배치 정보 (std::map<던전 해시, 배치> 머리 노드 +0x10)
constexpr DWORD RVA_GamePersist = 0x2A6D6B8;
constexpr DWORD RVA_QuestMgr    = 0x118E0B0;   // 원정 관리자* (+0x168/+0x170: 난이도별 영웅 레벨 제한 vector<int>, quest.restriction.json)   // 켜진 모드 목록 +0x208/+0x210 (0xC0 바이트씩)
constexpr DWORD VT_ChooseBuilding = 0xE7EEC0, VT_Embark = 0xE7EDE0, VT_Provisions = 0xE80390;

static BYTE* g_base = nullptr;
static bool g_ok = false, g_tried = false;
static FILE* g_log = nullptr;
static std::wstring g_exeDir, g_myDir;
static void Log(const char* fmt, ...) {
    if (!g_log) return;
    SYSTEMTIME st; GetLocalTime(&st);
    fprintf(g_log, "[%02d:%02d:%02d.%03d] ", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    va_list ap; va_start(ap, fmt); vfprintf(g_log, fmt, ap); va_end(ap);
    fputc('\n', g_log); fflush(g_log);
}
static bool Readable(const void* p, size_t n) {
    MEMORY_BASIC_INFORMATION mbi;
    if (!p || !VirtualQuery(p, &mbi, sizeof mbi)) return false;
    if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return false;
    return (BYTE*)p + n <= (BYTE*)mbi.BaseAddress + mbi.RegionSize;
}
static uint32_t Hash(const char* s) { uint32_t h = 0; while (*s) h = h * 0x35 + (unsigned char)*s++; return h; }
static std::string U8(const std::wstring& w) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string s(n > 0 ? n - 1 : 0, 0); if (n > 0) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, s.data(), n, nullptr, nullptr);
    return s;
}

// ---------------------------------------------------------------- 그림 읽기
struct Img { int w = 0, h = 0; std::vector<unsigned char> px; };
static bool LoadPng(const std::wstring& path, Img& out) {
    FILE* f = _wfopen(path.c_str(), L"rb"); if (!f) return false;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    std::vector<unsigned char> buf(n); fread(buf.data(), 1, n, f); fclose(f);
    int c; unsigned char* d = stbi_load_from_memory(buf.data(), n, &out.w, &out.h, &c, 4);
    if (!d) return false; out.px.assign(d, d + out.w * out.h * 4); stbi_image_free(d); return true;
}

// ---------------------------------------------------------------- GL 후킹: 출정 지도 배경 텍스처를 양피지로 바꿔 묶기
using PFN_Bind = void (WINAPI*)(GLenum, GLuint);
using PFN_TexImage = void (WINAPI*)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*);
static PFN_Bind o_Bind = nullptr; static PFN_TexImage o_TexImage = nullptr;
static volatile GLuint g_qsTex = 0, g_parchTex = 0, g_provTex = 0;
static Img g_naRef; static volatile GLuint g_naTex = 0; static volatile bool g_fogSwap = false;
static GLuint g_fogTex = 0, g_fogTipTex = 0; static Img g_fogImg, g_fogTip;
static volatile bool g_swapBg = false;
static Img g_qsRef, g_provRef;      // 원본 출정 지도 배경 / 보급 화면 배경 (비교용)
// 2026-12-24 15:40 다른 모드가 출정 지도/보급 화면 배경 그림을 바꾸면(같은 파일 이름) 원본과 안 맞아 지도를 못 알아봄(사용자 15:34)
//  -> mods\* 와 창작마당 폴더의 같은 이름 그림도 비교 후보로 읽어 둠. 맞은 그림을 g_qsRef/g_provRef 로 바꿔 씀(밝기 계산용)
struct AltRef { std::wstring path; int w = 0, h = 0; std::vector<unsigned char> rows; };   // 비교에 쓰는 세 줄(h/4, h/2, 3h/4)만 보관 (메모리 아낌)
static std::vector<AltRef> g_qsAlt, g_provAlt;
static int g_qsRun = 0, g_qsLastRun = 0;   // 출정 지도가 연속으로 보인 프레임 수 / 직전에 보였던 길이 (검은 화면 오작동 방지, 12-18 바이너리 패치를 소스로 옮김)
static volatile LONG g_qsBound = 0, g_provBound = 0; // 이번 프레임에 묶였는지
static void WINAPI Hook_Bind(GLenum target, GLuint tex) {
    if (target == GL_TEXTURE_2D && tex) {
        if (tex == g_qsTex) { g_qsBound = 1; if (g_swapBg && g_parchTex) tex = g_parchTex; }
        else if (tex == g_provTex) g_provBound = 1;
        if (tex && tex == g_naTex && g_fogSwap) tex = g_fogTex;
    }
    o_Bind(target, tex);
}
static double CompareRef(const Img& ref, GLsizei w, GLsizei h, GLenum fmt, const void* data) {
    if (ref.w == 0 || w != ref.w || h != ref.h) return 1e9;
    int bpp = (fmt == GL_RGBA || fmt == GL_BGRA) ? 4 : (fmt == GL_RGB || fmt == GL_BGR) ? 3 : 0;
    if (!bpp) return 1e9;
    bool bgr = fmt == GL_BGRA || fmt == GL_BGR;
    const unsigned char* d = (const unsigned char*)data;
    double diff = 0; int n = 0;
    for (int y = h / 4; y < h; y += h / 4) for (int x = 0; x < w; x += 7) {
        const unsigned char* a = d + ((size_t)y * w + x) * bpp; const unsigned char* b = &ref.px[((size_t)y * w + x) * 4];
        diff += std::abs(a[bgr ? 2 : 0] - b[0]) + std::abs(a[1] - b[1]) + std::abs(a[bgr ? 0 : 2] - b[2]); n += 3;
    }
    return diff / n;
}
static double CompareAlt(const AltRef& ref, GLsizei w, GLsizei h, GLenum fmt, const void* data) {
    if (ref.w == 0 || w != ref.w || h != ref.h) return 1e9;
    int bpp = (fmt == GL_RGBA || fmt == GL_BGRA) ? 4 : (fmt == GL_RGB || fmt == GL_BGR) ? 3 : 0;
    if (!bpp) return 1e9;
    bool bgr = fmt == GL_BGRA || fmt == GL_BGR;
    const unsigned char* d = (const unsigned char*)data;
    double diff = 0; int n = 0, row = 0;
    for (int y = h / 4; y < h && row < 3; y += h / 4, ++row) for (int x = 0; x < w; x += 7) {
        const unsigned char* a = d + ((size_t)y * w + x) * bpp; const unsigned char* b = &ref.rows[((size_t)row * w + x) * 4];
        diff += std::abs(a[bgr ? 2 : 0] - b[0]) + std::abs(a[1] - b[1]) + std::abs(a[bgr ? 0 : 2] - b[2]); n += 3;
    }
    return n ? diff / n : 1e9;
}
static bool LoadAlt(const std::wstring& path, std::vector<AltRef>& out) {
    Img im; if (!LoadPng(path, im) || im.w <= 0 || im.h < 4) return false;
    AltRef r; r.path = path; r.w = im.w; r.h = im.h; r.rows.resize((size_t)3 * im.w * 4);
    int row = 0; for (int y = im.h / 4; y < im.h && row < 3; y += im.h / 4, ++row) memcpy(&r.rows[(size_t)row * im.w * 4], &im.px[(size_t)y * im.w * 4], (size_t)im.w * 4);
    out.push_back(std::move(r)); return true;
}
static void WINAPI Hook_TexImage(GLenum target, GLint level, GLint ifmt, GLsizei w, GLsizei h, GLint border, GLenum fmt, GLenum type, const void* data) {
    o_TexImage(target, level, ifmt, w, h, border, fmt, type, data);
    if (target != GL_TEXTURE_2D || level != 0 || !data || type != GL_UNSIGNED_BYTE) return;
    if (w == 24 && h == 24) {
        double dn = CompareRef(g_naRef, w, h, fmt, data);
        if (dn < 4.0) { GLint cur = 0; glGetIntegerv(GL_TEXTURE_BINDING_2D, &cur); g_naTex = (GLuint)cur; Log("경험치 보너스 아이콘 텍스처 찾음: %d", cur); }
    }
    double dq = CompareRef(g_qsRef, w, h, fmt, data), dp = CompareRef(g_provRef, w, h, fmt, data);
    if (dq >= 4.0) for (auto& r : g_qsAlt) { double d2 = CompareAlt(r, w, h, fmt, data); if (d2 < 4.0) { Img im; if (LoadPng(r.path, im)) g_qsRef = std::move(im); dq = d2; Log("출정 지도 배경: 다른 모드 그림과 맞음 (%s)", U8(r.path).c_str()); break; } }
    if (dp >= 4.0) for (auto& r : g_provAlt) { double d2 = CompareAlt(r, w, h, fmt, data); if (d2 < 4.0) { Img im; if (LoadPng(r.path, im)) g_provRef = std::move(im); dp = d2; Log("보급 화면 배경: 다른 모드 그림과 맞음 (%s)", U8(r.path).c_str()); break; } }
    if (dq > 1e8 && dp > 1e8) return;
    GLint cur = 0; glGetIntegerv(GL_TEXTURE_BINDING_2D, &cur);
    if (dq < 4.0) { g_qsTex = (GLuint)cur; Log("출정 지도 배경 텍스처 찾음: %d", cur); }
    if (dp < 4.0) { g_provTex = (GLuint)cur; Log("보급 화면 배경 텍스처 찾음: %d", cur); }
}

// ---------------------------------------------------------------- 출정 지도 배치 (던전 위치) 바꾸기
struct LayoutVal { float qx, qy; int rows; float ax, ay; int arows; float ox, oy; };
static std::unordered_map<uint32_t, LayoutVal> g_orig;    // 원래 값
static std::unordered_set<uint32_t> g_ours;
static uint32_t g_gate = 0, g_gateBack = 0;   // 원래 지도의 '어긋난 세계' / 흐릿한 경계선 지도의 '영지' (출정 준비 → 지도 바꾸기)
enum class Mode { Unknown, Normal, Hazy };
static Mode g_mode = Mode::Unknown;
static void ForEachNode(BYTE* head, BYTE* n, std::vector<BYTE*>& out, int depth = 0) {
    if (!n || n == head || depth > 64 || !Readable(n, 0x48) || *(n + 0x19)) return;
    ForEachNode(head, *(BYTE**)(n + 0x00), out, depth + 1);
    out.push_back(n);
    ForEachNode(head, *(BYTE**)(n + 0x10), out, depth + 1);
}
static bool ApplyLayout(Mode m) {
    BYTE* obj = g_base + RVA_QSLayout;
    BYTE* head = *(BYTE**)(obj + 0x10);
    if (!head || !Readable(head, 0x20)) return false;
    std::vector<BYTE*> nodes; ForEachNode(head, *(BYTE**)(head + 0x08), nodes);
    if (nodes.empty()) return false;
    static bool logged = false;
    for (BYTE* n : nodes) {
        uint32_t key = *(uint32_t*)(n + 0x1C);
        LayoutVal* v = (LayoutVal*)(n + 0x20);
        if (!g_orig.count(key)) g_orig[key] = *v;
        if (!logged) Log("  배치 key %08X  지도 (%.0f, %.0f) 효과 (%.0f, %.0f)%s", key, v->qx, v->qy, v->ox, v->oy, g_ours.count(key) ? "  ← 우리 던전" : "");
        const LayoutVal& o = g_orig[key];
        bool show = (m == Mode::Hazy) == (g_ours.count(key) > 0);
        if (show) *v = o;
        else { *v = o; v->qx = -5000; v->ax = -5000; v->ox = -5000; }
    }
    logged = true;
    if (m != g_mode) Log("출정 지도 배치: %s (던전 %d개)", m == Mode::Hazy ? "흐릿한 경계선" : "평소", (int)nodes.size());
    g_mode = m;
    return true;
}

// ---------------------------------------------------------------- 영지 상태
enum class TownState { None, Idle, Embark, Provisions, Other };
static DWORD g_stateVt = 0; static int g_stateIdx = -1;
static const char* VtName(DWORD vt) {
    static const struct { DWORD v; const char* n; } T[] = {
        {0xE7EC90,"HeirloomExchange"},{0xE7EE50,"ChooseItem"},{0xE7EF68,"ChooseHero"},{0xE7EC58,"InspectHero"},{0xE7ED70,"UpgradeFacility"},
        {0xE7EF30,"Statue"},{0xE7F030,"Graveyard"},{0xE7EFE8,"Stagecoach"},{0xE7EFA0,"TownEventPurchase"},{0xE7EE18,"Nomad"},
        {0xE7EEF8,"ActivityFacility"},{0xE7EDA8,"HeroFacility"},{0xE7ECC8,"ActivityLog"},{0xE7EEC0,"ChooseBuilding"},{0xE7EDE0,"Embark"},
        {0xE80390,"Provisions"},{0xE7EE88,"Null"} };
    for (auto& t : T) if (t.v == vt) return t.n;
    return "?";
}
static TownState ReadState() {
    BYTE* ctrl = *(BYTE**)(g_base + RVA_TownCtrl);
    if (!ctrl || !Readable(ctrl, 0xA8)) return TownState::None;
    int idx = *(int*)(ctrl + 0x18);
    BYTE** tbl = *(BYTE***)(ctrl + 0x90);
    if (idx < 0 || idx >= 17 || !tbl || !Readable(tbl, 17 * 8)) return TownState::Other;
    BYTE* st = tbl[idx]; if (!st || !Readable(st, 8)) return TownState::Other;
    DWORD vt = (DWORD)(*(BYTE**)st - g_base);
    g_stateVt = vt; g_stateIdx = idx;
    if (vt == VT_ChooseBuilding || vt == 0xE7EE88) return TownState::Idle;
    if (vt == VT_Embark) return TownState::Embark;
    if (vt == VT_Provisions) return TownState::Provisions;
    return TownState::Other;
}

// ---------------------------------------------------------------- 모드 켜짐 확인
static bool ModOn() {
    BYTE* gp = g_base + RVA_GamePersist;
    BYTE* b = *(BYTE**)(gp + 0x208); BYTE* e = *(BYTE**)(gp + 0x210);
    if (!b || e < b || (e - b) / 0xC0 > 1000 || (e > b && !Readable(b, e - b))) return false;
    for (BYTE* p = b; p < e; p += 0xC0) {
        const char* n = (const char*)p;
        // 2026-12-25 22:45 제작자판 이름도 배포판과 같은 "The Misaligned World" 로 바꿈 -> 두 이름 다 받음 (옛 영지 기록엔 옛 이름이 남아 있음). 배포판 문자열 패치 이제 필요 없음.
        if (!_strnicmp(n, "HazyBorder", 0x80) || !strncmp(n, "The Hazy Border", 15) || !strncmp(n, "The Misaligned World", 20)) return true;
    }
    return false;
}

// ---------------------------------------------------------------- 그리기 (프레임 끝, 화면 위)
// g_win 은 위에서 선언
static GLuint g_labelTex = 0; static Img g_label;
static GLuint g_riftIconTex = 0; static Img g_riftIcon;
static GLuint g_backIconTex = 0; static Img g_backIcon;
static GLuint MakeTex(const Img& im);
static void Map1080(float& k, float& ox, float& oy);
static SDL_Window* g_win = nullptr;

// ---------------------------------------------------------------- 게임이 그린 입구 아이콘의 실제 크기·위치 재기
// 게임은 골라진 원정 아이콘을 맥동시킴. 시간으로 흉내 내면 박자가 어긋나므로, 이번 프레임 화면에서
// 원래 탐험 아이콘(quest_select_explore_1.png)을 여러 크기로 맞춰 보고 가장 잘 맞는 크기/위치를 씀.
static Img g_explT;
struct IconSample { float px, py; int r, g, b; };
static std::vector<IconSample> g_iconSamples;
static void BuildIconSamples() {
    g_iconSamples.clear();
    if (g_explT.w < 8) return;
    float c = g_explT.w * 0.5f;
    for (int y = 2; y < g_explT.h - 2; y += 2) for (int x = 2; x < g_explT.w - 2; x += 2) {
        const unsigned char* q = &g_explT.px[((size_t)y * g_explT.w + x) * 4];
        float dx = x + 0.5f - c, dy = y + 0.5f - c;
        if (q[3] < 250 || dx * dx + dy * dy > (c - 3) * (c - 3)) continue;
        g_iconSamples.push_back({ dx, dy, q[0], q[1], q[2] });
    }
}
using PFN_BindFB2 = void (APIENTRY*)(GLenum, GLuint);
static bool MeasureIconT(const std::vector<IconSample>& smp, int tw, float cx, float cy, float& outScale, float& outDx, float& outDy, float* outErr = nullptr);
static bool MeasureIcon(float cx, float cy, float& outScale, float& outDx, float& outDy) { return MeasureIconT(g_iconSamples, g_explT.w, cx, cy, outScale, outDx, outDy); }
// 입구 원정 아이콘 그림(모드의 quest_select_plot_hb_rift / _return.png)으로 만든 비교 점들
static Img g_gateImg[2]; static std::vector<IconSample> g_gateSmp[2];
static void BuildSamplesFrom(const Img& im, std::vector<IconSample>& out) {
    out.clear(); if (im.w < 8) return;
    float c = im.w * 0.5f;
    for (int y = 2; y < im.h - 2; y += 2) for (int x = 2; x < im.w - 2; x += 2) {
        const unsigned char* q = &im.px[((size_t)y * im.w + x) * 4];
        float dx = x + 0.5f - c, dy = y + 0.5f - c;
        if (q[3] < 250 || dx * dx + dy * dy > (c - 3) * (c - 3)) continue;
        out.push_back({ dx, dy, q[0], q[1], q[2] });
    }
}
static bool MeasureIconT(const std::vector<IconSample>& g_iconSamples_, int tw, float cx, float cy, float& outScale, float& outDx, float& outDy, float* outErr) {
    const std::vector<IconSample>& g_iconSamples = g_iconSamples_;
    if (g_iconSamples.empty() || !g_win) return false;
    int ww = 1920, wh = 1080; SDL_GetWindowSize(g_win, &ww, &wh);
    int dw = ww, dh = wh; SDL_GL_GetDrawableSize(g_win, &dw, &dh);
    float k, ox, oy; Map1080(k, ox, oy);
    float sx = dw / (float)ww, sy = dh / (float)wh;
    float half = tw * 0.5f * 1.3f * k + 8;
    int X0 = (int)((ox + cx * k - half) * sx), Y0 = (int)((oy + cy * k - half) * sy);
    int W = (int)(2 * half * sx) + 1, H = (int)(2 * half * sy) + 1;
    if (X0 < 0 || Y0 < 0 || X0 + W > dw || Y0 + H > dh || W <= 0 || H <= 0) return false;
    static std::vector<unsigned char> buf; buf.resize((size_t)W * H * 4);
    GLint rfb = 0, pack = 4; glGetIntegerv(0x8CAA /*GL_READ_FRAMEBUFFER_BINDING*/, &rfb); glGetIntegerv(GL_PACK_ALIGNMENT, &pack);
    auto bindFb = (PFN_BindFB2)SDL_GL_GetProcAddress("glBindFramebuffer");
    if (bindFb) bindFb(0x8CA8 /*GL_READ_FRAMEBUFFER*/, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(X0, dh - (Y0 + H), W, H, GL_RGBA, GL_UNSIGNED_BYTE, buf.data());
    glPixelStorei(GL_PACK_ALIGNMENT, pack);
    if (bindFb) bindFb(0x8CA8, rfb);
    // 화면 좌표 (창 픽셀, 위가 0) → buf
    auto px = [&](float wx, float wy, int& r, int& g, int& b) -> bool {
        int bx = (int)(wx * sx) - X0, by = (int)(wy * sy) - Y0;
        if (bx < 0 || by < 0 || bx >= W || by >= H) return false;
        const unsigned char* q = &buf[((size_t)(H - 1 - by) * W + bx) * 4]; r = q[0]; g = q[1]; b = q[2]; return true;
    };
    float bestE = 1e30f, bs = 1, bdx = 0, bdy = 0;
    float ccx = ox + cx * k, ccy = oy + cy * k;
    for (int si = 0; si <= 26; ++si) {
        float sc = 0.96f + si * 0.01f;
        for (int oyi = -4; oyi <= 4; oyi += 2) for (int oxi = -4; oxi <= 4; oxi += 2) {
            float e = 0; int n = 0;
            for (size_t i = 0; i < g_iconSamples.size(); i += 2) {
                const IconSample& t = g_iconSamples[i]; int r, g, b;
                if (!px(ccx + oxi * k + t.px * sc * k, ccy + oyi * k + t.py * sc * k, r, g, b)) { e += 300; ++n; continue; }
                e += std::abs(r - t.r) + std::abs(g - t.g) + std::abs(b - t.b); ++n;
            }
            e /= std::max(1, n);
            if (e < bestE) { bestE = e; bs = sc; bdx = (float)oxi; bdy = (float)oyi; }
        }
    }
    // 미세 위치 (1px)
    for (int oyi = -1; oyi <= 1; ++oyi) for (int oxi = -1; oxi <= 1; ++oxi) {
        if (!oxi && !oyi) continue;
        float e = 0; int n = 0;
        for (size_t i = 0; i < g_iconSamples.size(); i += 2) {
            const IconSample& t = g_iconSamples[i]; int r, g, b;
            if (!px(ccx + (bdx + oxi) * k + t.px * bs * k, ccy + (bdy + oyi) * k + t.py * bs * k, r, g, b)) { e += 300; ++n; continue; }
            e += std::abs(r - t.r) + std::abs(g - t.g) + std::abs(b - t.b); ++n;
        }
        e /= std::max(1, n);
        if (e < bestE) { bestE = e; bdx += oxi; bdy += oyi; }
    }
    if (outErr) *outErr = bestE;
    if (bestE > 90) return false;     // 아이콘이 안 보임
    outScale = bs; outDx = bdx; outDy = bdy; return true;
}

// ---------------------------------------------------------------- 출정 지도가 지금 얼마나 밝게 보이는지 (게임의 검은 화면 전환 따라가기)
// 지도 배경 그림(원본)과 이번 프레임 화면을 여러 점에서 비교해 밝기 비율(0~1)을 냄
static Img g_parchImg;
static float MapVisibility(const Img& ref) {
    if (ref.w != 1920 || ref.h != 1080 || !g_win) return 1.0f;
    int ww = 1920, wh = 1080; SDL_GetWindowSize(g_win, &ww, &wh);
    int dw = ww, dh = wh; SDL_GL_GetDrawableSize(g_win, &dw, &dh);
    float k, ox, oy; Map1080(k, ox, oy); float sx = dw / (float)ww, sy = dh / (float)wh;
    GLint rfb = 0, pack = 4; glGetIntegerv(0x8CAA, &rfb); glGetIntegerv(GL_PACK_ALIGNMENT, &pack);
    auto bindFb = (PFN_BindFB2)SDL_GL_GetProcAddress("glBindFramebuffer");
    if (bindFb) bindFb(0x8CA8, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    std::vector<float> ratios;
    for (int gy = 0; gy < 5; ++gy) for (int gx = 0; gx < 6; ++gx) {
        int x = 600 + gx * 180, y = 160 + gy * 150;
        const unsigned char* r = &ref.px[((size_t)y * 1920 + x) * 4];
        float lr = (r[0] + r[1] + r[2]) / 3.0f; if (lr < 35) continue;
        unsigned char q[4] = {0};
        int px = (int)((ox + x * k) * sx), py = (int)((oy + y * k) * sy);
        if (px < 0 || py < 0 || px >= dw || py >= dh) continue;
        glReadPixels(px, dh - 1 - py, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, q);
        ratios.push_back(((q[0] + q[1] + q[2]) / 3.0f) / lr);
    }
    glPixelStorei(GL_PACK_ALIGNMENT, pack);
    if (bindFb) bindFb(0x8CA8, rfb);
    if (ratios.size() < 5) return 1.0f;
    std::sort(ratios.begin(), ratios.end());
    float med = ratios[ratios.size() / 2];
    return std::max(0.0f, std::min(1.0f, med * 1.15f));
}
static ULONGLONG g_ovOffT = 0;     // 출정 준비를 누른 시각 (잠시 덮개 그림을 숨김)
static ULONGLONG g_selT = 0;       // 입구 원정이 골라진 시각 (선택 맥동 맞추기)
static ULONGLONG g_gateSeenT = 0;  // 입구 원정 아이콘이 화면에 마지막으로 보인 시각 (안 보이면 빈칸 → 클릭해도 무시)
static bool GateIconSeen() { return g_gateSeenT && GetTickCount64() - g_gateSeenT < 400; }
// ---------------------------------------------------------------- 게임이 지금 고른 원정 읽기
// 출정 지도 설명창 그리는 코드(exe+0x69D47C)와 같은 방식:
//   o = *(exe+0x118E138), 번호 = *(int*)(o+0x1248), 원정 vector = (o+0x1230 ~ o+0x1238, 0x2F0씩)
//   번호가 범위 밖이면 번호 == *(int*)(o+0x1220) 일 때 o+0x12C0
//   스토리 원정이면 *(byte*)(원정+0x104) != 0 이고 원정+0 에 id 문자열 (exe+0x817530 이 그대로 복사함)
// 반환: -1 고른 원정 없음/못 읽음, 0 고른 원정 있음(id 는 스토리 원정일 때만)
constexpr DWORD RVA_QuestSelCtx = 0x118E138;
static int GameSelectedQuest(std::string& plotId) {
    plotId.clear();
    BYTE* o = *(BYTE**)(g_base + RVA_QuestSelCtx);
    if (!o || !Readable(o + 0x1220, 0xB0)) return -1;
    int idx = *(int*)(o + 0x1248); if (idx < 0) return -1;
    BYTE* b = *(BYTE**)(o + 0x1230); BYTE* e = *(BYTE**)(o + 0x1238);
    BYTE* q = nullptr;
    if (b && e > b && (size_t)(e - b) % 0x2F0 == 0 && (size_t)idx < (size_t)(e - b) / 0x2F0) q = b + (size_t)idx * 0x2F0;
    else if (idx == *(int*)(o + 0x1220)) q = o + 0x12C0;
    if (!q || !Readable(q, 0x110)) return -1;
    if (*(BYTE*)(q + 0x104)) { char t[0x101]; memcpy(t, q, 0x100); t[0x100] = 0; plotId = t; }
    return 0;
}
// 그림 파일이 바뀌면 게임을 다시 켜지 않아도 새로 읽기
static ULONGLONG FileStamp(const std::wstring& p) { WIN32_FILE_ATTRIBUTE_DATA a; if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &a)) return 0; return ((ULONGLONG)a.ftLastWriteTime.dwHighDateTime << 32) | a.ftLastWriteTime.dwLowDateTime; }
static void ReloadIfChanged(const wchar_t* name, GLuint& tex, Img& img, ULONGLONG& stamp) {
    std::wstring path = g_myDir + L"\\images\\" + name; ULONGLONG st = FileStamp(path);
    if (!st || st == stamp) return;
    Img n; if (!LoadPng(path, n)) return;
    if (tex) glDeleteTextures(1, &tex);
    img = n; tex = MakeTex(img); stamp = st; Log("그림 다시 읽음: %s", U8(name).c_str());
}
static GLuint g_panelRiftTex = 0, g_panelBackTex = 0; static Img g_panelRift, g_panelBack; static float g_panelA = 0; static float g_riftDx = 8, g_riftDy = 92, g_riftSz = 50;
static GLuint MakeTex(const Img& im) {
    GLuint t = 0; glGenTextures(1, &t);
    GLint prev = 0; glGetIntegerv(GL_TEXTURE_BINDING_2D, &prev);
    o_Bind ? o_Bind(GL_TEXTURE_2D, t) : glBindTexture(GL_TEXTURE_2D, t);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, 0x812F); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, 0x812F);
    (o_TexImage ? o_TexImage : (PFN_TexImage)glTexImage2D)(GL_TEXTURE_2D, 0, GL_RGBA, im.w, im.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, im.px.data());
    o_Bind ? o_Bind(GL_TEXTURE_2D, prev) : glBindTexture(GL_TEXTURE_2D, prev);
    return t;
}
// 1920x1080 기준 좌표 ↔ 창 좌표
static void Map1080(float& k, float& ox, float& oy) {
    int ww = 1920, wh = 1080; if (g_win) SDL_GetWindowSize(g_win, &ww, &wh);
    k = std::min(ww / 1920.0f, wh / 1080.0f); ox = (ww - 1920 * k) * 0.5f; oy = (wh - 1080 * k) * 0.5f;
}
using PFN_BindFB = void (APIENTRY*)(GLenum, GLuint);
using PFN_UseProgram = void (APIENTRY*)(GLuint);
using PFN_BindBuffer = void (APIENTRY*)(GLenum, GLuint);
using PFN_BindVA = void (APIENTRY*)(GLuint);
using PFN_ActiveTex = void (APIENTRY*)(GLenum);
static PFN_BindFB p_BindFB; static PFN_UseProgram p_UseProgram; static PFN_BindBuffer p_BindBuffer; static PFN_BindVA p_BindVA; static PFN_ActiveTex p_ActiveTex;
static void DrawQuadUV1080(GLuint tex, float x, float y, float w, float h, float u0, float v0, float u1, float v1, float alpha, float rgb = 1.0f) {
    int ww = 1920, wh = 1080; SDL_GetWindowSize(g_win, &ww, &wh);
    int dw = ww, dh = wh; SDL_GL_GetDrawableSize(g_win, &dw, &dh);
    float k, ox, oy; Map1080(k, ox, oy);
    GLint fb = 0, prog = 0, buf = 0, va = 0, at = 0, tb = 0, vp[4];
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fb); glGetIntegerv(GL_CURRENT_PROGRAM, &prog); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &buf);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &va); glGetIntegerv(GL_ACTIVE_TEXTURE, &at); glGetIntegerv(GL_VIEWPORT, vp);
    if (p_BindFB) p_BindFB(GL_FRAMEBUFFER, 0);
    if (p_UseProgram) p_UseProgram(0);
    if (p_BindBuffer) p_BindBuffer(GL_ARRAY_BUFFER, 0);
    if (p_BindVA) p_BindVA(0);
    if (p_ActiveTex) p_ActiveTex(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &tb);
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); glOrtho(0, ww, wh, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    glMatrixMode(GL_TEXTURE); glPushMatrix(); glLoadIdentity();
    glViewport(0, 0, dw, dh);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE); glDisable(GL_SCISSOR_TEST); glDisable(GL_LIGHTING); glDisable(GL_STENCIL_TEST);
    glEnable(GL_TEXTURE_2D); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    o_Bind(GL_TEXTURE_2D, tex);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    float X0 = ox + x * k, Y0 = oy + y * k, X1 = X0 + w * k, Y1 = Y0 + h * k;
    glColor4f(rgb, rgb, rgb, alpha);
    glBegin(GL_QUADS);
    glTexCoord2f(u0, v0); glVertex2f(X0, Y0); glTexCoord2f(u1, v0); glVertex2f(X1, Y0);
    glTexCoord2f(u1, v1); glVertex2f(X1, Y1); glTexCoord2f(u0, v1); glVertex2f(X0, Y1);
    glEnd();
    glMatrixMode(GL_TEXTURE); glPopMatrix(); glMatrixMode(GL_MODELVIEW); glPopMatrix(); glMatrixMode(GL_PROJECTION); glPopMatrix();
    glPopAttrib();
    o_Bind(GL_TEXTURE_2D, tb);
    if (p_ActiveTex) p_ActiveTex(at);
    if (p_BindVA) p_BindVA(va);
    if (p_BindBuffer) p_BindBuffer(GL_ARRAY_BUFFER, buf);
    if (p_UseProgram) p_UseProgram(prog);
    if (p_BindFB) p_BindFB(GL_FRAMEBUFFER, fb);
    glViewport(vp[0], vp[1], vp[2], vp[3]);
}

static void DrawQuad1080(GLuint tex, float x, float y, float w, float h, float alpha, float rgb = 1.0f) { DrawQuadUV1080(tex, x, y, w, h, 0, 0, 1, 1, alpha, rgb); }

// ---------------------------------------------------------------- 폐허 저택 (영지 배경, 1920x1080 기준)
static const float RX0 = 1120, RY0 = 105, RX1 = 1370, RY1 = 320;
static float g_mx = -1, g_my = -1;        // 마우스 (1080 기준)
static int g_winMx = 0, g_winMy = 0;      // 마우스 (창)
static bool g_hover = false;
static const bool kManorMenu = false;   // 폐허 저택 메뉴는 끔 (어긋난 세계 던전으로 옮김)
static float g_hoverA = 0;
static TownState g_state = TownState::None;
static bool g_hazy = false;               // 흐릿한 경계선 모드 (출정 지도가 열려 있는 동안)
static int g_openStep = 0, g_openWait = 0, g_openHold = 0;// 출정 버튼 누르기 순서
static bool g_injecting = false;
static bool g_lastQsOpen = false, g_lastProvOpen = false;
static const float EMBARK_X = 958, EMBARK_Y = 1008;   // "출정" 버튼 (1080 기준)
static const Uint32 kFakeId = 0x48425A;   // 플러그인이 넣은 입력 표시
static void PushMouse(Uint32 type, int x, int y) {
    SDL_Event e{}; e.type = type;
    if (type == SDL_MOUSEMOTION) { e.motion.windowID = SDL_GetWindowID(g_win); e.motion.which = kFakeId; e.motion.x = x; e.motion.y = y; }
    else { e.button.windowID = SDL_GetWindowID(g_win); e.button.which = kFakeId; e.button.button = SDL_BUTTON_LEFT; e.button.state = type == SDL_MOUSEBUTTONDOWN ? SDL_PRESSED : SDL_RELEASED;
           e.button.clicks = 1; e.button.x = x; e.button.y = y; }
    SDL_PushEvent(&e);
}
static void PushKey(Uint32 type, SDL_Keycode k, SDL_Scancode sc) {
    SDL_Event e{}; e.type = type; e.key.windowID = SDL_GetWindowID(g_win); e.key.state = type == SDL_KEYDOWN ? SDL_PRESSED : SDL_RELEASED;
    e.key.keysym.sym = k; e.key.keysym.scancode = sc; e.key.padding2 = 0x5A; SDL_PushEvent(&e);
}
// 출정 지도 왼쪽 위 지도 아이콘 (1080 기준, 대략)
static const float IX0 = 0, IY0 = 0, IX1 = 175, IY1 = 175;
static bool g_iconHover = false; static float g_iconA = 0;
static int g_toggleStep = 0, g_toggleWait = 0;     // 지도 바꾸기: 닫기 → 다시 열기
// 2026-12-24 16:10 입구 원정(어긋난 세계/영지 입구)을 고른 채 '원정 준비'를 누르면 그 클릭을 받아 보급 화면 없이 바로 지도 바꾸기 (사용자 16:04)
static bool g_gateBusy = false; static ULONGLONG g_gateT = 0;
static ULONGLONG g_closeT = 0, g_openClickT = 0; static int g_openTries = 0;
// 출정 준비로 지도 바꾸기 (검은 화면 → 보급 화면에서 ESC → 바뀐 지도로 다시 열림)
static bool g_gateSel = false;            // (예전 방식, 이제 안 씀)
static uint32_t g_sel = 0;                // 게임에서 지금 골라져 있다고 보는 원정의 던전 해시 (지도를 닫아도 유지 - 게임도 선택을 기억함)
static ULONGLONG g_escT = 0, g_transT = 0; // ESC/우클릭 시각, 지금 단계 시작 시각 (ms)
static ULONGLONG NowMs() { return GetTickCount64(); }
static ULONGLONG g_provOnT = 0;   // 보급 화면이 나타난 시각
static int g_escTries = 0;
// ---------------------------------------------------------------- 입구 원정 레벨 제한 풀기
// 게임은 "영웅 레벨 <= 표[원정 난이도]" 로 출정을 막음. 입구 원정이 골라져 있는 동안만 표를 99 로 바꾸고, 풀리면 원래 값으로 되돌림.
// (원작 파일은 안 건드림. 다른 모드가 표를 바꿔도 그 값을 그대로 기억했다가 돌려놓음)
static std::vector<int> g_thrOrig; static bool g_thrLifted = false;
static bool ThrRange(int*& b, size_t& n) {
    BYTE* o = *(BYTE**)(g_base + RVA_QuestMgr); if (!o) return false;
    b = *(int**)(o + 0x168); int* e = *(int**)(o + 0x170);
    if (!b || e < b) return false; n = (size_t)(e - b); return n > 0 && n <= 64;
}
static void LiftLevelLimit(bool on) {
    if (on == g_thrLifted) return;
    int* b; size_t n;
    if (!ThrRange(b, n)) { if (!on) g_thrLifted = false; return; }
    if (on) {
        g_thrOrig.assign(b, b + n);
        for (size_t i = 0; i < n; ++i) b[i] = 99;
        std::string t; for (int v : g_thrOrig) t += std::to_string(v) + " ";
        Log("입구 원정 선택 → 영웅 레벨 제한 풀기 (원래 %s)", t.c_str());
        g_thrLifted = true;
    } else {
        if (g_thrOrig.size() == n) for (size_t i = 0; i < n; ++i) b[i] = g_thrOrig[i];
        Log("영웅 레벨 제한 원래대로");
        g_thrLifted = false;
    }
}

static int g_frame = 0, g_lastClickF = -9999, g_lastEscF = -9999;
static int g_trans = 0, g_transF = 0, g_transPhaseF = 0; static float g_blackA = 0; static bool g_transTriedOpen = false;
static GLuint g_whiteTex = 0;
static void EmbarkWin(int& x, int& y) { float k, ox, oy; Map1080(k, ox, oy); x = (int)(ox + EMBARK_X * k); y = (int)(oy + EMBARK_Y * k); }

// ---------------------------------------------------------------- 왕국 안개: 스트레스 70 이상이면 강박적처럼 골동품에 끌려감
// RaidDisplay::HandleCurioAfflictionAndQuirkInteraction(this, curio) : 영웅마다 고통 → 기벽 순서로
// curio_tag 가 맞으면 확률을 굴려 '저절로 골동품을 건드리는' 영웅을 고름.
// 왕국(hb_kingdom)에서만, 그 순간 스트레스 70 이상인 영웅에게 '강박적(compulsive)' 기벽을 잠깐 붙여 넣고
// 그 기벽의 확률을 35%로 바꿔 원래 함수를 부른 뒤 모두 되돌림 → 머리 위 기벽 문양 + 대사는 게임이 그대로 보여 줌
constexpr DWORD RVA_CurioQuirk   = 0x772680;
constexpr DWORD RVA_RaidQuest    = 0x2A6E678;   // Quest* : +0x110 던전 이름 char*
constexpr DWORD RVA_Battle       = 0x118E2C8;   // +0x8/+0x10 파티 영웅 vector<Hero*>
constexpr DWORD RVA_QuirkLib     = 0x118E0E0;   // QuirkLibrary* : std::map<hash, QuirkDef> (플래그면 +0x10)
constexpr DWORD RVA_QuirkLibFlag = 0x2A6D4BB;
constexpr DWORD OFF_HeroStress = 0x12FC, OFF_HeroQuirks = 0x1380, QUIRK_ENTRY = 0x38, OFF_QDefChance = 0x104;
static const float kFogStress = 70.0f, kFogChance = 0.35f;
using PFN_CurioQuirk = uint64_t (*)(void*, void*, void*, void*);
static PFN_CurioQuirk o_CurioQuirk = nullptr;
static bool InKingdom() {   // 게임의 '현재 던전 해시' 함수(0x3F0FF0)와 같은 방식: Raid* → +0 던전 정의* → +0x40 해시
    BYTE* raid = *(BYTE**)(g_base + RVA_Battle);
    if (!Readable(raid, 8)) return false;
    BYTE* dd = *(BYTE**)raid;
    if (!Readable(dd, 0x44)) return false;
    static uint32_t hk = Hash("hb_kingdom");
    return *(uint32_t*)(dd + 0x40) == hk;
}
static BYTE* FindBuffDef(uint32_t h) {   // 버프 라이브러리: std::map<hash, BuffDef> (플래그면 +0x10)
    BYTE* lib = *(BYTE**)(g_base + RVA_QuirkLib);
    if (!Readable(lib, 0x20)) return nullptr;
    if (*(BYTE*)(g_base + RVA_QuirkLibFlag)) lib += 0x10;
    BYTE* head = *(BYTE**)lib; if (!Readable(head, 0x28)) return nullptr;
    BYTE* n = *(BYTE**)(head + 0x8);
    for (int guard = 0; guard < 64 && Readable(n, 0x30) && !n[0x19]; ++guard) {
        uint32_t k = *(uint32_t*)(n + 0x20);
        if (k == h) return n + 0x28;
        n = *(BYTE**)(n + (h < k ? 0x0 : 0x10));
    }
    return nullptr;
}
constexpr DWORD RVA_QuirkVec = 0x118E108;   // QuirkLibrary* : vector<QuirkDef> (0x220씩, +0x40 해시)
static BYTE* FindQuirkDef(uint32_t h) {
    BYTE* lib = *(BYTE**)(g_base + RVA_QuirkVec);
    if (!Readable(lib, 0x10)) return nullptr;
    BYTE* b = *(BYTE**)lib; BYTE* e = *(BYTE**)(lib + 8);
    if (!Readable(b, 0x220) || e < b || (e - b) / 0x220 > 4000) return nullptr;
    for (BYTE* p = b; p < e; p += 0x220) if (Readable(p + 0x40, 4) && *(uint32_t*)(p + 0x40) == h) return p;
    return nullptr;
}
struct SavedVec { BYTE* hero; BYTE* b; BYTE* e; BYTE* c; BYTE* buf; };
static uint64_t Hook_CurioQuirk(void* disp, void* curio, void* a3, void* a4) {
    { bool k = InKingdom(); BYTE* raid = *(BYTE**)(g_base + RVA_Battle); std::string ss;
      if (k && Readable(raid, 0x18)) { BYTE** hb = *(BYTE***)(raid + 0x8); BYTE** he = *(BYTE***)(raid + 0x10);
        if (Readable(hb, 8) && he >= hb && he - hb <= 8) for (BYTE** it = hb; it < he; ++it) if (Readable(*it, 0x1300)) { char t[16]; snprintf(t, 16, "%.0f ", *(float*)(*it + OFF_HeroStress)); ss += t; } }
      Log("골동품 끌림 판정 호출: 왕국 %d, 영웅 스트레스 [ %s]", (int)k, ss.c_str()); }
    if (!InKingdom()) return o_CurioQuirk(disp, curio, a3, a4);
    BYTE* comp = FindQuirkDef(Hash("compulsive"));
    BYTE* battle = *(BYTE**)(g_base + RVA_Battle);
    if (!comp || !Readable(comp + OFF_QDefChance, 4) || !Readable(battle, 0x18)) { Log("왕국 안개: 준비 실패 (def %p)", comp); return o_CurioQuirk(disp, curio, a3, a4); }
    BYTE** hb = *(BYTE***)(battle + 0x8); BYTE** he = *(BYTE***)(battle + 0x10);
    std::vector<SavedVec> saved;
    if (Readable(hb, 8) && he >= hb && he - hb <= 8) {
        for (BYTE** it = hb; it < he; ++it) {
            BYTE* hero = *it; if (!Readable(hero, OFF_HeroQuirks + 0x18)) continue;
            float st = *(float*)(hero + OFF_HeroStress);
            if (st < kFogStress) continue;
            BYTE* b = *(BYTE**)(hero + OFF_HeroQuirks); BYTE* e = *(BYTE**)(hero + OFF_HeroQuirks + 8); BYTE* c = *(BYTE**)(hero + OFF_HeroQuirks + 16);
            size_t n = (e > b) ? (size_t)(e - b) / QUIRK_ENTRY : 0;
            if (n > 64 || (n && !Readable(b, n * QUIRK_ENTRY))) continue;
            bool has = false; for (size_t i = 0; i < n; ++i) if (*(BYTE**)(b + i * QUIRK_ENTRY) == comp) has = true;
            if (has) continue;   // 원래 강박적이면 그대로
            BYTE* buf = (BYTE*)calloc(n + 1, QUIRK_ENTRY); if (!buf) continue;
            if (n) memcpy(buf, b, n * QUIRK_ENTRY);
            *(BYTE**)(buf + n * QUIRK_ENTRY) = comp;
            saved.push_back({hero, b, e, c, buf});
            *(BYTE**)(hero + OFF_HeroQuirks) = buf; *(BYTE**)(hero + OFF_HeroQuirks + 8) = buf + (n + 1) * QUIRK_ENTRY; *(BYTE**)(hero + OFF_HeroQuirks + 16) = buf + (n + 1) * QUIRK_ENTRY;
            Log("왕국 안개: 스트레스 %.0f 영웅 %p 강박 판정에 넣음", st, hero);
        }
    }
    float oldChance = *(float*)(comp + OFF_QDefChance);
    if (!saved.empty()) *(float*)(comp + OFF_QDefChance) = kFogChance;
    uint64_t r = o_CurioQuirk(disp, curio, a3, a4);
    *(float*)(comp + OFF_QDefChance) = oldChance;
    for (auto& s : saved) {
        *(BYTE**)(s.hero + OFF_HeroQuirks) = s.b; *(BYTE**)(s.hero + OFF_HeroQuirks + 8) = s.e; *(BYTE**)(s.hero + OFF_HeroQuirks + 16) = s.c;
        free(s.buf);
    }
    return r;
}

// ---------------------------------------------------------------- 왕국 안개 상태 아이콘
// 원정 중(영지 밖) + 왕국 던전이면, 화면에서 영웅 체력바(왼쪽 절반의 빨간 막대)를 찾아
// 각 체력바 왼쪽에 안개 아이콘을 그림. 마우스를 올리면 설명 그림을 띄움.
struct FogBar { float x, y, h; };
static std::vector<FogBar> g_fogBars; static int g_fogScanF = -999;
static void ScanFogBars(float yA = 560, float yB = 860) {
    g_fogBars.clear();
    int ww = 1920, wh = 1080; SDL_GetWindowSize(g_win, &ww, &wh);
    int dw = ww, dh = wh; SDL_GL_GetDrawableSize(g_win, &dw, &dh);
    float k, ox, oy; Map1080(k, ox, oy); float sx = dw / (float)ww, sy = dh / (float)wh;
    int X0 = (int)(ox * sx), X1 = (int)((ox + 1000 * k) * sx);
    int Y0 = (int)((oy + yA * k) * sy), Y1 = (int)((oy + yB * k) * sy);
    X0 = std::max(0, X0); Y0 = std::max(0, Y0); X1 = std::min(dw, X1); Y1 = std::min(dh, Y1);
    int W = X1 - X0, H = Y1 - Y0; if (W <= 0 || H <= 0) return;
    static std::vector<unsigned char> buf; buf.resize((size_t)W * H * 4);
    GLint rfb = 0, pack = 4; glGetIntegerv(0x8CAA, &rfb); glGetIntegerv(GL_PACK_ALIGNMENT, &pack);
    auto bindFb = (PFN_BindFB2)SDL_GL_GetProcAddress("glBindFramebuffer");
    if (bindFb) bindFb(0x8CA8, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(X0, dh - (Y0 + H), W, H, GL_RGBA, GL_UNSIGNED_BYTE, buf.data());
    glPixelStorei(GL_PACK_ALIGNMENT, pack);
    if (bindFb) bindFb(0x8CA8, rfb);
    auto red = [&](int x, int y) -> bool {   // y: 위가 0
        const unsigned char* q = &buf[((size_t)(H - 1 - y) * W + x) * 4];
        return q[0] > 60 && q[0] > q[1] * 3 && q[0] > q[2] * 3;
    };
    float pk = k * sx;                       // 1080 기준 1px = 화면 pk px
    int minRun = std::max(3, (int)(4 * pk)), minTh = std::max(3, (int)(4 * pk)), maxTh = (int)(18 * pk) + 2;
    std::vector<char> used((size_t)W * H, 0);
    for (int y = 1; y < H - 1; ++y) {
        for (int x = 1; x < W; ++x) {
            if (used[(size_t)y * W + x] || !red(x, y) || red(x - 1, y) || red(x, y - 1)) continue;
            int run = 0; while (x + run < W && red(x + run, y)) ++run;
            if (run < minRun) continue;
            int th = 0; int mx = x + std::min(run, 3);
            while (y + th < H && red(mx, y + th)) ++th;
            if (th < minTh || th > maxTh) continue;
            for (int yy = y; yy < y + th; ++yy) for (int xx = x; xx < x + run && xx < W; ++xx) used[(size_t)yy * W + xx] = 1;
            FogBar b; b.x = ((X0 + x) / sx - ox) / k; b.y = ((Y0 + y) / sy - oy) / k; b.h = th / pk;
            bool dup = false; for (auto& o : g_fogBars) if (std::fabs(o.x - b.x) < 30 && std::fabs(o.y - b.y) < 20) dup = true;
            if (!dup && g_fogBars.size() < 16) g_fogBars.push_back(b);
        }
    }
    // 영웅 체력바는 같은 높이에 나란히 있음 → 가장 많은 줄만 남김
    if (g_fogBars.size() > 1) {
        std::vector<FogBar> best;
        for (auto& a : g_fogBars) { std::vector<FogBar> g; for (auto& b : g_fogBars) if (std::fabs(a.y - b.y) < 6) g.push_back(b); if (g.size() > best.size()) best = g; }
        g_fogBars = best;
    }
    if (g_fogBars.size() > 4) g_fogBars.clear();   // 영웅 줄이 아님
    static size_t lastN = 99; if (g_fogBars.size() != lastN) { lastN = g_fogBars.size(); Log("안개 아이콘: 체력바 %zu개 찾음%s", lastN, lastN ? "" : " (숨김)"); for (auto& b : g_fogBars) Log("  체력바 x %.0f y %.0f 두께 %.1f", b.x, b.y, b.h); }
}
static void DrawFogTray(TownState st) {
    { static ULONGLONG lt = 0; if (NowMs() - lt > 5000) { lt = NowMs();
        BYTE* raid = *(BYTE**)(g_base + RVA_Battle); BYTE* dd = Readable(raid, 8) ? *(BYTE**)raid : nullptr;
        Log("안개 아이콘 상태: 영지상태 %d, raid %p, 던전 해시 %08X (왕국 %08X)", (int)st, raid, Readable(dd, 0x44) ? *(uint32_t*)(dd + 0x40) : 0, Hash("hb_kingdom")); } }
    if (!g_fogTex || st != TownState::None || !InKingdom()) { g_fogBars.clear(); return; }
    // 매 프레임: 지난번 체력바 높이 근처만 읽어서 따라감 (영웅이 움직여도 같이 움직이게). 못 찾으면 넓게 다시 찾음
    static float lastY = -1;
    if (lastY > 0) { ScanFogBars(lastY - 40, lastY + 40); if (g_fogBars.empty()) lastY = -1; }
    if (lastY < 0 && g_frame - g_fogScanF >= 10) { g_fogScanF = g_frame; ScanFogBars(); }
    if (!g_fogBars.empty()) lastY = g_fogBars[0].y;
    const float S = 22, BAR_W = 100;
    int hover = -1;
    for (size_t i = 0; i < g_fogBars.size(); ++i) {
        const FogBar& b = g_fogBars[i];
        // 상태 아이콘 줄: 체력바 바로 위, 오른쪽 끝
        float x = b.x + BAR_W - S, y = b.y - S - 2;
        DrawQuad1080(g_fogTex, x, y, S, S, 1.0f);
        if (g_mx >= x && g_mx <= x + S && g_my >= y && g_my <= y + S) hover = (int)i;
    }
    if (hover >= 0 && g_fogTipTex) {
        const FogBar& b = g_fogBars[hover];
        float tw = (float)g_fogTip.w, th = (float)g_fogTip.h;
        float x = std::max(4.0f, b.x + BAR_W - tw * 0.5f), y = b.y - S - th - 8;
        DrawQuad1080(g_fogTipTex, x, y, tw, th, 1.0f);
    }
}
// ---------------------------------------------------------------- 왕국 안개 상태 아이콘 (게임 상태 줄에 진짜 버프로)
// 가장 어두운 던전 '파티 경험치' 버프처럼: 영웅에게 HB_FOG_LURE_TT 버프(설명 문구용, upgrade_discount)를
// 출처 bsrc_never_again(24)로 붙임 → 게임이 상태 줄에 tray_never_again 아이콘으로 그리고 설명창에 문구를 보여 줌.
// 왕국에서는 그 아이콘 텍스처를 안개 아이콘으로 바꿔 묶음 (가장 어두운 던전 전용 아이콘이라 겹칠 일 없음)
constexpr DWORD RVA_BuffCopy = 0x482480, RVA_DtorA = 0x2345D0, RVA_VecDtor = 0xB9FBD0, RVA_DtorElem = 0x2342E0;
constexpr DWORD OFF_ActorBuffs = 0x460, BUFF_SIZE = 0x418, OFF_BuffSource = 0x54; constexpr int SRC_NEVER_AGAIN = 21;   // bsrc_completed_darkest_dungeon_quest_party_hero (tray_resolve_xp_bonus)
static BYTE* HeroFindBuff(BYTE* hero, const char* id) {
    BYTE* b = *(BYTE**)(hero + OFF_ActorBuffs); BYTE* e = *(BYTE**)(hero + OFF_ActorBuffs + 8);
    if (!b || e < b || (e - b) / BUFF_SIZE > 200) return nullptr;
    size_t n = strlen(id);
    for (BYTE* p = b; p < e; p += BUFF_SIZE) {
        if (!Readable(p, 0x80)) return nullptr;
        for (int o = 0; o + (int)n < 0x70; ++o) if (memcmp(p + o, id, n) == 0 && p[o + n] == 0) return p;
    }
    return nullptr;
}
static bool HeroHasBuff(BYTE* hero, const char* id) {
    BYTE* p = HeroFindBuff(hero, id);
    if (p && *(int*)(p + OFF_BuffSource) != SRC_NEVER_AGAIN) { Log("안개 버프 출처 고침 %d → %d", *(int*)(p + OFF_BuffSource), SRC_NEVER_AGAIN); *(int*)(p + OFF_BuffSource) = SRC_NEVER_AGAIN; }
    return p != nullptr;
}
static void AddFogBuffs() {
    static BYTE* def = nullptr; if (!def) def = FindBuffDef(Hash("HB_FOG_LURE_TT"));
    if (!def) { static bool once = false; if (!once) { once = true; Log("안개 버프 정의를 못 찾음 (HB_FOG_LURE_TT)"); } return; }
    BYTE* raid = *(BYTE**)(g_base + RVA_Battle); if (!Readable(raid, 0x18)) return;
    BYTE** hb = *(BYTE***)(raid + 0x8); BYTE** he = *(BYTE***)(raid + 0x10);
    if (!Readable(hb, 8) || he < hb || he - hb > 8) return;
    for (BYTE** it = hb; it < he; ++it) {
        BYTE* hero = *it; if (!Readable(hero, 0x1300)) continue;
        if (HeroHasBuff(hero, "HB_FOG_LURE_TT")) continue;
        alignas(16) static BYTE tmp[0x500]; memset(tmp, 0, sizeof tmp);
        ((void* (*)(void*, void*))(g_base + RVA_BuffCopy))(tmp, def);
        *(int*)(tmp + OFF_BuffSource) = SRC_NEVER_AGAIN;
        BYTE** vt = *(BYTE***)hero;
        ((void (*)(void*, void*, int, bool))vt[0x68 / 8])(hero, tmp, 0, true);
        ((void (*)(void*))(g_base + RVA_DtorA))(tmp + 0x3B0);
        ((void (*)(void*, size_t, size_t, void*))(g_base + RVA_VecDtor))(tmp + 0x158, 0x18, 0x19, g_base + RVA_DtorElem);
        Log("안개 버프 붙임: 영웅 %p (붙은 뒤 확인 %d)", hero, (int)HeroHasBuff(hero, "HB_FOG_LURE_TT"));
    }
}
static void FogFrame(TownState st) {
    bool on = st == TownState::None && InKingdom();
    g_fogSwap = false;
    static const bool kFogBuffEnabled = false;   // 게임 상태 줄 방식: 아이콘이 안 떠서 일단 끔
    if (!kFogBuffEnabled) return;
    static ULONGLONG seenT = 0;
    if (!on) { seenT = 0; return; }
    // 불러오기 화면이 끝나고 실제 원정 화면(영웅 체력바)이 보인 뒤 2초 지나서 붙임
    static int f = 0; ++f;
    if (f % 15 == 0) {   // 이전 판에서 다른 출처로 붙은 안개 버프는 바로 고침
        BYTE* raid = *(BYTE**)(g_base + RVA_Battle);
        if (Readable(raid, 0x18)) { BYTE** hb = *(BYTE***)(raid + 0x8); BYTE** he = *(BYTE***)(raid + 0x10);
            if (Readable(hb, 8) && he >= hb && he - hb <= 8) for (BYTE** it = hb; it < he; ++it) if (Readable(*it, 0x1300)) HeroHasBuff(*it, "HB_FOG_LURE_TT"); }
    }
    if (seenT == 0) { if (f % 15 == 0) { ScanFogBars(); if (!g_fogBars.empty()) { seenT = NowMs(); Log("원정 화면 확인 → 2초 뒤 안개 버프"); } } return; }
    if (NowMs() - seenT < 2000) return;
    if (f % 30 == 0) AddFogBuffs();
}
// ---------------------------------------------------------------- 튕김 기록 (주소 → Darkest.exe RVA)
static LONG WINAPI HbCrash(EXCEPTION_POINTERS* ep) {
    if (!ep || !ep->ExceptionRecord) return EXCEPTION_CONTINUE_SEARCH;
    DWORD code = ep->ExceptionRecord->ExceptionCode;
    if (code != EXCEPTION_ACCESS_VIOLATION && code != EXCEPTION_ILLEGAL_INSTRUCTION && code != 0xC0000409) return EXCEPTION_CONTINUE_SEARCH;
    static int n = 0; if (n++ > 3) return EXCEPTION_CONTINUE_SEARCH;
    auto rva = [](ULONG_PTR a) -> long long { HMODULE m = nullptr; GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)a, &m);
        return m == GetModuleHandleW(nullptr) ? (long long)(a - (ULONG_PTR)m) : (m ? -(long long)(a - (ULONG_PTR)m) : 0); };
    ULONG_PTR ip = (ULONG_PTR)ep->ExceptionRecord->ExceptionAddress;
    Log("!! 예외 %08lX 주소 %p (exe RVA %llX) 읽기/쓰기 %p", code, (void*)ip, rva(ip), ep->ExceptionRecord->NumberParameters > 1 ? (void*)ep->ExceptionRecord->ExceptionInformation[1] : nullptr);
    ULONG_PTR* sp = (ULONG_PTR*)ep->ContextRecord->Rsp; int k = 0;
    for (int i = 0; i < 400 && k < 12; ++i) { if (!Readable(sp + i, 8)) break; long long r = rva(sp[i]); if (r > 0x1000 && r < 0xC00000) { Log("   스택 exe+%llX", r); ++k; } }
    return EXCEPTION_CONTINUE_SEARCH;
}
static bool Install() {
    HMODULE exe = GetModuleHandleW(nullptr); g_base = (BYTE*)exe;
    auto nt = (IMAGE_NT_HEADERS*)(g_base + ((IMAGE_DOS_HEADER*)exe)->e_lfanew);
    Log("Darkest.exe stamp 0x%08lX", nt->FileHeader.TimeDateStamp);
    if (nt->FileHeader.TimeDateStamp != kStamp) { Log("게임 버전이 달라서 꺼짐 (기대 0x%08lX)", kStamp); return false; }
    // 원본 출정 지도 배경 (비교용) + 양피지 + 이름표
    std::wstring game = g_exeDir.substr(0, g_exeDir.find_last_of(L"\\/")); game = game.substr(0, game.find_last_of(L"\\/"));
    if (!LoadPng(game + L"\\campaign\\town\\quest_select\\quest_select.background.png", g_qsRef)) Log("원본 출정 지도 배경을 못 읽음");
    if (LoadPng(game + L"\\campaign\\town\\quest_select\\quest_select_explore_1.png", g_explT)) BuildIconSamples(); else Log("탐험 아이콘 원본을 못 읽음");
    { std::wstring modRoot = g_myDir.substr(0, g_myDir.find_last_of(L"\\/"));
      const wchar_t* nm[2] = { L"\\campaign\\town\\quest_select\\quest_select_plot_hb_rift.png", L"\\campaign\\town\\quest_select\\quest_select_plot_hb_return.png" };
      for (int i = 0; i < 2; ++i) { if (LoadPng(modRoot + nm[i], g_gateImg[i])) BuildSamplesFrom(g_gateImg[i], g_gateSmp[i]); else Log("입구 원정 아이콘 그림 못 읽음 (%d)", i); }
      Log("입구 아이콘 비교점: 어긋난 세계 %d / 영지 %d", (int)g_gateSmp[0].size(), (int)g_gateSmp[1].size()); }
    if (!LoadPng(game + L"\\campaign\\town\\provision\\provision.background.png", g_provRef)) Log("보급 화면 배경을 못 읽음");
    {   // 다른 모드가 바꾼 같은 이름 배경 그림 (mods\\*, 창작마당 262060\\*)
        std::wstring common = game.substr(0, game.find_last_of(L"\\/"));
        std::wstring roots[2] = { game + L"\\mods", common.substr(0, common.find_last_of(L"\\/")) + L"\\workshop\\content\\262060" };
        int nq = 0, np = 0;
        for (auto& r : roots) {
            WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW((r + L"\\*").c_str(), &fd); if (h == INVALID_HANDLE_VALUE) continue;
            do {
                if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || fd.cFileName[0] == L'.') continue;
                std::wstring m = r + L"\\" + fd.cFileName;
                if (g_qsAlt.size() < 64 && LoadAlt(m + L"\\campaign\\town\\quest_select\\quest_select.background.png", g_qsAlt)) nq++;
                if (g_provAlt.size() < 64 && LoadAlt(m + L"\\campaign\\town\\provision\\provision.background.png", g_provAlt)) np++;
            } while (FindNextFileW(h, &fd));
            FindClose(h);
        }
        Log("다른 모드 배경 그림 후보: 출정 지도 %d, 보급 화면 %d", nq, np);
    }
    if (!LoadPng(game + L"\\overlays\\tray_resolve_xp_bonus.png", g_naRef)) Log("tray_resolve_xp_bonus 원본을 못 읽음");
    g_ours = { Hash("hb_estate"), Hash("hb_kingdom"), Hash("hb_magitech"), Hash("hb_colossus"), Hash("hb_observatory") }; g_gate = Hash("hb_rift"); g_gateBack = Hash("hb_estate");
    Log("우리 던전 해시: hb_estate %08X hb_kingdom %08X / crypts %08X weald %08X", Hash("hb_estate"), Hash("hb_kingdom"), Hash("crypts"), Hash("weald"));
    AddVectoredExceptionHandler(0, HbCrash);
    if (MH_Initialize() != MH_OK) { Log("MinHook 초기화 실패"); return false; }
    hbs::Install(g_myDir, Log);   // 우리 ogg 효과음
    HMODULE gl = GetModuleHandleW(L"opengl32.dll");
    void* pb = gl ? (void*)GetProcAddress(gl, "glBindTexture") : nullptr;
    void* pt = gl ? (void*)GetProcAddress(gl, "glTexImage2D") : nullptr;
    bool ok1 = pb && MH_CreateHook(pb, (void*)&Hook_Bind, (void**)&o_Bind) == MH_OK && MH_EnableHook(pb) == MH_OK;
    bool ok2 = pt && MH_CreateHook(pt, (void*)&Hook_TexImage, (void**)&o_TexImage) == MH_OK && MH_EnableHook(pt) == MH_OK;
    Log("GL 후킹: glBindTexture %s, glTexImage2D %s", ok1 ? "OK" : "실패", ok2 ? "OK" : "실패");
    { void* t = g_base + RVA_CurioQuirk; const BYTE sig[] = {0x48,0x89,0x5C,0x24,0x18,0x55,0x56,0x57};
      bool okc = memcmp(t, sig, sizeof sig) == 0 && MH_CreateHook(t, (void*)&Hook_CurioQuirk, (void**)&o_CurioQuirk) == MH_OK && MH_EnableHook(t) == MH_OK;
      Log("왕국 안개 골동품 후킹: %s", okc ? "OK" : "실패"); }
    p_BindFB = (PFN_BindFB)SDL_GL_GetProcAddress("glBindFramebuffer");
    p_UseProgram = (PFN_UseProgram)SDL_GL_GetProcAddress("glUseProgram");
    p_BindBuffer = (PFN_BindBuffer)SDL_GL_GetProcAddress("glBindBuffer");
    p_BindVA = (PFN_BindVA)SDL_GL_GetProcAddress("glBindVertexArray");
    p_ActiveTex = (PFN_ActiveTex)SDL_GL_GetProcAddress("glActiveTexture");
    Img& parch = g_parchImg;
    if (LoadPng(g_myDir + L"\\images\\parchment_map.png", parch)) g_parchTex = MakeTex(parch); else Log("양피지 지도 그림 없음");
    if (LoadPng(g_myDir + L"\\images\\tray_hb_fog.png", g_fogImg)) g_fogTex = MakeTex(g_fogImg); else Log("안개 아이콘 그림 없음");
    { bool ko = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_KOREAN;
      if (LoadPng(g_myDir + (ko ? L"\\images\\tip_hb_fog_ko.png" : L"\\images\\tip_hb_fog_en.png"), g_fogTip)) g_fogTipTex = MakeTex(g_fogTip); else Log("안개 설명 그림 없음"); }
    if (LoadPng(g_myDir + L"\\images\\town_label.png", g_label)) g_labelTex = MakeTex(g_label); else Log("이름표 그림 없음");
    { Img wpx; wpx.w = wpx.h = 2; wpx.px.assign(16, 255); g_whiteTex = MakeTex(wpx); }
    if (LoadPng(g_myDir + L"\\images\\quest_select_hb_rift.png", g_riftIcon)) g_riftIconTex = MakeTex(g_riftIcon); else Log("어긋난 세계 아이콘 그림 없음");
    if (FILE* f = _wfopen((g_myDir + L"\\images\\quest_select_hb_rift.txt").c_str(), L"r")) { fscanf(f, "%f %f %f", &g_riftDx, &g_riftDy, &g_riftSz); fclose(f); }
    if (LoadPng(g_myDir + L"\\images\\quest_select_hb_return.png", g_backIcon)) g_backIconTex = MakeTex(g_backIcon); else Log("영지 입구 아이콘 그림 없음");
    if (LoadPng(g_myDir + L"\\images\\panel_hb_rift.png", g_panelRift)) g_panelRiftTex = MakeTex(g_panelRift); else Log("어긋난 세계 설명창 그림 없음");
    if (LoadPng(g_myDir + L"\\images\\panel_hb_return.png", g_panelBack)) g_panelBackTex = MakeTex(g_panelBack); else Log("원래 세계 설명창 그림 없음");
    Log("어긋난 세계 아이콘: tex %u, 위치 +%.0f +%.0f 크기 %.0f", g_riftIconTex, g_riftDx, g_riftDy, g_riftSz);
    Log("준비 완료 (양피지 tex %u, 이름표 tex %u)", g_parchTex, g_labelTex);
    return ok1;
}

extern "C" __declspec(dllexport) void DDPLUG_OnFrame(SDL_Window* w) {
    g_win = w;
    if (!g_tried) { g_tried = true; g_ok = Install(); }
    if (!g_ok) return;
    bool on = ModOn();
    TownState st = ReadState();
    static DWORD lastVt = 1; static int lastOn = -1;
    if (st != g_state || g_stateVt != lastVt) { Log("영지 상태 %d → %d (번호 %d, %s 0x%X)", (int)g_state, (int)st, g_stateIdx, VtName(g_stateVt), g_stateVt); g_state = st; lastVt = g_stateVt; }
    if ((int)on != lastOn) { Log("모드 목록에서 흐릿한 경계선: %s", on ? "켜짐" : "꺼짐"); lastOn = on; }
    bool qsSeen = g_qsBound; g_qsBound = 0;
    static int qsAgo = 9999; qsAgo = qsSeen ? 0 : qsAgo + 1;
    bool qsOpen = qsAgo < 3;                       // 출정 지도 배경이 최근에 그려졌음 = 지도가 열려 있음
    if (qsOpen) { if (g_qsRun == 0) g_qsLastRun = 0; g_qsRun++; } else if (g_qsRun) { g_qsLastRun = g_qsRun; g_qsRun = 0; }
    bool provSeen = g_provBound; g_provBound = 0;
    static int provAgo = 9999; provAgo = provSeen ? 0 : provAgo + 1;
    static bool lastProv = false; bool provOpen = provAgo < 15;
    if (provOpen != lastProv) { Log("보급 화면 %s", provOpen ? "보임" : "사라짐"); lastProv = provOpen; if (provOpen) g_provOnT = NowMs(); }
    static bool lastQs = false;
    ++g_frame;
    bool qsClosedNow = lastQs && !qsOpen;
    if (qsOpen != lastQs) { Log("출정 지도 화면 %s", qsOpen ? "보임" : "사라짐"); lastQs = qsOpen; if (qsOpen) { g_ovOffT = 0; g_selT = NowMs(); } }
    g_lastQsOpen = qsOpen; g_lastProvOpen = provOpen;
    if (!on) { LiftLevelLimit(false); if (g_mode == Mode::Hazy) ApplyLayout(Mode::Normal); g_hazy = false; g_swapBg = false; return; }
    FogFrame(st);

    // 출정 버튼 자동 누르기 (프레임마다 한 단계)
    if (g_openStep > 0) {
        int ex, ey; EmbarkWin(ex, ey);
        g_injecting = true;
        // 2026-12-25 10:50 가끔 출정 대신 영지 건물(역마차·대장간·묘지) 창이 열림 -> 출정 자동 누르기가 영지 화면 위 건물을 누른 것.
        //   누르기 전: 영지가 아무 창도 없는 상태(Null/ChooseBuilding)일 때만 누름. 누른 뒤 건물 창이 열리면 ESC 로 닫고 자동 누르기 그만.
        bool townFree = (st == TownState::Idle);
        bool bldOpen = (st == TownState::Other && g_stateVt != 0 && g_stateVt != 0xE7EE88);
        if (bldOpen && g_openStep >= 2) {
            Log("출정 자동 누르기 중 영지 창이 열림(%s) -> ESC 로 닫고 그만", VtName(g_stateVt));
            PushKey(SDL_KEYDOWN, SDLK_ESCAPE, SDL_SCANCODE_ESCAPE); PushKey(SDL_KEYUP, SDLK_ESCAPE, SDL_SCANCODE_ESCAPE);
            g_hazy = !g_hazy; ApplyLayout(g_hazy ? Mode::Hazy : Mode::Normal); g_gateBusy = false; g_openStep = 0;
        }
        else switch (g_openStep) {
            // 2026-12-25 22:30 사용자: 아직도 가끔 역마차·묘지 창이 열림 (로그: 영지 상태는 계속 Idle -> 건물 창은 영지 상태로 안 잡힘).
            //   (1) 영지가 20프레임 연속 Idle 일 때만 누름 (지도 닫히는 화면 전환 중엔 출정 버튼이 아직 안 받아서 클릭이 뒤의 건물로 감)
            //   (2) 누르는 동안(1~4단계) 진짜 마우스 움직임/클릭은 게임에 안 넘김 (사이에 진짜 움직임이 끼면 마우스 밑 건물이 눌림) - DDPLUG_OnEvent
            //   (3) 버튼 위로 옮긴 뒤 2프레임 기다렸다가 누름
            case 1: { static int freeRun = 0; if (!townFree) { freeRun = 0; if (++g_openWait > 600) { Log("영지가 다른 창 상태(%s) -> 출정 자동 누르기 취소", VtName(g_stateVt)); g_openStep = 0; } break; }
                    if (++freeRun < 20) break; freeRun = 0;
                    g_openWait = 0; PushMouse(SDL_MOUSEMOTION, ex, ey); g_openStep = 2; g_openHold = 0; break; }
            case 2: if (++g_openHold < 3) { PushMouse(SDL_MOUSEMOTION, ex, ey); break; }
                    PushMouse(SDL_MOUSEBUTTONDOWN, ex, ey); g_openStep = 3; break;
            case 3: PushMouse(SDL_MOUSEBUTTONUP, ex, ey); g_openStep = 4; g_openWait = 0; g_openClickT = NowMs(); g_transT = g_trans ? g_transT : NowMs(); break;
            case 4: PushMouse(SDL_MOUSEMOTION, g_winMx, g_winMy); g_openStep = 5; break;
            case 5:
                if (qsOpen) { Log("흐릿한 경계선 지도 열림"); g_openStep = 0; }
                else if (g_openTries < 3 && NowMs() - g_openClickT > 1000) { ++g_openTries; Log("  출정 지도가 아직 안 열림 → 출정 다시 누름 (%d)", g_openTries); g_openStep = 1; }
                else if (++g_openWait > 300 && NowMs() - g_transT > 5000 && g_openTries >= 3) { Log("출정 지도가 안 열림 → 취소"); g_hazy = false; ApplyLayout(Mode::Normal); g_openStep = 0; }
                break;
        }
        g_injecting = false;
    }
    // 지도 아이콘으로 바꾸기: ESC 로 닫고 → 닫히면 출정 다시 누름
    if (g_toggleStep == 1) { g_injecting = true; PushKey(SDL_KEYDOWN, SDLK_ESCAPE, SDL_SCANCODE_ESCAPE); g_toggleStep = 2; g_injecting = false; }
    else if (g_toggleStep == 2) { g_injecting = true; PushKey(SDL_KEYUP, SDLK_ESCAPE, SDL_SCANCODE_ESCAPE); g_toggleStep = 3; g_toggleWait = 0; g_injecting = false; }
    else if (g_toggleStep == 3) {
        if (!qsOpen) { Log("지도 닫힘 → 0.5초 뒤 다시 열기"); g_toggleStep = 4; g_toggleWait = 0; g_closeT = NowMs(); g_openTries = 0; }
        else if (++g_toggleWait > 120) { Log("ESC 로 지도가 안 닫힘 → 바꾸기 취소"); g_toggleStep = 0; if (g_gateBusy) { g_hazy = !g_hazy; ApplyLayout(g_hazy ? Mode::Hazy : Mode::Normal); } }
    }
    // 2026-12-24 16:20 지도가 닫히는 연출 중에 출정 버튼을 누르면 게임이 무시함(16:12 로그 '출정 지도가 안 열림') -> 0.8초 기다린 뒤 누름
    if (g_toggleStep == 4 && NowMs() - g_closeT > 500) { g_toggleStep = 0; g_openStep = 1; }
    // 모드 유지/해제: 지도 화면이 열렸다가 닫히고 잠시 지나면 끝
    if (st == TownState::None) {
        if (g_hazy) Log("영지를 떠남 → 흐릿한 경계선 모드 끝");
        g_hazy = false; g_mode = Mode::Unknown;
    } else {
        
        if (!g_hazy && g_mode != Mode::Normal) ApplyLayout(Mode::Normal);
    }
    // 입구 원정('어긋난 세계' / '영지')이 골라진 채 출정 준비 → 검은 화면, 지도 바꾸기
    // - 클릭 타이밍 대신 "지도가 닫혔고 ESC 로 닫은 게 아님" 또는 "보급 화면이 떴음"으로 판단 (프레임 수와 무관)
    // - 게임은 지도를 다시 열어도 전에 고른 원정을 기억하므로 g_sel 도 지도를 닫아도 유지
    bool selGate = g_sel && (g_sel == g_gate || g_sel == g_gateBack);
    LiftLevelLimit(selGate && st != TownState::None && g_trans == 0);
    bool escRecent = NowMs() - g_escT < 700;
    bool startTrans = false;
    if (g_trans == 0 && g_openStep == 0 && g_toggleStep == 0 && selGate) {
        // (지도가 닫힌 것만으로는 시작하지 않음: 뒤로 가기 버튼으로 닫아도 지도가 닫히므로. 보급 화면이 떠야 시작)
        if ((provOpen || st == TownState::Provisions) && !qsOpen && g_qsLastRun >= 15) startTrans = true;   // 지도가 15프레임 넘게 보였다 닫힌 경우만 (12-18 패치)
    }
    if (startTrans) {
        bool toHazy = (g_sel == g_gate);
        g_hazy = toHazy; ApplyLayout(g_hazy ? Mode::Hazy : Mode::Normal);
        Log("출정 준비 → 검은 화면, %s 지도로 (보급 %d, 상태 %d)", g_hazy ? "흐릿한 경계선" : "원래", (int)provOpen, (int)st);
        g_trans = 1; g_transF = 0; g_transPhaseF = 0; g_transT = NowMs(); g_transTriedOpen = false;
        g_sel = 0;   // 바뀐 지도에서는 선택을 새로 받음
    }
    if (g_trans) {
        ++g_transF; ++g_transPhaseF;
        ULONGLONG el = NowMs() - g_transT;
        switch (g_trans) {
            case 1:   // 보급 화면이 뜨길 기다림 (안 보이면 1.5초 뒤 진행)
                // 보급 화면이 다 열리기 전에 ESC 를 보내면 게임이 무시함 → 화면이 뜨고 0.9초 기다린 뒤 ESC
                if (provOpen && NowMs() - g_provOnT > 700) { g_trans = 2; g_transT = NowMs(); g_escTries = 0; Log("  보급 화면 보임 → ESC"); }
                else if (!provOpen && st != TownState::Provisions && el > 2500) {   // 보급 화면이 안 뜸 (X 버튼으로 닫았거나 입장 거절) → 바꾸지 않고 되돌림
                    g_hazy = !g_hazy; ApplyLayout(g_hazy ? Mode::Hazy : Mode::Normal);
                    Log("  보급 화면이 안 떠서 취소"); g_trans = 0;
                }
                break;
            case 2: g_injecting = true; PushKey(SDL_KEYDOWN, SDLK_ESCAPE, SDL_SCANCODE_ESCAPE); g_injecting = false; g_trans = 3; break;
            case 3: g_injecting = true; PushKey(SDL_KEYUP, SDLK_ESCAPE, SDL_SCANCODE_ESCAPE); g_injecting = false; g_trans = 4; g_transT = NowMs(); break;
            case 4:   // 바뀐 지도로 다시 열리길 기다림
                if (qsOpen && g_openStep == 0) { Log("  바뀐 지도 열림"); g_trans = 5; g_transT = NowMs(); }
                else if ((provOpen || st == TownState::Provisions) && el > 1200 && g_escTries < 6) {   // ESC 가 안 먹힘 → 다시 보냄
                    ++g_escTries; Log("  보급 화면이 그대로 → ESC 다시 (%d)", g_escTries); g_trans = 2; g_transT = NowMs();
                }
                else if (!g_transTriedOpen && el > 1500 && !provOpen && st != TownState::Provisions && g_openStep == 0) { Log("  영지로 나옴 → 출정 다시 누름"); g_transTriedOpen = true; g_openStep = 1; }
                else if (el > 7000) { Log("  지도가 안 열림 → 검은 화면 걷음"); g_trans = 5; g_transT = NowMs(); }
                break;
            case 5: if (el > 80) { g_trans = 0; } break;
        }
    }
    if (g_gateBusy && g_toggleStep == 0 && g_openStep == 0 && (qsOpen || NowMs() - g_gateT > 12000)) { g_gateBusy = false; Log("입구 원정: 지도 바꾸기 끝 (%s)", qsOpen ? "열림" : "시간 초과"); }
    {   float target = (g_trans && g_trans < 5) || g_gateBusy ? 1.0f : 0.0f;
        g_blackA += (target - g_blackA) * (target > g_blackA ? 0.5f : 0.35f);   // 16:30 전환 빠르게 (0.35/0.22 -> 0.5/0.35)
        if (g_blackA < 0.01f && !g_trans) g_blackA = 0;
    }
    g_swapBg = g_hazy;
    static bool swapLogged = false;
    if (g_hazy && qsOpen && !swapLogged) { swapLogged = true; Log("양피지로 바꿔 그림: tex %u (텍스처 맞음=%d)", g_parchTex, (int)glIsTexture(g_parchTex)); }

    // 폐허 저택 위 이름표
    g_hover = kManorMenu && st == TownState::Idle && !qsOpen && !provOpen && g_openStep == 0 && g_toggleStep == 0 && g_mx >= RX0 && g_mx <= RX1 && g_my >= RY0 && g_my <= RY1;
    g_hoverA += ((g_hover ? 1.0f : 0.0f) - g_hoverA) * 0.25f;
    if (g_hoverA > 0.02f && g_labelTex) {
        float cx = (RX0 + RX1) * 0.5f, ly = RY0 - 40;
        DrawQuad1080(g_labelTex, cx - g_label.w * 0.5f, ly - g_label.h * 0.5f + 60, (float)g_label.w, (float)g_label.h, g_hoverA);
    }
    // 매초 그림 파일 바뀜 확인
    { static ULONGLONG chk = 0, s1 = 0, s2 = 0, s3 = 0, s4 = 0;
      if (NowMs() - chk > 1000) { chk = NowMs();
        if (!s1) s1 = FileStamp(g_myDir + L"\\images\\panel_hb_rift.png");
        if (!s2) s2 = FileStamp(g_myDir + L"\\images\\panel_hb_return.png");
        if (!s3) s3 = FileStamp(g_myDir + L"\\images\\quest_select_hb_rift.png");
        ReloadIfChanged(L"panel_hb_rift.png", g_panelRiftTex, g_panelRift, s1);
        ReloadIfChanged(L"panel_hb_return.png", g_panelBackTex, g_panelBack, s2);
        if (!s4) s4 = FileStamp(g_myDir + L"\\images\\quest_select_hb_return.png");
        ReloadIfChanged(L"quest_select_hb_rift.png", g_riftIconTex, g_riftIcon, s3);
        ReloadIfChanged(L"quest_select_hb_return.png", g_backIconTex, g_backIcon, s4); } }
    // 출정 준비를 누른 직후(지도가 사라지는 중)와 보급 화면에서는 덮개 그림을 그리지 않음
    bool ovOk = g_lastQsOpen && g_trans == 0 && !g_lastProvOpen && (g_ovOffT == 0 || NowMs() - g_ovOffT > 2500);
    // 게임이 고른 원정이 바뀌면 g_sel 갱신 (어긋난 세계 → g_gate, 영지 입구 → g_gateBack, 그 밖 → 1)
    if (g_trans == 0 && g_openStep == 0 && g_toggleStep == 0) {
        std::string pid; int r = GameSelectedQuest(pid);
        static std::string lastKey = "\x01";
        std::string key = pid.empty() ? std::string("<일반 원정>") : pid;
        // 고른 원정이 없거나 못 읽으면(지도 닫힘 등) 아무것도 안 바꿈 → 출정 준비 때도 선택 유지
        if (r >= 0 && key != lastKey) {
            uint32_t ns = 0;
            if (r >= 0) ns = (!g_hazy && pid == "plot_hb_rift") ? g_gate : (g_hazy && pid == "plot_hb_return") ? g_gateBack : 1u;
            if (lastKey != "\x01" || ns == g_gate || ns == g_gateBack) {   // 처음 한 번은 기록만 (출정 후 남아 있던 선택으로 바로 바뀌지 않게)
                if (ns != g_sel) { Log("게임이 고른 원정: %s → %s", key.empty() ? "(없음)" : key.c_str(), ns == g_gate ? "어긋난 세계 입구" : ns == g_gateBack ? "영지 입구" : "입구 아님");
                    if (ns == g_gate || ns == g_gateBack) g_selT = NowMs(); g_sel = ns; }
            }
            lastKey = key;
        }
    }
    // 입구 원정을 골랐을 때 왼쪽 설명창을 우리 그림으로 통째로 덮기 (게임 설명창 위치 125,132 / 400x843)
    {
        GLuint pt = 0;
        if (ovOk) {
            if (g_mode == Mode::Normal && !g_hazy && g_sel && g_sel == g_gate) pt = g_panelRiftTex;
            else if (g_mode == Mode::Hazy && g_hazy && g_sel && g_sel == g_gateBack) pt = g_panelBackTex;
        }
        static GLuint lastPt = 0;
        if (pt) { if (pt != lastPt) g_panelA = 0.35f; lastPt = pt; g_panelA = std::min(1.0f, g_panelA + 0.12f); }
        else { g_panelA = 0; lastPt = 0; }
        // 2026-12-24 16:10 설명창 전체를 덮지 않고(제목·설명·목표는 게임이 hazyborder 문자열로 직접 씀) 보상 칸 자리만 균열 그림으로 (무한한 수확의 수정 그림처럼)
        //   설명창 그림의 y 518~800 (균열 띠 + 그림 + 아래 글) 을 화면 (125, 650) 에
        if (pt) { const Img& im = pt == g_panelRiftTex ? g_panelRift : g_panelBack; float vis = MapVisibility(g_hazy ? g_parchImg : g_qsRef); static int vl = 0; if (vis < 0.98f && vl++ < 30) Log("설명창: 지도 밝기 %.2f", vis);
          if (im.h >= 800) DrawQuadUV1080(pt, 125, 650, (float)im.w, 282.f, 0.f, 518.f / im.h, 1.f, 800.f / im.h, std::min(g_panelA, vis)); }
    }
    // '어긋난 세계' 원정 아이콘을 새 그림으로 덮기 (원래 지도에서 출정 지도가 열려 있을 때만)
    // 입구 원정 아이콘은 모드 파일(campaign/town/quest_select/quest_select_plot_hb_rift.png 등)로 게임이 직접 그림
    if (g_blackA > 0.005f && g_whiteTex) DrawQuad1080(g_whiteTex, -2000, -2000, 6000, 5000, std::min(1.0f, g_blackA), 0.0f);
}

extern "C" __declspec(dllexport) int DDPLUG_OnEvent(SDL_Event* ev) {
    if (!g_ok || !ev || g_injecting) return 0;
    // 출정 자동 누르기 중(1~4단계)에는 진짜 마우스 입력을 게임에 안 넘김 (가짜 입력은 which == kFakeId)
    if (g_openStep >= 1 && g_openStep <= 4) {
        if (ev->type == SDL_MOUSEMOTION && ev->motion.which != kFakeId) { g_winMx = ev->motion.x; g_winMy = ev->motion.y; return 1; }
        if ((ev->type == SDL_MOUSEBUTTONDOWN || ev->type == SDL_MOUSEBUTTONUP) && ev->button.which != kFakeId) return 1;
    }
    bool fake = (ev->type == SDL_MOUSEMOTION && ev->motion.which == kFakeId) ||
                ((ev->type == SDL_MOUSEBUTTONDOWN || ev->type == SDL_MOUSEBUTTONUP) && ev->button.which == kFakeId) ||
                ((ev->type == SDL_KEYDOWN || ev->type == SDL_KEYUP) && ev->key.padding2 == 0x5A);
    if (fake) return 0;
    // 2026-12-24 16:10 입구 원정을 고른 채 지도에서 '원정 준비' -> 게임에 안 넘기고 바로 지도 바꾸기 (보급 화면으로 안 감)
    if ((ev->type == SDL_MOUSEBUTTONDOWN || ev->type == SDL_MOUSEBUTTONUP) && ev->button.button == SDL_BUTTON_LEFT && g_lastQsOpen && !g_lastProvOpen &&
        g_trans == 0 && !g_gateBusy && g_openStep == 0 && g_toggleStep == 0) {
        bool gateSel = (!g_hazy && g_sel == g_gate) || (g_hazy && g_sel == g_gateBack);
        float k, ox, oy; Map1080(k, ox, oy);
        float cx = (ev->button.x - ox) / k, cy = (ev->button.y - oy) / k;
        if (gateSel && std::fabs(cx - EMBARK_X) < 130 && std::fabs(cy - EMBARK_Y) < 60) {
            if (ev->type == SDL_MOUSEBUTTONUP) {
                g_hazy = !g_hazy; ApplyLayout(g_hazy ? Mode::Hazy : Mode::Normal);
                g_gateBusy = true; g_gateT = NowMs(); g_toggleStep = 1; g_sel = 0;
                Log("입구 원정 + 원정 준비 → 보급 없이 %s 지도로 (지도 닫고 다시 열기)", g_hazy ? "흐릿한 경계선" : "원래");
            }
            return 1;
        }
    }
    // 진짜 클릭 기록 (아이콘 위치 맞추기용)
    if (ev->type == SDL_MOUSEBUTTONUP && ev->button.button == SDL_BUTTON_LEFT) {
        float k, ox, oy; Map1080(k, ox, oy);
        float cx = (ev->button.x - ox) / k, cy = (ev->button.y - oy) / k;
        if (g_lastQsOpen && std::fabs(cx - EMBARK_X) < 130 && std::fabs(cy - EMBARK_Y) < 60) g_ovOffT = NowMs();   // 지도에서 출정 준비
        if (g_lastQsOpen && cx < 320 && cy < 150) g_ovOffT = NowMs();   // 왼쪽 위 뒤로 가기(<<) 버튼
        static int clickLogs = 0; if (g_lastQsOpen || clickLogs++ < 15) Log("클릭 (%.0f, %.0f)%s", cx, cy, g_lastQsOpen ? " [출정 지도]" : "");
        // 영지에서 진짜 출정 버튼 → 항상 원래 지도
        if (!g_lastQsOpen && !g_lastProvOpen && g_openStep == 0 && g_toggleStep == 0 &&
            std::fabs(cx - EMBARK_X) < 130 && std::fabs(cy - EMBARK_Y) < 60 && g_hazy) {
            g_hazy = false; ApplyLayout(Mode::Normal); Log("출정 버튼 → 원래 지도");
        }
    }

    if (g_trans && (ev->type == SDL_MOUSEBUTTONDOWN || ev->type == SDL_MOUSEBUTTONUP || ev->type == SDL_KEYDOWN || ev->type == SDL_KEYUP)) return 1;   // 바꾸는 동안 입력 막기
    if (ev->type == SDL_KEYDOWN && ev->key.keysym.sym == SDLK_ESCAPE) { g_lastEscF = g_frame; g_escT = NowMs(); if (g_lastQsOpen) g_ovOffT = NowMs(); }
    if (ev->type == SDL_MOUSEBUTTONUP && ev->button.button == SDL_BUTTON_RIGHT) { g_lastEscF = g_frame; g_escT = NowMs(); if (g_lastQsOpen) g_ovOffT = NowMs(); }
    // 원정 고르기는 이제 클릭 위치가 아니라 게임이 실제로 고른 원정(GameSelectedQuest)으로 판단 (DDPLUG_OnFrame)
    if (ev->type == SDL_MOUSEBUTTONUP && ev->button.button == SDL_BUTTON_LEFT && g_lastQsOpen) g_lastClickF = g_frame;
    if (ev->type == SDL_MOUSEMOTION) {
        float k, ox, oy; Map1080(k, ox, oy);
        if (g_openStep == 0 || g_openStep >= 5) { g_winMx = ev->motion.x; g_winMy = ev->motion.y; }
        g_mx = (ev->motion.x - ox) / k; g_my = (ev->motion.y - oy) / k;
    }
    if ((ev->type == SDL_MOUSEBUTTONDOWN || ev->type == SDL_MOUSEBUTTONUP) && ev->button.button == SDL_BUTTON_LEFT && g_hover) {
        if (ev->type == SDL_MOUSEBUTTONUP) {
            Log("흐릿한 경계선 클릭 → 출정 지도 열기");
            g_hazy = true; ApplyLayout(Mode::Hazy); g_openStep = 1;
        }
        return 1;   // 게임에는 안 넘김
    }
    return 0;
}
extern "C" __declspec(dllexport) void DDPLUG_OnContextDestroyed(SDL_GLContext) { g_fogTex = 0; g_fogTipTex = 0; g_parchTex = 0; g_labelTex = 0; g_whiteTex = 0; g_riftIconTex = 0; g_backIconTex = 0; g_panelRiftTex = 0; g_panelBackTex = 0; }

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(inst);
        wchar_t p[MAX_PATH]; GetModuleFileNameW(nullptr, p, MAX_PATH); std::wstring s(p); g_exeDir = s.substr(0, s.find_last_of(L"\\/"));
        GetModuleFileNameW(inst, p, MAX_PATH); s = p; g_myDir = s.substr(0, s.find_last_of(L"\\/"));
        g_log = _wfopen((g_exeDir + L"\\hazy_border.log").c_str(), L"w");
        Log("흐릿한 경계선 플러그인 로드됨: %s", U8(g_myDir).c_str());
    } else if (reason == DLL_PROCESS_DETACH) { if (g_log) { Log("종료"); fclose(g_log); g_log = nullptr; } }
    return TRUE;
}
