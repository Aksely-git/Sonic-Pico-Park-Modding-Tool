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
  WriteRegStr HKCU "Software\Classes\.sppproj" "" "SPPModdingTool.Project"
  WriteRegStr HKCU "Software\Classes\SPPModdingTool.Project" "" "SPP Modding Tool Project"
  WriteRegStr HKCU "Software\Classes\SPPModdingTool.Project\DefaultIcon" "" "$INSTDIR\SppModdingTool.exe,-3"
  WriteRegStr HKCU "Software\Classes\SPPModdingTool.Project\shell\open\command" "" '"$INSTDIR\SppModdingTool.exe" "%1"'
  System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
  WriteUninstaller "$INSTDIR\uninstall.exe"
  CreateShortcut "$DESKTOP\${N}.lnk" "$INSTDIR\SppModdingTool.exe"
  CreateShortcut "$SMPROGRAMS\${N}.lnk" "$INSTDIR\SppModdingTool.exe"
  WriteRegStr HKCU "${U}" "DisplayName" "${N}"
  WriteRegStr HKCU "${U}" "DisplayVersion" "2.1"
  WriteRegStr HKCU "${U}" "Publisher" "Aksely_"
  WriteRegStr HKCU "${U}" "UninstallString" '"$INSTDIR\uninstall.exe"'
SectionEnd
Section "Uninstall"
  DeleteRegKey HKCU "Software\Classes\SPPModdingTool.Project"
  DeleteRegValue HKCU "Software\Classes\.sppproj" ""
  DeleteRegKey /ifempty HKCU "Software\Classes\.sppproj"
  System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
  Delete "$INSTDIR\SppModdingTool.exe"
  Delete "$INSTDIR\uninstall.exe"
  RMDir "$INSTDIR"
  Delete "$DESKTOP\${N}.lnk"
  Delete "$SMPROGRAMS\${N}.lnk"
  DeleteRegKey HKCU "${U}"
  DeleteRegKey HKCU "Software\SPPModdingTool"
SectionEnd
