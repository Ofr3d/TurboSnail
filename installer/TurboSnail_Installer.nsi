; Turbo Snail - Professional 3D Slicer Installer
; NSIS Installation Script

!define APP_NAME "Turbo Snail"
!define APP_VERSION "1.0.0"
!define APP_PUBLISHER "Mako Technologies"
!define APP_URL "https://github.com/MakoTechnologies/TurboSnail"
!define APP_DESCRIPTION "Professional GPU-Accelerated 3D Slicer"

; Installer properties
Name "${APP_NAME} ${APP_VERSION}"
OutFile "TurboSnail_Setup_v${APP_VERSION}.exe"
InstallDir "$PROGRAMFILES64\${APP_NAME}"
InstallDirRegKey HKLM "Software\${APP_NAME}" "InstallLocation"

; Request administrator privileges
RequestExecutionLevel admin

; Modern UI
!include "MUI2.nsh"
!include "x64.nsh"

; Interface Configuration
!define MUI_HEADERIMAGE
; Optional assets - comment out if files don't exist
; !define MUI_HEADERIMAGE_BITMAP "assets\header.bmp"
; !define MUI_WELCOMEFINISHPAGE_BITMAP "assets\welcome.bmp"
; !define MUI_ICON "assets\turbo_snail.ico"
; !define MUI_UNICON "assets\turbo_snail.ico"

; Pages
!insertmacro MUI_PAGE_WELCOME
; !insertmacro MUI_PAGE_LICENSE "LICENSE.txt"
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

; Uninstaller pages
!insertmacro MUI_UNPAGE_WELCOME
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_UNPAGE_FINISH

; Languages
!insertmacro MUI_LANGUAGE "English"

; Installation Types
InstType "Full Installation"
InstType "Minimal Installation"

; Components
Section "Core Application" SEC_CORE
    SectionIn RO 1 2  ; Required in all installation types
    
    SetOutPath "$INSTDIR"
    
    ; Main executable and libraries
    File "..\build\Release\turbo-snail.exe"
    File /nonfatal "..\build\Release\*.dll"
    
    ; GUI files (optional)
    File /nonfatal "..\turbo_snail_professional_slicer_gui.html"
    ; File /r /x ".svn" "..\art"
    
    ; Documentation (optional)
    File /nonfatal "..\README.md"
    ; File "LICENSE.txt"
    
    ; Create uninstaller
    WriteUninstaller "$INSTDIR\Uninstall.exe"
    
    ; Registry entries
    WriteRegStr HKLM "Software\${APP_NAME}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKLM "Software\${APP_NAME}" "Version" "${APP_VERSION}"
    
    ; Add/Remove Programs entry
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APP_NAME}" "DisplayName" "${APP_NAME}"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APP_NAME}" "DisplayVersion" "${APP_VERSION}"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APP_NAME}" "Publisher" "${APP_PUBLISHER}"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APP_NAME}" "URLInfoAbout" "${APP_URL}"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APP_NAME}" "DisplayIcon" "$INSTDIR\turbo-snail.exe"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APP_NAME}" "UninstallString" "$INSTDIR\Uninstall.exe"
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APP_NAME}" "NoModify" 1
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APP_NAME}" "NoRepair" 1
    
SectionEnd

Section "Desktop Shortcut" SEC_DESKTOP
    SectionIn 1  ; Full installation only
    
    CreateShortCut "$DESKTOP\${APP_NAME}.lnk" "$INSTDIR\turbo-snail.exe" "" "$INSTDIR\turbo-snail.exe" 0
    
SectionEnd

Section "Start Menu Shortcuts" SEC_STARTMENU
    SectionIn 1 2  ; Full and Minimal installations
    
    CreateDirectory "$SMPROGRAMS\${APP_NAME}"
    CreateShortCut "$SMPROGRAMS\${APP_NAME}\${APP_NAME}.lnk" "$INSTDIR\turbo-snail.exe" "" "$INSTDIR\turbo-snail.exe" 0
    CreateShortCut "$SMPROGRAMS\${APP_NAME}\GUI Interface.lnk" "$INSTDIR\turbo_snail_professional_slicer_gui.html" "" "$INSTDIR\turbo-snail.exe" 1
    CreateShortCut "$SMPROGRAMS\${APP_NAME}\Uninstall.lnk" "$INSTDIR\Uninstall.exe" "" "$INSTDIR\Uninstall.exe" 0
    
SectionEnd

Section "File Associations" SEC_FILEASSOC
    SectionIn 1  ; Only in Full installation
    
    ; STL files
    WriteRegStr HKCR ".stl" "" "TurboSnail.STLFile"
    WriteRegStr HKCR "TurboSnail.STLFile" "" "STL 3D Model"
    WriteRegStr HKCR "TurboSnail.STLFile\DefaultIcon" "" "$INSTDIR\turbo-snail.exe,0"
    WriteRegStr HKCR "TurboSnail.STLFile\shell\open\command" "" '"$INSTDIR\turbo-snail.exe" "%1"'
    
    ; 3MF files
    WriteRegStr HKCR ".3mf" "" "TurboSnail.3MFFile"
    WriteRegStr HKCR "TurboSnail.3MFFile" "" "3MF 3D Model"
    WriteRegStr HKCR "TurboSnail.3MFFile\DefaultIcon" "" "$INSTDIR\turbo-snail.exe,1"
    WriteRegStr HKCR "TurboSnail.3MFFile\shell\open\command" "" '"$INSTDIR\turbo-snail.exe" "%1"'
    
    ; Refresh shell
    System::Call 'shell32.dll::SHChangeNotify(i, i, i, i) v (0x08000000, 0, 0, 0)'
    
SectionEnd

Section "Sample Models" SEC_SAMPLES
    SectionIn 1  ; Only in Full installation
    
    SetOutPath "$INSTDIR\samples"
    File /nonfatal "..\tests\3dbenchy.stl"
    File /nonfatal "..\tests\*.stl"
    File /nonfatal "..\tests\*.3mf"
    
SectionEnd

; Component descriptions
!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_CORE} "Core Turbo Snail application and essential files (Required)"
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_DESKTOP} "Creates a desktop shortcut for easy access"
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_STARTMENU} "Adds shortcuts to the Start Menu"
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_FILEASSOC} "Associates STL and 3MF files with Turbo Snail"
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_SAMPLES} "Sample 3D models for testing and demonstration"
!insertmacro MUI_FUNCTION_DESCRIPTION_END

; Installation complete callback
Function .onInstSuccess
    
    MessageBox MB_YESNO "Installation completed successfully!$\r$\n$\r$\nWould you like to launch Turbo Snail GUI now?" /SD IDYES IDNO NoLaunch
        Exec '"$INSTDIR\turbo-snail-console-gui.exe"'
    NoLaunch:
    
FunctionEnd

; Uninstaller
Section "Uninstall"
    
    ; Remove files
    Delete "$INSTDIR\turbo-snail.exe"
    Delete "$INSTDIR\*.dll"
    Delete "$INSTDIR\*.html"
    Delete "$INSTDIR\*.md"
    Delete "$INSTDIR\*.txt"
    Delete "$INSTDIR\Uninstall.exe"
    
    RMDir /r "$INSTDIR\art"
    RMDir /r "$INSTDIR\samples"
    RMDir "$INSTDIR"
    
    ; Remove shortcuts
    Delete "$DESKTOP\${APP_NAME}.lnk"
    RMDir /r "$SMPROGRAMS\${APP_NAME}"
    
    ; Remove registry entries
    DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APP_NAME}"
    DeleteRegKey HKLM "Software\${APP_NAME}"
    
    ; Remove file associations
    DeleteRegKey HKCR "TurboSnail.STLFile"
    DeleteRegKey HKCR "TurboSnail.3MFFile"
    DeleteRegValue HKCR ".stl" ""
    DeleteRegValue HKCR ".3mf" ""
    
    ; Refresh shell
    System::Call 'shell32.dll::SHChangeNotify(i, i, i, i) v (0x08000000, 0, 0, 0)'
    
    MessageBox MB_OK "Turbo Snail has been successfully removed from your computer."
    
SectionEnd