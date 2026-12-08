// Frostbyte Menu preview: draws the real menu (src/ui/MenuUI.cpp) outside of
// GD, over a blurred GD screenshot.
//
//   frostbyte-preview                      open a window you can click around in
//                                          (F12 saves preview.png)
//   frostbyte-preview --shot out.png       render once and save a PNG
//       --tab N          open tab N (0 Universal, 1 Visual, 2 Player, 3 Level, 4 Bypass, 5 Creator, 6 Macro, 7 Menu)
//       --hover X,Y      put the mouse at X,Y (pixels) before the shot
//       --size WxH       canvas size (default 1280x720)
//       --bg file.png    background image (default assets/background.png)
//       --macro N        Macro tab state: 0 off, 1 recording, 2 playing

#include "ui/MenuUI.hpp"

#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <imgui_impl_win32.h>

#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <GL/gl.h>

#include <algorithm>
#include <cfloat>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

using Microsoft::WRL::ComPtr;

namespace {
    // ---------- the menu's state (stands in for the mod's hacks) ----------

    // Every on/off value by key, like hacks::kFlags in the mod.
    std::map<std::string, bool> g_flags = {
        {"speedhack", true}, {"safe-mode", true}, {"no-transitions", false},
        {"run-in-background", false}, {"fps-unlock", true}, {"hitboxes", false},
        {"show-fps", false}, {"no-death-effect", true}, {"no-respawn-blink", false},
        {"no-shake", false}, {"no-mirror", false}, {"hide-attempts", false},
        {"hide-progress", false}, {"hide-pause-button", false}, {"hide-player", false},
        {"no-new-best", false}, {"noclip", true}, {"jump-hack", false},
        {"unlock-icons", false}, {"practice-music", true}, {"animations", true},
    };
    // Number values by key, like hacks::kValues.
    std::map<std::string, float> g_values = {
        {"pitch", 1.f}, {"auto-kill-percent", 50.f}, {"respawn-time", 0.5f}, {"click-interval", 2.f},
    };
    float g_speed = 0.7f;
    float g_fpsCap = 240.f;
    float g_accent[3] = {143 / 255.f, 227 / 255.f, 1.f};
    float g_glassOpacity = 0.62f;
    bool g_open = true;
    unsigned g_blurTex = 0;

    // A stand-in macro recorder for the Macro tab (nothing is read or written).
    int g_macroState = 0;
    int g_macroInputs = 132;
    std::vector<std::string> g_macroFiles = {"bloodbath attempt", "stereo madness", "the nightmare 100"};
    std::string g_macroMessage = "Loaded stereo madness.frm.";

    ui::MacroHost makeMacroHost() {
        ui::MacroHost m;
        m.state = [] { return g_macroState; };
        m.setState = [](int s) { g_macroState = s; };
        m.inputCount = [] { return g_macroInputs; };
        m.playIndex = [] { return g_macroInputs / 3; };
        m.levelName = [] { return "Stereo Madness"; };
        m.clear = [] { g_macroInputs = 0; };
        m.fileCount = [] { return int(g_macroFiles.size()); };
        m.fileName = [](int i) { return g_macroFiles[size_t(i)].c_str(); };
        m.refresh = [] {};
        m.save = [](char const* name) {
            g_macroFiles.push_back(name);
            g_macroMessage = std::string("Saved ") + name + ".frm.";
            return true;
        };
        m.load = [](char const* name) {
            g_macroMessage = std::string("Loaded ") + name + ".frm.";
            return true;
        };
        m.remove = [](char const* name) {
            g_macroFiles.erase(std::find(g_macroFiles.begin(), g_macroFiles.end(), std::string(name)));
            g_macroMessage = std::string("Deleted ") + name + ".frm.";
            return true;
        };
        m.message = [] { return g_macroMessage.c_str(); };
        return m;
    }

    // ---------- images (Windows Imaging Component, no extra libraries) ----------

    struct Image {
        int w = 0, h = 0;
        std::vector<unsigned char> rgba;
    };

    ComPtr<IWICImagingFactory> wic() {
        static ComPtr<IWICImagingFactory> factory;
        if (!factory) {
            CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
        }
        return factory;
    }

    bool loadImage(std::wstring const& path, Image& out) {
        auto f = wic();
        ComPtr<IWICBitmapDecoder> decoder;
        ComPtr<IWICBitmapFrameDecode> frame;
        ComPtr<IWICFormatConverter> conv;
        if (!f || FAILED(f->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &decoder))) return false;
        if (FAILED(decoder->GetFrame(0, &frame)) || FAILED(f->CreateFormatConverter(&conv))) return false;
        if (FAILED(conv->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom))) return false;
        UINT w, h;
        conv->GetSize(&w, &h);
        out.w = w;
        out.h = h;
        out.rgba.resize(size_t(w) * h * 4);
        return SUCCEEDED(conv->CopyPixels(nullptr, w * 4, UINT(out.rgba.size()), out.rgba.data()));
    }

    // `rgba` is top-down.
    bool savePng(std::wstring const& path, int w, int h, std::vector<unsigned char> const& rgba) {
        std::vector<unsigned char> bgra(rgba.size());
        for (size_t i = 0; i < rgba.size(); i += 4) {
            bgra[i] = rgba[i + 2];
            bgra[i + 1] = rgba[i + 1];
            bgra[i + 2] = rgba[i];
            bgra[i + 3] = 255;
        }
        auto f = wic();
        ComPtr<IWICStream> stream;
        ComPtr<IWICBitmapEncoder> encoder;
        ComPtr<IWICBitmapFrameEncode> frame;
        ComPtr<IPropertyBag2> props;
        if (!f || FAILED(f->CreateStream(&stream)) || FAILED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE))) return false;
        if (FAILED(f->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) || FAILED(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache))) return false;
        if (FAILED(encoder->CreateNewFrame(&frame, &props)) || FAILED(frame->Initialize(props.Get()))) return false;
        WICPixelFormatGUID fmt = GUID_WICPixelFormat32bppBGRA;
        frame->SetSize(w, h);
        frame->SetPixelFormat(&fmt);
        if (FAILED(frame->WritePixels(h, w * 4, UINT(bgra.size()), bgra.data()))) return false;
        return SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
    }

    // Fits the image to the canvas (cover), returning a top-down RGBA canvas.
    Image cover(Image const& src, int w, int h) {
        Image out{w, h, std::vector<unsigned char>(size_t(w) * h * 4)};
        float s = std::max(float(w) / src.w, float(h) / src.h);
        float ox = (src.w * s - w) / 2.f, oy = (src.h * s - h) / 2.f;
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                int sx = std::clamp(int((x + ox) / s), 0, src.w - 1);
                int sy = std::clamp(int((y + oy) / s), 0, src.h - 1);
                std::copy_n(&src.rgba[(size_t(sy) * src.w + sx) * 4], 4, &out.rgba[(size_t(y) * w + x) * 4]);
            }
        }
        return out;
    }

    // Approximates the mod's GPU blur: quarter size, then three box blurs.
    Image blurred(Image const& src) {
        int w = std::max(1, src.w / 4), h = std::max(1, src.h / 4);
        std::vector<float> a(size_t(w) * h * 3), b(a.size());
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                for (int c = 0; c < 3; ++c) {
                    float sum = 0;
                    for (int dy = 0; dy < 4; ++dy)
                        for (int dx = 0; dx < 4; ++dx)
                            sum += src.rgba[(size_t(y * 4 + dy) * src.w + (x * 4 + dx)) * 4 + c];
                    a[(size_t(y) * w + x) * 3 + c] = sum / 16.f;
                }
        int r = 5;
        auto pass = [&](std::vector<float>& in, std::vector<float>& out, bool horizontal) {
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x)
                    for (int c = 0; c < 3; ++c) {
                        float sum = 0;
                        for (int k = -r; k <= r; ++k) {
                            int sx = horizontal ? std::clamp(x + k, 0, w - 1) : x;
                            int sy = horizontal ? y : std::clamp(y + k, 0, h - 1);
                            sum += in[(size_t(sy) * w + sx) * 3 + c];
                        }
                        out[(size_t(y) * w + x) * 3 + c] = sum / (2 * r + 1);
                    }
        };
        for (int i = 0; i < 3; ++i) {
            pass(a, b, true);
            pass(b, a, false);
        }
        Image out{w, h, std::vector<unsigned char>(size_t(w) * h * 4)};
        for (size_t i = 0; i < size_t(w) * h; ++i) {
            for (int c = 0; c < 3; ++c) out.rgba[i * 4 + c] = (unsigned char)std::clamp(a[i * 3 + c] + 0.5f, 0.f, 255.f);
            out.rgba[i * 4 + 3] = 255;
        }
        return out;
    }

    // Uploads bottom-up, like a GL screen copy, so the menu's UV flip holds.
    GLuint upload(Image const& img) {
        std::vector<unsigned char> flipped(img.rgba.size());
        size_t row = size_t(img.w) * 4;
        for (int y = 0; y < img.h; ++y) {
            std::copy_n(&img.rgba[size_t(img.h - 1 - y) * row], row, &flipped[size_t(y) * row]);
        }
        GLuint tex;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, 0x812F); // GL_CLAMP_TO_EDGE
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, 0x812F);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, img.w, img.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, flipped.data());
        return tex;
    }

    // ---------- framebuffer for headless shots (GL 3.0 functions) ----------

    using PFNGenFB = void(APIENTRY*)(GLsizei, GLuint*);
    using PFNBindFB = void(APIENTRY*)(GLenum, GLuint);
    using PFNFBTex = void(APIENTRY*)(GLenum, GLenum, GLenum, GLuint, GLint);
    using PFNSwapInterval = BOOL(APIENTRY*)(int);
    constexpr GLenum kFramebuffer = 0x8D40, kColorAttachment0 = 0x8CE0;

    std::vector<unsigned char> readPixels(int w, int h) {
        std::vector<unsigned char> px(size_t(w) * h * 4), top(px.size());
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
        size_t row = size_t(w) * 4;
        for (int y = 0; y < h; ++y) std::copy_n(&px[size_t(h - 1 - y) * row], row, &top[size_t(y) * row]);
        return top;
    }

    // ---------- window ----------

    LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wp, lp)) return true;
        if (msg == WM_DESTROY) {
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

    std::wstring widen(std::string const& s) {
        int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
        std::wstring w(n ? n - 1 : 0, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, w.data(), n);
        return w;
    }

    void drawFrame(GLuint bgTex, int w, int h) {
        ImGui::NewFrame();
        // The "game" behind the menu.
        ImGui::GetBackgroundDrawList()->AddImage(static_cast<ImTextureID>(static_cast<intptr_t>(bgTex)),
            {0, 0}, {float(w), float(h)}, {0, 1}, {1, 0});
        if (g_open) {
            static ui::Host host = [] {
                ui::Host h;
                h.flag = [](char const* key) -> bool* {
                    return &g_flags[key]; // any key the menu asks for exists here
                };
                h.value = [](char const* key) -> float* {
                    auto it = g_values.find(key);
                    return it == g_values.end() ? nullptr : &it->second;
                };
                h.activeCount = [] {
                    int n = 0;
                    for (auto const& [key, on] : g_flags) n += on && key != "safe-mode" && key != "animations";
                    return n;
                };
                h.speed = &g_speed;
                h.fpsCap = &g_fpsCap;
                h.accent = g_accent;
                h.glassOpacity = &g_glassOpacity;
                h.version = "v1.0.0";
                h.onClose = [] { g_open = false; };
                h.blurTexture = [] { return g_blurTex; };
                static ui::MacroHost const macroHost = makeMacroHost();
                h.macro = &macroHost;
                return h;
            }();
            ui::draw(host);
        }
        else {
            ImGui::GetForegroundDrawList()->AddText({20, 20}, IM_COL32_WHITE, "Menu closed. Press Insert to open it again.");
        }
        ImGui::Render();
        glViewport(0, 0, w, h);
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }
}

int main(int argc, char** argv) {
    std::string shot, bgPath = PREVIEW_ASSETS "/background.png";
    int width = 1280, height = 720, tab = -1;
    float hoverX = -FLT_MAX, hoverY = -FLT_MAX;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto next = [&]() -> std::string { return i + 1 < argc ? argv[++i] : ""; };
        if (a == "--shot") shot = next();
        else if (a == "--tab") tab = std::atoi(next().c_str());
        else if (a == "--hover") std::sscanf(next().c_str(), "%f,%f", &hoverX, &hoverY);
        else if (a == "--size") std::sscanf(next().c_str(), "%dx%d", &width, &height);
        else if (a == "--bg") bgPath = next();
        else if (a == "--macro") g_macroState = std::atoi(next().c_str());
        else {
            std::printf("Unknown option %s (see the top of preview/main.cpp)\n", a.c_str());
            return 1;
        }
    }
    bool headless = !shot.empty();

    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    WNDCLASSEXW wc{sizeof(wc), CS_OWNDC, wndProc, 0, 0, GetModuleHandleW(nullptr), nullptr, LoadCursor(nullptr, IDC_ARROW), nullptr, nullptr, L"FrostbytePreview", nullptr};
    RegisterClassExW(&wc);
    RECT rect{0, 0, width, height};
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRect(&rect, style, FALSE);
    HWND hwnd = CreateWindowW(wc.lpszClassName, L"Frostbyte Menu Preview", style, CW_USEDEFAULT, CW_USEDEFAULT,
        rect.right - rect.left, rect.bottom - rect.top, nullptr, nullptr, wc.hInstance, nullptr);

    HDC dc = GetDC(hwnd);
    PIXELFORMATDESCRIPTOR pfd{sizeof(pfd), 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 32};
    pfd.cAlphaBits = 8;
    SetPixelFormat(dc, ChoosePixelFormat(dc, &pfd), &pfd);
    HGLRC glrc = wglCreateContext(dc);
    wglMakeCurrent(dc, glrc);

    // Background: the screenshot, and a blurred copy for the menu's glass.
    Image src;
    if (!loadImage(widen(bgPath), src)) {
        std::printf("Couldn't load background %s\n", bgPath.c_str());
        return 1;
    }
    Image bg = cover(src, width, height);
    GLuint bgTex = upload(bg);
    g_blurTex = upload(blurred(bg));

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    ui::loadFonts();
    ui::applyStyle();
    if (tab >= 0) ui::setTab(tab);
    ImGui_ImplOpenGL3_Init("#version 130");

    if (headless) {
        // Render into an offscreen framebuffer (a hidden window's own
        // pixels aren't guaranteed to be readable).
        auto genFB = (PFNGenFB)wglGetProcAddress("glGenFramebuffers");
        auto bindFB = (PFNBindFB)wglGetProcAddress("glBindFramebuffer");
        auto fbTex = (PFNFBTex)wglGetProcAddress("glFramebufferTexture2D");
        if (!genFB || !bindFB || !fbTex) {
            std::printf("This GPU driver has no framebuffer support\n");
            return 1;
        }
        GLuint target, fbo;
        glGenTextures(1, &target);
        glBindTexture(GL_TEXTURE_2D, target);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        genFB(1, &fbo);
        bindFB(kFramebuffer, fbo);
        fbTex(kFramebuffer, kColorAttachment0, GL_TEXTURE_2D, target, 0);

        io.DisplaySize = {float(width), float(height)};
        io.DeltaTime = 1.f / 60.f;
        // Enough frames for every hover/toggle animation to settle.
        for (int frame = 0; frame < 90; ++frame) {
            io.AddMousePosEvent(hoverX, hoverY);
            ImGui_ImplOpenGL3_NewFrame();
            drawFrame(bgTex, width, height);
        }
        bool ok = savePng(widen(shot), width, height, readPixels(width, height));
        std::printf(ok ? "Saved %s\n" : "Couldn't save %s\n", shot.c_str());
        return ok ? 0 : 1;
    }

    ImGui_ImplWin32_InitForOpenGL(hwnd);
    if (auto swap = (PFNSwapInterval)wglGetProcAddress("wglSwapIntervalEXT")) swap(1);
    ShowWindow(hwnd, SW_SHOWDEFAULT);

    bool running = true;
    bool saveShot = false;
    while (running) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) running = false;
            if (msg.message == WM_KEYDOWN && msg.wParam == VK_INSERT) g_open = !g_open;
            if (msg.message == WM_KEYDOWN && msg.wParam == VK_F12) saveShot = true;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (!running) break;
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplWin32_NewFrame();
        drawFrame(bgTex, width, height);
        if (saveShot) {
            // Read before swapping; the back buffer is undefined after.
            saveShot = false;
            bool ok = savePng(L"preview.png", width, height, readPixels(width, height));
            std::printf(ok ? "Saved preview.png\n" : "Couldn't save preview.png\n");
        }
        SwapBuffers(dc);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    wglMakeCurrent(nullptr, nullptr);
    wglDeleteContext(glrc);
    ReleaseDC(hwnd, dc);
    DestroyWindow(hwnd);
    return 0;
}
