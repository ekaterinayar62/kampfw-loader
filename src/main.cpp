#include "backends/imgui_impl_dx11.h"
#include "backends/imgui_impl_win32.h"
#include "imgui.h"
#include <algorithm>
#include <array>
#include <d3d11.h>
#include <dwmapi.h>
#include <fstream>
#include <map>
#include <string>
#include <vector>
#include <wincodec.h>
#include <windows.h>
#include <windowsx.h>
#include <wrl/client.h>
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "dwmapi.lib")
using Microsoft::WRL::ComPtr;
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);
static ID3D11Device *device = nullptr;
static ID3D11DeviceContext *context = nullptr;
static IDXGISwapChain *swapchain = nullptr;
static ID3D11RenderTargetView *target = nullptr;
static void makeTarget() {
    ID3D11Texture2D *b = nullptr;
    swapchain->GetBuffer(0, IID_PPV_ARGS(&b));
    if (b) {
        device->CreateRenderTargetView(b, nullptr, &target);
        b->Release();
    }
}
static void clearTarget() {
    if (target) {
        target->Release();
        target = nullptr;
    }
}
static void roundWindow(HWND hwnd) {
    RECT r{};
    GetClientRect(hwnd, &r);
    int radius = static_cast<int>((r.right / 1000.f) * 30);
    SetWindowRgn(hwnd, CreateRoundRectRgn(0, 0, r.right + 1, r.bottom + 1, radius, radius), TRUE);
    DWORD border = 0xfffffffe;
    DwmSetWindowAttribute(hwnd, 34, &border, sizeof(border));
}
static LRESULT WINAPI WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (ImGui_ImplWin32_WndProcHandler(h, m, w, l))
        return true;
    if (m == WM_SIZE && device && w != SIZE_MINIMIZED) {
        clearTarget();
        swapchain->ResizeBuffers(0, LOWORD(l), HIWORD(l), DXGI_FORMAT_UNKNOWN, 0);
        makeTarget();
        roundWindow(h);
        return 0;
    }
    if (m == WM_NCHITTEST) {
        LRESULT r = DefWindowProcW(h, m, w, l);
        if (r == HTCLIENT) {
            POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
            ScreenToClient(h, &p);
            RECT client{};
            GetClientRect(h, &client);
            float scale = client.right / 1000.f;
            float x = p.x / scale, y = p.y / scale;
            if (y < 62 && !(x >= 412 && x <= 604) && x < 828)
                return HTCAPTION;
        }
        return r;
    }
    if (m == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
static ID3D11ShaderResourceView *loadImage(const wchar_t *path) {
    ComPtr<IWICImagingFactory> f;
    ComPtr<IWICBitmapDecoder> dec;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICFormatConverter> cv;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&f))) ||
        FAILED(f->CreateDecoderFromFilename(path, nullptr, GENERIC_READ,
                                            WICDecodeMetadataCacheOnLoad, &dec)) ||
        FAILED(dec->GetFrame(0, &frame)) || FAILED(f->CreateFormatConverter(&cv)) ||
        FAILED(cv->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone,
                              nullptr, 0, WICBitmapPaletteTypeCustom)))
        return nullptr;
    UINT w = 0, h = 0;
    cv->GetSize(&w, &h);
    if (!w || !h || w > 8192 || h > 8192)
        return nullptr;
    std::vector<unsigned char> pixels(static_cast<size_t>(w) * h * 4);
    if (FAILED(cv->CopyPixels(nullptr, w * 4, static_cast<UINT>(pixels.size()), pixels.data())))
        return nullptr;
    D3D11_TEXTURE2D_DESC d{};
    d.Width = w;
    d.Height = h;
    d.MipLevels = 1;
    d.ArraySize = 1;
    d.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    d.SampleDesc.Count = 1;
    d.Usage = D3D11_USAGE_DEFAULT;
    d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA sd{};
    sd.pSysMem = pixels.data();
    sd.SysMemPitch = w * 4;
    ComPtr<ID3D11Texture2D> tex;
    if (FAILED(device->CreateTexture2D(&d, &sd, &tex)))
        return nullptr;
    ID3D11ShaderResourceView *out = nullptr;
    device->CreateShaderResourceView(tex.Get(), nullptr, &out);
    return out;
}

#include "loader_ui.h"

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, LPWSTR, int) {
    ImGui_ImplWin32_EnableDpiAwareness();
    wchar_t path[MAX_PATH]{};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring directory(path);
    directory.resize(directory.find_last_of(L"\\"));
    SetCurrentDirectoryW(directory.c_str());
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    float savedShade = .055f, savedScale = 1;
    int savedAccent = 0;
    std::ifstream config("settings.ini");
    if (config) {
        config >> savedShade >> savedAccent >> savedScale;
        savedShade = std::clamp(savedShade, 0.f, 1.f);
        savedAccent = std::clamp(savedAccent, 0, 5);
        savedScale = std::clamp(savedScale, 1.f, 1.5f);
    }
    WNDCLASSEXW wc{sizeof(wc), CS_CLASSDC, WndProc,       0,      0, inst, nullptr, nullptr,
                   nullptr,    nullptr,    L"KampfwDemo", nullptr};
    RegisterClassExW(&wc);
    HWND hwnd =
        CreateWindowExW(0, wc.lpszClassName, L"KAMPFW", WS_POPUP | WS_MINIMIZEBOX, 200, 140,
                        static_cast<int>(1000 * savedScale), static_cast<int>(600 * savedScale),
                        nullptr, nullptr, inst, nullptr);
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    D3D_FEATURE_LEVEL level;
    HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
                                               nullptr, 0, D3D11_SDK_VERSION, &sd, &swapchain,
                                               &device, &level, &context);
    if (FAILED(hr))
        return 1;
    makeTarget();
    roundWindow(hwnd);
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    auto &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    std::map<int, ImFont *> bodyBank, headingBank;
    ImFontConfig fontConfig{};
    fontConfig.OversampleH = 2;
    fontConfig.OversampleV = 2;
    fontConfig.PixelSnapH = true;
    static const ImWchar latin[] = {0x20, 0xff, 0};
    const int sizes[] = {12, 13, 14, 16, 17, 18, 19, 21, 23, 25, 28, 37, 39};
    for (int size : sizes) {
        bodyBank[size] = io.Fonts->AddFontFromFileTTF(
            "assets/Inter-Regular.ttf", std::round(size * savedScale), &fontConfig, latin);
        headingBank[size] = io.Fonts->AddFontFromFileTTF(
            "assets/Unbounded-Bold.ttf", std::round(size * savedScale), &fontConfig, latin);
    }
    ImFont *regular = bodyBank.at(14);
    ImFont *display = headingBank.at(18);
    if (!regular || !display)
        return 2;
    io.FontDefault = regular;
    static const ImWchar iconRanges[] = {0xe000, 0xf8ff, 0};
    ImFont *iconFont = io.Fonts->AddFontFromFileTTF(
        "assets/lucide.ttf", std::round(16 * savedScale), &fontConfig, iconRanges);
    ImFont *avatarFont = io.Fonts->AddFontFromFileTTF(
        "assets/lucide.ttf", std::round(26 * savedScale), &fontConfig, iconRanges);
    if (!iconFont || !avatarFont)
        return 2;
    ImGui::StyleColorsDark();
    auto &style = ImGui::GetStyle();
    style.WindowBorderSize = 0;
    style.FrameBorderSize = 0;
    style.WindowRounding = 0;
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(device, context);
    LoaderUI ui{};
    ui.body = regular;
    ui.heading = display;
    ui.icons = iconFont;
    ui.avatarIcons = avatarFont;
    ui.bodyFonts = bodyBank;
    ui.headingFonts = headingBank;
    ui.shade = savedShade;
    ui.accentIndex = savedAccent;
    ui.interfaceScale = savedScale;
    BOOL motion = TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &motion, 0);
    ui.animations = motion != FALSE;
    const wchar_t *files[] = {L"assets/marvel.jpg", L"assets/tarkov.jpg", L"assets/siege.jpg",
                              L"assets/gta.jpg", L"assets/rust.jpg"};
    for (int i = 0; i < 5; i++) {
        ui.pictures[i] = loadImage(files[i]);
        std::wstring hero(files[i]);
        hero.insert(hero.find(L".jpg"), L"-hero");
        ui.landscapes[i] = loadImage(hero.c_str());
    }
    ShowWindow(hwnd, SW_SHOW);
    MSG msg{};
    while (msg.message != WM_QUIT) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (msg.message == WM_QUIT)
            break;
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        ui.render();
        ImGui::Render();
        const float clear[] = {0, 0, 0, 1};
        context->OMSetRenderTargets(1, &target, nullptr);
        context->ClearRenderTargetView(target, clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        swapchain->Present(1, 0);
    }
    {
        std::ofstream settings("settings.ini");
        settings << ui.shade << " " << ui.accentIndex << " " << ui.interfaceScale;
    }
    for (auto *picture : ui.landscapes)
        if (picture)
            picture->Release();
    for (auto *picture : ui.pictures)
        if (picture)
            picture->Release();
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    clearTarget();
    swapchain->Release();
    context->Release();
    device->Release();
    DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, inst);
    CoUninitialize();
    return 0;
}
