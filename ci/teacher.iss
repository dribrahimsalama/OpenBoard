[Setup]
AppId=OpenBoardTeacher.Salama
AppName=OpenBoard Teacher
AppVersion=1.7.7.{#BuildNumber}
DefaultDirName={localappdata}\Programs\OpenBoard Teacher
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
UninstallDisplayIcon={app}\OpenBoardTeacher.exe
OutputDir=..\..\dist
OutputBaseFilename=OpenBoard-Teacher-x64-Setup
Compression=lzma2/fast
SolidCompression=yes
[Files]
Source: "..\..\product\*"; DestDir: "{app}"; Flags: recursesubdirs createallsubdirs ignoreversion
[Icons]
Name: "{userprograms}\OpenBoard Teacher"; Filename: "{app}\OpenBoardTeacher.exe"
