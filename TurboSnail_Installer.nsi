; TurboSnail - Professional 3D Printing Slicer Installer
; Built with Dear ImGui modern styled interface

!define APPNAME "TurboSnail"
!define COMPANYNAME "Mako Family"
!define DESCRIPTION "Professional 3D Printing Slicer with OrcaSlicer-style Interface"
!define VERSIONMAJOR 1
!define VERSIONMINOR 0
!define VERSIONBUILD 0

RequestExecutionLevel admin

InstallDir "$PROGRAMFILES64\${APPNAME}"

Name "${APPNAME}"
Icon "assets\mako_icon.ico"
outFile "TurboSnail_Setup.exe"

!include LogicLib.nsh

page components
page directory
page instfiles

UninstPage uninstConfirm
UninstPage instfiles

section "TurboSnail Core" SecCore
    setOutPath $INSTDIR
    
    ; Main application files
    file "build\Release\turbo-snail-gui.exe"
    file "build\Release\*.dll"
    file "build\Release\*.lib"
    
    ; Create shortcuts
    createDirectory "$SMPROGRAMS\${COMPANYNAME}"
    createShortCut "$SMPROGRAMS\${COMPANYNAME}\${APPNAME}.lnk" "$INSTDIR\turbo-snail-gui.exe"
    createShortCut "$DESKTOP\${APPNAME}.lnk" "$INSTDIR\turbo-snail-gui.exe"
    
    ; Registry keys for uninstaller
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "DisplayName" "${APPNAME}"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "UninstallString" "$INSTDIR\uninstall.exe"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "QuietUninstallString" "$INSTDIR\uninstall.exe /S"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "DisplayIcon" "$INSTDIR\turbo-snail-gui.exe"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "Publisher" "${COMPANYNAME}"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "DisplayVersion" "${VERSIONMAJOR}.${VERSIONMINOR}.${VERSIONBUILD}"
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "VersionMajor" ${VERSIONMAJOR}
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "VersionMinor" ${VERSIONMINOR}
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "NoModify" 1
    WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "NoRepair" 1
    
    ; Create uninstaller
    writeUninstaller "$INSTDIR\uninstall.exe"
sectionEnd

section "Sample 3D Models" SecModels
    setOutPath "$INSTDIR\examples"
    
    ; Include test models
    file "tests\3dbenchy.stl"
    file "tests\test_cube.3mf"
    file "tests\trophy-blank.stl"
sectionEnd

section "Documentation" SecDocs
    setOutPath "$INSTDIR\docs"
    
    ; Documentation files
    file "CLAUDE.md"
    file "README.md"
sectionEnd

; Uninstaller
section "Uninstall"
    ; Remove files
    delete "$INSTDIR\turbo-snail-gui.exe"
    delete "$INSTDIR\*.dll"
    delete "$INSTDIR\*.lib"
    delete "$INSTDIR\uninstall.exe"
    
    ; Remove shortcuts
    delete "$SMPROGRAMS\${COMPANYNAME}\${APPNAME}.lnk"
    delete "$DESKTOP\${APPNAME}.lnk"
    rmDir "$SMPROGRAMS\${COMPANYNAME}"
    
    ; Remove registry keys
    DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}"
    
    ; Remove directories
    rmDir /r "$INSTDIR\examples"
    rmDir /r "$INSTDIR\docs"
    rmDir "$INSTDIR"
sectionEnd