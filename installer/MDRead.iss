; -- MDRead.iss --
; Builds the Windows installer for the desktop head.
;
; Do not run this file by hand. tools/build_installer.py publishes the
; application first and then calls the compiler with the defines below filled
; in. Every define is required: a default here would quietly win over the one
; on the command line, and the installer would package whatever the default
; pointed at. Compiling without them stops on an error instead.

#ifndef AppVersion
#error AppVersion is not defined; build with tools/build_installer.py
#endif
#ifndef PublishDir
#error PublishDir is not defined; build with tools/build_installer.py
#endif
#ifndef RepoRoot
#error RepoRoot is not defined; build with tools/build_installer.py
#endif
#ifndef IconFile
#error IconFile is not defined; build with tools/build_installer.py
#endif
#ifndef OutputDir
#error OutputDir is not defined; build with tools/build_installer.py
#endif
#ifndef OutputName
#error OutputName is not defined; build with tools/build_installer.py
#endif

[Setup]
AppId={{8E2A5C31-9F4B-4D2E-9C1A-6B7D3F0A51E2}
AppName=MDRead
AppVersion={#AppVersion}
AppVerName=MDRead {#AppVersion}
AppPublisher=MDRead
DefaultDirName={autopf}\MDRead
DefaultGroupName=MDRead
DisableProgramGroupPage=yes
LicenseFile={#RepoRoot}\LICENSE
OutputDir={#OutputDir}
OutputBaseFilename={#OutputName}-{#AppVersion}-win-x64
SetupIconFile={#IconFile}
UninstallDisplayIcon={app}\MDRead.exe
; Nothing is installed for the machine by default, so a normal install needs no
; elevation; the dialog still lets the user choose a machine-wide install.
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
; The application may be running while it is being replaced.
CloseApplications=yes
RestartApplications=no
VersionInfoCompany=MDRead
VersionInfoProductName=MDRead
VersionInfoVersion={#AppVersion}
VersionInfoDescription=MDRead Setup

[Languages]
; Chinese first: it is the language the application itself starts in, and it is
; what a machine whose language cannot be detected falls back to.
Name: zh; MessagesFile: "ChineseSimplified.isl"
Name: en; MessagesFile: "compiler:Default.isl"

[CustomMessages]
en.CreateDesktopIcon=Create a &desktop shortcut
zh.CreateDesktopIcon=创建桌面快捷方式(&D)
en.AssociateMarkdown=Open .md and .markdown files with MDRead
zh.AssociateMarkdown=使用 MDRead 打开 .md 和 .markdown 文件
en.AdditionalIcons=Shortcuts
zh.AdditionalIcons=快捷方式
en.FileAssociations=File associations
zh.FileAssociations=文件关联
en.RemoveSettings=Also remove your settings and recent file list?
zh.RemoveSettings=是否同时删除设置和最近文件列表？
en.LaunchApp=Start MDRead
zh.LaunchApp=启动 MDRead

[Tasks]
Name: desktopicon; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
Name: associate; Description: "{cm:AssociateMarkdown}"; GroupDescription: "{cm:FileAssociations}"; Flags: unchecked

[Files]
Source: "{#PublishDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\MDRead"; Filename: "{app}\MDRead.exe"
Name: "{group}\{cm:UninstallProgram,MDRead}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\MDRead"; Filename: "{app}\MDRead.exe"; Tasks: desktopicon

[Registry]
; Only written when the association task was chosen. HKA follows the install
; mode, so a per-user install writes to HKCU and a machine-wide one to HKLM.
Root: HKA; Subkey: "Software\Classes\MDRead.md"; ValueType: string; ValueData: "Markdown Document"; Flags: uninsdeletekey; Tasks: associate
Root: HKA; Subkey: "Software\Classes\MDRead.md\DefaultIcon"; ValueType: string; ValueData: "{app}\MDRead.exe,0"; Tasks: associate
Root: HKA; Subkey: "Software\Classes\MDRead.md\shell\open\command"; ValueType: string; ValueData: """{app}\MDRead.exe"" ""%1"""; Tasks: associate
Root: HKA; Subkey: "Software\Classes\.md"; ValueType: string; ValueData: "MDRead.md"; Flags: uninsdeletevalue; Tasks: associate
Root: HKA; Subkey: "Software\Classes\.markdown"; ValueType: string; ValueData: "MDRead.md"; Flags: uninsdeletevalue; Tasks: associate

[Run]
Filename: "{app}\MDRead.exe"; Description: "{cm:LaunchApp}"; Flags: nowait postinstall skipifsilent

[Code]
{ The settings file lives in the user's roaming profile, outside the install
  directory, so uninstalling leaves it behind on purpose. It is only deleted
  when the user says so. The default answer is "no", because a silent
  uninstall answers a message box with its default and must never throw
  someone's preferences away on its own. }
procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  SettingsDir: String;
begin
  if CurUninstallStep = usPostUninstall then
  begin
    SettingsDir := ExpandConstant('{userappdata}\MDRead');
    if DirExists(SettingsDir) then
      if MsgBox(ExpandConstant('{cm:RemoveSettings}'), mbConfirmation, MB_YESNO or MB_DEFBUTTON2) = IDYES then
        DelTree(SettingsDir, True, True, True);
  end;
end;
