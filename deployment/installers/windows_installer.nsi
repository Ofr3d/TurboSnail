; TurboSnail Windows Installer Script
; Requires NSIS 3.0 or later

;--------------------------------
;Include Modern UI

  !include "MUI2.nsh"
  !include "FileFunc.nsh"
  !include "WinVer.nsh"
  !include "x64.nsh"

;--------------------------------
;General

  ;Name and file
  Name "TurboSnail 3D Slicer"
  OutFile "TurboSnail-Installer.exe"

  ;Default installation folder
  InstallDir "$PROGRAMFILES64\TurboSnail"

  ;Get installation folder from registry if available
  InstallDirRegKey HKCU "Software\TurboSnail" "InstallPath"

  ;Request application privileges
  RequestExecutionLevel admin

  ;Set compression
  SetCompressor /SOLID lzma

  ;Version information
  VIProductVersion "1.0.0.0"
  VIAddVersionKey "ProductName" "TurboSnail"
  VIAddVersionKey "ProductVersion" "1.0.0"
  VIAddVersionKey "FileDescription" "TurboSnail 3D Slicer Installer"
  VIAddVersionKey "LegalCopyright" "Copyright © 2025 TurboSnail"

;--------------------------------
;Interface Settings

  !define MUI_ABORTWARNING
  !define MUI_ICON "..\..\art\turbosnail.ico"
  !define MUI_UNICON "..\..\art\turbosnail_uninstall.ico"

  !define MUI_HEADERIMAGE
  !define MUI_HEADERIMAGE_BITMAP "..\..\art\header.bmp"
  !define MUI_WELCOMEFINISHPAGE_BITMAP "..\..\art\welcome.bmp"

;--------------------------------
;Pages

  !insertmacro MUI_PAGE_WELCOME
  !insertmacro MUI_PAGE_LICENSE "..\..\LICENSE"
  !insertmacro MUI_PAGE_COMPONENTS
  !insertmacro MUI_PAGE_DIRECTORY
  !insertmacro MUI_PAGE_INSTFILES

  !define MUI_FINISHPAGE_RUN "$INSTDIR\turbo_snail.exe"
  !define MUI_FINISHPAGE_SHOWREADME "$INSTDIR\README.txt"
  !define MUI_FINISHPAGE_LINK "Visit TurboSnail Website"
  !define MUI_FINISHPAGE_LINK_LOCATION "https://turbosnail.com"

  !insertmacro MUI_PAGE_FINISH

  !insertmacro MUI_UNPAGE_WELCOME
  !insertmacro MUI_UNPAGE_CONFIRM
  !insertmacro MUI_UNPAGE_INSTFILES
  !insertmacro MUI_UNPAGE_FINISH

;--------------------------------
;Languages

  !insertmacro MUI_LANGUAGE "English"

;--------------------------------
;Installer Sections

Section "TurboSnail Core" SEC01
  SectionIn RO

  SetOutPath "$INSTDIR"

  ;Main executable
  File "..\..\build\bin\turbo_snail.exe"

  ;Core libraries
  File "..\..\vcpkg\installed\x64-windows\bin\*.dll"

  ;Configuration files
  File "..\..\config\*.json"
  File "..\..\config\*.xml"

  ;Documentation
  File "..\..\README.txt"
  File "..\..\LICENSE"

  ;Create directories
  CreateDirectory "$INSTDIR\plugins"
  CreateDirectory "$INSTDIR\logs"
  CreateDirectory "$INSTDIR\cache"
  CreateDirectory "$INSTDIR\profiles"

  ;Write uninstaller
  WriteUninstaller "$INSTDIR\uninstall.exe"

  ;Write registry keys
  WriteRegStr HKCU "Software\TurboSnail" "InstallPath" "$INSTDIR"
  WriteRegStr HKCU "Software\TurboSnail" "Version" "1.0.0"

  ;Write file associations
  WriteRegStr HKCR ".stl" "" "TurboSnail.STL"
  WriteRegStr HKCR "TurboSnail.STL" "" "STL Model"
  WriteRegStr HKCR "TurboSnail.STL\shell" "" "open"
  WriteRegStr HKCR "TurboSnail.STL\shell\open\command" "" '"$INSTDIR\turbo_snail.exe" "%1"'

  WriteRegStr HKCR ".obj" "" "TurboSnail.OBJ"
  WriteRegStr HKCR "TurboSnail.OBJ" "" "OBJ Model"
  WriteRegStr HKCR "TurboSnail.OBJ\shell" "" "open"
  WriteRegStr HKCR "TurboSnail.OBJ\shell\open\command" "" '"$INSTDIR\turbo_snail.exe" "%1"'

  WriteRegStr HKCR ".3mf" "" "TurboSnail.3MF"
  WriteRegStr HKCR "TurboSnail.3MF" "" "3D Manufacturing Format"
  WriteRegStr HKCR "TurboSnail.3MF\shell" "" "open"
  WriteRegStr HKCR "TurboSnail.3MF\shell\open\command" "" '"$INSTDIR\turbo_snail.exe" "%1"'

  ;Add to programs and features
  WriteRegExpandStr HKLM "SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\TurboSnail" "UninstallString" '"$INSTDIR\uninstall.exe"'
  WriteRegExpandStr HKLM "SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\TurboSnail" "InstallLocation" "$INSTDIR"
  WriteRegExpandStr HKLM "SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\TurboSnail" "Publisher" "TurboSnail"
  WriteRegExpandStr HKLM "SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\TurboSnail" "DisplayIcon" "$INSTDIR\turbo_snail.exe"
  WriteRegExpandStr HKLM "SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\TurboSnail" "DisplayName" "TurboSnail 3D Slicer"
  WriteRegExpandStr HKLM "SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\TurboSnail" "DisplayVersion" "1.0.0"
  WriteRegDWORD HKLM "SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\TurboSnail" "NoModify" 1
  WriteRegDWORD HKLM "SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\TurboSnail" "NoRepair" 1

SectionEnd

Section "Desktop Shortcut" SEC02
  CreateShortcut "$DESKTOP\TurboSnail.lnk" "$INSTDIR\turbo_snail.exe" "" "$INSTDIR\turbo_snail.exe" 0
SectionEnd

Section "Start Menu Shortcut" SEC03
  CreateDirectory "$SMPROGRAMS\TurboSnail"
  CreateShortcut "$SMPROGRAMS\TurboSnail\TurboSnail.lnk" "$INSTDIR\turbo_snail.exe" "" "$INSTDIR\turbo_snail.exe" 0
  CreateShortcut "$SMPROGRAMS\TurboSnail\Uninstall.lnk" "$INSTDIR\uninstall.exe" "" "$INSTDIR\uninstall.exe" 0
  CreateShortcut "$SMPROGRAMS\TurboSnail\README.lnk" "$INSTDIR\README.txt" "" "$INSTDIR\README.txt" 0
SectionEnd

Section "Windows Context Menu" SEC04
  WriteRegStr HKCR "*\shell\TurboSnail" "" "Slice with TurboSnail"
  WriteRegStr HKCR "*\shell\TurboSnail\command" "" '"$INSTDIR\turbo_snail.exe" "%1"'
SectionEnd

Section "Auto Update" SEC05
  WriteRegDWORD HKCU "Software\TurboSnail" "AutoUpdate" 1
SectionEnd

;--------------------------------
;Descriptions

  ;Language strings
  LangString DESC_SEC01 ${LANG_ENGLISH} "Core TurboSnail application and required components"
  LangString DESC_SEC02 ${LANG_ENGLISH} "Create shortcut on desktop"
  LangString DESC_SEC03 ${LANG_ENGLISH} "Create shortcut in Start Menu"
  LangString DESC_SEC04 ${LANG_ENGLISH} "Add TurboSnail to Windows context menu"
  LangString DESC_SEC05 ${LANG_ENGLISH} "Enable automatic updates"

  ;Assign language strings to sections
  !insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC01} $(DESC_SEC01)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC02} $(DESC_SEC02)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC03} $(DESC_SEC03)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC04} $(DESC_SEC04)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC05} $(DESC_SEC05)
  !insertmacro MUI_FUNCTION_DESCRIPTION_END

;--------------------------------
;Uninstaller Section

Section "Uninstall"

  ;Remove files
  Delete "$INSTDIR\turbo_snail.exe"
  Delete "$INSTDIR\*.dll"
  Delete "$INSTDIR\*.json"
  Delete "$INSTDIR\*.xml"
  Delete "$INSTDIR\README.txt"
  Delete "$INSTDIR\LICENSE"
  Delete "$INSTDIR\uninstall.exe"

  ;Remove directories
  RMDir /r "$INSTDIR\plugins"
  RMDir /r "$INSTDIR\logs"
  RMDir /r "$INSTDIR\cache"
  RMDir /r "$INSTDIR\profiles"
  RMDir "$INSTDIR"

  ;Remove shortcuts
  Delete "$DESKTOP\TurboSnail.lnk"
  Delete "$SMPROGRAMS\TurboSnail\TurboSnail.lnk"
  Delete "$SMPROGRAMS\TurboSnail\Uninstall.lnk"
  Delete "$SMPROGRAMS\TurboSnail\README.lnk"
  RMDir "$SMPROGRAMS\TurboSnail"

  ;Remove registry entries
  DeleteRegKey HKCU "Software\TurboSnail"
  DeleteRegKey HKLM "SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\TurboSnail"

  ;Remove file associations
  DeleteRegKey HKCR ".stl"
  DeleteRegKey HKCR "TurboSnail.STL"
  DeleteRegKey HKCR ".obj"
  DeleteRegKey HKCR "TurboSnail.OBJ"
  DeleteRegKey HKCR ".3mf"
  DeleteRegKey HKCR "TurboSnail.3MF"

  ;Remove context menu
  DeleteRegKey HKCR "*\shell\TurboSnail"

SectionEnd

;--------------------------------
;Functions

Function .onInit
  ;Check if running on 64-bit Windows
  ${IfNot} ${RunningX64}
    MessageBox MB_OK "TurboSnail requires 64-bit Windows."
    Abort
  ${EndIf}

  ;Check Windows version
  ${IfNot} ${AtLeastWin10}
    MessageBox MB_OK "TurboSnail requires Windows 10 or later."
    Abort
  ${EndIf}

  ;Check if already installed
  ReadRegStr $0 HKCU "Software\TurboSnail" "InstallPath"
  ${If} $0 != ""
    MessageBox MB_YESNO "TurboSnail is already installed. $\n$\nWould you like to uninstall the previous version?" IDNO skip_uninstall
    ExecWait '"$0\uninstall.exe" _?=$0'
  ${EndIf}

  skip_uninstall:
FunctionEnd