; Inno Setup script for AsisNilai.
;
; Compile directly:
;   iscc /DAppVersion=1.0.0 installer\asisnilai.iss
; or through tools/package.ps1, which also stages the files into
; installer\bin from the xmake build output.

#ifndef AppVersion
#define AppVersion "1.0.0"
#endif

[Setup]
AppId={{B7A4C5D2-9E1F-4A60-8C3B-2E5D6F7A8B90}
AppName=AsisNilai
AppVersion={#AppVersion}
AppPublisher=hippocampa
AppPublisherURL=https://github.com/hippocampa/asisnilai
AppSupportURL=https://github.com/hippocampa/asisnilai/issues
DefaultDirName={autopf}\AsisNilai
DefaultGroupName=AsisNilai
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
WizardStyle=modern
Compression=lzma2/normal
SolidCompression=yes
ChangesAssociations=yes
SetupIconFile=..\res\asisnilai.ico
UninstallDisplayName=AsisNilai
UninstallDisplayIcon={app}\AsisNilai.exe
OutputDir=..\dist
OutputBaseFilename=AsisNilai-Setup

[Files]
Source: "bin\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs

; Per-user .asnl file association (the install is per-user as well).
[Registry]
Root: HKCU; Subkey: "Software\Classes\.asnl"; ValueType: string; ValueName: ""; ValueData: "AsisNilai.Document"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\AsisNilai.Document"; ValueType: string; ValueName: ""; ValueData: "AsisNilai Data File"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\AsisNilai.Document\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\AsisNilai.exe,0"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\AsisNilai.Document\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\AsisNilai.exe"" ""%1"""; Flags: uninsdeletekey

[Tasks]
Name: "desktopicon"; Description: "Create a &desktop shortcut"; GroupDescription: "Additional shortcuts:"

[Icons]
Name: "{group}\AsisNilai"; Filename: "{app}\AsisNilai.exe"
Name: "{group}\Uninstall AsisNilai"; Filename: "{uninstallexe}"
Name: "{autodesktop}\AsisNilai"; Filename: "{app}\AsisNilai.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\AsisNilai.exe"; Description: "Launch AsisNilai"; Flags: nowait postinstall skipifsilent unchecked
