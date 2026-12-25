#include "Machines/SFMachine.h"

#include "AIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "Player/SFDelver.h"
#include "Player/SFHealthComponent.h"
#include "Rules/SFRules.h"
#include "World/SFEffects.h"
#include "World/SFField.h"
#include "World/SFGameMode.h"
#include "World/SFGameState.h"
#include "World/SFProjectile.h"
#include "World/SFRegistry.h"
#include "World/SFShapes.h"
#include "World/SFTuning.h"

namespace
{
	const FLinearColor DarkIron(0.07f, 0.075f, 0.09f);
	const FLinearColor WeakGlow(0.35f, 0.9f, 1.f);
	const FLinearColor AngryGlow(1.f, 0.12f, 0.05f);
	constexpr float ThinkEvery = 0.2f;
}

ASFMachine::ASFMachine()
{
	PrimaryActorTick.bCanEverTick = true;
	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	bUseControllerRotationYaw = false;
	SetNetUpdateFrequency(20.f);

	Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
	Body->SetupAttachment(GetCapsuleComponent());
	Eye = CreateDefaultSubobject<UPointLightComponent>(TEXT("Eye"));
	Eye->SetupAttachment(Body);
	Eye->SetCastShadows(false);
	Eye->SetIntensity(2500.f);
	Health = CreateDefaultSubobject<USFHealthComponent>(TEXT("Health"));

	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.f, 320.f, 0.f);
	Move->MaxStepHeight = 60.f;
	Move->BrakingDecelerationFlying = 900.f;
}

void ASFMachine::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASFMachine, Kind);
	DOREPLIFETIME(ASFMachine, Mood);
	DOREPLIFETIME(ASFMachine, bWindingUp);
	DOREPLIFETIME(ASFMachine, AimPoint);
}

ASFMachine* ASFMachine::Spawn(UWorld* World, ESFMachineKind InKind, const FVector& Location)
{
	const FSFMachineDef& Stats = SFCatalog::Machine(InKind);
	const float Height = Stats.bFlies ? 420.f : Stats.HalfHeight + 6.f;
	const FTransform Where(FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f), Location + FVector(0.0, 0.0, Height));
	ASFMachine* Machine = World ? World->SpawnActorDeferred<ASFMachine>(ASFMachine::StaticClass(), Where, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn) : nullptr;
	if (Machine)
	{
		Machine->Kind = InKind;
		Machine->FinishSpawning(Where);
	}
	return Machine;
}

void ASFMachine::BeginPlay()
{
	const FSFMachineDef& Stats = Def();
	GetCapsuleComponent()->SetCapsuleSize(Stats.Radius, Stats.HalfHeight);
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = Stats.Speed;
	Move->MaxFlySpeed = Stats.Speed;
	if (Stats.HalfHeight > 150.f)
	{
		Move->RotationRate = FRotator(0.f, 70.f, 0.f);
		Move->MaxStepHeight = 130.f;
	}
	if (Stats.bFlies)
	{
		Move->DefaultLandMovementMode = MOVE_Flying;
		Move->SetMovementMode(MOVE_Flying);
	}
	Super::BeginPlay();

	Home = Goal = GetActorLocation();
	if (HasAuthority())
	{
		const USFTuning& Tuning = USFTuning::Get();
		const ASFGameState* State = ASFGameState::Get(this);
		const ESFThreat Threat = State ? State->Threat : ESFThreat::Standard;
		Health->Fill(Stats.Health * SFRules::ThreatHealth(Threat) * Tuning.MachineHealthScale, 0.f);
		DamageScale = SFRules::ThreatDamage(Threat) * Tuning.MachineDamageScale;
		Health->OnHurt.AddUObject(this, &ASFMachine::OnHurt);
		Health->OnDepleted.AddUObject(this, &ASFMachine::OnDepleted);
		// Spread the thinking out so they don't all do it on the same frame.
		ThinkLeft = FMath::FRandRange(0.f, ThinkEvery);
		SteerSide = FMath::FRand() < 0.5f ? -1.f : 1.f;
	}
	if (USFRegistry* Registry = USFRegistry::Get(this))
	{
		Registry->Machines.Add(this);
	}
	BuildBody();
}

void ASFMachine::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (USFRegistry* Registry = USFRegistry::Get(this))
	{
		Registry->Machines.Remove(this);
	}
	Super::EndPlay(EndPlayReason);
}

// --- Senses ---

FVector ASFMachine::EyeLocation() const
{
	return GetActorLocation() + FVector(0.0, 0.0, Def().HalfHeight * 0.6f);
}

bool ASFMachine::CanSeeDelver(const ASFDelver& Delver) const
{
	if (!Delver.CanAct())
	{
		return false;
	}
	const ASFGameState* State = ASFGameState::Get(this);
	float Range = Def().SightRange;
	if (State && State->Condition == ESFCondition::FogBank) { Range *= 0.5f; }
	if (State && State->Condition == ESFCondition::Nightfall) { Range *= 0.7f; }
	if (Delver.IsLow()) { Range *= 0.6f; }

	const FVector Offset = Delver.GetActorLocation() - EyeLocation();
	const double Distance = Offset.Size();
	if (Distance > Range)
	{
		return false;
	}
	// Once it's fighting it keeps track of you all round. Very close, it always notices.
	const double Facing = FVector::DotProduct(GetActorForwardVector(), Offset.GetSafeNormal2D());
	if (Mood != ESFMood::Fight && Distance > 350.0 && Facing < FMath::Cos(FMath::DegreesToRadians(Def().SightHalfAngle)))
	{
		return false;
	}
	const USFRegistry* Registry = USFRegistry::Get(this);
	return Registry && Registry->CanSee(EyeLocation(), Delver.GetActorLocation() + FVector(0.0, 0.0, 40.0));
}

void ASFMachine::HearNoise(const FVector& Location)
{
	// A fight in progress matters more than a noise somewhere else.
	if (Mood == ESFMood::Patrol || Mood == ESFMood::Search)
	{
		LastSeenAt = Location;
		LostFor = 0.f;
		SetMood(ESFMood::Search);
	}
}

void ASFMachine::SetMood(ESFMood NewMood)
{
	Mood = NewMood;
}

void ASFMachine::Stun(float Seconds)
{
	// The giants shrug most of it off.
	const float Scale = Kind == ESFMachineKind::Colossus || Kind == ESFMachineKind::Malakor ? 0.35f : 1.f;
	StunLeft = FMath::Max(StunLeft, Seconds * Scale);
	bWindingUp = false;
	WindupLeft = 0.f;
	SetMood(ESFMood::Stunned);
}

void ASFMachine::OnHurt(float Amount, AActor* Causer, const FVector& From)
{
	if (ASFDelver* Attacker = Cast<ASFDelver>(Causer))
	{
		LastSeenAt = Attacker->GetActorLocation();
		LostFor = 0.f;
		if (Mood != ESFMood::Stunned && Mood != ESFMood::Fight)
		{
			Target = Attacker;
			SetMood(ESFMood::Fight);
		}
	}
}

void ASFMachine::OnDepleted(AActor* Causer)
{
	ASFGameState::PlayCue(this, ESFCue::MachineDown, GetActorLocation(), Def().Radius * 3.f);
	if (Kind == ESFMachineKind::Cinderling)
	{
		// Shoot one in a crowd and it takes the crowd with it.
		if (USFRegistry* Registry = USFRegistry::Get(this))
		{
			ASFGameState::PlayCue(this, ESFCue::Explosion, GetActorLocation(), 260.f);
			Registry->Blast(GetActorLocation(), 340.f, 70.f, Causer, false, true);
		}
	}
	if (ASFGameMode* Mode = GetWorld()->GetAuthGameMode<ASFGameMode>())
	{
		Mode->OnMachineDown(*this);
	}
	Destroy();
}

void ASFMachine::Look()
{
	const USFRegistry* Registry = USFRegistry::Get(this);
	ASFDelver* Nearest = nullptr;
	double NearestDistance = 0.0;
	for (const TWeakObjectPtr<ASFDelver>& Delver : Registry->Delvers)
	{
		if (Delver.IsValid() && CanSeeDelver(*Delver))
		{
			const double Distance = FVector::Dist(Delver->GetActorLocation(), GetActorLocation());
			if (!Nearest || Distance < NearestDistance)
			{
				Nearest = Delver.Get();
				NearestDistance = Distance;
			}
		}
	}

	if (Nearest)
	{
		Target = Nearest;
		LastSeenAt = Nearest->GetActorLocation();
		LostFor = 0.f;
		// Close is noticed at once; far away takes a second or so.
		const float Closeness = 1.f - FMath::Clamp(static_cast<float>(NearestDistance) / Def().SightRange, 0.f, 1.f);
		Alertness += ThinkEvery * (0.9f + 5.f * Closeness);
		if (Alertness >= 1.f && Mood != ESFMood::Fight)
		{
			SetMood(ESFMood::Fight);
			CooldownLeft = FMath::Max(CooldownLeft, 0.4f);
		}
		return;
	}

	Alertness = FMath::Max(0.f, Alertness - ThinkEvery * 0.4f);
	// The search clock runs slowly until it reaches the place it's searching.
	const bool bTravelling = Mood == ESFMood::Search && FVector::Dist2D(LastSeenAt, GetActorLocation()) > Def().Radius + 400.f;
	LostFor += bTravelling ? ThinkEvery * 0.25f : ThinkEvery;
	if (Mood == ESFMood::Fight && LostFor > 4.f)
	{
		SetMood(ESFMood::Search);
	}
	else if (Mood == ESFMood::Search && LostFor > 14.f)
	{
		Target = nullptr;
		SetMood(ESFMood::Patrol);
	}
}

// --- Decisions ---

void ASFMachine::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AnimateBody(DeltaSeconds);
	if (!HasAuthority() || !Health->IsAlive())
	{
		return;
	}

	CooldownLeft -= DeltaSeconds;
	if (Mood == ESFMood::Stunned)
	{
		StunLeft -= DeltaSeconds;
		if (StunLeft <= 0.f)
		{
			LostFor = 0.f;
			SetMood(ESFMood::Search);
		}
		return;
	}

	ThinkLeft -= DeltaSeconds;
	if (ThinkLeft <= 0.f)
	{
		ThinkLeft += ThinkEvery;
		Think();
	}
	if (Kind == ESFMachineKind::Mender)
	{
		MendOthers(DeltaSeconds);
	}

	if (bWindingUp)
	{
		WindupLeft -= DeltaSeconds;
		if (Target.IsValid())
		{
			// The Spindle's aim trails behind you, and locks just before it fires.
			if (Kind == ESFMachineKind::Spindle && WindupLeft > 0.25f)
			{
				AimPoint = FMath::VInterpTo(AimPoint, Target->GetActorLocation(), DeltaSeconds, 5.f);
			}
			const FRotator Facing(0.0, (Target->GetActorLocation() - GetActorLocation()).Rotation().Yaw, 0.0);
			SetActorRotation(FMath::RInterpTo(GetActorRotation(), Facing, DeltaSeconds, Def().HalfHeight > 150.f ? 1.5f : 8.f));
		}
		if (WindupLeft <= 0.f)
		{
			bWindingUp = false;
			CooldownLeft = Def().Cooldown;
			FinishAttack();
		}
		return;
	}

	switch (Mood)
	{
	case ESFMood::Fight:
		Fight(DeltaSeconds);
		break;
	case ESFMood::Search:
		if (FVector::Dist2D(LastSeenAt, GetActorLocation()) > Def().Radius + 150.f)
		{
			MoveToward(LastSeenAt, 0.75f);
		}
		break;
	default:
		Wander();
		break;
	}
}

void ASFMachine::Think()
{
	Look();
	WaitLeft -= ThinkEvery;
	if (Mood == ESFMood::Patrol && WaitLeft <= 0.f && FVector::Dist2D(Goal, GetActorLocation()) < 200.0)
	{
		// The Colossus paces around the crater; the rest stay near where they started.
		if (Kind == ESFMachineKind::Colossus || Kind == ESFMachineKind::Malakor)
		{
			const FVector Turned = FRotator(0.f, 40.f, 0.f).RotateVector(FVector(GetActorLocation().X, GetActorLocation().Y, 0.0));
			Goal = Turned.GetSafeNormal() * 3300.0;
		}
		else
		{
			Goal = Home + FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).RotateVector(FVector(FMath::FRandRange(300.f, 1300.f), 0.f, 0.f));
			WaitLeft = FMath::FRandRange(1.f, 4.f);
		}
	}
}

void ASFMachine::Wander()
{
	if (WaitLeft <= 0.f && FVector::Dist2D(Goal, GetActorLocation()) >= 200.0)
	{
		// Too long on one walk means something is in the way, so pick somewhere else.
		if (WaitLeft < -12.f && Kind != ESFMachineKind::Colossus)
		{
			Goal = GetActorLocation();
		}
		MoveToward(Goal, 0.4f);
	}
}

void ASFMachine::MoveToward(const FVector& Spot, float SpeedScale)
{
	const FSFMachineDef& Stats = Def();
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = Stats.Speed * SpeedScale;
	Move->MaxFlySpeed = Stats.Speed * SpeedScale;

	const FVector Straight = (Spot - GetActorLocation()).GetSafeNormal2D();
	FVector Chosen = Straight;
	// Feel ahead for walls and turn away from them, trying one side first.
	const float Reach = Stats.Radius + 220.f;
	const float FeelerSize = FMath::Min(Stats.Radius * 0.8f, 90.f);
	const FCollisionShape Feeler = FCollisionShape::MakeSphere(FeelerSize);
	// Walkers feel just above what they can step over, so a tall one doesn't miss a low wall.
	FVector From = GetActorLocation();
	if (!Stats.bFlies)
	{
		From.Z += Move->MaxStepHeight + FeelerSize + 10.f - Stats.HalfHeight;
	}
	const float Turns[] = { 0.f, 35.f, 70.f, 105.f, -35.f, -70.f, -105.f };
	for (const float Turn : Turns)
	{
		const FVector Way = FRotator(0.f, Turn * SteerSide, 0.f).RotateVector(Straight);
		FHitResult Hit;
		if (!GetWorld()->SweepSingleByObjectType(Hit, From, From + Way * Reach, FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), Feeler))
		{
			Chosen = Way;
			if (Turn < 0.f)
			{
				SteerSide = -SteerSide;
			}
			break;
		}
	}

	// Don't stack up on top of each other.
	if (const USFRegistry* Registry = USFRegistry::Get(this))
	{
		for (const TWeakObjectPtr<ASFMachine>& Other : Registry->Machines)
		{
			if (Other.IsValid() && Other.Get() != this)
			{
				const FVector Apart = GetActorLocation() - Other->GetActorLocation();
				const float Space = Stats.Radius + Other->Def().Radius + 60.f;
				if (Apart.Size2D() < Space)
				{
					Chosen += Apart.GetSafeNormal2D() * 0.6;
				}
			}
		}
	}

	if (Stats.bFlies)
	{
		const float Hover = 420.f + 60.f * FMath::Sin(static_cast<float>(GetWorld()->GetTimeSeconds()) + static_cast<float>(Home.X));
		Chosen.Z = FMath::Clamp((Hover - GetActorLocation().Z) / 200.0, -0.6, 0.6);
	}
	AddMovementInput(Chosen.GetSafeNormal(), 1.f);
}

void ASFMachine::MendOthers(float DeltaSeconds)
{
	const USFRegistry* Registry = USFRegistry::Get(this);
	for (const TWeakObjectPtr<ASFMachine>& Other : Registry->Machines)
	{
		if (Other.IsValid() && Other.Get() != this && Other->Health->Health < Other->Health->MaxHealth
			&& FVector::Dist(Other->GetActorLocation(), GetActorLocation()) < Def().AttackRange)
		{
			Other->Health->Heal(16.f * DeltaSeconds);
			if (CooldownLeft <= 0.f)
			{
				CooldownLeft = Def().Cooldown;
				MulticastBeam(GetActorLocation(), Other->GetActorLocation(), FLinearColor(0.3f, 1.f, 0.5f), 6.f);
			}
			return;
		}
	}
}

void ASFMachine::Fight(float DeltaSeconds)
{
	const ASFDelver* Prey = Target.Get();
	if (!Prey || !Prey->CanAct())
	{
		Target = nullptr;
		SetMood(ESFMood::Search);
		return;
	}
	const FSFMachineDef& Stats = Def();
	const FVector Offset = LastSeenAt - GetActorLocation();
	const double Distance = Offset.Size2D();
	const bool bVisible = LostFor < 0.3f;

	// How close each kind wants to be.
	double Near = 0.0;
	double Far = Stats.AttackRange * 0.7;
	switch (Kind)
	{
	case ESFMachineKind::Lantern: Near = 900.0; Far = 1500.0; break;
	case ESFMachineKind::Mender: Near = 1600.0; Far = 2300.0; break;
	case ESFMachineKind::Spindle: Near = 1100.0; Far = 3000.0; break;
	case ESFMachineKind::Colossus: Near = 0.0; Far = 1500.0; break;
	case ESFMachineKind::Malakor: Near = 0.0; Far = 700.0; break;
	default: break;
	}

	if (bVisible && CooldownLeft <= 0.f && Distance < Stats.AttackRange && Kind != ESFMachineKind::Mender)
	{
		BeginAttack();
		return;
	}
	if (!bVisible || Distance > Far)
	{
		MoveToward(LastSeenAt, 1.f);
	}
	else if (Distance < Near)
	{
		MoveToward(GetActorLocation() - Offset, 0.8f);
	}
	else if (Kind == ESFMachineKind::Skitter || Kind == ESFMachineKind::Malakor || Stats.bFlies)
	{
		// Circle while waiting to strike.
		MoveToward(GetActorLocation() + FVector::CrossProduct(Offset.GetSafeNormal2D(), FVector::UpVector) * (400.0 * SteerSide), 0.6f);
	}
}

// --- Attacks ---

void ASFMachine::BeginAttack()
{
	bWindingUp = true;
	WindupLeft = Def().Windup;
	AimPoint = Target.IsValid() ? Target->GetActorLocation() : LastSeenAt;
	if (Kind == ESFMachineKind::Cinderling || Kind == ESFMachineKind::Spindle)
	{
		ASFGameState::PlayCue(this, ESFCue::Zap, GetActorLocation(), 0.f);
	}
}

void ASFMachine::FinishAttack()
{
	USFRegistry* Registry = USFRegistry::Get(this);
	if (!Registry)
	{
		return;
	}
	const FSFMachineDef& Stats = Def();
	const float Damage = Stats.Damage * DamageScale;
	const FVector Here = GetActorLocation();
	const FVector Feet = Here - FVector(0.0, 0.0, Stats.HalfHeight);
	ASFDelver* Prey = Target.Get();
	++AttackCount;

	switch (Kind)
	{
	case ESFMachineKind::Lantern:
		// It has no weapon. It just tells everybody.
		ASFGameState::PlayCue(this, ESFCue::Alarm, Here, 260.f);
		Registry->Noise(LastSeenAt, 5200.f);
		break;

	case ESFMachineKind::Skitter:
	{
		const FVector Leap = (LastSeenAt - Here).GetSafeNormal2D();
		LaunchCharacter(Leap * 950.0 + FVector(0.0, 0.0, 230.0), true, true);
		if (Prey && FVector::Dist(Prey->GetActorLocation(), Here) < Stats.AttackRange + 60.f)
		{
			Prey->Health->Hurt(Damage, this, Here);
		}
		break;
	}

	case ESFMachineKind::Cinderling:
		ASFGameState::PlayCue(this, ESFCue::Explosion, Here, 330.f);
		Registry->Blast(Here, 390.f, Damage, this, true, false);
		// It gives itself up, so it leaves nothing worth taking.
		Destroy();
		break;

	case ESFMachineKind::Spindle:
	{
		const FVector From = EyeLocation();
		const FVector Direction = (FVector(AimPoint) - From).GetSafeNormal();
		FVector End = From + Direction * Stats.AttackRange;
		FHitResult Wall;
		if (GetWorld()->LineTraceSingleByObjectType(Wall, From, End, FCollisionObjectQueryParams(ECC_WorldStatic)))
		{
			End = Wall.ImpactPoint;
		}
		MulticastBeam(From, End, FLinearColor(1.f, 0.2f, 0.1f), 14.f);
		const TArray<TWeakObjectPtr<ASFDelver>> Delvers = Registry->Delvers;
		for (const TWeakObjectPtr<ASFDelver>& Delver : Delvers)
		{
			if (Delver.IsValid() && FMath::PointDistToSegment(Delver->GetActorLocation(), From, End) < 85.f)
			{
				Delver->Health->Hurt(Damage, this, From);
			}
		}
		break;
	}

	case ESFMachineKind::Colossus:
		if (FVector::Dist2D(LastSeenAt, Here) < 900.0)
		{
			ASFGameState::PlayCue(this, ESFCue::Stomp, Feet + GetActorForwardVector() * 250.0, 700.f);
			Registry->Blast(Feet + GetActorForwardVector() * 250.0, 850.f, Damage * 1.3f, this, true, false);
		}
		else
		{
			// Three shells: one where you are, two where you might run.
			for (int32 Index = 0; Index < 3; ++Index)
			{
				const FVector Lead = Prey ? Prey->GetVelocity() * (0.6 * Index) : FVector::ZeroVector;
				FVector Spot = LastSeenAt + Lead + FVector(FMath::FRandRange(-220.f, 220.f), FMath::FRandRange(-220.f, 220.f), 0.f) * Index;
				Spot.Z = 0.0;
				ASFField::Place(GetWorld(), ESFFieldKind::Mortar, Spot, 0.f, 360.f, 1.5f + 0.35f * Index, Damage, this);
			}
			ASFGameState::PlayCue(this, ESFCue::Stomp, Here, 200.f);
		}
		break;

	case ESFMachineKind::Malakor:
	{
		const float HealthLeft = Health->Health / FMath::Max(1.f, Health->MaxHealth);
		if ((SummonsDone == 0 && HealthLeft < 0.66f) || (SummonsDone == 1 && HealthLeft < 0.33f))
		{
			++SummonsDone;
			ASFGameState::Announce(this, TEXT("Malakor calls the valley to him"));
			ASFGameState::PlayCue(this, ESFCue::Alarm, Here, 500.f);
			if (ASFGameMode* Mode = GetWorld()->GetAuthGameMode<ASFGameMode>())
			{
				Mode->SpawnWave(Here, 4, 1400.f);
			}
		}
		else if (FVector::Dist2D(LastSeenAt, Here) < 650.0)
		{
			LaunchCharacter((LastSeenAt - Here).GetSafeNormal2D() * 1100.0 + FVector(0.0, 0.0, 160.0), true, true);
			ASFGameState::PlayCue(this, ESFCue::Stomp, Feet, 420.f);
			Registry->Blast(Here, 480.f, Damage * 1.4f, this, true, false);
		}
		else
		{
			// A fan of slow bolts. Every third volley is wider.
			const int32 Bolts = AttackCount % 3 == 0 ? 9 : 5;
			const FVector From = EyeLocation();
			const FRotator Aim = (LastSeenAt - From).Rotation();
			for (int32 Index = 0; Index < Bolts; ++Index)
			{
				const FRotator Fan(Aim.Pitch, Aim.Yaw + (Index - Bolts / 2) * 7.f, 0.0);
				ASFProjectile::Launch(GetWorld(), ESFPayload::MachineBolt, From + Fan.Vector() * 160.0, Fan.Vector() * 1500.0, this, Damage * 0.7f);
			}
			ASFGameState::PlayCue(this, ESFCue::Zap, From, 0.f);
		}
		break;
	}

	default:
		break;
	}
}

void ASFMachine::MulticastBeam_Implementation(FVector_NetQuantize From, FVector_NetQuantize To, FLinearColor Color, float Width)
{
	SFEffects::Beam(GetWorld(), From, To, Width, Color, 0.25f);
}

// --- Looks ---

bool ASFMachine::IsWeakPoint(const UPrimitiveComponent* Component) const
{
	return WeakPoints.ContainsByPredicate([Component](const TObjectPtr<UStaticMeshComponent>& Weak) { return Weak == Component; });
}

UStaticMeshComponent* ASFMachine::Part(USceneComponent* Parent, ESFShape Shape, const FVector& Where, const FVector& Size, const FLinearColor& Color, const FRotator& Turn)
{
	return SFShapes::Add(this, Parent, Shape, Where, Size, Color, ESFCollision::Body, Turn);
}

UStaticMeshComponent* ASFMachine::WeakPart(USceneComponent* Parent, const FVector& Where, float Size)
{
	UStaticMeshComponent* Weak = Part(Parent, ESFShape::Sphere, Where, FVector(Size), WeakGlow);
	WeakPoints.Add(Weak);
	return Weak;
}

void ASFMachine::BuildBody()
{
	const FLinearColor Shell = Def().Color;
	const FLinearColor ShardBlue(0.35f, 0.75f, 1.f);
	Eye->SetLightColor(WeakGlow);
	Eye->SetAttenuationRadius(Def().Radius * 6.f);

	// Every machine is scrap held together by crystal. The crystal is the weak point.
	switch (Kind)
	{
	case ESFMachineKind::Lantern:
		// A caged lamp under a tattered canopy.
		Part(Body, ESFShape::Cone, FVector(0.0, 0.0, 48.0), FVector(120.0, 120.0, 50.0), Shell * 0.6f);
		Part(Body, ESFShape::Cylinder, FVector(0.0, 0.0, 12.0), FVector(52.0, 52.0, 8.0), DarkIron);
		Part(Body, ESFShape::Cylinder, FVector(0.0, 0.0, -34.0), FVector(52.0, 52.0, 8.0), DarkIron);
		WeakPart(Body, FVector(0.0, 0.0, -10.0), 38.f);
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const FVector Spot = FRotator(0.f, Index * 90.f + 45.f, 0.f).RotateVector(FVector(24.0, 0.0, -10.0));
			Part(Body, ESFShape::Cylinder, Spot, FVector(5.0, 5.0, 44.0), DarkIron);
		}
		break;

	case ESFMachineKind::Skitter:
		// Low and three-legged, with a wedge for a head.
		Part(Body, ESFShape::Cube, FVector(0.0, 0.0, 8.0), FVector(80.0, 42.0, 24.0), Shell);
		Part(Body, ESFShape::Cone, FVector(56.0, 0.0, 14.0), FVector(34.0, 34.0, 56.0), DarkIron, FRotator(-90.f, 0.f, 0.f));
		WeakPart(Body, FVector(-34.0, 0.0, 26.0), 28.f);
		Limbs.Add(Part(Body, ESFShape::Cylinder, FVector(30.0, -34.0, -18.0), FVector(11.0, 11.0, 62.0), DarkIron));
		Limbs.Add(Part(Body, ESFShape::Cylinder, FVector(30.0, 34.0, -18.0), FVector(11.0, 11.0, 62.0), DarkIron));
		Limbs.Add(Part(Body, ESFShape::Cylinder, FVector(-38.0, 0.0, -18.0), FVector(13.0, 13.0, 62.0), DarkIron));
		break;

	case ESFMachineKind::Cinderling:
		// A kettle on legs, glowing at the seams.
		Part(Body, ESFShape::Sphere, FVector(0.0, 0.0, 4.0), FVector(62.0), DarkIron);
		Part(Body, ESFShape::Cylinder, FVector(0.0, 0.0, 4.0), FVector(66.0, 66.0, 9.0), Shell * 1.4f);
		WeakPart(Body, FVector(0.0, 0.0, 34.0), 26.f);
		Limbs.Add(Part(Body, ESFShape::Cylinder, FVector(0.0, -17.0, -28.0), FVector(10.0, 10.0, 26.0), Shell));
		Limbs.Add(Part(Body, ESFShape::Cylinder, FVector(0.0, 17.0, -28.0), FVector(10.0, 10.0, 26.0), Shell));
		break;

	case ESFMachineKind::Spindle:
		// A tall loom: a thin column, a turning wheel and one long needle.
		Part(Body, ESFShape::Cylinder, FVector(0.0, 0.0, 0.0), FVector(26.0, 26.0, 190.0), DarkIron);
		Limbs.Add(Part(Body, ESFShape::Cylinder, FVector(0.0, 0.0, 84.0), FVector(130.0, 130.0, 14.0), Shell, FRotator(90.f, 0.f, 0.f)));
		Part(Body, ESFShape::Cone, FVector(72.0, 0.0, 84.0), FVector(16.0, 16.0, 120.0), Shell * 1.3f, FRotator(-90.f, 0.f, 0.f));
		WeakPart(Body, FVector(-20.0, 0.0, 84.0), 40.f);
		for (int32 Index = 0; Index < 3; ++Index)
		{
			const FRotator Around(0.f, Index * 120.f, 0.f);
			Part(Body, ESFShape::Cube, Around.RotateVector(FVector(40.0, 0.0, -108.0)), FVector(80.0, 14.0, 12.0), DarkIron, Around);
		}
		break;

	case ESFMachineKind::Mender:
		// A bobbin trailing threads.
		Part(Body, ESFShape::Cylinder, FVector(0.0, 0.0, 26.0), FVector(74.0, 74.0, 12.0), Shell);
		Part(Body, ESFShape::Cylinder, FVector(0.0, 0.0, -26.0), FVector(74.0, 74.0, 12.0), Shell);
		WeakPart(Body, FVector::ZeroVector, 42.f);
		for (int32 Index = 0; Index < 5; ++Index)
		{
			const FVector Spot = FRotator(0.f, Index * 72.f, 0.f).RotateVector(FVector(30.0, 0.0, -66.0));
			Limbs.Add(Part(Body, ESFShape::Cylinder, Spot, FVector(4.0, 4.0, 72.0), Shell * 0.6f));
		}
		break;

	case ESFMachineKind::Colossus:
		// A walking bell tower. The heart hangs where the bell should be.
		Part(Body, ESFShape::Cone, FVector(0.0, 0.0, 330.0), FVector(330.0, 330.0, 160.0), Shell * 0.8f);
		Part(Body, ESFShape::Cube, FVector(0.0, 0.0, 236.0), FVector(290.0, 290.0, 40.0), Shell);
		Part(Body, ESFShape::Cube, FVector(0.0, 0.0, 20.0), FVector(300.0, 300.0, 70.0), Shell);
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const FRotator Around(0.f, Index * 90.f + 45.f, 0.f);
			Part(Body, ESFShape::Cube, Around.RotateVector(FVector(170.0, 0.0, 135.0)), FVector(44.0, 44.0, 180.0), Shell * 0.7f, Around);
			Limbs.Add(Part(Body, ESFShape::Cylinder, Around.RotateVector(FVector(165.0, 0.0, -190.0)), FVector(74.0, 74.0, 370.0), DarkIron));
		}
		WeakPart(Body, FVector(0.0, 0.0, 130.0), 130.f);
		WeakPart(Body, FVector(0.0, 0.0, -40.0), 80.f);
		break;

	case ESFMachineKind::Malakor:
	{
		// A robed figure with a broken star for a crown.
		const FLinearColor Robe = Shell;
		Part(Body, ESFShape::Cone, FVector(0.0, 0.0, -50.0), FVector(200.0, 200.0, 290.0), Robe * 0.5f);
		Part(Body, ESFShape::Cylinder, FVector(0.0, 0.0, 70.0), FVector(90.0, 120.0, 90.0), DarkIron);
		Part(Body, ESFShape::Sphere, FVector(0.0, 0.0, 142.0), FVector(58.0), DarkIron);
		for (int32 Index = 0; Index < 7; ++Index)
		{
			const float Lean = (Index - 3) * 24.f;
			const FVector Spot(-16.0, FMath::Sin(FMath::DegreesToRadians(Lean)) * 62.f, 160.f + FMath::Cos(FMath::DegreesToRadians(Lean)) * 44.f);
			Part(Body, ESFShape::Cone, Spot, FVector(18.0, 18.0, Index == 3 ? 110.0 : 74.0), ShardBlue, FRotator(0.f, 0.f, Lean));
		}
		WeakPart(Body, FVector(46.0, 0.0, 78.0), 44.f);
		Limbs.Add(Part(Body, ESFShape::Cylinder, FVector(30.0, -86.0, 40.0), FVector(24.0, 24.0, 150.0), Robe));
		Limbs.Add(Part(Body, ESFShape::Cylinder, FVector(30.0, 86.0, 40.0), FVector(24.0, 24.0, 150.0), Robe));
		break;
	}
	}
}

void ASFMachine::AnimateBody(float DeltaSeconds)
{
	const float Speed = static_cast<float>(GetVelocity().Size2D());
	const FSFMachineDef& Stats = Def();
	Stride += DeltaSeconds * (1.f + Speed * 1.6f / FMath::Max(20.f, Stats.HalfHeight));

	for (int32 Index = 0; Index < Limbs.Num(); ++Index)
	{
		if (Kind == ESFMachineKind::Spindle)
		{
			Limbs[Index]->AddLocalRotation(FRotator(0.f, (bWindingUp ? 700.f : 90.f) * DeltaSeconds, 0.f));
		}
		else
		{
			const float Reach = Stats.bFlies ? 10.f : FMath::Min(32.f, Speed * 0.12f);
			Limbs[Index]->SetRelativeRotation(FRotator(FMath::Sin(Stride + Index * 2.2f) * Reach, 0.f, 0.f));
		}
	}

	// Shake before striking, slump when stunned.
	const float Shake = bWindingUp ? 3.f + Stats.Radius * 0.03f : 0.f;
	const float Slump = Mood == ESFMood::Stunned ? -Stats.HalfHeight * 0.18f : 0.f;
	Body->SetRelativeLocation(FVector(FMath::FRandRange(-Shake, Shake), FMath::FRandRange(-Shake, Shake), Slump));
	Body->SetRelativeRotation(FRotator(0.f, 0.f, Mood == ESFMood::Stunned ? 12.f : 0.f));

	const bool bAngry = bWindingUp || Mood == ESFMood::Fight;
	if (bAngry != bShowingWindup)
	{
		bShowingWindup = bAngry;
		const FLinearColor Glow = bAngry ? AngryGlow : WeakGlow;
		Eye->SetLightColor(Glow);
		for (const TObjectPtr<UStaticMeshComponent>& Weak : WeakPoints)
		{
			SFShapes::SetColor(Weak, Glow);
		}
	}
	Eye->SetIntensity(bWindingUp ? 14000.f : 2500.f);

	// A thin line shows where the Spindle will fire.
	if (Kind == ESFMachineKind::Spindle && bWindingUp)
	{
		SFEffects::Beam(GetWorld(), EyeLocation(), AimPoint, 2.f, AngryGlow, 0.03f);
	}
}
