Unicode true
!include "MUI2.nsh"
Name "MeowPoly"
!ifndef VERSION
!define VERSION "0.3.0"
!endif
OutFile "MeowPoly-${VERSION}-Windows-Setup.exe"
InstallDir "$PROGRAMFILES64\Studio 87\MeowPoly"
RequestExecutionLevel admin
SetCompressor /SOLID lzma
!define MUI_ICON "icon.ico"
!define MUI_UNICON "icon.ico"
!define MUI_DIRECTORYPAGE_TEXT_TOP "The standalone program goes in this folder. The VST3 and CLAP plugins go to Common Files\VST3 and Common Files\CLAP, where DAWs look."
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!define UK "Software\Microsoft\Windows\CurrentVersion\Uninstall\MeowPoly"
Section
  SetRegView 64
  ; the first test build was called Purrlyphony: take it away so it does not show up twice
  RMDir /r "$COMMONFILES64\VST3\Purrlyphony.vst3"
  RMDir /r "$PROGRAMFILES64\Studio 87\Purrlyphony"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\Purrlyphony"
  SetOutPath "$INSTDIR"
  File "MeowPoly.exe"
  File "icon.ico"
  File "LICENSE.txt"
  File "MeowPoly-manual.pdf"
  RMDir /r "$COMMONFILES64\VST3\MeowPoly.vst3"
  SetOutPath "$COMMONFILES64\VST3\MeowPoly.vst3\Contents\x86_64-win"
  File "MeowPoly.vst3"
  SetOutPath "$COMMONFILES64\CLAP"
  File "MeowPoly.clap"
  SetOutPath "$INSTDIR"
  SetShellVarContext all
  RMDir /r "$SMPROGRAMS\Studio 87\Purrlyphony"
  CreateDirectory "$SMPROGRAMS\Studio 87\MeowPoly"
  CreateShortcut "$SMPROGRAMS\Studio 87\MeowPoly\MeowPoly.lnk" "$INSTDIR\MeowPoly.exe" "" "$INSTDIR\icon.ico"
  CreateShortcut "$SMPROGRAMS\Studio 87\MeowPoly\Manual.lnk" "$INSTDIR\MeowPoly-manual.pdf"
  CreateShortcut "$SMPROGRAMS\Studio 87\MeowPoly\Uninstall.lnk" "$INSTDIR\Uninstall.exe"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  WriteRegStr HKLM "${UK}" "DisplayName" "MeowPoly"
  WriteRegStr HKLM "${UK}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "${UK}" "Publisher" "Studio 87"
  WriteRegStr HKLM "${UK}" "DisplayIcon" "$INSTDIR\icon.ico"
  WriteRegStr HKLM "${UK}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
SectionEnd
Section "Uninstall"
  SetRegView 64
  SetShellVarContext all
  RMDir /r "$COMMONFILES64\VST3\MeowPoly.vst3"
  Delete "$COMMONFILES64\CLAP\MeowPoly.clap"
  RMDir "$COMMONFILES64\CLAP"
  Delete "$INSTDIR\MeowPoly.exe"
  Delete "$INSTDIR\icon.ico"
  Delete "$INSTDIR\LICENSE.txt"
  Delete "$INSTDIR\MeowPoly-manual.pdf"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  RMDir "$PROGRAMFILES64\Studio 87"
  RMDir /r "$SMPROGRAMS\Studio 87\MeowPoly"
  RMDir "$SMPROGRAMS\Studio 87"
  DeleteRegKey HKLM "${UK}"
  SetShellVarContext current
  IfSilent keep
  MessageBox MB_YESNO|MB_DEFBUTTON2 "Also delete the sounds you saved?" IDNO keep
  RMDir /r "$APPDATA\Studio 87\MeowPoly"
  RMDir "$APPDATA\Studio 87"
  keep:
SectionEnd
