
#include "Backend.hpp"
#include "../Menu/Menu.hpp"
#include "../Menu/Snowflake.hpp"
#include "../Utils/Utils.hpp"
#include "../Utils/Hooks.hpp"

#include <time.h> // For the startTimestamp

// This automatically links the discord-rpc library during compilation.
#pragma comment(lib, "discord-rpc.lib")

// This entire function will run in a separate, dedicated thread for Discord RPC.
DWORD WINAPI DiscordThread(LPVOID)
{
    // 1. Initialize Discord RPC
    DiscordEventHandlers handlers;
    memset(&handlers, 0, sizeof(handlers));
    // IMPORTANT: Replace "YOUR_APPLICATION_ID_HERE" with your actual Application ID from the Discord Developer Portal.
    Discord_Initialize("1430972574640377937", &handlers, 1, NULL);
        // 2. Set up the Rich Presence structure
        DiscordRichPresence discordPresence;
    memset(&discordPresence, 0, sizeof(discordPresence));

    discordPresence.details = "Playing PG3D, Using Nova Client";

    // This starts the "elapsed" timer.
    discordPresence.startTimestamp = time(0);

    // IMPORTANT: Replace "nova_logo" with the exact, case-sensitive name of your uploaded image asset in the portal.
    discordPresence.largeImageKey = "nova";
    discordPresence.largeImageText = "Nova Client by Leminare";

    // --- Buttons ---
    discordPresence.button1_label = "Check us Out";
    discordPresence.button1_url = "https://leminare.dev";
    discordPresence.button2_label = "Join our Server";
    discordPresence.button2_url = "https://discord.gg/pgcentral";

    discordPresence.instance = 1;

    // 3. Apply the Rich Presence
    Discord_UpdatePresence(&discordPresence);

    // 4. Loop to keep the connection alive
    //    This loop will run until the game process is terminated.
    while (true)
    {
        Discord_RunCallbacks();
        Sleep(500); // Sleep for half a second to prevent high CPU usage.
    }

    return 0;

}
// --- DISCORD RPC INTEGRATION END ---

const HWND Backend::MAIN_WINDOW = FindWindowA(nullptr, "Pixel Gun 3D");

Backend::presentVariable originalPresent;
Backend::presentVariable hookedPresent;

extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

static bool init = false;
Backend bancommand;

bool Backend::DirectXPresentHook()
{
    SwapChainDescription = {};
    SwapChainDescription.BufferCount = 2;
    SwapChainDescription.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    SwapChainDescription.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    SwapChainDescription.OutputWindow = GetForegroundWindow();
    SwapChainDescription.SampleDesc.Count = 1;
    SwapChainDescription.Windowed = TRUE;
    SwapChainDescription.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

        if (FAILED(D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, FeatureLevels, 2, D3D11_SDK_VERSION, &SwapChainDescription, &SwapChain, &Device, nullptr, nullptr)))
            return false;

    void** DX11Vtable = *reinterpret_cast<void***>(SwapChain);
    hookedPresent = reinterpret_cast<Backend::presentVariable>(DX11Vtable[8]);

    return true;

}

static LRESULT __stdcall WndProc(const HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    ImGuiIO& io = ImGui::GetIO();
    bancommand.CursorFix(bancommand.OpenMenu);
    io.MouseDrawCursor = bancommand.OpenMenu;

        if (bancommand.OpenMenu)
        {
            ImGui_ImplWin32_WndProcHandler(hWnd, uMsg, wParam, lParam);
            return true;
        }

    return CallWindowProc(bancommand.originalWndProc, hWnd, uMsg, wParam, lParam);

}

void Backend::LoadImGui(HWND window, ID3D11Device * device, ID3D11DeviceContext * context)
{
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags = ImGuiConfigFlags_NoMouseCursorChange;
    ImGui_ImplWin32_Init(window);
    ImGui_ImplDX11_Init(device, context);
    ImGui::StyleColorsDark();

        // Load Fonts
        ImFontConfig font_config;
    font_config.PixelSnapH = false;
    font_config.OversampleH = 8;
    font_config.OversampleV = 8;
    font_config.RasterizerMultiply = 1.2f;

    static const ImWchar ranges[] =
    {
        0x0020, 0x00FF, // Basic Latin + Latin Supplement
        0x0400, 0x052F, // Cyrillic + Cyrillic Supplement
        0x2DE0, 0x2DFF, // Cyrillic Extended-A
        0xA640, 0xA69F, // Cyrillic Extended-B
        0xE000, 0xE226, // icons
        0,
    };

    font_config.GlyphRanges = ranges;
    Fonts::Medium = io.Fonts->AddFontFromMemoryTTF(StolzlFont, sizeof(StolzlFont), 15.0f, &font_config, ranges);
    static const ImWchar icons_ranges[] = { ICON_MIN_FA, ICON_MAX_16_FA, 0 };
    ImFontConfig icons_config; icons_config.MergeMode = true; icons_config.PixelSnapH = true; icons_config.OversampleH = 8; icons_config.OversampleV = 8;

    Fonts::FontAwesome = io.Fonts->AddFontFromMemoryCompressedTTF(fa6_solid_compressed_data, fa6_solid_compressed_size, 16.0f, &icons_config, icons_ranges);
    Fonts::Large = io.Fonts->AddFontFromMemoryTTF(StolzlFont, sizeof(StolzlFont), 23.0f, &font_config, ranges);
    Fonts::Bold = io.Fonts->AddFontFromMemoryTTF(StolzlBold, sizeof(StolzlBold), 17.0f, &font_config, ranges);
    Fonts::ArrowFont = io.Fonts->AddFontFromMemoryTTF(ArrowFont, sizeof(ArrowFont), 17.0f, &font_config, ranges);

}

static long PresentHook(IDXGISwapChain * pointerSwapChain, UINT sync, UINT flags)
{
    if (!init && SUCCEEDED(pointerSwapChain->GetDevice(__uuidof(ID3D11Device), reinterpret_cast<void**>(&bancommand.Device))))
    {
        bancommand.Device->GetImmediateContext(&bancommand.PointerContext);
        pointerSwapChain->GetDesc(&bancommand.PresentHookSwapChain);
        bancommand.Window = bancommand.PresentHookSwapChain.OutputWindow;


            ID3D11Texture2D* backBuffer = nullptr;
        if (SUCCEEDED(pointerSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<LPVOID*>(&backBuffer))))
        {
            bancommand.Device->CreateRenderTargetView(backBuffer, nullptr, &bancommand.MainRenderTargetView);
            backBuffer->Release();
        }

        bancommand.LoadImGui(bancommand.Window, bancommand.Device, bancommand.PointerContext);
        bancommand.originalWndProc = reinterpret_cast<WNDPROC>(SetWindowLongPtr(bancommand.Window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(WndProc)));
        init = true;
    }

    if (Utils::keyPressed(Utils::getOpenMenuKey()) && Utils::isGameWindowActive(Backend::MAIN_WINDOW))
        bancommand.OpenMenu = !bancommand.OpenMenu;


    if (init)
        bancommand.DrawImGui(bancommand.PointerContext, bancommand.MainRenderTargetView);
    


    return originalPresent(pointerSwapChain, sync, flags);

}

bool Backend::Load()
{
    // Safely create a new thread that will run the DiscordThread function.
    // This avoids running complex network code inside hooks or DllMain.
    CreateThread(nullptr, 0, DiscordThread, nullptr, 0, nullptr);
        bancommand.DirectXPresentHook();
    InitializeMinHook();
    AttachHook(hookedPresent, PresentHook, &originalPresent);
    
    return true;

}

void Backend::CursorFix(bool clip)
{
    if (!Backend::MAIN_WINDOW) return;
        HWND activeWindow = GetForegroundWindow();
    if (activeWindow != Backend::MAIN_WINDOW || IsIconic(Backend::MAIN_WINDOW)) return;

    RECT windowRect;
    if (!GetWindowRect(Backend::MAIN_WINDOW, &windowRect)) return;

    POINT center = {
        (windowRect.left + windowRect.right) * 0.5,
        (windowRect.top + windowRect.bottom) * 0.5
    };

    if (!clip)
    {
        SetCursorPos(center.x, center.y);
    }
    else
    {
        RECT screenRect;
        HMONITOR monitor = MonitorFromWindow(Backend::MAIN_WINDOW, MONITOR_DEFAULTTONEAREST);
        MONITORINFO monitorInfo = { sizeof(monitorInfo) };

        if (GetMonitorInfo(monitor, &monitorInfo))
        {
            screenRect = monitorInfo.rcMonitor;
        }
        else
        {
            screenRect = { 0, 0, Backend::WIDTH, Backend::HEIGHT };
        }

        ClipCursor(&screenRect);
    }

}
