; Felix installer (Inno Setup 6)
;
; Installs Felix (32-bit) and its Word, Excel and PowerPoint add-ins (64-bit,
; for 64-bit Office), the Visual C++ runtimes they need, and registers Felix's
; COM server and the add-ins.
;
; Build the binaries first (tools\build-installer.ps1 does everything):
;   Felix\Felix.vcxproj                       Unicode_Release | Win32
;   Felix\EngResource, Felix\JpnResource      Unicode_Release | Win32
;   <App>Assist\<App>Assist\<App>Assist.vcxproj  Release | x64
; then compile this script:  ISCC /DVcRedist=<folder with the vc_redist exes> setup\FelixSetup.iss
;
; The uninstaller removes only what this installer put in place. It leaves
; each user's %LOCALAPPDATA%\Felix (settings, customized templates, logs) and
; their memories and glossaries alone.

; Each of these can be set from the command line, e.g.
;   ISCC /DAppVersion=3.0.2 /DVcRedist=<folder> setup\FelixSetup.iss
; (tools\build-installer.ps1 and the GitHub Actions workflows do this.)
#ifndef AppVersion
  #define AppVersion "3.1.3"
#endif
; Repo root, which holds the built binaries.
#ifndef SourceDir
  #define SourceDir ".."
#endif
#define Root SourceDir
#define FelixBin Root + "\Felix\Unicode_Release"
; Folder with vc_redist.x86.exe and vc_redist.x64.exe (Microsoft-signed).
#ifndef VcRedist
  #error Define VcRedist: the folder with vc_redist.x86.exe and vc_redist.x64.exe (tools\build-installer.ps1 does this)
#endif

[Setup]
AppId={{98802423-6787-4122-BCEC-08CC2E12F18E}
AppName=Felix
AppVersion={#AppVersion}
AppVerName=Felix {#AppVersion}
AppPublisher=Ryan Ginstrom
AppPublisherURL=https://github.com/ginstrom/felix-cat
AppSupportURL=https://github.com/ginstrom/felix-cat/issues
AppUpdatesURL=https://github.com/ginstrom/felix-cat/releases
AppCopyright=Copyright (c) 1999-2026 Ryan Ginstrom
VersionInfoVersion={#AppVersion}.0
VersionInfoDescription=Felix Setup

; Felix is 32-bit, but the Office add-ins are 64-bit, so this installs in
; 64-bit mode and requires 64-bit Windows.
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0

DefaultDirName={autopf}\Felix
DefaultGroupName=Felix
UninstallDisplayName=Felix
UninstallDisplayIcon={app}\Felix.exe
PrivilegesRequired=admin
ShowLanguageDialog=yes
; Close Felix and Office if they're running, so files can be replaced.
CloseApplications=yes

OutputDir=Output
OutputBaseFilename=Felix_Setup_{#AppVersion}

; CI never defines SIGN; releases are unsigned (docs/CODE_SIGNING_POLICY.md).
#ifdef SIGN
; Code signing: tools\build-installer.ps1 defines SIGN and the "felixsign"
; sign tool (tools\sign-file.ps1) when signing.local.json exists. Inno Setup
; then signs the installer and the uninstaller.
SignTool=felixsign
SignedUninstaller=yes
#endif
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Languages]
Name: en; MessagesFile: compiler:Default.isl; LicenseFile: {#Root}\LICENSE.txt
Name: jp; MessagesFile: compiler:Languages\Japanese.isl; LicenseFile: {#Root}\LICENSE_JP.txt

[Types]
Name: full; Description: {cm:TypeFull}
Name: custom; Description: {cm:TypeCustom}; Flags: iscustom

[Components]
Name: main; Description: Felix; Types: full custom; Flags: fixed
Name: word; Description: {cm:WordAddin}; Types: full
Name: excel; Description: {cm:ExcelAddin}; Types: full
Name: powerpoint; Description: {cm:PowerPointAddin}; Types: full

[CustomMessages]
en.TypeFull=Felix and all Office add-ins
en.TypeCustom=Custom
en.WordAddin=Word add-in (64-bit Office)
en.ExcelAddin=Excel add-in (64-bit Office)
en.PowerPointAddin=PowerPoint add-in (64-bit Office)
en.RuntimeFailed=Could not install the Visual C++ runtime (%1): %2
en.RegisteringFelix=Registering Felix...
en.CloseBeforeUninstall=Close these programs before uninstalling Felix: %1%n%nThen click Retry, or click Cancel to keep Felix installed.
jp.TypeFull=Felix と Office アドイン (すべて)
jp.TypeCustom=カスタム
jp.WordAddin=Word アドイン (64 ビット Office)
jp.ExcelAddin=Excel アドイン (64 ビット Office)
jp.PowerPointAddin=PowerPoint アドイン (64 ビット Office)
jp.RuntimeFailed=Visual C++ ランタイム (%1) をインストールできませんでした: %2
jp.RegisteringFelix=Felix を登録しています...
jp.CloseBeforeUninstall=Felix をアンインストールする前に、次のプログラムを終了してください: %1%n%n終了してから [再試行] をクリックしてください。[キャンセル] をクリックすると、Felix はアンインストールされません。

[Files]
; Felix (32-bit)
; RemoveClearedAddins ([Code]) runs before this first file: see there.
Source: {#FelixBin}\Felix.exe; DestDir: {app}; Components: main; Flags: ignoreversion 32bit; BeforeInstall: RemoveClearedAddins
; Felix's type library: Felix /RegServer registers this file, next to the exe.
Source: {#FelixBin}\Felix.tlb; DestDir: {app}; Components: main; Flags: ignoreversion
Source: {#FelixBin}\lang\EngResource.dll; DestDir: {app}\lang; Components: main; Flags: ignoreversion 32bit
Source: {#FelixBin}\lang\JpnResource.dll; DestDir: {app}\lang; Components: main; Flags: ignoreversion 32bit
Source: {#FelixBin}\SciLexer.dll; DestDir: {app}; Components: main; Flags: ignoreversion 32bit
; UI templates. Felix uses %LOCALAPPDATA%\Felix\html first (for customized
; templates) and falls back to this copy.
Source: {#FelixBin}\html\*; DestDir: {app}\html; Components: main; Flags: ignoreversion recursesubdirs; Excludes: "Thumbs.db,*.komodoproject,*.kpf"
Source: {#Root}\LICENSE.txt; DestDir: {app}; Components: main; Flags: ignoreversion
Source: {#Root}\LICENSE_JP.txt; DestDir: {app}; Components: main; Flags: ignoreversion

; Office add-ins (64-bit). regserver registers them with the 64-bit regsvr32
; and unregisters them on uninstall.
Source: {#Root}\WordAssist\WordAssist\x64\Release\WordAssist.dll; DestDir: {app}; Components: word; Flags: ignoreversion regserver 64bit
Source: {#Root}\ExcelAssist\ExcelAssist\x64\Release\ExcelAssist.dll; DestDir: {app}; Components: excel; Flags: ignoreversion regserver 64bit
Source: {#Root}\PowerPointAssist\PowerPointAssist\x64\Release\PowerPointAssist.dll; DestDir: {app}; Components: powerpoint; Flags: ignoreversion regserver 64bit

; Visual C++ runtimes (v14): x86 for Felix, x64 for the add-ins. Not copied
; with the other files: PrepareToInstall ([Code]) installs them first.
Source: {#VcRedist}\vc_redist.x86.exe; Flags: dontcopy
Source: {#VcRedist}\vc_redist.x64.exe; Flags: dontcopy

[Registry]
; File types: Felix memories, glossaries and preferences.
Root: HKA; Subkey: Software\Classes\.ftm; ValueType: string; ValueData: FelixTMFile; Flags: uninsdeletevalue
Root: HKA; Subkey: Software\Classes\FelixTMFile; ValueType: string; ValueData: Felix Translation Memory; Flags: uninsdeletekey
Root: HKA; Subkey: Software\Classes\FelixTMFile\DefaultIcon; ValueType: string; ValueData: """{app}\Felix.exe"",0"
Root: HKA; Subkey: Software\Classes\FelixTMFile\shell\open\command; ValueType: string; ValueData: """{app}\Felix.exe"" ""%1"""
Root: HKA; Subkey: Software\Classes\.fgloss; ValueType: string; ValueData: FelixGlossaryFile; Flags: uninsdeletevalue
Root: HKA; Subkey: Software\Classes\FelixGlossaryFile; ValueType: string; ValueData: Felix Glossary; Flags: uninsdeletekey
Root: HKA; Subkey: Software\Classes\FelixGlossaryFile\DefaultIcon; ValueType: string; ValueData: """{app}\Felix.exe"",0"
Root: HKA; Subkey: Software\Classes\FelixGlossaryFile\shell\open\command; ValueType: string; ValueData: """{app}\Felix.exe"" ""%1"""
Root: HKA; Subkey: Software\Classes\.fprefs; ValueType: string; ValueData: FelixPreferenceFile; Flags: uninsdeletevalue
Root: HKA; Subkey: Software\Classes\FelixPreferenceFile; ValueType: string; ValueData: Felix Preferences; Flags: uninsdeletekey
Root: HKA; Subkey: Software\Classes\FelixPreferenceFile\shell\open\command; ValueType: string; ValueData: """{app}\Felix.exe"" ""%1"""

[Icons]
Name: {group}\Felix; Filename: {app}\Felix.exe
Name: {group}\{cm:UninstallProgram,Felix}; Filename: {uninstallexe}

[Run]
; Felix's COM server (Felix.App), which the add-ins use to reach Felix.
Filename: {app}\Felix.exe; Parameters: /RegServer; StatusMsg: {cm:RegisteringFelix}; Flags: waituntilterminated
Filename: {app}\Felix.exe; Description: {cm:LaunchProgram,Felix}; Flags: nowait postinstall skipifsilent

[UninstallRun]
Filename: {app}\Felix.exe; Parameters: /UnregServer; RunOnceId: UnregisterFelix; Flags: waituntilterminated

[Code]
// Runs one Visual C++ runtime installer from the setup's embedded files.
// Returns '' on success, or an error message.
function InstallVcRedist(const FileName: String): String;
var
  ResultCode: Integer;
begin
  Result := '';
  ExtractTemporaryFile(FileName);
  if not Exec(ExpandConstant('{tmp}\') + FileName, '/install /quiet /norestart', '',
              SW_HIDE, ewWaitUntilTerminated, ResultCode) then
    Result := FmtMessage(CustomMessage('RuntimeFailed'), [FileName, SysErrorMessage(ResultCode)])
  // 0 = installed, 1638 = a newer version is already installed,
  // 3010 = installed, restart pending (the files are usable now).
  else if (ResultCode <> 0) and (ResultCode <> 1638) and (ResultCode <> 3010) then
    Result := FmtMessage(CustomMessage('RuntimeFailed'), [FileName, IntToStr(ResultCode)]);
end;

// Inno Setup leaves the files of a component that is no longer selected as they
// are, so an add-in cleared on a second run stayed registered and Office went
// on loading it (#90).
function ClearedAddin(const Component, FileName: String): Boolean;
begin
  Result := not WizardIsComponentSelected(Component) and
            FileExists(ExpandConstant('{app}\') + FileName);
end;

// Looks in the 64-bit registry for what the add-in's own registrar writes (see
// its AddIn.rgs): the entry that makes Office load it (Listed), and a class that
// this DLL serves (Served). Returns False if the registry can't be read, so
// there is no answer.
function ReadRegistration(const OfficeApp, Path: String; var Listed, Served: Boolean): Boolean;
var
  Classes: TArrayOfString;
  Server: String;
  I: Integer;
begin
  Listed := RegKeyExists(HKLM64, 'SOFTWARE\Microsoft\Office\' + OfficeApp +
                         '\Addins\' + OfficeApp + 'Assist.Connect');
  Served := False;
  Result := RegGetSubkeyNames(HKLM64, 'SOFTWARE\Classes\CLSID', Classes);
  if not Result then
    exit;
  for I := 0 to GetArrayLength(Classes) - 1 do
    if RegQueryStringValue(HKLM64, 'SOFTWARE\Classes\CLSID\' + Classes[I] + '\InprocServer32',
                           '', Server) and (CompareText(Server, Path) = 0) then
    begin
      Served := True;
      exit;
    end;
end;

procedure RemoveClearedAddin(const Component, OfficeApp, FileName: String);
var
  Path: String;
  Listed, Served: Boolean;
begin
  if not ClearedAddin(Component, FileName) then
    exit;
  Path := ExpandConstant('{app}\') + FileName;
  Log('Removing the add-in that is no longer selected: ' + Path);
  // True: with the 64-bit regsvr32, as the add-ins are 64-bit.
  // Deleting a DLL that is still registered would leave Office trying to load a
  // file that is gone, with nothing left to unregister it: keep it, for the next
  // run of setup or the uninstaller to try again. A DLL that an earlier run
  // unregistered but couldn't delete fails to unregister again, so then go by
  // what is in the registry. (True, last: no error box for a damaged DLL.)
  if not UnregisterServer(True, Path, True) then
  begin
    if not ReadRegistration(OfficeApp, Path, Listed, Served) then
    begin
      Log('Could not unregister ' + Path + ', or read its registration. Keeping the file.');
      exit;
    end;
    if Listed and Served then
    begin
      Log('Could not unregister ' + Path + ', and it is still registered. Keeping the file; Office may still load the add-in.');
      exit;
    end;
    // Partly registered: Office can't load it, but keep the file, so that a
    // later run of setup or the uninstaller can remove what is left.
    if Listed or Served then
    begin
      Log('Could not unregister ' + Path + ', and part of its registration is left. Keeping the file.');
      exit;
    end;
    Log('Could not unregister ' + Path + ', but nothing registers it. Deleting the file.');
  end;
  // If Office still has it loaded, the file stays, unregistered, until the next
  // run of setup or the uninstall. Don't delete it at the next restart: that
  // would also delete an add-in that had been added again by then.
  if not DeleteFile(Path) then
    Log('Could not delete ' + Path);
end;

// Called once, just before Felix.exe is installed. That is after
// CloseApplications has closed the programs that have these DLLs loaded;
// CurStepChanged(ssInstall) comes before it.
procedure RemoveClearedAddins;
begin
  Log('Looking for add-ins that are no longer selected');
  RemoveClearedAddin('word', 'Word', 'WordAssist.dll');
  RemoveClearedAddin('excel', 'Excel', 'ExcelAssist.dll');
  RemoveClearedAddin('powerpoint', 'PowerPoint', 'PowerPointAssist.dll');
end;

procedure CloseAppsUsingClearedAddin(const Component, FileName: String);
begin
  if ClearedAddin(Component, FileName) then
    RegisterExtraCloseApplicationsResource(False, ExpandConstant('{app}\') + FileName);
end;

// CloseApplications only looks at the files that setup is going to copy.
procedure RegisterExtraCloseApplicationsResources;
begin
  CloseAppsUsingClearedAddin('word', 'WordAssist.dll');
  CloseAppsUsingClearedAddin('excel', 'ExcelAssist.dll');
  CloseAppsUsingClearedAddin('powerpoint', 'PowerPointAssist.dll');
end;

// The Office add-ins are registered (regsvr32) as soon as their files are
// copied, before [Run], and they can't load without the Visual C++ runtime:
// on a PC without it, registration failed and setup rolled everything back.
// So install both runtimes before any file is copied.
function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := InstallVcRedist('vc_redist.x86.exe');
  if Result = '' then
    Result := InstallVcRedist('vc_redist.x64.exe');
end;

function CreateFileW(lpFileName: String; dwDesiredAccess, dwShareMode, lpSecurityAttributes,
  dwCreationDisposition, dwFlagsAndAttributes, hTemplateFile: LongWord): Integer;
  external 'CreateFileW@kernel32.dll stdcall uninstallonly';
function CloseHandle(hObject: Integer): Integer;
  external 'CloseHandle@kernel32.dll stdcall uninstallonly';

// True if a program has the file loaded: opening a running exe or a loaded DLL
// for writing gives a sharing violation. Any other failure (a read-only or
// protected file gives "access denied") is not a program to close, and must not
// stop the uninstall.
function FileInUse(const FileName: String): Boolean;
var
  Handle: Integer;
begin
  Result := False;
  // GENERIC_WRITE, sharing read, write and delete, OPEN_EXISTING. Nothing is written.
  Handle := CreateFileW(FileName, $40000000, 7, 0, 3, $80, 0);
  if Handle = -1 then
    Result := DLLGetLastError = 32  // ERROR_SHARING_VIOLATION
  else
    CloseHandle(Handle);
end;

// Adds ProgramName to the list if it has the installed file loaded.
procedure AddIfInUse(var Programs: String; const ProgramName, FileName: String);
begin
  if (Pos(ProgramName, Programs) = 0) and FileInUse(ExpandConstant('{app}\') + FileName) then
  begin
    if Programs <> '' then
      Programs := Programs + ', ';
    Programs := Programs + ProgramName;
  end;
end;

function ProgramsUsingFelix: String;
begin
  Result := '';
  AddIfInUse(Result, 'Felix', 'Felix.exe');
  AddIfInUse(Result, 'Felix', 'SciLexer.dll');
  AddIfInUse(Result, 'Felix', 'lang\EngResource.dll');
  AddIfInUse(Result, 'Felix', 'lang\JpnResource.dll');
  AddIfInUse(Result, 'Word', 'WordAssist.dll');
  AddIfInUse(Result, 'Excel', 'ExcelAssist.dll');
  AddIfInUse(Result, 'PowerPoint', 'PowerPointAssist.dll');
end;

// The uninstaller can't delete files that are in use, and left them behind
// (#71). Ask for the programs to be closed; never end them, as that would lose
// unsaved work. A silent uninstall can't ask: it waits a little (Felix takes a
// few seconds to exit after Office does), then gives up with nothing removed
// and a non-zero exit code.
function InitializeUninstall(): Boolean;
var
  Programs: String;
  Waited: Integer;
begin
  Result := True;
  Waited := 0;
  Programs := ProgramsUsingFelix;
  while Programs <> '' do
  begin
    if UninstallSilent then
    begin
      if Waited >= 30 then
      begin
        Log('Not uninstalling: files are still in use by ' + Programs);
        Result := False;
        exit;
      end;
      Sleep(1000);
      Waited := Waited + 1;
    end
    else if MsgBox(FmtMessage(CustomMessage('CloseBeforeUninstall'), [Programs]),
                   mbError, MB_RETRYCANCEL) <> IDRETRY then
    begin
      Result := False;
      exit;
    end;
    Programs := ProgramsUsingFelix;
  end;
end;
