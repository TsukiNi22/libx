; Edition:
;;  24/12/2026 by Tsukini
;
; File Name:
;;  setup.nsi
;
; File Description:
;;  NSIS installer of an xsuite program, built by ci/scripts/make-setup.sh with the settings it generates for the
;;  program (${CONFIG}): Program Files, Start menu, "Apps and features", /S to install and uninstall, the user data
;;  is kept, a folder which holds something else is refused (exit code 2), only its own files are removed, a
;;  running program is never stopped

Unicode true
SetCompressor /SOLID lzma
SetCompressorDictSize 64
RequestExecutionLevel admin

!include "MUI2.nsh"
!include "x64.nsh"
!include "FileFunc.nsh"
!include "Sections.nsh"
!include "${CONFIG}"

!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APP_NAME}"
!define APP_KEY "Software\${APP_NAME}"
!define ENVIRONMENT "HKLM:\SYSTEM\CurrentControlSet\Control\Session Manager\Environment"
; the PATH is never read by NSIS (cut at 1024 characters) and stays REG_EXPAND_SZ, the folder is given by X_INSTDIR
!define POWERSHELL `"$SYSDIR\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command`
!define READ_PATH "$$ErrorActionPreference = 'Stop'; $$d = $$env:X_INSTDIR; $$p = @((Get-Item '${ENVIRONMENT}').GetValue('Path', '', 'DoNotExpandEnvironmentNames') -split ';' -ne '' -ne $$d)"
!define WRITE_PATH "Set-ItemProperty -LiteralPath '${ENVIRONMENT}' -Name Path -Type ExpandString -Value"

Name "${APP_NAME}"
OutFile "${OUTFILE}"

VIProductVersion "${VERSION_4}"
VIAddVersionKey "ProductName" "${APP_NAME}"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "FileDescription" "${APP_NAME} setup"
VIAddVersionKey "CompanyName" "${PUBLISHER}"
VIAddVersionKey "LegalCopyright" "${PUBLISHER}"

!ifdef APP_ICON
    !define MUI_ICON "${APP_ICON}"
    !define MUI_UNICON "${APP_ICON}"
!endif
!define MUI_ABORTWARNING

!insertmacro MUI_PAGE_WELCOME
!ifdef LICENSE_FILE
    !insertmacro MUI_PAGE_LICENSE "${LICENSE_FILE}"
!endif
!ifdef APP_AUTOSTART
    !insertmacro MUI_PAGE_COMPONENTS
!endif
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!ifdef APP_RUN
    !define MUI_FINISHPAGE_RUN
    !define MUI_FINISHPAGE_RUN_TEXT "$(X_START)"
    !define MUI_FINISHPAGE_RUN_FUNCTION StartApp
!endif
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "French"

LangString X_NEEDS_64 ${LANG_ENGLISH} "${APP_NAME} needs a 64-bit Windows."
LangString X_NEEDS_64 ${LANG_FRENCH} "${APP_NAME} nécessite un Windows 64 bits."
LangString X_RUNNING ${LANG_ENGLISH} "${APP_NAME} is running.$\r$\nClose it, then click Retry."
LangString X_RUNNING ${LANG_FRENCH} "${APP_NAME} est en cours d'exécution.$\r$\nFermez-le puis cliquez sur Réessayer."
LangString X_NOT_EMPTY ${LANG_ENGLISH} "$INSTDIR is not empty: choose a folder of its own for ${APP_NAME}."
LangString X_NOT_EMPTY ${LANG_FRENCH} "$INSTDIR n'est pas vide : choisissez un dossier réservé à ${APP_NAME}."
LangString X_PATH_FAILED ${LANG_ENGLISH} "The PATH could not be changed for the install folder."
LangString X_PATH_FAILED ${LANG_FRENCH} "Le PATH n'a pas pu être modifié pour le dossier d'installation."
LangString X_UNINSTALL ${LANG_ENGLISH} "Uninstall ${APP_NAME}"
LangString X_UNINSTALL ${LANG_FRENCH} "Désinstaller ${APP_NAME}"
LangString X_START ${LANG_ENGLISH} "Start ${APP_NAME}"
LangString X_START ${LANG_FRENCH} "Lancer ${APP_NAME}"
LangString X_AUTOSTART ${LANG_ENGLISH} "Start with Windows"
LangString X_AUTOSTART ${LANG_FRENCH} "Démarrer avec Windows"
LangString X_AUTOSTART_DESC ${LANG_ENGLISH} "Start ${APP_NAME} when a user signs in."
LangString X_AUTOSTART_DESC ${LANG_FRENCH} "Lancer ${APP_NAME} à l'ouverture de session."

; A file which runs cannot be opened for writing: the user closes the program, it is never stopped
!macro REQUIRE_CLOSED_FUNCTION PREFIX
Function ${PREFIX}RequireClosed
    Exch $1
    Push $0
    check:
    IfFileExists "$INSTDIR\$1" 0 done
    ClearErrors
    FileOpen $0 "$INSTDIR\$1" a
    IfErrors 0 opened
    MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "$(X_RUNNING)" /SD IDCANCEL IDRETRY check
    SetErrorLevel 2
    Abort
    opened:
    FileClose $0
    done:
    Pop $0
    Pop $1
FunctionEnd
!macroend
!insertmacro REQUIRE_CLOSED_FUNCTION ""
!insertmacro REQUIRE_CLOSED_FUNCTION "un."

!ifdef APP_RUN
; Through explorer, so the program does not keep the rights of the installer
Function StartApp
    Exec `"$WINDIR\explorer.exe" "$SMPROGRAMS\${APP_NAME}\${APP_RUN}.lnk"`
FunctionEnd
!endif

Section "${APP_NAME}" SecMain
    SectionIn RO
    ; A folder of its own or an update: never mixed with the files of something else
    ${DirState} "$INSTDIR" $0
    ${If} $0 == 1
    ${AndIfNot} ${FileExists} "${APP_EXE}"
        MessageBox MB_OK|MB_ICONSTOP "$(X_NOT_EMPTY)" /SD IDOK
        SetErrorLevel 2
        Abort
    ${EndIf}
    !insertmacro X_REQUIRE_CLOSED ""

    ; The former version removes its own files, so none stays for good. Only an uninstaller known to follow a
    ; list is run (marker of the version installed here): an older one could wipe the whole folder
    ReadRegStr $0 HKLM "${APP_KEY}" "ListUninstall"
    StrCmp $0 "" overwrite
    ReadRegStr $1 HKLM "${UNINSTALL_KEY}" "DisplayVersion"
    StrCmp $0 $1 0 overwrite
    ReadRegStr $0 HKLM "${APP_KEY}" "InstallDir"
    StrCmp $0 $INSTDIR 0 overwrite
    IfFileExists "$INSTDIR\uninstall.exe" 0 overwrite
    ExecWait '"$INSTDIR\uninstall.exe" /S /UPDATE _?=$INSTDIR'
    overwrite:

    SetOutPath "$INSTDIR"
    File /r "${SOURCE}\*"
    WriteUninstaller "$INSTDIR\uninstall.exe"
    SetOutPath "$INSTDIR" ; working folder of the shortcuts

!ifdef APP_RUN
    CreateDirectory "$SMPROGRAMS\${APP_NAME}"
    Delete "$SMPROGRAMS\${APP_NAME}\*.lnk"
    !insertmacro X_SHORTCUTS
    CreateShortcut "$SMPROGRAMS\${APP_NAME}\$(X_UNINSTALL).lnk" "$INSTDIR\uninstall.exe"
!endif

    WriteRegStr HKLM "${APP_KEY}" "InstallDir" "$INSTDIR"
    WriteRegStr HKLM "${APP_KEY}" "ListUninstall" "${VERSION}" ; its uninstaller can be run by an update
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayName" "${APP_NAME}"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayVersion" "${VERSION}"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "Publisher" "${PUBLISHER}"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "URLInfoAbout" "${APP_URL}"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayIcon" "${DISPLAY_ICON}"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
    WriteRegStr HKLM "${UNINSTALL_KEY}" "QuietUninstallString" '"$INSTDIR\uninstall.exe" /S'
    WriteRegDWORD HKLM "${UNINSTALL_KEY}" "EstimatedSize" ${SIZE_KB}
    WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoModify" 1
    WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoRepair" 1

!ifdef HAS_FIREWALL
    nsExec::ExecToLog `"$SYSDIR\netsh.exe" advfirewall firewall delete rule name="${APP_NAME}"`
    Pop $0
    !insertmacro X_FIREWALL
!endif

!ifdef ADD_PATH
    System::Call 'Kernel32::SetEnvironmentVariable(t "X_INSTDIR", t "$INSTDIR")i'
    nsExec::ExecToLog `${POWERSHELL} "${READ_PATH}; ${WRITE_PATH} (($$p + $$d) -join ';')"`
    Pop $0
    StrCmp $0 "0" path_done
    MessageBox MB_OK|MB_ICONEXCLAMATION "$(X_PATH_FAILED)" /SD IDOK
    SetErrorLevel 3
    path_done:
    SendMessage ${HWND_BROADCAST} ${WM_WININICHANGE} 0 "STR:Environment" /TIMEOUT=5000
!endif
SectionEnd

!ifdef APP_AUTOSTART
Section /o "$(X_AUTOSTART)" SecAutostart
    !insertmacro X_AUTOSTART
SectionEnd

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
    !insertmacro MUI_DESCRIPTION_TEXT ${SecAutostart} "$(X_AUTOSTART_DESC)"
!insertmacro MUI_FUNCTION_DESCRIPTION_END
!endif

Function .onInit
    ${IfNot} ${RunningX64}
        MessageBox MB_OK|MB_ICONSTOP "$(X_NEEDS_64)" /SD IDOK
        SetErrorLevel 4
        Abort
    ${EndIf}
    SetRegView 64
    SetShellVarContext all
    ; /D= if given, else where it already is, else Program Files
    StrCmp $INSTDIR "" 0 done
    ReadRegStr $INSTDIR HKLM "${APP_KEY}" "InstallDir"
    StrCmp $INSTDIR "" 0 done
    StrCpy $INSTDIR "$PROGRAMFILES64\${APP_NAME}"
    done:
!ifdef APP_AUTOSTART
    ; an update keeps the choice which was made
    IfFileExists "$SMSTARTUP\${APP_NAME}.lnk" 0 +2
    SectionSetFlags ${SecAutostart} ${SF_SELECTED}
!endif
FunctionEnd

Function un.onInit
    SetRegView 64
    SetShellVarContext all
FunctionEnd

Section "Uninstall"
    !insertmacro X_REQUIRE_CLOSED "un."

!ifdef HAS_UNINSTALL_HOOK
    ; what the program set up itself (a task, a value of Run) stays when the next version replaces it
    ${GetParameters} $0
    ClearErrors
    ${GetOptions} $0 "/UPDATE" $1
    IfErrors 0 hook_done
    !insertmacro X_BEFORE_UNINSTALL
    hook_done:
!endif

!ifdef HAS_FIREWALL
    nsExec::ExecToLog `"$SYSDIR\netsh.exe" advfirewall firewall delete rule name="${APP_NAME}"`
    Pop $0
!endif

!ifdef ADD_PATH
    System::Call 'Kernel32::SetEnvironmentVariable(t "X_INSTDIR", t "$INSTDIR")i'
    nsExec::ExecToLog `${POWERSHELL} "${READ_PATH}; ${WRITE_PATH} ($$p -join ';')"`
    Pop $0
    StrCmp $0 "0" path_done
    MessageBox MB_OK|MB_ICONEXCLAMATION "$(X_PATH_FAILED)" /SD IDOK
    path_done:
    SendMessage ${HWND_BROADCAST} ${WM_WININICHANGE} 0 "STR:Environment" /TIMEOUT=5000
!endif

    Delete "$SMSTARTUP\${APP_NAME}.lnk"
    Delete "$SMPROGRAMS\${APP_NAME}\*.lnk"
    RMDir "$SMPROGRAMS\${APP_NAME}"

    ; Only what was installed, a folder which holds something else stays
    !insertmacro X_REMOVE_FILES
    Delete "$INSTDIR\uninstall.exe"
    RMDir "$INSTDIR"

    DeleteRegKey HKLM "${UNINSTALL_KEY}"
    DeleteRegKey HKLM "${APP_KEY}"
SectionEnd
