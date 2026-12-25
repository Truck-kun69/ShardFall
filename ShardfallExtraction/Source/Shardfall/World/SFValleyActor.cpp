#include "World/SFValleyActor.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Net/UnrealNetwork.h"
#include "World/SFShapes.h"

ASFValleyActor::ASFValleyActor()
{
	bReplicates = true;
	bAlwaysRelevant = true;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(RootComponent);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetRelativeRotation(FRotator(-34.f, 40.f, 0.f));
	Sun->SetAtmosphereSunLight(true);

	SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLight->SetupAttachment(RootComponent);
	SkyLight->SetMobility(EComponentMobility::Movable);
	SkyLight->bRealTimeCapture = true;

	Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosphere"));
	Atmosphere->SetupAttachment(RootComponent);

	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
	Fog->SetupAttachment(RootComponent);
}

void ASFValleyActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASFValleyActor, ValleySetup);
}

void ASFValleyActor::Setup(const FSFValleySetup& InSetup)
{
	ValleySetup = InSetup;
	Build();
}

void ASFValleyActor::OnRep_ValleySetup()
{
	Build();
}

void ASFValleyActor::Build()
{
	if (bBuilt)
	{
		return;
	}
	bBuilt = true;
	Plan = SFValley::Plan(ValleySetup.Seed, ValleySetup.Threat, ValleySetup.Condition, ValleySetup.MachineCountScale);

	int32 Crystals = 0;
	for (int32 Index = 0; Index < Plan.Blocks.Num(); ++Index)
	{
		const FSFBlock& Block = Plan.Blocks[Index];
		// The same name on every machine lets the network agree on which block someone is standing on.
		const FName BlockName(*FString::Printf(TEXT("Block_%d"), Index));
		UStaticMeshComponent* Component = SFShapes::Add(this, RootComponent, Block.Shape, Block.Location, Block.Size, Block.Color,
			Block.bSolid ? ESFCollision::Solid : ESFCollision::None, Block.Rotation, BlockName);
		Component->SetNetAddressable();

		// Every fourth spike lights up, which is one light per crystal.
		const bool bCrystal = Block.Shape == ESFShape::Cone && Block.Color.B > 0.9f;
		if (bCrystal && Crystals++ % 4 == 0 && Crystals < 160)
		{
			UPointLightComponent* Glow = NewObject<UPointLightComponent>(this);
			Glow->SetupAttachment(RootComponent);
			Glow->SetRelativeLocation(Block.Location + FVector(0.0, 0.0, Block.Size.Z * 0.5));
			Glow->SetCastShadows(false);
			Glow->SetLightColor(FLinearColor(0.35f, 0.75f, 1.f));
			Glow->SetIntensity(9000.f);
			Glow->SetAttenuationRadius(static_cast<float>(Block.Size.Z) * 2.2f);
			Glow->RegisterComponent();
		}
	}

	Sun->SetIntensity(7.f);
	Sun->SetLightColor(FLinearColor(1.f, 0.86f, 0.68f));
	Fog->SetFogDensity(0.012f);
	switch (ValleySetup.Condition)
	{
	case ESFCondition::FogBank:
		Sun->SetIntensity(3.f);
		Fog->SetFogDensity(0.16f);
		break;
	case ESFCondition::Nightfall:
		Sun->SetIntensity(0.12f);
		Sun->SetLightColor(FLinearColor(0.45f, 0.6f, 1.f));
		Fog->SetFogDensity(0.03f);
		break;
	case ESFCondition::Shardstorm:
		Sun->SetIntensity(4.f);
		Sun->SetLightColor(FLinearColor(0.55f, 0.8f, 1.f));
		Fog->SetFogDensity(0.035f);
		break;
	case ESFCondition::MalakorHunt:
		Sun->SetIntensity(3.5f);
		Sun->SetLightColor(FLinearColor(1.f, 0.3f, 0.2f));
		Sun->SetRelativeRotation(FRotator(-10.f, 40.f, 0.f));
		Fog->SetFogDensity(0.03f);
		break;
	default:
		break;
	}
}
