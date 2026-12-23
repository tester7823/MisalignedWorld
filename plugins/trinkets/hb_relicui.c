// hb_relicui.c - 대장간 특수 아이템 NPC 창 (hb_trinkets.c 안에 #include 됨)
// 5단계-1 (2026-12-16): 대장간 화면 알아내기 + 주황 전환 버튼 + 빈 NPC 화면(파랑·보라 칸, 3줄 x 10칸 자리, 초록 보관함 버튼 자리)
//   - 대장간 화면: 영지 상태 번호로는 안 잡혀서(건물 창은 상태가 아님) 화면 픽셀로 판단 -> 대장장이 초상화 8점 색이 맞으면 대장간
//   - 그리기: OnFrame 끝에서 GL 즉시 모드로 덮어 그림 (hazy_border 의 DrawQuad1080 과 같은 방식, 1920x1080 기준 좌표)
//   - 입력: OnEvent 에서 왼쪽 클릭을 받아 버튼 처리, NPC 화면일 때 덮은 곳 클릭은 게임에 안 넘김
// 그림 파일: dd_plugins\hb_relicui\*.raw ("HBRW" + 폭 u32 + 높이 u32 + RGBA) - PNG 를 미리 바꿔 둔 것

// hb_relicui_text.h 는 20:10 부터 hb_trinkets.c 위쪽(옵션 표 앞)에서 include
typedef unsigned int GLuint_; typedef int GLint_; typedef unsigned int GLenum_;
#define GLAPI_ __stdcall
typedef void (GLAPI_ *glGetIntegerv_t)(GLenum_, GLint_*);
typedef void (GLAPI_ *glReadPixels_t)(GLint_, GLint_, GLint_, GLint_, GLenum_, GLenum_, void*);
typedef void (GLAPI_ *glPixelStorei_t)(GLenum_, GLint_);
typedef void (GLAPI_ *glPushAttrib_t)(GLenum_);
typedef void (GLAPI_ *glVoid_t)(void);
typedef void (GLAPI_ *glEnum_t)(GLenum_);
typedef void (GLAPI_ *glOrtho_t)(double, double, double, double, double, double);
typedef void (GLAPI_ *glViewport_t)(GLint_, GLint_, GLint_, GLint_);
typedef void (GLAPI_ *glBlendFunc_t)(GLenum_, GLenum_);
typedef void (GLAPI_ *glBindTexture_t)(GLenum_, GLuint_);
typedef void (GLAPI_ *glGenTextures_t)(GLint_, GLuint_*);
typedef void (GLAPI_ *glTexImage2D_t)(GLenum_, GLint_, GLint_, GLint_, GLint_, GLint_, GLenum_, GLenum_, const void*);
typedef void (GLAPI_ *glTexParameteri_t)(GLenum_, GLenum_, GLint_);
typedef void (GLAPI_ *glTexEnvi_t)(GLenum_, GLenum_, GLint_);
typedef void (GLAPI_ *glColor4f_t)(float, float, float, float);
typedef void (GLAPI_ *glVertex2f_t)(float, float);
typedef void (GLAPI_ *glTexCoord2f_t)(float, float);
typedef void (GLAPI_ *glBindFB_t)(GLenum_, GLuint_);
typedef void (GLAPI_ *glUint_t)(GLuint_);
typedef void (GLAPI_ *glBindBuf_t)(GLenum_, GLuint_);
typedef void* (GLAPI_ *wglGPA_t)(const char*);
typedef void (*SDL_GetSize_t)(void*, int*, int*);

static glGetIntegerv_t gl_GetIntegerv; static glReadPixels_t gl_ReadPixels; static glPixelStorei_t gl_PixelStorei;
static glPushAttrib_t gl_PushAttrib; static glVoid_t gl_PopAttrib, gl_PushMatrix, gl_PopMatrix, gl_LoadIdentity, gl_End;
static glEnum_t gl_MatrixMode, gl_Enable, gl_Disable, gl_Begin; static glOrtho_t gl_Ortho; static glViewport_t gl_Viewport;
static glBlendFunc_t gl_BlendFunc; static glBindTexture_t gl_BindTexture; static glGenTextures_t gl_GenTextures;
static glTexImage2D_t gl_TexImage2D; static glTexParameteri_t gl_TexParameteri; static glTexEnvi_t gl_TexEnvi;
static glColor4f_t gl_Color4f; static glVertex2f_t gl_Vertex2f; static glTexCoord2f_t gl_TexCoord2f;
static glBindFB_t gl_BindFB; static glUint_t gl_UseProgram, gl_BindVA, gl_ActiveTex; static glBindBuf_t gl_BindBuf;
static SDL_GetSize_t sdl_GetWindowSize, sdl_GetDrawableSize;
typedef short (__stdcall *GetKeyState_t)(int); static GetKeyState_t u32_GetKeyState;
static void* g_win; static int g_uiInit;   // 0 아직, 1 준비됨, -1 실패

static int UiResolve(void) {
    void* gl = GetModuleHandleA("opengl32.dll"); if (!gl) return 0;
#define R_(v, n) v = (void*)GetProcAddress(gl, n); if (!v) { Log("NPC 창: GL 함수 못 찾음 " n); return 0; }
    R_(gl_GetIntegerv, "glGetIntegerv") R_(gl_ReadPixels, "glReadPixels") R_(gl_PixelStorei, "glPixelStorei")
    R_(gl_PushAttrib, "glPushAttrib") R_(gl_PopAttrib, "glPopAttrib") R_(gl_PushMatrix, "glPushMatrix") R_(gl_PopMatrix, "glPopMatrix")
    R_(gl_LoadIdentity, "glLoadIdentity") R_(gl_End, "glEnd") R_(gl_MatrixMode, "glMatrixMode") R_(gl_Enable, "glEnable")
    R_(gl_Disable, "glDisable") R_(gl_Begin, "glBegin") R_(gl_Ortho, "glOrtho") R_(gl_Viewport, "glViewport")
    R_(gl_BlendFunc, "glBlendFunc") R_(gl_BindTexture, "glBindTexture") R_(gl_GenTextures, "glGenTextures")
    R_(gl_TexImage2D, "glTexImage2D") R_(gl_TexParameteri, "glTexParameteri") R_(gl_TexEnvi, "glTexEnvi")
    R_(gl_Color4f, "glColor4f") R_(gl_Vertex2f, "glVertex2f") R_(gl_TexCoord2f, "glTexCoord2f")
#undef R_
    wglGPA_t gpa = (wglGPA_t)GetProcAddress(gl, "wglGetProcAddress");
    if (gpa) {
        gl_BindFB = (glBindFB_t)gpa("glBindFramebuffer"); gl_UseProgram = (glUint_t)gpa("glUseProgram");
        gl_BindBuf = (glBindBuf_t)gpa("glBindBuffer"); gl_BindVA = (glUint_t)gpa("glBindVertexArray"); gl_ActiveTex = (glUint_t)gpa("glActiveTexture");
    }
    void* sdl = GetModuleHandleA("SDL2_orig.dll"); if (!sdl) sdl = GetModuleHandleA("SDL2.dll");
    if (!sdl) { Log("NPC 창: SDL2 못 찾음"); return 0; }
    sdl_GetWindowSize = (SDL_GetSize_t)GetProcAddress(sdl, "SDL_GetWindowSize");
    sdl_GetDrawableSize = (SDL_GetSize_t)GetProcAddress(sdl, "SDL_GL_GetDrawableSize");
    if (!sdl_GetWindowSize || !sdl_GetDrawableSize) { Log("NPC 창: SDL 함수 못 찾음"); return 0; }
    void* u32 = GetModuleHandleA("user32.dll"); if (u32) u32_GetKeyState = (GetKeyState_t)GetProcAddress(u32, "GetKeyState");
    return 1;
}

// ---------------------------------------------------------------- 좌표 (1920x1080 기준 <-> 창)
static void UiSizes(int* ww, int* wh, int* dw, int* dh) {
    *ww = 1920; *wh = 1080; if (g_win) sdl_GetWindowSize(g_win, ww, wh);
    *dw = *ww; *dh = *wh; if (g_win) sdl_GetDrawableSize(g_win, dw, dh);
    if (*ww <= 0) *ww = 1920; if (*wh <= 0) *wh = 1080; if (*dw <= 0) *dw = *ww; if (*dh <= 0) *dh = *wh;
}
// 2026-12-21 16:9 가 아닌 화면(16:10, 21:9 등) 대비: 1080 기준 -> 창 좌표 맞추는 방식 3가지 후보.
//   0 = 가운데 맞춤(짧은 쪽에 맞춰 축소, 남는 쪽 가운데) / 1 = 세로 높이에 맞춤, 가로 가운데 / 2 = 가로 폭에 맞춤, 위쪽 붙임
//   16:9 에서는 셋 다 같음. 대장간 초상화 색을 셋 다 시험해 맞는 방식을 기억(g_mapMode)하고 그 방식으로 그림.
static int g_mapMode, g_mapModeLog;
static void Map1080M(int mode, float* k, float* ox, float* oy) {
    int ww, wh, dw, dh; UiSizes(&ww, &wh, &dw, &dh);
    float a = ww / 1920.0f, b = wh / 1080.0f;
    if (mode == 1) { *k = b; *ox = (ww - 1920 * b) * 0.5f; *oy = 0; return; }
    if (mode == 2) { *k = a; *ox = 0; *oy = 0; return; }
    *k = a < b ? a : b;
    *ox = (ww - 1920 * *k) * 0.5f; *oy = (wh - 1080 * *k) * 0.5f;
}
static void Map1080(float* k, float* ox, float* oy) { Map1080M(g_mapMode, k, ox, oy); }

// ---------------------------------------------------------------- 그림
typedef struct { GLuint_ tex; int w, h; } UiTex;
static UiTex g_texWhite, g_texSwitch, g_texSmithBg, g_texNpc, g_texText, g_texIcon;
static UiTex g_texSwapBadge, g_texBagBtn, g_texBagBg, g_texTip, g_texReqLock, g_texReqBuy, g_texReqDone, g_texReqHover, g_texSlotBg, g_texDivider, g_texHGrid;
static void UiMakeTex(UiTex* t, int w, int h, const u8* rgba) {
    GLint_ prev = 0; gl_GetIntegerv(0x8069 /*GL_TEXTURE_BINDING_2D*/, &prev);
    gl_GenTextures(1, &t->tex); gl_BindTexture(0x0DE1, t->tex);
    gl_TexParameteri(0x0DE1, 0x2801, 0x2601); gl_TexParameteri(0x0DE1, 0x2800, 0x2601);   // LINEAR
    gl_TexParameteri(0x0DE1, 0x2802, 0x812F); gl_TexParameteri(0x0DE1, 0x2803, 0x812F);   // CLAMP_TO_EDGE
    gl_PixelStorei(0x0CF5 /*UNPACK_ALIGNMENT*/, 1);
    gl_TexImage2D(0x0DE1, 0, 0x1908, w, h, 0, 0x1908 /*RGBA*/, 0x1401, rgba);
    gl_PixelStorei(0x0CF5, 4);
    gl_BindTexture(0x0DE1, (GLuint_)prev);
    t->w = w; t->h = h;
}
#define RAW_MAX_PX (1024 * 1700)   // 12-17 15:45 글자 그림(text.raw 1024x1419)이 커져서 늘림 (예전 1400*800)
static __attribute__((aligned(16))) u8 g_rawBuf[RAW_MAX_PX * 4 + 16];
static int UiLoadRaw(UiTex* t, const char* name) {
    u16 p[540]; RelicPath(p, name);
    HANDLE h = CreateFileW(p, 0x80000000, 1, 0, 3, 0, 0);
    if (h == (HANDLE)(long long)-1) { char m[120]; char* q = addStr(m, "NPC 창: 그림 파일 없음 "); q = addStr(q, name); *q = 0; Log(m); return 0; }
    DWORD rd = 0; ReadFile(h, g_rawBuf, sizeof(g_rawBuf), &rd, 0); CloseHandle(h);
    if (rd < 12 || g_rawBuf[0] != 'H' || g_rawBuf[1] != 'B' || g_rawBuf[2] != 'R' || g_rawBuf[3] != 'W') return 0;
    int w = *(int*)(g_rawBuf + 4), hh = *(int*)(g_rawBuf + 8);
    if (w <= 0 || hh <= 0 || w * hh > RAW_MAX_PX || rd < (DWORD)(12 + w * hh * 4)) return 0;
    UiMakeTex(t, w, hh, g_rawBuf + 12);
    return 1;
}

// ---------------------------------------------------------------- 그리기 (한 프레임 묶음)
static GLint_ s_fb, s_prog, s_buf, s_va, s_at, s_tb, s_vp[4];
static void UiBegin(void) {
    int ww, wh, dw, dh; UiSizes(&ww, &wh, &dw, &dh);
    gl_GetIntegerv(0x8CA6, &s_fb); gl_GetIntegerv(0x8B8D, &s_prog); gl_GetIntegerv(0x8894, &s_buf);
    gl_GetIntegerv(0x85B5, &s_va); gl_GetIntegerv(0x84E0, &s_at); gl_GetIntegerv(0x0BA2, s_vp);
    if (gl_BindFB) gl_BindFB(0x8D40, 0);
    if (gl_UseProgram) gl_UseProgram(0);
    if (gl_BindBuf) gl_BindBuf(0x8892, 0);
    if (gl_BindVA) gl_BindVA(0);
    if (gl_ActiveTex) gl_ActiveTex(0x84C0);
    gl_GetIntegerv(0x8069, &s_tb);
    gl_PushAttrib(0x000FFFFF /*GL_ALL_ATTRIB_BITS*/);
    gl_MatrixMode(0x1701); gl_PushMatrix(); gl_LoadIdentity(); gl_Ortho(0, ww, wh, 0, -1, 1);
    gl_MatrixMode(0x1700); gl_PushMatrix(); gl_LoadIdentity();
    gl_MatrixMode(0x1702); gl_PushMatrix(); gl_LoadIdentity();
    gl_Viewport(0, 0, dw, dh);
    gl_Disable(0x0B71); gl_Disable(0x0B44); gl_Disable(0x0C11); gl_Disable(0x0B50); gl_Disable(0x0B90);
    gl_Enable(0x0DE1); gl_Enable(0x0BE2); gl_BlendFunc(0x0302, 0x0303);
    gl_TexEnvi(0x2300, 0x2200, 0x2100);   // MODULATE
}
static void UiEnd(void) {
    gl_MatrixMode(0x1702); gl_PopMatrix(); gl_MatrixMode(0x1700); gl_PopMatrix(); gl_MatrixMode(0x1701); gl_PopMatrix();
    gl_PopAttrib();
    gl_BindTexture(0x0DE1, (GLuint_)s_tb);
    if (gl_ActiveTex) gl_ActiveTex((GLuint_)s_at);
    if (gl_BindVA) gl_BindVA((GLuint_)s_va);
    if (gl_BindBuf) gl_BindBuf(0x8892, (GLuint_)s_buf);
    if (gl_UseProgram) gl_UseProgram((GLuint_)s_prog);
    if (gl_BindFB) gl_BindFB(0x8D40, (GLuint_)s_fb);
    gl_Viewport(s_vp[0], s_vp[1], s_vp[2], s_vp[3]);
}
static void UiQuad(UiTex* t, float x, float y, float w, float h, float r, float g, float b, float a) {
    float k, ox, oy; Map1080(&k, &ox, &oy);
    gl_BindTexture(0x0DE1, t->tex);
    float X0 = ox + x * k, Y0 = oy + y * k, X1 = X0 + w * k, Y1 = Y0 + h * k;
    gl_Color4f(r, g, b, a);
    gl_Begin(0x0007 /*QUADS*/);
    gl_TexCoord2f(0, 0); gl_Vertex2f(X0, Y0); gl_TexCoord2f(1, 0); gl_Vertex2f(X1, Y0);
    gl_TexCoord2f(1, 1); gl_Vertex2f(X1, Y1); gl_TexCoord2f(0, 1); gl_Vertex2f(X0, Y1);
    gl_End();
}
// 그림의 일부(u0,v0~u1,v1, 0~1)를 화면 (x,y,w,h) 에
static void UiQuadUV(UiTex* t, float x, float y, float w, float h, float u0, float v0, float u1, float v1, float a) {
    float k, ox, oy; Map1080(&k, &ox, &oy);
    gl_BindTexture(0x0DE1, t->tex);
    float X0 = ox + x * k, Y0 = oy + y * k, X1 = X0 + w * k, Y1 = Y0 + h * k;
    gl_Color4f(1, 1, 1, a);
    gl_Begin(0x0007);
    gl_TexCoord2f(u0, v0); gl_Vertex2f(X0, Y0); gl_TexCoord2f(u1, v0); gl_Vertex2f(X1, Y0);
    gl_TexCoord2f(u1, v1); gl_Vertex2f(X1, Y1); gl_TexCoord2f(u0, v1); gl_Vertex2f(X0, Y1);
    gl_End();
}
// 그림을 화면 (px,py) 에 1:1 로 놓되 (cx0,cy0)~(cx1,cy1) 화면 사각형 안만 그림
static void UiBlitClip(UiTex* t, float px, float py, float cx0, float cy0, float cx1, float cy1, float a) {
    if (!t->tex) return;
    float x0 = px > cx0 ? px : cx0, y0 = py > cy0 ? py : cy0;
    float x1 = px + t->w < cx1 ? px + t->w : cx1, y1 = py + t->h < cy1 ? py + t->h : cy1;
    if (x1 <= x0 || y1 <= y0) return;
    UiQuadUV(t, x0, y0, x1 - x0, y1 - y0, (x0 - px) / t->w, (y0 - py) / t->h, (x1 - px) / t->w, (y1 - py) / t->h, a);
}
static void UiRect(float x, float y, float w, float h, float r, float g, float b, float a) { UiQuad(&g_texWhite, x, y, w, h, r, g, b, a); }
static void UiFrameBox(float x, float y, float w, float h, float t, float r, float g, float b, float a) {
    UiRect(x, y, w, t, r, g, b, a); UiRect(x, y + h - t, w, t, r, g, b, a);
    UiRect(x, y, t, h, r, g, b, a); UiRect(x + w - t, y, t, h, r, g, b, a);
}

// ---------------------------------------------------------------- 대장간 화면 알아내기 (대장장이 초상화 색, 1080 기준 점)
// 13:20 게임에서 실제로 읽은 값 (처음엔 스크린샷 jpg 값이라 2점이 어긋나 6/8 이었음)
static const struct { short x, y; u8 r, g, b; } kSmith[8] = {
    { 470, 470, 207, 188, 165 }, { 480, 300, 113, 52, 30 }, { 300, 700, 132, 91, 72 }, { 760, 560, 108, 72, 54 },
    { 520, 560, 0, 0, 0 }, { 700, 700, 79, 47, 37 }, { 560, 420, 0, 0, 0 }, { 380, 380, 39, 34, 20 } };
static int g_smithSeen, g_smithChk, g_smithLog;
static int UiProbeSmithM(int mode);
static int UiProbeSmith(void) {
    int ww, wh, dw, dh; UiSizes(&ww, &wh, &dw, &dh);
    if (ww * 9 == wh * 16 || (ww * 9 > wh * 16 - 16 && ww * 9 < wh * 16 + 16)) return UiProbeSmithM(g_mapMode = 0);   // 16:9 (오차 조금 허용)
    if (UiProbeSmithM(g_mapMode)) return 1;
    for (int m = 0; m < 3; m++) if (m != g_mapMode && UiProbeSmithM(m)) {
        g_mapMode = m;
        if (g_mapModeLog < 5) { g_mapModeLog++; char b[96]; char* q = addStr(b, "화면 비율이 16:9 가 아님 -> 맞춤 방식 "); q = addNum(q, m); q = addStr(q, " 사용"); *q = 0; Log(b); }
        return 1;
    }
    return 0;
}
static int UiProbeSmithM(int mode) {
    int ww, wh, dw, dh; UiSizes(&ww, &wh, &dw, &dh);
    float k, ox, oy; Map1080M(mode, &k, &ox, &oy);
    GLint_ rfb = 0, pack = 4; gl_GetIntegerv(0x8CAA /*READ_FRAMEBUFFER_BINDING*/, &rfb); gl_GetIntegerv(0x0D05, &pack);
    if (gl_BindFB) gl_BindFB(0x8CA8 /*READ_FRAMEBUFFER*/, 0);
    gl_PixelStorei(0x0D05, 1);
    int ok = 0; char m[300]; char* p = addStr(m, "NPC 창 진단: 초상화 색");
    for (int i = 0; i < 8; i++) {
        float wx = ox + kSmith[i].x * k, wy = oy + kSmith[i].y * k;
        int px = (int)(wx * dw / ww), py = dh - 1 - (int)(wy * dh / wh);
        u8 c[4] = { 0, 0, 0, 0 };
        if (px < 0 || py < 0 || px >= dw || py >= dh) continue;   // 화면 밖 점은 건너뜀
        gl_ReadPixels(px, py, 1, 1, 0x1908, 0x1401, c);
        int dr = c[0] - kSmith[i].r, dg = c[1] - kSmith[i].g, db = c[2] - kSmith[i].b;
        if (dr < 0) dr = -dr; if (dg < 0) dg = -dg; if (db < 0) db = -db;
        if (dr <= 30 && dg <= 30 && db <= 30) ok++;
        if (g_smithLog < 3) { p = addStr(p, " ("); p = addNum(p, c[0]); p = addStr(p, ","); p = addNum(p, c[1]); p = addStr(p, ","); p = addNum(p, c[2]); p = addStr(p, ")"); }
    }
    gl_PixelStorei(0x0D05, pack);
    if (gl_BindFB) gl_BindFB(0x8CA8, (GLuint_)rfb);
    if (g_smithLog < 3 && ok >= 4) { g_smithLog++; p = addStr(p, " 맞음 "); p = addNum(p, ok); p = addStr(p, "/8"); *p = 0; Log(m); }
    return ok >= 7;
}

// ---------------------------------------------------------------- 상태와 배치 (1080 기준)
static int g_npcMode;            // 1 = 특수 아이템 NPC 화면
static float g_umx = -1, g_umy = -1;
// 13:25 사용자: 대장간 창에 맞게 -> 두 버튼은 같은 크기로 대장간 테두리 안 왼쪽 아래, 덮개는 오른쪽 칸 테두리 안쪽, 닫기(X) 버튼은 가리지 않음
// 15:29 사용자: 아이콘이 작아 보임 -> 유목민 마차 상인 전환 아이콘처럼 100x100 (마차 아이콘 자리 x172~272, y766~866)
#define SW_X 172.0f
#define SW_Y 766.0f
#define SW_S 100.0f
#define BAG_X 282.0f
#define COVER_X0 827.0f
#define COVER_Y0 155.0f
#define COVER_X1 1527.0f
#define COVER_Y1 896.0f
#define CLOSE_X0 1488.0f    // 오른쪽 위 닫기(X) 자리 - 덮지도, 클릭을 막지도 않음
#define CLOSE_Y1 186.0f
static int In(float x, float y, float x0, float y0, float w, float h) { return x >= x0 && y >= y0 && x < x0 + w && y < y0 + h; }
static int InSwitch(float x, float y) {   // 전환 버튼 + 아래 동그란 표시(반지름 26)
    float dx = x - (SW_X + SW_S / 2), dy = y - (SW_Y + SW_S);
    return In(x, y, SW_X, SW_Y, SW_S, SW_S) || dx * dx + dy * dy < 26 * 26;
}
static int InCover(float x, float y) { return In(x, y, COVER_X0, COVER_Y0, COVER_X1 - COVER_X0, COVER_Y1 - COVER_Y0) && !(x >= CLOSE_X0 && y < CLOSE_Y1); }

// 14:05 사용자: 유목민 마차처럼 '같은 창 안에서' NPC 가 바뀌게 -> 초상화·오른쪽 칸만 바꿔 그림, 0.75초 서서히. 이름은 대장간 그대로.
//   대장간 배경 blacksmith.character_background.png 는 화면 (144,132) 에 1:1, 대장장이 그림은 (132,240) 에 1:1 (스크린샷 맞춰 봄)
//   임시 NPC 그림 = 광기의 색채 상인 comet_trinket_supply_character.png (투명 테두리 잘라 냄, 629x682)
#define SMITHBG_X 144.0f
#define SMITHBG_Y 132.0f
#define NPC_X 160.0f   // 15:08 여자 대장장이 그림(668x638, 초상화 칸 크기 그대로)
#define NPC_Y 262.0f
#define PORT_X0 160.0f
#define PORT_Y0 262.0f
#define PORT_X1 828.0f
#define PORT_Y1 900.0f
// 글자 그림(atlas) 한 줄을 (x,y) 에 1:1
static float UiText(int id, float x, float y, float r, float g, float b, float a) {
    if (!g_texText.tex || id < 0 || id >= TX_COUNT) return 0;
    const short* t = kTxt[id];
    float k, ox, oy; Map1080(&k, &ox, &oy);
    gl_BindTexture(0x0DE1, g_texText.tex);
    float u0 = (float)t[0] / g_texText.w, v0 = (float)t[1] / g_texText.h, u1 = (float)(t[0] + t[2]) / g_texText.w, v1 = (float)(t[1] + t[3]) / g_texText.h;
    float X0 = ox + x * k, Y0 = oy + y * k, X1 = X0 + t[2] * k, Y1 = Y0 + t[3] * k;
    gl_Color4f(r, g, b, a);
    gl_Begin(0x0007);
    gl_TexCoord2f(u0, v0); gl_Vertex2f(X0, Y0); gl_TexCoord2f(u1, v0); gl_Vertex2f(X1, Y0);
    gl_TexCoord2f(u1, v1); gl_Vertex2f(X1, Y1); gl_TexCoord2f(u0, v1); gl_Vertex2f(X0, Y1);
    gl_End();
    return t[2];
}
static float TxW(int id) { return (id >= 0 && id < TX_COUNT) ? kTxt[id][2] : 0; }
// 20:10 옵션 글자 = 이름 + 띄움 + 단계 수치 (글자 그림에 이름/수치를 따로 넣어 둠)
#define OPT_GAP 8.0f
static int LvI(int l) { return l < 1 ? 0 : l > 5 ? 4 : l - 1; }
static float OptW(const RelicOpt* o, int lv) { return TxW(o->txName) + OPT_GAP + TxW(o->txVal[LvI(lv)]); }
static float OptText(const RelicOpt* o, int lv, float x, float y, float r, float g, float b, float a) {
    float w = UiText(o->txName, x, y, r, g, b, a); UiText(o->txVal[LvI(lv)], x + w + OPT_GAP, y, r, g, b, a); return w + OPT_GAP + TxW(o->txVal[LvI(lv)]);
}

// ---------------------------------------------------------------- 9조각 그리기 (원작 설명창 tooltip_background.png 128x128, 테두리 약 0.15 = 19px)
static void UiNine(UiTex* t, float x, float y, float w, float h, float a) {
    if (!t->tex) { UiRect(x, y, w, h, 0.03f, 0.03f, 0.03f, a); return; }
    float b = 19, bu = 19.0f / t->w, bv = 19.0f / t->h;
    float xs[4] = { x, x + b, x + w - b, x + w }, ys[4] = { y, y + b, y + h - b, y + h };
    float us[4] = { 0, bu, 1 - bu, 1 }, vs[4] = { 0, bv, 1 - bv, 1 };
    for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++)
        UiQuadUV(t, xs[i], ys[j], xs[i + 1] - xs[i], ys[j + 1] - ys[j], us[i], vs[j], us[i + 1], vs[j + 1], a);
}
// 장신구 그림(72x144) 가운데 정사각 부분을 칸에
static void UiIconSquare(float x, float y, float s, float a) { if (g_texIcon.tex) UiQuadUV(&g_texIcon, x, y, s, s, 0, 0.25f, 1, 0.75f, a); }

// ---------------------------------------------------------------- 5단계-2 보관함 창 (초록 버튼, 원작 장신구 가방 그림 realminv_bg.png 667x780 을 1:1)
//   초상화 칸 자리(x160~827) 에 딱 맞음. 원작 가방처럼 7칸씩, 칸 80x160, 첫 칸 = 창 + (30,195)
//   0~19번 칸 = hb_relics.txt item 번호. 마우스 올리면 설명, Shift+왼쪽 클릭 = 100 골드 판매, 끌어서 파랑·보라 칸에 놓기
#define BAGW_X 160.0f
#define BAGW_Y 122.0f
#define BAGW_W 667.0f
#define BAGW_H 780.0f
#define BAG_CX (BAGW_X + 30)
#define BAG_CY (BAGW_Y + 195)
static int g_bagOpen;
static int BagSlotAt(float x, float y) {
    for (int i = 0; i < 20; i++) { float sx = BAG_CX + (i % 7) * 80, sy = BAG_CY + (i / 7) * 160; if (In(x, y, sx, sy, 72, 144)) return i; }
    return -1;
}
// 끌기 (보관함 -> 파랑/보라)
static int g_drag = -1, g_dragDown = -1, g_dragFrom; static float g_dragX0, g_dragY0;   // g_dragFrom: 0 보관함, 1 파랑, 2 보라
static int g_edit = -1;   // 파랑 칸(성능 바꿀 아이템) - 저장 안 함, 창 닫으면 비움
// 14:30 사용자: 파랑·보라 칸을 장신구 크기로 -> 칸 86x158 (장신구 그림 72x144 + 테두리 7)
#define EDIT_X 1052.0f
#define EDIT_Y 198.0f
#define NEXT_X 1296.0f
#define NEXT_Y 198.0f
#define SLOT_W 86.0f
#define SLOT_H 158.0f
#define EDIT_S SLOT_W
#define NEXT_S SLOT_W

static void UiTooltip(int idx, float mx, float my) {
    // 15:20 사용자: 이름 '왕실의 반지'(빨강), 등급 '어긋난 세계'(연보라), 성능 밑 한 줄 띄우고 플레이버
    RelicItem* it = &g_relic[idx];
    int uses = it->uses < 1 ? 1 : (it->uses > 20 ? 20 : it->uses);
    int lines[10]; int n = 0;
    lines[n++] = TX_TITLE; lines[n++] = TX_RARITY; lines[n++] = TX_USES1 + (uses - 1);
    lines[n++] = -101; lines[n++] = -102; lines[n++] = -103;   // 19:10 능력치 2줄, 20:10 옵션 = 이름 + 단계 수치
    lines[n++] = -1; lines[n++] = TX_FLAVOR;   // -1 = 빈 줄
    if (idx == g_relicSocket) lines[n++] = TX_SOCKET;
    if (g_bagOpen) lines[n++] = TX_SELL;
    const RelicOpt* ot[3] = { &kRelicStat[it->stat], &kRelicStat[it->stat2], &kRelicPen[it->pen] }; int ol[3] = { it->lv1, it->lv2, it->lvp };
    float w = 0; for (int i = 0; i < n; i++) { float lw = lines[i] >= 0 ? TxW(lines[i]) : lines[i] <= -101 ? OptW(ot[-101 - lines[i]], ol[-101 - lines[i]]) : 0; if (lw > w) w = lw; }
    float bw = w + 40, bh = n * 25 + 30;
    float bx = mx + 24, by = my - 10;
    if (bx + bw > 1900) bx = mx - 24 - bw; if (by + bh > 1060) by = 1060 - bh;
    UiNine(&g_texTip, bx, by, bw, bh, 0.97f);
    for (int i = 0; i < n; i++) {
        int id = lines[i];
        if (id <= -101) { int q = -101 - id; float ow = OptW(ot[q], ol[q]); if (q == 2) OptText(ot[q], ol[q], bx + (bw - ow) / 2, by + 15 + i * 25, 0.9f, 0.35f, 0.3f, 1); else OptText(ot[q], ol[q], bx + (bw - ow) / 2, by + 15 + i * 25, 0.92f, 0.9f, 0.86f, 1); continue; }
        if (id < 0) continue;
        float r = 0.92f, g = 0.9f, b = 0.86f;
        if (id == TX_TITLE) { r = 0.86f; g = 0.22f; b = 0.18f; }
        else if (id == TX_RARITY) { r = 0.79f; g = 0.66f; b = 0.90f; }   // #c9a8e6
        else if (id == TX_FLAVOR) { r = 0.9f; g = 0.35f; b = 0.3f; }
        else if (id == TX_SOCKET) { r = 0.5f; g = 0.85f; b = 0.5f; }
        else if (id == TX_SELL) { r = 0.62f; g = 0.6f; b = 0.55f; }
        UiText(id, bx + (bw - TxW(id)) / 2, by + 15 + i * 25, r, g, b, 1);
    }
}
static void UiDrawBag(void) {
    if (g_texBagBg.tex) UiQuad(&g_texBagBg, BAGW_X, BAGW_Y, BAGW_W, BAGW_H, 1, 1, 1, 1);
    else UiNine(&g_texTip, BAGW_X, BAGW_Y, BAGW_W, BAGW_H, 1);
    UiText(TX_BAGTITLE, BAGW_X + 40, BAGW_Y + 40, 0.93f, 0.82f, 0.55f, 1);
    UiText(TX_BAGHINT, BAGW_X + 40, BAGW_Y + 75, 0.7f, 0.66f, 0.58f, 1);
    for (int r = 1; r < 3; r++) if (g_texHGrid.tex) UiQuad(&g_texHGrid, BAG_CX - 10, BAG_CY + r * 160 - 10, 560, 12, 1, 1, 1, 0.8f);
    int any = 0, hov = (g_drag < 0) ? BagSlotAt(g_umx, g_umy) : -1;
    for (int i = 0; i < 20; i++) {
        if (!g_relic[i].used || i == g_drag) continue;
        float sx = BAG_CX + (i % 7) * 80, sy = BAG_CY + (i / 7) * 160;
        any = 1;
        if (g_texIcon.tex) UiQuad(&g_texIcon, sx, sy, 72, 144, 1, 1, 1, (i == g_edit) ? 0.45f : 1);
        if (i == g_relicSocket) UiFrameBox(sx - 2, sy - 2, 76, 148, 2, 0.45f, 0.8f, 0.45f, 1);
        if (i == hov) UiFrameBox(sx - 2, sy - 2, 76, 148, 2, 0.95f, 0.85f, 0.5f, 1);
    }
    if (!any) UiText(TX_EMPTY, BAGW_X + (BAGW_W - TxW(TX_EMPTY)) / 2, BAGW_Y + 420, 0.7f, 0.66f, 0.58f, 1);
}
static void RelicSell(int i) {
    if (i < 0 || i >= 20 || !g_relic[i].used) return;
    g_relic[i].used = 0;
    if (g_relicSocket == i) g_relicSocket = -1;
    if (g_edit == i) g_edit = -1;
    if (!RelicSaveAll()) { RelicLoad(); return; }
    EstateAddGold(100);
    u8* c = *(u8**)(g_base + RVA_CAMPAIGN); if (c) ((ObjFn)(g_base + 0x567990))(c + 0xE50);   // 영지 저장 (골드)
    char m[120]; char* p = addStr(m, "NPC 창: 보관함 칸 "); p = addNum(p, i); p = addStr(p, " 특수 아이템 판매 +100 골드"); *p = 0; Log(m);
}
static void RelicSetSocket(int i) {
    g_relicSocket = i;
    if (!RelicSaveAll()) { RelicLoad(); return; }
    char m[100]; char* p = addStr(m, "NPC 창: 다음 영지 소켓 = "); p = addNum(p, i); *p = 0; Log(m);
}


// ================================================================ 5단계-4 (14:35) 3줄 패널 기능
//  칸 클릭 = 비용(사용 횟수 문장 5 / 능력치 증서 3 / 패널티 초상화 3, 12-17 15:40) 내고 그 줄 다시 굴림(지금 값은 제외 - 사용자: 명중5 다음엔 명중5 안 나오게, 다른 값으로 바뀐 뒤엔 다시 나올 수 있음)
//  왼쪽 칸부터 차례로, 줄마다 게임 파일(세이브 칸)당 10번. hb_relics.txt 'estate <키> u= s= p=' 줄에 저장
//  게임 파일 키 = 스팀 세이브 폴더 userdata\<번호>\262060\remote\profile_N 중 persist.game.json 이 가장 최근에 저장된 곳
//  새 게임(옛길 불러오기) 때 그 키의 횟수를 0 으로
#define ROW_CX 906.0f
#define ROW_IX 842.0f
// 19:10 사용자: 4줄 (원정 사용 횟수 / 능력치 1 / 능력치 2 / 패널티). 줄 간격 155 -> 105, 칸 50 -> 46 (예전 3줄 전체 높이 안에 맞춤)
#define NROW 4
#define ROW_Y0 450.0f
#define ROW_DY 105.0f
#define CELL_S 46.0f
#define CELL_DX 56.0f
static UiTex g_texRowIcon[NROW];
static char g_estKey[64] = "unknown";
static int g_notice = -1, g_noticeT;
static u32 g_rs;
static int Rnd(int n) {
    if (!g_rs) g_rs = (u32)__builtin_ia32_rdtsc() | 1;
    g_rs ^= g_rs << 13; g_rs ^= g_rs >> 17; g_rs ^= g_rs << 5;
    return n > 0 ? (int)(g_rs % (u32)n) : 0;
}
// 20:10 사용자: 수치 5단계, 높은 단계일수록 낮은 확률 (1단계 30%, 2단계 25%, 3단계 20%, 4단계 15%, 5단계 10%)
static int RelicRollLv(void) { int r = Rnd(100); return r < 30 ? 1 : r < 55 ? 2 : r < 75 ? 3 : r < 90 ? 4 : 5; }
static u16* WAdd(u16* d, const char* s) { while (*s) *d++ = (u16)(u8)*s++; *d = 0; return d; }
static u16* WAddW(u16* d, const u16* s) { while (*s) *d++ = *s++; *d = 0; return d; }
static int WDots(const u16* n) { return n[0] == '.' && (!n[1] || (n[1] == '.' && !n[2])); }
// 2026-12-23 배포 대비: 스팀 루트를 여러 곳에서 찾음 (exe 경로 \steamapps\ 앞 / 레지스트리 SteamPath·InstallPath / 기본 경로)
//   + GOG 판 세이브(문서\Darkest\profile_N, OneDrive 문서 포함). 가장 최근에 저장된 세이브 칸을 키로 씀.
//   스팀 키 = u<번호>_profile_N (예전과 같음, 기존 hb_relics.txt 기록 그대로 이어짐) / GOG 키 = gog_profile_N
typedef long (__stdcall *RegGetValueWFn)(void*, const u16*, const u16*, DWORD, DWORD*, void*, DWORD*);
static void EstScanProfiles(u16* dir, u16* dend, const char* pre, const u16* sub, u64* best, char* key) {
    // dir = "...\" 까지 들어 있는 버퍼, dend = 그 끝. 그 아래 profile_* 폴더를 훑음
    static __attribute__((aligned(8))) u8 fd2[600], fd3[600];
    static u16 p3[700];
    WAdd(dend, "profile_*");
    HANDLE h2 = FindFirstFileW(dir, fd2);
    *dend = 0;
    if (h2 == (HANDLE)(long long)-1) return;
    do {
        u16* nm2 = (u16*)(fd2 + 44);
        if (!(*(u32*)fd2 & 0x10)) continue;
        u64 t = 0;
        for (int f = 0; f < 2; f++) {
            u16* q = WAddW(WAddW(p3, dir), nm2);
            WAdd(q, f ? "\\persist.estate.json" : "\\persist.game.json");
            HANDLE h3 = FindFirstFileW(p3, fd3);
            if (h3 == (HANDLE)(long long)-1) continue;
            FindClose(h3);
            u64 tt = ((u64)*(u32*)(fd3 + 24) << 32) | *(u32*)(fd3 + 20); if (tt > t) t = tt;
        }
        if (t > *best) {
            *best = t; char* k = key;
            for (const char* c = pre; *c && k < key + 8; c++) *k++ = *c;
            if (sub) for (const u16* q = sub; *q && k < key + 28; q++) *k++ = (char)*q;
            *k++ = '_';
            for (u16* q = nm2; *q && k < key + 60; q++) *k++ = (*q > 32 && *q < 127) ? (char)*q : '_';
            *k = 0;
        }
    } while (FindNextFileW(h2, fd2));
    FindClose(h2);
}
static int EstSameW(const u16* a, const u16* b) {
    for (;; a++, b++) { u16 x = *a, y = *b; if (x >= 'A' && x <= 'Z') x += 32; if (y >= 'A' && y <= 'Z') y += 32; if (x == '/') x = '\\'; if (y == '/') y = '\\'; if (x != y) return 0; if (!x) return 1; }
}
static void EstScanSteamRoot(const u16* root, u64* best, char* key) {
    static __attribute__((aligned(8))) u8 fd[600];
    static u16 path[600], p2[700];
    if (!root[0]) return;
    WAdd(WAddW(path, root), "\\userdata\\*");
    HANDLE h1 = FindFirstFileW(path, fd);
    if (h1 == (HANDLE)(long long)-1) return;
    do {
        u16* nm1 = (u16*)(fd + 44);
        if (!(*(u32*)fd & 0x10) || WDots(nm1)) continue;
        u16* b2 = WAdd(WAddW(WAdd(WAddW(p2, root), "\\userdata\\"), nm1), "\\262060\\remote\\");
        EstScanProfiles(p2, b2, "u", nm1, best, key);
    } while (FindNextFileW(h1, fd));
    FindClose(h1);
}
static void EstKeyFind(void) {
    static u16 roots[5][520]; int nr = 0;
    static u16 tmp[700];
    // 1) exe 경로의 \steamapps\ 앞
    {
        u16* r = roots[nr]; r[0] = 0;
        GetModuleFileNameW(0, r, 500);
        int n = 0; while (r[n]) n++;
        int cut = -1;
        for (int i = 0; i + 11 <= n; i++) {
            const char* k = "\\steamapps\\"; int j = 0;
            for (; j < 11; j++) { u16 c = r[i + j]; if (c >= 'A' && c <= 'Z') c += 32; if (c != (u16)k[j]) break; }
            if (j == 11) { cut = i; break; }
        }
        if (cut >= 0) { r[cut] = 0; nr++; }
    }
    // 2) 레지스트리 (게임이 다른 스팀 라이브러리 폴더에 있을 때 userdata 는 스팀 본 폴더에만 있음)
    {
        static const u16 advapi[] = { 'a','d','v','a','p','i','3','2','.','d','l','l',0 };
        void* adv = LoadLibraryW(advapi);
        RegGetValueWFn rg = adv ? (RegGetValueWFn)GetProcAddress(adv, "RegGetValueW") : 0;
        if (rg) {
            static u16 k1[64], k2[64], v1[16], v2[16];
            WAdd(k1, "Software\\Valve\\Steam"); WAdd(k2, "SOFTWARE\\WOW6432Node\\Valve\\Steam");
            WAdd(v1, "SteamPath"); WAdd(v2, "InstallPath");
            for (int t = 0; t < 2 && nr < 4; t++) {
                DWORD cb = 1000; u16* r = roots[nr]; r[0] = 0;
                long st = t == 0 ? rg((void*)(long long)0x80000001, k1, v1, 0x2, 0, r, &cb)     // HKCU, RRF_RT_REG_SZ
                                 : rg((void*)(long long)0x80000002, k2, v2, 0x2, 0, r, &cb);    // HKLM
                if (st == 0 && r[0]) {
                    for (u16* q = r; *q; q++) if (*q == '/') *q = '\\';
                    int n = 0; while (r[n]) n++; if (n && r[n - 1] == '\\') r[n - 1] = 0;
                    int dup = 0; for (int i = 0; i < nr; i++) if (EstSameW(roots[i], r)) dup = 1;
                    if (!dup) nr++;
                }
            }
        }
    }
    // 3) 기본 경로
    {
        u16* r = roots[nr]; WAdd(r, "C:\\Program Files (x86)\\Steam");
        int dup = 0; for (int i = 0; i < nr; i++) if (EstSameW(roots[i], r)) dup = 1;
        if (!dup) nr++;
    }
    u64 best = 0; char key[64]; key[0] = 0;
    for (int i = 0; i < nr; i++) EstScanSteamRoot(roots[i], &best, key);
    // 4) GOG 판: %USERPROFILE%\Documents\Darkest\profile_N (OneDrive 로 옮긴 문서 폴더도)
    {
        static u16 up[400]; static u16 env[16];
        WAdd(env, "USERPROFILE");
        DWORD n = GetEnvironmentVariableW(env, up, 380);
        if (n > 0 && n < 380) {
            u16* e = WAdd(WAddW(tmp, up), "\\Documents\\Darkest\\");
            EstScanProfiles(tmp, e, "gog", 0, &best, key);
            e = WAdd(WAddW(tmp, up), "\\OneDrive\\Documents\\Darkest\\");
            EstScanProfiles(tmp, e, "gog", 0, &best, key);
        }
    }
    if (!key[0]) { Log("특수 아이템 패널: 세이브 폴더(스팀 userdata / GOG 문서\\Darkest) 못 찾음 - 게임 파일 키 unknown"); return; }
    { int i = 0; while (key[i]) { g_estKey[i] = key[i]; i++; } g_estKey[i] = 0; }
    char m[120]; char* p = addStr(m, "특수 아이템 패널: 게임 파일 키 = "); p = addStr(p, g_estKey); *p = 0; Log(m);
}
// g_relicEst 안 이 키의 줄 찾기 -> u s p
static void EstGet(int c[NROW]) {   // 줄 순서: 0 u(횟수) 1 s(능력치1) 2 t(능력치2) 3 p(패널티)
    c[0] = c[1] = c[2] = c[3] = 0;
    int kl = 0; while (g_estKey[kl]) kl++;
    char* s = g_relicEst; char* end = g_relicEst + g_relicEstLen;
    while (s < end) {
        char* e = s; while (e < end && *e != '\n') e++;
        if (e - s > 7 + kl && s[7 + kl] == ' ') {
            int ok = 1; for (int i = 0; i < kl; i++) if (s[7 + i] != g_estKey[i]) { ok = 0; break; }
            if (ok) {
                for (char* q = s + 8 + kl; q < e; q++) if ((q[0] == 'u' || q[0] == 's' || q[0] == 't' || q[0] == 'p') && q + 1 < e && q[1] == '=' && (q == s || q[-1] == ' ')) {
                    char* v = q + 2; char* ve = v; while (ve < e && *ve >= '0' && *ve <= '9') ve++;
                    int x = ParseInt(v, ve); if (x < 0) x = 0; if (x > 10) x = 10;
                    c[q[0] == 'u' ? 0 : q[0] == 's' ? 1 : q[0] == 't' ? 2 : 3] = x;
                }
                return;
            }
        }
        s = e + 1;
    }
}
static void EstSet(const int c[NROW]) {
    static char t[4096]; int tl = 0; int kl = 0; while (g_estKey[kl]) kl++;
    char* s = g_relicEst; char* end = g_relicEst + g_relicEstLen;
    while (s < end) {   // 이 키 줄만 빼고 복사
        char* e = s; while (e < end && *e != '\n') e++;
        int mine = (e - s > 7 + kl && s[7 + kl] == ' ');
        if (mine) for (int i = 0; i < kl; i++) if (s[7 + i] != g_estKey[i]) { mine = 0; break; }
        if (!mine && e > s) { int n = (int)(e - s) + (e < end ? 1 : 0); if (tl + n < 3900) { for (int i = 0; i < n; i++) t[tl++] = s[i]; } }
        s = e + 1;
    }
    char ln[120]; char* p = addStr(ln, "estate "); p = addStr(p, g_estKey);
    p = addStr(p, " u="); p = addNum(p, c[0]); p = addStr(p, " s="); p = addNum(p, c[1]); p = addStr(p, " t="); p = addNum(p, c[2]); p = addStr(p, " p="); p = addNum(p, c[3]); p = addStr(p, "\r\n");
    for (char* q = ln; q < p && tl < 4000; q++) t[tl++] = *q;
    for (int i = 0; i < tl; i++) g_relicEst[i] = t[i]; g_relicEstLen = tl;
}
static void RelicNewGameReset(void) {
    EstKeyFind();
    RelicLoad();
    int c[NROW]; EstGet(c);
    if (!c[0] && !c[1] && !c[2] && !c[3]) return;
    int z[NROW] = { 0, 0, 0, 0 }; EstSet(z);
    Log(RelicSaveAll() ? "특수 아이템 패널: 새 게임(옛길) - 이 게임 파일의 4줄 변경 횟수 0 으로" : "특수 아이템 패널: 새 게임 횟수 초기화 저장 실패");
}
// 영지 화폐 (지갑 캠페인+0xE50, 목록 +0xE70/+0xE78, 0x48 간격, +0 양, +0x44 종류 해시)
static int* EstateCurPtr(const char* name) {
    u8* c = *(u8**)(g_base + RVA_CAMPAIGN); if (!c || !Readable(c + 0xE50, 0x30)) return 0;
    u8* b = *(u8**)(c + 0xE70); u8* e = *(u8**)(c + 0xE78);
    if (!b || e <= b || (u64)(e - b) % 0x48 || (u64)(e - b) > 0x48 * 64 || !Readable(b, (SIZE_T)(e - b))) return 0;
    u32 g = HashStr(name);
    for (u8* q = b; q < e; q += 0x48) if (*(u32*)(q + 0x44) == g) return (int*)q;
    return 0;
}

// ---------------------------------------------------------------- 15:49 효과음 (사용자: 버튼·칸마다, 원작 효과음 사용)
//   게임 FMOD Studio::System* = [exe+0x1185220] (hb_sfxlayer 와 같음) -> getEvent(경로) -> createInstance -> start -> release(끝나면 자동 해제)
typedef int (*FmGetEvent)(void*, const char*, void**);
typedef int (*FmCreateInst)(void*, void**);
typedef int (*FmInst0)(void*);
static FmGetEvent fm_GetEvent; static FmCreateInst fm_Create; static FmInst0 fm_Start, fm_Release; static int g_sfxInit;
static void Sfx(const char* path) {
    if (g_sfxInit == 0) {
        g_sfxInit = -1;
        void* ms = GetModuleHandleA("fmodstudio.dll");
        if (ms) {
            fm_GetEvent = (FmGetEvent)GetProcAddress(ms, "?getEvent@System@Studio@FMOD@@QEBA?AW4FMOD_RESULT@@PEBDPEAPEAVEventDescription@23@@Z");
            fm_Create = (FmCreateInst)GetProcAddress(ms, "?createInstance@EventDescription@Studio@FMOD@@QEBA?AW4FMOD_RESULT@@PEAPEAVEventInstance@23@@Z");
            fm_Start = (FmInst0)GetProcAddress(ms, "?start@EventInstance@Studio@FMOD@@QEAA?AW4FMOD_RESULT@@XZ");
            fm_Release = (FmInst0)GetProcAddress(ms, "?release@EventInstance@Studio@FMOD@@QEAA?AW4FMOD_RESULT@@XZ");
            if (fm_GetEvent && fm_Create && fm_Start && fm_Release) g_sfxInit = 1;
        }
        Log(g_sfxInit == 1 ? "NPC 창 효과음: FMOD 준비" : "NPC 창 효과음: FMOD 함수 못 찾음 - 소리 없음");
    }
    if (g_sfxInit != 1) return;
    void* sys = *(void**)(g_base + 0x1185220u); if (!sys) return;
    void* desc = 0; void* inst = 0;
    if (fm_GetEvent(sys, path, &desc) != 0 || !desc) { static int nl; if (nl++ < 10) Log2("NPC 창 효과음: 이벤트 없음 ", path); return; }
    if (fm_Create(desc, &inst) != 0 || !inst) return;
    fm_Start(inst); fm_Release(inst);
}
#define SFX_HOVER   "event:/ui/town/button_mouse_over"
#define SFX_OPEN    "event:/ui/town/page_open"
#define SFX_CLOSE   "event:/ui/town/page_close"
#define SFX_BAGOPEN "event:/ui/town/trinket_open"
#define SFX_BAGCLOSE "event:/ui/town/trinket_close"
#define SFX_PICK    "event:/ui/dungeon/trink_unequip"
#define SFX_EQUIP   "event:/ui/dungeon/trink_equip"
#define SFX_REMOVE  "event:/ui/town/button_click_back"
#define SFX_SELL    "event:/ui/town/sell"
#define SFX_REROLL  "event:/town/blacksmith_purchase_weapon"
#define SFX_INVALID "event:/ui/town/button_invalid"
static int g_hovId = -1;
static void Notice(int id) { g_notice = id; g_noticeT = 150; Sfx(SFX_INVALID); }
static int CellAt(float x, float y, int* row, int* cell) {
    for (int r = 0; r < NROW; r++) { float yy = ROW_Y0 + r * ROW_DY; if (y < yy || y >= yy + CELL_S) continue;
        for (int i = 0; i < 10; i++) if (In(x, y, ROW_CX + i * CELL_DX, yy, CELL_S, CELL_S)) { *row = r; *cell = i; return 1; } }
    return 0;
}
static const int kCostC[10] = { 5, 8, 12, 17, 23, 30, 40, 50, 65, 80 };   // 문장 (원정 사용 횟수) - gen_relic_opts.py COST_C 와 같게
static const int kCostH[10] = { 3, 5, 8, 12, 17, 23, 30, 40, 50, 65 };    // 증서 (능력치) / 초상화 (패널티) - COST_H
static int RowCost(int row, int n) { if (n < 0) n = 0; if (n > 9) n = 9; return row == 0 ? kCostC[n] : kCostH[n]; }
static int RowTx(int row, int n, int lack) { if (n < 0) n = 0; if (n > 9) n = 9;
    int base = row == 0 ? (lack ? TX_LACKC0 : TX_BUYC0) : row == 3 ? (lack ? TX_LACKP0 : TX_BUYP0) : (lack ? TX_LACKD0 : TX_BUYD0); return base + n; }
static void CellClick(int row, int cell) {
    if (g_edit < 0 || g_edit >= 20 || !g_relic[g_edit].used) { Notice(TX_NEEDITEM); return; }
    int c[NROW]; EstGet(c);
    if (c[row] >= 10) { Notice(TX_ROWFULL); return; }
    if (cell != c[row]) { if (cell > c[row]) Notice(TX_CELLLOCK); return; }
    // 2026-12-17 15:40 사용자: 원정 사용 횟수 = 문장, 능력치 = 증서, 패널티 = 초상화
    // 15:45 사용자: 바꿀수록 비용이 늘어남 (이 줄에서 바꾼 횟수 c[row] 0~9, 중반엔 몇십 개)
    static const char* curN[NROW] = { "crest", "deed", "deed", "portrait" };
    int cost = RowCost(row, c[row]);
    int* cr = EstateCurPtr(curN[row]);
    if (!cr || *cr < cost) { Notice(RowTx(row, c[row], 1)); return; }
    RelicItem* it = &g_relic[g_edit]; RelicItem bak = *it; int old, nv, oldLv = 0, nlv = 0;
    if (row == 0) { old = it->uses; do nv = 1 + Rnd(10); while (nv == old); it->uses = nv; }
    else if (row == 1 || row == 2) {   // 능력치 1/2: 지금 옵션과 다른 줄의 옵션은 빼고 굴림 (두 줄이 같은 능력치 안 되게), 20:10 수치 단계도 새로
        int* me = row == 1 ? &it->stat : &it->stat2; int* ml = row == 1 ? &it->lv1 : &it->lv2; int other = row == 1 ? it->stat2 : it->stat;
        old = *me; oldLv = *ml; do nv = Rnd(NRS); while (nv == old || nv == other || !kRelicStat[nv].ok); *me = nv; nlv = RelicRollLv(); *ml = nlv; }
    else { old = it->pen; oldLv = it->lvp; do nv = Rnd(NRP); while (nv == old || !kRelicPen[nv].ok); it->pen = nv; nlv = RelicRollLv(); it->lvp = nlv; }   // 준비 중(ok 0) 옵션은 빠짐
    int c2[NROW] = { c[0], c[1], c[2], c[3] }; c2[row]++;
    EstSet(c2);
    if (!RelicSaveAll()) { *it = bak; RelicLoad(); Notice(TX_SAVEFAIL); Log("특수 아이템 패널: 저장 실패 - 되돌림"); return; }
    *cr -= cost;
    Sfx(SFX_REROLL);
    u8* cp = *(u8**)(g_base + RVA_CAMPAIGN); if (cp) ((ObjFn)(g_base + 0x567990))(cp + 0xE50);   // 영지 저장 (가보)
    static const char* rn[NROW] = { "원정 사용 횟수", "능력치 1", "능력치 2", "패널티" };
    char m[200]; char* p = addStr(m, "특수 아이템 패널: 칸 "); p = addNum(p, g_edit); p = addStr(p, " "); p = addStr(p, rn[row]); p = addStr(p, " ");
    if (row == 0) { p = addNum(p, old); p = addStr(p, " -> "); p = addNum(p, nv); }
    else { const RelicOpt* t = row == 3 ? kRelicPen : kRelicStat; RelicPutOpt(&p, t, old, oldLv); p = addStr(p, " -> "); RelicPutOpt(&p, t, nv, nlv); }
    static const char* curK[NROW] = { "문장", "증서", "증서", "초상화" }; p = addStr(p, " ("); p = addStr(p, curK[row]); p = addStr(p, " -"); p = addNum(p, cost); p = addStr(p, ", 이 줄 "); p = addNum(p, c2[row]); p = addStr(p, "/10, 키 "); p = addStr(p, g_estKey); p = addStr(p, ")"); *p = 0; Log(m);
}
static void UiTipLines(const int* ids, const float (*col)[3], int n, float mx, float my) {
    float w = 0; for (int i = 0; i < n; i++) if (TxW(ids[i]) > w) w = TxW(ids[i]);
    float bw = w + 40, bh = n * 25 + 30, bx = mx + 24, by = my - 10;
    if (bx + bw > 1900) bx = mx - 24 - bw; if (by + bh > 1060) by = 1060 - bh;
    UiNine(&g_texTip, bx, by, bw, bh, 0.97f);
    for (int i = 0; i < n; i++) UiText(ids[i], bx + (bw - TxW(ids[i])) / 2, by + 15 + i * 25, col[i][0], col[i][1], col[i][2], 1);
}
static void UiDrawRows(float A) {
    static const int rowTx[NROW] = { TX_ROW1, TX_ROW2, TX_ROW4, TX_ROW3 };
    int c[NROW]; EstGet(c);
    int has = g_edit >= 0 && g_edit < 20 && g_relic[g_edit].used;
    for (int row = 0; row < NROW; row++) {
        float y = ROW_Y0 + row * ROW_DY;
        if (g_texDivider.tex) UiQuad(&g_texDivider, 885, y - 48, 610, 6, 1, 1, 1, A); else UiRect(890, y - 48, 600, 2, 0.3f, 0.26f, 0.2f, A);
        if (g_texRowIcon[row].tex) UiQuad(&g_texRowIcon[row], ROW_IX, y - 3, 52, 52, 1, 1, 1, A);
        float lw = UiText(rowTx[row], ROW_CX, y - 33, 0.93f, 0.82f, 0.55f, A);
        UiText(TX_REM0 + (10 - c[row]), ROW_CX + lw + 16, y - 33, 0.62f, 0.6f, 0.55f, A);
        if (has) {   // 지금 값 (오른쪽 끝)
            RelicItem* it = &g_relic[g_edit]; int u = it->uses < 1 ? 1 : (it->uses > 20 ? 20 : it->uses);
            float r = row == 3 ? 0.9f : 0.92f, g = row == 3 ? 0.4f : 0.9f, b = row == 3 ? 0.35f : 0.86f;
            if (row == 0) UiText(TX_NUM1 + (u - 1), 1478 - TxW(TX_NUM1 + (u - 1)), y - 33, r, g, b, A);
            else { const RelicOpt* o = row == 1 ? &kRelicStat[it->stat] : row == 2 ? &kRelicStat[it->stat2] : &kRelicPen[it->pen]; int lv = row == 1 ? it->lv1 : row == 2 ? it->lv2 : it->lvp;
                OptText(o, lv, 1478 - OptW(o, lv), y - 33, r, g, b, A); }
        }
        for (int i = 0; i < 10; i++) {
            float x = ROW_CX + i * CELL_DX;
            UiTex* t = (i < c[row]) ? &g_texReqDone : (i == c[row]) ? &g_texReqBuy : &g_texReqLock;
            if (t->tex) UiQuad(t, x, y, CELL_S, CELL_S, 1, 1, 1, A); else { UiRect(x, y, CELL_S, CELL_S, 0.07f, 0.06f, 0.05f, A); UiFrameBox(x, y, CELL_S, CELL_S, 2, 0.45f, 0.4f, 0.3f, A); }
            if (i == c[row] && In(g_umx, g_umy, x, y, CELL_S, CELL_S) && g_texReqHover.tex) UiQuad(&g_texReqHover, x, y, CELL_S, CELL_S, 1, 1, 1, A);
        }
    }
}
static void UiDrawCellTip(void) {
    int r, i; if (!CellAt(g_umx, g_umy, &r, &i)) return;
    int c[NROW]; EstGet(c);
    static const float W_[3] = { 0.92f, 0.9f, 0.86f }, D_[3] = { 0.62f, 0.6f, 0.55f }, Y_[3] = { 0.95f, 0.8f, 0.25f };
    int ids[3]; float col[3][3]; int n = 0;
    #define TL(id_, cc) { ids[n] = id_; col[n][0] = cc[0]; col[n][1] = cc[1]; col[n][2] = cc[2]; n++; }
    if (i < c[r]) TL(TX_CELLDONE, D_)
    else if (i > c[r]) TL(TX_CELLLOCK, D_)
    else if (c[r] >= 10) TL(TX_ROWFULL, D_)
    else { TL(RowTx(r, c[r], 0), Y_) TL(TX_CELLEXCL, W_) }
    #undef TL
    UiTipLines(ids, (const float (*)[3])col, n, g_umx, g_umy);
}
static void UiDrawNotice(void) {
    if (g_notice < 0 || g_noticeT <= 0) return;
    g_noticeT--;
    float a = g_noticeT < 30 ? g_noticeT / 30.0f : 1.0f;
    float w = TxW(g_notice) + 60, h = 60, x = 1177 - w / 2, y = 830;
    UiNine(&g_texTip, x, y, w, h, a);
    UiText(g_notice, x + 30, y + 19, 0.95f, 0.55f, 0.4f, a);
}

// ================================================================ 20:10 사용자: 유저가 어떤 옵션이 있는지 보는 '옵션 목록' 버튼 + 창
//  버튼 = 초록 보관함 버튼 오른쪽. 창 = 초상화~오른쪽 칸 전체(닫기 X 아래), 능력치 40 / 패널티 30 을 4줄씩, 아래쪽에 확률·규칙 안내
//  버튼 다시 클릭 / 오른쪽 클릭 / 보관함 열기 / 전환 = 닫기
#define LBTN_X 398.0f
#define LBTN_Y 790.0f
#define LBTN_W 160.0f
#define LBTN_H 56.0f
#define LW_X 160.0f
#define LW_Y 195.0f
#define LW_W 1367.0f
#define LW_H 702.0f
#define LCOL_X 200.0f
#define LCOL_DX 322.0f
#define LCOL_R 305.0f
static int g_listOpen;
static void UiDrawListBtn(void) {
    int h = In(g_umx, g_umy, LBTN_X, LBTN_Y, LBTN_W, LBTN_H);
    UiNine(&g_texTip, LBTN_X, LBTN_Y, LBTN_W, LBTN_H, 1);
    if (h || g_listOpen) UiFrameBox(LBTN_X + 4, LBTN_Y + 4, LBTN_W - 8, LBTN_H - 8, 2, 0.95f, 0.85f, 0.5f, 1);
    float c = (h || g_listOpen) ? 1.0f : 0.85f;
    UiText(TX_LISTBTN, LBTN_X + (LBTN_W - TxW(TX_LISTBTN)) / 2, LBTN_Y + 15, 0.93f * c, 0.82f * c, 0.55f * c, 1);
}
static void UiDrawListOpts(const RelicOpt* t, int n, float y0, int pen) {
    for (int i = 0; i < n; i++) {
        float x = LCOL_X + (i % 4) * LCOL_DX, y = y0 + (i / 4) * 24;
        if (!t[i].ok) { float w = UiText(t[i].txName, x, y, 0.5f, 0.48f, 0.45f, 1); UiText(TX_PENDING, x + LCOL_R - TxW(TX_PENDING), y, 0.5f, 0.48f, 0.45f, 1); (void)w; continue; }
        UiText(t[i].txName, x, y, 0.92f, 0.9f, 0.86f, 1);
        if (pen) UiText(t[i].txRange, x + LCOL_R - TxW(t[i].txRange), y, 0.9f, 0.4f, 0.35f, 1);
        else UiText(t[i].txRange, x + LCOL_R - TxW(t[i].txRange), y, 0.95f, 0.8f, 0.25f, 1);
    }
}
static void UiDrawList(void) {
    UiNine(&g_texTip, LW_X, LW_Y, LW_W, LW_H, 0.98f);
    UiText(TX_LISTTITLE, LCOL_X, LW_Y + 14, 0.86f, 0.22f, 0.18f, 1);
    UiText(TX_LISTCLOSE, LW_X + LW_W - 40 - TxW(TX_LISTCLOSE), LW_Y + 14, 0.62f, 0.6f, 0.55f, 1);
    UiText(TX_TABSTAT, LCOL_X, LW_Y + 48, 0.93f, 0.82f, 0.55f, 1);
    if (g_texDivider.tex) UiQuad(&g_texDivider, LCOL_X - 10, LW_Y + 70, LW_W - 60, 6, 1, 1, 1, 1);
    UiDrawListOpts(kRelicStat, NRS, LW_Y + 80, 0);
    UiText(TX_TABPEN, LCOL_X, LW_Y + 335, 0.93f, 0.82f, 0.55f, 1);
    if (g_texDivider.tex) UiQuad(&g_texDivider, LCOL_X - 10, LW_Y + 363, LW_W - 60, 6, 1, 1, 1, 1);
    UiDrawListOpts(kRelicPen, NRP, LW_Y + 372, 1);
    float fx = LBTN_X + LBTN_W + 40, fy = LBTN_Y - 4;
    UiText(TX_LISTUSES, fx, fy, 0.92f, 0.9f, 0.86f, 1);
    UiText(TX_LISTPROB, fx, fy + 25, 0.95f, 0.8f, 0.25f, 1);
    UiText(TX_LISTRULE, fx, fy + 50, 0.62f, 0.6f, 0.55f, 1);
    UiText(TX_LISTSTAT2, fx, fy + 75, 0.62f, 0.6f, 0.55f, 1);
}

// 2026-12-17 사용자: 대장장이(특수 아이템 NPC) 는 장갑 전달 퀘스트를 마친 뒤에만.
//   영지 보관함/영웅 장착에 '떠돌이 장인의 증표'(hb_tk_smith_token) 가 있으면 열림 + dd_plugins\hb_smith_unlock.txt 에
//   'smith <영지 키>' 줄을 남겨 증표를 팔거나 잃어도 계속 열림. 안 열렸으면 전환 버튼을 안 그리고 클릭도 게임에 넘김.
static int g_smithOk;
// 2026-12-17 14:45 사용자: 증표를 얻은 다음 주차에 대장장이 도착 영지 이벤트(hb_smith_arrival) -> 그 뒤에만 대장장이.
//   증표가 들어오면(원정 중) 가짜 대서사시 plot_hb_smith_arrival 을 완료 목록(캠페인[exe+0x118E138]+0x1680+0x70, 넣기 exe+0x519390,
//   원작 불러오기 exe+0x56D948 과 같은 {u32 해시, 빈 vector 24바이트}) 에 넣음 -> 돌아온 주의 영지 이벤트 조건 finished_plot_quests 충족.
//   dd_plugins\hb_smith_unlock.txt 에 'smitharrival <영지 키>' 를 남김. 대장장이 = 그 줄이 있고, 이번 영지 방문 중에 넣은 게 아닐 때.
static int FlagHas(const char* pre) {
    if (!g_estKey[0] || s_eq64(g_estKey, "unknown")) return 0;
    u16 p[540]; RelicPath(p, "hb_smith_unlock.txt");
    HANDLE h = CreateFileW(p, 0x80000000, 3, 0, 3, 0, 0);
    if (h == (HANDLE)(long long)-1) return 0;
    static char buf[8192]; DWORD rd = 0; ReadFile(h, buf, sizeof(buf) - 1, &rd, 0); CloseHandle(h); buf[rd] = 0;
    int kl = 0; while (g_estKey[kl]) kl++; int pl = 0; while (pre[pl]) pl++;
    char* s = buf; char* end = buf + rd;
    while (s < end) {
        char* e = s; while (e < end && *e != '\n' && *e != '\r') e++;
        if (e - s == pl + 1 + kl) {
            int ok = 1; for (int i = 0; i < pl; i++) if (s[i] != pre[i]) { ok = 0; break; }
            if (ok && s[pl] == ' ') { for (int i = 0; i < kl; i++) if (s[pl + 1 + i] != g_estKey[i]) { ok = 0; break; } if (ok) return 1; }
        }
        s = e + 1;
    }
    return 0;
}
static void FlagAdd(const char* pre) {
    if (!g_estKey[0] || s_eq64(g_estKey, "unknown")) return;
    u16 p[540]; RelicPath(p, "hb_smith_unlock.txt");
    HANDLE h = CreateFileW(p, 0x00000004 /*FILE_APPEND_DATA*/, 1, 0, 4 /*OPEN_ALWAYS*/, 0, 0);
    if (h == (HANDLE)(long long)-1) return;
    char ln[120]; char* q = addStr(ln, pre); q = addStr(q, " "); q = addStr(q, g_estKey); q = addStr(q, "\r\n");
    DWORD w; WriteFile(h, ln, (DWORD)(q - ln), &w, 0); CloseHandle(h);
}
static int SmithTokenOwned(void) {
    u32 h = HashStr("hb_tk_smith_token");
    if (!FindTrinketClass(h)) return 0;
    static __attribute__((aligned(16))) u64 cnt[2]; cnt[0] = 0; cnt[1] = 0;
    ((OwnCountFn)(g_base + RVA_OWNCOUNT))(cnt, 0, 0);
    int own = ((AtLimitFn)(g_base + RVA_ATLIMIT))(h, cnt) ? 1 : 0;
    ((MapFreeFn)(g_base + RVA_MAPFREE))(cnt, cnt);
    return own;
}
typedef void (*MapInsFn)(void* map, void* pair);
// 2026-12-17 15:35 도착 기록 보강: 플러그인 표시 파일 대신 게임 저장 안의 '완료한 대서사시' 목록을 직접 봄.
//   캠페인+0x1680+0x70 = 벡터(0x20 간격, +0 = 대서사시 이름 해시). exe+0x519390 은 이 벡터에 하나 붙이는 함수(같은 것 두 번 넣지 않게 먼저 확인).
//   표시 파일(hb_smith_unlock.txt 'smitharrival')은 기록용으로만 남김.
static int g_arrInsTown;
static int ArrivalState(void) {   // 1 = 기록 있음, 0 = 없음, -1 = 못 읽음
    u8* c = *(u8**)(g_base + RVA_CAMPAIGN);
    if (!c || !Readable(c + 0x1680 + 0x70, 0x18)) return -1;
    u8* b = *(u8**)(c + 0x16F0); u8* e = *(u8**)(c + 0x16F8);
    if (b == e) return 0;
    if (!b || e < b || (u64)(e - b) % 0x20 || (u64)(e - b) > 0x20 * 4096 || !Readable(b, (SIZE_T)(e - b))) return -1;
    u32 h = HashStr("plot_hb_smith_arrival");
    for (u8* q = b; q < e; q += 0x20) if (*(u32*)q == h) return 1;
    return 0;
}
static void SmithArrivalMark(int inRaid) {   // 가짜 대서사시 완료 넣기 (게임 기록에 없을 때만)
    int st = ArrivalState();
    if (st == 1) return;
    if (st < 0) { Log("대장장이 이벤트: 캠페인 완료 목록을 못 읽어 완료 기록 못 넣음"); return; }
    u8* c = *(u8**)(g_base + RVA_CAMPAIGN);
    static __attribute__((aligned(16))) struct { u32 k; u32 pad; u64 v[3]; } pr;
    pr.k = HashStr("plot_hb_smith_arrival"); pr.pad = 0; pr.v[0] = pr.v[1] = pr.v[2] = 0;
    ((MapInsFn)(g_base + 0x519390u))(c + 0x1680 + 0x70, &pr);
    if (!g_estKey[0] || s_eq64(g_estKey, "unknown")) EstKeyFind();
    if (!FlagHas("smitharrival")) FlagAdd("smitharrival");
    if (!inRaid) g_arrInsTown = 1;
    Log(inRaid ? "대장장이 이벤트: 증표 획득 -> 가짜 대서사시 plot_hb_smith_arrival 완료 기록 (돌아온 주에 이벤트)"
               : "대장장이 이벤트: 영지에서 증표는 있는데 게임 기록에 없음 -> 완료 기록 넣음 (다음 주 이벤트, 원정 한 번 다녀올 때까지 대장장이 잠금)");
}
static void SmithGateCheck(void) {
    int tok = SmithTokenOwned();
    if (tok) SmithArrivalMark(0);   // 증표는 있는데 게임 기록이 없으면(강제 종료 등) 여기서 넣고 잠금
    int st = ArrivalState();
    g_smithOk = (st == 1) && !g_arrInsTown;
    char m[180]; char* q = addStr(m, "대장장이 조건: 게임 도착 기록 "); q = addNum(q, st); q = addStr(q, " / 증표 "); q = addNum(q, tok);
    q = addStr(q, " / 이번 방문에 넣음 "); q = addNum(q, g_arrInsTown);
    q = addStr(q, g_smithOk ? " -> 전환 버튼 보임" : " -> 전환 버튼 숨김"); *q = 0; Log(m);
}

static float g_npcA;   // 0 = 대장장이, 1 = NPC
// 파랑/보라 칸 (원작 영웅 칸 그림 hero_slot.background.png)
static void UiSlot(float x, float y, float sz, int idx, int labelId, int hov) {
    (void)sz;
    UiNine(&g_texTip, x, y, SLOT_W, SLOT_H, 1);   // 원작 설명창 테두리
    if (idx >= 0 && g_relic[idx].used && idx != g_drag && g_texIcon.tex) UiQuad(&g_texIcon, x + 7, y + 7, 72, 144, 1, 1, 1, 1);
    if (hov) UiFrameBox(x + 5, y + 5, 76, 148, 2, 0.95f, 0.85f, 0.5f, 1);
    UiText(labelId, x + (SLOT_W - TxW(labelId)) / 2, y + SLOT_H + 6, 0.85f, 0.78f, 0.6f, 1);
}
static void UiDrawSmith(void) {
    g_npcA = g_npcMode ? 1.0f : 0.0f;   // 14:10 사용자: 마차처럼 바로 바뀌게
    float A = g_npcA;
    if (g_relicSocket >= 0 && (g_relicSocket >= 20 || !g_relic[g_relicSocket].used)) {}   // 파일 문제면 그냥 빈 칸으로 보임
    if (g_edit >= 0 && !g_relic[g_edit].used) g_edit = -1;
    if (A > 0.001f) {
        UiBlitClip(&g_texSmithBg, SMITHBG_X, SMITHBG_Y, PORT_X0, PORT_Y0, PORT_X1, PORT_Y1, A);
        UiBlitClip(&g_texNpc, NPC_X, NPC_Y, PORT_X0, PORT_Y0, PORT_X1, PORT_Y1, A);
        UiBlitClip(&g_texSmithBg, SMITHBG_X, SMITHBG_Y, COVER_X0, COVER_Y0, CLOSE_X0, CLOSE_Y1, A);
        UiBlitClip(&g_texSmithBg, SMITHBG_X, SMITHBG_Y, COVER_X0, CLOSE_Y1, COVER_X1, COVER_Y1, A);
        UiRect(COVER_X0, COVER_Y0, CLOSE_X0 - COVER_X0, CLOSE_Y1 - COVER_Y0, 0.03f, 0.027f, 0.024f, 0.55f * A);
        UiRect(COVER_X0, CLOSE_Y1, COVER_X1 - COVER_X0, COVER_Y1 - CLOSE_Y1, 0.03f, 0.027f, 0.024f, 0.55f * A);
        // 파랑·보라 칸
        int dragOver = g_drag >= 0;
        UiSlot(EDIT_X, EDIT_Y, EDIT_S, g_edit, TX_EDITSLOT, (dragOver || g_edit >= 0) && In(g_umx, g_umy, EDIT_X, EDIT_Y, SLOT_W, SLOT_H));
        UiSlot(NEXT_X, NEXT_Y, NEXT_S, g_relicSocket, TX_NEXTSLOT, (dragOver || g_relicSocket >= 0) && In(g_umx, g_umy, NEXT_X, NEXT_Y, SLOT_W, SLOT_H));
        if (g_edit < 0 && g_relicSocket < 0 && !g_bagOpen) UiText(TX_DRAGHINT, 1177 - TxW(TX_DRAGHINT) / 2, 162, 0.65f, 0.6f, 0.52f, 1);
        UiDrawRows(A);   // 3줄 패널 (5단계-4)
        // 초록: 보관함 버튼
        int hb = In(g_umx, g_umy, BAG_X, SW_Y, SW_S, SW_S);
        // 14:30 사용자: 초록 버튼 = 오른쪽 아래 장신구 가방 아이콘(상자, realm_inventory.icon.png)
        if (g_texBagBtn.tex) { float cc = (hb || g_bagOpen) ? 1.0f : 0.85f; UiQuad(&g_texBagBtn, BAG_X, SW_Y, SW_S, SW_S, cc, cc, cc, A); }
        else { UiRect(BAG_X, SW_Y, SW_S, SW_S, 0.08f, 0.07f, 0.05f, 0.92f * A); UiIconSquare(BAG_X + 8, SW_Y + 8, SW_S - 16, A); }
    }
    if (g_npcMode && g_bagOpen) UiDrawBag();
    if (g_npcMode && g_listOpen) UiDrawList();
    if (g_npcMode && g_listOpen && g_texBagBtn.tex) UiQuad(&g_texBagBtn, BAG_X, SW_Y, SW_S, SW_S, 0.85f, 0.85f, 0.85f, 1);
    if (g_npcMode) UiDrawListBtn();
    // 주황: 전환 버튼 (항상, 보관함 창보다 위)
    int hov = InSwitch(g_umx, g_umy);
    float c = hov ? 1.0f : 0.85f;
    if (g_texSwitch.tex) UiQuad(&g_texSwitch, SW_X, SW_Y, SW_S, SW_S, c, c, c, 1.0f);
    else { UiRect(SW_X, SW_Y, SW_S, SW_S, 0.15f, 0.10f, 0.05f, 0.9f); UiFrameBox(SW_X, SW_Y, SW_S, SW_S, 3, 0.8f, 0.55f, 0.2f, 1); }
    // 15:31 사용자: 마차 전환 아이콘처럼 아래 가운데 동그란 전환 표시 (원작 DLC fx\estate_merchant_swap 화살표 + 링·빛)
    if (g_texSwapBadge.tex) { float bc = hov ? 1.0f : 0.9f; UiQuad(&g_texSwapBadge, SW_X + SW_S / 2 - 48, SW_Y + SW_S - 48, 96, 96, bc, bc, bc, 1.0f); }
    if (g_npcMode && g_bagOpen && g_texBagBtn.tex) UiQuad(&g_texBagBtn, BAG_X, SW_Y, SW_S, SW_S, 1, 1, 1, 1);   // 보관함 창 위에서도 초록 버튼 보이게
    if (!g_npcMode) return;
    if (g_listOpen) return;   // 목록 창이 열려 있으면 설명창·알림 안 그림
    // 끄는 중인 그림
    if (g_drag >= 0) { if (g_texIcon.tex) UiQuad(&g_texIcon, g_umx - 36, g_umy - 72, 72, 144, 1, 1, 1, 0.85f); return; }
    // 설명창 (보관함 칸, 파랑, 보라)
    int tip = -1;
    if (g_bagOpen) { int b = BagSlotAt(g_umx, g_umy); if (b >= 0 && g_relic[b].used) tip = b; }
    if (tip < 0 && g_edit >= 0 && In(g_umx, g_umy, EDIT_X, EDIT_Y, SLOT_W, SLOT_H)) tip = g_edit;
    if (tip < 0 && g_relicSocket >= 0 && g_relicSocket < 20 && g_relic[g_relicSocket].used && In(g_umx, g_umy, NEXT_X, NEXT_Y, SLOT_W, SLOT_H)) tip = g_relicSocket;
    if (tip >= 0) UiTooltip(tip, g_umx, g_umy);
    else if (!g_bagOpen || g_umx >= BAGW_X + BAGW_W) UiDrawCellTip();
    UiDrawNotice();
}

static void JournalFrame(void); static int JournalEvent(void* ev);
// 2026-12-21 그래픽 설정(해상도/전체화면 전환 등)으로 게임이 GL 컨텍스트를 새로 만들면 예전 그림(텍스처) 번호는 못 씀.
// 컨텍스트가 바뀐 걸 보면 그림 번호를 비워서 다음 프레임에 다시 올림.
static UiTex g_texJournal; static int g_jLoadTried;
typedef void* (__stdcall *wglGetCurrentContext_t)(void);
static wglGetCurrentContext_t wgl_GetCurCtx; static void* g_glCtx; static int g_glCtxLog;
static void UiCheckCtx(void) {
    if (!wgl_GetCurCtx) { void* gl = GetModuleHandleA("opengl32.dll"); if (gl) wgl_GetCurCtx = (wglGetCurrentContext_t)GetProcAddress(gl, "wglGetCurrentContext"); if (!wgl_GetCurCtx) return; }
    void* c = wgl_GetCurCtx(); if (!c) return;
    if (g_glCtx && c != g_glCtx) {
        UiTex* all[] = { &g_texWhite, &g_texSwitch, &g_texSmithBg, &g_texNpc, &g_texText, &g_texIcon, &g_texSwapBadge, &g_texBagBtn, &g_texBagBg, &g_texTip,
                         &g_texReqLock, &g_texReqBuy, &g_texReqDone, &g_texReqHover, &g_texSlotBg, &g_texDivider, &g_texHGrid, &g_texJournal,
                         &g_texRowIcon[0], &g_texRowIcon[1], &g_texRowIcon[2], &g_texRowIcon[3] };
        for (unsigned i = 0; i < sizeof(all) / sizeof(all[0]); i++) all[i]->tex = 0;
        g_jLoadTried = 0;
        if (g_glCtxLog < 5) { g_glCtxLog++; Log("NPC 창: 그래픽 설정이 바뀌어 그림을 다시 올림"); }
    }
    g_glCtx = c;
}
// OnFrame 에서 부름 (게임이 이번 프레임을 다 그린 뒤)
static void RelicUiFrame(void* window) {
    g_win = window;
    if (g_uiInit == 0) { g_uiInit = UiResolve() ? 1 : -1; if (g_uiInit == 1) Log("NPC 창: 준비됨"); }
    if (g_uiInit != 1 || !g_win) return;
    UiCheckCtx();
    {   // 2026-12-21 진단용: 창 크기가 바뀔 때마다 기록 (진단 파일 HB-I02 가 읽음)
        static int lw, lh, ld, lc; int ww, wh, dw, dh; UiSizes(&ww, &wh, &dw, &dh);
        if ((ww != lw || wh != lh || dw != ld) && lc < 20) {
            lw = ww; lh = wh; ld = dw; lc++;
            char b[120]; char* q = addStr(b, "창 크기 "); q = addNum(q, ww); q = addStr(q, "x"); q = addNum(q, wh);
            q = addStr(q, " (그림 "); q = addNum(q, dw); q = addStr(q, "x"); q = addNum(q, dh); q = addStr(q, ")"); *q = 0; Log(b);
        }
    }
    JournalFrame();
    if (!g_texWhite.tex) {
        static u8 w4[16] = { 255,255,255,255, 255,255,255,255, 255,255,255,255, 255,255,255,255 }; UiMakeTex(&g_texWhite, 2, 2, w4);
        UiLoadRaw(&g_texSwitch, "hb_relicui\\switch.raw"); UiLoadRaw(&g_texSmithBg, "hb_relicui\\smith_bg.raw"); UiLoadRaw(&g_texNpc, "hb_relicui\\npc_char.raw");
        UiLoadRaw(&g_texText, "hb_relicui\\text.raw"); UiLoadRaw(&g_texIcon, "hb_relicui\\relic_icon.raw");
        UiLoadRaw(&g_texBagBg, "hb_relicui\\bag_bg.raw"); UiLoadRaw(&g_texTip, "hb_relicui\\tip_bg.raw");
        UiLoadRaw(&g_texReqLock, "hb_relicui\\req_locked.raw"); UiLoadRaw(&g_texReqBuy, "hb_relicui\\req_buy.raw"); UiLoadRaw(&g_texReqDone, "hb_relicui\\req_done.raw");
        UiLoadRaw(&g_texReqHover, "hb_relicui\\req_hover.raw"); UiLoadRaw(&g_texSlotBg, "hb_relicui\\slot_bg.raw"); UiLoadRaw(&g_texDivider, "hb_relicui\\divider.raw");
        UiLoadRaw(&g_texHGrid, "hb_relicui\\bag_hgrid.raw"); UiLoadRaw(&g_texBagBtn, "hb_relicui\\bag_btn.raw"); UiLoadRaw(&g_texSwapBadge, "hb_relicui\\swap_badge.raw");
        UiLoadRaw(&g_texRowIcon[0], "hb_relicui\\row_icon0.raw"); UiLoadRaw(&g_texRowIcon[1], "hb_relicui\\row_icon1.raw"); UiLoadRaw(&g_texRowIcon[2], "hb_relicui\\row_icon3.raw"); UiLoadRaw(&g_texRowIcon[3], "hb_relicui\\row_icon2.raw");   // 19:10 3번째 줄 = 능력치 2(갑옷 아이콘), 4번째 = 패널티
    }
    if (++g_smithChk >= 6) {   // 0.1초마다 화면 확인
        g_smithChk = 0;
        int s = (EstateGold() >= 0) && !(g_ruCnt > 0 && g_frameNo - g_ruLast < 120) && UiProbeSmith();
        if (s != g_smithSeen) { g_smithSeen = s; Log(s ? "NPC 창: 대장간 화면 보임" : "NPC 창: 대장간 화면 사라짐"); if (s) { EstKeyFind(); SmithGateCheck(); } if (!s) { g_npcMode = 0; g_npcA = 0; g_bagOpen = 0; g_listOpen = 0; g_edit = -1; g_drag = -1; g_dragDown = -1; } }
    }
    if (!g_smithSeen || !g_smithOk) return;
    UiBegin(); UiDrawSmith(); UiEnd();
}

// OnEvent: 1 을 돌려주면 게임에 안 넘김
static int RelicUiEvent(void* ev) {
    if (g_uiInit != 1 || !ev) return 0;
    if (JournalEvent(ev)) return 1;
    u32 type = *(u32*)ev;
    if (type != 0x400 && type != 0x401 && type != 0x402) return 0;   // 마우스 움직임/누름/뗌
    int x = *(int*)((u8*)ev + 20), y = *(int*)((u8*)ev + 24);
    float k, ox, oy; Map1080(&k, &ox, &oy);
    float cx = (x - ox) / k, cy = (y - oy) / k;
    g_umx = cx; g_umy = cy;
    if (!g_smithSeen || !g_smithOk) return 0;
    int inBag = g_npcMode && g_bagOpen && In(cx, cy, BAGW_X, BAGW_Y, BAGW_W, BAGW_H);
    int onList = g_npcMode && In(cx, cy, LBTN_X, LBTN_Y, LBTN_W, LBTN_H);
    if (g_npcMode && g_listOpen && type != 0x400) {   // 20:10 목록 창: 버튼들만 받고 나머지 클릭은 먹음(닫기 X 는 게임에)
        u8 bt = *((u8*)ev + 16);
        if (bt == 3) { if (type == 0x402) { g_listOpen = 0; Sfx(SFX_CLOSE); } return 1; }
        if (bt == 1 && onList) { if (type == 0x402) { g_listOpen = 0; Sfx(SFX_CLOSE); } return 1; }
        if (bt == 1 && In(cx, cy, BAG_X, SW_Y, SW_S, SW_S)) { if (type == 0x402) { g_listOpen = 0; g_bagOpen = 1; Sfx(SFX_BAGOPEN); } return 1; }
        if (bt == 1 && InSwitch(cx, cy)) { if (type == 0x402) { g_listOpen = 0; g_npcMode = 0; g_bagOpen = 0; g_edit = -1; Sfx(SFX_CLOSE); Log("NPC 창: 대장장이로 전환"); } return 1; }
        if (cx >= CLOSE_X0 && cy < CLOSE_Y1) return 0;
        return 1;
    }
    if (type == 0x400) {
        // 누른 채 8px 넘게 움직이면 끌기 시작
        if (g_dragDown >= 0 && g_drag < 0) { float dx = cx - g_dragX0, dy = cy - g_dragY0; if (dx * dx + dy * dy > 64) { g_drag = g_dragDown; Sfx(SFX_PICK); } }
        // 마우스 올림 소리: 새 대상에 들어갈 때 한 번
        int hv = -1;
        if (g_drag < 0) {
            if (InSwitch(cx, cy)) hv = 1;
            else if (g_npcMode && In(cx, cy, BAG_X, SW_Y, SW_S, SW_S)) hv = 2;
            else if (onList) hv = 3;
            else if (g_npcMode && g_listOpen) hv = -1;
            else if (g_npcMode && g_bagOpen && In(cx, cy, BAGW_X, BAGW_Y, BAGW_W, BAGW_H)) { int b = BagSlotAt(cx, cy); if (b >= 0 && g_relic[b].used) hv = 100 + b; }
            else if (g_npcMode && !g_bagOpen || (g_npcMode && cx >= BAGW_X + BAGW_W)) {
                int r_, c_; if (CellAt(cx, cy, &r_, &c_)) { int cc[NROW]; EstGet(cc); if (c_ == cc[r_] && cc[r_] < 10) hv = 10 + r_; }
                else if (In(cx, cy, EDIT_X, EDIT_Y, SLOT_W, SLOT_H) && g_edit >= 0) hv = 50;
                else if (In(cx, cy, NEXT_X, NEXT_Y, SLOT_W, SLOT_H) && g_relicSocket >= 0) hv = 51;
            }
        }
        if (hv != g_hovId) { g_hovId = hv; if (hv >= 0) Sfx(SFX_HOVER); }
        return 0;
    }
    u8 button = *((u8*)ev + 16);
    if (button != 1) {
        if (g_npcMode && type == 0x402) { char m[80]; char* q = addStr(m, "NPC 창: 버튼 "); q = addNum(q, button); q = addStr(q, " 뗌"); *q = 0; static int rl; if (rl++ < 20) Log(m); }
        if (g_npcMode && button == 3 && type == 0x402) {   // 오른쪽 클릭: 파랑/보라 비우기, 아니면 보관함 닫기
            if (In(cx, cy, EDIT_X, EDIT_Y, SLOT_W, SLOT_H) && g_edit >= 0) { g_edit = -1; Sfx(SFX_REMOVE); return 1; }
            if (In(cx, cy, NEXT_X, NEXT_Y, SLOT_W, SLOT_H) && g_relicSocket >= 0) { RelicSetSocket(-1); Sfx(SFX_REMOVE); return 1; }
            if (g_bagOpen) { g_bagOpen = 0; Sfx(SFX_BAGCLOSE); return 1; }
        }
        return g_npcMode && (InCover(cx, cy) || inBag);
    }
    // 왼쪽 버튼 뗌: 끌기 끝 (14:28: 보라에 있던 아이템을 파랑에 놓으면 옮김(보라는 비움), 파랑/보라에서 끌어 칸 밖에 놓으면 비움)
    if (type == 0x402 && g_drag >= 0) {
        int i = g_drag, from = g_dragFrom; g_drag = -1; g_dragDown = -1;
        int toEdit = In(cx, cy, EDIT_X, EDIT_Y, SLOT_W, SLOT_H), toNext = In(cx, cy, NEXT_X, NEXT_Y, SLOT_W, SLOT_H);
        char m[120]; char* q = addStr(m, "NPC 창: 끌어 놓기 칸 "); q = addNum(q, i); q = addStr(q, toEdit ? " -> 성능 바꿀 칸" : toNext ? " -> 다음 영지 칸" : " -> 칸 밖"); *q = 0; Log(m);
        if (toEdit) { if (i == g_relicSocket) RelicSetSocket(-1); g_edit = i; Sfx(SFX_EQUIP); }
        else if (toNext) { if (i == g_edit) g_edit = -1; RelicSetSocket(i); Sfx(SFX_EQUIP); }
        else { if (from == 1) g_edit = -1; else if (from == 2) RelicSetSocket(-1); Sfx(SFX_REMOVE); }
        return 1;
    }
    // 파랑/보라 칸에서 끌기 시작
    if (g_npcMode && type == 0x401) {
        if (In(cx, cy, EDIT_X, EDIT_Y, SLOT_W, SLOT_H) && g_edit >= 0) { g_dragDown = g_edit; g_dragFrom = 1; g_dragX0 = cx; g_dragY0 = cy; return 1; }
        if (In(cx, cy, NEXT_X, NEXT_Y, SLOT_W, SLOT_H) && g_relicSocket >= 0 && g_relicSocket < 20 && g_relic[g_relicSocket].used) { g_dragDown = g_relicSocket; g_dragFrom = 2; g_dragX0 = cx; g_dragY0 = cy; return 1; }
    }
    if (g_npcMode && !inBag && (type == 0x401 || type == 0x402)) {   // 3줄 패널 칸
        int r_, c_; if (CellAt(cx, cy, &r_, &c_)) { if (type == 0x402) CellClick(r_, c_); return 1; }
    }
    if (InSwitch(cx, cy)) {
        if (type == 0x402) { g_npcMode = !g_npcMode; g_bagOpen = 0; g_edit = -1; Sfx(g_npcMode ? SFX_OPEN : SFX_CLOSE); Log(g_npcMode ? "NPC 창: 특수 아이템 NPC 로 전환" : "NPC 창: 대장장이로 전환"); }
        return 1;
    }
    if (g_npcMode && In(cx, cy, BAG_X, SW_Y, SW_S, SW_S)) { if (type == 0x402) { g_bagOpen = !g_bagOpen; Sfx(g_bagOpen ? SFX_BAGOPEN : SFX_BAGCLOSE); } return 1; }
    if (onList) { if (type == 0x402) { g_listOpen = 1; g_bagOpen = 0; Sfx(SFX_OPEN); Log("NPC 창: 옵션 목록 열기"); } return 1; }
    if (inBag) {
        int i = BagSlotAt(cx, cy);
        int shift = u32_GetKeyState && (u32_GetKeyState(0x10) & 0x8000);
        if (type == 0x401) { if (i >= 0 && g_relic[i].used && !shift) { g_dragDown = i; g_dragFrom = 0; g_dragX0 = cx; g_dragY0 = cy; } }
        else { if (i >= 0 && shift && g_relic[i].used) { RelicSell(i); Sfx(SFX_SELL); } g_dragDown = -1; }
        return 1;
    }
    if (type == 0x402) g_dragDown = -1;
    if (g_npcMode && InCover(cx, cy)) return 1;
    return 0;
}


// ================= 2026-12-17 선조의 일지 종이 화면 =================
// 원정 중 파티 인벤토리 칸(1080 기준 x 980+80*열, y 740+162*줄, 8칸 x 2줄)에서 선조의 일지(quest_item hb_ancestor_journal)를
// 왼쪽 클릭하면 화면 가운데에 종이(dd_plugins\hb_relicui\journal_page.raw, 원작 영지 이벤트 두루마리 + 게임 글꼴 대본)를 띄움.
// 아무 클릭이나 ESC 로 닫음. 열려 있는 동안 마우스/키 입력은 게임에 안 넘김.
static int g_jOpen, g_jLog;   // g_texJournal, g_jLoadTried 는 위(UiCheckCtx 앞)로 옮김
static int JournalSlotAt(float x, float y) {
    if (y < 740 || y >= 740 + 162 * 2 || x < 980 || x >= 980 + 80 * 8) return -1;
    int col = (int)((x - 980) / 80), row = (int)((y - 740) / 162);
    return row * 8 + col;
}
static int JournalIndex(void) {   // 파티 인벤토리에서 일지 칸 번호
    u8* r = *(u8**)(g_base + RVA_RAID);
    if (!r || !Readable(r, 0x5400)) return -1;
    u8** ib = (u8**)(r + 0x218 + 8);
    if (!Readable(ib, 16) || !ib[0] || ib[1] <= ib[0] || (u64)(ib[1] - ib[0]) % 0x5A8 || (u64)(ib[1] - ib[0]) > 0x5A8 * 64) return -1;
    u32 h = HashStr("hb_ancestor_journal"); int i = 0;
    for (u8* it = ib[0]; it < ib[1]; it += 0x5A8, i++) if (*(int*)it > 0 && *(u32*)(it + 0x88) == h) return i;
    return -1;
}
static void JournalFrame(void) {
    if (!g_jOpen) return;
    if (!(g_ruCnt > 0 && g_frameNo - g_ruLast < 120)) { g_jOpen = 0; return; }   // 원정 화면이 아니면 닫음
    if (!g_texJournal.tex) {
        if (g_jLoadTried) { g_jOpen = 0; return; }
        g_jLoadTried = 1;
        if (!UiLoadRaw(&g_texJournal, "hb_relicui\\journal_page.raw")) { Log("선조의 일지: 종이 그림을 못 읽음"); g_jOpen = 0; return; }
    }
    float h = 1000.0f, w = h * g_texJournal.w / (float)g_texJournal.h;
    UiBegin();
    UiRect(-400, -400, 2720, 1880, 0, 0, 0, 0.72f);
    UiQuad(&g_texJournal, (1920 - w) / 2, (1080 - h) / 2, w, h, 1, 1, 1, 1);
    UiEnd();
}
static int JournalEvent(void* ev) {   // 1 = 게임에 안 넘김
    u32 type = *(u32*)ev;
    if (g_jOpen) {
        if (type == 0x300) { int sym = *(int*)((u8*)ev + 20); if (sym == 27) { g_jOpen = 0; Sfx(SFX_CLOSE); } return 1; }
        if (type == 0x301) return 1;
        if (type == 0x401) return 1;
        if (type == 0x402) { g_jOpen = 0; Sfx(SFX_CLOSE); return 1; }
        if (type == 0x403) return 1;   // 휠
        return 0;
    }
    if (type != 0x401 && type != 0x402) return 0;
    if (*(u8*)((u8*)ev + 16) != 1) return 0;   // 왼쪽 버튼만
    if (!(g_ruCnt > 0 && g_frameNo - g_ruLast < 120)) return 0;   // 원정 화면에서만
    int x = *(int*)((u8*)ev + 20), y = *(int*)((u8*)ev + 24);
    float k, ox, oy; Map1080(&k, &ox, &oy);
    int slot = JournalSlotAt((x - ox) / k, (y - oy) / k);
    if (slot < 0) return 0;
    int ji = JournalIndex();
    if (ji < 0 || ji != slot) return 0;
    if (type == 0x402) { g_jOpen = 1; Sfx(SFX_OPEN); if (g_jLog++ < 20) Log("선조의 일지: 종이 화면 열기"); }
    return 1;   // 누름·뗌 둘 다 먹음(끌기 안 되게)
}
