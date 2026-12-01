; ScreenSaver v0.5.10 · Build 21 · 2026-11-29
; Installer fuer ScreenSaver (Inno Setup 6 oder 7), Aufbau wie RoutedMidi
; Updates: gleiche AppId -> neue Version ersetzt die alte (Installer einfach neu starten, Einstellungen bleiben erhalten).
; AppVersion und AppBuild werden von build.bat automatisch uebergeben.
#define AppName "ScreenSaver"
#define AppTitle "ScreenSaver"
#define ScrName "ScreenSaver.scr"
#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef AppBuild
  #define AppBuild "dev"
#endif

[Setup]
; AppId NIE aendern, sonst erkennt der Installer die alte Version nicht als Update
AppId={{4B75C95B-6373-4259-8571-AE7625878832}
AppName={#AppTitle}
AppVersion={#AppVersion}
AppVerName={#AppTitle} {#AppVersion} (Build {#AppBuild})
VersionInfoVersion={#AppVersion}
AppPublisher=Housi Guntern (Instagram / TikTok @housi_666)
AppContact=Instagram / TikTok @housi_666
AppSupportURL=https://www.instagram.com/housi_666/
AppCopyright=(c) Housi Guntern - Instagram / TikTok @housi_666
VersionInfoCompany=Housi Guntern (@housi_666)
VersionInfoCopyright=(c) Housi Guntern - Instagram / TikTok @housi_666
VersionInfoDescription={#AppTitle} Setup - Housi Guntern (@housi_666)
VersionInfoProductName={#AppTitle}
AppPublisherURL=https://github.com/housi666/{#AppName}
AppUpdatesURL=https://github.com/housi666/{#AppName}/releases
DefaultDirName={autopf}\{#AppName}
UsePreviousAppDir=yes
DisableProgramGroupPage=yes
DisableDirPage=yes
OutputDir=Output
OutputBaseFilename={#AppName}-Setup-v{#AppVersion}-Build{#AppBuild}
UninstallDisplayIcon={sys}\{#ScrName}
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
WizardStyle=modern
SetupIconFile=..\Resources\Icon.ico
; Laufende ScreenSaver-Prozesse (Einstellungen, Vorschau im Windows-Dialog) über den Windows Restart Manager schliessen
CloseApplications=force
CloseApplicationsFilter=*.scr
RestartApplications=no
Compression=lzma2
SolidCompression=yes

[Languages]
Name: "german"; MessagesFile: "compiler:Languages\German.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
; Bildschirmschoner liegen im Windows-Ordner (System32), nur dort listet Windows sie auf
Source: "..\fertig\{#ScrName}"; DestDir: "{sys}"; Flags: ignoreversion

[Run]
; Der Installer ändert keine Windows-Einstellungen selbst (Defender stufte das als "Einstellungsveränderer" ein).
; Stattdessen öffnet er den Windows-Dialog, in dem man ScreenSaver selbst auswählt.
Filename: "{sys}\control.exe"; Parameters: "desk.cpl,,@screensaver"; Description: "Windows-Bildschirmschoner-Einstellungen oeffnen (dort ScreenSaver auswaehlen)"; Flags: postinstall nowait skipifsilent
Filename: "{sys}\{#ScrName}"; Parameters: "/c"; Description: "ScreenSaver-Einstellungen oeffnen"; Flags: postinstall nowait skipifsilent unchecked

[InstallDelete]
; alter Name bis v0.3.1
Type: files; Name: "{sys}\BildschirmschonerLED.scr"

[UninstallDelete]
Type: files; Name: "{sys}\{#ScrName}"

; Einstellungen (%APPDATA%\ScreenSaver) bleiben bei Updates und Deinstallation erhalten.

[Code]
// Erläuterung auf der Seite "Bereit zur Installation"
function UpdateReadyMemo(Space, NewLine, MemoUserInfoInfo, MemoDirInfo, MemoTypeInfo, MemoComponentsInfo, MemoGroupInfo, MemoTasksInfo: String): String;
begin
  Result := MemoTasksInfo;
  if Result <> '' then Result := Result + NewLine + NewLine;
  Result := Result +
    'Hinweis zur Installation:' + NewLine +
    Space + 'Laufende ScreenSaver-Fenster werden vor dem Kopieren geschlossen.' + NewLine +
    Space + 'Erscheint trotzdem "Zugriff verweigert" (DeleteFile, Code 5):' + NewLine +
    Space + '1. Den Windows-Dialog "Bildschirmschonereinstellungen" schliessen.' + NewLine +
    Space + '2. Task-Manager oeffnen (Strg + Umschalt + Esc).' + NewLine +
    Space + '3. Unter "Prozesse" alle Eintraege "ScreenSaver.scr" auswaehlen und "Task beenden".' + NewLine +
    Space + '4. Im Installer "Nochmals versuchen" klicken (nicht "Datei ueberspringen").' + NewLine + NewLine +
    'Nach der Installation:' + NewLine +
    Space + 'ScreenSaver im Windows-Dialog "Bildschirmschonereinstellungen" auswaehlen.' + NewLine +
    Space + 'Der Installer aendert keine Windows-Einstellungen selbst.';
end;
