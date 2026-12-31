#include "DHNews.h"
#include "DHState.h"
#include "Dom/JsonObject.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

// Runs after the game has closed: the old files aside, the new ones in, the old ones back if anything is in the way, and the game again.
static const TCHAR* SwapText = TEXT(R"PS(param([int]$Id, [string]$Root, [string]$Stage, [string]$More = '')
$ErrorActionPreference = 'Stop'
$log = Join-Path $PSScriptRoot 'swap.log'; $bad = Join-Path $PSScriptRoot 'swap.failed'
function Say($t) { try { Add-Content -LiteralPath $log -Value ((Get-Date -Format 'HH:mm:ss ') + $t) } catch {} }
Set-Location -LiteralPath $env:SystemRoot; [Environment]::CurrentDirectory = $env:SystemRoot
for ($i = 0; $i -lt 240 -and (Get-Process -Id $Id -ErrorAction SilentlyContinue); $i++) { Start-Sleep -Milliseconds 500 }
$new = Join-Path $Stage 'Dead Hook'; $old = Join-Path $Stage 'old'; $done = @(); $ok = $true
Say "into $Root"
try {
  if (!(Test-Path -LiteralPath (Join-Path $new 'DeadHook.exe'))) { throw 'nothing unpacked' }
  New-Item -ItemType Directory -Force -Path $old | Out-Null
  foreach ($f in @(Get-ChildItem -LiteralPath $new -Force)) {
    $to = Join-Path $Root $f.Name; $moved = $false
    for ($k = 0; !$moved; $k++) {
      try { if (Test-Path -LiteralPath $to) { Move-Item -LiteralPath $to -Destination (Join-Path $old $f.Name) }; $moved = $true }
      catch { if ($k -ge 40) { throw }; Start-Sleep -Milliseconds 500 }
    }
    $done += $f.Name
    Move-Item -LiteralPath $f.FullName -Destination $to
  }
} catch {
  $ok = $false; Say "went back: $_"
  foreach ($n in $done) {
    $to = Join-Path $Root $n; $was = Join-Path $old $n
    try { if (Test-Path -LiteralPath $was) { if (Test-Path -LiteralPath $to) { Move-Item -LiteralPath $to -Destination (Join-Path $new $n) }; Move-Item -LiteralPath $was -Destination $to } } catch { Say "left: $n $_" }
  }
  Set-Content -LiteralPath $bad -Value 'x'
}
if ($ok) {
  $s = Join-Path $old 'DeadHook\Saved'; $t = Join-Path $Root 'DeadHook\Saved'
  try { if ((Test-Path -LiteralPath $s) -and !(Test-Path -LiteralPath $t)) { Move-Item -LiteralPath $s -Destination $t } } catch { Say "saved: $_" }
  Say 'done'
}
$left = @(); if (!$ok) { $left = @(Get-ChildItem -LiteralPath $old -Force -ErrorAction SilentlyContinue) }
if ($left.Count -eq 0) { try { Remove-Item -LiteralPath $Stage -Recurse -Force } catch { Say "kept: $_" } }
$exe = Join-Path $Root 'DeadHook.exe'
if ($More) { Start-Process -FilePath $exe -WorkingDirectory $Root -ArgumentList $More } else { Start-Process -FilePath $exe -WorkingDirectory $Root }
)PS");

UDHNews* UDHNews::Get(const UObject* O) { const UWorld* W = GEngine ? GEngine->GetWorldFromContextObject(O, EGetWorldErrorMode::ReturnNull) : nullptr; UGameInstance* G = W ? W->GetGameInstance() : nullptr; return G ? G->GetSubsystem<UDHNews>() : nullptr; }
static FString Repo() { FString R; GConfig->GetString(TEXT("DeadHook.Updates"), TEXT("Repo"), R, GGameIni); return R; }
static FString Sys(const TCHAR* N) { return FPlatformMisc::GetEnvironmentVariable(TEXT("SystemRoot")) / TEXT("System32") / N; }
static FString Home() { return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Updates")); }
static bool Trying() { return FParse::Param(FCommandLine::Get(), TEXT("Test")); }
FString UDHNews::Here() { FString V; if (Trying() && FParse::Value(FCommandLine::Get(), TEXT("AsVersion="), V)) return V; GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), V, GGameIni); return V.IsEmpty() ? FString(TEXT("0")) : V; }
/** 3.10.0 is newer than 3.9.2. */
bool UDHNews::Newer(const FString& A, const FString& B) { TArray<FString> X, Y; A.ParseIntoArray(X, TEXT(".")); B.ParseIntoArray(Y, TEXT(".")); for (int32 I = 0; I < FMath::Max(X.Num(), Y.Num()); I++) { const int32 P = X.IsValidIndex(I) ? FCString::Atoi(*X[I]) : 0, Q = Y.IsValidIndex(I) ? FCString::Atoi(*Y[I]) : 0; if (P != Q) return P > Q; } return false; }
/** Tests talk to a server on this computer instead. */
FString UDHNews::Local() const { FString A; return Trying() && FParse::Value(FCommandLine::Get(), TEXT("Updates="), A) && A.StartsWith(TEXT("http://127.0.0.1:")) ? A : FString(); }
FString UDHNews::Root() const { FString A; if (Trying() && FParse::Value(FCommandLine::Get(), TEXT("UpdatesRoot="), A)) return FPaths::ConvertRelativePathToFull(A); return FPaths::ConvertRelativePathToFull(FPaths::RootDir()); }
FString UDHNews::Stage() const { return Root() / TEXT(".update"); }

void UDHNews::Initialize(FSubsystemCollectionBase& C)
{
	Super::Initialize(C); if (!PLATFORM_WINDOWS || IsRunningCommandlet()) return; IFileManager& M = IFileManager::Get(); const FString Bad = Home() / TEXT("swap.failed"); if (M.FileExists(*Bad)) { M.Delete(*Bad); Last = TEXT("The last update couldn't be put in place, so nothing was changed. Close every copy of the game and try again"); }
	Beat = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UDHNews::Tick), .1f);
}
void UDHNews::Deinitialize() { if (Beat.IsValid()) FTSTicker::RemoveTicker(Beat); Hush(); Super::Deinitialize(); }
void UDHNews::Go(EState S, const FString& W) { State = S; Why = W; For = 0.f; static const TCHAR* N[] = { TEXT("idle"), TEXT("asking"), TEXT("newest"), TEXT("found"), TEXT("loading"), TEXT("checking"), TEXT("unpacking"), TEXT("ready"), TEXT("failed") }; UE_LOG(LogTemp, Display, TEXT("NEWS %s %s %s"), N[S], *Version, *W); }
bool UDHNews::Run(const TCHAR* Exe, const FString& Args, bool bHear) { Hush(); Heard.Reset(); const FString E = Sys(Exe); if (!IFileManager::Get().FileExists(*E)) return false; if (bHear) FPlatformProcess::CreatePipe(Out, In); Proc = FPlatformProcess::CreateProc(*E, *Args, false, true, true, nullptr, -1, nullptr, In); return Proc.IsValid(); }
void UDHNews::Hush() { if (Proc.IsValid()) { if (FPlatformProcess::IsProcRunning(Proc)) { FPlatformProcess::TerminateProc(Proc, true); FPlatformProcess::WaitForProc(Proc); } FPlatformProcess::CloseProc(Proc); Proc.Reset(); } if (Out || In) { FPlatformProcess::ClosePipe(Out, In); Out = In = nullptr; } }
void UDHNews::Drop(const FString& W) { Hush(); IFileManager::Get().DeleteDirectory(*Stage(), false, true); Go(Failed, W); }

void UDHNews::Ask()
{
	if (Busy() || State == Ready) return; Go(Asking); IFileManager& M = IFileManager::Get(); M.MakeDirectory(*Home(), true); const FString F = Home() / TEXT("latest.json"); M.Delete(*F); const FString L = Local();
	const FString U = L.IsEmpty() ? FString::Printf(TEXT("https://api.github.com/repos/%s/releases/latest"), *Repo()) : L / TEXT("latest");
	if (!Run(TEXT("curl.exe"), FString::Printf(TEXT("-sSfL --max-time 12 --max-redirs 4 %s-A DeadHook-Updater -H \"Accept: application/vnd.github+json\" -o \"%s\" \"%s\""), L.IsEmpty() ? TEXT("--proto =https ") : TEXT(""), *F, *U))) Go(Failed, TEXT("Couldn't look for updates. Are you online?"));
}

void UDHNews::Read(const FString& Json)
{
	const TCHAR* Odd = TEXT("GitHub sent something unexpected. Try again later"); TSharedPtr<FJsonObject> D; if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json), D) || !D.IsValid()) { Go(Failed, Odd); return; }
	FString V; D->TryGetStringField(TEXT("tag_name"), V); V.RemoveFromStart(TEXT("v")); TArray<FString> P; V.ParseIntoArray(P, TEXT("."), false); bool bPlain = P.Num() >= 2 && P.Num() <= 4; for (const FString& X : P) { bPlain &= !X.IsEmpty() && X.Len() < 6; for (TCHAR Ch : X) bPlain &= Ch >= '0' && Ch <= '9'; } if (!bPlain) { Go(Failed, Odd); return; }
	if (!Newer(V, Here())) { Go(Newest); return; } const FString Lo = Local(), Base = Lo.IsEmpty() ? FString::Printf(TEXT("https://github.com/%s/releases/download/"), *Repo()) : Lo + TEXT("/"), Name = FString::Printf(TEXT("DeadHook-%s-Windows.zip"), *V);
	const TArray<TSharedPtr<FJsonValue>>* A = nullptr; if (D->TryGetArrayField(TEXT("assets"), A)) for (const auto& X : *A)
	{
		const TSharedPtr<FJsonObject>* O = nullptr; if (!X->TryGetObject(O)) continue; FString N, S, U; double Z = 0.; (*O)->TryGetStringField(TEXT("name"), N); (*O)->TryGetStringField(TEXT("digest"), S); (*O)->TryGetStringField(TEXT("browser_download_url"), U); (*O)->TryGetNumberField(TEXT("size"), Z); if (N != Name || !S.StartsWith(TEXT("sha256:")) || S.Len() != 71 || !U.StartsWith(Base) || Z < 1.) continue;
		bool bClean = true; for (TCHAR Ch : U) bClean &= FChar::IsAlnum(Ch) && Ch < 128 ? true : Ch == ':' || Ch == '/' || Ch == '.' || Ch == '-' || Ch == '_'; if (!bClean) continue; Version = V; Big = int64(Z); Sum = S.RightChop(7).ToLower(); Link = U; Go(Found); return;
	}
	Go(Failed, FString::Printf(TEXT("Version %s is out, but its download isn't up yet"), *V));
}

double UDHNews::Got() const { return State == Loading && Big > 0 ? FMath::Clamp(double(FMath::Max(int64(0), IFileManager::Get().FileSize(*(Stage() / TEXT("new.zip"))))) / Big, 0., 1.) : 0.; }

void UDHNews::Fetch()
{
	if (State != Found && !(State == Failed && Again())) return; IFileManager& M = IFileManager::Get(); const FString St = Stage(), R = Root(); if (!M.FileExists(*(R / TEXT("DeadHook.exe")))) { Go(Failed, TEXT("This copy of the game can't be updated from in here")); return; }
	M.DeleteDirectory(*St, false, true); if (!M.MakeDirectory(*St, true) || !FFileHelper::SaveStringToFile(TEXT("x"), *(St / TEXT("try")))) { Go(Failed, TEXT("The game's folder can't be written to. Move the game out of Program Files and try again")); return; }
	uint64 All = 0, Free = 0; if (FPlatformMisc::GetDiskTotalAndFreeSpace(St, All, Free) && Free < uint64(Big) * 3) { Drop(FString::Printf(TEXT("There isn't enough room on the disk. The update needs %d GB free"), int32(Big * 3 / 1073741824) + 1)); return; }
	Go(Loading); if (!Run(TEXT("curl.exe"), FString::Printf(TEXT("-sSfL --max-redirs 8 --connect-timeout 20 --speed-limit 1000 --speed-time 60 --retry 3 %s-A DeadHook-Updater -o \"%s\" \"%s\""), Local().IsEmpty() ? TEXT("--proto =https --proto-redir =https ") : TEXT(""), *(St / TEXT("new.zip")), *Link))) Drop(TEXT("The download didn't start"));
}
void UDHNews::Stop() { if (State != Loading) return; Hush(); IFileManager::Get().DeleteDirectory(*Stage(), false, true); Go(Found); }

/** Leaves, so that the files can be changed. The game comes back by itself. */
void UDHNews::Install()
{
	if (State != Ready) return; const FString F = Home() / TEXT("swap.ps1"); FString More; if (Trying()) { More = TEXT("-Test"); FString Sv; if (FParse::Value(FCommandLine::Get(), TEXT("Save="), Sv)) More += TEXT(" -Save=") + Sv; if (FParse::Param(FCommandLine::Get(), TEXT("nullrhi"))) More += TEXT(" -nullrhi -nosound -unattended"); }
	auto W = [](const FString& P) { return P.Replace(TEXT("/"), TEXT("\\")); }; FString A = FString::Printf(TEXT("-NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File \"%s\" -Id %u -Root \"%s\" -Stage \"%s\""), *W(F), FPlatformProcess::GetCurrentProcessId(), *W(Root()).TrimChar(TEXT('\\')), *W(Stage())); if (!More.IsEmpty()) A += FString::Printf(TEXT(" -More \"%s\""), *More);
	FProcHandle H; if (FFileHelper::SaveStringToFile(SwapText, *F, FFileHelper::EEncodingOptions::ForceUTF8)) H = FPlatformProcess::CreateProc(*Sys(TEXT("WindowsPowerShell/v1.0/powershell.exe")), *A, true, true, true, nullptr, 0, *Home(), nullptr); /* not in the folder that has to move */ if (!H.IsValid()) { Go(Failed, TEXT("Windows didn't start the update")); return; }
	FPlatformProcess::CloseProc(H); UE_LOG(LogTemp, Display, TEXT("NEWS leaves for %s"), *Version); FPlatformMisc::RequestExit(false);
}

bool UDHNews::Tick(float Dt)
{
	For += Dt; if (!bAsked && (Wait -= Dt) < 0.f) { bAsked = true; const UDHState* Q = GetGameInstance()->GetSubsystem<UDHState>(); const bool bReal = UE_BUILD_SHIPPING && !Trying(); if (bReal || !Local().IsEmpty()) { if (Trying() || !Q || Q->bNews) { if (bReal) IFileManager::Get().DeleteDirectory(*Stage(), false, true); Ask(); } } }
	Tried(); if (!Busy() || !Proc.IsValid()) return true; if (Out) Heard += FPlatformProcess::ReadPipe(Out); if (FPlatformProcess::IsProcRunning(Proc)) return true; if (Out) Heard += FPlatformProcess::ReadPipe(Out); int32 Rc = -1; FPlatformProcess::GetProcReturnCode(Proc, &Rc); Hush(); const FString Zip = Stage() / TEXT("new.zip");
	if (State == Asking) { FString J; if (Rc != 0 || !FFileHelper::LoadFileToString(J, *(Home() / TEXT("latest.json")))) Go(Failed, TEXT("Couldn't look for updates. Are you online?")); else Read(J); }
	else if (State == Loading) { if (Rc != 0) Drop(TEXT("The download broke off. Check your connection and the free space on your disk")); else { Go(Checking); if (IFileManager::Get().FileSize(*Zip) != Big || !Run(TEXT("certutil.exe"), FString::Printf(TEXT("-hashfile \"%s\" SHA256"), *Zip), true)) Drop(TEXT("The download was damaged, so it was thrown away")); } }
	else if (State == Checking) { if (Rc != 0 || !Heard.Replace(TEXT(" "), TEXT("")).ToLower().Contains(Sum)) { Drop(TEXT("The download was damaged, so it was thrown away")); return true; } Go(Unpacking); if (!Run(TEXT("tar.exe"), FString::Printf(TEXT("-xf \"%s\" -C \"%s\""), *Zip, *Stage()))) Drop(TEXT("The download couldn't be unpacked")); }
	else if (State == Unpacking) { if (Rc != 0 || !IFileManager::Get().FileExists(*(Stage() / TEXT("Dead Hook/DeadHook.exe")))) Drop(TEXT("The download couldn't be unpacked. Check the free space on your disk")); else { IFileManager::Get().Delete(*Zip); Go(Ready); } }
	return true;
}
/** For a test: -UpdatesGo presses the buttons, -UpdatesStop also stops it once in the middle. */
void UDHNews::Tried() { if (!Trying() || !FParse::Param(FCommandLine::Get(), TEXT("UpdatesGo"))) return; if (State == Found && For > 1.f) { Test++; Fetch(); } else if (State == Loading && Test == 1 && FParse::Param(FCommandLine::Get(), TEXT("UpdatesStop")) && Got() > .02) { UE_LOG(LogTemp, Display, TEXT("NEWS at %.0f%%"), Got() * 100.); Stop(); } else if (State == Ready && For > 1.f) Install(); }
