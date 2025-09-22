// Ultra simple window test - no D3D, just basic Windows
#include <windows.h>
#include <iostream>

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        // Fill window with red
        RECT rect;
        GetClientRect(hwnd, &rect);
        HBRUSH brush = CreateSolidBrush(RGB(255, 0, 0));
        FillRect(hdc, &rect, brush);
        DeleteObject(brush);

        // Draw white text
        SetTextColor(hdc, RGB(255, 255, 255));
        SetBkMode(hdc, TRANSPARENT);
        TextOut(hdc, 10, 10, L"HELLO WORLD!", 12);

        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            DestroyWindow(hwnd);
        }
        return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // Show console for debugging
    AllocConsole();
    freopen("CONOUT$", "w", stdout);
    std::cout << "Starting Simple Window Test..." << std::endl;

    // Register window class
    WNDCLASS wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"SimpleWindowTest";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    if (!RegisterClass(&wc)) {
        std::cout << "Failed to register window class: " << GetLastError() << std::endl;
        return 1;
    }
    std::cout << "Window class registered successfully" << std::endl;

    // Create window
    HWND hwnd = CreateWindow(
        wc.lpszClassName,
        L"Simple Window Test - Should be RED with WHITE text",
        WS_OVERLAPPEDWINDOW,
        100, 100, 800, 600,
        nullptr, nullptr, hInstance, nullptr
    );

    if (!hwnd) {
        std::cout << "Failed to create window: " << GetLastError() << std::endl;
        return 1;
    }
    std::cout << "Window created successfully" << std::endl;

    // Show and update window
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);
    std::cout << "Window shown and updated" << std::endl;

    // Force a paint message
    InvalidateRect(hwnd, nullptr, TRUE);
    UpdateWindow(hwnd);

    // Main loop
    MSG msg = {};
    int counter = 0;
    while (msg.message != WM_QUIT) {
        if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        } else {
            // Every 60 frames, print status
            if (counter++ % 60 == 0) {
                std::cout << "Main loop running... frame " << counter << std::endl;
                // Force repaint
                InvalidateRect(hwnd, nullptr, TRUE);
                UpdateWindow(hwnd);
            }
            Sleep(16); // ~60 FPS
        }
    }

    std::cout << "Window closed" << std::endl;
    return 0;
}