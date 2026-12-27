Unicode true
!include "MUI2.nsh"
!define N "Sonic Pico Park Modding Tool"
!define MUI_ICON "assets\app.ico"
!define MUI_UNICON "assets\app.ico"
!define U "Software\Microsoft\Windows\CurrentVersion\Uninstall\SPPModdingTool"
Name "${N}"
OutFile "SPP-Modding-Tool-Setup.exe"
InstallDir "$LOCALAPPDATA\Programs\SPP Modding Tool"
RequestExecutionLevel user
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\SppModdingTool.exe"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "Russian"
!insertmacro MUI_LANGUAGE "English"
Section
  SetOutPath $INSTDIR
  File "SppModdingTool.exe"
  WriteUninstaller "$INSTDIR\uninstall.exe"
  CreateShortcut "$DESKTOP\${N}.lnk" "$INSTDIR\SppModdingTool.exe"
  CreateShortcut "$SMPROGRAMS\${N}.lnk" "$INSTDIR\SppModdingTool.exe"
  WriteRegStr HKCU "${U}" "DisplayName" "${N}"
  WriteRegStr HKCU "${U}" "DisplayVersion" "1.0"
  WriteRegStr HKCU "${U}" "Publisher" "Aksely_"
  WriteRegStr HKCU "${U}" "UninstallString" '"$INSTDIR\uninstall.exe"'
SectionEnd
Section "Uninstall"
  Delete "$INSTDIR\SppModdingTool.exe"
  Delete "$INSTDIR\uninstall.exe"
  RMDir "$INSTDIR"
  Delete "$DESKTOP\${N}.lnk"
  Delete "$SMPROGRAMS\${N}.lnk"
  DeleteRegKey HKCU "${U}"
  DeleteRegKey HKCU "Software\SPPModdingTool"
SectionEnd
