Unicode true
RequestExecutionLevel user
Name "Almanac"
OutFile "..\build\Almanac-Setup.exe"
InstallDir "$LOCALAPPDATA\Programs\Almanac"
Icon "almanac.ico"
UninstallIcon "almanac.ico"
LicenseData "..\LICENSE"
Page license
Page instfiles
UninstPage uninstConfirm
UninstPage instfiles

!define UNINSTALL "Software\Microsoft\Windows\CurrentVersion\Uninstall\Almanac"

!macro StopWaiter
  System::Call 'kernel32::OpenEventW(i 2, i 0, w "Local\AlmanacStopWaiter") p.r0'
  StrCmp $0 0 done
  System::Call 'kernel32::SetEvent(p r0)'
  System::Call 'kernel32::CloseHandle(p r0)'
  StrCpy $1 50
  check:
    Sleep 100
    System::Call 'kernel32::OpenEventW(i 2, i 0, w "Local\AlmanacStopWaiter") p.r0'
    StrCmp $0 0 done
    System::Call 'kernel32::CloseHandle(p r0)'
    IntOp $1 $1 - 1
    IntCmp $1 0 done check check
  done:
!macroend

Section
  !insertmacro StopWaiter
  SetOutPath "$INSTDIR"
  File /r "..\build\stage\*"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateShortcut "$SMPROGRAMS\Almanac.lnk" "$INSTDIR\almanac.exe"
  WriteRegStr HKCU "${UNINSTALL}" "DisplayName" "Almanac"
  WriteRegStr HKCU "${UNINSTALL}" "DisplayIcon" "$INSTDIR\almanac.exe"
  WriteRegStr HKCU "${UNINSTALL}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  ReadRegStr $0 HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "Almanac"
  StrCmp $0 '"$INSTDIR\almanac.exe" --wait' 0 +2
    Exec '"$INSTDIR\almanac.exe" --wait'
SectionEnd

Section "Uninstall"
  !insertmacro StopWaiter
  DeleteRegValue HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "Almanac"
  DeleteRegKey HKCU "${UNINSTALL}"
  Delete "$SMPROGRAMS\Almanac.lnk"
  StrCmp $INSTDIR "$LOCALAPPDATA\Programs\Almanac" 0 +2
    RMDir /r "$INSTDIR"
SectionEnd
