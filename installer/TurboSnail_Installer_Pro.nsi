; TurboSnail Professional 3D Printing Slicer Installer
; Enhanced NSIS script with proper dependency handling

!define APPNAME "TurboSnail"
!define COMPANYNAME "TurboSnail"
!define DESCRIPTION "Professional 3D Printing Slicer with Advanced AI Features"
!define VERSIONMAJOR 1
!define VERSIONMINOR 0
!define VERSIONBUILD 0
!define VERSIONREVISION 0

!define VERSION "${VERSIONMAJOR}.${VERSIONMINOR}.${VERSIONBUILD}.${VERSIONREVISION}"
!define VERSION_SHORT "${VERSIONMAJOR}.${VERSIONMINOR}.${VERSIONBUILD}"

; Compression settings
SetCompressor /SOLID lzma
SetCompressorDictSize 64

; Modern UI
!include "MUI2.nsh"
!include "FileFunc.nsh"
!include "WinVer.nsh"
!include "x64.nsh"

; General settings
Name "${APPNAME} ${VERSION_SHORT}"
OutFile "TurboSnail_${VERSION_SHORT}_Setup.exe"
InstallDir "$PROGRAMFILES64\${APPNAME}"
InstallDirRegKey HKLM "Software\${APPNAME}" "InstallLocation"
RequestExecutionLevel admin

; Interface settings
!define MUI_ABORTWARNING
!define MUI_ICON "..\assets\turbo_snail_icon.ico"
!define MUI_UNICON "..\assets\turbo_snail_icon.ico"
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_BITMAP "..\assets\header.bmp"
!define MUI_WELCOMEFINISHPAGE_BITMAP "..\assets\welcome.bmp"
!define MUI_COMPONENTSPAGE_NODESC

; Language
!insertmacro MUI_LANGUAGE "English"

; Pages
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "..\LICENSE.txt"
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_WELCOME
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_UNPAGE_FINISH

; Reserve files
ReserveFile "${NSISDIR}\Plugins\AdvSplash.dll"
ReserveFile "${NSISDIR}\Plugins\Banner.dll"

Section "TurboSnail Core (Required)" SecCore
    SectionIn RO

    SetOutPath "$INSTDIR"

    ; Check Windows version
    ${IfNot} ${AtLeastWin10}
        MessageBox MB_OK|MB_ICONSTOP "TurboSnail requires Windows 10 or later."
        Abort
    ${EndIf}

    ; Check for .NET Framework 4.8
    ReadRegDWORD $0 HKLM "SOFTWARE\Microsoft\NET Framework Setup\NDP\v4\Full" "Release"
    ${If} $0 < 528040
        MessageBox MB_YESNO|MB_ICONQUESTION ".NET Framework 4.8 or later is required.$\nWould you like to download it now?" IDNO NoDotNet
        ExecShell "open" "https://dotnet.microsoft.com/download/dotnet-framework/net48"
        NoDotNet:
        Abort "Installation aborted: .NET Framework 4.8 or later is required."
    ${EndIf}

    ; Check for Visual C++ Redistributable 2022
    ReadRegDWORD $0 HKLM "SOFTWARE\Microsoft\VisualStudio\14.0\VC\Runtimes\x64" "Version"
    ${If} $0 < 14.30
        MessageBox MB_YESNO|MB_ICONQUESTION "Visual C++ Redistributable 2022 is required.$\nWould you like to download it now?" IDNO NoVC
        ExecShell "open" "https://aka.ms/vs/17/release/vc_redist.x64.exe"
        NoVC:
        Abort "Installation aborted: Visual C++ Redistributable 2022 is required."
    ${EndIf}

    ; Main application files
    File "..\build\dist\TurboSnail.exe"
    File "..\build\dist\*.dll"

    ; Configuration files
    SetOutPath "$INSTDIR\config"
    File /r "..\build\dist\config\*.*"

    ; Create directories
    CreateDirectory "$INSTDIR\logs"
    CreateDirectory "$INSTDIR\temp"
    CreateDirectory "$INSTDIR\slices"
    CreateDirectory "$INSTDIR\profiles"

    ; Registry keys
    WriteRegStr HKLM "Software\${APPNAME}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKLM "Software\${APPNAME}" "Version" "${VERSION}"
    WriteRegDWORD HKLM "Software\${APPNAME}" "Installed" 1

    ; Uninstall registry
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "DisplayName" "${APPNAME}"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "UninstallString" "$INSTDIR\uninstall.exe"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "QuietUninstallString" "$INSTDIR\uninstall.exe /S"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "DisplayIcon" "$INSTDIR\TurboSnail.exe"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "Publisher" "${COMPANYNAME}"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "DisplayVersion" "${VERSION_SHORT}"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "HelpLink" "https://github.com/turbosnail/turbosnail"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "URLInfoAbout" "https://turbosnail.com"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "URLUpdateInfo" "https://turbosnail.com/updates"
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "VersionMajor" ${VERSIONMAJOR}
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "VersionMinor" ${VERSIONMINOR}
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "NoModify" 1
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "NoRepair" 1

    ; Create shortcuts
    CreateDirectory "$SMPROGRAMS\${APPNAME}"
    CreateShortCut "$SMPROGRAMS\${APPNAME}\TurboSnail.lnk" "$INSTDIR\TurboSnail.exe" "" "$INSTDIR\TurboSnail.exe" 0
    CreateShortCut "$SMPROGRAMS\${APPNAME}\Uninstall TurboSnail.lnk" "$INSTDIR\uninstall.exe"
    CreateShortCut "$DESKTOP\TurboSnail.lnk" "$INSTDIR\TurboSnail.exe" "" "$INSTDIR\TurboSnail.exe" 0

    ; Write uninstaller
    WriteUninstaller "$INSTDIR\uninstall.exe"

    ; File associations
    WriteRegStr HKCR ".stl" "" "TurboSnail.STL"
    WriteRegStr HKCR "TurboSnail.STL" "" "STL Model"
    WriteRegStr HKCR "TurboSnail.STL\DefaultIcon" "" "$INSTDIR\TurboSnail.exe,0"
    WriteRegStr HKCR "TurboSnail.STL\shell\open\command" "" '"$INSTDIR\TurboSnail.exe" "%1"'

    WriteRegStr HKCR ".obj" "" "TurboSnail.OBJ"
    WriteRegStr HKCR "TurboSnail.OBJ" "" "OBJ Model"
    WriteRegStr HKCR "TurboSnail.OBJ\DefaultIcon" "" "$INSTDIR\TurboSnail.exe,0"
    WriteRegStr HKCR "TurboSnail.OBJ\shell\open\command" "" '"$INSTDIR\TurboSnail.exe" "%1"'

    WriteRegStr HKCR ".3mf" "" "TurboSnail.3MF"
    WriteRegStr HKCR "TurboSnail.3MF" "" "3D Manufacturing Format"
    WriteRegStr HKCR "TurboSnail.3MF\DefaultIcon" "" "$INSTDIR\TurboSnail.exe,0"
    WriteRegStr HKCR "TurboSnail.3MF\shell\open\command" "" '"$INSTDIR\TurboSnail.exe" "%1"'

    WriteRegStr HKCR ".gcode" "" "TurboSnail.GCODE"
    WriteRegStr HKCR "TurboSnail.GCODE" "" "G-code File"
    WriteRegStr HKCR "TurboSnail.GCODE\DefaultIcon" "" "$INSTDIR\TurboSnail.exe,0"
    WriteRegStr HKCR "TurboSnail.GCODE\shell\open\command" "" '"$INSTDIR\TurboSnail.exe" "%1"'

    ; Update system registry
    WriteRegStr HKLM "Software\${APPNAME}" "LastUpdateCheck" "0"
    WriteRegStr HKLM "Software\${APPNAME}" "UpdateChannel" "stable"

    ; Register application with Windows
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\App Paths\TurboSnail.exe" "" "$INSTDIR\TurboSnail.exe"

SectionEnd

Section "Sample 3D Models" SecSamples
    SetOutPath "$INSTDIR\examples"

    ; Include sample models
    File "..\examples\3dbenchy.stl"
    File "..\examples\test_cube.stl"
    File "..\examples\test_cube_binary.stl"
    File "..\examples\trophy-blank.stl"

    ; Create shortcut for samples
    CreateShortCut "$SMPROGRAMS\${APPNAME}\Sample Models.lnk" "$INSTDIR\examples"

SectionEnd

Section "Documentation" SecDocs
    SetOutPath "$INSTDIR\docs"

    ; Documentation files
    File "..\README.md"
    File "..\TURBOSNAIL_DOCUMENTATION.md"
    File "..\CLAUDE.md"
    File "..\PRINTER_DATABASE.md"

    ; Create shortcut for documentation
    CreateShortCut "$SMPROGRAMS\${APPNAME}\Documentation.lnk" "$INSTDIR\docs"

SectionEnd

Section "Start Menu Entry" SecStartMenu
    ; This section is handled in the Core section

SectionEnd

Section "Desktop Shortcut" SecDesktop
    ; This is handled in the Core section

SectionEnd

Section "File Associations" SecAssociations
    ; This is handled in the Core section

SectionEnd

; Uninstaller
Section "Uninstall"

    ; Check if TurboSnail is running
    FindProcDLL::FindProc "TurboSnail.exe"
    Pop $R0
    IntCmp $R0 0 NotRunning
    MessageBox MB_OK|MB_ICONSTOP "TurboSnail is currently running. Please close it and try again."
    Abort

    NotRunning:

    ; Remove files
    Delete "$INSTDIR\TurboSnail.exe"
    Delete "$INSTDIR\*.dll"
    Delete "$INSTDIR\uninstall.exe"

    ; Remove directories
    RMDir /r "$INSTDIR\config"
    RMDir /r "$INSTDIR\examples"
    RMDir /r "$INSTDIR\docs"
    RMDir /r "$INSTDIR\logs"
    RMDir /r "$INSTDIR\temp"
    RMDir /r "$INSTDIR\slices"
    RMDir /r "$INSTDIR\profiles"
    RMDir "$INSTDIR"

    ; Remove shortcuts
    Delete "$SMPROGRAMS\${APPNAME}\TurboSnail.lnk"
    Delete "$SMPROGRAMS\${APPNAME}\Uninstall TurboSnail.lnk"
    Delete "$SMPROGRAMS\${APPNAME}\Sample Models.lnk"
    Delete "$SMPROGRAMS\${APPNAME}\Documentation.lnk"
    RMDir "$SMPROGRAMS\${APPNAME}"
    Delete "$DESKTOP\TurboSnail.lnk"

    ; Remove registry keys
    DeleteRegKey HKLM "Software\${APPNAME}"
    DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}"
    DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\App Paths\TurboSnail.exe"

    ; Remove file associations
    DeleteRegKey HKCR "TurboSnail.STL"
    DeleteRegKey HKCR "TurboSnail.OBJ"
    DeleteRegKey HKCR "TurboSnail.3MF"
    DeleteRegKey HKCR "TurboSnail.GCODE"

    ; Refresh shell
    System::Call 'shell32.dll::SHChangeNotify(i, i, i, i) v (0x08000000, 0, 0, 0)'

SectionEnd

; Functions
Function .onInit
    ; Check if already installed
    ReadRegStr $0 HKLM "Software\${APPNAME}" "InstallLocation"
    StrCmp $0 "" NotInstalled

    ; If installed, show message
    MessageBox MB_YESNO|MB_ICONQUESTION "TurboSnail is already installed.$\n$\nWould you like to uninstall the previous version first?" IDNO NotInstalled
    ExecWait '$0\uninstall.exe _?=$0'
    NotInstalled:

FunctionEnd

Function un.onInit
    ; Check if TurboSnail is running
    FindProcDLL::FindProc "TurboSnail.exe"
    Pop $R0
    IntCmp $R0 0 NotRunning
    MessageBox MB_OK|MB_ICONSTOP "TurboSnail is currently running. Please close it and try again."
    Abort

    NotRunning:

    ; Confirm uninstall
    MessageBox MB_YESNO|MB_ICONQUESTION "Are you sure you want to completely remove $(^Name) and all of its components?" IDNO No
    Abort

    No:

FunctionEnd

; Descriptions
LangString DESC_SecCore ${LANG_ENGLISH} "The main TurboSnail application and required files."
LangString DESC_SecSamples ${LANG_ENGLISH} "Sample 3D models for testing and demonstration."
LangString DESC_SecDocs ${LANG_ENGLISH} "User documentation and guides."
LangString DESC_SecStartMenu ${LANG_ENGLISH} "Create Start Menu shortcuts."
LangString DESC_SecDesktop ${LANG_ENGLISH} "Create Desktop shortcut."
LangString DESC_SecAssociations ${LANG_ENGLISH} "Associate file types with TurboSnail."

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
    !insertmacro MUI_DESCRIPTION_TEXT ${SecCore} $(DESC_SecCore)
    !insertmacro MUI_DESCRIPTION_TEXT ${SecSamples} $(DESC_SecSamples)
    !insertmacro MUI_DESCRIPTION_TEXT ${SecDocs} $(DESC_SecDocs)
    !insertmacro MUI_DESCRIPTION_TEXT ${SecStartMenu} $(DESC_SecStartMenu)
    !insertmacro MUI_DESCRIPTION_TEXT ${SecDesktop} $(DESC_SecDesktop)
    !insertmacro MUI_DESCRIPTION_TEXT ${SecAssociations} $(DESC_SecAssociations)
!insertmacro MUI_FUNCTION_DESCRIPTION_END