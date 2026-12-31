; The Windows installer: tools/make-setup.sh runs it, after ./build.sh windows
Unicode true
ManifestDPIAware true
RequestExecutionLevel admin
SetCompressor /SOLID lzma
!include MUI2.nsh
!include x64.nsh
Name "Complex"
OutFile "..\Complex-setup.exe"
InstallDir "$PROGRAMFILES64\Sonomika\Complex"
BrandingText "Sonomika"
VIProductVersion "${VERSION}.0"
VIAddVersionKey ProductName "Complex"
VIAddVersionKey CompanyName "Sonomika"
VIAddVersionKey FileDescription "Complex installer"
VIAddVersionKey LegalCopyright "Sonomika"
VIAddVersionKey FileVersion "${VERSION}"
!define UNINST "Software\Microsoft\Windows\CurrentVersion\Uninstall\Sonomika Complex"
!define MUI_ABORTWARNING
!define MUI_FINISHPAGE_TITLE "Complex is installed"
!define MUI_FINISHPAGE_TEXT "Let your music program scan for plugins again. Complex is also in the Start menu, as a program of its own."
!insertmacro MUI_PAGE_LICENSE "..\tools\licence.txt"
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"

Function .onInit
    ${IfNot} ${RunningX64}
        MessageBox MB_ICONSTOP "Complex needs 64-bit Windows." /SD IDOK
        Abort
    ${EndIf}
    SetRegView 64
FunctionEnd
Function un.onInit
    SetRegView 64
FunctionEnd

Section "VST3 plugin"
    SetOutPath "$COMMONFILES64\VST3\Complex.vst3\Contents\x86_64-win"
    File "..\bin\Complex.vst3\Contents\x86_64-win\Complex.vst3"
SectionEnd
Section "CLAP plugin"
    SetOutPath "$COMMONFILES64\CLAP"
    File "..\bin\Complex.clap"
SectionEnd
Section "Program (no host needed)"
    SetOutPath "$INSTDIR"
    File "..\bin\Complex.exe"
    SetShellVarContext all
    CreateShortcut "$SMPROGRAMS\Complex.lnk" "$INSTDIR\Complex.exe"
SectionEnd
Section "-always"
    SetOutPath "$INSTDIR"
    File "..\bin\Licence.txt"
    File "..\bin\Notices.txt"
    WriteUninstaller "$INSTDIR\Uninstall.exe"
    WriteRegStr HKLM "${UNINST}" DisplayName "Complex"
    WriteRegStr HKLM "${UNINST}" DisplayVersion "${VERSION}"
    WriteRegStr HKLM "${UNINST}" Publisher "Sonomika"
    WriteRegStr HKLM "${UNINST}" UninstallString '"$INSTDIR\Uninstall.exe"'
    WriteRegStr HKLM "${UNINST}" QuietUninstallString '"$INSTDIR\Uninstall.exe" /S'
    WriteRegDWORD HKLM "${UNINST}" NoModify 1
    WriteRegDWORD HKLM "${UNINST}" NoRepair 1
SectionEnd

; only what was installed, by name; a folder goes only when it is empty. The user's own presets are never touched
Section "Uninstall"
    SetShellVarContext all
    Delete "$COMMONFILES64\VST3\Complex.vst3\Contents\x86_64-win\Complex.vst3"
    RMDir "$COMMONFILES64\VST3\Complex.vst3\Contents\x86_64-win"
    RMDir "$COMMONFILES64\VST3\Complex.vst3\Contents"
    RMDir "$COMMONFILES64\VST3\Complex.vst3"
    Delete "$COMMONFILES64\CLAP\Complex.clap"
    Delete "$SMPROGRAMS\Complex.lnk"
    Delete "$INSTDIR\Complex.exe"
    Delete "$INSTDIR\Licence.txt"
    Delete "$INSTDIR\Notices.txt"
    Delete "$INSTDIR\Uninstall.exe"
    RMDir "$INSTDIR"
    RMDir "$PROGRAMFILES64\Sonomika"
    DeleteRegKey HKLM "${UNINST}"
SectionEnd
