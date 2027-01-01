; Inno Setup 6. tools\package.ps1 builds the app first and then compiles this.
; It has its own AppId and folder, so it installs beside the Python app.

#define AppName "Joystick Doctor Blood"
#define AppExe "joystick-doctor.exe"
#define Payload SourcePath + "..\dist\joystick-doctor"
#define AppVersion GetVersionNumbersString(Payload + "\" + AppExe)
#define AppVersion Copy(AppVersion, 1, RPos(".", AppVersion) - 1)

[Setup]
AppId={{5B0D9C0E-31F4-4B7A-8C52-6E0A7D94F1B6}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher=NandStudio
AppPublisherURL=https://github.com/NandStudio
DefaultDirName={autopf}\NandStudio\{#AppName}
DisableProgramGroupPage=yes
LicenseFile={#Payload}\LICENSE
OutputDir={#SourcePath}..\dist
OutputBaseFilename=joystick-doctor-blood-{#AppVersion}-setup
VersionInfoVersion={#AppVersion}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
; In Program Files only an administrator can change the program that Windows is asked to elevate.
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
UninstallDisplayIcon={app}\{#AppExe}
SetupIconFile={#SourcePath}..\joystick_doctor\assets\icon.ico
CloseApplications=yes

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "{#Payload}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs

[Icons]
Name: "{autoprograms}\{#AppName}"; Filename: "{app}\{#AppExe}"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExe}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#AppExe}"; Description: "{cm:LaunchProgram,{#AppName}}"; Flags: nowait postinstall skipifsilent runasoriginaluser
