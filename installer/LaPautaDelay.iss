[Setup]
AppId={{8B7C2E54-3D1A-4F6B-9A52-6E1C7D9F4A31}
AppName=La Pauta Delay
AppVersion=0.3.0
AppPublisher=La Pauta
DefaultDirName={commoncf64}\VST3\La Pauta Delay.vst3
DisableDirPage=yes
DisableProgramGroupPage=yes
UninstallFilesDir={commonpf64}\La Pauta\Delay
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=..\instalador
OutputBaseFilename=La-Pauta-Delay-Instalador
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Languages]
Name: "es"; MessagesFile: "compiler:Languages\Spanish.isl"

[Files]
Source: "..\build\LaPautaDelay_artefacts\Release\VST3\La Pauta Delay.vst3\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
