#include "DHBend.h"
#include "DHDeep.h"
#include "DHTown.h"
#include "DHUnder.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

UDHBend* UDHBend::Get(const UObject* O) { const UWorld* W = O ? O->GetWorld() : nullptr; return W ? W->GetSubsystem<UDHBend>() : nullptr; }
void UDHBend::Build()
{
	Body = GetWorld()->SpawnActor<AActor>(); USceneComponent* R0 = NewObject<USceneComponent>(Body); Body->SetRootComponent(R0); R0->RegisterComponent(); ADHDeep* Dp = ADHDeep::Get(this);
	auto Ease = [](double X) { return float(FMath::SmoothStep(0., 1., X)); };
	// the loop: its four corners, and twenty meters before and after each, in which the bank grows out of the wall. At the first the old express line goes straight on: there it begins behind the opening
	static const double C0[] = { 316., 778.832, 1157.664, 1620.496 }, Long = 62.832;
	for (int32 I = 0; I < 4; I++) { FRun& R = Runs.AddDefaulted_GetRef(); static const double Bf[] = { 0., 22., 36., 31. }, Af[] = { 36., 26., 36., 36. }; /* as much room as there is before the next station or door */ const double A = I ? C0[I] - Bf[I] : 342.5, A1 = I ? C0[I] - 1. : 354., B = C0[I] + Long - 2., En = C0[I] + Long + Af[I]; for (double S = A; S <= En; S += 1.) { FVector P, D; UDHUnder::Track(S, P, D); FAt& Q = R.L.AddDefaulted_GetRef(); Q.P = FVector(P.X, P.Y, UDHUnder::Bed) * 100.; Q.T = D; Q.Out = FVector(D.Y, -D.X, 0.); Q.G = Ease((S - A) / (A1 - A)) * Ease((En - S) / (En - B)); } }
	if (Dp) for (const FIntVector4& W : { FIntVector4(1, 28, 80, 45), FIntVector4(1, 117, 149, 50), FIntVector4(1, 181, 225, 60) }) // the river branch
	{
		const auto& L = Dp->Lines[W.X]; if (L.At.Num() <= W.Z) continue; FRun& R = Runs.AddDefaulted_GetRef(); R.Round = W.W; const FVector Wa = L.Way[W.Y].GetSafeNormal2D(), Wb = L.Way[W.Y + 20].GetSafeNormal2D(); const double Sg = Wa.X * Wb.Y - Wa.Y * Wb.X > 0. ? 1. : -1.; R.Wall = Sg > 0. ? 2.3f : 2.6f;
		for (int32 U = W.Y; U <= W.Z; U++) { const FVector D = L.Way[U].GetSafeNormal2D(); FAt& Q = R.L.AddDefaulted_GetRef(); Q.P = L.At[U]; Q.T = (L.At[FMath::Min(U + 1, L.At.Num() - 1)] - L.At[FMath::Max(U - 1, 0)]).GetSafeNormal(); Q.Out = FVector(D.Y, -D.X, 0.) * Sg; Q.G = Ease((U - W.Y) / 11.) * Ease((W.Z - U) / 11.); }
	}
	UMaterialInterface* Mt = nullptr; if (const UStaticMesh* Ms = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/City/C_D0343.C_D0343"))) Mt = Ms->GetMaterial(1);
	for (FRun& R : Runs)
	{
		constexpr int32 K = 14; TArray<FVector> V, N; TArray<FVector2D> Uv; TArray<int32> Ix; TArray<FLinearColor> Co; TArray<FProcMeshTangent> Tg; const int32 W = K + 2; // the last row goes back into the wall
		for (int32 I = 0; I < R.L.Num(); I++)
		{
			const FAt& Q = R.L[I]; R.Box += Q.P; const float S0 = From(R, Q.G), Mx = FMath::Asin(FMath::Clamp((R.Wall - .03f - S0) / Rad, 0.f, .9848f));
			for (int32 J = 0; J < W; J++) { const float A = Mx * FMath::Min(J, K) / K, O = J > K ? R.Wall + .06f : S0 + Rad * FMath::Sin(A), H = Rad * (1.f - FMath::Cos(A)) - .012f * (1.f - Q.G); V.Add(Q.P + Q.Out * O * 100. + FVector(0, 0, H * 100.)); N.Add(J > K ? FVector(0, 0, 1) : FVector(0, 0, FMath::Cos(A)) - Q.Out * FMath::Sin(A)); Uv.Add(FVector2D(I / 2.4, (A * Rad + (J > K ? .1f : 0.f)) / 2.4f)); Co.Add(FLinearColor::White); Tg.Add(FProcMeshTangent(Q.T, false)); }
			if (I) for (int32 J = 0; J + 1 < W; J++) { const int32 A = (I - 1) * W + J, B = A + 1, C = A + W, D = C + 1; const bool bFlip = ((V[C] - V[A]) ^ (V[D] - V[A])).Dot(N[A]) > 0.; /* the side one sees has its points the other way round in Unreal */ if (bFlip) Ix.Append({ A, D, C, A, B, D }); else Ix.Append({ A, C, D, A, D, B }); }
		}
		R.Box = R.Box.ExpandBy(FVector(320., 320., 300.)); UProceduralMeshComponent* M = NewObject<UProceduralMeshComponent>(Body); M->SetupAttachment(R0); M->bUseAsyncCooking = true; M->SetMobility(EComponentMobility::Static);
		// one can walk on it; a motorcycle feels it by Under()
		M->SetCollisionObjectType(ECC_WorldDynamic); M->SetCollisionEnabled(ECollisionEnabled::QueryOnly); M->SetCollisionResponseToAllChannels(ECR_Ignore); M->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block); M->SetCollisionResponseToChannel(ECC_Camera, ECR_Block); M->RegisterComponent(); M->CreateMeshSection_LinearColor(0, V, Ix, N, Uv, Co, Tg, true); if (Mt) M->SetMaterial(0, Mt); M->SetCullDistance(14000.f); M->SetCastShadow(false);
	}
	UE_LOG(LogTemp, Display, TEXT("BANK %d bends"), Runs.Num());
}
void UDHBend::Tick(float Dt) { Super::Tick(Dt); if (Body) return; const ADHTown* T = ADHTown::Get(this); const ADHDeep* D = ADHDeep::Get(this); if (T && T->Ready() && D && D->Lines[1].At.Num()) Build(); }
bool UDHBend::Under(const FVector& P, FHit& H)
{
	if (P.Z > -600.) return false;
	for (const FRun& R : Runs)
	{
		if (!R.Box.IsInside(P)) continue; int32 B = 0; double Bd = 1e18; for (int32 I = 0; I < R.L.Num(); I++) { const double D = FVector::DistSquared2D(R.L[I].P, P); if (D < Bd) { Bd = D; B = I; } } if (Bd > 400. * 400.) continue;
		const FAt& Q = R.L[B]; const double Al = (P - Q.P) | Q.T; const int32 B2 = FMath::Clamp(B + (Al > 0. ? 1 : -1), 0, R.L.Num() - 1); const FAt& Q2 = R.L[B2]; const double F = FMath::Clamp(FMath::Abs(Al) / 100., 0., 1.); if (B2 == B && FMath::Abs(Al) > 60.) continue;
		const FVector M = FMath::Lerp(Q.P, Q2.P, F); H.Out = FMath::Lerp(Q.Out, Q2.Out, F).GetSafeNormal(); H.T = FMath::Lerp(Q.T, Q2.T, F).GetSafeNormal(); H.Round = R.Round; const float G = FMath::Lerp(Q.G, Q2.G, float(F)); if (G < .02f) continue;
		const float S0 = From(R, G), O = float((P - M) | H.Out) * .01f, Hi = float(P.Z - M.Z) * .01f; if (Hi < -.3f || Hi > 2.6f || O <= S0) continue; H.Most = FMath::Asin(FMath::Clamp((R.Wall - .03f - S0) / Rad, 0.f, .9848f)); const float A = FMath::Atan2(O - S0, FMath::Max(Rad - Hi, .05f)); H.Most = FMath::Min(H.Most, FMath::Asin(FMath::Clamp((R.Wall - .45f - S0) / (Rad - .75f), 0.f, .9848f))); /* so that nothing of it is in the wall where the bank goes down again */ H.Past = A - H.Most; H.Steep = FMath::Min(A, H.Most);
		H.N = FVector(0, 0, FMath::Cos(H.Steep)) - H.Out * FMath::Sin(H.Steep); const FVector S = M + H.Out * (S0 + Rad * FMath::Sin(H.Steep)) * 100. + FVector(0, 0, Rad * (1.f - FMath::Cos(H.Steep)) * 100.); H.Gap = float((P - S) | H.N) * .01f; return true;
	}
	return false;
}
float UDHBend::Open(const FVector& P) { if (P.Z > -600.) return 0.f; const FVector2D Q = UDHUnder::Find(P); return Q.X > 298. && Q.X < 360. && FMath::Abs(Q.Y) < 3.4 ? 40.f : 0.f; }
