Unicode true
!include "MUI2.nsh"
Name "Purrlyphony"
OutFile "Purrlyphony-0.1.0-Windows-Setup.exe"
InstallDir "$PROGRAMFILES64\Studio 87\Purrlyphony"
RequestExecutionLevel admin
SetCompressor /SOLID lzma
!define MUI_ICON "icon.ico"
!define MUI_UNICON "icon.ico"
!define MUI_DIRECTORYPAGE_TEXT_TOP "The standalone program goes in this folder. The VST3 plugin goes to Common Files\VST3, where every DAW looks."
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!define UK "Software\Microsoft\Windows\CurrentVersion\Uninstall\Purrlyphony"
Section
  SetRegView 64
  SetOutPath "$INSTDIR"
  File "Purrlyphony.exe"
  File "icon.ico"
  File "LICENSE.txt"
  File "Purrlyphony-manual.pdf"
  RMDir /r "$COMMONFILES64\VST3\Purrlyphony.vst3"
  SetOutPath "$COMMONFILES64\VST3\Purrlyphony.vst3\Contents\x86_64-win"
  File "Purrlyphony.vst3"
  SetOutPath "$INSTDIR"
  SetShellVarContext all
  CreateDirectory "$SMPROGRAMS\Studio 87\Purrlyphony"
  CreateShortcut "$SMPROGRAMS\Studio 87\Purrlyphony\Purrlyphony.lnk" "$INSTDIR\Purrlyphony.exe" "" "$INSTDIR\icon.ico"
  CreateShortcut "$SMPROGRAMS\Studio 87\Purrlyphony\Manual.lnk" "$INSTDIR\Purrlyphony-manual.pdf"
  CreateShortcut "$SMPROGRAMS\Studio 87\Purrlyphony\Uninstall.lnk" "$INSTDIR\Uninstall.exe"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  WriteRegStr HKLM "${UK}" "DisplayName" "Purrlyphony"
  WriteRegStr HKLM "${UK}" "DisplayVersion" "0.1.0"
  WriteRegStr HKLM "${UK}" "Publisher" "Studio 87"
  WriteRegStr HKLM "${UK}" "DisplayIcon" "$INSTDIR\icon.ico"
  WriteRegStr HKLM "${UK}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
SectionEnd
Section "Uninstall"
  SetRegView 64
  SetShellVarContext all
  RMDir /r "$COMMONFILES64\VST3\Purrlyphony.vst3"
  Delete "$INSTDIR\Purrlyphony.exe"
  Delete "$INSTDIR\icon.ico"
  Delete "$INSTDIR\LICENSE.txt"
  Delete "$INSTDIR\Purrlyphony-manual.pdf"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  RMDir "$PROGRAMFILES64\Studio 87"
  RMDir /r "$SMPROGRAMS\Studio 87\Purrlyphony"
  RMDir "$SMPROGRAMS\Studio 87"
  DeleteRegKey HKLM "${UK}"
  SetShellVarContext current
  IfSilent keep
  MessageBox MB_YESNO|MB_DEFBUTTON2 "Also delete the sounds you saved?" IDNO keep
  RMDir /r "$APPDATA\Studio 87\Purrlyphony"
  RMDir "$APPDATA\Studio 87"
  keep:
SectionEnd
