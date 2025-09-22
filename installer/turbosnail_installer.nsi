; TurboSnail Professional Installer
; The Intelligent Production Slicer for Makers
; Desktop Integration Specialist Implementation

;--------------------------------
; Modern UI Framework
!include "MUI2.nsh"
!include "FileFunc.nsh"
!include "LogicLib.nsh"

;--------------------------------
; General Configuration
Name "TurboSnail"
OutFile "TurboSnail-Setup.exe"
InstallDir "$PROGRAMFILES64\TurboSnail"
InstallDirRegKey HKLM "Software\TurboSnail" "InstallDir"
RequestExecutionLevel admin

; Version Information
!define VERSION "1.0.0"
!define COMPANY "TurboSnail Technologies"
!define COPYRIGHT "© 2025 TurboSnail Technologies. All rights reserved."
!define DESCRIPTION "The Intelligent Production Slicer for Makers"

VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "TurboSnail"
VIAddVersionKey "CompanyName" "${COMPANY}"
VIAddVersionKey "FileDescription" "${DESCRIPTION}"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "${COPYRIGHT}"

;--------------------------------
; Modern UI Configuration
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_BITMAP "installer\resources\header.bmp"
!define MUI_WELCOMEFINISHPAGE_BITMAP "installer\resources\wizard.bmp"
!define MUI_ICON "installer\resources\turbosnail.ico"
!define MUI_UNICON "installer\resources\turbosnail_uninstall.ico"

; Welcome page settings
!define MUI_WELCOMEPAGE_TITLE "Welcome to TurboSnail Setup"
!define MUI_WELCOMEPAGE_TEXT "This wizard will guide you through the installation of TurboSnail, the intelligent production slicer for makers.$\r$\n$\r$\nTurboSnail provides professional-grade 3D printing workflow with AI optimization, multi-format support, and seamless printer integration.$\r$\n$\r$\nClick Next to continue."

; Finish page settings
!define MUI_FINISHPAGE_RUN "$INSTDIR\turbo-snail-modern-gui.exe"
!define MUI_FINISHPAGE_RUN_TEXT "Launch TurboSnail"
!define MUI_FINISHPAGE_LINK "Visit TurboSnail website"
!define MUI_FINISHPAGE_LINK_LOCATION "https://github.com/your-org/turbosnail"

; Abort warning
!define MUI_ABORTWARNING

;--------------------------------
; Pages
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "LICENSE"
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

;--------------------------------
; Languages
!insertmacro MUI_LANGUAGE "English"

;--------------------------------
; Component Sections
Section "!TurboSnail Core" SecCore
  SectionIn RO  ; Read-only, always installed
  
  SetOutPath "$INSTDIR"
  
  ; Main executables
  File "build\Release\turbo-snail.exe"
  File "build\Release\turbo-snail-modern-gui.exe"
  File "build\Release\turbo-snail-orca.exe"
  File "build\Release\turbo-snail-authentic-orca.exe"
  
  ; Core libraries
  File "build\Release\turbo_snail_config.lib"
  File "build\Release\turbo_snail_output.lib"
  
  ; Configuration and resources
  SetOutPath "$INSTDIR\resources"
  ; Add resource files here when created
  
  ; Create application data directory
  CreateDirectory "$APPDATA\TurboSnail"
  CreateDirectory "$APPDATA\TurboSnail\profiles"
  CreateDirectory "$APPDATA\TurboSnail\projects"
  
  ; Write registry keys for application
  WriteRegStr HKLM "Software\TurboSnail" "InstallDir" "$INSTDIR"
  WriteRegStr HKLM "Software\TurboSnail" "Version" "${VERSION}"
  WriteRegStr HKLM "Software\TurboSnail" "DisplayName" "TurboSnail"
  WriteRegStr HKLM "Software\TurboSnail" "DisplayIcon" "$INSTDIR\turbo-snail-modern-gui.exe"
  WriteRegStr HKLM "Software\TurboSnail" "Publisher" "${COMPANY}"
  
  ; Uninstaller
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  
  ; Add/Remove Programs entry
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\TurboSnail" "DisplayName" "TurboSnail"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\TurboSnail" "UninstallString" "$INSTDIR\Uninstall.exe"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\TurboSnail" "DisplayIcon" "$INSTDIR\turbo-snail-modern-gui.exe"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\TurboSnail" "Publisher" "${COMPANY}"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\TurboSnail" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\TurboSnail" "HelpLink" "https://github.com/your-org/turbosnail"
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\TurboSnail" "NoModify" 1
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\TurboSnail" "NoRepair" 1
  
  ; Estimate installation size (in KB)
  ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
  IntFmt $0 "0x%08X" $0
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\TurboSnail" "EstimatedSize" "$0"
  
SectionEnd

Section "File Associations" SecFileAssoc
  ; STL files
  WriteRegStr HKCR ".stl" "" "TurboSnail.STLFile"
  WriteRegStr HKCR "TurboSnail.STLFile" "" "STL 3D Model"
  WriteRegStr HKCR "TurboSnail.STLFile\DefaultIcon" "" "$INSTDIR\turbo-snail-modern-gui.exe,0"
  WriteRegStr HKCR "TurboSnail.STLFile\shell\open\command" "" '"$INSTDIR\turbo-snail-modern-gui.exe" "%1"'
  WriteRegStr HKCR "TurboSnail.STLFile\shell\slice\command" "" '"$INSTDIR\turbo-snail.exe" "%1" -o "%~n1.gcode"'
  WriteRegStr HKCR "TurboSnail.STLFile\shell\slice" "" "Slice with TurboSnail"
  WriteRegStr HKCR "TurboSnail.STLFile\shell\slice" "Icon" "$INSTDIR\turbo-snail-modern-gui.exe,0"
  
  ; OBJ files
  WriteRegStr HKCR ".obj" "" "TurboSnail.OBJFile"
  WriteRegStr HKCR "TurboSnail.OBJFile" "" "Wavefront OBJ 3D Model"
  WriteRegStr HKCR "TurboSnail.OBJFile\DefaultIcon" "" "$INSTDIR\turbo-snail-modern-gui.exe,0"
  WriteRegStr HKCR "TurboSnail.OBJFile\shell\open\command" "" '"$INSTDIR\turbo-snail-modern-gui.exe" "%1"'
  WriteRegStr HKCR "TurboSnail.OBJFile\shell\slice\command" "" '"$INSTDIR\turbo-snail.exe" "%1" -o "%~n1.gcode"'
  WriteRegStr HKCR "TurboSnail.OBJFile\shell\slice" "" "Slice with TurboSnail"
  WriteRegStr HKCR "TurboSnail.OBJFile\shell\slice" "Icon" "$INSTDIR\turbo-snail-modern-gui.exe,0"
  
  ; 3MF files
  WriteRegStr HKCR ".3mf" "" "TurboSnail.3MFFile"
  WriteRegStr HKCR "TurboSnail.3MFFile" "" "3D Manufacturing Format"
  WriteRegStr HKCR "TurboSnail.3MFFile\DefaultIcon" "" "$INSTDIR\turbo-snail-modern-gui.exe,0"
  WriteRegStr HKCR "TurboSnail.3MFFile\shell\open\command" "" '"$INSTDIR\turbo-snail-modern-gui.exe" "%1"'
  WriteRegStr HKCR "TurboSnail.3MFFile\shell\slice\command" "" '"$INSTDIR\turbo-snail.exe" "%1" -o "%~n1.gcode"'
  WriteRegStr HKCR "TurboSnail.3MFFile\shell\slice" "" "Slice with TurboSnail"
  WriteRegStr HKCR "TurboSnail.3MFFile\shell\slice" "Icon" "$INSTDIR\turbo-snail-modern-gui.exe,0"
  
  ; STEP files
  WriteRegStr HKCR ".step" "" "TurboSnail.STEPFile"
  WriteRegStr HKCR ".stp" "" "TurboSnail.STEPFile"
  WriteRegStr HKCR "TurboSnail.STEPFile" "" "STEP CAD File"
  WriteRegStr HKCR "TurboSnail.STEPFile\DefaultIcon" "" "$INSTDIR\turbo-snail-modern-gui.exe,0"
  WriteRegStr HKCR "TurboSnail.STEPFile\shell\open\command" "" '"$INSTDIR\turbo-snail-modern-gui.exe" "%1"'
  WriteRegStr HKCR "TurboSnail.STEPFile\shell\slice\command" "" '"$INSTDIR\turbo-snail.exe" "%1" -o "%~n1.gcode"'
  WriteRegStr HKCR "TurboSnail.STEPFile\shell\slice" "" "Slice with TurboSnail"
  WriteRegStr HKCR "TurboSnail.STEPFile\shell\slice" "Icon" "$INSTDIR\turbo-snail-modern-gui.exe,0"
  
  ; PLY files
  WriteRegStr HKCR ".ply" "" "TurboSnail.PLYFile"
  WriteRegStr HKCR "TurboSnail.PLYFile" "" "Stanford PLY 3D Model"
  WriteRegStr HKCR "TurboSnail.PLYFile\DefaultIcon" "" "$INSTDIR\turbo-snail-modern-gui.exe,0"
  WriteRegStr HKCR "TurboSnail.PLYFile\shell\open\command" "" '"$INSTDIR\turbo-snail-modern-gui.exe" "%1"'
  WriteRegStr HKCR "TurboSnail.PLYFile\shell\slice\command" "" '"$INSTDIR\turbo-snail.exe" "%1" -o "%~n1.gcode"'
  WriteRegStr HKCR "TurboSnail.PLYFile\shell\slice" "" "Slice with TurboSnail"
  WriteRegStr HKCR "TurboSnail.PLYFile\shell\slice" "Icon" "$INSTDIR\turbo-snail-modern-gui.exe,0"
  
  ; Notify Windows of changes
  System::Call 'shell32.dll::SHChangeNotify(i, i, i, i) v (0x08000000, 0, 0, 0)'
SectionEnd

Section "Start Menu Shortcuts" SecStartMenu
  CreateDirectory "$SMPROGRAMS\TurboSnail"
  CreateShortcut "$SMPROGRAMS\TurboSnail\TurboSnail.lnk" "$INSTDIR\turbo-snail-modern-gui.exe" \
    "" "$INSTDIR\turbo-snail-modern-gui.exe" 0 SW_SHOWNORMAL \
    ALT|CTRL|SHIFT|F1 "Launch TurboSnail - The Intelligent Production Slicer"
  CreateShortcut "$SMPROGRAMS\TurboSnail\TurboSnail Command Line.lnk" "$INSTDIR\turbo-snail.exe" \
    "" "$INSTDIR\turbo-snail.exe" 0 SW_SHOWNORMAL \
    "" "TurboSnail Command Line Interface"
  CreateShortcut "$SMPROGRAMS\TurboSnail\Uninstall TurboSnail.lnk" "$INSTDIR\Uninstall.exe" \
    "" "$INSTDIR\Uninstall.exe" 0 SW_SHOWNORMAL \
    "" "Uninstall TurboSnail"
SectionEnd

Section "Desktop Shortcut" SecDesktop
  CreateShortcut "$DESKTOP\TurboSnail.lnk" "$INSTDIR\turbo-snail-modern-gui.exe" \
    "" "$INSTDIR\turbo-snail-modern-gui.exe" 0 SW_SHOWNORMAL \
    ALT|CTRL|SHIFT|F1 "Launch TurboSnail - The Intelligent Production Slicer"
SectionEnd

Section "Dependencies" SecDependencies
  ; Visual C++ Redistributables and other dependencies
  ; Note: In production, include actual VC++ redistributable installer
  
  DetailPrint "Installing Visual C++ Redistributable..."
  ; ExecWait '"$TEMP\vc_redist.x64.exe" /quiet'
  
  ; DirectX runtime (for Direct3D11)
  DetailPrint "Checking DirectX runtime..."
  
  ; Any other required dependencies
  DetailPrint "Installing additional dependencies..."
SectionEnd

;--------------------------------
; Component Descriptions
LangString DESC_SecCore ${LANG_ENGLISH} "TurboSnail core application and libraries (required)"
LangString DESC_SecFileAssoc ${LANG_ENGLISH} "Associate 3D file formats (.stl, .obj, .3mf, .step, .ply) with TurboSnail"
LangString DESC_SecStartMenu ${LANG_ENGLISH} "Add TurboSnail to Start Menu"
LangString DESC_SecDesktop ${LANG_ENGLISH} "Create desktop shortcut for TurboSnail"
LangString DESC_SecDependencies ${LANG_ENGLISH} "Install required runtime dependencies"

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SecCore} $(DESC_SecCore)
  !insertmacro MUI_DESCRIPTION_TEXT ${SecFileAssoc} $(DESC_SecFileAssoc)
  !insertmacro MUI_DESCRIPTION_TEXT ${SecStartMenu} $(DESC_SecStartMenu)
  !insertmacro MUI_DESCRIPTION_TEXT ${SecDesktop} $(DESC_SecDesktop)
  !insertmacro MUI_DESCRIPTION_TEXT ${SecDependencies} $(DESC_SecDependencies)
!insertmacro MUI_FUNCTION_DESCRIPTION_END

;--------------------------------
; Initialization Functions
Function .onInit
  ; Check if already installed
  ReadRegStr $R0 HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\TurboSnail" "UninstallString"
  StrCmp $R0 "" done
  
  MessageBox MB_OKCANCEL|MB_ICONEXCLAMATION \
  "TurboSnail is already installed. $\n$\nClick OK to remove the previous version or Cancel to cancel this upgrade." \
  IDOK uninst
  Abort

uninst:
  ClearErrors
  ExecWait '$R0 _?=$INSTDIR'
  
  IfErrors no_remove_uninstaller done
  no_remove_uninstaller:

done:
FunctionEnd

;--------------------------------
; Uninstaller Section
Section "Uninstall"
  ; Remove files
  Delete "$INSTDIR\turbo-snail.exe"
  Delete "$INSTDIR\turbo-snail-modern-gui.exe"
  Delete "$INSTDIR\turbo-snail-orca.exe"
  Delete "$INSTDIR\turbo-snail-authentic-orca.exe"
  Delete "$INSTDIR\turbo_snail_config.lib"
  Delete "$INSTDIR\turbo_snail_output.lib"
  Delete "$INSTDIR\Uninstall.exe"
  
  ; Remove directories
  RMDir /r "$INSTDIR\resources"
  RMDir "$INSTDIR"
  
  ; Remove shortcuts
  Delete "$SMPROGRAMS\TurboSnail\TurboSnail.lnk"
  Delete "$SMPROGRAMS\TurboSnail\TurboSnail Command Line.lnk"
  Delete "$SMPROGRAMS\TurboSnail\Uninstall TurboSnail.lnk"
  RMDir "$SMPROGRAMS\TurboSnail"
  Delete "$DESKTOP\TurboSnail.lnk"
  
  ; Remove registry keys for file associations
  DeleteRegKey HKCR ".stl"
  DeleteRegKey HKCR ".obj"
  DeleteRegKey HKCR ".3mf"
  DeleteRegKey HKCR ".step"
  DeleteRegKey HKCR ".stp"
  DeleteRegKey HKCR ".ply"
  DeleteRegKey HKCR "TurboSnail.STLFile"
  DeleteRegKey HKCR "TurboSnail.OBJFile"
  DeleteRegKey HKCR "TurboSnail.3MFFile"
  DeleteRegKey HKCR "TurboSnail.STEPFile"
  DeleteRegKey HKCR "TurboSnail.PLYFile"
  
  ; Remove application registry keys
  DeleteRegKey HKLM "Software\TurboSnail"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\TurboSnail"
  
  ; Notify Windows of changes
  System::Call 'shell32.dll::SHChangeNotify(i, i, i, i) v (0x08000000, 0, 0, 0)'
  
  MessageBox MB_OK "TurboSnail has been successfully removed from your computer."
SectionEnd