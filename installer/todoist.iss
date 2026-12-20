; Windows installation wizard for ToDo-ist (Inno Setup 6).
; Build the release binary first:  cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build-release
; Then compile this script:        ISCC installer\todoist.iss      -> dist\ToDo-ist-<version>-setup.exe

#define AppVersion "0.1-alphapancake"

[Setup]
AppId={{0741217F-97EC-4255-97B0-D4E33D1DAB30}
AppName=ToDo-ist
AppVersion={#AppVersion}
AppPublisher=Alex0ir
AppPublisherURL=https://github.com/Oleks0ir/ToDo-ist
AppSupportURL=https://github.com/Oleks0ir/ToDo-ist/issues
; Installs for the current user only: no admin rights needed
PrivilegesRequired=lowest
DefaultDirName={autopf}\ToDo-ist
DisableProgramGroupPage=yes
LicenseFile=..\LICENSE
OutputDir=..\dist
OutputBaseFilename=ToDo-ist-{#AppVersion}-setup
UninstallDisplayName=ToDo-ist {#AppVersion}
ChangesEnvironment=yes
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Tasks]
Name: addtopath; Description: "Add ToDo-ist to PATH, so you can type 'todoist' in any terminal (recommended)"

[Files]
Source: "..\build-release\todoist.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
; Starter task list. Never overwrites existing tasks, and stays behind on uninstall so your tasks are not lost
Source: "data\config.json"; DestDir: "{%USERPROFILE}\.todoist"; Flags: onlyifdoesntexist uninsneveruninstall
Source: "data\jobs\default.json"; DestDir: "{%USERPROFILE}\.todoist\jobs"; Flags: onlyifdoesntexist uninsneveruninstall

[Registry]
Root: HKCU; Subkey: "Environment"; ValueType: expandsz; ValueName: "Path"; ValueData: "{olddata};{app}"; Tasks: addtopath; Check: NeedsAddPath(ExpandConstant('{app}'))

[Messages]
FinishedLabel=ToDo-ist is installed.%n%nOpen a new terminal and type:%n%n    todoist -h%n%nYour tasks are kept in the .todoist folder in your user folder (C:\Users\<you>\.todoist).

[Code]
function NeedsAddPath(Dir: string): Boolean;
var
  Path: string;
begin
  if not RegQueryStringValue(HKCU, 'Environment', 'Path', Path) then
  begin
    Result := True;
    exit;
  end;
  Result := Pos(';' + Uppercase(Dir) + ';', ';' + Uppercase(Path) + ';') = 0;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  Path, Padded, Dir: string;
  P: Integer;
begin
  if CurUninstallStep <> usPostUninstall then exit;
  if not RegQueryStringValue(HKCU, 'Environment', 'Path', Path) then exit;
  Dir := ExpandConstant('{app}');
  Padded := ';' + Path + ';';
  P := Pos(';' + Uppercase(Dir) + ';', Uppercase(Padded));
  if P = 0 then exit;
  Delete(Padded, P, Length(Dir) + 1);
  RegWriteExpandStringValue(HKCU, 'Environment', 'Path', Copy(Padded, 2, Length(Padded) - 2));
end;
