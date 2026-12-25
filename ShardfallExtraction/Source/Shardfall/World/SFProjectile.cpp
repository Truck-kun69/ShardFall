#include "World/SFProjectile.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "Player/SFDelver.h"
#include "Player/SFHealthComponent.h"
#include "TimerManager.h"
#include "World/SFField.h"
#include "World/SFGameState.h"
#include "World/SFRegistry.h"
#include "World/SFShapes.h"

ASFProjectile::ASFProjectile()
{
	bReplicates = true;
	SetReplicateMovement(true);
	SetNetUpdateFrequency(30.f);

	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	RootComponent = Sphere;
	Sphere->InitSphereRadius(12.f);
	Sphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Sphere->SetCollisionObjectType(ECC_WorldDynamic);
	Sphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	Sphere->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Sphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Sphere->OnComponentHit.AddDynamic(this, &ASFProjectile::OnHit);

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->UpdatedComponent = Sphere;
	Movement->bRotationFollowsVelocity = false;
	Movement->bShouldBounce = true;
	Movement->Bounciness = 0.35f;
	Movement->Friction = 0.6f;
	// Velocities are given in world space. Unreal's default would turn them by the projectile's own rotation.
	Movement->bInitialVelocityInLocalSpace = false;
	Movement->InitialSpeed = 0.f;
	Movement->MaxSpeed = 6000.f;
}

void ASFProjectile::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASFProjectile, Payload);
}

bool ASFProjectile::PayloadFor(FName Gadget, ESFPayload& OutPayload)
{
	static const TMap<FName, ESFPayload> Payloads = {
		{ FName(TEXT("gad_frag")), ESFPayload::Frag }, { FName(TEXT("gad_shock")), ESFPayload::Shock }, { FName(TEXT("gad_smoke")), ESFPayload::Smoke },
		{ FName(TEXT("gad_fire")), ESFPayload::Fire }, { FName(TEXT("gad_decoy")), ESFPayload::Decoy }, { FName(TEXT("gad_ward")), ESFPayload::Ward }
	};
	const ESFPayload* Found = Payloads.Find(Gadget);
	OutPayload = Found ? *Found : ESFPayload::Frag;
	return Found != nullptr;
}

ASFProjectile* ASFProjectile::Launch(UWorld* World, ESFPayload InPayload, const FVector& From, const FVector& Velocity, APawn* Shooter, float InDamage, float InRadius)
{
	const FTransform Where(Velocity.Rotation(), From);
	ASFProjectile* Shot = World ? World->SpawnActorDeferred<ASFProjectile>(ASFProjectile::StaticClass(), Where, Shooter, Shooter, ESpawnActorCollisionHandlingMethod::AlwaysSpawn) : nullptr;
	if (!Shot)
	{
		return nullptr;
	}
	Shot->Payload = InPayload;
	Shot->Damage = InDamage;
	Shot->Radius = InRadius;
	Shot->Movement->Velocity = Velocity;
	Shot->Movement->ProjectileGravityScale = InPayload == ESFPayload::MachineBolt ? 0.f : InPayload == ESFPayload::Shell ? 0.55f : 1.f;
	Shot->Sphere->IgnoreActorWhenMoving(Shooter, true);
	Shot->FinishSpawning(Where);
	return Shot;
}

void ASFProjectile::BeginPlay()
{
	Super::BeginPlay();
	FLinearColor Color(0.2f, 0.25f, 0.2f);
	float Size = 20.f;
	switch (Payload)
	{
	case ESFPayload::Shock: Color = FLinearColor(0.3f, 0.65f, 1.f); break;
	case ESFPayload::Smoke: Color = FLinearColor(0.6f, 0.62f, 0.65f); break;
	case ESFPayload::Fire:
	case ESFPayload::WitchFire: Color = FLinearColor(1.f, 0.35f, 0.05f); break;
	case ESFPayload::Decoy: Color = FLinearColor(0.8f, 0.4f, 1.f); break;
	case ESFPayload::Ward: Color = FLinearColor(0.95f, 0.75f, 0.25f); break;
	case ESFPayload::MachineBolt: Color = FLinearColor(1.f, 0.05f, 0.2f); Size = 36.f; break;
	default: break;
	}
	SFShapes::Add(this, RootComponent, ESFShape::Sphere, FVector::ZeroVector, FVector(Size), Color);

	if (HasAuthority())
	{
		SetLifeSpan(12.f);
		if (HasFuse())
		{
			FTimerHandle Fuse;
			GetWorldTimerManager().SetTimer(Fuse, this, &ASFProjectile::GoOff, 1.7f, false);
		}
	}
}

void ASFProjectile::OnHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComponent, FVector NormalImpulse, const FHitResult& Hit)
{
	if (!HasAuthority() || HasFuse() || bGone)
	{
		return;
	}
	if (Payload == ESFPayload::MachineBolt)
	{
		if (const ASFDelver* Delver = Cast<ASFDelver>(OtherActor))
		{
			Delver->Health->Hurt(Damage, GetInstigator(), GetActorLocation());
		}
	}
	GoOff();
}

void ASFProjectile::GoOff()
{
	if (bGone)
	{
		return;
	}
	bGone = true;
	UWorld* World = GetWorld();
	USFRegistry* Registry = USFRegistry::Get(this);
	APawn* Shooter = GetInstigator();
	const FVector Spot = GetActorLocation();
	if (!World || !Registry)
	{
		Destroy();
		return;
	}

	// Anything that stays behind sits on the ground, not in mid-air.
	FVector Ground = Spot;
	FHitResult Below;
	if (World->LineTraceSingleByObjectType(Below, Spot + FVector(0.0, 0.0, 30.0), Spot - FVector(0.0, 0.0, 1500.0), FCollisionObjectQueryParams(ECC_WorldStatic)))
	{
		Ground = Below.ImpactPoint;
	}
	const float Yaw = Shooter ? static_cast<float>((Spot - Shooter->GetActorLocation()).Rotation().Yaw) : 0.f;

	switch (Payload)
	{
	case ESFPayload::Frag:
		Registry->Blast(Spot, 520.f, 130.f, Shooter, false, true);
		Registry->Noise(Spot, 6000.f);
		ASFGameState::PlayCue(this, ESFCue::Explosion, Spot, 420.f);
		break;
	case ESFPayload::Shock:
		Registry->Blast(Spot, 650.f, 25.f, Shooter, false, true, 5.f);
		Registry->Noise(Spot, 3500.f);
		ASFGameState::PlayCue(this, ESFCue::Shock, Spot, 600.f);
		break;
	case ESFPayload::Smoke:
		ASFField::Place(World, ESFFieldKind::Smoke, Ground, 0.f, 480.f, 11.f, 0.f, Shooter);
		ASFGameState::PlayCue(this, ESFCue::Smoke, Ground, 0.f);
		break;
	case ESFPayload::Fire:
	case ESFPayload::WitchFire:
	{
		const bool bWitch = Payload == ESFPayload::WitchFire;
		ASFField::Place(World, ESFFieldKind::Fire, Ground, 0.f, bWitch ? 420.f : 320.f, bWitch ? 9.f : 7.f, bWitch ? 42.f : 32.f, Shooter);
		ASFGameState::PlayCue(this, ESFCue::Fire, Ground, 300.f);
		break;
	}
	case ESFPayload::Decoy:
		ASFField::Place(World, ESFFieldKind::Decoy, Ground, 0.f, 3800.f, 9.f, 0.f, Shooter);
		break;
	case ESFPayload::Ward:
		ASFField::Place(World, ESFFieldKind::Barrier, Ground, Yaw, 210.f, 20.f, 0.f, Shooter);
		break;
	case ESFPayload::Shell:
		Registry->Blast(Spot, Radius, Damage, Shooter, false, true);
		Registry->Noise(Spot, 6500.f);
		ASFGameState::PlayCue(this, ESFCue::Explosion, Spot, Radius * 0.8f);
		break;
	case ESFPayload::MachineBolt:
		ASFGameState::PlayCue(this, ESFCue::Zap, Spot, 0.f);
		break;
	}
	Destroy();
}
