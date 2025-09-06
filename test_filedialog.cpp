#include <windows.h>
#include <commdlg.h>
#include <iostream>

int main() {
    std::cout << "Testing Windows file dialog..." << std::endl;
    
    OPENFILENAMEA ofn;
    char szFile[260] = {0};
    
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = nullptr;  // No parent window
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFilter = "3D Models\0*.stl;*.obj;*.3mf;*.ply\0STL Files\0*.stl\0OBJ Files\0*.obj\0All Files\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.lpstrFileTitle = NULL;
    ofn.nMaxFileTitle = 0;
    ofn.lpstrInitialDir = NULL;
    ofn.lpstrTitle = "Select 3D Model File";
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
    
    if (GetOpenFileNameA(&ofn) == TRUE) {
        std::cout << "SUCCESS! Selected file: " << szFile << std::endl;
        return 0;
    } else {
        DWORD error = CommDlgExtendedError();
        std::cout << "FAILED! Error code: " << error << std::endl;
        return 1;
    }
}