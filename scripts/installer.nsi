Unicode true
RequestExecutionLevel user
SetCompressor /SOLID zlib
Name "Pi Desktop"
OutFile "${OUTPUT}"
InstallDir "$LOCALAPPDATA\Programs\Pi Desktop"
BrandingText "Pi Desktop ${APP_VERSION}"
VIProductVersion "${APP_VERSION}.0"
VIAddVersionKey "ProductName" "Pi Desktop"
VIAddVersionKey "FileDescription" "Pi Desktop Setup"
VIAddVersionKey "FileVersion" "${APP_VERSION}"
VIAddVersionKey "LegalCopyright" "Pi Desktop contributors"
!include "MUI2.nsh"
!include "x64.nsh"
!define MUI_ICON "${STAGE}/resources/app/build/pi.ico"
!define MUI_UNICON "${STAGE}/resources/app/build/pi.ico"
!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TITLE "Set up Pi Desktop"
!define MUI_WELCOMEPAGE_TEXT "Install Pi Desktop for your Windows account. The app includes a local Pi engine. You can connect a model or use a managed Pi installation in WSL after setup.$\r$\n$\r$\nPlease close Pi Desktop before updating. Your sessions and settings are stored separately."
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\runtime\Pi Desktop.exe"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!define KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\PiDesktop"
Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_OK "Pi Desktop requires 64-bit Windows."
    Abort
  ${EndIf}
FunctionEnd
Section "Install"
  SetShellVarContext current
  SetOutPath "$INSTDIR\runtime"
  File /r "${STAGE}/*"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateShortcut "$SMPROGRAMS\Pi Desktop.lnk" "$INSTDIR\runtime\Pi Desktop.exe"
  CreateShortcut "$DESKTOP\Pi Desktop.lnk" "$INSTDIR\runtime\Pi Desktop.exe"
  WriteRegStr HKCU "${KEY}" "DisplayName" "Pi Desktop"
  WriteRegStr HKCU "${KEY}" "DisplayVersion" "${APP_VERSION}"
  WriteRegStr HKCU "${KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${KEY}" "DisplayIcon" "$INSTDIR\runtime\Pi Desktop.exe"
  WriteRegStr HKCU "${KEY}" "UninstallString" '$\"$INSTDIR\Uninstall.exe$\"'
  WriteRegDWORD HKCU "${KEY}" "NoModify" 1
  WriteRegDWORD HKCU "${KEY}" "NoRepair" 1
SectionEnd
Section "Uninstall"
  SetShellVarContext current
  Delete "$SMPROGRAMS\Pi Desktop.lnk"
  Delete "$DESKTOP\Pi Desktop.lnk"
  DeleteRegKey HKCU "${KEY}"
  IfFileExists "$INSTDIR\runtime\Pi Desktop.exe" 0 +2
  RMDir /r "$INSTDIR\runtime"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
SectionEnd
