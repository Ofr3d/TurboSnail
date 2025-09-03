#include <windows.h>
#include <commctrl.h>
#include <string>
#include <vector>
#include <shellapi.h>
#include <shlobj.h>
#include <filesystem>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")

// Resource IDs
#define IDC_CONSOLE_GUI_BTN     101
#define IDC_COMMAND_LINE_BTN    102
#define IDC_FILE_BROWSE_BTN     103
#define IDC_FILE_PATH_EDIT      104
#define IDC_OUTPUT_PATH_EDIT    105
#define IDC_OUTPUT_BROWSE_BTN   106
#define IDC_VERBOSE_CHECK       107
#define IDC_GPU_CHECK           108
#define IDC_LAUNCH_BTN          109
#define IDC_STATUS_TEXT         110

// Window dimensions
const int WINDOW_WIDTH = 600;
const int WINDOW_HEIGHT = 500;

class TurboSnailLauncher {
private:
    HWND hwnd;
    HWND hFilePathEdit;
    HWND hOutputPathEdit;
    HWND hVerboseCheck;
    HWND hGpuCheck;
    HWND hStatusText;
    std::string executablePath;
    
public:
    TurboSnailLauncher() {
        // Get the directory where this launcher is located
        char buffer[MAX_PATH];
        GetModuleFileNameA(NULL, buffer, MAX_PATH);
        std::filesystem::path launcherPath(buffer);
        auto parentDir = launcherPath.parent_path().parent_path(); // Go up to project root
        executablePath = (parentDir / "build" / "Release").string();
    }
    
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
        TurboSnailLauncher* launcher = reinterpret_cast<TurboSnailLauncher*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
        
        switch (uMsg) {
            case WM_CREATE: {
                CREATESTRUCT* cs = reinterpret_cast<CREATESTRUCT*>(lParam);
                launcher = reinterpret_cast<TurboSnailLauncher*>(cs->lpCreateParams);
                SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(launcher));
                launcher->CreateControls(hwnd);
                return 0;
            }
            
            case WM_COMMAND:
                if (launcher) {
                    launcher->HandleCommand(LOWORD(wParam));
                }
                return 0;
                
            case WM_DESTROY:
                PostQuitMessage(0);
                return 0;
                
            default:
                return DefWindowProc(hwnd, uMsg, wParam, lParam);
        }
    }
    
    void CreateControls(HWND parent) {
        hwnd = parent;
        
        // Title
        CreateWindowA("STATIC", "🐌 Turbo Snail Slicer Launcher", 
            WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 20, 560, 30, parent, NULL, GetModuleHandle(NULL), NULL);
        
        // GUI Launch Buttons
        CreateWindowA("BUTTON", "🎮 Launch Console GUI", 
            WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
            50, 70, 200, 35, parent, (HMENU)IDC_CONSOLE_GUI_BTN, GetModuleHandle(NULL), NULL);
            
        CreateWindowA("BUTTON", "⚡ Command Line Interface", 
            WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
            350, 70, 200, 35, parent, (HMENU)IDC_COMMAND_LINE_BTN, GetModuleHandle(NULL), NULL);
        
        // File selection
        CreateWindowA("STATIC", "Input File:", 
            WS_VISIBLE | WS_CHILD,
            50, 130, 80, 20, parent, NULL, GetModuleHandle(NULL), NULL);
            
        hFilePathEdit = CreateWindowA("EDIT", "", 
            WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
            50, 150, 400, 25, parent, (HMENU)IDC_FILE_PATH_EDIT, GetModuleHandle(NULL), NULL);
            
        CreateWindowA("BUTTON", "📁 Browse", 
            WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
            460, 150, 90, 25, parent, (HMENU)IDC_FILE_BROWSE_BTN, GetModuleHandle(NULL), NULL);
        
        // Output selection
        CreateWindowA("STATIC", "Output File:", 
            WS_VISIBLE | WS_CHILD,
            50, 190, 80, 20, parent, NULL, GetModuleHandle(NULL), NULL);
            
        hOutputPathEdit = CreateWindowA("EDIT", "", 
            WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
            50, 210, 400, 25, parent, (HMENU)IDC_OUTPUT_PATH_EDIT, GetModuleHandle(NULL), NULL);
            
        CreateWindowA("BUTTON", "💾 Browse", 
            WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
            460, 210, 90, 25, parent, (HMENU)IDC_OUTPUT_BROWSE_BTN, GetModuleHandle(NULL), NULL);
        
        // Options
        hVerboseCheck = CreateWindowA("BUTTON", "Verbose Output", 
            WS_VISIBLE | WS_CHILD | BS_AUTOCHECKBOX,
            50, 250, 150, 25, parent, (HMENU)IDC_VERBOSE_CHECK, GetModuleHandle(NULL), NULL);
            
        hGpuCheck = CreateWindowA("BUTTON", "Use GPU Acceleration", 
            WS_VISIBLE | WS_CHILD | BS_AUTOCHECKBOX,
            220, 250, 180, 25, parent, (HMENU)IDC_GPU_CHECK, GetModuleHandle(NULL), NULL);
        
        // Launch button
        CreateWindowA("BUTTON", "🚀 Launch TurboSnail Slicer", 
            WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
            200, 290, 200, 40, parent, (HMENU)IDC_LAUNCH_BTN, GetModuleHandle(NULL), NULL);
        
        // Status area
        CreateWindowA("STATIC", "Status:", 
            WS_VISIBLE | WS_CHILD,
            50, 350, 50, 20, parent, NULL, GetModuleHandle(NULL), NULL);
            
        hStatusText = CreateWindowA("EDIT", "Ready to launch TurboSnail...", 
            WS_VISIBLE | WS_CHILD | WS_BORDER | ES_MULTILINE | ES_READONLY | WS_VSCROLL,
            50, 370, 500, 80, parent, (HMENU)IDC_STATUS_TEXT, GetModuleHandle(NULL), NULL);
    }
    
    void HandleCommand(int commandId) {
        switch (commandId) {
            case IDC_CONSOLE_GUI_BTN:
                LaunchConsoleGUI();
                break;
                
            case IDC_COMMAND_LINE_BTN:
                LaunchCommandLine();
                break;
                
            case IDC_FILE_BROWSE_BTN:
                BrowseInputFile();
                break;
                
            case IDC_OUTPUT_BROWSE_BTN:
                BrowseOutputFile();
                break;
                
            case IDC_LAUNCH_BTN:
                LaunchWithParameters();
                break;
        }
    }
    
    void LaunchConsoleGUI() {
        SetStatus("Launching Console GUI...");
        std::string command = "\"" + executablePath + "\\turbo-snail-console-gui.exe\"";
        
        STARTUPINFOA si = {0};
        PROCESS_INFORMATION pi = {0};
        si.cb = sizeof(si);
        
        if (CreateProcessA(NULL, const_cast<char*>(command.c_str()), 
                          NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
            SetStatus("Console GUI launched successfully!");
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
        } else {
            SetStatus("Failed to launch Console GUI. Check if turbo-snail-console-gui.exe exists.");
        }
    }
    
    void LaunchCommandLine() {
        SetStatus("Opening command line interface...");
        std::string command = "cmd /k \"cd /d \"" + executablePath + "\" && echo TurboSnail Command Line Interface && echo Type: turbo-snail.exe --help for options\"";
        
        STARTUPINFOA si = {0};
        PROCESS_INFORMATION pi = {0};
        si.cb = sizeof(si);
        
        if (CreateProcessA(NULL, const_cast<char*>(command.c_str()), 
                          NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
            SetStatus("Command line opened successfully!");
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
        } else {
            SetStatus("Failed to open command line.");
        }
    }
    
    void BrowseInputFile() {
        OPENFILENAMEA ofn = {0};
        char fileName[MAX_PATH] = {0};
        
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hwnd;
        ofn.lpstrFile = fileName;
        ofn.nMaxFile = MAX_PATH;
        ofn.lpstrFilter = "3D Model Files\0*.stl;*.obj;*.3mf;*.step;*.ply\0STL Files\0*.stl\0OBJ Files\0*.obj\0All Files\0*.*\0";
        ofn.nFilterIndex = 1;
        ofn.lpstrTitle = "Select Input 3D Model";
        ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
        
        if (GetOpenFileNameA(&ofn)) {
            SetWindowTextA(hFilePathEdit, fileName);
            
            // Auto-generate output filename
            std::string input(fileName);
            size_t lastDot = input.find_last_of('.');
            std::string output = input.substr(0, lastDot) + ".gcode";
            SetWindowTextA(hOutputPathEdit, output.c_str());
        }
    }
    
    void BrowseOutputFile() {
        OPENFILENAMEA ofn = {0};
        char fileName[MAX_PATH] = {0};
        
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hwnd;
        ofn.lpstrFile = fileName;
        ofn.nMaxFile = MAX_PATH;
        ofn.lpstrFilter = "G-code Files\0*.gcode\0All Files\0*.*\0";
        ofn.nFilterIndex = 1;
        ofn.lpstrTitle = "Save G-code As";
        ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT;
        
        if (GetSaveFileNameA(&ofn)) {
            SetWindowTextA(hOutputPathEdit, fileName);
        }
    }
    
    void LaunchWithParameters() {
        char inputFile[MAX_PATH];
        char outputFile[MAX_PATH];
        
        GetWindowTextA(hFilePathEdit, inputFile, MAX_PATH);
        GetWindowTextA(hOutputPathEdit, outputFile, MAX_PATH);
        
        if (strlen(inputFile) == 0) {
            SetStatus("Please select an input file first!");
            return;
        }
        
        if (strlen(outputFile) == 0) {
            SetStatus("Please specify an output file!");
            return;
        }
        
        std::string command = "\"" + executablePath + "\\turbo-snail.exe\" \"" + 
                             std::string(inputFile) + "\" -o \"" + std::string(outputFile) + "\"";
        
        // Add options
        if (SendMessage(hVerboseCheck, BM_GETCHECK, 0, 0) == BST_CHECKED) {
            command += " -v";
        }
        
        if (SendMessage(hGpuCheck, BM_GETCHECK, 0, 0) == BST_CHECKED) {
            command += " --gpu";
        }
        
        SetStatus("Launching TurboSnail with parameters...\nCommand: " + command);
        
        STARTUPINFOA si = {0};
        PROCESS_INFORMATION pi = {0};
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_SHOW;
        
        if (CreateProcessA(NULL, const_cast<char*>(command.c_str()), 
                          NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi)) {
            SetStatus("TurboSnail launched successfully!\nProcessing: " + std::string(inputFile));
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
        } else {
            SetStatus("Failed to launch TurboSnail. Check if turbo-snail.exe exists and input file is valid.");
        }
    }
    
    void SetStatus(const std::string& message) {
        SetWindowTextA(hStatusText, message.c_str());
    }
    
    int Run() {
        WNDCLASSA wc = {0};
        wc.lpfnWndProc = WindowProc;
        wc.hInstance = GetModuleHandle(NULL);
        wc.lpszClassName = "TurboSnailLauncher";
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
        
        if (!RegisterClassA(&wc)) {
            MessageBoxA(NULL, "Failed to register window class", "Error", MB_OK);
            return -1;
        }
        
        hwnd = CreateWindowA(
            "TurboSnailLauncher",
            "🐌 TurboSnail Slicer Launcher",
            WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT,
            WINDOW_WIDTH, WINDOW_HEIGHT,
            NULL, NULL, GetModuleHandle(NULL), this
        );
        
        if (!hwnd) {
            MessageBoxA(NULL, "Failed to create window", "Error", MB_OK);
            return -1;
        }
        
        ShowWindow(hwnd, SW_SHOW);
        UpdateWindow(hwnd);
        
        MSG msg;
        while (GetMessage(&msg, NULL, 0, 0)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        
        return static_cast<int>(msg.wParam);
    }
};

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // Initialize common controls
    INITCOMMONCONTROLSEX icc = {0};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_WIN95_CLASSES;
    InitCommonControlsEx(&icc);
    
    TurboSnailLauncher launcher;
    return launcher.Run();
}