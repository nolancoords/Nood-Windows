#ifndef AppVersion
  #define AppVersion "0.1.0"
#endif

[Setup]
AppId={{87075E2A-5A28-4FAD-9F4F-32CB9115B2BB}
AppName=Nood
AppVersion={#AppVersion}
AppPublisher=Nood
DefaultDirName={localappdata}\Programs\Nood
DefaultGroupName=Nood
UninstallDisplayIcon={app}\nood.exe
PrivilegesRequired=lowest
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
CloseApplications=yes
RestartApplications=no
OutputDir=..\release
OutputBaseFilename=NoodSetup
SetupIconFile=..\nood.ico
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Files]
Source: "..\package\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs; Excludes: "nood.env.example"
Source: "..\package\nood.env.example"; DestDir: "{app}"; DestName: "nood.env"; Flags: onlyifdoesntexist uninsneveruninstall

[Icons]
Name: "{group}\Nood"; Filename: "{app}\nood.exe"
Name: "{autodesktop}\Nood"; Filename: "{app}\nood.exe"; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional shortcuts:"

[Run]
Filename: "{app}\nood.exe"; Description: "Launch Nood"; Flags: nowait postinstall skipifsilent
