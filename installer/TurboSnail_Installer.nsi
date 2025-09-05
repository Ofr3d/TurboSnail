;NSIS Modern User Interface
;TurboSnail Production Installer
;Written by Claude Code

;--------------------------------
;Include Modern UI

  !include "MUI2.nsh"

;--------------------------------
;General

  ;Name and file  
  Name "TurboSnail"
  OutFile "TurboSnail_Setup_v1.0.0.exe"
  Unicode True

  ;Default installation folder
  InstallDir "$PROGRAMFILES64\TurboSnail"
  
  ;Get installation folder from registry if available
  InstallDirRegKey HKCU "Software\TurboSnail" ""

  ;Request application privileges for Windows Vista
  RequestExecutionLevel admin

;--------------------------------
;Variables

  Var StartMenuFolder

;--------------------------------
;Interface Settings

  !define MUI_ABORTWARNING
  !define MUI_ICON "installer\icon.ico"
  !define MUI_UNICON "installer\icon.ico"

;--------------------------------
;Pages

  !insertmacro MUI_PAGE_LICENSE "LICENSE.txt"
  !insertmacro MUI_PAGE_COMPONENTS
  !insertmacro MUI_PAGE_DIRECTORY
  
  ;Start Menu Folder Page Configuration
  !define MUI_STARTMENUPAGE_REGISTRY_ROOT "HKCU" 
  !define MUI_STARTMENUPAGE_REGISTRY_KEY "Software\MakoSlicer" 
  !define MUI_STARTMENUPAGE_REGISTRY_VALUENAME "Start Menu Folder"
  
  !insertmacro MUI_PAGE_STARTMENU Application $StartMenuFolder
  
  !insertmacro MUI_PAGE_INSTFILES
  !insertmacro MUI_PAGE_FINISH
  
  !insertmacro MUI_UNPAGE_CONFIRM
  !insertmacro MUI_UNPAGE_INSTFILES

;--------------------------------
;Languages
 
  !insertmacro MUI_LANGUAGE "English"

;--------------------------------
;Installer Sections

Section "MakoSlicer Core" SecCore

  SetOutPath "$INSTDIR"
  
  ;Core executable and libraries
  File "build\Release\turbo-snail.exe"
  File "build\Release\*.dll"
  File "build\Release\*.lib"
  
  ;Documentation
  File "README.md"
  File "CLAUDE.md"
  
  ;Store installation folder
  WriteRegStr HKCU "Software\MakoSlicer" "" $INSTDIR
  
  ;Create uninstaller
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  
  ;Add to Add/Remove Programs
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MakoSlicer" \
                 "DisplayName" "Turbo Snail - MakoSlicer (Lightning-Fast 3D Slicer)"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MakoSlicer" \
                 "UninstallString" "$\"$INSTDIR\Uninstall.exe$\""
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MakoSlicer" \
                 "DisplayVersion" "1.0.0"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MakoSlicer" \
                 "Publisher" "MakoSlicer Development Team"
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MakoSlicer" \
                 "NoModify" 1
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MakoSlicer" \
                 "NoRepair" 1

SectionEnd

Section "Dashboard Applications" SecDashboard

  SetOutPath "$INSTDIR"
  
  ;Dashboard executables
  File "build\Release\turbo-snail-dashboard-console.exe"
  File "build\Release\turbo-snail-auto-demo.exe"
  File "build\Release\turbo-snail-benchmark.exe"
  
SectionEnd

Section "Test Models" SecModels

  SetOutPath "$INSTDIR\models"
  
  ;Test models for validation
  File "tests\3dbenchy.stl"
  File "tests\test_cube.3mf"
  File "tests\trophy-blank.stl"
  
SectionEnd

Section "Start Menu Shortcuts" SecStartMenu

  !insertmacro MUI_STARTMENU_WRITE_BEGIN Application
    
    ;Create shortcuts
    CreateDirectory "$SMPROGRAMS\$StartMenuFolder"
    CreateShortcut "$SMPROGRAMS\$StartMenuFolder\Turbo Snail.lnk" "$INSTDIR\turbo-snail.exe"
    CreateShortcut "$SMPROGRAMS\$StartMenuFolder\Turbo Snail Dashboard.lnk" "$INSTDIR\turbo-snail-dashboard-console.exe"  
    CreateShortcut "$SMPROGRAMS\$StartMenuFolder\Turbo Snail Demo.lnk" "$INSTDIR\turbo-snail-auto-demo.exe"
    CreateShortcut "$SMPROGRAMS\$StartMenuFolder\Turbo Snail Benchmark.lnk" "$INSTDIR\turbo-snail-benchmark.exe"
    CreateShortcut "$SMPROGRAMS\$StartMenuFolder\Uninstall.lnk" "$INSTDIR\Uninstall.exe"
  
  !insertmacro MUI_STARTMENU_WRITE_END

SectionEnd

Section "Desktop Shortcuts" SecDesktop

  CreateShortcut "$DESKTOP\Turbo Snail.lnk" "$INSTDIR\turbo-snail.exe"
  CreateShortcut "$DESKTOP\Turbo Snail Dashboard.lnk" "$INSTDIR\turbo-snail-dashboard-console.exe"

SectionEnd

Section "File Associations" SecFileAssoc

  ;Register .stl files
  WriteRegStr HKCR ".stl" "" "MakoSlicer.STL"
  WriteRegStr HKCR "MakoSlicer.STL" "" "STL 3D Model"
  WriteRegStr HKCR "MakoSlicer.STL\DefaultIcon" "" "$INSTDIR\turbo-snail.exe,0"
  WriteRegStr HKCR "MakoSlicer.STL\shell\open\command" "" "$\"$INSTDIR\turbo-snail.exe$\" $\"%1$\""
  
  ;Register .obj files
  WriteRegStr HKCR ".obj" "" "MakoSlicer.OBJ"
  WriteRegStr HKCR "MakoSlicer.OBJ" "" "OBJ 3D Model"
  WriteRegStr HKCR "MakoSlicer.OBJ\DefaultIcon" "" "$INSTDIR\turbo-snail.exe,0"
  WriteRegStr HKCR "MakoSlicer.OBJ\shell\open\command" "" "$\"$INSTDIR\turbo-snail.exe$\" $\"%1$\""
  
  ;Register .3mf files
  WriteRegStr HKCR ".3mf" "" "MakoSlicer.3MF"
  WriteRegStr HKCR "MakoSlicer.3MF" "" "3MF 3D Model"
  WriteRegStr HKCR "MakoSlicer.3MF\DefaultIcon" "" "$INSTDIR\turbo-snail.exe,0"
  WriteRegStr HKCR "MakoSlicer.3MF\shell\open\command" "" "$\"$INSTDIR\turbo-snail.exe$\" $\"%1$\""

SectionEnd

;--------------------------------
;Descriptions

  ;Language strings
  LangString DESC_SecCore ${LANG_ENGLISH} "MakoSlicer core application and libraries."
  LangString DESC_SecDashboard ${LANG_ENGLISH} "Dashboard applications for advanced control and monitoring."
  LangString DESC_SecModels ${LANG_ENGLISH} "Test models for validation and demonstration."
  LangString DESC_SecStartMenu ${LANG_ENGLISH} "Add shortcuts to the Start Menu."
  LangString DESC_SecDesktop ${LANG_ENGLISH} "Add shortcuts to the Desktop."
  LangString DESC_SecFileAssoc ${LANG_ENGLISH} "Associate 3D model files with MakoSlicer."

  ;Assign language strings to sections
  !insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
    !insertmacro MUI_DESCRIPTION_TEXT ${SecCore} $(DESC_SecCore)
    !insertmacro MUI_DESCRIPTION_TEXT ${SecDashboard} $(DESC_SecDashboard)
    !insertmacro MUI_DESCRIPTION_TEXT ${SecModels} $(DESC_SecModels)
    !insertmacro MUI_DESCRIPTION_TEXT ${SecStartMenu} $(DESC_SecStartMenu)
    !insertmacro MUI_DESCRIPTION_TEXT ${SecDesktop} $(DESC_SecDesktop)
    !insertmacro MUI_DESCRIPTION_TEXT ${SecFileAssoc} $(DESC_SecFileAssoc)
  !insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN

;--------------------------------
;Uninstaller Section

Section "Uninstall"

  ;Remove files
  Delete "$INSTDIR\turbo-snail.exe"
  Delete "$INSTDIR\turbo-snail-dashboard-console.exe"
  Delete "$INSTDIR\turbo-snail-auto-demo.exe"
  Delete "$INSTDIR\turbo-snail-benchmark.exe"
  Delete "$INSTDIR\*.dll"
  Delete "$INSTDIR\*.lib"
  Delete "$INSTDIR\README.md"
  Delete "$INSTDIR\CLAUDE.md"
  Delete "$INSTDIR\Uninstall.exe"
  
  ;Remove model files
  Delete "$INSTDIR\models\*.*"
  RMDir "$INSTDIR\models"

  ;Remove shortcuts
  Delete "$DESKTOP\MakoSlicer.lnk"
  Delete "$DESKTOP\MakoSlicer Dashboard.lnk"
  
  !insertmacro MUI_STARTMENU_GETFOLDER Application $StartMenuFolder
    
  Delete "$SMPROGRAMS\$StartMenuFolder\MakoSlicer.lnk"
  Delete "$SMPROGRAMS\$StartMenuFolder\MakoSlicer Dashboard.lnk"
  Delete "$SMPROGRAMS\$StartMenuFolder\MakoSlicer Demo.lnk"
  Delete "$SMPROGRAMS\$StartMenuFolder\MakoSlicer Benchmark.lnk"
  Delete "$SMPROGRAMS\$StartMenuFolder\Uninstall.lnk"
  RMDir "$SMPROGRAMS\$StartMenuFolder"
  
  ;Remove file associations
  DeleteRegKey HKCR "MakoSlicer.STL"
  DeleteRegKey HKCR "MakoSlicer.OBJ"
  DeleteRegKey HKCR "MakoSlicer.3MF"
  DeleteRegValue HKCR ".stl" ""
  DeleteRegValue HKCR ".obj" ""
  DeleteRegValue HKCR ".3mf" ""
  
  ;Remove registry keys
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MakoSlicer"
  DeleteRegKey HKCU "Software\MakoSlicer"

  ;Remove installation directory if empty
  RMDir "$INSTDIR"

SectionEnd