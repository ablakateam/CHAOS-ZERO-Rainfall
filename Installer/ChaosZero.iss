; CHAOS ZERO, the installer of the public beta. Built by Scripts/Release13.py, which passes the numbers.
; One small Setup.exe. The game itself is a 7-Zip archive in volumes, because GitHub takes no file over 2 GiB.
; Volumes that lie beside Setup.exe are used, otherwise Setup fetches them. Either way the SHA-256 must match.
#ifndef Label
  #define Label "Beta 1"
#endif
#ifndef FileVersion
  #define FileVersion "0.13.0.1"
#endif
#ifndef Repo
  #define Repo "https://github.com/ablakateam/CHAOS-ZERO-Rainfall"
#endif
#ifndef Tag
  #define Tag "beta-1"
#endif
#ifndef Stem
  #define Stem "CHAOS-ZERO-Beta1"
#endif
; Parts, Hashes and sizes come from Scripts/Release13.py.
#include "Payload.iss"
#define H 1
#sub HashCase
    {#H}: Result := '{#Hashes[H]}';
#endsub

[Setup]
AppId={{6E1B7C52-3E0C-4C8E-9B57-6C2B0C7A0D13}
AppName=CHAOS ZERO
AppVersion={#Label}
AppVerName=CHAOS ZERO · {#Label}
AppPublisher=Ablaka × EboxLab
AppPublisherURL={#Repo}
AppSupportURL={#Repo}/issues
AppUpdatesURL={#Repo}/releases
AppCopyright=© 2026 Ablaka × EboxLab
VersionInfoVersion={#FileVersion}
VersionInfoDescription=CHAOS ZERO Setup
VersionInfoProductName=CHAOS ZERO
VersionInfoProductTextVersion={#Label}
DefaultDirName={autopf}\CHAOS ZERO
DisableProgramGroupPage=yes
DisableWelcomePage=no
DisableDirPage=no
AllowNoIcons=yes
; For this user alone: no administrator needed. /ALLUSERS on the command line installs for everybody.
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=commandline
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.18362
ArchiveExtraction=full
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern dark hidebevels includetitlebar
WizardSizePercent=130,130
WizardImageFile=
WizardSmallImageFile=
WizardBackImageFile=Art\Welcome.png
WizardBackColor=#0a0e12
SetupIconFile=..\Build\Windows\Application.ico
UninstallDisplayIcon={app}\CHAOS_ZERO.exe
UninstallDisplayName=CHAOS ZERO · {#Label}
UninstallDisplaySize={#Unpacked}
ExtraDiskSpaceRequired=0
OutputBaseFilename={#Stem}-Setup
ShowLanguageDialog=auto
CloseApplications=yes
SetupMutex=CHAOS_ZERO_Setup
SetupLogging=yes

[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"; LicenseFile: "Text\License-en.txt"; InfoBeforeFile: "Text\Before-en.txt"
Name: "ru"; MessagesFile: "compiler:Languages\Russian.isl"; LicenseFile: "Text\License-ru.txt"; InfoBeforeFile: "Text\Before-ru.txt"

[CustomMessages]
en.Hello=A city that breaks for real
ru.Hello=Город, который рушится
en.About=Bring the buildings down on your rival before they come down on you.%n%n{#Label} · Windows 10 and 11 · free%n%n%1
ru.About=Обрушьте здания на соперника раньше, чем они рухнут на вас.%n%n{#Label} · Windows 10 и 11 · бесплатно%n%n%1
en.WillFetch=Setup downloads {#DownloadText} GB and takes {#UnpackedText} GB on the disk.
ru.WillFetch=Программа загрузит {#DownloadText} ГБ и займёт {#UnpackedText} ГБ на диске.
en.HaveAll=The game files are here already, nothing has to be downloaded. It takes {#UnpackedText} GB on the disk.
ru.HaveAll=Файлы игры уже рядом, загружать ничего не нужно. На диске она займёт {#UnpackedText} ГБ.
en.Fetching=Downloading the city
ru.Fetching=Загружаем город
en.FetchingText=The files come from the release page on GitHub and are checked before they are used.
ru.FetchingText=Файлы берутся со страницы выпуска на GitHub и проверяются перед установкой.
en.Checking=Checking the files
ru.Checking=Проверяем файлы
en.CheckingText=Making sure that every file is complete.
ru.CheckingText=Убеждаемся, что все файлы целые.
en.Broken=%1 is incomplete or damaged. Setup will download it again.
ru.Broken=Файл %1 неполный или повреждён. Программа загрузит его заново.
en.NoRoom=There is not enough room. Drive %1 needs %2 GB free for the installation.
ru.NoRoom=Не хватает места. На диске %1 нужно %2 ГБ свободного места.
en.FetchFailed=The download did not finish.%n%n%1%n%nCheck the connection and press Install again. You can also download the .7z files from the release page and put them beside Setup.
ru.FetchFailed=Загрузка не завершилась.%n%n%1%n%nПроверьте соединение и нажмите «Установить» ещё раз. Можно также скачать файлы .7z со страницы выпуска и положить их рядом с программой установки.
en.Ready=The city is waiting
ru.Ready=Город вас ждёт
en.ReadyText=CHAOS ZERO is in your Start menu.%n%nThrow, then move. If something breaks that is not a building, please tell us on the page of the beta.
ru.ReadyText=CHAOS ZERO теперь в меню «Пуск».%n%nБросили — уходите. А если сломается что-то кроме домов, напишите нам на странице беты.
en.Desktop=Put CHAOS ZERO on the desktop
ru.Desktop=Ярлык CHAOS ZERO на рабочем столе
en.Windowed=in a window
ru.Windowed=в окне
en.Play=Play CHAOS ZERO
ru.Play=Играть в CHAOS ZERO
en.Page=Open the page of the beta
ru.Page=Открыть страницу беты
en.Saves=Remove your settings and results as well?
ru.Saves=Удалить также ваши настройки и результаты?
en.Pc=Your computer
ru.Pc=Ваш компьютер
en.PcText=What the game would like to have, and what is here. Nothing of this is sent anywhere.
ru.PcText=Что нужно игре и что есть здесь. Эти данные никуда не отправляются.
en.PcHere=HERE
ru.PcHere=У ВАС
en.PcMin=MINIMUM
ru.PcMin=МИНИМУМ
en.PcBest=RECOMMENDED
ru.PcBest=РЕКОМЕНДУЕМ
en.PcWindows=Windows
ru.PcWindows=Windows
en.PcWindowsHere=Windows %1, 64 bit%nbuild %2
ru.PcWindowsHere=Windows %1, 64 бита%nсборка %2
en.PcWindowsMin=Windows 10, 64 bit
ru.PcWindowsMin=Windows 10, 64 бита
en.PcWindowsBest=Windows 10 or 11 with all updates
ru.PcWindowsBest=Windows 10 или 11 со всеми обновлениями
en.PcCpu=Processor
ru.PcCpu=Процессор
en.PcCpuHere=%1%n%2 threads
ru.PcCpuHere=%1%nпотоков: %2
en.PcCpuMin=4 cores
ru.PcCpuMin=4 ядра
en.PcCpuBest=6 cores, like Core i5-10400 or Ryzen 5 3600
ru.PcCpuBest=6 ядер, например Core i5-10400 или Ryzen 5 3600
en.PcRam=Memory
ru.PcRam=Память
en.PcGb=%1 GB
ru.PcGb=%1 ГБ
en.PcRamMin=8 GB
ru.PcRamMin=8 ГБ
en.PcRamBest=16 GB
ru.PcRamBest=16 ГБ
en.PcGpu=Graphics
ru.PcGpu=Видеокарта
en.PcGpuHere=%1%n%2 GB
ru.PcGpuHere=%1%n%2 ГБ
en.PcGpuOld=%1%nno DirectX 11
ru.PcGpuOld=%1%nнет DirectX 11
en.PcGpuMin=DirectX 11, 4 GB, like GTX 1650
ru.PcGpuMin=DirectX 11, 4 ГБ, например GTX 1650
en.PcGpuBest=8 GB, like RTX 3060 or RX 6600
ru.PcGpuBest=8 ГБ, например RTX 3060 или RX 6600
en.PcDisk=Disk
ru.PcDisk=Диск
en.PcDiskHere=%1 %2 GB free
ru.PcDiskHere=%1 свободно %2 ГБ
en.PcDiskMin=%1 GB while installing
ru.PcDiskMin=%1 ГБ на время установки
en.PcDiskBest=an SSD
ru.PcDiskBest=SSD
en.PcUnknown=not recognised
ru.PcUnknown=не определено
en.PcGood=This computer suits the game. QUALITY: HIGH is a good start.
ru.PcGood=Компьютер подходит. Начните с качества HIGH.
en.PcFair=The game should run. Start with 1920 × 1080 and QUALITY: LOW in the settings, then go up.
ru.PcFair=Игра должна пойти. Начните с 1920 × 1080 и качества LOW в настройках, потом повышайте.
en.PcPoor=Something is below the minimum. You can install and try, but the game may be slow or not start.
ru.PcPoor=Что-то ниже минимума. Установить и попробовать можно, но игра может тормозить или не запуститься.
en.PcNote=We have measured on one computer only, with an RTX 3080 Ti. The rest is our estimate, and your report helps to correct it.
ru.PcNote=Мы измеряли только на одном компьютере, с RTX 3080 Ti. Остальное — наша оценка, и ваш отзыв поможет её уточнить.
en.Unpacking=Building the city…
ru.Unpacking=Строим город…

[Tasks]
Name: desktop; Description: "{cm:Desktop}"

[InstallDelete]
; An update must not leave the containers of an older beta behind.
Type: filesandordirs; Name: "{app}\CHAOS_ZERO\Content"

[Files]
Source: "Art\Welcome.png"; Flags: dontcopy
Source: "Art\Page.png"; Flags: dontcopy
Source: "Art\Install1.png"; Flags: dontcopy
Source: "Art\Install2.png"; Flags: dontcopy
Source: "Art\Install3.png"; Flags: dontcopy
Source: "Art\Install4.png"; Flags: dontcopy
Source: "Art\Done.png"; Flags: dontcopy
Source: "Font\Oswald.ttf"; DestName: "Oswald.ttf"; Flags: dontcopy
Source: "{code:Payload}"; DestDir: "{app}"; ExternalSize: {#Unpacked}; Flags: external extractarchive recursesubdirs createallsubdirs ignoreversion

[Icons]
Name: "{autoprograms}\CHAOS ZERO\CHAOS ZERO"; Filename: "{app}\CHAOS_ZERO.exe"; Parameters: "-d3d11 -highdpi"; WorkingDir: "{app}"
Name: "{autoprograms}\CHAOS ZERO\CHAOS ZERO ({cm:Windowed})"; Filename: "{app}\CHAOS_ZERO.exe"; Parameters: "-ZeroWindow7 -windowed -ResX=1600 -ResY=900 -d3d11 -highdpi"; WorkingDir: "{app}"
Name: "{autoprograms}\CHAOS ZERO\{cm:UninstallProgram,CHAOS ZERO}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\CHAOS ZERO"; Filename: "{app}\CHAOS_ZERO.exe"; Parameters: "-d3d11 -highdpi"; WorkingDir: "{app}"; Tasks: desktop

[Run]
Filename: "{app}\CHAOS_ZERO.exe"; Parameters: "-d3d11 -highdpi"; WorkingDir: "{app}"; Description: "{cm:Play}"; Flags: postinstall nowait skipifsilent
Filename: "{#Repo}"; Description: "{cm:Page}"; Flags: postinstall shellexec nowait skipifsilent unchecked

[UninstallDelete]
Type: files; Name: "{app}\MY-COMPUTER.txt"
Type: filesandordirs; Name: "{app}\CHAOS_ZERO\Saved"
Type: dirifempty; Name: "{app}"

[Code]
var
  Fetch: TDownloadWizardPage;
  Check: TOutputProgressWizardPage;
  Folder, Shown: String;
  Machine: TWizardPage;
  Facts: String;
  Worst, RowTop: Integer;

function AddFontResourceEx(FileName: String; Flags, Reserved: LongWord): Integer;
  external 'AddFontResourceExW@gdi32.dll stdcall setuponly';
function RemoveFontResourceEx(FileName: String; Flags, Reserved: LongWord): Boolean;
  external 'RemoveFontResourceExW@gdi32.dll stdcall setuponly';

function InstalledMemory(var KB: Int64): Boolean;
  external 'GetPhysicallyInstalledSystemMemory@kernel32.dll stdcall setuponly delayload';
function RegGetValue(Key: LongWord; SubKey, Name: String; Flags, Kind: LongWord; var Data: Int64; var Size: LongWord): Integer;
  external 'RegGetValueW@advapi32.dll stdcall setuponly delayload';
function D3D11CreateDevice(Adapter, Driver, Software, Flags, Levels, Count, Sdk, Device: LongWord; var Level: LongWord; Context: LongWord): Integer;
  external 'D3D11CreateDevice@d3d11.dll stdcall setuponly delayload';

function PartName(I: Integer): String;
begin
  Result := Format('{#Stem}.7z.%.3d', [I]);
end;

function PartHash(I: Integer): String;
begin
  case I of
    #for {H = 1; H <= Parts; H++} HashCase
  end;
end;

function BesideSetup: Boolean;
var
  I: Integer;
begin
  Result := True;
  for I := 1 to {#Parts} do
    if not FileExists(ExpandConstant('{src}\') + PartName(I)) then Result := False;
end;

function Payload(Param: String): String;
begin
  Result := AddBackslash(Folder) + PartName(1);
end;

procedure Backdrop(const Name: String);
var
  Pictures: TArrayOfGraphic;
begin
  if (Shown = Name) or WizardSilent then Exit;
  Shown := Name;
  try
    ExtractTemporaryFile(Name);
    SetArrayLength(Pictures, 1);
    Pictures[0] := TPngImage.Create;
    Pictures[0].LoadFromFile(ExpandConstant('{tmp}\') + Name);
    WizardSetBackImage(Pictures, True, True, 255);
  except
    Log('Backdrop ' + Name + ': ' + GetExceptionMessage);
  end;
end;

function Tidy(S: String): String;
var
  I: Integer;
begin
  StringChangeEx(S, '(R)', '', True);
  StringChangeEx(S, '(TM)', '', True);
  StringChangeEx(S, ' CPU', '', True);
  StringChangeEx(S, ' Processor', '', True);
  I := Pos(' @', S);
  if I > 0 then S := Copy(S, 1, I - 1);
  I := Pos('th Gen ', S);
  if (I > 0) and (I < 4) then S := Copy(S, I + 7, 200);
  while StringChangeEx(S, '  ', ' ', True) > 0 do;
  Result := Trim(S);
end;

// The adapter with the most memory of its own. A laptop has two.
procedure Graphics(var Name: String; var Bytes: Int64);
var
  Keys: TArrayOfString;
  I: Integer;
  Root, Text: String;
  Own: Int64;
  Size: LongWord;
begin
  Name := '';
  Bytes := -1;
  Root := 'SYSTEM\CurrentControlSet\Control\Class\{4d36e968-e325-11ce-bfc1-08002be10318}';
  if not RegGetSubkeyNames(HKLM64, Root, Keys) then Exit;
  for I := 0 to GetArrayLength(Keys) - 1 do begin
    if (Length(Keys[I]) <> 4) or not RegQueryStringValue(HKLM64, Root + '\' + Keys[I], 'DriverDesc', Text) then Continue;
    if (Pos('Remote', Text) > 0) or (Pos('Basic', Text) > 0) or (Pos('Virtual', Text) > 0) then Continue;
    Own := 0;
    Size := 8;
    // $10000: the 64-bit view. $FFFF: whatever type the driver wrote.
    if RegGetValue($80000002, Root + '\' + Keys[I], 'HardwareInformation.qwMemorySize', $1FFFF, 0, Own, Size) <> 0 then Own := 0;
    if Own > Bytes then begin
      Name := Tidy(Text);
      Bytes := Own;
    end;
  end;
end;

function Direct3D11: Boolean;
var
  Level: LongWord;
begin
  Result := True;
  Level := 0;
  try
    // A device on the ordinary driver, without keeping it: only the answer counts.
    Result := (D3D11CreateDevice(0, 1, 0, 0, 0, 0, 7, 0, Level, 0) >= 0) and (Level >= $B000);
  except
    Log('Direct3D: ' + GetExceptionMessage);
  end;
end;

function Piece(X, Y, W, Points: Integer; Colour: TColor; const Text: String): TNewStaticText;
begin
  Result := TNewStaticText.Create(Machine);
  Result.Parent := Machine.Surface;
  Result.AutoSize := False;
  Result.WordWrap := True;
  Result.Left := ScaleX(X);
  Result.Top := ScaleY(Y);
  Result.Width := ScaleX(W);
  Result.Height := ScaleY(34);
  Result.Font.Size := Points;
  // The dark style would paint every letter white.
  Result.StyleElements := Result.StyleElements - [seFont];
  Result.Font.Color := Colour;
  Result.Caption := Text;
end;

// State: 0 good, 1 enough, 2 below the minimum.
procedure Row(State: Integer; const Id, Here, Least, Best: String);
var
  Colour: TColor;
  Flat: String;
begin
  if State > Worst then Worst := State;
  case State of
    0: Colour := $8FD87B;
    1: Colour := $33B5FF;
  else
    Colour := $5A5AFF;
  end;
  Flat := Here;
  StringChangeEx(Flat, #13#10, ', ', True);
  Facts := Facts + CustomMessage(Id) + ': ' + Flat + #13#10;
  if not WizardSilent then begin
    Piece(0, RowTop - 3, 16, 13, Colour, '●');
    Piece(18, RowTop, 82, 9, $E8E2D6, CustomMessage(Id));
    Piece(102, RowTop, 172, 9, Colour, Here);
    Piece(280, RowTop + 2, 112, 8, $B9AFA0, Least);
    Piece(398, RowTop + 2, 142, 8, $B9AFA0, Best);
  end;
  RowTop := RowTop + 37;
end;

procedure LookAtMachine;
var
  V: TWindowsVersion;
  Text: String;
  Keys: TArrayOfString;
  Threads, State, Gb: Integer;
  Memory, Free, Total, Need: Int64;
begin
  Machine := CreateCustomPage(wpInfoBefore, CustomMessage('Pc'), CustomMessage('PcText'));
  Worst := 0;
  RowTop := 22;
  if not WizardSilent then begin
    Piece(102, 0, 172, 8, $B9AFA0, CustomMessage('PcHere'));
    Piece(280, 0, 112, 8, $B9AFA0, CustomMessage('PcMin'));
    Piece(398, 0, 142, 8, $B9AFA0, CustomMessage('PcBest'));
  end;

  GetWindowsVersionEx(V);
  if V.Build >= 22000 then Text := '11' else Text := '10';
  Row(0, 'PcWindows', FmtMessage(CustomMessage('PcWindowsHere'), [Text, IntToStr(V.Build)]), CustomMessage('PcWindowsMin'), CustomMessage('PcWindowsBest'));

  Threads := 0;
  if RegGetSubkeyNames(HKLM64, 'HARDWARE\DESCRIPTION\System\CentralProcessor', Keys) then Threads := GetArrayLength(Keys);
  if not RegQueryStringValue(HKLM64, 'HARDWARE\DESCRIPTION\System\CentralProcessor\0', 'ProcessorNameString', Text) then Text := CustomMessage('PcUnknown');
  if Threads >= 6 then State := 0 else if (Threads >= 4) or (Threads = 0) then State := 1 else State := 2;
  Row(State, 'PcCpu', FmtMessage(CustomMessage('PcCpuHere'), [Tidy(Text), IntToStr(Threads)]), CustomMessage('PcCpuMin'), CustomMessage('PcCpuBest'));

  Memory := 0;
  try
    if not InstalledMemory(Memory) then Memory := 0;
  except
    Log('Memory: ' + GetExceptionMessage);
  end;
  Gb := (Memory + 524288) div 1048576;
  if Gb >= 15 then State := 0 else if (Gb >= 8) or (Gb = 0) then State := 1 else State := 2;
  if Gb = 0 then Text := CustomMessage('PcUnknown') else Text := FmtMessage(CustomMessage('PcGb'), [IntToStr(Gb)]);
  Row(State, 'PcRam', Text, CustomMessage('PcRamMin'), CustomMessage('PcRamBest'));

  Graphics(Text, Memory);
  Gb := (Memory + 536870912) div 1073741824;
  if Text = '' then begin
    State := 1;
    Text := CustomMessage('PcUnknown');
  end else if not Direct3D11 then begin
    State := 2;
    Text := FmtMessage(CustomMessage('PcGpuOld'), [Text]);
  end else begin
    if Gb >= 6 then State := 0 else if Gb >= 4 then State := 1 else State := 2;
    if Gb > 0 then Text := FmtMessage(CustomMessage('PcGpuHere'), [Text, IntToStr(Gb)]);
  end;
  Row(State, 'PcGpu', Text, CustomMessage('PcGpuMin'), CustomMessage('PcGpuBest'));

  Need := StrToInt64('{#Unpacked}') + 500000000;
  if not BesideSetup then Need := Need + StrToInt64('{#Download}');
  Text := ExtractFileDrive(ExpandConstant('{autopf}'));
  if GetSpaceOnDisk64(AddBackslash(Text), Free, Total) then begin
    if Free >= Need then State := 0 else State := 2;
    Text := FmtMessage(CustomMessage('PcDiskHere'), [Text, IntToStr(Free div 1000000000)]);
  end else begin
    State := 1;
    Text := CustomMessage('PcUnknown');
  end;
  Row(State, 'PcDisk', Text, FmtMessage(CustomMessage('PcDiskMin'), [IntToStr(Need div 1000000000 + 1)]), CustomMessage('PcDiskBest'));

  case Worst of
    0: Text := CustomMessage('PcGood');
    1: Text := CustomMessage('PcFair');
  else
    Text := CustomMessage('PcPoor');
  end;
  if not WizardSilent then begin
    Piece(0, RowTop + 6, 540, 10, $FFFFFF, Text);
    Piece(0, RowTop + 48, 540, 8, $B9AFA0, CustomMessage('PcNote'));
  end;
  Log('Computer, worst state ' + IntToStr(Worst) + #13#10 + Facts);
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  Lines: TArrayOfString;
begin
  if CurStep <> ssPostInstall then Exit;
  // For a report. It stays on this computer.
  SetArrayLength(Lines, 2);
  Lines[0] := 'CHAOS ZERO {#Label}';
  Lines[1] := Facts;
  SaveStringsToUTF8File(ExpandConstant('{app}\MY-COMPUTER.txt'), Lines, False);
end;

procedure InitializeWizard;
begin
  try
    ExtractTemporaryFile('Oswald.ttf');
    AddFontResourceEx(ExpandConstant('{tmp}\Oswald.ttf'), $10, 0);
    WizardForm.WelcomeLabel1.Font.Name := 'RainfallHead';
    WizardForm.FinishedHeadingLabel.Font.Name := 'RainfallHead';
    WizardForm.PageNameLabel.Font.Name := 'RainfallHead';
  except
    Log('Font: ' + GetExceptionMessage);
  end;
  WizardForm.PageNameLabel.Font.Size := 15;
  WizardForm.PageNameLabel.AutoSize := True;
  WizardForm.PageNameLabel.Top := ScaleY(8);
  WizardForm.PageDescriptionLabel.Top := WizardForm.PageNameLabel.Top + WizardForm.PageNameLabel.Height + ScaleY(2);
  WizardForm.PageDescriptionLabel.Left := WizardForm.PageNameLabel.Left;
  // The wordmark is a part of the picture and stands above these lines.
  WizardForm.WelcomeLabel1.Font.Size := 21;
  WizardForm.WelcomeLabel1.Top := ScaleY(118);
  WizardForm.WelcomeLabel1.Height := ScaleY(44);
  WizardForm.WelcomeLabel2.Top := ScaleY(168);
  WizardForm.WelcomeLabel2.Height := WizardForm.WelcomePage.Height - WizardForm.WelcomeLabel2.Top;
  WizardForm.WelcomeLabel2.Font.Size := 10;
  WizardForm.FinishedHeadingLabel.Font.Size := 21;
  WizardForm.FinishedLabel.Font.Size := 10;
  WizardForm.WelcomeLabel1.Caption := CustomMessage('Hello');
  if BesideSetup then
    WizardForm.WelcomeLabel2.Caption := FmtMessage(CustomMessage('About'), [CustomMessage('HaveAll')])
  else
    WizardForm.WelcomeLabel2.Caption := FmtMessage(CustomMessage('About'), [CustomMessage('WillFetch')]);
  Fetch := CreateDownloadPage(CustomMessage('Fetching'), CustomMessage('FetchingText'), nil);
  Fetch.ShowBaseNameInsteadOfUrl := True;
  Check := CreateOutputProgressPage(CustomMessage('Checking'), CustomMessage('CheckingText'));
  LookAtMachine;
end;

procedure DeinitializeSetup;
begin
  if FileExists(ExpandConstant('{tmp}\Oswald.ttf')) then
    RemoveFontResourceEx(ExpandConstant('{tmp}\Oswald.ttf'), $10, 0);
end;

procedure CurPageChanged(CurPageID: Integer);
begin
  case CurPageID of
    wpWelcome: Backdrop('Welcome.png');
    wpInstalling: Backdrop('Install1.png');
    wpFinished: begin
      Backdrop('Done.png');
      WizardForm.FinishedHeadingLabel.Caption := CustomMessage('Ready');
      WizardForm.FinishedLabel.Caption := CustomMessage('ReadyText');
    end;
  else
    Backdrop('Page.png');
  end;
  if CurPageID = wpInstalling then WizardForm.StatusLabel.Caption := CustomMessage('Unpacking');
end;

procedure CurInstallProgressChanged(CurProgress, MaxProgress: Integer);
begin
  if MaxProgress <= 0 then Exit;
  case (Int64(CurProgress) * 4) div MaxProgress of
    0: Backdrop('Install1.png');
    1: Backdrop('Install2.png');
    2: Backdrop('Install3.png');
  else
    Backdrop('Install4.png');
  end;
end;

function Room(const Where: String; Need: Int64): Boolean;
var
  Free, Total: Int64;
begin
  Result := True;
  if GetSpaceOnDisk64(AddBackslash(ExtractFileDrive(Where)), Free, Total) then Result := Free >= Need;
  if not Result then
    SuppressibleMsgBox(FmtMessage(CustomMessage('NoRoom'), [ExtractFileDrive(Where), IntToStr(Need div 1000000000 + 1)]), mbError, MB_OK, IDOK);
end;

function VolumesWhole: Boolean;
var
  I: Integer;
  Name: String;
begin
  Result := False;
  if not BesideSetup then Exit;
  Result := True;
  Check.Show;
  try
    for I := 1 to {#Parts} do begin
      Check.SetText(PartName(I), '');
      Check.SetProgress(I - 1, {#Parts});
      Name := ExpandConstant('{src}\') + PartName(I);
      if CompareText(GetSHA256OfFile(Name), PartHash(I)) <> 0 then begin
        Result := False;
        SuppressibleMsgBox(FmtMessage(CustomMessage('Broken'), [PartName(I)]), mbInformation, MB_OK, IDOK);
        Break;
      end;
    end;
  finally
    Check.Hide;
  end;
end;

function Bring: Boolean;
var
  I: Integer;
  Base: String;
begin
  Result := False;
  Base := ExpandConstant('{param:BaseUrl|{#Repo}/releases/download/{#Tag}}');
  Fetch.Clear;
  for I := 1 to {#Parts} do
    Fetch.Add(Base + '/' + PartName(I), PartName(I), PartHash(I));
  Fetch.Show;
  try
    try
      Fetch.Download;
      Folder := ExpandConstant('{tmp}');
      Result := True;
    except
      if Fetch.AbortedByUser then
        Log('Download stopped by the user.')
      else
        SuppressibleMsgBox(FmtMessage(CustomMessage('FetchFailed'), [GetExceptionMessage]), mbCriticalError, MB_OK, IDOK);
    end;
  finally
    Fetch.Hide;
  end;
end;

function NextButtonClick(CurPageID: Integer): Boolean;
var
  Need: Int64;
begin
  Result := True;
  if CurPageID <> wpReady then Exit;
  Backdrop('Install1.png');
  Need := StrToInt64('{#Unpacked}');
  if VolumesWhole then begin
    Folder := ExpandConstant('{src}');
    Result := Room(WizardDirValue, Need + 500000000);
    Exit;
  end;
  // The volumes wait in the temporary folder until they are unpacked.
  if CompareText(ExtractFileDrive(ExpandConstant('{tmp}')), ExtractFileDrive(WizardDirValue)) = 0 then
    Result := Room(WizardDirValue, Need + StrToInt64('{#Download}') + 500000000)
  else
    Result := Room(WizardDirValue, Need + 500000000) and Room(ExpandConstant('{tmp}'), StrToInt64('{#Download}') + 500000000);
  if Result then Result := Bring;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  Saves: String;
begin
  if CurUninstallStep <> usPostUninstall then Exit;
  Saves := ExpandConstant('{localappdata}\CHAOS_ZERO');
  if DirExists(Saves) and not UninstallSilent then
    if MsgBox(CustomMessage('Saves'), mbConfirmation, MB_YESNO or MB_DEFBUTTON2) = IDYES then
      DelTree(Saves, True, True, True);
end;
