#include "DHState.h"
#include "AudioDevice.h"
#include "Dom/JsonObject.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

UDHState* UDHState::Get(const UObject* On) { const UWorld* W = On ? On->GetWorld() : nullptr; UGameInstance* G = W ? W->GetGameInstance() : nullptr; return G ? G->GetSubsystem<UDHState>() : nullptr; }
void UDHState::Initialize(FSubsystemCollectionBase& C)
{
	Super::Initialize(C); const TCHAR* L = FCommandLine::Get(); FString S; bTest = FParse::Value(L, TEXT("Act="), S) || FParse::Value(L, TEXT("Shots="), S) || FParse::Param(L, TEXT("Test")); if (FParse::Value(L, TEXT("Save="), File)) bTest = false;
	Fetch(); FParse::Value(L, TEXT("Night="), Start); FParse::Value(L, TEXT("Checkpoint="), Checkpoint); if (bTest && Start < 0 && !FParse::Param(L, TEXT("Menu"))) Start = 0; FParse::Value(L, TEXT("Quality="), Quality); FParse::Value(L, TEXT("Cash="), Cash); if (FParse::Param(L, TEXT("Own"))) bOwn = true; bHost = FParse::Param(L, TEXT("Host")); FParse::Value(L, TEXT("Join="), JoinTo); FParse::Value(L, TEXT("Name="), Name);
}
FString UDHState::Path() const { return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("DeadHook") / ((File.IsEmpty() ? FString(TEXT("progress")) : FPaths::GetBaseFilename(File)) + TEXT(".json"))); }
FString UDHState::Money(int32 N) { return FText::AsNumber(N).ToString(); }
void UDHState::Earn(int32 N) { Cash = FMath::Max(0, Cash + N); Keep(); }
bool UDHState::Pay(int32 N) { if (Cash < N) return false; Cash -= N; Keep(); return true; }
void UDHState::Stir(const FString& Kind, float By) { Heat.Add(Kind, FMath::Clamp(Warm(Kind) + By, 0.f, 1.f)); }

template <class T> static TSharedRef<FJsonObject> Pack(const TMap<FString, T>& M) { TSharedRef<FJsonObject> O = MakeShared<FJsonObject>(); for (const auto& K : M) O->SetNumberField(K.Key, K.Value); return O; }
template <class T> static void Unpack(const TSharedPtr<FJsonObject>& B, const TCHAR* Name, TMap<FString, T>& M) { M.Reset(); const TSharedPtr<FJsonObject>* O; if (B->TryGetObjectField(Name, O)) for (const auto& K : (*O)->Values) M.Add(FString(K.Key), T(K.Value->AsNumber())); }
void UDHState::Keep()
{
	if (bTest) return; TSharedRef<FJsonObject> B = MakeShared<FJsonObject>(); auto N = [&](const TCHAR* K, double V) { B->SetNumberField(K, V); }; N(TEXT("version"), 1); N(TEXT("reached"), Reached); N(TEXT("cash"), Cash); N(TEXT("ammo"), Ammo); N(TEXT("beaten"), Beaten); N(TEXT("own"), bOwn); N(TEXT("safe"), Safe); B->SetStringField(TEXT("hand"), Hand);
	B->SetObjectField(TEXT("fix"), Pack(Fix)); B->SetObjectField(TEXT("truck"), Pack(Truck)); B->SetObjectField(TEXT("goods"), Pack(Goods)); B->SetObjectField(TEXT("arms"), Pack(Arms)); B->SetObjectField(TEXT("heat"), Pack(Heat)); B->SetObjectField(TEXT("blocks"), Pack(Blocks));
	TArray<TSharedPtr<FJsonValue>> L; for (const FDHOwned& O : Garage) { TSharedRef<FJsonObject> Q = MakeShared<FJsonObject>(); Q->SetStringField(TEXT("kind"), O.Kind); Q->SetStringField(TEXT("colour"), O.Colour.ToString()); Q->SetNumberField(TEXT("hp"), O.Hp); Q->SetNumberField(TEXT("slot"), O.Slot); Q->SetBoolField(TEXT("yard"), O.bYard); Q->SetNumberField(TEXT("x"), O.At.X); Q->SetNumberField(TEXT("y"), O.At.Y); Q->SetNumberField(TEXT("yaw"), O.Yaw); L.Add(MakeShared<FJsonValueObject>(Q)); } B->SetArrayField(TEXT("garage"), L);
	N(TEXT("quality"), Quality); N(TEXT("volume"), Volume); N(TEXT("music"), Music); N(TEXT("speech"), Speech); N(TEXT("turn"), Turn); N(TEXT("fov"), Fov); N(TEXT("invert"), bInvert); N(TEXT("subtitles"), bSubtitles); N(TEXT("window"), bWindow); B->SetStringField(TEXT("name"), Name); B->SetStringField(TEXT("host"), LastHost);
	FString T; FJsonSerializer::Serialize(B, TJsonWriterFactory<>::Create(&T)); const FString P = Path(); if (FFileHelper::SaveStringToFile(T, *(P + TEXT(".new")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) IFileManager::Get().Move(*P, *(P + TEXT(".new")), true, true); // whole first, then in the place of the old one
}
void UDHState::Fetch()
{
	if (bTest) return; FString T; const FString P = Path(); if (!FFileHelper::LoadFileToString(T, *P) && !FFileHelper::LoadFileToString(T, *(P + TEXT(".new")))) return; TSharedPtr<FJsonObject> B; if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(T), B) || !B) { IFileManager::Get().Copy(*(P + TEXT(".broken")), *P); return; }
	auto N = [&](const TCHAR* K, auto& V) { double D; if (B->TryGetNumberField(K, D)) V = std::remove_reference_t<decltype(V)>(D); }; N(TEXT("reached"), Reached); N(TEXT("cash"), Cash); N(TEXT("ammo"), Ammo); N(TEXT("beaten"), Beaten); N(TEXT("safe"), Safe); N(TEXT("quality"), Quality); N(TEXT("volume"), Volume); N(TEXT("music"), Music); N(TEXT("speech"), Speech); N(TEXT("turn"), Turn); N(TEXT("fov"), Fov); auto Yes = [&](const TCHAR* K, bool& V) { double D; if (B->TryGetNumberField(K, D)) V = D > .5; }; Yes(TEXT("own"), bOwn); Yes(TEXT("invert"), bInvert); Yes(TEXT("subtitles"), bSubtitles); Yes(TEXT("window"), bWindow);
	B->TryGetStringField(TEXT("name"), Name); B->TryGetStringField(TEXT("host"), LastHost); B->TryGetStringField(TEXT("hand"), Hand); Unpack(B, TEXT("fix"), Fix); Unpack(B, TEXT("truck"), Truck); Unpack(B, TEXT("goods"), Goods); Unpack(B, TEXT("arms"), Arms); Unpack(B, TEXT("heat"), Heat); Unpack(B, TEXT("blocks"), Blocks);
	Reached = FMath::Clamp(Reached, 1, 46); Cash = FMath::Max(0, Cash); Quality = FMath::Clamp(Quality, 0, 2); Garage.Reset(); const TArray<TSharedPtr<FJsonValue>>* L; if (B->TryGetArrayField(TEXT("garage"), L)) for (const auto& V : *L) { const auto Q = V->AsObject(); FDHOwned& O = Garage.AddDefaulted_GetRef(); O.Kind = Q->GetStringField(TEXT("kind")); O.Colour.InitFromString(Q->GetStringField(TEXT("colour"))); O.Hp = Q->GetNumberField(TEXT("hp")); O.Slot = Q->GetIntegerField(TEXT("slot")); O.bYard = Q->GetBoolField(TEXT("yard")); O.At = FVector2D(Q->GetNumberField(TEXT("x")), Q->GetNumberField(TEXT("y"))); O.Yaw = Q->GetNumberField(TEXT("yaw")); }
}
/** Low, Medium, High; and the loudness of everything. */
void UDHState::Apply()
{
	auto Set = [](const TCHAR* N, float V) { if (IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(N)) C->Set(V, ECVF_SetByGameSetting); }; const int32 Q = Quality;
	if (UGameUserSettings* G = GEngine ? GEngine->GetGameUserSettings() : nullptr) { Scalability::FQualityLevels L; L.SetFromSingleQualityLevel(Q == 0 ? 1 : Q == 1 ? 2 : 3); L.ResolutionQuality = Q == 0 ? 50.f : Q == 1 ? 62.f : 75.f; L.ViewDistanceQuality = 3; L.TextureQuality = Q + 1; Scalability::SetQualityLevels(L); }
	Set(TEXT("r.Streaming.LimitPoolSizeToVRAM"), 1.f); Set(TEXT("r.Streaming.PoolSize"), Q == 0 ? 500.f : Q == 1 ? 800.f : 1200.f); // a card that is asked for more than it has hangs
	Set(TEXT("r.Lumen.Reflections.Allow"), 1.f); Set(TEXT("r.VolumetricFog"), Q > 0 ? 1.f : 0.f); Set(TEXT("r.Shadow.Virtual.ResolutionLodBiasLocal"), Q == 2 ? 0.f : Q == 1 ? 1.f : 2.f); Set(TEXT("r.Lumen.DiffuseIndirect.Allow"), Q > 0 ? 1.f : 0.f); if (GEngine) if (FAudioDevice* A = GEngine->GetMainAudioDeviceRaw()) A->SetTransientPrimaryVolume(Volume);
}
