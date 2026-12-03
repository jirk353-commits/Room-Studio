[Setup]
AppName=Rohit Ji Room Studio
AppVersion=1.0.0
AppPublisher=Rohit Ji
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
OutputBaseFilename=RohitJi-Room-Studio-Setup
Compression=lzma
SolidCompression=yes
PrivilegesRequired=admin
ArchitecturesInstallIn64BitMode=x64compatible
ArchitecturesAllowed=x64compatible

[Files]
Source: "vst_out\*"; DestDir: "{commoncf64}\VST3\Rohit Ji Room Studio.vst3"; Flags: recursesubdirs ignoreversion createallsubdirs
