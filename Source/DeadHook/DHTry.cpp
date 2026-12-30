#include "DHNick.h"
#include "Camera/CameraActor.h"
#include "DHGoods.h"
#include "DHFolk.h"
#include "DHSport.h"
#include "DHPaper.h"
#include "DHGrab.h"
#include "DHArms.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "DHBus.h"
#include "DHDanny.h"
#include "DHBike.h"
#include "DHCity.h"
#include "DHDeep.h"
#include "DHDocks.h"
#include "Components/PointLightComponent.h"
#include "UObject/UObjectIterator.h"
#include "Kismet/GameplayStatics.h"
#include "DHBadge.h"
#include "DHDog.h"
#include "DHKeep.h"
#include "DHRoofs.h"
#include "DHPerson.h"
#include "DHState.h"
#include "DHStory.h"
#include "DHThing.h"
#include "DHTow.h"
#include "DHTown.h"
#include "DHGarage.h"
#include "DHHud.h"
#include "DHNet.h"
#include "DHUnder.h"
#include "Dom/JsonObject.h"
#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EngineUtils.h"
#include "Engine/OverlapResult.h"
#include "DHWalk.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Sound/SoundWave.h"
#include "AudioMixerDevice.h"
#include "AudioDevice.h"
#include "Components/AudioComponent.h"

/** Tests only: -Act=camp -Part=1..5. What he brought stays with the bus; out of a moving car; how people sit; pockets; the yards. */
double ADHNick::ActCamp(ADHCity* City, ADHCar* Truck)
{
		double Long = 90.; const double T = Clock, In = T - StageAt; auto Next = [&](const TCHAR* Say) { UE_LOG(LogTemp, Display, TEXT("ACT %s stage %d done at %.1f: %s"), *Script, Stage, T, Say); Stage++; StageAt = T; }; int32 Pt = 1; FParse::Value(FCommandLine::Get(), TEXT("Part="), Pt); ADHBus* B = ADHBus::Get(this); UDHState* St = UDHState::Get(this); ADHStory* Y = ADHStory::Get(this); ADHTown* Tn = ADHTown::Get(this); UDHGarage* Gr = UDHGarage::Get(this); if (!B || !St || !Y || !Gr || !Tn->Settled()) return Long; City->Heat = 0.f; City->Wanted = 0; static TArray<TPair<FString, FVector>> Was; static TArray<TWeakObjectPtr<ADHCar>> Vs; static int32 Sub = 0; static double At0 = 0.;
		auto Lst = [&] { FString O; for (const auto& M : B->Mates) if (M.Car.IsValid()) O += FString::Printf(TEXT("%s how %d host %d own %d hitched %d adrift %d | "), *M.Is.Kind, M.Is.How, M.Is.Host, M.Is.Own, M.Car->bHitched, M.Car->bAdrift); return O; }; auto Rows = [&] { FString O = Y->Sheet.Title + TEXT(": "); for (const auto& X : Y->Sheet.Rows) O += X.Left + TEXT(" ") + X.Right + (X.bOn ? TEXT(", ") : TEXT(" (no), ")); return O + Y->Sheet.Foot; }; auto Row = [&](const TCHAR* W) { for (const auto& X : Y->Sheet.Rows) if (X.Left.StartsWith(W) && X.bOn) { const auto Go = X.Do; Y->Sheet = FDHSheet(); Go(); return true; } return false; };
		if (Pt == 1)
		{
			const FVector S0(-4000., -3830., 5.); if (Stage == 0 && T > 2.) { St->bOwn = true; St->Prep.Add(TEXT("bus_own"), 1); St->Prep.Add(TEXT("bus_rack"), 1); St->Prep.Add(TEXT("bus_hitch"), 1); St->Times.Add(TEXT("bus_x"), S0.X); St->Times.Add(TEXT("bus_y"), S0.Y); St->Times.Add(TEXT("bus_z"), S0.Z); St->Times.Add(TEXT("bus_hp"), 90.f); Put(FVector(-4000., -3000., 100.), 0.f); Next(TEXT("a bus in the street")); }
			else if (Stage == 1 && In > 6.) { auto Mk = [&](const TCHAR* K, double X, double Yy) { ADHCar* V = City->Spawn(K, FVector2D(X, Yy), FVector2D(1, 0), false, FLinearColor(.2f, .02f, .05f)); V->bStolen = true; V->bLocked = false; Vs.Add(V); return V; }; Mk(TEXT("sedan"), -25., -36.); ADHCar* O = Mk(TEXT("coupe"), -18., -36.); Gr->KeepCar(O); Mk(TEXT("sport"), -30., -42.5); ADHCar* R1 = Mk(TEXT("cruiser"), -52., -36.); B->Load(R1); ADHCar* H = Mk(TEXT("compact"), -60., -38.); if (B->Car->Gear) B->Car->Gear->Hang(H, -1.f); ADHCar* Pk = Mk(TEXT("van"), -12., -42.); Cast<ADHBike>(Mk(TEXT("courier"), -12., -45.))->RollIn(Pk); Truck->SetGround(FVector(-6000., -4250., 5.), FQuat::Identity); City->Spawn(TEXT("wagon"), FVector2D(-24., -42.5), FVector2D(1, 0), false, FLinearColor(.1f, .1f, .1f)); Next(*FString::Printf(TEXT("all there, gear %d"), B->Car->Gear != nullptr)); }
			else if (Stage == 2 && In > 9.) { for (const auto& M : B->Mates) Was.Emplace(M.Is.Kind, M.Car->GetActorLocation()); Next(*FString::Printf(TEXT("%d with the bus, saved %d: %s"), B->Mates.Num(), St->Camp.Num(), *Lst())); const TArray<FDHCamp> Cp = St->Camp; for (const auto& M : B->Mates) if (M.Car.IsValid() && M.Car != Truck) M.Car->Destroy(); B->Car->Destroy(); B->Bike = nullptr; B->Mates.Reset(); St->Camp = Cp; Truck->SetGround(FVector(1800., -1700., 5.), FQuat::Identity); for (int32 I = 0; I < St->Garage.Num(); I++) Gr->CallCar(I); B->bRecalled = false; }
			else if (Stage == 3 && In > 8.) { FString O; for (int32 I = 0; I < Was.Num() && I < B->Mates.Num(); I++) for (const auto& M : B->Mates) if (M.Is.Kind == Was[I].Key && M.Car.IsValid()) O += FString::Printf(TEXT("%s %.1f cm, "), *M.Is.Kind, FVector::Dist(M.Car->GetActorLocation(), Was[I].Value)); Next(*FString::Printf(TEXT("as if started again, %d of %d: %s; off by %s"), B->Mates.Num(), Was.Num(), *Lst(), *O)); Put(FVector(1300., -1700., 100.), 0.f); }
			else if (Stage == 4 && In > 12.) { Next(*FString::Printf(TEXT("he went home: %d, %s"), B->Mates.Num(), *Lst())); Put(FVector(-4000., -3000., 100.), 0.f); }
			else if (Stage == 5 && In > 9.) { FString O; for (const auto& W : Was) for (const auto& M : B->Mates) if (M.Is.Kind == W.Key && M.Car.IsValid()) O += FString::Printf(TEXT("%s %.1f cm, "), *M.Is.Kind, FVector::Dist(M.Car->GetActorLocation(), W.Value)); Next(*FString::Printf(TEXT("back with them: %s"), *O)); for (const auto& M : B->Mates) if (M.Is.Kind == TEXT("sedan")) { M.Car->SetGround(FVector(13000., -3830., 5.), FQuat::Identity); break; } }
			else if (Stage == 6 && In > 4.) { Next(*FString::Printf(TEXT("the sedan is far off now: %d, %s"), B->Mates.Num(), *Lst())); Long = T; }
		}
		else if (Pt == 2)
		{
			static const TCHAR* Kd[] = { TEXT("sedan"), TEXT("sedan"), TEXT("sedan"), TEXT("van"), TEXT("sport"), TEXT("basebus") }; static const float Sp[] = { 5.f, 12.f, 20.f, 9.f, 12.f, 8.f }; static ADHCar* V = nullptr; Long = 120.; if (Stage >= 6) { return T - 1.; }
			if (Sub == 0 && T > 2.) { Hp = 100.f; Put(FVector(-9000., -3300., 100.), 0.f); V = City->Spawn(Kd[Stage], FVector2D(-90., -38.3), FVector2D(1, 0), false, FLinearColor(.1f, .1f, .1f)); V->bStolen = V->bKeep = true; V->bLocked = false; GetIn(V); At0 = T; Sub = 1; } else if (Sub == 1 && T - At0 > 1.5) { V->Hull->SetPhysicsLinearVelocity(V->GetActorForwardVector() * Sp[Stage] * 100.); Sub = 2; At0 = T; } else if (Sub == 2 && T - At0 > .3) { const float Vn = V->Speed; GetOut(false); UE_LOG(LogTemp, Display, TEXT("ACT camp out of %s at %.1f: in %d lies %.1f, his speed %.1f, from the car %.1f m"), Kd[Stage], Vn, Car != nullptr, Lies, GetVelocity().Size() * .01, FVector::Dist2D(GetActorLocation(), V->GetActorLocation()) * .01); Sub = 3; At0 = T; }
			else if (Sub == 3 && T - At0 > 5.) { FHitResult Ht; const bool bFl = GetWorld()->LineTraceSingleByObjectType(Ht, GetActorLocation(), GetActorLocation() - FVector(0, 0, 300.), FCollisionObjectQueryParams(ECC_WorldStatic)); const float V1 = V->Speed, Gp = float(FVector::Dist2D(GetActorLocation(), V->GetActorLocation())) * .01f; V->Destroy(); Sub = 0; Next(*FString::Printf(TEXT("%s: health %.0f, %.1f m from the car that does %.1f, floor %d at %.2f"), Kd[Stage], Hp, Gp, V1, bFl, Ht.Distance * .01)); }
		}
		else if (Pt == 3)
		{
			static TArray<FString> Kd; static ADHCar* V = nullptr; static TArray<ADHPerson*> Ps; static int32 I = -1, Bad = 0; if (I < 0) { I = 0; FParse::Value(FCommandLine::Get(), TEXT("From="), I); } Long = 400.; if (!Kd.Num()) for (const TCHAR* K : { TEXT("sedan"), TEXT("yacht"), TEXT("luxury"), TEXT("limo"), TEXT("hearse"), TEXT("interceptor"), TEXT("midsize"), TEXT("compact"), TEXT("econo"), TEXT("mini"), TEXT("hatch"), TEXT("hothatch"), TEXT("euro"), TEXT("exec"), TEXT("sportsedan"), TEXT("coupe"), TEXT("personal"), TEXT("pony"), TEXT("muscle"), TEXT("fastback"), TEXT("turbo"), TEXT("sports"), TEXT("gt"), TEXT("wedge"), TEXT("roadster"), TEXT("wagon"), TEXT("eurowagon"), TEXT("minivan"), TEXT("van"), TEXT("conversion"), TEXT("suv"), TEXT("bigsuv"), TEXT("boxer"), TEXT("minitruck"), TEXT("pickup"), TEXT("offroad"), TEXT("dually"), TEXT("crewcab"), TEXT("tow"), TEXT("boxtruck"), TEXT("freight"), TEXT("flatbed"), TEXT("ambulance"), TEXT("garbage"), TEXT("step"), TEXT("armored"), TEXT("citybus"), TEXT("bus"), TEXT("basebus") }) Kd.Add(K);
			if (I >= Kd.Num()) { Next(*FString::Printf(TEXT("%d cars, %d heads through the roof or the glass"), Kd.Num(), Bad)); return T - 1.; } if (Sub == 0 && T > 2.) { if (Car) GetOut(true); Put(FVector(-4000., -3300., 100.), 0.f); V = City->Spawn(Kd[I], FVector2D(-40., -38.3), FVector2D(1, 0), false, FLinearColor(.1f, .1f, .1f)); V->bStolen = V->bKeep = true; V->bLocked = false; GetIn(V); GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones; for (int32 S = 1; S < 4; S++) { if (S > 1 && V->HipsAt(S).Z > V->Size.X * .5 - .3) continue; ADHPerson* P = ADHPerson::Make(this, Where(), 0.f, I * 3 + S); P->bKeep = true; P->GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones; P->SitIn(V, S); Ps.Add(P); } Sub = 1; At0 = T; }
			else if (Sub == 1 && T - At0 > 1.6) { auto Hd = [&](USkeletalMeshComponent* M, const TCHAR* Bn) { const FVector L = V->GetActorTransform().InverseTransformPositionNoScale(M->GetBoneLocation(Bn)); return FVector(L.Y, L.Z + V->HullZ(), -L.X) * .01; }; FString O; auto One = [&](USkeletalMeshComponent* M) { const FVector H = Hd(M, TEXT("Bip01-Head")), P = Hd(M, TEXT("Bip01-Pelvis")); const bool b = H.Y + .18 > V->Size.Z || FMath::Abs(H.X) + .1 > V->Size.Y; Bad += b; O += FString::Printf(TEXT("%s head %.2f %.2f %.2f hips %.2f %.2f; "), b ? TEXT("OUT") : TEXT(""), H.X, H.Y, H.Z, P.Y, P.Z); }; One(GetMesh()); for (ADHPerson* P : Ps) One(P->GetMesh()); UE_LOG(LogTemp, Display, TEXT("ACT camp seats %s high %.2f half %.2f roof %.2f..%.2f: %s"), *Kd[I], V->Size.Z, V->Size.Y, V->Roof.X, V->Roof.Y, *O); GetOut(true); for (ADHPerson* P : Ps) P->Destroy(); Ps.Reset(); V->Destroy(); I++; Sub = 0; }
		}
		else if (Pt == 4)
		{
			if (Stage == 0 && T > 2.) { St->Cash = 400; Hp = 40.f; FDHGoods::Pockets(this); Next(*Rows()); } else if (Stage == 1 && In > 1.) { FDHGoods::Counter(this, TEXT("machine")); FString O = Rows(); const bool b1 = Row(TEXT("Bandages")), b2 = Row(TEXT("Aspirin")); Next(*FString::Printf(TEXT("%s -> %d %d, cash %d"), *O, b1, b2, St->Cash)); } else if (Stage == 2 && In > 1.) { FDHGoods::Pockets(this); FString O = Rows(); const bool b = Row(TEXT("Bandages")); Next(*FString::Printf(TEXT("%s -> %d, health %.0f"), *O, b, Hp)); } else if (Stage == 3 && In > 1.) { for (const TCHAR* W : { TEXT("diner"), TEXT("road"), TEXT("bar"), TEXT("pawn"), TEXT("clothes") }) { FDHGoods::Counter(this, W); UE_LOG(LogTemp, Display, TEXT("ACT camp %s"), *Rows()); } const bool b = Row(TEXT("Belt pouch")); Next(*FString::Printf(TEXT("pouch %d, room %d"), b, FDHGoods::Room(this))); }
			else if (Stage == 4 && In > 1.) { FDHGoods::Counter(this, TEXT("road")); for (int32 I = 0; I < 14; I++) Row(TEXT("Chewing gum")); Next(*FString::Printf(TEXT("carries %d of %d, %s"), FDHGoods::Count(this), FDHGoods::Room(this), *Rows())); Y->Sheet = FDHSheet(); Long = T; }
		}
		else if (Pt == 5)
		{
			static const FIntPoint Cs[] = { { 1, 0 }, { 0, 1 }, { 2, 1 }, { -1, 1 }, { 1, -2 }, { -2, 2 } }; Long = 120.; if (Stage >= 6) { return T - 1.; } const FVector P = Tn->Frame(Cs[Stage]).TransformPosition(FVector(1500., -3830., 0.)); if (Sub == 0 && T > 2.) { Put(P + FVector(0, 0, 100.), 0.f); Sub = 1; At0 = T; } else if (Sub == 1 && T - At0 > 9.) { FString O; int32 N0 = 0; for (const auto& K : City->Posts) if (ADHPerson* Q = K.Value.Key.Get()) { N0++; FHitResult Ht; const FVector A = Q->GetActorLocation(); const bool bRoof = GetWorld()->LineTraceSingleByObjectType(Ht, A + FVector(0, 0, 100.), A + FVector(0, 0, 6000.), FCollisionObjectQueryParams(ECC_WorldStatic)); O += FString::Printf(TEXT("%d.%d #%d z %.2f gone %.1f %s mood %d; "), K.Key.X, K.Key.Y, K.Key.Z, (A.Z - 91.) * .01, FVector::Dist2D(A, K.Value.Value) * .01, bRoof ? TEXT("UNDER SOMETHING") : TEXT(""), int32(Q->Mood)); } Sub = 0; Next(*FString::Printf(TEXT("cell %d %d kind %d: %d in the yards of %d people: %s"), Cs[Stage].X, Cs[Stage].Y, ADHTown::KindAt(Cs[Stage]), N0, City->People.Num(), *O)); }
		}
			else if (Pt == 6) // pictures, by the clock: the bus dark, dim, lit; the truck; people in cars; a yard
		{
			Long = 52.; static ACameraActor* Cam = nullptr; APlayerController* PC = Cast<APlayerController>(GetController()); static TArray<TWeakObjectPtr<ADHCar>> Cs; if (Stage == 0 && T > 1.) { St->bOwn = true; St->Prep.Add(TEXT("bus_own"), 1); St->Prep.Add(TEXT("bus_rack"), 1); St->Times.Add(TEXT("bus_x"), -4000.); St->Times.Add(TEXT("bus_y"), -3830.); St->Times.Add(TEXT("bus_z"), 5.); St->Times.Add(TEXT("bus_hp"), 90.f); Put(FVector(-4000., -2900., 100.), 0.f); Next(TEXT("bus")); return Long; }
			if (Stage == 1 && T > 5.) { Truck->SetGround(FVector(-5400., -3830., 5.), FQuat::Identity); int32 I = 0; for (const TCHAR* K : { TEXT("sedan"), TEXT("coupe"), TEXT("wedge") }) { ADHCar* V = City->Spawn(K, FVector2D(-20. + I * 8., -38.3), FVector2D(1, 0), false, FLinearColor(.25f, .25f, .22f)); V->bStolen = V->bKeep = true; for (int32 S0 = 0; S0 < (I == 2 ? 2 : 4); S0++) { ADHPerson* P = ADHPerson::Make(this, Where(), 0.f, I * 4 + S0); P->SitIn(V, S0); } V->bDriven = false; V->bLightsOn = false; Cs.Add(V); I++; } Cam = GetWorld()->SpawnActor<ACameraActor>(FVector(0.), FRotator(0.)); Cam->GetCameraComponent()->SetConstraintAspectRatio(false); Cam->GetCameraComponent()->SetFieldOfView(65.f); Next(TEXT("cars")); }
			if (!Cam) return Long; PC->SetViewTarget(Cam); St->Prep.Add(TEXT("bus_lamp"), T < 13. ? 0 : T < 17. ? 1 : 2); auto Look = [&](const FVector& E, const FVector& At) { Cam->SetActorLocationAndRotation(E, (At - E).Rotation()); }; auto Of = [&](int32 I, double Bk, double Sd, double Up) { const FVector C = Cs[I]->GetActorLocation(); Look(C + FVector(Bk, Sd, Up), C + FVector(0., 0., 40.)); };
			if (T < 21.) Look(FVector(-2650., -4220., 260.), FVector(-3900., -3830., 130.)); else if (T < 25.) Look(Truck->GetActorLocation() + FVector(500., 520., 90.), Truck->GetActorLocation() + FVector(0, 0, 60.)); else if (T < 37.) { const int32 I = int32((T - 25.) / 4.); Of(I, -260., 330., 130.); } else { const FVector Yd = Tn->Frame(FIntPoint(1, -2)).TransformPosition(FVector(0., 0., 0.)); if (Stage == 2) { Put(Yd + FVector(3600., -3830., 100.), 0.f); Next(TEXT("yard")); } for (const auto& K : City->Posts) if (K.Key.X == 1 && K.Key.Y == -2) if (ADHPerson* Q = K.Value.Key.Get()) { Look(Q->GetActorLocation() + FVector(420., 150., 90.), Q->GetActorLocation() + FVector(0, 0, 30.)); break; } }
		}
	return Long;
}
