#include "overlay.h"
#include "../includes.h"
#include <dwmapi.h> 
static ID3D11Device* g_pd3dDevice = nullptr;
static ID3D11DeviceContext* g_pd3dDeviceContext = nullptr;
static IDXGISwapChain* g_pSwapChain = nullptr;
static bool                     g_SwapChainOccluded = false;
static UINT                     g_ResizeWidth = 0, g_ResizeHeight = 0;
static ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;
using json = nlohmann::json;
namespace ImGui
{
    bool ColoredButtonV1(const char* label, const ImVec2& size, ImU32 text_color, ImU32 bg_color_1, ImU32 bg_color_2);
}
bool ImGui::ColoredButtonV1(const char* label, const ImVec2& size_arg, ImU32 text_color, ImU32 bg_color_1, ImU32 bg_color_2)
{
    ImGuiWindow* window = GetCurrentWindow();
    if (window->SkipItems)
        return false;

    ImGuiContext& g = *GImGui;
    const ImGuiStyle& style = g.Style;
    const ImGuiID id = window->GetID(label);
    const ImVec2 label_size = CalcTextSize(label, NULL, true);

    ImVec2 pos = window->DC.CursorPos;
    ImVec2 size = CalcItemSize(size_arg, label_size.x + style.FramePadding.x * 2.0f, label_size.y + style.FramePadding.y * 2.0f);

    const ImRect bb(pos, pos + size);
    ItemSize(size, style.FramePadding.y);
    if (!ItemAdd(bb, id))
        return false;

    ImGuiButtonFlags flags = ImGuiButtonFlags_None;
    // if (g.LastItemData.InFlags & ImGuiItemFlags_ButtonRepeat)
     //    flags |= ImGuiButtonFlags_Repeat;

    bool hovered, held;
    bool pressed = ButtonBehavior(bb, id, &hovered, &held, flags);

    // Render
    const bool is_gradient = bg_color_1 != bg_color_2;
    if (held || hovered)
    {
        // Modify colors (ultimately this can be prebaked in the style)
        float h_increase = (held && hovered) ? 0.02f : 0;
        float v_increase = (held && hovered) ? 0.20f : 0;

        ImVec4 bg1f = ColorConvertU32ToFloat4(bg_color_1);
        ColorConvertRGBtoHSV(bg1f.x, bg1f.y, bg1f.z, bg1f.x, bg1f.y, bg1f.z);
        bg1f.x = ImMin(bg1f.x + h_increase, 1.0f);
        bg1f.z = ImMin(bg1f.z + v_increase, 1.0f);
        ColorConvertHSVtoRGB(bg1f.x, bg1f.y, bg1f.z, bg1f.x, bg1f.y, bg1f.z);
        bg_color_1 = GetColorU32(bg1f);
        if (is_gradient)
        {
            ImVec4 bg2f = ColorConvertU32ToFloat4(bg_color_2);
            ColorConvertRGBtoHSV(bg2f.x, bg2f.y, bg2f.z, bg2f.x, bg2f.y, bg2f.z);
            bg2f.z = ImMin(bg2f.z + h_increase, 1.0f);
            bg2f.z = ImMin(bg2f.z + v_increase, 1.0f);
            ColorConvertHSVtoRGB(bg2f.x, bg2f.y, bg2f.z, bg2f.x, bg2f.y, bg2f.z);
            bg_color_2 = GetColorU32(bg2f);
        }
        else
        {
            bg_color_2 = bg_color_1;
        }
    }
    RenderNavHighlight(bb, id);

#if 0
    // V1 : faster but prevents rounding
    window->DrawList->AddRectFilledMultiColor(bb.Min, bb.Max, bg_color_1, bg_color_1, bg_color_2, bg_color_2);
    if (g.Style.FrameBorderSize > 0.0f)
        window->DrawList->AddRect(bb.Min, bb.Max, GetColorU32(ImGuiCol_Border), 0.0f, 0, g.Style.FrameBorderSize);
#endif

    // V2
    int vert_start_idx = window->DrawList->VtxBuffer.Size;
    window->DrawList->AddRectFilled(bb.Min, bb.Max, bg_color_1, g.Style.FrameRounding);
    int vert_end_idx = window->DrawList->VtxBuffer.Size;
    if (is_gradient)
        ShadeVertsLinearColorGradientKeepAlpha(window->DrawList, vert_start_idx, vert_end_idx, bb.Min, bb.GetBL(), bg_color_1, bg_color_2);
    if (g.Style.FrameBorderSize > 0.0f)
        window->DrawList->AddRect(bb.Min, bb.Max, GetColorU32(ImGuiCol_Border), g.Style.FrameRounding, 0, g.Style.FrameBorderSize);

    if (g.LogEnabled)
        LogSetNextTextDecoration("[", "]");
    PushStyleColor(ImGuiCol_Text, text_color);
    RenderTextClipped(bb.Min + style.FramePadding, bb.Max - style.FramePadding, label, NULL, &label_size, style.ButtonTextAlign, &bb);
    PopStyleColor();

    IMGUI_TEST_ENGINE_ITEM_INFO(id, label, g.LastItemData.StatusFlags);
    return pressed;
}

ImColor VecToColor(ImVec4 Color)
{
    return ImColor(
        (int)(Color.x * 255.0f),
        (int)(Color.y * 255.0f),
        (int)(Color.z * 255.0f),
        (int)(Color.w * 255.0f)
    );
}
ImVec4 ColorFromFloat(const float color[3], float alpha = 1.0f)
{
    return ImVec4(color[0], color[1], color[2], alpha);
}
// Forward declarations of helper functions
bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
#include <imgui/imgui_freetype.h>
#include <map>
static const char* KeyNames[] = {
    "OFF",
    "LBUTTON",
    "RBUTTON",
    "CANCEL",
    "MBUTTON",
    "XBUTTON1",
    "XBUTTON2",
    "Unknown",
    "BACK",
    "TAB",
    "Unknown",
    "Unknown",
    "CLEAR",
    "RETURN",
    "Unknown",
    "Unknown",
    "SHIFT",
    "CONTROL",
    "MENU",
    "PAUSE",
    "CAPITAL",
    "KANA",
    "Unknown",
    "JUNJA",
    "FINAL",
    "KANJI",
    "Unknown",
    "ESCAPE",
    "CONVERT",
    "NONCONVERT",
    "ACCEPT",
    "MODECHANGE",
    "SPACE",
    "PRIOR",
    "NEXT",
    "END",
    "HOME",
    "LEFT",
    "UP",
    "RIGHT",
    "DOWN",
    "SELECT",
    "PRINT",
    "EXECUTE",
    "SNAPSHOT",
    "INSERT",
    "DELETE",
    "HELP",
    "0",
    "1",
    "2",
    "3",
    "4",
    "5",
    "6",
    "7",
    "8",
    "9",
    "Unknown",
    "Unknown",
    "Unknown",
    "Unknown",
    "Unknown",
    "Unknown",
    "Unknown",
    "A",
    "B",
    "C",
    "D",
    "E",
    "F",
    "G",
    "H",
    "I",
    "J",
    "K",
    "L",
    "M",
    "N",
    "O",
    "P",
    "Q",
    "R",
    "S",
    "T",
    "U",
    "V",
    "W",
    "X",
    "Y",
    "Z",
    "LWIN",
    "RWIN",
    "APPS",
    "Unknown",
    "SLEEP",
    "NUMPAD0",
    "NUMPAD1",
    "NUMPAD2",
    "NUMPAD3",
    "NUMPAD4",
    "NUMPAD5",
    "NUMPAD6",
    "NUMPAD7",
    "NUMPAD8",
    "NUMPAD9",
    "MULTIPLY",
    "ADD",
    "SEPARATOR",
    "SUBTRACT",
    "DECIMAL",
    "DIVIDE",
    "F1",
    "F2",
    "F3",
    "F4",
    "F5",
    "F6",
    "F7",
    "F8",
    "F9",
    "F10",
    "F11",
    "F12",
    "F13",
    "F14",
    "F15",
    "F16",
    "F17",
    "F18",
    "F19",
    "F20",
    "F21",
    "F22",
    "F23",
    "F24",
    "Unknown",
    "Unknown",
    "Unknown",
    "Unknown",
    "Unknown",
    "Unknown",
    "Unknown",
    "Unknown",
    "NUMLOCK",
    "SCROLL",
    "OEM_NEC_EQUAL",
    "OEM_FJ_MASSHOU",
    "OEM_FJ_TOUROKU",
    "OEM_FJ_LOYA",
    "OEM_FJ_ROYA",
    "Unknown",
    "Unknown",
    "Unknown",
    "Unknown",
    "Unknown",
    "Unknown",
    "Unknown",
    "Unknown",
    "Unknown",
    "LSHIFT",
    "RSHIFT",
    "LCONTROL",
    "RCONTROL",
    "LMENU",
    "RMENU"
};
static const int KeyCodes[] = {
    0x0,  //Undefined
    0x01,
    0x02,
    0x03,
    0x04,
    0x05,
    0x06,
    0x07, //Undefined
    0x08,
    0x09,
    0x0A, //Reserved
    0x0B, //Reserved
    0x0C,
    0x0D,
    0x0E, //Undefined
    0x0F, //Undefined
    0x10,
    0x11,
    0x12,
    0x13,
    0x14,
    0x15,
    0x16, //IME On
    0x17,
    0x18,
    0x19,
    0x1A, //IME Off
    0x1B,
    0x1C,
    0x1D,
    0x1E,
    0x1F,
    0x20,
    0x21,
    0x22,
    0x23,
    0x24,
    0x25,
    0x26,
    0x27,
    0x28,
    0x29,
    0x2A,
    0x2B,
    0x2C,
    0x2D,
    0x2E,
    0x2F,
    0x30,
    0x31,
    0x32,
    0x33,
    0x34,
    0x35,
    0x36,
    0x37,
    0x38,
    0x39,
    0x3A, //Undefined
    0x3B, //Undefined
    0x3C, //Undefined
    0x3D, //Undefined
    0x3E, //Undefined
    0x3F, //Undefined
    0x40, //Undefined
    0x41,
    0x42,
    0x43,
    0x44,
    0x45,
    0x46,
    0x47,
    0x48,
    0x49,
    0x4A,
    0x4B,
    0x4C,
    0x4B,
    0x4E,
    0x4F,
    0x50,
    0x51,
    0x52,
    0x53,
    0x54,
    0x55,
    0x56,
    0x57,
    0x58,
    0x59,
    0x5A,
    0x5B,
    0x5C,
    0x5D,
    0x5E, //Rservered
    0x5F,
    0x60, //Numpad1
    0x61, //Numpad2
    0x62, //Numpad3
    0x63, //Numpad4
    0x64, //Numpad5
    0x65, //Numpad6
    0x66, //Numpad7
    0x67, //Numpad8
    0x68, //Numpad8
    0x69, //Numpad9
    0x6A,
    0x6B,
    0x6C,
    0x6D,
    0x6E,
    0x6F,
    0x70, //F1
    0x71, //F2
    0x72, //F3
    0x73, //F4
    0x74, //F5
    0x75, //F6
    0x76, //F7
    0x77, //F8
    0x78, //F9
    0x79, //F10
    0x7A, //F11
    0x7B, //F12
    0x7C, //F13
    0x7D, //F14
    0x7E, //F15
    0x7F, //F16
    0x80, //F17
    0x81, //F18
    0x82, //F19
    0x83, //F20
    0x84, //F21
    0x85, //F22
    0x86, //F23
    0x87, //F24
    0x88, //Unkown
    0x89, //Unkown
    0x8A, //Unkown
    0x8B, //Unkown
    0x8C, //Unkown
    0x8D, //Unkown
    0x8E, //Unkown
    0x8F, //Unkown
    0x90,
    0x91,
    0x92, //OEM Specific
    0x93, //OEM Specific
    0x94, //OEM Specific
    0x95, //OEM Specific
    0x96, //OEM Specific
    0x97, //Unkown
    0x98, //Unkown
    0x99, //Unkown
    0x9A, //Unkown
    0x9B, //Unkown
    0x9C, //Unkown
    0x9D, //Unkown
    0x9E, //Unkown 
    0x9F, //Unkown
    0xA0,
    0xA1,
    0xA2,
    0xA3,
    0xA4,
    0xA5
};


static const char* combo_items_4[3] = { ("Head"), ("HumanoidRootPart"), ("Closest") };
static const char* combo_items_3[3] = { ("Mouse"), ("Camera"), ("Silent") };
void Hotkey(int* k, const ImVec2& size_arg = ImVec2(0, 0), int id = 0)
{
    // Use a unique static variable for each hotkey instance
    static std::map<int, bool> waitingForKeyMap;

    // Initialize if not present
    if (waitingForKeyMap.find(id) == waitingForKeyMap.end()) {
        waitingForKeyMap[id] = false;
    }

    bool& waitingforkey = waitingForKeyMap[id];

    if (!waitingforkey) {
        std::string txt = std::string(KeyNames[*k]) + "##" + std::to_string(id);
        ImVec4 windowBgColor = ImGui::GetStyleColorVec4(ImGuiCol_WindowBg);

        // Darken the base color a bit for the button's border and background
        ImVec4 darker;
        darker.x = (windowBgColor.x - 0.04f < 0.0f) ? 0.0f : windowBgColor.x - 0.04f;
        darker.y = (windowBgColor.y - 0.04f < 0.0f) ? 0.0f : windowBgColor.y - 0.04f;
        darker.z = (windowBgColor.z - 0.04f < 0.0f) ? 0.0f : windowBgColor.z - 0.04f;
        darker.w = windowBgColor.w;

        // Using the original and darkened colors for button
        ImVec4 borderColor = darker;  // Using darker color for the border
        ImVec4 backgroundColor = windowBgColor;  // Using the base color for the button's background
        if (ImGui::ColoredButtonV1(txt.c_str(), size_arg, ImColor(255, 255, 255), ImColor(backgroundColor), ImColor(borderColor)))
            waitingforkey = true;
    }
    else {
        std::string txt = "...##" + std::to_string(id);
        // Get base color from ImGui style (WindowBg)
        ImVec4 windowBgColor = ImGui::GetStyleColorVec4(ImGuiCol_WindowBg);

        // Darken the base color a bit for the button's border and background
        ImVec4 darker;
        darker.x = (windowBgColor.x - 0.04f < 0.0f) ? 0.0f : windowBgColor.x - 0.04f;
        darker.y = (windowBgColor.y - 0.04f < 0.0f) ? 0.0f : windowBgColor.y - 0.04f;
        darker.z = (windowBgColor.z - 0.04f < 0.0f) ? 0.0f : windowBgColor.z - 0.04f;
        darker.w = windowBgColor.w;

        // Using the original and darkened colors for button
        ImVec4 borderColor = darker;  // Using darker color for the border
        ImVec4 backgroundColor = windowBgColor;  // Using the base color for the button's background

        // Call to ColoredButtonV1 with adjusted colors
        ImGui::ColoredButtonV1(txt.c_str(), size_arg, ImColor(255, 255, 255), ImColor(backgroundColor), ImColor(borderColor));


        // Check for key presses
        for (auto& Key : KeyCodes)
        {
            if (GetAsyncKeyState(Key) & 0x8000) {
                *k = Key;
                waitingforkey = false;
                break;
            }
        }
    }
}
bool full_screen(HWND windowHandle)
{
    MONITORINFO monitorInfo = { sizeof(MONITORINFO) };
    if (GetMonitorInfo(MonitorFromWindow(windowHandle, MONITOR_DEFAULTTOPRIMARY), &monitorInfo))
    {
        RECT windowRect;
        if (GetWindowRect(windowHandle, &windowRect))
        {
            return windowRect.left == monitorInfo.rcMonitor.left
                && windowRect.right == monitorInfo.rcMonitor.right
                && windowRect.top == monitorInfo.rcMonitor.top
                && windowRect.bottom == monitorInfo.rcMonitor.bottom;
        }
    }
}


void move_window(HWND hw)
{
    HWND target = FindWindowA(nullptr, "Roblox");
    HWND foregroundWindow = GetForegroundWindow();

    if (target != foregroundWindow && hw != foregroundWindow)
    {
        MoveWindow(hw, 0, 0, 0, 0, true);
        return;
    }

    RECT rect;
    if (!GetWindowRect(target, &rect))
    {
        std::cerr << "failed ot get window rect" << std::endl;
        return;
    }

    int rsize_x = rect.right - rect.left - 17;
    int rsize_y = rect.bottom - rect.top;

    if (full_screen(target))
    {
        rsize_x += 16;
    }
    else
    {
        rsize_y -= 39;
        rect.left += 4 + 5;
        rect.top += 31;
    }

    if (!MoveWindow(hw, rect.left, rect.top, rsize_x, rsize_y, TRUE))
    {
        std::cerr << "failed to move window" << std::endl;
    }

}
std::vector < std::string > notifications;
void overlay::addnotification(const char* log)
{
    notifications.push_back(log);
}
// Main code
void overlay::thread()
{
   
   
    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, L"VROOOO", nullptr };
    ::RegisterClassExW(&wc);
    const HWND hwnd = CreateWindowEx(WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE, wc.lpszClassName, TEXT("sdwdadsgf"),
        WS_POPUP, 0, 0, GetSystemMetrics(0), GetSystemMetrics(1), nullptr, nullptr, wc.hInstance, nullptr);
    
    SetLayeredWindowAttributes(hwnd, 0, 255, LWA_ALPHA);
    const MARGINS margin = { -1 };
    DwmExtendFrameIntoClientArea(hwnd, &margin);
    // Initialize Direct3D
    if (!CreateDeviceD3D(hwnd))
    {
        CleanupDeviceD3D();
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
        exit(0);
    }

    // Show the window
    ::ShowWindow(hwnd, SW_SHOWDEFAULT);
    ::UpdateWindow(hwnd);

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    

   
    ImGui::StyleColorsDark();
   

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

   
    bool draw = true;
    // Our state
    bool show_demo_window = true;
    bool show_another_window = false;
    ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 0.00f);
    ImGuiStyle* style = &ImGui::GetStyle();
    style->Colors[ImGuiCol_CheckMark] = ImColor(152, 123, 172).Value;
    static const char* aimbot_items[3] = { _("Mouse"), _("Camera"), _("Silent aim") };

    ImFontConfig fontConfig;
    globals::overlaydevice = g_pd3dDevice;
    fontConfig.FontBuilderFlags = ImGuiFreeTypeBuilderFlags_Monochrome | ImGuiFreeTypeBuilderFlags_MonoHinting;
    fontConfig.PixelSnapH = true;
    fontConfig.RasterizerMultiply = 1.0f;
    // Add default font with your configuration
    io.Fonts->AddFontDefault(&fontConfig);
    ImFontConfig font_configc;
    font_configc.FontBuilderFlags = ImGuiFreeTypeBuilderFlags_Monochrome | ImGuiFreeTypeBuilderFlags_MonoHinting;
    ImFont* espfonttahoma = io.Fonts->AddFontFromFileTTF(_("c:\\Windows\\Fonts\\tahoma.ttf"), 12.0f, &font_configc);
    ImFont* espfontverdena = io.Fonts->AddFontFromFileTTF(_("c:\\Windows\\Fonts\\verdana.ttf"), 12.0f, &font_configc);
    io.Fonts->Build();
    bool done = false;
    addnotification("adornee.lol Initialized.");
    while (!done)
    {
        
        MSG msg;
        while (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE))
        {
            ::TranslateMessage(&msg);
            ::DispatchMessage(&msg);
            if (msg.message == WM_QUIT)
                done = true;
        }
        if (done)
            break;

      
        
        g_SwapChainOccluded = false;

       
        if (g_ResizeWidth != 0 && g_ResizeHeight != 0)
        {
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, g_ResizeWidth, g_ResizeHeight, DXGI_FORMAT_UNKNOWN, 0);
            g_ResizeWidth = g_ResizeHeight = 0;
            CreateRenderTarget();
        }
        if (GetAsyncKeyState(globals::menukey) & 1)
            draw = !draw;
      
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        auto getbg = GetForegroundWindow();
        if (getbg == FindWindowA(0, _("Roblox")) || getbg == hwnd)
        {
            move_window(hwnd);
            if (globals::esp::font == 0)
                ImGui::PushFont(espfontverdena);
            if (globals::esp::font == 1)
                ImGui::PushFont(espfonttahoma);
            hacks::esp::render();
            if (globals::esp::font != 2)
                ImGui::PopFont();
            hacks::lua::callback_paint();
            if (globals::hitlogse)
            {
                static std::vector<float> times;
                static std::vector<float> y_offsets;
                static std::vector<float> alphas;
                static std::vector<std::string> active_notifications;

                // Get screen dimensions for positioning
                ImVec2 screen_size = ImGui::GetIO().DisplaySize;
                float base_x = screen_size.x * 0.5f; // Center horizontally
                float base_y = screen_size.y - 200.0f; // Bottom with some padding

                // Sync our metadata arrays with notifications
                ImDrawList* draw = ImGui::GetBackgroundDrawList();
                float spacing = 25.0f;
                float now = ImGui::GetTime();

                // Add new notifications - start them at the top of the screen to slide down
                if (active_notifications.size() < notifications.size()) {
                    size_t old_size = active_notifications.size();

                    // Add new items to our tracking arrays
                    active_notifications.insert(active_notifications.end(),
                        notifications.begin() + old_size,
                        notifications.end());
                    times.resize(active_notifications.size(), now);

                    // Make new notifications start at the top of the screen
                    for (size_t i = old_size; i < active_notifications.size(); i++) {
                        y_offsets.push_back(0.0f); // Start at top of screen
                        alphas.push_back(1.0f);
                    }
                }

                // Vector to track which notifications should be removed
                std::vector<int> to_remove;

                // Calculate target positions for all notifications - stacking upward from bottom
                float target_y = base_y;
                std::vector<float> target_positions(active_notifications.size());

                for (int i = active_notifications.size() - 1; i >= 0; i--) {
                    target_positions[i] = target_y;
                    target_y -= spacing; // Move up for next notification
                }

                // Process and draw notifications
                for (int i = 0; i < active_notifications.size(); ++i) {
                    float lifetime = now - times[i];

                    // Fade out after 1.5s
                    if (lifetime > 5.0f)
                        alphas[i] = alphas[i] + (0.0f - alphas[i]) * 0.1f;

                    // Smooth Y position - slide down to target position
                    y_offsets[i] = y_offsets[i] + (target_positions[i] - y_offsets[i]) * 0.15f;

                    // Mark for removal if too old or fully transparent
                    if (lifetime > 5.0f || alphas[i] <= 0.01f) {
                        to_remove.push_back(i);
                        continue; // Skip drawing if it's going to be removed
                    }

                    // Calculate center position based on text width
                    ImVec2 text_size = ImGui::CalcTextSize(active_notifications[i].c_str());
                    ImVec2 pos(base_x - text_size.x * 0.5f, y_offsets[i]);

                    // Draw the notification with outline for better visibility
                    ImVec4 color = ImVec4(1, 1, 1, alphas[i]);

                    // Draw text outline
                    draw->AddText(ImVec2(pos.x - 1, pos.y), ImColor(0, 0, 0), active_notifications[i].c_str());
                    draw->AddText(ImVec2(pos.x + 1, pos.y), ImColor(0, 0, 0), active_notifications[i].c_str());
                    draw->AddText(ImVec2(pos.x, pos.y - 1), ImColor(0, 0, 0), active_notifications[i].c_str());
                    draw->AddText(ImVec2(pos.x, pos.y + 1), ImColor(0, 0, 0), active_notifications[i].c_str());

                    // Diagonal positions for a more complete outline
                    draw->AddText(ImVec2(pos.x - 1, pos.y - 1), ImColor(0, 0, 0), active_notifications[i].c_str());
                    draw->AddText(ImVec2(pos.x + 1, pos.y - 1), ImColor(0, 0, 0), active_notifications[i].c_str());
                    draw->AddText(ImVec2(pos.x - 1, pos.y + 1), ImColor(0, 0, 0), active_notifications[i].c_str());
                    draw->AddText(ImVec2(pos.x + 1, pos.y + 1), ImColor(0, 0, 0), active_notifications[i].c_str());

                    // Main text
                    draw->AddText(pos, ImGui::ColorConvertFloat4ToU32(color), active_notifications[i].c_str());
                }

                // Remove old notifications (in reverse order to maintain valid indices)
                if (!to_remove.empty()) {
                    std::sort(to_remove.begin(), to_remove.end(), std::greater<int>());
                    for (int idx : to_remove) {
                        active_notifications.erase(active_notifications.begin() + idx);
                        times.erase(times.begin() + idx);
                        y_offsets.erase(y_offsets.begin() + idx);
                        alphas.erase(alphas.begin() + idx);
                    }

                    // Synchronize the original notifications vector with our tracking
                    notifications.clear();
                    notifications.insert(notifications.begin(), active_notifications.begin(), active_notifications.end());
                }
            }
            ImGui::GetBackgroundDrawList()->AddText({ 100,100 }, ImColor(255, 255, 255), std::to_string(io.Framerate).c_str());
        if (draw)
        {
            static float WindowBG[3] = { 25.0f / 255.0f, 25.0f / 255.0f, 25.0f / 255.0f };
            static float Border[3] = { 30.0f / 255.0f, 30.0f / 255.0f,30.0f / 255.0f };
            static float Child[3] = { 15.0f / 255.0f, 15.0f / 255.0f,15.0f / 255.0f };
            style->Colors[ImGuiCol_WindowBg] = ColorFromFloat(WindowBG);
            style->Colors[ImGuiCol_Border] = ColorFromFloat(Border);

            style->Colors[ImGuiCol_ResizeGrip] = ImColor(171, 143, 205, 0).Value;
            style->Colors[ImGuiCol_ResizeGripActive] = ImColor(171, 143, 205, 0).Value;
            style->Colors[ImGuiCol_ResizeGripHovered] = ImColor(171, 143, 205, 0).Value;

            style->Colors[ImGuiCol_ChildBg] = ColorFromFloat(Child);

            static ImVec4 original_color = style->Colors[ImGuiCol_CheckMark];
            static ImVec4 checkmark_color = original_color;

            style->FramePadding = { 1,1 };
            style->ScrollbarSize = 0.0f;
            ImVec4 frameBg = ColorFromFloat(WindowBG);
            style->Colors[ImGuiCol_FrameBg] = frameBg;
            style->Colors[ImGuiCol_FrameBgActive] = frameBg;
            style->Colors[ImGuiCol_FrameBgHovered] = frameBg;

            style->Colors[ImGuiCol_Button] = frameBg;
            style->Colors[ImGuiCol_ButtonHovered] = frameBg;
            style->Colors[ImGuiCol_ButtonActive] = frameBg;
            style->Colors[ImGuiCol_Header] = frameBg;
            style->Colors[ImGuiCol_HeaderActive] = frameBg;
            style->Colors[ImGuiCol_HeaderHovered] = frameBg;
            style->FrameBorderSize = 1.0f;
            style->Colors[ImGuiCol_Border] = checkmark_color;
            ImGui::SetNextWindowSizeConstraints({ 450,500 }, { FLT_MAX, FLT_MAX });
            ImGui::Begin("##JuggedABandReactor", nullptr, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoTitleBar);
            style->Colors[ImGuiCol_Border] = ColorFromFloat(Border);
            {
                ImDrawList* drawList = ImGui::GetWindowDrawList();
                ImVec2 windowPos = ImGui::GetWindowPos();
                ImVec2 windowSize = ImGui::GetWindowSize();
                ImVec4 color = ImGui::GetStyleColorVec4(ImGuiCol_WindowBg);
                ImVec4 darker;
                darker.x = (color.x - 0.04f < 0.0f) ? 0.0f : color.x - 0.04f;
                darker.y = (color.y - 0.04f < 0.0f) ? 0.0f : color.y - 0.04f;
                darker.z = (color.z - 0.04f < 0.0f) ? 0.0f : color.z - 0.04f;
                darker.w = color.w;
                drawList->AddRectFilledMultiColor(
                    windowPos,
                    ImVec2(windowPos.x + windowSize.x, windowPos.y + 30),
                    ImColor(darker),      // Bottom-right
                    ImColor(darker),
                    VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_WindowBg)),         // Top-left
                    VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_WindowBg))
                );
            }
            ImGui::TextColored(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark), "adornee.lol");
            ImGui::SameLine(0, 0);
            ImGui::Text(" - minion");
            ImGui::BeginChild("##content", ImGui::GetContentRegionAvail(), true);
            style->Colors[ImGuiCol_ChildBg] = ColorFromFloat(WindowBG);
            ImGui::BeginChild("##main2", ImGui::GetContentRegionAvail(), true);
            std::string tabs[] = { "Aimbot", "Visuals", "Misc", "Players"};
            static std::string currenttab = "Visuals";
            float totalWidth = ImGui::GetWindowSize().x;
            size_t tabCount = sizeof(tabs) / sizeof(tabs[0]);
            float spacing = 7.0f;
            ImVec2 SelectedMin;
            ImVec2 SelectedMax;
            ImVec2 LastMin;
            ImVec2 LastMax;
            ImVec2 CurrentMin;
            ImVec2 CurrentMax;

            // Calculate button width while accounting for spacing
            float buttonWidth = (totalWidth - spacing * (tabCount - 1)) / tabCount;

            for (size_t i = 0; i < tabCount; ++i) {
                // First button at (0,0)
                if (i == 0) {
                    ImGui::SetCursorPos({ 0, 1 });
                }
                ImVec4 color = ColorFromFloat(WindowBG);

                // Darken the color a bit (0.04 ~ 10/255)
                ImVec4 darker;
                darker.x = (color.x - 0.04f < 0.0f) ? 0.0f : color.x - 0.04f;
                darker.y = (color.y - 0.04f < 0.0f) ? 0.0f : color.y - 0.04f;
                darker.z = (color.z - 0.04f < 0.0f) ? 0.0f : color.z - 0.04f;
                darker.w = color.w;
                // Create button
                if (tabs[i] == currenttab) {
                    style->FrameBorderSize = 0.0f;
                    if (ImGui::ColoredButtonV1(tabs[i].c_str(), { buttonWidth, 21 }, ImColor(255, 255, 255), ImColor(darker), VecToColor(ColorFromFloat(WindowBG)))) {
                        currenttab = tabs[i];
                    }
                    SelectedMin = ImGui::GetItemRectMin();
                    SelectedMax = ImGui::GetItemRectMax();
                    style->FrameBorderSize = 1.0f;
                    ImGui::GetWindowDrawList()->AddLine(
                        SelectedMin,
                        { SelectedMin.x, SelectedMax.y },
                        VecToColor(ColorFromFloat(Border))

                    );
                    ImGui::GetWindowDrawList()->AddLine(
                        SelectedMax,
                        { SelectedMax.x, SelectedMin.y },
                        VecToColor(ColorFromFloat(Border))

                    );
                    ImGui::GetWindowDrawList()->AddLine(
                        SelectedMin,
                        { SelectedMax.x, SelectedMin.y },
                        VecToColor(ColorFromFloat(Border))

                    );




                }
                else {
                    if (ImGui::ColoredButtonV1(tabs[i].c_str(), { buttonWidth, 21 }, ImColor(120, 120, 120), VecToColor(ColorFromFloat(WindowBG)), ImColor(darker))) {
                        currenttab = tabs[i];
                    }
                    ImGui::GetWindowDrawList()->AddLine(
                        ImGui::GetItemRectMin() - ImVec2(0, 4),
                        { ImGui::GetItemRectMax().x, ImGui::GetItemRectMin().y - 4 },
                        VecToColor(ColorFromFloat(Child)),
                        5.5f
                    );
                }

                // Get current button rect
                CurrentMin = ImGui::GetItemRectMin();
                CurrentMax = ImGui::GetItemRectMax();

                // Fill the space between the previous button and current button
                if (i > 0) {
                    ImVec2 fillStart = ImVec2(LastMax.x + 1, LastMin.y - 2);
                    ImVec2 fillEnd = ImVec2(CurrentMin.x - 1, CurrentMax.y - 2);
                    ImGui::GetForegroundDrawList()->AddRectFilled(fillStart, fillEnd, VecToColor(ColorFromFloat(Child)));
                }

                // Store current button position for next iteration
                LastMin = CurrentMin;
                LastMax = CurrentMax;

                // Add spacing except after the last button
                if (i < tabCount - 1) {
                    ImGui::SameLine(0.0f, spacing);
                }
            }
            ImVec2 wp = ImGui::GetWindowPos();

            // **Ensure the underline perfectly aligns**
            ImGui::GetWindowDrawList()->AddLine(
                { wp.x, wp.y + 21 },   // Adjust Y slightly for better alignment
                { SelectedMin.x, wp.y + 21 },
                VecToColor(ColorFromFloat(Border)), 1.5f
            );

            ImGui::GetWindowDrawList()->AddLine(
                { SelectedMax.x, wp.y + 21 },
                { wp.x + totalWidth, wp.y + 21 },
                VecToColor(ColorFromFloat(Border)), 1.5f
            );
            ImGui::GetWindowDrawList()->AddLine(
                { wp.x, SelectedMin.y - 1 },
                { wp.x + ImGui::GetWindowSize().x, SelectedMin.y - 1 },
                VecToColor(ColorFromFloat(Child)), 1.5f
            );
            ImGui::GetForegroundDrawList()->AddLine(wp, wp + ImVec2(ImGui::GetWindowSize().x, 0), VecToColor(ColorFromFloat(Child)));

            ImGui::GetForegroundDrawList()->AddRectFilled(ImVec2(LastMax.x, LastMin.y) + ImVec2(1, -1), ImVec2(wp.x + ImGui::GetWindowSize().x, LastMax.y - 1), VecToColor(ColorFromFloat(Child)));
            
            if (currenttab == "Players")
            {
                style->Colors[ImGuiCol_ChildBg] = ColorFromFloat(Child);
                ImGui::Dummy({ 0,0 });
                ImGui::BeginChild("##1", { ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().y - 80 }, true);
                wp = ImGui::GetWindowPos();wp = ImGui::GetWindowPos();wp = ImGui::GetWindowPos();


            ImGui::GetWindowDrawList()->AddLine(
                { wp.x + 1, wp.y + 1 },
                { wp.x + ImGui::GetWindowSize().x - 1  , wp.y + 1 },
                ImColor(VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark))), 2.0f
            );
            ImGui::GetWindowDrawList()->AddShadowRect(
                { wp.x + 1, wp.y + 1 },
                { wp.x + ImGui::GetWindowSize().x - 1  , wp.y + 3 },
                ImColor(VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark))), 20.f, { 0,0 }
            );
            
                ImGui::Text("Players");
                static rbx::cache::cachedplayer selectedplayer;
                std::vector<rbx::cache::cachedplayer> playersInputed;

                for (rbx::cache::cachedplayer player : rbx::cache::cachedplayers)
                {
                    bool cando = true;
                    for (rbx::cache::cachedplayer p : playersInputed)
                    {
                        if (p.address == player.address)
                        {
                            cando = false;
                            break;
                        }
                    }
                    if (!cando) continue; // Skip this iteration

                    playersInputed.push_back(player);
                    if (ImGui::Selectable(player.PlayerName.c_str(), false)) {
                        selectedplayer = player;
                    }
                }

                ImGui::EndChild();
                ImGui::BeginChild("##2", { ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().y }, true);
                wp = ImGui::GetWindowPos();wp = ImGui::GetWindowPos();wp = ImGui::GetWindowPos();


            ImGui::GetWindowDrawList()->AddLine(
                { wp.x + 1, wp.y + 1 },
                { wp.x + ImGui::GetWindowSize().x - 1  , wp.y + 1 },
                ImColor(VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark))), 2.0f
            );
            ImGui::GetWindowDrawList()->AddShadowRect(
                { wp.x + 1, wp.y + 1 },
                { wp.x + ImGui::GetWindowSize().x - 1  , wp.y + 3 },
                ImColor(VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark))), 20.f, { 0,0 }
            );
            
                ImGui::Text("Options");
                if (selectedplayer.address)
                {
                    ImGui::Text(_("Selected player: %s"), selectedplayer.PlayerName.c_str());
                    if (ImGui::Button(_("Spectate"), { ImGui::GetContentRegionAvail().x / 3, 21 }))
                    {
                        globals::workspace.GetCamera().SpectateObject(selectedplayer.PlayerObject);
                    }
                    ImGui::SameLine();
                    if (ImGui::Button(_("UnSpectate"), { ImGui::GetContentRegionAvail().x / 2, 21 }))
                    {
                        globals::workspace.GetCamera().SpectateObject(globals::players.GetLocalPlayer());
                    }
                    ImGui::SameLine();
                    if (ImGui::Button(_("Teleport"), { ImGui::GetContentRegionAvail().x, 21 }))
                    {
                        globals::players.GetLocalPlayer().GetCharacter().FindFirstChild(_("HumanoidRootPart")).SetPartPosition(selectedplayer.HumanoidRootPart.GetPartPosition());
                    }
                }
                ImGui::EndChild();
            }
            if (currenttab == "Visuals")
            {
                style->Colors[ImGuiCol_ChildBg] = ColorFromFloat(Child);
                ImGui::Dummy({ 0,0 });
                ImGui::BeginChild("##1", { ImGui::GetContentRegionAvail().x / 2, ImGui::GetContentRegionAvail().y }, true);
                wp = ImGui::GetWindowPos();wp = ImGui::GetWindowPos();wp = ImGui::GetWindowPos();


            ImGui::GetWindowDrawList()->AddLine(
                { wp.x + 1, wp.y + 1 },
                { wp.x + ImGui::GetWindowSize().x - 1  , wp.y + 1 },
                ImColor(VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark))), 2.0f
            );
            ImGui::GetWindowDrawList()->AddShadowRect(
                { wp.x + 1, wp.y + 1 },
                { wp.x + ImGui::GetWindowSize().x - 1  , wp.y + 3 },
                ImColor(VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark))), 20.f, { 0,0 }
            );
           

                ImGui::Text("Player ESP");
                ImGui::Checkbox(_("Enabled"), &globals::esp::enabled);

                ImGui::Text(_("Max Distance"));

                ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
                ImGui::SliderInt(_("##MaxDistance"), &globals::esp::maxdistance, 100, 5000);

                ImGui::Checkbox(_("Self ESP"), &globals::esp::selfesp);
                ImGui::Checkbox(_("Teamcheck"), &globals::esp::teamcheck);

                ImGui::Checkbox(_("Box"), &globals::esp::box);
                ImGui::SameLine();

                ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - 25.0f); ImGui::ColorEdit3(_("##boxcolor"), globals::esp::colors::box, ImGuiColorEditFlags_NoInputs);

                ImGui::Checkbox(_("Filled"), &globals::esp::boxfilled);
                ImGui::SameLine();
                ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - 25.0f);
                ImGui::ColorEdit4(_("##boxfilled"), globals::esp::colors::boxfilled, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);
                
                if (globals::gameid != 113491250)
                {
                    ImGui::Checkbox(_("Health Bar"), &globals::esp::health);
                    ImGui::SameLine();
                    ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - 25.0f); ImGui::ColorEdit3(_("##healthcolor"), globals::esp::colors::healthbar, ImGuiColorEditFlags_NoInputs);
                }
                ImGui::Checkbox(_("Name"), &globals::esp::name);
                ImGui::SameLine();
                ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - 25.0f); ImGui::ColorEdit3(_("##namecolor"), globals::esp::colors::name, ImGuiColorEditFlags_NoInputs);

                ImGui::Checkbox(_("Distance"), &globals::esp::distance);
                ImGui::SameLine();
                ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - 25.0f); ImGui::ColorEdit3(_("##distancecolor"), globals::esp::colors::distance, ImGuiColorEditFlags_NoInputs);

                ImGui::Checkbox(_("Tool"), &globals::esp::tool);
                ImGui::SameLine();
                ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - 25.0f); ImGui::ColorEdit3(_("##toolcolor"), globals::esp::colors::tool, ImGuiColorEditFlags_NoInputs);



                ImGui::Checkbox(_("Tracers"), &globals::esp::tracers);
                ImGui::SameLine();
                ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - 25.0f); ImGui::ColorEdit3(_("##tracerscolor"), globals::esp::colors::tracers, ImGuiColorEditFlags_NoInputs);

                if (globals::gameid != 113491250) {
                    ImGui::Checkbox(_("Head dot"), &globals::esp::headdot);
                    ImGui::SameLine();
                    ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - 25.0f); ImGui::ColorEdit3(_("##headdotcolor"), globals::esp::colors::headdot, ImGuiColorEditFlags_NoInputs);
                    ImGui::Checkbox(_("Head dot Filled"), &globals::esp::headdotfilled);
                    ImGui::SameLine();
                    ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - 25.0f);
                    ImGui::ColorEdit4(_("##FilledHeadDotColor"), globals::esp::colors::headdotfilled, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);
                }

                ImGui::Checkbox(_("Skeleton"), &globals::esp::skeleton);
                ImGui::SameLine();
                ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - 25.0f); ImGui::ColorEdit3(_("##skeletoncolor"), globals::esp::colors::skeleton, ImGuiColorEditFlags_NoInputs);





                ImGui::EndChild();
                ImGui::SameLine();
                style->Colors[ImGuiCol_ChildBg] = ColorFromFloat(WindowBG);
                ImGui::BeginChild("##holder", { ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().y }, false);
                style->Colors[ImGuiCol_ChildBg] = ColorFromFloat(Child);
                ImGui::BeginChild("##2", { ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().y / 2 }, true);
                wp = ImGui::GetWindowPos();


                ImGui::GetWindowDrawList()->AddLine(
                    { wp.x , wp.y + 1 },
                    { wp.x + ImGui::GetWindowSize().x  , wp.y + 1 },
                    VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark)), 2.0f
                );
                ImGui::GetWindowDrawList()->AddShadowRect(
                    { wp.x + 1, wp.y + 1 },
                    { wp.x + ImGui::GetWindowSize().x - 1  , wp.y + 3 },
                    ImColor(VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark))), 20.f, { 0,0 }
                );
                ImGui::Text("Chams");

                ImGui::Checkbox(_("Chams"), &globals::esp::chams);
                ImGui::SameLine();
                ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - 25.0f);
                ImGui::ColorEdit4(_("##chamscolor"), globals::esp::colors::chams, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);

                ImGui::Checkbox(_("Chams Outline"), &globals::esp::chamsoutline);
                ImGui::SameLine();
                ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - 25.0f); ImGui::ColorEdit3(_("##chamsoutlinecolor"), globals::esp::colors::chamsoutline, ImGuiColorEditFlags_NoInputs);
                ImGui::Checkbox(_("Glow"), &globals::esp::glow);

                ImGui::EndChild();

                ImGui::BeginChild("##3", { ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().y }, true);
                wp = ImGui::GetWindowPos();


                ImGui::GetWindowDrawList()->AddLine(
                    { wp.x , wp.y + 1 },
                    { wp.x + ImGui::GetWindowSize().x  , wp.y + 1 },
                    VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark)), 2.0f
                );
                ImGui::GetWindowDrawList()->AddShadowRect(
                    { wp.x + 1, wp.y + 1 },
                    { wp.x + ImGui::GetWindowSize().x - 1  , wp.y + 3 },
                    ImColor(VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark))), 20.f, { 0,0 }
                );
                ImGui::Text("Other");

                ImGui::Checkbox(_("Draw Aimbot FOV"), &globals::aimbot::drawfov);
                ImGui::SameLine();
                ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - 25.0f); ImGui::ColorEdit3(_("##FovColor"), globals::esp::colors::fov, ImGuiColorEditFlags_NoInputs);

                ImGui::Checkbox(_("Fill Aimbot FOV"), &globals::esp::fovfilled);
                ImGui::SameLine();
                ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - 25.0f);
                ImGui::ColorEdit4(_("##FovFilledColor"), globals::esp::colors::fovfilled, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);


                ImGui::Checkbox(_("Tracer To Target"), &globals::esp::aimbottracer);
                ImGui::SameLine();
                ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - 25.0f); ImGui::ColorEdit3(_("##aimbottracercolor"), globals::esp::colors::aimbottracer, ImGuiColorEditFlags_NoInputs);
                
                //ImGui::Checkbox(_("Watermark"), &globals::esp::watermark);
                ImGui::Checkbox(_("Hitlogs"), &globals::hitlogse);
                ImGui::Checkbox(_("Hit Sound"), &globals::hitsound);
                if (globals::hitsound)

                {
                    ImGui::Text(_("HitSound"));
                    style->FramePadding = { 3,3 };
                    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
                    static const char* itemss[12] = { _("Amongus"), _("Skeet"),_("Beep"), _("bonk"), _("bubble"), _("cod"), _("csgo"), _("fairy"), _("fatality"), _("osu"), _("rust"), _("bameware") };
                    ImGui::Combo(_("##hitsoundselected"), &globals::selectedhitsound, itemss, IM_ARRAYSIZE(itemss));
                    style->FramePadding = { 1,1 };
                }
                if (globals::esp::watermark)

                {
                    ImGui::Text(_("Watermark style"));
                    style->FramePadding = { 3,3 };
                    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
                    static const char* itemss[3] = { _("Menu"), _("Text"),_("Luasense") };
                    ImGui::Combo(_("##watermarktype"), &globals::esp::watermarktype, itemss, IM_ARRAYSIZE(itemss));
                    style->FramePadding = { 1,1 };
                }

                ImGui::Text(("Theme Color"));
                ImGui::SameLine();
                if (ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - 25.0f); ImGui::ColorEdit3(("##Checkmark Color"), (float*)&checkmark_color, ImGuiColorEditFlags_NoInputs))
                {
                    checkmark_color.w = original_color.w;
                    style->Colors[ImGuiCol_CheckMark] = checkmark_color;
                }
                ImGui::Text(("Window"));
                ImGui::SameLine();
                ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - 25.0f); ImGui::ColorEdit3("##WindowBG", WindowBG, ImGuiColorEditFlags_NoInputs);

                ImGui::Text(("Child"));
                ImGui::SameLine();
                ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - 25.0f); ImGui::ColorEdit3("##Child", Child, ImGuiColorEditFlags_NoInputs);

                ImGui::Text(("Border"));
                ImGui::SameLine();
                ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - 25.0f); ImGui::ColorEdit3("##border", Border, ImGuiColorEditFlags_NoInputs);

                if (ImGui::Button(_("Export Theme"), { ImGui::GetContentRegionAvail().x / 2, 21 }))
                {
                    json config;

                    // ESP settings





                    ImVec4 checkMarkColor = ImGui::GetStyle().Colors[ImGuiCol_CheckMark];


                    for (int i = 0; i < 3; i++)
                    {

                        float colorValue = 0.0f;
                        if (i == 0) colorValue = checkMarkColor.x;
                        if (i == 1) colorValue = checkMarkColor.y;
                        if (i == 2) colorValue = checkMarkColor.z;




                        config["theme"]["themecolor"][i] = colorValue * 255.0f;
                    }



                    for (int i = 0; i < 3; i++) {
                        config["theme"]["windowbg"][i] = WindowBG[i];
                        config["theme"]["border"][i] = Border[i];
                        config["theme"]["child"][i] = Child[i];

                    }





                    std::string configStr = config.dump(4);
                    ImGui::SetClipboardText(configStr.c_str());


                    ImGui::OpenPopup(_("Config Exported"));
                }
                ImGui::SameLine();
                if (ImGui::Button(_("Import Theme"), { ImGui::GetContentRegionAvail().x, 21 }))
                {
                    // Get clipboard content
                    const char* clipboardText = ImGui::GetClipboardText();
                    if (clipboardText && clipboardText[0] != '\0')
                    {
                        try
                        {
                            // Parse JSON
                            json config = json::parse(clipboardText);

                            // ESP settings
                            if (config.contains("theme")) {
                                auto& esp = config["theme"];

                                // ESP colors

                                auto& colors = esp;

                                // Handle array colors - 3 components

                                if (colors.contains("themecolor"))
                                {

                                    ImVec4 checkMarkColor;


                                    for (int i = 0; i < 3; i++)
                                    {

                                        if (i == 0) checkMarkColor.x = colors["themecolor"][i].get<float>() / 255.0f; // R
                                        if (i == 1) checkMarkColor.y = colors["themecolor"][i].get<float>() / 255.0f; // G
                                        if (i == 2) checkMarkColor.z = colors["themecolor"][i].get<float>() / 255.0f; // B
                                        checkmark_color = checkMarkColor;
                                    }

                                    checkMarkColor.w = 1.0f;

                                    // Apply the color to ImGuiCol_CheckMark
                                    ImGui::GetStyle().Colors[ImGuiCol_CheckMark] = checkMarkColor;
                                }

                                if (colors.contains("windowbg"))
                                    for (int i = 0; i < 3; i++) WindowBG[i] = colors["windowbg"][i].get<float>();
                                if (colors.contains("border"))
                                    for (int i = 0; i < 3; i++) Border[i] = colors["border"][i].get<float>();
                                if (colors.contains("child"))
                                    for (int i = 0; i < 3; i++) Child[i] = colors["child"][i].get<float>();

                            }








                            ImGui::OpenPopup(_("Config Imported"));
                        }
                        catch (const json::exception& e)
                        {
                            ImGui::OpenPopup(_("Import Error"));
                        }
                    }
                    else
                    {
                        ImGui::OpenPopup(_("Import Error"));
                    }
                }
                if (ImGui::BeginPopup(_("Config Imported")))
                {
                    ImGui::Text(_("Configuration successfully imported!"));
                    ImGui::EndPopup();
                }

                if (ImGui::BeginPopup(_("Import Error")))
                {
                    ImGui::Text(_("Failed to import config. Invalid JSON format."));
                    ImGui::EndPopup();
                }
                ImGui::Text(_("ESP font"));
                style->FramePadding = { 3,3 };
                ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
                static const char* items[3] = { _("Verdana"), _("Tahoma"), _("Default") };
                ImGui::Combo(_("##ESPFONT"), &globals::esp::font, items, IM_ARRAYSIZE(items));
                style->FramePadding = { 1,1 };


                ImGui::EndChild();

                ImGui::EndChild();
            }
            if (currenttab == "Aimbot")
            {
                style->Colors[ImGuiCol_ChildBg] = ColorFromFloat(Child);
                ImGui::Dummy({ 0,0 });


                style->Colors[ImGuiCol_ChildBg] = ColorFromFloat(WindowBG);
                ImGui::BeginChild("##holder", { ImGui::GetContentRegionAvail().x / 2, ImGui::GetContentRegionAvail().y }, false);
                style->Colors[ImGuiCol_ChildBg] = ColorFromFloat(Child);
                ImGui::BeginChild("##2", { ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().y / 2 }, true);
                wp = ImGui::GetWindowPos();


                ImGui::GetWindowDrawList()->AddLine(
                    { wp.x , wp.y + 1 },
                    { wp.x + ImGui::GetWindowSize().x  , wp.y + 1 },
                    VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark)), 2.0f
                );
                ImGui::GetWindowDrawList()->AddShadowRect(
                    { wp.x + 1, wp.y + 1 },
                    { wp.x + ImGui::GetWindowSize().x - 1  , wp.y + 3 },
                    ImColor(VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark))), 20.f, { 0,0 }
                );
                ImGui::Text("Aimbot");
                ImGui::Checkbox(_("Enabled"), &globals::aimbot::enabled);
                ImGui::SameLine();
                Hotkey(&globals::aimbot::aimbotkey, ImVec2(50, 15), 2);
                
                ImGui::Checkbox(_("Toggle Bind"), &globals::aimbot::togglekey);
                ImGui::Text("Maximum Distance");
                ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
                ImGui::SliderInt("##MXDISTANCE", &globals::aimbot::minimumdsitacne, 1000, 5000);
                ImGui::Checkbox(_("Teamcheck"), &globals::aimbot::teamcheck);
                ImGui::Checkbox(_("FOV"), &globals::aimbot::disableoutoffov);

                ImGui::Checkbox(_("Prediction"), &globals::aimbot::prediction);


                ImGui::Text(_("Aim Type"));
                style->FramePadding = { 3,3 };
                ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
                ImGui::Combo(_("##AimType"), &globals::aimbot::aimtype, combo_items_3, IM_ARRAYSIZE(combo_items_3));
                style->FramePadding = { 1,1 };
                ImGui::Text(_("FOV"));

                ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
                ImGui::SliderInt(_("##FOV"), &globals::aimbot::fov, 1, 1000);

                ImGui::EndChild();

                ImGui::BeginChild("##3", { ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().y }, true);
                wp = ImGui::GetWindowPos();


                ImGui::GetWindowDrawList()->AddLine(
                    { wp.x , wp.y + 1 },
                    { wp.x + ImGui::GetWindowSize().x  , wp.y + 1 },
                    VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark)), 2.0f
                ); ImGui::GetWindowDrawList()->AddShadowRect(
                    { wp.x + 1, wp.y + 1 },
                    { wp.x + ImGui::GetWindowSize().x - 1  , wp.y + 3 },
                    ImColor(VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark))), 20.f, { 0,0 }
                );
                ImGui::Text("HVH");

                ImGui::Checkbox(_("Orbit around target"), &globals::HVH::enabled);
                ImGui::Checkbox(_("Spam TP to target"), &globals::HVH::spamtp);
                ImGui::Checkbox(_("Anti-Aim"), &globals::HVH::antiaim);
                ImGui::Checkbox(_("Rapid Fire"), &globals::HVH::rapidfire);
                ImGui::Checkbox(_("Anti-Stomp"), &globals::HVH::antistomp);


                ImGui::EndChild();

                ImGui::EndChild();

                ImGui::SameLine();
                ImGui::BeginChild("##1", { ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().y }, true);
                wp = ImGui::GetWindowPos();wp = ImGui::GetWindowPos();wp = ImGui::GetWindowPos();


            ImGui::GetWindowDrawList()->AddLine(
                { wp.x + 1, wp.y + 1 },
                { wp.x + ImGui::GetWindowSize().x - 1  , wp.y + 1 },
                ImColor(VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark))), 2.0f
            );
            ImGui::GetWindowDrawList()->AddShadowRect(
                { wp.x + 1, wp.y + 1 },
                { wp.x + ImGui::GetWindowSize().x - 1  , wp.y + 3 },
                ImColor(VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark))), 20.f, { 0,0 }
            );
            
                ImGui::Text("Settings");

                ImGui::Text(_("Prediction X"));

                ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
                ImGui::SliderInt(_("##predx"), &globals::aimbot::predx, 1, 15);

                ImGui::Text(_("Prediction Y"));

                ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
                ImGui::SliderInt(_("##predy"), &globals::aimbot::predy, 1, 15);


                ImGui::Text(_("Smoothness"));

                ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
                ImGui::SliderInt(_("##smoth"), &globals::aimbot::smoth, 1, 30);

                ImGui::Text(_("Smoothness X"));

                ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
                ImGui::SliderInt(_("##smothx"), &globals::aimbot::smothx, 1, 30);

                ImGui::Text(_("Smoothness Y"));

                ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
                ImGui::SliderInt(_("##smothy"), &globals::aimbot::smothy, 1, 30);


                ImGui::Text(_("Aim Part"));
                style->FramePadding = { 3,3 };
                ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
                ImGui::Combo(_("##AimPart"), &globals::aimbot::aimpart, combo_items_4, IM_ARRAYSIZE(combo_items_4));
                style->FramePadding = { 1,1 };




                ImGui::EndChild();
                ImGui::SameLine();

            }
            if (currenttab == "Misc")
            {
                ImGui::Dummy({ 0,0 });
                style->Colors[ImGuiCol_ChildBg] = ColorFromFloat(Child);
                ImGui::BeginChild("##1", { ImGui::GetContentRegionAvail().x / 2, ImGui::GetContentRegionAvail().y }, true);
                wp = ImGui::GetWindowPos();wp = ImGui::GetWindowPos();wp = ImGui::GetWindowPos();


            ImGui::GetWindowDrawList()->AddLine(
                { wp.x + 1, wp.y + 1 },
                { wp.x + ImGui::GetWindowSize().x - 1  , wp.y + 1 },
                ImColor(VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark))), 2.0f
            );
            ImGui::GetWindowDrawList()->AddShadowRect(
                { wp.x + 1, wp.y + 1 },
                { wp.x + ImGui::GetWindowSize().x - 1  , wp.y + 3 },
                ImColor(VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark))), 20.f, { 0,0 }
            );
            
                ImGui::Text("Movement");


                ImGui::Checkbox(_("Speed Hack"), &globals::movement::cframe);
                ImGui::SameLine();
                Hotkey(&globals::movement::caimbotkey, ImVec2(50, 15), 1);
                ImGui::Checkbox(_("Toggle bind"), &globals::movement::ctogglekey);
                ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
                ImGui::SliderInt(_("##cframespeed"), &globals::movement::cspeed, 1, 1000);



                ImGui::Checkbox(_("Fly"), &globals::movement::fly);
                ImGui::SameLine();
                Hotkey(&globals::movement::faimbotkey, ImVec2(50, 15), 7);
                ImGui::Checkbox(_("Toggle bind##f"), &globals::movement::ftogglekey);
                ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
                ImGui::SliderFloat(_("##FlySpeed"), &globals::movement::fspeed, 0.5f, 100, _("%.01f"));

                ImGui::EndChild();
                ImGui::SameLine();
                ImGui::BeginChild("##2", { ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().y }, true);
                wp = ImGui::GetWindowPos();wp = ImGui::GetWindowPos();wp = ImGui::GetWindowPos();


            ImGui::GetWindowDrawList()->AddLine(
                { wp.x + 1, wp.y + 1 },
                { wp.x + ImGui::GetWindowSize().x - 1  , wp.y + 1 },
                ImColor(VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark))), 2.0f
            );
            ImGui::GetWindowDrawList()->AddShadowRect(
                { wp.x + 1, wp.y + 1 },
                { wp.x + ImGui::GetWindowSize().x - 1  , wp.y + 3 },
                ImColor(VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark))), 20.f, { 0,0 }
            );
            
                ImGui::Text("Cheat");



                if (ImGui::Button(_("Rescan"), { ImGui::GetContentRegionAvail().x, 21 }))
                {
                    rbx::rescan();
                }

                if (ImGui::Button(_("Exit"), { ImGui::GetContentRegionAvail().x, 21 }))
                {
                    exit(0);
                }

                if (ImGui::Button(_("Export CFG"), { ImGui::GetContentRegionAvail().x / 2, 21 }))
                {
                    json config;

                    // ESP settings
                    config["esp"]["watermark"] = globals::esp::watermark;

                    config["esp"]["watermarktype"] = globals::esp::watermarktype;
                    config["esp"]["font"] = globals::esp::font;
                    config["esp"]["playerlist"] = globals::esp::playerlist;
                    config["esp"]["explorer"] = globals::esp::explorer;
                    config["esp"]["enabled"] = globals::esp::enabled;
                    config["esp"]["selfesp"] = globals::esp::selfesp;
                    config["esp"]["box"] = globals::esp::box;
                    config["esp"]["boxfilled"] = globals::esp::boxfilled;
                    config["esp"]["health"] = globals::esp::health;
                    config["esp"]["name"] = globals::esp::name;
                    config["esp"]["distance"] = globals::esp::distance;
                    config["esp"]["tool"] = globals::esp::tool;
                    config["esp"]["chams"] = globals::esp::chams;
                    config["esp"]["chamsoutline"] = globals::esp::chamsoutline;
                    config["esp"]["tracers"] = globals::esp::tracers;
                    config["esp"]["headdot"] = globals::esp::headdot;
                    config["esp"]["headdotfilled"] = globals::esp::headdotfilled;
                    config["esp"]["fovfilled"] = globals::esp::fovfilled;
                    config["esp"]["teamcheck"] = globals::esp::teamcheck;
                    config["esp"]["maxdistance"] = globals::esp::maxdistance;




                    ImVec4 checkMarkColor = ImGui::GetStyle().Colors[ImGuiCol_CheckMark];

                    // Convert from 0.0-1.0 to 0-255 range if needed
                    // Store each component (R,G,B) in the config
                    for (int i = 0; i < 3; i++)
                    {
                        // Extract the right component based on index
                        float colorValue = 0.0f;
                        if (i == 0) colorValue = checkMarkColor.x;  // R
                        if (i == 1) colorValue = checkMarkColor.y;  // G
                        if (i == 2) colorValue = checkMarkColor.z;  // B



                        // Then export to config
                        config["esp"]["colors"]["themecolor"][i] = colorValue * 255.0f;
                    }


                    // ESP colors
                    for (int i = 0; i < 3; i++) {
                        config["esp"]["colors"]["box"][i] = globals::esp::colors::box[i];
                        config["esp"]["colors"]["tracers"][i] = globals::esp::colors::tracers[i];
                        config["esp"]["colors"]["healthbar"][i] = globals::esp::colors::healthbar[i];
                        config["esp"]["colors"]["name"][i] = globals::esp::colors::name[i];
                        config["esp"]["colors"]["distance"][i] = globals::esp::colors::distance[i];
                        config["esp"]["colors"]["tool"][i] = globals::esp::colors::tool[i];
                        config["esp"]["colors"]["headdot"][i] = globals::esp::colors::headdot[i];
                        config["esp"]["colors"]["chamsoutline"][i] = globals::esp::colors::chamsoutline[i];
                        config["esp"]["colors"]["fov"][i] = globals::esp::colors::fov[i];
                        config["esp"]["colors"]["fovsilent"][i] = globals::esp::colors::fovsilent[i];
                    }

                    // Four-component colors
                    for (int i = 0; i < 4; i++) {
                        config["esp"]["colors"]["boxfilled"][i] = globals::esp::colors::boxfilled[i];
                        config["esp"]["colors"]["chams"][i] = globals::esp::colors::chams[i];
                        config["esp"]["colors"]["fovfilled"][i] = globals::esp::colors::fovfilled[i];
                        config["esp"]["colors"]["fovfilledsilent"][i] = globals::esp::colors::fovfilledsilent[i];
                        config["esp"]["colors"]["headdotfilled"][i] = globals::esp::colors::headdotfilled[i];
                    }

                    // Aimbot settings
                    config["aimbot"]["aimbotkey"] = globals::aimbot::aimbotkey;
                    config["aimbot"]["togglekey"] = globals::aimbot::togglekey;
                    config["aimbot"]["teamcheck"] = globals::aimbot::teamcheck;
                    config["aimbot"]["enabled"] = globals::aimbot::enabled;
                    config["aimbot"]["disableoutoffov"] = globals::aimbot::disableoutoffov;
                    config["aimbot"]["prediction"] = globals::aimbot::prediction;
                    config["aimbot"]["aimtype"] = globals::aimbot::aimtype;
                    config["aimbot"]["aimpart"] = globals::aimbot::aimpart;
                    config["aimbot"]["drawfov"] = globals::aimbot::drawfov;
                    config["aimbot"]["fov"] = globals::aimbot::fov;
                    config["aimbot"]["predx"] = globals::aimbot::predx;
                    config["aimbot"]["predy"] = globals::aimbot::predy;
                    config["aimbot"]["smoth"] = globals::aimbot::smoth;
                    config["aimbot"]["smothx"] = globals::aimbot::smothx;
                    config["aimbot"]["smothy"] = globals::aimbot::smothy;

                    // Silent aim settings
                    config["silentaim"]["aimbotkey"] = globals::silentaim::aimbotkey;
                    config["silentaim"]["togglekey"] = globals::silentaim::togglekey;
                    config["silentaim"]["teamcheck"] = globals::silentaim::teamcheck;
                    config["silentaim"]["enabled"] = globals::silentaim::enabled;
                    config["silentaim"]["disableoutoffov"] = globals::silentaim::disableoutoffov;
                    config["silentaim"]["prediction"] = globals::silentaim::prediction;
                    config["silentaim"]["aimpart"] = globals::silentaim::aimpart;
                    config["silentaim"]["drawfov"] = globals::silentaim::drawfov;
                    config["silentaim"]["filledfov"] = globals::silentaim::filledfov;
                    config["silentaim"]["fov"] = globals::silentaim::fov;
                    config["silentaim"]["predx"] = globals::silentaim::predx;
                    config["silentaim"]["predy"] = globals::silentaim::predy;

                    // Movement settings
                    config["movement"]["cframe"] = globals::movement::cframe;
                    config["movement"]["cspeed"] = globals::movement::cspeed;
                    config["movement"]["caimbotkey"] = globals::movement::caimbotkey;
                    config["movement"]["ctogglekey"] = globals::movement::ctogglekey;

                    // Convert JSON to string and copy to clipboard
                    std::string configStr = config.dump(4); // Pretty print with 4-space indent
                    ImGui::SetClipboardText(configStr.c_str());

                    // Optionally provide feedback
                    ImGui::OpenPopup(_("Config Exported"));
                }

                if (ImGui::BeginPopup(_("Config Exported")))
                {
                    ImGui::Text(_("Configuration copied to clipboard!"));
                    ImGui::EndPopup();
                }
                ImGui::SameLine();
                if (ImGui::Button(_("Import CFG"), { ImGui::GetContentRegionAvail().x, 21 }))
                {
                    // Get clipboard content
                    const char* clipboardText = ImGui::GetClipboardText();
                    if (clipboardText && clipboardText[0] != '\0')
                    {
                        try
                        {
                            // Parse JSON
                            json config = json::parse(clipboardText);

                            // ESP settings
                            if (config.contains("esp")) {
                                auto& esp = config["esp"];
                                if (esp.contains("watermark")) globals::esp::watermark = esp["watermark"].get<bool>();

                                if (esp.contains("font")) globals::esp::font = esp["font"].get<int>();
                                if (esp.contains("watermarktype")) globals::esp::watermarktype = esp["watermarktype"].get<int>();
                                if (esp.contains("playerlist")) globals::esp::playerlist = esp["playerlist"].get<bool>();
                                if (esp.contains("explorer")) globals::esp::explorer = esp["explorer"].get<bool>();
                                if (esp.contains("enabled")) globals::esp::enabled = esp["enabled"].get<bool>();
                                if (esp.contains("selfesp")) globals::esp::selfesp = esp["selfesp"].get<bool>();
                                if (esp.contains("box")) globals::esp::box = esp["box"].get<bool>();
                                if (esp.contains("boxfilled")) globals::esp::boxfilled = esp["boxfilled"].get<bool>();
                                if (esp.contains("health")) globals::esp::health = esp["health"].get<bool>();
                                if (esp.contains("name")) globals::esp::name = esp["name"].get<bool>();
                                if (esp.contains("distance")) globals::esp::distance = esp["distance"].get<bool>();
                                if (esp.contains("tool")) globals::esp::tool = esp["tool"].get<bool>();
                                if (esp.contains("chams")) globals::esp::chams = esp["chams"].get<bool>();
                                if (esp.contains("chamsoutline")) globals::esp::chamsoutline = esp["chamsoutline"].get<bool>();
                                if (esp.contains("tracers")) globals::esp::tracers = esp["tracers"].get<bool>();
                                if (esp.contains("headdot")) globals::esp::headdot = esp["headdot"].get<bool>();
                                if (esp.contains("headdotfilled")) globals::esp::headdotfilled = esp["headdotfilled"].get<bool>();
                                if (esp.contains("fovfilled")) globals::esp::fovfilled = esp["fovfilled"].get<bool>();
                                if (esp.contains("teamcheck")) globals::esp::teamcheck = esp["teamcheck"].get<bool>();
                                if (esp.contains("maxdistance")) globals::esp::maxdistance = esp["maxdistance"].get<int>();

                                // ESP colors
                                if (esp.contains("colors")) {
                                    auto& colors = esp["colors"];

                                    // Handle array colors - 3 components

                                    if (colors.contains("themecolor"))
                                    {
                                        // Create ImVec4 for ImGuiCol_CheckMark
                                        ImVec4 checkMarkColor;

                                        // Get first 3 components (RGB) from your JSON
                                        for (int i = 0; i < 3; i++)
                                        {
                                            // First store in the globals array if you still need that
                                            //globals::esp::colors::box[i] = colors["themecolor"][i].get<float>();

                                            // Then map each component to the ImVec4
                                            if (i == 0) checkMarkColor.x = colors["themecolor"][i].get<float>() / 255.0f; // R
                                            if (i == 1) checkMarkColor.y = colors["themecolor"][i].get<float>() / 255.0f; // G
                                            if (i == 2) checkMarkColor.z = colors["themecolor"][i].get<float>() / 255.0f; // B
                                            checkmark_color = checkMarkColor;
                                        }

                                        checkMarkColor.w = 1.0f;

                                        // Apply the color to ImGuiCol_CheckMark
                                        ImGui::GetStyle().Colors[ImGuiCol_CheckMark] = checkMarkColor;
                                    }

                                    if (colors.contains("box"))
                                        for (int i = 0; i < 3; i++) globals::esp::colors::box[i] = colors["box"][i].get<float>();
                                    if (colors.contains("tracers"))
                                        for (int i = 0; i < 3; i++) globals::esp::colors::tracers[i] = colors["tracers"][i].get<float>();
                                    if (colors.contains("healthbar"))
                                        for (int i = 0; i < 3; i++) globals::esp::colors::healthbar[i] = colors["healthbar"][i].get<float>();
                                    if (colors.contains("name"))
                                        for (int i = 0; i < 3; i++) globals::esp::colors::name[i] = colors["name"][i].get<float>();
                                    if (colors.contains("distance"))
                                        for (int i = 0; i < 3; i++) globals::esp::colors::distance[i] = colors["distance"][i].get<float>();
                                    if (colors.contains("tool"))
                                        for (int i = 0; i < 3; i++) globals::esp::colors::tool[i] = colors["tool"][i].get<float>();
                                    if (colors.contains("headdot"))
                                        for (int i = 0; i < 3; i++) globals::esp::colors::headdot[i] = colors["headdot"][i].get<float>();
                                    if (colors.contains("chamsoutline"))
                                        for (int i = 0; i < 3; i++) globals::esp::colors::chamsoutline[i] = colors["chamsoutline"][i].get<float>();
                                    if (colors.contains("fov"))
                                        for (int i = 0; i < 3; i++) globals::esp::colors::fov[i] = colors["fov"][i].get<float>();
                                    if (colors.contains("fovsilent"))
                                        for (int i = 0; i < 3; i++) globals::esp::colors::fovsilent[i] = colors["fovsilent"][i].get<float>();

                                    // Handle array colors - 4 components
                                    if (colors.contains("boxfilled"))
                                        for (int i = 0; i < 4; i++) globals::esp::colors::boxfilled[i] = colors["boxfilled"][i].get<float>();
                                    if (colors.contains("chams"))
                                        for (int i = 0; i < 4; i++) globals::esp::colors::chams[i] = colors["chams"][i].get<float>();
                                    if (colors.contains("fovfilled"))
                                        for (int i = 0; i < 4; i++) globals::esp::colors::fovfilled[i] = colors["fovfilled"][i].get<float>();
                                    if (colors.contains("fovfilledsilent"))
                                        for (int i = 0; i < 4; i++) globals::esp::colors::fovfilledsilent[i] = colors["fovfilledsilent"][i].get<float>();
                                    if (colors.contains("headdotfilled"))
                                        for (int i = 0; i < 4; i++) globals::esp::colors::headdotfilled[i] = colors["headdotfilled"][i].get<float>();
                                }
                            }

                            // Aimbot settings
                            if (config.contains("aimbot")) {
                                auto& aimbot = config["aimbot"];
                                if (aimbot.contains("aimbotkey")) globals::aimbot::aimbotkey = aimbot["aimbotkey"].get<int>();
                                if (aimbot.contains("togglekey")) globals::aimbot::togglekey = aimbot["togglekey"].get<bool>();
                                if (aimbot.contains("teamcheck")) globals::aimbot::teamcheck = aimbot["teamcheck"].get<bool>();
                                if (aimbot.contains("enabled")) globals::aimbot::enabled = aimbot["enabled"].get<bool>();
                                if (aimbot.contains("disableoutoffov")) globals::aimbot::disableoutoffov = aimbot["disableoutoffov"].get<bool>();
                                if (aimbot.contains("prediction")) globals::aimbot::prediction = aimbot["prediction"].get<bool>();
                                if (aimbot.contains("aimtype")) globals::aimbot::aimtype = aimbot["aimtype"].get<int>();
                                if (aimbot.contains("aimpart")) globals::aimbot::aimpart = aimbot["aimpart"].get<int>();
                                if (aimbot.contains("drawfov")) globals::aimbot::drawfov = aimbot["drawfov"].get<bool>();
                                if (aimbot.contains("fov")) globals::aimbot::fov = aimbot["fov"].get<int>();
                                if (aimbot.contains("predx")) globals::aimbot::predx = aimbot["predx"].get<int>();
                                if (aimbot.contains("predy")) globals::aimbot::predy = aimbot["predy"].get<int>();
                                if (aimbot.contains("smoth")) globals::aimbot::smoth = aimbot["smoth"].get<int>();
                                if (aimbot.contains("smothx")) globals::aimbot::smothx = aimbot["smothx"].get<int>();
                                if (aimbot.contains("smothy")) globals::aimbot::smothy = aimbot["smothy"].get<int>();
                            }

                            // Silent aim settings
                            if (config.contains("silentaim")) {
                                auto& silentaim = config["silentaim"];
                                if (silentaim.contains("aimbotkey")) globals::silentaim::aimbotkey = silentaim["aimbotkey"].get<int>();
                                if (silentaim.contains("togglekey")) globals::silentaim::togglekey = silentaim["togglekey"].get<bool>();
                                if (silentaim.contains("teamcheck")) globals::silentaim::teamcheck = silentaim["teamcheck"].get<bool>();
                                if (silentaim.contains("enabled")) globals::silentaim::enabled = silentaim["enabled"].get<bool>();
                                if (silentaim.contains("disableoutoffov")) globals::silentaim::disableoutoffov = silentaim["disableoutoffov"].get<bool>();
                                if (silentaim.contains("prediction")) globals::silentaim::prediction = silentaim["prediction"].get<bool>();
                                if (silentaim.contains("aimpart")) globals::silentaim::aimpart = silentaim["aimpart"].get<int>();
                                if (silentaim.contains("drawfov")) globals::silentaim::drawfov = silentaim["drawfov"].get<bool>();
                                if (silentaim.contains("filledfov")) globals::silentaim::filledfov = silentaim["filledfov"].get<bool>();
                                if (silentaim.contains("fov")) globals::silentaim::fov = silentaim["fov"].get<int>();
                                if (silentaim.contains("predx")) globals::silentaim::predx = silentaim["predx"].get<int>();
                                if (silentaim.contains("predy")) globals::silentaim::predy = silentaim["predy"].get<int>();
                            }

                            // Movement settings
                            if (config.contains("movement")) {
                                auto& movement = config["movement"];
                                if (movement.contains("cframe")) globals::movement::cframe = movement["cframe"].get<bool>();
                                if (movement.contains("cspeed")) globals::movement::cspeed = movement["cspeed"].get<float>();
                                if (movement.contains("caimbotkey")) globals::movement::caimbotkey = movement["caimbotkey"].get<int>();
                                if (movement.contains("ctogglekey")) globals::movement::ctogglekey = movement["ctogglekey"].get<bool>();
                            }

                            ImGui::OpenPopup(_("Config Imported"));
                        }
                        catch (const json::exception& e)
                        {
                            ImGui::OpenPopup(_("Import Error"));
                        }
                    }
                    else
                    {
                        ImGui::OpenPopup(_("Import Error"));
                    }
                }

                if (ImGui::BeginPopup(_("Config Imported")))
                {
                    ImGui::Text(_("Configuration successfully imported!"));
                    ImGui::EndPopup();
                }

                if (ImGui::BeginPopup(_("Import Error")))
                {
                    ImGui::Text(_("Failed to import config. Invalid JSON format."));
                    ImGui::EndPopup();
                }

                ImGui::Separator();
                ImGui::Text(_("Menu key"));
                ImGui::SameLine();
                Hotkey(&globals::menukey, ImVec2(50, 15), 64);
                ImGui::Checkbox("StreamProof", &globals::streamproof);

                ImGui::EndChild();
            }   


            ImGui::EndChild();
            ImGui::EndChild();
            ImGui::GetBackgroundDrawList()->AddShadowRect(ImGui::GetWindowPos(), ImGui::GetWindowPos() + ImGui::GetWindowSize(), ImColor(checkmark_color), 100.0f, { 0,0 });
            ImGui::End();
            if (globals::esp::explorer)
            {
                style->Colors[ImGuiCol_Border] = VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_CheckMark));
                ImGui::SetNextWindowSizeConstraints({ 350,450 }, { FLT_MAX, FLT_MAX });
                ImGui::Begin("##dex", nullptr, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoTitleBar);
                style->Colors[ImGuiCol_Border] = ColorFromFloat(Border);
                ImVec4 color = ImGui::GetStyleColorVec4(ImGuiCol_WindowBg);
                ImVec4 darker;
                darker.x = (color.x - 0.04f < 0.0f) ? 0.0f : color.x - 0.04f;
                darker.y = (color.y - 0.04f < 0.0f) ? 0.0f : color.y - 0.04f;
                darker.z = (color.z - 0.04f < 0.0f) ? 0.0f : color.z - 0.04f;
                darker.w = color.w;
                ImGui::GetWindowDrawList()->AddRectFilledMultiColor(
                    ImGui::GetWindowPos(),
                    ImVec2(ImGui::GetWindowPos().x + ImGui::GetWindowSize().x, ImGui::GetWindowPos().y + 30),
                    ImColor(darker),      // Bottom-right
                    ImColor(darker),
                    VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_WindowBg)),         // Top-left
                    VecToColor(ImGui::GetStyleColorVec4(ImGuiCol_WindowBg))
                );

                style->FramePadding = { 1,1 };

                ImGui::Text("Explorer");
                ImGui::BeginChild("##MAIN", ImGui::GetContentRegionAvail(), true);
                style->Colors[ImGuiCol_ChildBg] = ColorFromFloat(WindowBG);
                ImGui::BeginChild("##MAIN2", ImGui::GetContentRegionAvail(), true);
                style->Colors[ImGuiCol_ChildBg] = ColorFromFloat(Child);
                hacks::explorer::render();
                ImGui::EndChild();
                ImGui::EndChild();
                ImGui::GetBackgroundDrawList()->AddShadowRect(ImGui::GetWindowPos(), ImGui::GetWindowPos() + ImGui::GetWindowSize(), ImColor(checkmark_color), 100.0f, { 0,0 });
                ImGui::End();
            }
        }
        }
        if (draw)
        {
            SetWindowLong(hwnd, GWL_EXSTYLE, WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TOOLWINDOW);
        }
        else
        {
            SetWindowLong(hwnd, GWL_EXSTYLE, WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_TOOLWINDOW);
        }
        if (globals::streamproof)
        {
            SetWindowDisplayAffinity(hwnd, WDA_EXCLUDEFROMCAPTURE);
        }
        else
        {
            SetWindowDisplayAffinity(hwnd, WDA_NONE);
        }
        // Rendering
        ImGui::Render();
        const float clear_color_with_alpha[4] = { clear_color.x * clear_color.w, clear_color.y * clear_color.w, clear_color.z * clear_color.w, clear_color.w };
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clear_color_with_alpha);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        // Present
        HRESULT hr = g_pSwapChain->Present(0, 0);
        
        g_SwapChainOccluded = (hr == DXGI_STATUS_OCCLUDED);
    }

    // Cleanup
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    ::DestroyWindow(hwnd);
    ::UnregisterClassW(wc.lpszClassName, wc.hInstance);

    exit(0) ;
}



// Helper functions

bool CreateDeviceD3D(HWND hWnd)
{
    // Setup swap chain
    DXGI_SWAP_CHAIN_DESC sd;
    ZeroMemory(&sd, sizeof(sd));
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT createDeviceFlags = 0;
    //createDeviceFlags |= D3D11_CREATE_DEVICE_DEBUG;
    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0, };
    HRESULT res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res == DXGI_ERROR_UNSUPPORTED) // Try high-performance WARP software driver if hardware is not available.
        res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res != S_OK)
        return false;

    CreateRenderTarget();
    return true;
}

void CleanupDeviceD3D()
{
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = nullptr; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = nullptr; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
}

void CreateRenderTarget()
{
    ID3D11Texture2D* pBackBuffer;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &g_mainRenderTargetView);
    pBackBuffer->Release();
}

void CleanupRenderTarget()
{
    if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = nullptr; }
}

// Forward declare message handler from imgui_impl_win32.cpp
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// Win32 message handler
// You can read the io.WantCaptureMouse, io.WantCaptureKeyboard flags to tell if dear imgui wants to use your inputs.
// - When io.WantCaptureMouse is true, do not dispatch mouse input data to your main application, or clear/overwrite your copy of the mouse data.
// - When io.WantCaptureKeyboard is true, do not dispatch keyboard input data to your main application, or clear/overwrite your copy of the keyboard data.
// Generally you may always pass all inputs to dear imgui, and hide them from your application based on those two flags.
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg)
    {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED)
            return 0;
        g_ResizeWidth = (UINT)LOWORD(lParam); // Queue resize
        g_ResizeHeight = (UINT)HIWORD(lParam);
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU) // Disable ALT application menu
            return 0;
        break;
    case WM_DESTROY:
        ::PostQuitMessage(0);
        return 0;
    }
    return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}
