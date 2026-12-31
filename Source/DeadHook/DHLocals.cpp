#include "DHLocals.h"
#include "DHBin.h"
#include "DHCar.h"
#include "DHCity.h"
#include "DHDeep.h"
#include "DHHaul.h"
#include "DHNick.h"
#include "DHPerson.h"
#include "DHSport.h"
#include "DHState.h"
#include "DHStory.h"
#include "DHTown.h"
#include "DHUnder.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
	struct FWho { const TCHAR* Name; const TCHAR* Short; int32 Look; /** Not welcome, stranger, familiar face, regular, trusted, one of them; after a job that went well, and one that did not. */ const TCHAR* L[8]; };
	const FWho Folk[6] = {
		{ TEXT("Odell Grady"), TEXT("ODELL"), 4, { TEXT("Not you. Find another platform."), TEXT("I drove this line for thirty-one years. You're standing on my good side."), TEXT("You again. You walk like somebody who parks illegally."), TEXT("Nick. Sit. The eleven-ten is late, and so am I."), TEXT("There he is. I told them you'd be down tonight."), TEXT("Nick, my boy. Half this bench is yours, I had it put in writing."), TEXT("They called. Everything got there. I knew it would."), TEXT("It didn't get there. I'm not angry. I'm old, it looks the same.") } },
		{ TEXT("Pearl Whitcomb"), TEXT("PEARL"), 3, { TEXT("I heard what you did down here. Keep walking."), TEXT("This seat is taken. So is that one."), TEXT("I know that jacket. You were here before."), TEXT("Nick, isn't it? You look tired. Everybody nice does."), TEXT("Nick! Sit down before somebody else does."), TEXT("Sweetheart. If anybody asks, you were here all night with me."), TEXT("You did right by me. I don't forget that, I write it down."), TEXT("It went wrong, I heard. We don't have to talk about it. I will, though.") } },
		{ TEXT("Sully Brandt"), TEXT("SULLY"), 5, { TEXT("Turn around. Stairs are where you left them."), TEXT("You lost? Everybody's lost. I'm just sitting."), TEXT("Tow truck, right? You took my cousin's car. He had it coming."), TEXT("Nick. How's the truck? Still pulling to the left?"), TEXT("Good, it's you. I only talk to about four people."), TEXT("Nick. Anybody bothers you down here, you say my name. Then you say yours."), TEXT("Clean work. My cousin says hello. He never says hello."), TEXT("So that didn't happen. Fine. Next time make it happen.") } },
		{ TEXT("Ines Calder"), TEXT("INES"), 6, { TEXT("No. Whatever it is, no."), TEXT("Don't sit so close. The whole bench is free."), TEXT("You come through here a lot for a man with a truck."), TEXT("Hello, Nick. The rats missed you. I counted them."), TEXT("Nick, good. I saved you the dry end."), TEXT("I tell people you're family. Nobody has checked."), TEXT("They got it. They cried a little. It's a good sign, in that house."), TEXT("They're still waiting, you know. By the door.") } },
		{ TEXT("Bernard Low"), TEXT("BERNARD"), 1, { TEXT("I don't know you. I'd like to keep it that way."), TEXT("Good evening. That was the whole conversation."), TEXT("Ah. The gentleman with the boots."), TEXT("Nicholas. I was about to say something clever. Sit, it'll come back."), TEXT("Nicholas! At last, somebody who listens or pretends to."), TEXT("My dear Nicholas. If I had a will, you'd be in it. There's an umbrella."), TEXT("Beautifully done. I told the pigeons all about it."), TEXT("A pity. I had already told everybody it went well.") } },
		{ TEXT("Wren Ackley"), TEXT("WREN"), 2, { TEXT("You're bad luck. This place has enough."), TEXT("No train stops here. If you want one, that's the wrong stairs."), TEXT("You found the way in twice. That's not an accident."), TEXT("Nick. Keep your light low and sit down."), TEXT("They asked who you were. I said you're all right."), TEXT("You live here as much as I do now. Wipe your feet."), TEXT("Word came back before you did. Good word."), TEXT("Somebody's out there in the rain because of that. Just so you know.") } } };
	struct FTint { const TCHAR* Name; FLinearColor C; }; const FTint Tints[] = { { TEXT("dark green"), FLinearColor(.012f, .05f, .022f) }, { TEXT("red"), FLinearColor(.22f, .012f, .01f) }, { TEXT("white"), FLinearColor(.55f, .55f, .52f) }, { TEXT("dark blue"), FLinearColor(.01f, .022f, .09f) }, { TEXT("brown"), FLinearColor(.07f, .032f, .012f) } }; const TCHAR* Makes[] = { TEXT("sedan"), TEXT("coupe"), TEXT("wagon"), TEXT("midsize"), TEXT("pony"), TEXT("compact") };
	FString Mins(float S) { return FString::Printf(TEXT("%d:%02d"), int32(S) / 60, int32(S) % 60); }
	FString Tag(int32 Seed) { const int32 A = Seed % 26; return FString::Printf(TEXT("%c%c%d %03d"), TCHAR('A' + A), TCHAR('A' + (Seed / 7) % 26), 1 + Seed % 9, (Seed * 37) % 1000); }
	constexpr double BenchX = 20.5;
}
UDHLocals* UDHLocals::Get(const UObject* On) { const UWorld* W = On ? On->GetWorld() : nullptr; return W ? W->GetSubsystem<UDHLocals>() : nullptr; }
int32 UDHLocals::LookOf(int32 I) { return Folk[I].Look; } const TCHAR* UDHLocals::Called(int32 I) { return Folk[FMath::Clamp(I, 0, 5)].Name; }
int32 UDHLocals::K(const TCHAR* W) const { return UDHState::Get(this)->Prep.FindRef(FString(TEXT("reg_")) + W); } void UDHLocals::Set(const TCHAR* W, int32 V) { UDHState* S = UDHState::Get(this); S->Prep.Add(FString(TEXT("reg_")) + W, V); S->Keep(); } float& UDHLocals::T(const TCHAR* W) const { return UDHState::Get(this)->Times.FindOrAdd(FString(TEXT("reg_")) + W); }
ADHPerson* UDHLocals::On(int32 I) const { const TWeakPtr<UDHBelow::FOne>* W = Sat.Find(I); const TSharedPtr<UDHBelow::FOne> E = W ? W->Pin() : nullptr; ADHPerson* P = E.IsValid() && E->Role == TEXT("regular") ? E->P.Get() : nullptr; return P && P->Mood == ADHPerson::Wait ? P : nullptr; }
void UDHLocals::Say(int32 I, const FString& L) { if (ADHStory* Y = ADHStory::Get(this)) if (!L.IsEmpty() && (!Y->Busy() || !Y->Lines.Num())) Y->Say(Folk[I].Short, L); }
/** What somebody says who sees him come: by how far he is trusted below, or about the last thing he did for them. */
FString UDHLocals::Greeting(int32 I) const { const ADHDeep* D = ADHDeep::Get(this); const int32 R = D ? D->Rank() : 0, Last = K(*FString::Printf(TEXT("last%d"), I)); return Folk[I].L[Last == 1 && R >= 0 ? 6 : Last == 2 && R >= 0 ? 7 : FMath::Clamp(R + 1, 0, 5)]; }

// ---- on the bench ---------------------------------------------------------------------------------------------------------
void UDHLocals::Company(float Dt)
{
	const ADHNick* N = ADHCity::Get(this)->Nick(); Talk -= Dt; const float Now = GetWorld()->GetTimeSeconds();
	for (int32 I = 0; I < 6; I++)
	{
		float& Rest = T(*FString::Printf(TEXT("rest%d"), I)); if (Rest > 0.f) Rest = FMath::Max(0.f, Rest - Dt); float& Sit = T(*FString::Printf(TEXT("sit%d"), I)); if (Sit > 0.f) Sit = FMath::Max(0.f, Sit - Dt); const ADHPerson* P = On(I); if (!P) continue; const double G = FVector::Dist(P->GetActorLocation(), N->Where());
		if (G < 480. && Talk <= 0.f && !Greeted.Contains(I)) { Greeted.Add(I); Talk = 9.f; Say(I, Greeting(I)); const FString L = FString::Printf(TEXT("last%d"), I); if (K(*L)) Set(*L, 0); }
	}
	for (auto& X : Sat) if (const TSharedPtr<UDHBelow::FOne> E = X.Value.Pin()) if (E->P.IsValid() && E->P->bHis && E->Mark != 99) { E->Mark = 99; if (ADHDeep* D = ADHDeep::Get(this)) D->Trust(-60); Set(*FString::Printf(TEXT("last%d"), X.Key), 2); }
}
void UDHLocals::Page(int32 I)
{
	ADHDeep* D = ADHDeep::Get(this); ADHStory* Y = ADHStory::Get(this); UDHState* S = UDHState::Get(this); if (!D || !Y) return; const int32 R = D->Rank(); FDHSheet Q; Q.Title = Called(I); Q.bTalk = true; Q.Cancel = [] {}; const float Rest = T(*FString::Printf(TEXT("rest%d"), I)), Sit = T(*FString::Printf(TEXT("sit%d"), I)); const EJob J = Job();
	Q.Foot = J != None ? FString::Printf(TEXT("You already have something to do for %s"), Called(K(TEXT("who")))) : R < 1 ? FString(TEXT("They don't know you well enough to ask you for anything")) : Rest > 0.f ? FString(TEXT("Nothing to do right now. Come back in a while")) : FString(TEXT("It pays, and people hear about it"));
	const bool bFree = J == None && Rest <= 0.f; auto Row = [&](const TCHAR* L, EJob W, int32 Need, int32 V) { Q.Rows.Add({ L, R >= Need ? UDHState::Money(V + V / 10 * FMath::Max(0, R - 1)) : FString(TEXT("not yet")), R >= Need ? FString() : FString(TEXT("They have to trust you more")), bFree && R >= Need, [this, I, W] { Start(I, W); } }); };
	Row(TEXT("Bring something to somebody up on the street"), Box, 1, 350); Row(TEXT("Get somebody off the street, down where nobody looks"), Hide, 2, 800); Row(TEXT("Find a car that was stolen, and bring it back"), Find, 2, 700);
	Q.Rows.Add({ TEXT("Sit with them for a minute"), TEXT(""), Sit > 0.f ? TEXT("You just did") : TEXT(""), Sit <= 0.f && R >= 0, [this, I, D, R] { T(*FString::Printf(TEXT("sit%d"), I)) = 600.f; ADHNick* N = ADHCity::Get(this)->Nick(); N->Breath = FMath::Max(N->Breath, 45.f); if (R >= 3) N->Hp = FMath::Min(100.f, N->Hp + 25.f); ADHCity::Get(this)->Tell(R >= 3 ? TEXT("There's coffee in the thermos, and most of it is yours") : TEXT("Nobody says much. It's all right")); D->Trust(8); } }); Y->Ask(Q);
}

// ---- what they want done --------------------------------------------------------------------------------------------------
UDHLocals::EJob UDHLocals::Job() const { return EJob(FMath::Clamp(K(TEXT("job")), 0, 3)); }
/** A place at the curb somewhere in the blocks around. */
bool UDHLocals::Curb(const FVector& Near, int32 From, int32 To, FTransform& Out) const
{
	const ADHTown* Tn = ADHTown::Get(this); const FIntPoint C = ADHTown::CellOf(Near); TArray<FTransform> L; for (int32 X = -To; X <= To; X++) for (int32 Y = -To; Y <= To; Y++) { if (FMath::Max(FMath::Abs(X), FMath::Abs(Y)) < From) continue; TArray<FTransform> A; Tn->Parks(C + FIntPoint(X, Y), A); for (const FTransform& P : A) if (FVector::Dist2D(P.GetLocation(), FVector(1700., -1900., 0.)) > 6000.) L.Add(P); } if (!L.Num()) return false; Out = L[FMath::RandRange(0, L.Num() - 1)]; return true;
}
FVector UDHLocals::Goal() const { return FVector(T(TEXT("x")), T(TEXT("y")), 15.); }
void UDHLocals::Start(int32 Who, EJob J)
{
	Clear(); const FVector Home = UDHBelow::Spot(Who, 0., 0., 4.); FTransform P; if (!Curb(Home, J == Box ? 1 : 1, J == Hide ? 2 : 3, P)) return; FVector At = P.GetLocation(); if (J != Find) { const FVector To = ADHTown::CellAt(ADHTown::CellOf(At)) - At, Ax = P.GetRotation().GetForwardVector(), Sd = (To - Ax * (To | Ax)) * FVector(1, 1, 0); At += Sd.GetSafeNormal() * 330.; }
	T(TEXT("x")) = At.X; T(TEXT("y")) = At.Y; T(TEXT("yaw")) = P.GetRotation().Rotator().Yaw; T(TEXT("left")) = J == Box ? 330.f : J == Hide ? 480.f : 600.f; Set(TEXT("who"), Who); Set(TEXT("seed"), FMath::RandRange(1, 9999)); Set(TEXT("step"), 0); Set(TEXT("job"), J); const int32 Sd = K(TEXT("seed")); bCome = false; Told = 0.f;
	const TCHAR* L = J == Box ? TEXT("It's a small box. They know you're coming. Don't shake it.") : J == Hide ? TEXT("There's somebody up there the police want to talk to. They don't want to talk. Bring them down to one of the lots below.") : TEXT("It's not a good car. It's the only one they have. Bring it to the top of the stairs."); Say(Who, L); ADHCity::Get(this)->Tell(J == Find ? FString::Printf(TEXT("A %s %s, plate %s. It was seen around there"), Tints[Sd % 5].Name, *ADHCar::NameOf(Makes[Sd % 6]), *Tag(Sd)) : FString(TEXT("The place is marked, on the street and on the map")), 7.f);
	UE_LOG(LogTemp, Display, TEXT("LOCALS %s: job %d at %s"), Called(Who), int32(J), *At.ToCompactString());
}
void UDHLocals::Clear()
{
	if (ADHPerson* P = Man.Get()) { P->bKeep = false; if (P->Mood == ADHPerson::Ride && P->Car) P->StepOut(1.); if (P->Mood == ADHPerson::Wait || P->Mood == ADHPerson::Go) { P->Mood = ADHPerson::Walk; ADHCity::Get(this)->Nearest(P); } } Man = nullptr; if (ADHCar* V = Auto.Get()) V->bKeep = false; Auto = nullptr; if (bMine) { bMine = false; if (ADHStory* Y = ADHStory::Get(this)) if (!Y->Busy()) Y->bMarker = false; }
}
void UDHLocals::End(bool bDone, const FString& What)
{
	const int32 Who = FMath::Clamp(K(TEXT("who")), 0, 5); const EJob J = Job(); ADHDeep* D = ADHDeep::Get(this); const int32 R = D ? FMath::Max(0, D->Rank() - 1) : 0, V0 = J == Box ? 350 : J == Hide ? 800 : 700, V = V0 + V0 / 10 * R; Set(TEXT("job"), 0); Set(*FString::Printf(TEXT("last%d"), Who), bDone ? 1 : 2); Greeted.Remove(Who); T(*FString::Printf(TEXT("rest%d"), Who)) = bDone ? 240.f : 420.f; ADHCity* C = ADHCity::Get(this);
	if (bDone) { UDHState::Get(this)->Earn(V); C->Sound(TEXT("under_chime"), C->Nick()->Where(), .6f); C->Tell(FString::Printf(TEXT("%s. %s"), *UDHState::Money(V), *What), 6.f); if (D) D->Trust(J == Box ? 40 : 65); } else { C->Tell(What, 6.f); if (D) D->Trust(-15); } UDHState::Get(this)->Keep(); UE_LOG(LogTemp, Display, TEXT("LOCALS job %d %s: %s"), int32(J), bDone ? TEXT("done") : TEXT("failed"), *What); Clear();
}
void UDHLocals::Work(float Dt)
{
	ADHCity* C = ADHCity::Get(this); ADHNick* N = C->Nick(); ADHTown* Tn = ADHTown::Get(this); ADHStory* Y = ADHStory::Get(this); const FVector Me = N->Where(); if (ADHCar* V = Done.Get()) if (N->Car != V && FVector::Dist(V->GetActorLocation(), Me) > 3500.) { V->Destroy(); Done = nullptr; } // its owner has come for it
	const EJob J = Job(); if (J == None) return; float& Left = T(TEXT("left")); Left -= Dt; const int32 Who = FMath::Clamp(K(TEXT("who")), 0, 5), Sd = K(TEXT("seed")); if (Left <= 0.f) { End(false, J == Box ? TEXT("They didn't wait any longer") : J == Hide ? TEXT("The police found them first") : TEXT("By now that car is in a hundred pieces")); return; }
	FVector G = Goal(); const double Far = FVector::Dist2D(G, Me); const bool bUp = Me.Z > -230. && Tn->Loaded(G);
	if (J != Find)
	{
		ADHPerson* P = Man.Get(); if (!P && Far < 9000. && bUp) { if (Man.IsStale()) { End(false, TEXT("Something happened to them")); return; } FHitResult H; FVector At = G; if (GetWorld()->LineTraceSingleByObjectType(H, G + FVector(0, 0, 250.), G - FVector(0, 0, 200.), FCollisionObjectQueryParams(ECC_WorldStatic))) At.Z = H.ImpactPoint.Z; P = ADHPerson::Make(this, At, T(TEXT("yaw")), J == Hide ? 2 : Sd % 7); P->bKeep = true; P->Mood = ADHPerson::Wait; P->Tags.Add(TEXT("job")); P->Body().Special = J == Hide ? TEXT("Crouch") : TEXT("Around"); Man = P; }
		if (P && (P->bDeadNow || P->Mood == ADHPerson::Down || P->Mood >= ADHPerson::Held)) { P->bKeep = false; Man = nullptr; End(false, J == Box ? TEXT("Not much of a delivery") : TEXT("That's not what they meant by out of sight")); return; } if (P && !bCome && P->Mood != ADHPerson::Wait) { P->Mood = ADHPerson::Wait; }
		if (P && bCome)
		{
			ADHCar* V = N->Car; const double Gap = P->Mood == ADHPerson::Ride ? 0. : FVector::Dist(P->GetActorLocation(), Me); if (P->Mood == ADHPerson::Ride) { if (P->Car != V) { P->StepOut(1.); P->Mood = ADHPerson::Wait; } }
			else if (V) { int32 St = -1; const int32 Most = V->IsBike() || V->Room() == 0 ? 1 : 3; for (int32 I = 1; I <= Most && St < 0; I++) { bool bFree = !(I == 1 && FDHHaul::In(V, TEXT("front")).Num()) && !(I > 1 && FDHHaul::In(V, TEXT("rear")).Num()) && !(V->IsBike() && V->Laden); for (const ADHPerson* R : V->Riders) if (IsValid(R) && R->Seat == I) bFree = false; if (bFree) St = I; } if (St < 0) { if (Told <= 0.f) { Told = 8.f; C->Tell(TEXT("There's no seat for them in that")); } } else { const FVector Q = V->OnGround(FVector(V->Size.Y + .5, 0., V->DriverAt.Z)); const double D = FVector::Dist2D(Q, P->GetActorLocation()); Chase += Dt; if (D < 130. || Chase > 4.f) { Chase = 0.f; P->Body().Special = TEXT(""); P->SitIn(V, St); C->Sound(TEXT("door_close"), V->GetActorLocation(), .7f); } else if (P->Mood != ADHPerson::Go || !P->Goal.Equals(FVector(Q.X, Q.Y, P->GetActorLocation().Z - 91.), 60.)) P->GoTo(FVector(Q.X, Q.Y, P->GetActorLocation().Z - 91.), 4.5f); } }
			else { Chase = 0.f; if (Gap > 5000.) { P->SetActorLocation(Me - N->GetActorForwardVector() * 250., false, nullptr, ETeleportType::TeleportPhysics); } else if (Gap > 300.) { const FVector To(Me.X, Me.Y, Me.Z - 93.); if (P->Mood != ADHPerson::Go || !P->Goal.Equals(To, 120.)) P->GoTo(To, Gap > 700. ? 4.8f : 2.2f); } else if (P->Mood == ADHPerson::Go) P->Mood = ADHPerson::Wait; }
			if (ADHDeep::Lot(Me) >= 0 && Gap < 1200. && (!V || FMath::Abs(V->Speed) < 1.5f)) { if (P->Mood == ADHPerson::Ride) P->StepOut(1.); Man = nullptr; P->bKeep = false; P->Mood = ADHPerson::Wait; P->GoTo(P->GetActorLocation() - FVector(0, 0, 91.) + P->GetActorForwardVector() * 500., 1.5f); End(true, TEXT("Down here nobody asks for a name")); return; }
			const FVector A = ADHDeep::Berth(0).GetLocation(), B = ADHDeep::Berth(1).GetLocation(); G = FVector::Dist2D(A, Me) < FVector::Dist2D(B, Me) ? FVector(39500., 9400., 0.) : FVector(-53000., 33200., 0.); if (Me.Z < -300.) G = FVector::Dist2D(A, Me) < FVector::Dist2D(B, Me) ? A : B;
		}
		else if (bCome) bCome = false;
	}
	else
	{
		ADHCar* V = Auto.Get(); if (!V && Auto.IsStale()) { End(false, TEXT("There isn't much left to bring back")); return; }
		if (!V && Far < 13000. && bUp) { const FRotator R(0., T(TEXT("yaw")), 0.); const FVector F = R.Vector(); V = C->Spawn(Makes[Sd % 6], FVector2D(G) * .01, FVector2D(F), false, Tints[Sd % 5].C); if (V) { V->bKeep = true; V->Plate = Tag(Sd); V->ParkedAt = V->GetActorLocation(); Auto = V; } }
		if (V && V->Hp <= 0.f) { V->bKeep = false; Auto = nullptr; End(false, TEXT("They wanted it back in one piece")); return; } const int32 St = FMath::Min(Who, 4); const FVector Drop = UDHBelow::Spot(St, -25., 0., 4.);
		if (V && N->Car == V) { if (!K(TEXT("step"))) { Set(TEXT("step"), 1); C->Tell(FString::Printf(TEXT("That's the one. Bring it to the stairs at %s"), UDHUnder::Names[St]), 6.f); } G = Drop; if (FVector::Dist2D(Drop, Me) < 1600. && FMath::Abs(V->Speed) < 1.f && C->Wanted == 0) { N->GetOut(true); V->bPaid = true; V->bLocked = true; Auto = nullptr; Done = V; End(true, TEXT("Somebody comes up the stairs and counts the hubcaps. They're all there")); return; } if (FVector::Dist2D(Drop, Me) < 1600. && C->Wanted > 0 && Told <= 0.f) { Told = 8.f; C->Tell(TEXT("Not with the police behind you")); } }
		else if (V && (K(TEXT("step")) || Far < 4500.)) G = V->GetActorLocation(); else { FRandomStream Rs(Sd); G += FVector(Rs.FRandRange(-2800., 2800.), Rs.FRandRange(-2800., 2800.), 0.); } // they only know about where
	}
	Told -= Dt; const UDHSport* Sp = UDHSport::Get(this); if (!Y->Busy() && !(Sp && Sp->Status().Num())) { Y->bMarker = bMine = true; Y->Marker = G; } else bMine = false;
}
TArray<FString> UDHLocals::Status() const
{
	TArray<FString> R; const EJob J = Job(); if (J == None) return R; const int32 Sd = K(TEXT("seed")), Who = FMath::Clamp(K(TEXT("who")), 0, 5); const FString L = Mins(FMath::Max(0.f, T(TEXT("left")))); FString Nm = Called(Who); Nm.Split(TEXT(" "), &Nm, nullptr);
	if (J == Box) R.Add(FString::Printf(TEXT("%s's box, up on the street   %s"), *Nm, *L)); else if (J == Hide) R.Add(FString::Printf(TEXT("%s   %s"), bCome ? TEXT("Down to one of the lots below") : *FString::Printf(TEXT("Somebody %s wants hidden"), *Nm), *L)); else { const ADHCity* C = ADHCity::Get(this); if (Auto.IsValid() && C && C->Nick() && C->Nick()->Car == Auto.Get()) R.Add(FString::Printf(TEXT("To the stairs at %s   %s"), UDHUnder::Names[FMath::Min(Who, 4)], *L)); else { R.Add(FString::Printf(TEXT("Find the %s %s   %s"), Tints[Sd % 5].Name, *ADHCar::NameOf(Makes[Sd % 6]), *L)); R.Add(FString::Printf(TEXT("Plate %s"), *Tag(Sd))); } } return R;
}
void UDHLocals::Offers(ADHNick* N, TArray<FDHOffer>& E)
{
	const FVector Me = N->Where(); if (N->Carrying()) return; if (N->Car) return; if (Me.Z < -230.) for (int32 I = 0; I < 6; I++) if (const ADHPerson* P = On(I)) if (FVector::Dist(FDHOffer::To(P->GetActorLocation()), Me) < 230.) { const ADHDeep* D = ADHDeep::Get(this); const int32 R = D ? D->Rank() : 0; if (R < 0) continue; FString Nm = Called(I); Nm.Split(TEXT(" "), &Nm, nullptr); E.Add({ R > 0 ? FString::Printf(TEXT("Talk to %s"), *Nm) : FString(TEXT("Talk to whoever is on the bench")), 0.f, -1., [this, I] { Page(I); } }); return; }
	ADHPerson* P = Man.Get(); if (!P || bCome || P->Mood != ADHPerson::Wait || FVector::Dist(FDHOffer::To(P->GetActorLocation()), Me) > 250.) return; if (Job() == Box) E.Add({ TEXT("Hand over the box"), 0.f, -1., [this] { ADHPerson* Q = Man.Get(); if (!Q || Job() != Box) return; Man = nullptr; Q->Body().Special = TEXT(""); Q->bKeep = false; Q->Mood = ADHPerson::Walk; ADHCity::Get(this)->Nearest(Q); static const TCHAR* L[] = { TEXT("Is it heavy? It shouldn't be heavy."), TEXT("You never came here. Thank you for coming."), TEXT("They said you'd be taller.") }; ADHStory::Get(this)->Say(TEXT("SOMEBODY"), L[FMath::RandRange(0, 2)]); End(true, TEXT("It's in good hands. Probably")); } });
	else if (Job() == Hide) E.Add({ TEXT("Come with me"), 0.f, -1., [this] { ADHPerson* Q = Man.Get(); if (!Q) return; bCome = true; Q->Body().Special = TEXT(""); ADHStory::Get(this)->Say(TEXT("SOMEBODY"), TEXT("Took you long enough. They've been around the block twice.")); ADHCity* C = ADHCity::Get(this); C->Alert(1.f, Q->GetActorLocation()); C->Tell(TEXT("Drive them down a ramp to one of the lots below. The police are looking"), 6.f); } });
}

// ---- on the tracks --------------------------------------------------------------------------------------------------------
double UDHLocals::Long(int32 L) const { const ADHDeep* D = ADHDeep::Get(this); return L == 0 ? UDHUnder::Loop : D ? D->Lines[L - 1].At.Num() - 1. : 0.; }
bool UDHLocals::Along(int32 L, double S, double Y, FVector& P, FVector& D) const
{
	if (L == 0) { UDHUnder::Track(S, P, D); P = (P + FVector(-D.Y, D.X, 0.) * Y) * 100.; P.Z = -1000.; return true; } const ADHDeep* Dp = ADHDeep::Get(this); if (!Dp || S < 0. || S > Long(L)) return false; const auto& Q = Dp->Lines[L - 1]; const int32 I = FMath::Clamp(int32(S), 0, Q.At.Num() - 2); D = Q.Way[I]; P = FMath::Lerp(Q.At[I], Q.At[I + 1], S - I) + FVector(-D.Y, D.X, 0.) * Y * 100.; P.Z += 60.; return true;
}
int32 UDHLocals::Rats(int32* Run) const { int32 N = 0, R = 0; for (const auto& P : Packs) { N += P.Value.R.Num(); if (P.Value.bRun) R += P.Value.R.Num(); } if (Run) *Run = R; return N; }
FVector UDHLocals::Rat(int32 I) const { for (const auto& P : Packs) for (const FRat& R : P.Value.R) if (I-- == 0 && R.M.IsValid()) return R.M->GetComponentLocation(); return FVector(0); }
/** They keep to the rails and the walls beside them, a few together. A step or a train too close, and all of them are gone for a while. */
void UDHLocals::Scurry(float Dt)
{
	const ADHNick* N = ADHCity::Get(this)->Nick(); const UDHUnder* U = UDHUnder::Get(this); const ADHDeep* Dp = ADHDeep::Get(this); const FVector Me = N->Where(); for (auto It = Empty.CreateIterator(); It; ++It) if ((It.Value() -= Dt) <= 0.f) It.RemoveCurrent();
	if (!U || !U->bBelow || !Dp || Dp->RatName().IsEmpty()) { if (Packs.Num()) { for (auto& P : Packs) for (FRat& R : P.Value.R) if (R.M.IsValid()) R.M->DestroyComponent(); Packs.Reset(); } return; }
	Look -= Dt; if (Look <= 0.f)
	{
		Look = .5f; if (!IsValid(Nest)) { Nest = GetWorld()->SpawnActor<AActor>(); USceneComponent* R = NewObject<USceneComponent>(Nest); R->SetMobility(EComponentMobility::Movable); Nest->SetRootComponent(R); R->RegisterComponent(); } UStaticMesh* Ms = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/City/%s.%s"), *Dp->RatName(), *Dp->RatName())); if (!Ms) return;
		for (int32 L = 0; L < 3; L++) for (int32 I = 0; I * 42. < Long(L) - 20.; I++)
		{
			const int32 Key = L * 1000 + I; FRandomStream Rs(Key * 7919 + 13); const double S = 14. + I * 42. + Rs.FRandRange(-9., 9.); FVector P, D; if (!Along(L, S, 0., P, D)) continue; const double Gp = FVector::Dist(P, Me); if (FPack* K0 = Packs.Find(Key)) { if (Gp > 9500.) { for (FRat& R : K0->R) if (R.M.IsValid()) R.M->DestroyComponent(); Packs.Remove(Key); } continue; } if (Gp > 7500. || Gp < 1500. || Empty.Contains(Key)) continue;
			FHitResult H; if (!GetWorld()->LineTraceSingleByObjectType(H, P + FVector(-D.Y, D.X, 0.) * 40., P + FVector(-D.Y, D.X, 0.) * 40. - FVector(0, 0, 260.), FCollisionObjectQueryParams(ECC_WorldStatic))) continue; FPack& K = Packs.Add(Key); K.Line = L; K.S = S; K.Z = H.ImpactPoint.Z; const int32 Num = Rs.RandRange(3, 6);
			for (int32 J = 0; J < Num; J++) { FRat& R = K.R.AddDefaulted_GetRef(); R.S = R.To = S + FMath::FRandRange(-1.6, 1.6); R.Y = R.Side = FMath::FRandRange(-1.1, 1.1); R.Rest = FMath::FRandRange(0.f, 3.f); R.Yaw = FMath::FRandRange(0.f, 360.f); UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(Nest); M->SetupAttachment(Nest->GetRootComponent()); M->SetMobility(EComponentMobility::Movable); M->SetStaticMesh(Ms); M->SetCollisionEnabled(ECollisionEnabled::NoCollision); M->SetCullDistance(6000.f); M->RegisterComponent(); M->SetWorldScale3D(FVector(FMath::FRandRange(.9f, 1.25f))); R.M = M; }
		}
	}
	UDHUnder::FTrain Tr[3]; for (int32 I = 0; I < 3; I++) Tr[I] = U->Now(I); TArray<int32> Off; for (auto& X : Packs)
	{
		FPack& K = X.Value; FVector P, D; Along(K.Line, K.S, 0., P, D); P.Z = K.Z; if (!K.bRun)
		{
			const double Gp = FVector::Dist(P, Me); const bool bLoud = N->GetVelocity().Size() > 400.; bool bGo = Gp < (bLoud ? 1100. : 750.); double Way = (P - Me) | D; if (K.Line == 0) for (const auto& Q : Tr) if (Q.Speed > 1.) { double G = K.S - Q.S; G -= UDHUnder::Loop * FMath::RoundToDouble(G / UDHUnder::Loop); if (G > -30. && G < 75.) { bGo = true; Way = 1.; } }
			if (bGo) { K.bRun = true; for (FRat& R : K.R) { const double Sg = FMath::FRand() < .15f ? -FMath::Sign(Way) : FMath::Sign(Way); R.To = R.S + (Sg == 0. ? 1. : Sg) * 60.; R.Side = (FMath::RandBool() ? 1. : -1.) * FMath::FRandRange(1.25, 1.55); R.Pace = FMath::FRandRange(3.4f, 5.6f); R.Rest = FMath::FRandRange(0.f, .35f); } if (Gp < 2500.) { ADHCity::Get(this)->Sound(TEXT("under_rat"), P, .6f, FMath::FRandRange(.9f, 1.2f)); } }
		}
		else { K.For += Dt; if (K.For > 5.f) { Off.Add(X.Key); continue; } }
		for (FRat& R : K.R)
		{
			UStaticMeshComponent* M = R.M.Get(); if (!M) continue; R.Rest -= Dt; double Step = 0., By = 0.; if (R.Rest <= 0.f) { const double V = K.bRun ? R.Pace : 1.3; Step = FMath::Clamp(R.To - R.S, -V * Dt, V * Dt); By = FMath::Clamp(R.Side - R.Y, -V * .45 * Dt, V * .45 * Dt); if (!K.bRun && FMath::Abs(R.To - R.S) < .03 && FMath::Abs(R.Side - R.Y) < .03) { R.Rest = FMath::FRandRange(.6f, 4.f); R.To = K.S + FMath::FRandRange(-1.8, 1.8); R.Side = FMath::FRandRange(-1.15, 1.15); } } if (K.Line && (R.S + Step < 0. || R.S + Step > Long(K.Line))) Step = 0.; R.S += Step; R.Y += By;
			FVector Q, F; if (!Along(K.Line, R.S, R.Y, Q, F)) continue; const bool bMove = FMath::Abs(Step) + FMath::Abs(By) > 1e-5; if (bMove) { const FVector W = F * Step + FVector(-F.Y, F.X, 0.) * By; R.Yaw += FMath::FindDeltaAngleDegrees(R.Yaw, float(W.Rotation().Yaw)) * FMath::Min(1.f, Dt * 14.f); } const double T0 = GetWorld()->GetTimeSeconds() + R.S * 3.; Q.Z = K.Z + (bMove ? FMath::Abs(FMath::Sin(T0 * (K.bRun ? 26. : 16.))) * 1.2 : 0.); if (K.bRun && K.For > 3.6f) { M->SetVisibility(FVector::Dist(Q, Me) < 1200.); } M->SetWorldLocationAndRotation(Q, FRotator(0., R.Yaw + 90., 0.));
		}
	}
	for (const int32 I : Off) { for (FRat& R : Packs[I].R) if (R.M.IsValid()) R.M->DestroyComponent(); Packs.Remove(I); Empty.Add(I, FMath::FRandRange(45.f, 100.f)); }
}
void UDHLocals::Tick(float Dt)
{
	const ADHCity* C = ADHCity::Get(this); const ADHTown* Tn = ADHTown::Get(this); const ADHStory* Y = ADHStory::Get(this); if (!C || !C->Nick() || !Tn || !Tn->Ready() || !Y || !UDHState::Get(this) || Dt <= 0.f) return; Dt = FMath::Min(Dt, .1f); Scurry(Dt); if (Y->Night > 0 || Y->Phase != ADHStory::Play) return; Company(Dt); Work(Dt);
}
