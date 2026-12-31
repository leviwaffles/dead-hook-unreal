#include "DHPaper.h"
#include "DHDanny.h"
#include "DHWords.h"
#include "DHCity.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHStory.h"
#include "DHState.h"
#include "DHKeep.h"
#include "DHGarage.h"
#include "DHGrab.h"
#include "DHTown.h"
#include "DHArms.h"
#include "DHCar.h"
#include "DHNet.h"
#include "EngineUtils.h"
#include "UnrealClient.h"
#include "ImageUtils.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonWriter.h"
#include "Serialization/JsonSerializer.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"

UDHPaper* UDHPaper::Get(const UObject* On) { const UWorld* W = On ? On->GetWorld() : nullptr; return W ? W->GetSubsystem<UDHPaper>() : nullptr; }
void UDHPaper::Deinitialize() { if (Taking.IsValid()) UGameViewportClient::OnScreenshotCaptured().Remove(Taking); Super::Deinitialize(); }

// ---- the Morning Ballast ------------------------------------------------------------------------------------------------------
constexpr int32 PicW = 720, PicH = 346, Apart = 8, KeepMost = 20;
FString UDHPaper::Dir() const { const UDHState* S = UDHState::Get(this); return FPaths::ProjectSavedDir() / TEXT("DeadHook") / (S && S->bTest ? TEXT("papers_test") : TEXT("papers")); }
void UDHPaper::Read()
{
	if (bRead) return; bRead = true; FString T; TSharedPtr<FJsonObject> O; if (!FFileHelper::LoadFileToString(T, *(Dir() / TEXT("papers.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(T), O) || !O) return; O->TryGetNumberField(TEXT("serial"), Serial); const TArray<TSharedPtr<FJsonValue>>* A = nullptr;
	if (O->TryGetArrayField(TEXT("heads"), A)) for (const auto& V : *A) Heads.Add(int32(V->AsNumber())); if (O->TryGetArrayField(TEXT("papers"), A)) for (const auto& V : *A) { const TSharedPtr<FJsonObject> P = V->AsObject(); if (!P) continue; FDHPaper& Q = Old.AddDefaulted_GetRef(); P->TryGetNumberField(TEXT("no"), Q.No); P->TryGetNumberField(TEXT("night"), Q.Night); P->TryGetStringField(TEXT("head"), Q.Head); P->TryGetStringField(TEXT("text"), Q.Text); P->TryGetStringField(TEXT("more"), Q.More); P->TryGetStringField(TEXT("small"), Q.Small); P->TryGetStringField(TEXT("photo"), Q.Photo); }
}
void UDHPaper::Write()
{
	TSharedRef<FJsonObject> O = MakeShared<FJsonObject>(); O->SetNumberField(TEXT("serial"), Serial); TArray<TSharedPtr<FJsonValue>> H, L; for (int32 I : Heads) H.Add(MakeShared<FJsonValueNumber>(I)); for (const FDHPaper& P : Old) { TSharedPtr<FJsonObject> Q = MakeShared<FJsonObject>(); Q->SetNumberField(TEXT("no"), P.No); Q->SetNumberField(TEXT("night"), P.Night); Q->SetStringField(TEXT("head"), P.Head); Q->SetStringField(TEXT("text"), P.Text); Q->SetStringField(TEXT("more"), P.More); Q->SetStringField(TEXT("small"), P.Small); Q->SetStringField(TEXT("photo"), P.Photo); L.Add(MakeShared<FJsonValueObject>(Q)); } O->SetArrayField(TEXT("heads"), H); O->SetArrayField(TEXT("papers"), L);
	FString T; FJsonSerializer::Serialize(O, TJsonWriterFactory<>::Create(&T)); FFileHelper::SaveStringToFile(T, *(Dir() / TEXT("papers.json")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
void UDHPaper::Note(const FString& K, int32 Sum, const FString& P) { News.Add({ K, P, Sum }); }
void UDHPaper::Fresh() { News.Reset(); Film.Reset(); Cool = 0.f; Taken = Freed = Raids = Shots = 0; PeakWas = 0; if (ADHStory* Y = ADHStory::Get(this)) { Y->Spent = 0.f; Y->Took = Y->Felled = Y->Worst = 0; } }
/** A photograph of what is happening now: the middle of the picture, where nothing is written. A few each night at most. */
void UDHPaper::Snap(const FString& Why)
{
	static const TCHAR* K[] = { TEXT("start"), TEXT("wanted1"), TEXT("wanted2"), TEXT("wanted3"), TEXT("taken"), TEXT("shot"), TEXT("raid"), TEXT("ko"), TEXT("tow") }; static const int32 V[] = { 0, 2, 3, 5, 4, 5, 6, 1, 2 }; int32 Worth = 1; for (int32 I = 0; I < 9; I++) if (Why == K[I]) Worth = V[I]; if (!FApp::CanEverRender() || Cool > 0.f || bSnapping || Film.Num() >= 7 || FScreenshotRequest::IsScreenshotRequested()) return; for (const FShot& F : Film) if (F.Worth >= Worth) return; Cool = 25.f; bSnapping = true; TWeakObjectPtr<UDHPaper> Me = this;
	Taking = UGameViewportClient::OnScreenshotCaptured().AddLambda([Me, Worth](int32 W, int32 H, const TArray<FColor>& C) { UDHPaper* P = Me.Get(); if (!P) return; P->bSnapping = false; const int32 X0 = W * .16, Y0 = H * .15, Cw = W * .68, Ch = H * .58; if (Cw < 8 || Ch < 8 || C.Num() < W * H) return; TArray<FColor> Cut; Cut.SetNumUninitialized(Cw * Ch); for (int32 Y = 0; Y < Ch; Y++) for (int32 X = 0; X < Cw; X++) { FColor Q = C[(Y0 + Y) * W + X0 + X]; Q.A = 255; Cut[Y * Cw + X] = Q; } FShot F; F.Worth = Worth; F.Px.SetNumUninitialized(PicW * PicH); FImageUtils::ImageResize(Cw, Ch, Cut, PicW, PicH, F.Px, false); P->Film.Add(MoveTemp(F)); });
	FScreenshotRequest::RequestScreenshot(false);
}
TMap<FString, FString> UDHPaper::Facts(TSet<FString>& G)
{
	const ADHStory* Y = ADHStory::Get(this); const UDHState* S = UDHState::Get(this); TMap<FString, FString> F; const int32 Cars = Y->Took, Ko = Y->Felled, Pk = Y->Worst, Min = FMath::Max(2, int32(Y->Spent / 60.f)); auto Put = [&](const TCHAR* K, int32 V) { F.Add(K, FString::FromInt(V)); }; Put(TEXT("cars"), Cars); Put(TEXT("kos"), Ko); Put(TEXT("minutes"), Min); Put(TEXT("taken"), Taken); Put(TEXT("freed"), Freed); Put(TEXT("held"), S->Guests.Num()); Put(TEXT("shots"), Shots); Put(TEXT("peak"), Pk); F.Add(TEXT("sum"), TEXT("0")); F.Add(TEXT("place"), TEXT("STORE")); const UDHNet* Nt = UDHNet::Get(this); const int32 Nk = Nt && Nt->bOn ? 1 + Nt->Others.Num() : 1; Put(TEXT("nicks"), Nk);
	auto If = [&](bool b, const TCHAR* K) { if (b) G.Add(K); }; G.Add(TEXT("")); If(Cars >= 1, TEXT("towed")); If(Cars >= 3, TEXT("cars3")); If(Ko >= 1, TEXT("ko")); If(Ko >= 5, TEXT("ko5")); if (Pk > 0) G.Add(FString::Printf(TEXT("wanted%d"), Pk)); If(!Cars && !Ko && !Pk && !Taken, TEXT("quiet")); If(Nk > 1, TEXT("nicks")); If(Taken > 0, TEXT("taken")); If(Taken > 1, TEXT("taken2")); If(S->Guests.Num() >= 5, TEXT("held5")); If(Freed > 0, TEXT("freed")); If(Raids > 0, TEXT("raid")); If(Shots > 0, TEXT("shots")); If(S->Cash > 20000, TEXT("rich"));
	for (const FNews& N : News) { G.Add(N.Kind); if (N.Sum) F.Add(TEXT("sum"), FString::FromInt(N.Sum)); if (!N.Place.IsEmpty()) F.Add(TEXT("place"), N.Place.ToUpper()); } return F;
}
static FString Filled(FString T, const TMap<FString, FString>& F) { for (const auto& Q : F) T.ReplaceInline(*(TEXT("%(") + Q.Key + TEXT(")")), *Q.Value); return T; }
void UDHPaper::Roam()
{
	Read(); TSet<FString> G; const TMap<FString, FString> F = Facts(G); TArray<int32> Fit; for (int32 I = 0; I < int32(UE_ARRAY_COUNT(RoamHeads)); I++) if (G.Contains(RoamHeads[I].If) && !Heads.Contains(I)) for (int32 K = 0; K < (*RoamHeads[I].If ? 4 : 1); K++) Fit.Add(I); const int32 I = Fit.Num() ? Fit[FMath::RandRange(0, Fit.Num() - 1)] : int32(UE_ARRAY_COUNT(RoamHeads)) - 1; Heads.Add(I); while (Heads.Num() > Apart) Heads.RemoveAt(0); Print(Filled(RoamHeads[I].Head, F), Filled(RoamHeads[I].Text, F), 0);
}
void UDHPaper::Story(int32 Night) { Read(); Told = Night; const FDHStoryHead& E = StoryHeads[FMath::Clamp(Night, 1, int32(UE_ARRAY_COUNT(StoryHeads))) - 1]; const ADHStory* Y = ADHStory::Get(this); const float Sp = Y->Spent; const int32 A = Y->Took, B = Y->Felled, W = Y->Worst; Print(E.Head, E.Text, Night); ADHStory* Q = ADHStory::Get(this); Q->Spent = Sp; Q->Took = A; Q->Felled = B; Q->Worst = W; }
void UDHPaper::Print(const FString& H, const FString& T, int32 Night)
{
	TSet<FString> G; const TMap<FString, FString> F = Facts(G); auto Num = [&](const TCHAR* K) { return FCString::Atoi(*F[K]); }; TArray<FString> L; const int32 A = Num(TEXT("cars")), B = Num(TEXT("kos")); if (A) L.Add(FString::Printf(TEXT("%d %s missing"), A, A == 1 ? TEXT("car is") : TEXT("cars are"))); if (B) L.Add(FString::Printf(TEXT("%d %s treated for sudden sleep"), B, B == 1 ? TEXT("person was") : TEXT("people were"))); if (Taken) L.Add(FString::Printf(TEXT("%d %s not come home"), Taken, Taken == 1 ? TEXT("has") : TEXT("have")));
	static const TCHAR* Tail[] = { TEXT("Police had no part in any of it."), TEXT("One patrol car was involved."), TEXT("Several patrol cars were involved."), TEXT("Every patrol car was involved.") }; FString Tl = Tail[FMath::Clamp(Num(TEXT("peak")), 0, 3)]; if (Num(TEXT("nicks")) > 1) Tl += FString::Printf(TEXT(" Everybody who saw anything saw the same man, in %d different coats."), Num(TEXT("nicks")));
	FDHPaper P; P.No = ++Serial; P.Night = Night; P.Head = H; P.Text = T; P.More = L.Num() ? FString::Printf(TEXT("%s in %d minutes. %s"), *FString::Join(L, TEXT(", ")), Num(TEXT("minutes")), *Tl) : FString::Printf(TEXT("Nothing else was reported in %d minutes. %s"), Num(TEXT("minutes")), *Tl);
	TArray<FString> Had; for (int32 I = FMath::Max(0, Old.Num() - Apart); I < Old.Num(); I++) Had.Add(Old[I].Small); TArray<FString> Can, Dg; for (const TCHAR* X : SmallLines) if (!Had.Contains(X)) Can.Add(X); for (const TCHAR* X : DogLines) if (!Had.Contains(X)) Dg.Add(X); if (!Night && Dg.Num() && FMath::FRand() < .4f && UDHState::Get(this)->Prep.FindRef(TEXT("dog")) > 0) Can = Dg; P.Small = Can[FMath::RandRange(0, Can.Num() - 1)];
	if (Film.Num()) { const FString Fn = FString::Printf(TEXT("%d.jpg"), P.No); IFileManager::Get().MakeDirectory(*Dir(), true); if (FImageUtils::SaveImageByExtension(*(Dir() / Fn), FImageView(Film.Last().Px.GetData(), PicW, PicH), 86)) P.Photo = Fn; } Old.Add(P); while (Old.Num() > KeepMost) { if (!Old[0].Photo.IsEmpty()) IFileManager::Get().Delete(*(Dir() / FPaths::GetCleanFilename(Old[0].Photo)), false, false, true); Old.RemoveAt(0); }
	Write(); UE_LOG(LogTemp, Display, TEXT("PAPER %d: %s | %s | %s | photo '%s'"), P.No, *P.Head, *P.Text, *P.More, *P.Photo); Fresh(); Lay(P);
}
/** On the table: the photograph comes off the press coarse and black and white. */
void UDHPaper::Lay(const FDHPaper& P)
{
	Now = P; bOpen = true; Picture = nullptr; FImage Im; if (P.Photo.IsEmpty() || !FApp::CanEverRender() || !FImageUtils::LoadImage(*(Dir() / FPaths::GetCleanFilename(P.Photo)), Im)) return; Im.ChangeFormat(ERawImageFormat::BGRA8, EGammaSpace::sRGB); const int32 W = Im.SizeX, H = Im.SizeY, K = 2; UTexture2D* T = UTexture2D::CreateTransient(W * K, H * K, PF_B8G8R8A8); if (!T || W < 2 || H < 2) return; const FColor* Px = reinterpret_cast<const FColor*>(Im.RawData.GetData()); FColor* D = static_cast<FColor*>(T->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE));
	for (int32 Y = 0; Y < H * K; Y++) for (int32 X = 0; X < W * K; X++) { const FColor& C = Px[FMath::Min(H - 1, Y / K) * W + FMath::Min(W - 1, X / K)]; float L = FMath::Pow(FMath::Clamp((C.R * .3f + C.G * .59f + C.B * .11f) / 255.f * 1.9f + .04f, 0.f, 1.f), .72f); const float A = (X * .707f - Y * .707f) / 6.4f, B = (X * .707f + Y * .707f) / 6.4f, Dt = (FMath::Sin(A * PI) * FMath::Sin(B * PI) + 1.f) * .5f; L = FMath::SmoothStep(Dt - .42f, Dt + .42f, L * 1.12f - .06f); D[Y * W * K + X] = FColor(uint8(FMath::Lerp(23.f, 204.f, L)), uint8(FMath::Lerp(22.f, 196.f, L)), uint8(FMath::Lerp(20.f, 176.f, L)), 255); }
	T->GetPlatformData()->Mips[0].BulkData.Unlock(); T->SRGB = true; T->UpdateResource(); Picture = T;
}
void UDHPaper::Archive()
{
	Read(); FDHSheet Q; Q.Title = TEXT("Old papers"); Q.Foot = TEXT("Nobody else keeps these"); TWeakObjectPtr<UDHPaper> Me = this; for (int32 I = Old.Num() - 1; I >= 0; I--) { const FDHPaper P = Old[I]; Q.Rows.Add({ P.Head, FString(), FString(), true, [Me, P] { if (Me.IsValid()) Me->Lay(P); } }); } if (!Old.Num()) Q.Rows.Add({ TEXT("Nothing yet. Sleep on it"), FString(), FString(), false, nullptr }); Q.Cancel = [] {}; if (ADHStory* Y = ADHStory::Get(this)) Y->Ask(Q);
}

// ---- a few words about a key ----------------------------------------------------------------------------------------------------
bool UDHPaper::Hint(const FString& W, bool bNow)
{
	UDHState* S = UDHState::Get(this); if (!S || Tip == W || S->Prep.FindRef(TEXT("hint_") + W) >= 2 || (!bNow && (!Tip.IsEmpty() || Gap > 0.f))) return false; Tip = W; TipFor = 5.5f; Gap = 30.f; S->Prep.FindOrAdd(TEXT("hint_") + W)++; UE_LOG(LogTemp, Display, TEXT("HINT %s"), *W); return true;
}
void UDHPaper::Known(const FString& W) { if (UDHState* S = UDHState::Get(this)) { int32& N = S->Prep.FindOrAdd(TEXT("hint_") + W); N = FMath::Max(N, 2); } }
void UDHPaper::Watch()
{
	ADHCity* C = ADHCity::Get(this); ADHNick* N = C->Nick(); ADHStory* Y = ADHStory::Get(this); const UDHState* S = UDHState::Get(this); const UDHGrab* G = UDHGrab::Get(this); const bool bRoam = Y->Night <= 0; Idle += .4f; if (!Tip.IsEmpty() || Gap > 0.f) return; if (G->Standing() && Hint(TEXT("standoff"))) return; if (C->Wanted > 0 && !G->Standing() && Hint(TEXT("wanted"))) return;
	if (N->Car) { if (N->Car == C->Truck) Hint(TEXT("truck")); else if (FMath::Abs(N->Car->Speed) > 6.f) Hint(TEXT("drive")); return; } if (N->Hp <= 0.f) return;
	if (G->Stage == UDHGrab::Keep) Hint(TEXT("hostage")); else if (G->Robbing() >= 0) Hint(TEXT("rob")); else if (N->Carrying()) Hint(TEXT("carry")); else if (N->Gun()) Hint(TEXT("gun")); else if (N->Moving().Fight > 1.f) Hint(TEXT("fight")); else if (N->Hint.Contains(TEXT("Hold to grab"))) Hint(TEXT("grab")); else if (bRoam && S->Guests.Num() && ADHKeep::High(N->Where())) Hint(TEXT("guests")); else if (bRoam && UDHGrab::Inside(N->Where()) >= 0) Hint(TEXT("shop"));
	else if (bRoam && Idle > 25.f && S->Prep.FindRef(TEXT("hint_map")) <= S->Prep.FindRef(TEXT("hint_wheel"))) { if (Hint(TEXT("map"))) Idle = 0.f; } else if (Idle > 40.f && S->Carry.Num() && Hint(TEXT("wheel"))) Idle = 0.f;
}

// ---- the raid switch --------------------------------------------------------------------------------------------------------------
int32 UDHPaper::Out() const { int32 N = 0; for (const FLamp& L : All) N += L.bOff; return N; }
void UDHPaper::Pull(bool bOn)
{
	if (bDark == bOn || (DarkT < 1.f)) return; UDHState* S = UDHState::Get(this); ADHStory* Y = ADHStory::Get(this); S->Prep.Add(TEXT("blackout"), bOn ? 1 : 0); S->Keep(); if (!bOn) { Y->Tell(TEXT("Everything is as it was")); return; } TArray<FString> L; if (!S->Level(TEXT("floods"))) L.Add(TEXT("floodlights")); if (!S->Level(TEXT("tunnel"))) L.Add(TEXT("the shelf")); if (!S->Level(TEXT("bridges"))) L.Add(TEXT("the bridges")); FString M; for (int32 I = 0; I < L.Num(); I++) M += (I ? I == L.Num() - 1 ? TEXT(" and ") : TEXT(", ") : TEXT("")) + L[I]; { // and whoever works in there has something to say about it
		TWeakObjectPtr<UDHPaper> Me = this; FTimerHandle H; GetWorld()->GetTimerManager().SetTimer(H, [Me] { if (!Me.IsValid() || !Me->bDark) return; const UDHGarage* G = UDHGarage::Get(Me.Get()); const ADHPerson* D = G ? G->Danny.Get() : nullptr; ADHKeep* Kp = ADHKeep::Get(Me.Get()); UDHDanny* Dn = UDHDanny::Get(Me.Get()); if (!Dn || !Dn->Hired() || !IsValid(D) || D->Mood == ADHPerson::Down || !ADHKeep::InHouse(D->GetActorLocation()) || (Kp && Kp->Raided())) return; static const TCHAR* W[] = { TEXT("That's not funny. I was on the ladder."), TEXT("Who did that? I'm holding a hammer in the dark."), TEXT("My heart is on the floor. Somebody step around it.") }; if (const ADHNick* Nk = ADHCity::Get(Me.Get())->Nick()) if (FVector::Dist(D->GetActorLocation(), Nk->Where()) < 3000.) ADHStory::Get(Me.Get())->Say(TEXT("DANNY"), W[FMath::RandRange(0, 2)]); }, 3.4f, false);
	}
	Y->Tell(TEXT("Everything is dark and locked") + (M.IsEmpty() ? FString() : TEXT(". Not bought yet: ") + M));
}
/** Every lamp of the garage and the floor above it, nearest to the switch first. */
void UDHPaper::Gather()
{
	ADHTown* T = ADHTown::Get(this); ADHKeep* K = ADHKeep::Get(this); if (!T || !K) return; const FVector From = K->Lever(); TSet<TPair<USceneComponent*, int32>> Have; All.RemoveAll([](const FLamp& L) { return !L.C.IsValid(); }); for (const FLamp& L : All) Have.Add({ L.C.Get(), L.Slot });
	T->Each([&](const FString& Name, ADHPiece* P) { if (Name != TEXT("home") && !Name.StartsWith(TEXT("fur_"))) return; for (ULocalLightComponent* L : P->Lamps) if (IsValid(L) && ADHKeep::InHouse(L->GetComponentLocation()) && !Have.Contains({ L, -1 })) All.Add({ L, -1, nullptr, float(FVector::Dist(L->GetComponentLocation(), From) * .001 + (L->GetComponentLocation().Z < 400. ? .8 : 0.)), false }); for (UStaticMeshComponent* C : P->Meshes) if (IsValid(C) && ADHKeep::InHouse(C->Bounds.Origin)) for (int32 I = 0; I < C->GetNumMaterials(); I++) if (UMaterialInterface* M = C->GetMaterial(I)) if (T->Lamps.Contains(M) && !Have.Contains({ C, I })) All.Add({ C, I, M, C->Bounds.Origin.Z > 400. ? 1.4f : 2.6f, false }); });
}
void UDHPaper::Set(FLamp& L, bool bOff) { L.bOff = bOff; if (L.Slot < 0) { if (L.C.IsValid()) L.C->SetVisibility(!bOff); return; } static const TCHAR* Dull = TEXT("/Game/Cars/Mat/P_trim.P_trim"); if (UStaticMeshComponent* C = Cast<UStaticMeshComponent>(L.C.Get())) C->SetMaterial(L.Slot, bOff ? LoadObject<UMaterialInterface>(nullptr, Dull) : L.Was.Get()); }
void UDHPaper::Night(float Dt)
{
	UDHState* S = UDHState::Get(this); ADHCity* C = ADHCity::Get(this); ADHKeep* K = ADHKeep::Get(this); if (!K) return; DarkT += Dt; Cover = FMath::Max(0.f, Cover - Dt); const bool bWant = S->Prep.FindRef(TEXT("blackout")) > 0 && S->Level(TEXT("switch")) > 0 && ADHStory::Get(this)->Night <= 0;
	if (bWant != bDark) { bDark = bWant; DarkT = 0.f; Shelf = bDark ? 25.f : 0.f; C->Sound(TEXT("breaker"), K->Lever(), 1.f, bDark ? 1.f : 1.12f); if (bDark) for (int32 I = 0; I < 6; I++) { TWeakObjectPtr<ADHCity> W = C; const FVector P = K->Lever() + FVector(I * 260. - 300., 500., I > 3 ? -300. : 0.); const float V = .4f - I * .04f, Pt = .55f - .03f * I; FTimerHandle H; GetWorld()->GetTimerManager().SetTimer(H, [W, P, V, Pt] { if (W.IsValid()) W->Sound(TEXT("clank"), P, V, Pt); }, .35f + I * .42f, false); } Gather(); }
	if (bDark && DarkT > 5.f) { Again -= Dt; if (Again <= 0.f) { Again = 1.5f; Gather(); } } for (FLamp& L : All) if (L.bOff != bDark && DarkT > L.At) Set(L, bDark); if (!bDark && DarkT > 6.f && All.Num()) { for (FLamp& L : All) if (L.bOff) Set(L, false); All.Reset(); }
	// the lever, and the cage on its hinge
	if (!ArmC.IsValid() || !CageC.IsValid()) { if (S->Level(TEXT("switch"))) if (ADHPiece* P = ADHTown::Get(this)->Standing(TEXT("up_switch"))) for (UStaticMeshComponent* M : P->Meshes) if (IsValid(M)) { const FVector L = M->GetComponentLocation(); if (FVector::Dist(L, FVector(3685., 579., 596.)) < 3.) { ArmC = M; ArmQ = M->GetComponentQuat(); Arm = bDark ? 1.f : 0.f; } else if (FVector::Dist(L, FVector(3685., 584.5, 631.)) < 3.) { CageC = M; CageQ = M->GetComponentQuat(); } if (ArmC == M || CageC == M) M->SetMobility(EComponentMobility::Movable); } }
	else { const float A1 = FMath::Lerp(Arm, bDark ? 1.f : 0.f, 1.f - FMath::Exp(-Dt * 16.f)), C1 = FMath::Lerp(Cage, Cover > 0.f || DarkT < 1.6f ? 1.f : 0.f, 1.f - FMath::Exp(-Dt * 9.f)); if (FMath::Abs(A1 - Arm) > 1e-4f) { Arm = A1; ArmC->SetWorldRotation(FQuat(FVector::XAxisVector, PI * .86 * Arm) * ArmQ); } if (FMath::Abs(C1 - Cage) > 1e-4f) { Cage = C1; CageC->SetWorldRotation(FQuat(FVector::XAxisVector, -2. * Cage) * CageQ); } }
	// small green ones over the ways out burn when nothing else does
	if (bDark && !Exits.Num()) for (const FVector& P : { FVector(2515., -360., 235.), FVector(1700., -355., 680.), FVector(140., 1400., 680.), FVector(1560., 1540., 675.) }) { UPointLightComponent* L = NewObject<UPointLightComponent>(K); L->SetMobility(EComponentMobility::Movable); L->SetIntensityUnits(ELightUnits::Candelas); L->SetLightColor(FLinearColor(.10f, 1.f, .27f)); L->SetAttenuationRadius(750.f); L->SetCastShadows(false); L->SetIntensity(0.f); L->RegisterComponent(); L->SetWorldLocation(P); Exits.Add(L); }
	for (UPointLightComponent* L : Exits) if (IsValid(L)) { const float G = FMath::FInterpConstantTo(L->Intensity, bDark && DarkT > 1.5f ? 3.f : 0.f, Dt, 2.5f); if (G != L->Intensity) L->SetIntensity(G); }
	if (Shelf > 0.f) { Shelf -= Dt; if (S->Level(TEXT("tunnel")) && DarkT > 1.f) for (ADHDoor* D : ADHTown::Get(this)->Doors) if (IsValid(D) && D->Kind == TEXT("shelf")) { bool bSees = false; for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) bSees |= It->bCop && It->Mood != ADHPerson::Down && ADHKeep::InHouse(It->GetActorLocation()); if (bSees) Shelf = 0.f; else if (D->Want < 1.f) D->Push(D->GetActorLocation(), .7f); else D->Hold = FMath::Max(D->Hold, .6f); } }
	// officers find their way with a flashlight
	for (auto It = Torches.CreateIterator(); It; ++It) { ADHPerson* P = It.Key().Get(); if (!P || !Dark() || P->Mood == ADHPerson::Down || !ADHKeep::InHouse(P->GetActorLocation())) { if (It.Value().IsValid()) It.Value()->DestroyComponent(); It.RemoveCurrent(); } } if (!Dark()) return;
	for (TActorIterator<ADHPerson> It(GetWorld()); It; ++It) { ADHPerson* P = *It; if (!P->bCop || P->bTied || P->bHis || P->Mood == ADHPerson::Down || P->Mood == ADHPerson::Held || P->Mood == ADHPerson::Stowed || !ADHKeep::InHouse(P->GetActorLocation())) continue; TWeakObjectPtr<USpotLightComponent>& Q = Torches.FindOrAdd(P); if (!Q.IsValid()) { USpotLightComponent* L = NewObject<USpotLightComponent>(P); L->SetupAttachment(P->GetRootComponent()); L->SetIntensityUnits(ELightUnits::Candelas); L->SetLightColor(FLinearColor(1.f, .9f, .7f)); L->SetIntensity(90.f); L->SetAttenuationRadius(1500.f); L->SetOuterConeAngle(22.f); L->SetInnerConeAngle(6.f); L->SetCastShadows(false); L->SetVolumetricScatteringIntensity(.6f); L->RegisterComponent(); L->SetRelativeLocation(FVector(42., -18., 50.)); Q = L; } const float T = GetWorld()->GetTimeSeconds() + P->GetUniqueID() % 7; Q->SetRelativeRotation(FRotator(-9.f + 6.f * FMath::Sin(T * 1.1f), 31.f * FMath::Sin(T * .9f), 0.f)); }
}
void UDHPaper::Tick(float Dt)
{
	ADHCity* C = ADHCity::Get(this); ADHStory* Y = ADHStory::Get(this); UDHState* S = UDHState::Get(this); ADHTown* T = ADHTown::Get(this); if (!C || !C->Nick() || !Y || !S || !T || !T->Ready() || Y->Phase == ADHStory::Off || Dt <= 0.f) return; if (Taking.IsValid() && !bSnapping) { UGameViewportClient::OnScreenshotCaptured().Remove(Taking); Taking.Reset(); } Cool = FMath::Max(0.f, Cool - Dt); Alive += Dt; if (Y->Phase == ADHStory::Play && C->Fade <= 0.f) { if (!bFirst && Alive > 9.f) { bFirst = true; Snap(TEXT("start")); } if (C->Wanted > PeakWas) { PeakWas = C->Wanted; Snap(FString::Printf(TEXT("wanted%d"), PeakWas)); } }
	Gap = FMath::Max(0.f, Gap - Dt); if (!Tip.IsEmpty()) { TipFor -= Dt; if (TipFor <= 0.f) Tip.Reset(); } Beat -= Dt; if (Beat <= 0.f) { Beat = .4f; if (Y->Phase == ADHStory::Play && C->Fade <= 0.f) Watch(); } Night(Dt);
}
