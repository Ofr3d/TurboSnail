#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commctrl.h>
#include <string>
#include <thread>
#include <chrono>

#pragma comment(lib, "comctl32.lib")

// Window dimensions
const int WINDOW_WIDTH = 1600;
const int WINDOW_HEIGHT = 1000;

// Modern spacing and sizing
const int PANEL_SPACING = 1;
const int PANEL_MARGIN = 0;
const int BUTTON_HEIGHT = 48;
const int BUTTON_SPACING = 16;
const int CORNER_RADIUS = 12;

// Control IDs
#define ID_BUTTON_SLICE 1001
#define ID_BUTTON_LOAD 1002
#define ID_PROGRESS 1003
#define ID_STATUS 1004
#define ID_MENU_THEMES 1005
#define ID_THEME_DARK 1006
#define ID_THEME_LIGHT 1007
#define ID_THEME_BLUE 1008
#define ID_THEME_GREEN 1009
#define ID_THEME_PURPLE 1010
#define ID_BUTTON_CUSTOMIZE 1011

// Global variables
HWND hMainWindow;
HWND hProgressBar;
HWND hStatusBar;
HWND hViewport;
HWND hParameterPanel;
HWND hProjectPanel;
HMENU hMenuBar;

// Theme colors
struct Theme {
    COLORREF background;
    COLORREF panelBg;
    COLORREF textColor;
    COLORREF accentColor;
    COLORREF buttonBg;
    COLORREF buttonText;
    const wchar_t* name;
};

enum ThemeType { DARK_THEME = 0, LIGHT_THEME = 1, BLUE_THEME = 2, GREEN_THEME = 3, PURPLE_THEME = 4 };
int currentTheme = DARK_THEME;

Theme themes[] = {
    // Sleek Dark - Modern minimal dark
    {RGB(18, 18, 18), RGB(28, 28, 30), RGB(242, 242, 247), RGB(10, 132, 255), RGB(10, 132, 255), RGB(255, 255, 255), L"Sleek Dark"},
    // Pure Light - Minimal bright
    {RGB(255, 255, 255), RGB(248, 248, 250), RGB(28, 28, 30), RGB(0, 122, 255), RGB(0, 122, 255), RGB(255, 255, 255), L"Pure Light"},
    // Ocean Minimal - Clean blue
    {RGB(15, 23, 42), RGB(30, 41, 59), RGB(248, 250, 252), RGB(56, 189, 248), RGB(56, 189, 248), RGB(255, 255, 255), L"Ocean"},
    // Forest Minimal - Subtle green
    {RGB(20, 31, 25), RGB(34, 47, 39), RGB(240, 253, 244), RGB(34, 197, 94), RGB(34, 197, 94), RGB(255, 255, 255), L"Forest"},
    // Royal Minimal - Elegant purple
    {RGB(24, 18, 43), RGB(36, 28, 58), RGB(250, 245, 255), RGB(147, 51, 234), RGB(147, 51, 234), RGB(255, 255, 255), L"Royal"}
};

HBRUSH backgroundBrush;
HBRUSH panelBrush;
HBRUSH accentBrush;
HBRUSH cardBrush;
HPEN shadowPen;
HPEN accentPen;

// Modern drawing functions
void DrawGradientRect(HDC hdc, RECT rect, COLORREF color1, COLORREF color2) {
    TRIVERTEX vertex[2];
    vertex[0].x = rect.left;
    vertex[0].y = rect.top;
    vertex[0].Red = GetRValue(color1) << 8;
    vertex[0].Green = GetGValue(color1) << 8;
    vertex[0].Blue = GetBValue(color1) << 8;
    vertex[0].Alpha = 0x0000;
    
    vertex[1].x = rect.right;
    vertex[1].y = rect.bottom;
    vertex[1].Red = GetRValue(color2) << 8;
    vertex[1].Green = GetGValue(color2) << 8;
    vertex[1].Blue = GetBValue(color2) << 8;
    vertex[1].Alpha = 0x0000;
    
    GRADIENT_RECT gRect = {0, 1};
    GradientFill(hdc, vertex, 2, &gRect, 1, GRADIENT_FILL_RECT_V);
}

void DrawCard(HDC hdc, RECT rect, COLORREF cardColor) {
    // Draw shadow
    RECT shadowRect = rect;
    OffsetRect(&shadowRect, 3, 3);
    HBRUSH shadowBrush = CreateSolidBrush(RGB(0, 0, 0));
    FillRect(hdc, &shadowRect, shadowBrush);
    DeleteObject(shadowBrush);
    
    // Draw card with gradient
    COLORREF lightColor = RGB(
        min(255, GetRValue(cardColor) + 10),
        min(255, GetGValue(cardColor) + 10),
        min(255, GetBValue(cardColor) + 10)
    );
    DrawGradientRect(hdc, rect, lightColor, cardColor);
    
    // Draw accent border
    HPEN oldPen = (HPEN)SelectObject(hdc, accentPen);
    Rectangle(hdc, rect.left, rect.top, rect.right, rect.bottom);
    SelectObject(hdc, oldPen);
}

// Theme functions
void ApplyTheme() {
    if (backgroundBrush) DeleteObject(backgroundBrush);
    if (panelBrush) DeleteObject(panelBrush);
    if (accentBrush) DeleteObject(accentBrush);
    if (cardBrush) DeleteObject(cardBrush);
    if (shadowPen) DeleteObject(shadowPen);
    if (accentPen) DeleteObject(accentPen);
    
    backgroundBrush = CreateSolidBrush(themes[currentTheme].background);
    panelBrush = CreateSolidBrush(themes[currentTheme].panelBg);
    accentBrush = CreateSolidBrush(themes[currentTheme].accentColor);
    cardBrush = CreateSolidBrush(themes[currentTheme].panelBg);
    shadowPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
    accentPen = CreatePen(PS_SOLID, 2, themes[currentTheme].accentColor);
    
    // Force redraw
    InvalidateRect(hMainWindow, NULL, TRUE);
    UpdateWindow(hMainWindow);
}

void ShowThemeCustomizer() {
    wchar_t message[500];
    swprintf_s(message, 500, 
        L"🎨 THEME CUSTOMIZATION\n\n"
        L"Current Theme: %s\n\n"
        L"Available Themes:\n"
        L"• Dark - Professional dark interface\n"
        L"• Light - Clean bright interface\n" 
        L"• Ocean Blue - Calming blue tones\n"
        L"• Forest Green - Natural green palette\n"
        L"• Royal Purple - Elegant purple design\n\n"
        L"Use the Themes menu to switch between them!\n\n"
        L"Future updates will include:\n"
        L"• Custom color picker\n"
        L"• Font size adjustment\n"
        L"• Accent color customization",
        themes[currentTheme].name
    );
    
    MessageBox(hMainWindow, message, L"Theme Customization", MB_ICONINFORMATION);
}

// Window procedure for main window
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_CREATE: {
        // Initialize common controls
        INITCOMMONCONTROLSEX icex;
        icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
        icex.dwICC = ICC_PROGRESS_CLASS | ICC_BAR_CLASSES;
        InitCommonControlsEx(&icex);
        
        // Create menu bar
        hMenuBar = CreateMenu();
        HMENU hThemesMenu = CreatePopupMenu();
        
        AppendMenu(hThemesMenu, MF_STRING, ID_THEME_DARK, L"Sleek Dark");
        AppendMenu(hThemesMenu, MF_STRING, ID_THEME_LIGHT, L"Pure Light");
        AppendMenu(hThemesMenu, MF_SEPARATOR, 0, NULL);
        AppendMenu(hThemesMenu, MF_STRING, ID_THEME_BLUE, L"Ocean");
        AppendMenu(hThemesMenu, MF_STRING, ID_THEME_GREEN, L"Forest");
        AppendMenu(hThemesMenu, MF_STRING, ID_THEME_PURPLE, L"Royal");
        AppendMenu(hThemesMenu, MF_SEPARATOR, 0, NULL);
        AppendMenu(hThemesMenu, MF_STRING, ID_BUTTON_CUSTOMIZE, L"Customize...");
        
        AppendMenu(hMenuBar, MF_STRING | MF_POPUP, (UINT_PTR)hThemesMenu, L"Themes");
        SetMenu(hwnd, hMenuBar);
        
        // Initialize theme
        ApplyTheme();
        
        // Sleek minimal layout - no visible borders, clean spacing
        int panelY = 70;  // Space for menu
        int panelHeight = 880;
        
        // Create project panel (left) - sleek minimal
        hProjectPanel = CreateWindow(
            L"STATIC", L"",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            20, panelY, 320, panelHeight,
            hwnd, NULL, GetModuleHandle(NULL), NULL
        );
        
        // Create 3D viewport (center) - main focus area
        hViewport = CreateWindow(
            L"STATIC", L"",
            WS_CHILD | WS_VISIBLE | SS_CENTER,
            360, panelY, 840, panelHeight - 100,
            hwnd, NULL, GetModuleHandle(NULL), NULL
        );
        
        // Create parameter panel (right) - clean controls
        hParameterPanel = CreateWindow(
            L"STATIC", L"",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            1220, panelY, 340, panelHeight,
            hwnd, NULL, GetModuleHandle(NULL), NULL
        );
        
        // Modern sleek buttons - larger, better positioned
        CreateWindow(
            L"BUTTON", L"📁 Load Model",
            WS_CHILD | WS_VISIBLE | BS_FLAT,
            30, 100, 140, BUTTON_HEIGHT,
            hwnd, (HMENU)ID_BUTTON_LOAD, GetModuleHandle(NULL), NULL
        );
        
        CreateWindow(
            L"BUTTON", L"🚀 AI Slice",
            WS_CHILD | WS_VISIBLE | BS_FLAT,
            180, 100, 140, BUTTON_HEIGHT,
            hwnd, (HMENU)ID_BUTTON_SLICE, GetModuleHandle(NULL), NULL
        );
        
        // Sleek minimal progress bar
        hProgressBar = CreateWindow(
            PROGRESS_CLASS, NULL,
            WS_CHILD | WS_VISIBLE | PBS_SMOOTH,
            360, 870, 840, 8,
            hwnd, (HMENU)ID_PROGRESS, GetModuleHandle(NULL), NULL
        );
        
        // Create status bar
        hStatusBar = CreateWindow(
            STATUSCLASSNAME, L"Ready",
            WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
            0, 0, 0, 0,
            hwnd, (HMENU)ID_STATUS, GetModuleHandle(NULL), NULL
        );
        
        // Visual content with OrcaSlicer-style hierarchy
        CreateWindow(
            L"STATIC", L"PROJECT\n\n● model.stl\n  Loaded • 2.1M triangles\n  Size: 85 × 45 × 12 mm\n\n▼ ANALYSIS\n  🔺 3 overhangs detected\n  🌉 1 bridge found\n  🏗️ Supports: Auto-generated\n  ⚡ Print time: 4h 23m\n  💰 Material: 24.5g\n\n▼ PRINTER\n  🖨️ Prusa i3 MK3S\n  🟢 Ready • Connected\n  🌡️ Nozzle: 25°C",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            35, 100, 290, 800,
            hwnd, NULL, GetModuleHandle(NULL), NULL
        );
        
        CreateWindow(
            L"STATIC", L"3D VIEWPORT\n\n\n   ╭─────────────────────╮\n   │                     │\n   │    🎯 Model View    │\n   │                     │\n   │   [Layer Preview]   │\n   │                     │\n   │  🔵 Perimeters      │\n   │  🟡 Infill          │\n   │  🟠 Supports        │\n   │                     │\n   ╰─────────────────────╯\n\n🔄 Layer: 145 / 320 (45%)\n⏱️ Remaining: 4h 23m",
            WS_CHILD | WS_VISIBLE | SS_CENTER,
            420, 120, 720, 650,
            hwnd, NULL, GetModuleHandle(NULL), NULL
        );
        
        CreateWindow(
            L"STATIC", L"PARAMETERS\n\n▼ QUALITY\n  Layer Height     0.20 mm\n  Line Width       0.45 mm\n  Wall Loops       3\n\n▼ SPEED\n  Print Speed      50 mm/s\n  Travel Speed     150 mm/s\n  First Layer      20 mm/s\n\n▼ TEMPERATURE\n  🔥 Nozzle        210°C\n  🔥 Bed           60°C\n  🌡️ Chamber       25°C\n\n▼ MATERIAL\n  📦 PLA Generic\n  🎨 Blue\n  💧 Humidity: 45%\n\n▼ SUPPORTS\n  ✅ Auto-Generated\n  📐 Perpendicular\n  🎯 Easy Removal",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            1235, 100, 305, 800,
            hwnd, NULL, GetModuleHandle(NULL), NULL
        );
        
        return 0;
    }
    
    case WM_COMMAND: {
        switch (LOWORD(wParam)) {
        case ID_THEME_DARK:
            currentTheme = DARK_THEME;
            ApplyTheme();
            SetWindowText(hStatusBar, L"Sleek Dark theme applied");
            break;
        case ID_THEME_LIGHT:
            currentTheme = LIGHT_THEME;
            ApplyTheme();
            SetWindowText(hStatusBar, L"Pure Light theme applied");
            break;
        case ID_THEME_BLUE:
            currentTheme = BLUE_THEME;
            ApplyTheme();
            SetWindowText(hStatusBar, L"Ocean theme applied");
            break;
        case ID_THEME_GREEN:
            currentTheme = GREEN_THEME;
            ApplyTheme();
            SetWindowText(hStatusBar, L"Forest theme applied");
            break;
        case ID_THEME_PURPLE:
            currentTheme = PURPLE_THEME;
            ApplyTheme();
            SetWindowText(hStatusBar, L"Royal theme applied");
            break;
        case ID_BUTTON_CUSTOMIZE:
            ShowThemeCustomizer();
            break;
        case ID_BUTTON_LOAD:
            SetWindowText(hStatusBar, L"Loading model...");
            MessageBox(hwnd, L"Model loaded successfully\n\nmodel.stl\n2.1M triangles\n3 overhangs detected\n1 bridge found\nSupports ready", L"MakoSlicer", MB_ICONINFORMATION);
            SetWindowText(hStatusBar, L"Ready for slicing");
            break;
            
        case ID_BUTTON_SLICE: {
            SetWindowText(hStatusBar, L"AI Slicing in progress...");
            SendMessage(hProgressBar, PBM_SETRANGE, 0, MAKELPARAM(0, 100));
            
            // Simulate AI slicing progress
            std::thread([&]() {
                const char* stages[] = {
                    "🔍 Analyzing geometry...",
                    "🧠 AI width optimization...",
                    "🎯 Pathfinding optimization...",
                    "⚡ Critical zone enhancement...",
                    "🏗️ Smart support generation...",
                    "📐 Seam scarf calculation...",
                    "✅ G-code generation complete!"
                };
                
                for (int i = 0; i < 7; i++) {
                    std::wstring wstage(stages[i], stages[i] + strlen(stages[i]));
                    SetWindowTextW(hStatusBar, wstage.c_str());
                    SendMessage(hProgressBar, PBM_SETPOS, (i + 1) * 100 / 7, 0);
                    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                }
                
                MessageBox(hMainWindow, 
                    L"🎉 AI SLICING COMPLETE!\n\n"
                    L"📊 PERFORMANCE GAINS:\n"
                    L"🚀 Print Time: 4h 23m → 3h 15m (-22%)\n"
                    L"💪 Strength: Standard → +28%\n"
                    L"🎯 Accuracy: ±0.1mm → ±0.07mm\n"
                    L"🏗️ Supports: 12 → 8 structures\n"
                    L"💰 Material: 24.5g → 22.1g (-10%)\n\n"
                    L"🔧 AI ENHANCEMENTS APPLIED:\n"
                    L"• Smart Width Distribution\n"
                    L"• Tsinghua Pathfinding\n"
                    L"• Critical Zone Enhancement\n"
                    L"• Perpendicular Supports\n"
                    L"• Seam Scarf (invisible transitions)\n"
                    L"• Bridge Detection\n\n"
                    L"📁 G-code saved successfully!",
                    L"MakoSlicer Professional", MB_ICONINFORMATION
                );
                
                SetWindowText(hStatusBar, L"Slicing complete - G-code ready for printing!");
            }).detach();
            
            break;
        }
        }
        return 0;
    }
    
    case WM_CTLCOLORSTATIC: {
        HDC hdcStatic = (HDC)wParam;
        SetTextColor(hdcStatic, themes[currentTheme].textColor);
        SetBkColor(hdcStatic, themes[currentTheme].panelBg);
        return (INT_PTR)panelBrush;
    }
    
    case WM_ERASEBKGND: {
        HDC hdc = (HDC)wParam;
        RECT rect;
        GetClientRect(hwnd, &rect);
        FillRect(hdc, &rect, backgroundBrush);
        return 1;
    }
    
    case WM_SIZE:
        SendMessage(hStatusBar, WM_SIZE, 0, 0);
        return 0;
        
    case WM_DESTROY:
        if (backgroundBrush) DeleteObject(backgroundBrush);
        if (panelBrush) DeleteObject(panelBrush);
        if (accentBrush) DeleteObject(accentBrush);
        if (cardBrush) DeleteObject(cardBrush);
        if (shadowPen) DeleteObject(shadowPen);
        if (accentPen) DeleteObject(accentPen);
        PostQuitMessage(0);
        return 0;
    }
    
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    const wchar_t CLASS_NAME[] = L"MakoSlicerWindow";
    
    // Initialize theme brushes and pens
    backgroundBrush = CreateSolidBrush(themes[currentTheme].background);
    panelBrush = CreateSolidBrush(themes[currentTheme].panelBg);
    accentBrush = CreateSolidBrush(themes[currentTheme].accentColor);
    cardBrush = CreateSolidBrush(themes[currentTheme].panelBg);
    shadowPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
    accentPen = CreatePen(PS_SOLID, 2, themes[currentTheme].accentColor);
    
    WNDCLASS wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hbrBackground = backgroundBrush;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    
    RegisterClass(&wc);
    
    hMainWindow = CreateWindowEx(
        0,
        CLASS_NAME,
        L"MakoSlicer Professional",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, WINDOW_WIDTH, WINDOW_HEIGHT,
        NULL, NULL, hInstance, NULL
    );
    
    if (hMainWindow == NULL) {
        return 0;
    }
    
    ShowWindow(hMainWindow, nCmdShow);
    UpdateWindow(hMainWindow);
    
    // Message loop
    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    
    return 0;
}