#include <windows.h>
#include <iostream>
#include <string>

// Simple test to see if we can create a basic window
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // Show a simple message box first to test
    int result = MessageBoxA(NULL, 
        "TurboSnail Launcher Test\n\nClick OK to open the main launcher window.", 
        "🐌 TurboSnail Launcher", 
        MB_OK | MB_ICONINFORMATION);
    
    if (result != IDOK) {
        return 0;
    }
    
    // Simple window class
    const char* className = "SimpleTurboSnailLauncher";
    
    WNDCLASSA wc = {};
    wc.lpfnWndProc = DefWindowProcA;
    wc.hInstance = hInstance;
    wc.lpszClassName = className;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    
    if (!RegisterClassA(&wc)) {
        MessageBoxA(NULL, "Failed to register window class", "Error", MB_OK);
        return -1;
    }
    
    HWND hwnd = CreateWindowA(
        className,
        "🐌 TurboSnail Simple Launcher",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        400, 300,
        NULL, NULL, hInstance, NULL
    );
    
    if (!hwnd) {
        MessageBoxA(NULL, "Failed to create window", "Error", MB_OK);
        return -1;
    }
    
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);
    
    // Simple message loop
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    
    return static_cast<int>(msg.wParam);
}