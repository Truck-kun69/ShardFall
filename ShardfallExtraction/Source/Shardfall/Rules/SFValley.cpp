#include "Rules/SFValley.h"

#include "Rules/SFRules.h"

namespace SFValley
{
	namespace
	{
		const FLinearColor Stone(0.24f, 0.23f, 0.22f);
		const FLinearColor Plaster(0.46f, 0.41f, 0.34f);
		const FLinearColor Slate(0.13f, 0.16f, 0.20f);
		const FLinearColor Rust(0.36f, 0.15f, 0.07f);
		const FLinearColor Bark(0.12f, 0.08f, 0.05f);
		const FLinearColor Pine(0.06f, 0.16f, 0.10f);
		const FLinearColor Shard(0.35f, 0.75f, 1.0f);
		const FLinearColor Earth(0.14f, 0.13f, 0.09f);

		struct FBuilder
		{
			FSFValleyPlan& Out;
			FRandomStream& Random;
			FVector Origin = FVector::ZeroVector;
			float Yaw = 0.f;

			FVector At(float X, float Y, float Z = 0.f) const
			{
				return Origin + FRotator(0.f, Yaw, 0.f).RotateVector(FVector(X, Y, Z));
			}

			/** Z is the bottom of the block. */
			void Block(ESFShape Shape, float X, float Y, float Z, FVector Size, const FLinearColor& Color, FRotator Tilt = FRotator::ZeroRotator, bool bSolid = true)
			{
				FSFBlock New;
				New.Shape = Shape;
				New.Location = At(X, Y, Z + static_cast<float>(Size.Z) * 0.5f);
				New.Rotation = FRotator(Tilt.Pitch, Tilt.Yaw + Yaw, Tilt.Roll);
				New.Size = Size;
				New.Color = Color;
				New.bSolid = bSolid;
				Out.Blocks.Add(New);
			}

			void Container(float X, float Y, float LocalYaw, ESFLootTable Table)
			{
				FSFContainerSpot Spot;
				Spot.Location = At(X, Y);
				Spot.Yaw = Yaw + LocalYaw;
				Spot.Table = Table;
				Out.Containers.Add(Spot);
			}

			/** Four walls, a door gap facing +X and a roof. */
			void House(float X, float Y, float Width, float Depth, float Height, const FLinearColor& Wall, ESFLootTable A, ESFLootTable B)
			{
				constexpr float Thick = 25.f;
				constexpr float Door = 190.f;
				const float Side = (Depth - Door) * 0.5f;
				Block(ESFShape::Cube, X - Width * 0.5f, Y, 0.f, FVector(Thick, Depth, Height), Wall);
				Block(ESFShape::Cube, X, Y - Depth * 0.5f, 0.f, FVector(Width, Thick, Height), Wall);
				// The right wall has a window you can shoot and climb through.
				Block(ESFShape::Cube, X, Y + Depth * 0.5f, 0.f, FVector(Width, Thick, 100.f), Wall);
				Block(ESFShape::Cube, X, Y + Depth * 0.5f, 240.f, FVector(Width, Thick, Height - 240.f), Wall);
				Block(ESFShape::Cube, X + Width * 0.5f, Y - (Door + Side) * 0.5f, 0.f, FVector(Thick, Side, Height), Wall);
				Block(ESFShape::Cube, X + Width * 0.5f, Y + (Door + Side) * 0.5f, 0.f, FVector(Thick, Side, Height), Wall);
				Block(ESFShape::Cube, X + Width * 0.5f, Y, 250.f, FVector(Thick, Door, Height - 250.f), Wall);
				Block(ESFShape::Cube, X, Y, Height, FVector(Width + 80.f, Depth + 80.f, 30.f), Slate);
				Container(X - Width * 0.5f + 90.f, Y - Depth * 0.5f + 130.f, 0.f, A);
				if (Random.FRand() < 0.7f)
				{
					Container(X - Width * 0.5f + 90.f, Y + Depth * 0.5f - 130.f, 0.f, B);
				}
			}

			void Crystal(float X, float Y, float Scale, const FLinearColor& Color)
			{
				for (int32 Index = 0; Index < 4; ++Index)
				{
					const float Angle = Index * 90.f + Random.FRandRange(-25.f, 25.f);
					const FVector Offset = FRotator(0.f, Angle, 0.f).RotateVector(FVector(60.0 * Scale, 0.0, 0.0));
					Block(ESFShape::Cone, X + static_cast<float>(Offset.X), Y + static_cast<float>(Offset.Y), -30.f,
						FVector(90.f, 90.f, Random.FRandRange(260.f, 520.f)) * Scale, Color, FRotator(Random.FRandRange(-28.f, 28.f), Angle, 0.f));
				}
			}
		};

		void BuildCrater(FBuilder& B)
		{
			for (int32 Index = 0; Index < 14; ++Index)
			{
				const float Angle = FMath::DegreesToRadians(Index * 360.f / 14.f);
				// Leave gaps so you can walk in from four sides.
				if (Index % 4 != 0)
				{
					B.Block(ESFShape::Cube, FMath::Cos(Angle) * 1700.f, FMath::Sin(Angle) * 1700.f, -80.f,
						FVector(420.f, 620.f, B.Random.FRandRange(260.f, 520.f)), Stone, FRotator(B.Random.FRandRange(-14.f, 14.f), Index * 360.f / 14.f, 0.f));
				}
			}
			B.Crystal(0.f, 0.f, 3.f, Shard);
			for (int32 Index = 0; Index < 7; ++Index)
			{
				const float Angle = FMath::DegreesToRadians(Index * 51.f + 12.f);
				const float X = FMath::Cos(Angle) * 1050.f;
				const float Y = FMath::Sin(Angle) * 1050.f;
				B.Crystal(X, Y, 0.8f, Shard);
				B.Container(X * 0.72f, Y * 0.72f, Index * 51.f, Index % 3 == 0 ? ESFLootTable::Arsenal : ESFLootTable::Crystal);
			}
		}

		void BuildTown(FBuilder& B)
		{
			for (int32 Row = 0; Row < 2; ++Row)
			{
				for (int32 Column = 0; Column < 3; ++Column)
				{
					const float Y = (Column - 1) * 1050.f;
					const float Height = 340.f + 60.f * B.Random.RandRange(0, 2);
					const float Turn = Row == 0 ? 0.f : 180.f;
					FBuilder House{ B.Out, B.Random, B.At(Row == 0 ? -850.f : 850.f, Y), B.Yaw + Turn };
					House.House(0.f, 0.f, 800.f, 720.f, Height, Plaster, ESFLootTable::Household,
						Column == 1 ? ESFLootTable::Medical : ESFLootTable::Household);
				}
			}
			B.Block(ESFShape::Cylinder, 0.f, 0.f, 0.f, FVector(260.f, 260.f, 95.f), Stone);
			B.Container(0.f, 260.f, 90.f, ESFLootTable::Household);
			B.Block(ESFShape::Cube, 0.f, -650.f, 0.f, FVector(420.f, 190.f, 130.f), Rust, FRotator(0.f, 24.f, 0.f));
			B.Block(ESFShape::Cube, 60.f, 700.f, 0.f, FVector(190.f, 400.f, 110.f), Rust, FRotator(0.f, 12.f, 0.f));
		}

		void BuildKilns(FBuilder& B)
		{
			B.House(0.f, 0.f, 1700.f, 1300.f, 620.f, Rust, ESFLootTable::Industrial, ESFLootTable::Arsenal);
			for (int32 Index = 0; Index < 3; ++Index)
			{
				B.Block(ESFShape::Cylinder, -1350.f, (Index - 1) * 560.f, 0.f, FVector(360.f, 360.f, 1150.f + 160.f * Index), Rust);
				B.Container(-1040.f, (Index - 1) * 560.f, 180.f, ESFLootTable::Industrial);
			}
			for (int32 Index = 0; Index < 9; ++Index)
			{
				const float X = 1150.f + 230.f * (Index % 3);
				const float Y = -760.f + 700.f * (Index / 3);
				B.Block(ESFShape::Cube, X, Y, 0.f, FVector(170.f, 170.f, 150.f + 110.f * B.Random.RandRange(0, 1)), Bark, FRotator(0.f, B.Random.FRandRange(-12.f, 12.f), 0.f));
			}
			B.Container(1380.f, -410.f, 90.f, ESFLootTable::Industrial);
			B.Container(1380.f, 290.f, 90.f, ESFLootTable::Arsenal);
		}

		void BuildObservatory(FBuilder& B)
		{
			// A stepped mound with a ramp, a ring of pillars and a dome.
			B.Block(ESFShape::Cylinder, 0.f, 0.f, 0.f, FVector(2200.f, 2200.f, 40.f), Stone);
			for (int32 Index = 0; Index < 10; ++Index)
			{
				const float Angle = FMath::DegreesToRadians(Index * 36.f + 18.f);
				B.Block(ESFShape::Cylinder, FMath::Cos(Angle) * 900.f, FMath::Sin(Angle) * 900.f, 40.f, FVector(120.f, 120.f, 560.f), Plaster);
			}
			B.Block(ESFShape::Cylinder, 0.f, 0.f, 600.f, FVector(2050.f, 2050.f, 40.f), Slate);
			B.Block(ESFShape::Sphere, 0.f, 0.f, 420.f, FVector(1300.f, 1300.f, 900.f), Slate);
			B.Block(ESFShape::Cylinder, 0.f, 0.f, 40.f, FVector(300.f, 300.f, 220.f), Rust);
			B.Container(280.f, 0.f, 0.f, ESFLootTable::Household);
			B.Container(-280.f, 0.f, 180.f, ESFLootTable::Crystal);
			B.Container(0.f, 420.f, 90.f, ESFLootTable::Medical);
		}

		void BuildChapel(FBuilder& B)
		{
			for (int32 Side = -1; Side <= 1; Side += 2)
			{
				for (int32 Index = 0; Index < 5; ++Index)
				{
					// Broken walls: every other section is low enough to vault.
					const float Height = Index % 2 == 0 ? 640.f : 110.f;
					B.Block(ESFShape::Cube, -900.f + 450.f * Index, Side * 520.f, 0.f, FVector(440.f, 45.f, Height), Stone);
				}
			}
			B.Block(ESFShape::Cube, -1130.f, 0.f, 0.f, FVector(45.f, 1080.f, 900.f), Stone);
			B.Block(ESFShape::Cube, -950.f, 0.f, 0.f, FVector(180.f, 320.f, 100.f), Plaster);
			for (int32 Row = 0; Row < 4; ++Row)
			{
				B.Block(ESFShape::Cube, -550.f + 330.f * Row, -210.f, 0.f, FVector(60.f, 260.f, 80.f), Bark);
				B.Block(ESFShape::Cube, -550.f + 330.f * Row, 210.f, 0.f, FVector(60.f, 260.f, 80.f), Bark);
			}
			B.Container(-930.f, -330.f, 0.f, ESFLootTable::Household);
			B.Container(-930.f, 330.f, 0.f, ESFLootTable::Arsenal);
			B.Container(760.f, 0.f, 180.f, ESFLootTable::Medical);
		}

		void BuildCamp(FBuilder& B)
		{
			for (int32 Index = 0; Index < 4; ++Index)
			{
				const float Angle = FMath::DegreesToRadians(Index * 90.f + 45.f);
				const float X = FMath::Cos(Angle) * 700.f;
				const float Y = FMath::Sin(Angle) * 700.f;
				B.Block(ESFShape::Cone, X, Y, 0.f, FVector(420.f, 420.f, 330.f), Plaster);
				B.Container(X * 0.55f, Y * 0.55f, Index * 90.f + 45.f, Index % 2 == 0 ? ESFLootTable::Arsenal : ESFLootTable::Medical);
			}
			for (int32 Index = 0; Index < 8; ++Index)
			{
				const float Angle = FMath::DegreesToRadians(Index * 45.f);
				B.Block(ESFShape::Cube, FMath::Cos(Angle) * 1300.f, FMath::Sin(Angle) * 1300.f, 0.f, FVector(60.f, 480.f, 115.f), Bark, FRotator(0.f, Index * 45.f, 0.f));
			}
		}

		/** Circles that scattered scenery must keep out of. */
		struct FKeepClear
		{
			FVector Location;
			float Radius;
		};

		bool IsClear(const TArray<FKeepClear>& Circles, const FVector& Location, float Radius)
		{
			for (const FKeepClear& Circle : Circles)
			{
				if (FVector::Dist2D(Circle.Location, Location) < Circle.Radius + Radius)
				{
					return false;
				}
			}
			return true;
		}

		FVector OnRing(float Degrees, float Radius)
		{
			const float Angle = FMath::DegreesToRadians(Degrees);
			return FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 0.f);
		}
	}

	FSFValleyPlan Plan(int32 Seed, ESFThreat Threat, ESFCondition Condition, float MachineCountScale)
	{
		FSFValleyPlan Result;
		FRandomStream Random(Seed);
		FBuilder Builder{ Result, Random };

		// Ground, with its top at zero, and the cliffs around it.
		Builder.Block(ESFShape::Cube, 0.f, 0.f, -200.f, FVector(HalfSize * 2.f + 3000.f, HalfSize * 2.f + 3000.f, 200.f), Earth);
		for (int32 Side = 0; Side < 4; ++Side)
		{
			for (int32 Index = 0; Index < 9; ++Index)
			{
				const FVector Local(HalfSize + 500.f, -HalfSize + Index * (HalfSize / 4.f), 0.f);
				const FVector Spot = FRotator(0.f, Side * 90.f, 0.f).RotateVector(Local);
				Builder.Block(ESFShape::Cube, static_cast<float>(Spot.X), static_cast<float>(Spot.Y), -100.f,
					FVector(1100.f, 3300.f, Random.FRandRange(1300.f, 2600.f)), Stone, FRotator(0.f, Side * 90.f, 0.f));
			}
		}

		// Six places on a ring around the crater, in a different order each time.
		using FBuildSite = void (*)(FBuilder&);
		struct FSiteKind { const TCHAR* Name; FBuildSite Build; };
		TArray<FSiteKind> Kinds = {
			{ TEXT("Millrace"), &BuildTown }, { TEXT("The Kilns"), &BuildKilns }, { TEXT("Star House"), &BuildObservatory },
			{ TEXT("Hollow Chapel"), &BuildChapel }, { TEXT("Last Camp"), &BuildCamp }, { TEXT("Upper Millrace"), &BuildTown }
		};
		for (int32 Index = Kinds.Num() - 1; Index > 0; --Index)
		{
			Kinds.Swap(Index, Random.RandRange(0, Index));
		}

		const float RingTurn = Random.FRandRange(0.f, 360.f);
		TArray<FKeepClear> Clear;
		const auto AddSite = [&](const TCHAR* Name, const FVector& Location, FBuildSite Build)
		{
			FSFSite Site;
			Site.Name = Name;
			Site.Location = Location;
			Site.Radius = 1900.f;
			Result.Sites.Add(Site);
			Clear.Add({ Location, 2100.f });
			Builder.Origin = Location;
			Builder.Yaw = Random.RandRange(0, 7) * 45.f;
			Build(Builder);
			Builder.Origin = FVector::ZeroVector;
			Builder.Yaw = 0.f;
		};
		AddSite(TEXT("The Crater"), FVector::ZeroVector, &BuildCrater);
		for (int32 Index = 0; Index < Kinds.Num(); ++Index)
		{
			const float Angle = RingTurn + Index * 60.f + Random.FRandRange(-5.f, 5.f);
			AddSite(Kinds[Index].Name, OnRing(Angle, Random.FRandRange(6300.f, 6900.f)), Kinds[Index].Build);
		}

		// Gates and the start sit on an outer ring, between the places.
		const float GateTurn = RingTurn + 30.f;
		const auto AddGate = [&](float Degrees, ESFGateKind Kind)
		{
			FSFGateSpot Gate;
			Gate.Location = OnRing(Degrees, 10300.f);
			Gate.Kind = Kind;
			Result.Gates.Add(Gate);
			Clear.Add({ Gate.Location, 900.f });
		};
		AddGate(GateTurn + 120.f, ESFGateKind::Sanctuary);
		AddGate(GateTurn + 240.f, ESFGateKind::Sanctuary);
		AddGate(GateTurn + 180.f, ESFGateKind::Rift);

		const FVector StartCentre = OnRing(GateTurn, 10300.f);
		for (int32 Index = 0; Index < 4; ++Index)
		{
			Result.Starts.Add(StartCentre + OnRing(Index * 90.f, 180.f));
		}
		Clear.Add({ StartCentre, 700.f });

		// Trees, rocks and stray crystals.
		for (int32 Try = 0; Try < 520; ++Try)
		{
			const FVector Spot(Random.FRandRange(-HalfSize + 600.f, HalfSize - 600.f), Random.FRandRange(-HalfSize + 600.f, HalfSize - 600.f), 0.f);
			const float Pick = Random.FRand();
			const float Size = Random.FRandRange(0.8f, 1.7f);
			if (!IsClear(Clear, Spot, 150.f))
			{
				continue;
			}
			const float X = static_cast<float>(Spot.X);
			const float Y = static_cast<float>(Spot.Y);
			if (Pick < 0.6f)
			{
				Builder.Block(ESFShape::Cylinder, X, Y, -20.f, FVector(45.f, 45.f, 260.f) * Size, Bark);
				Builder.Block(ESFShape::Cone, X, Y, 160.f * Size, FVector(330.f, 330.f, 520.f) * Size, Pine, FRotator::ZeroRotator, false);
				Clear.Add({ Spot, 90.f * Size });
			}
			else if (Pick < 0.93f)
			{
				Builder.Block(ESFShape::Cube, X, Y, -60.f, FVector(300.f, 220.f, 260.f) * Size, Stone,
					FRotator(Random.FRandRange(-16.f, 16.f), Random.FRandRange(0.f, 360.f), Random.FRandRange(-12.f, 12.f)));
				Clear.Add({ Spot, 190.f * Size });
			}
			else
			{
				Builder.Crystal(X, Y, 0.6f * Size, Shard);
				Clear.Add({ Spot, 150.f * Size });
				const FVector Beside = Spot + FVector(260.0 * Size, 0.0, 0.0);
				if (Random.FRand() < 0.5f && IsClear(Clear, Beside, 60.f))
				{
					Builder.Container(static_cast<float>(Beside.X), static_cast<float>(Beside.Y), 0.f, ESFLootTable::Crystal);
					Clear.Add({ Beside, 110.f });
				}
			}
		}

		// Machines. Nothing spawns near the start.
		const auto AddMachine = [&](ESFMachineKind Kind, const FVector& Location)
		{
			FSFMachineSpot Spot;
			Spot.Kind = Kind;
			Spot.Location = Location;
			Result.Machines.Add(Spot);
		};
		const int32 Wanted = FMath::Clamp(FMath::RoundToInt(SFRules::ThreatMachineCount(Threat) * MachineCountScale), 0, 120);
		for (int32 Try = 0; Try < 4000 && Result.Machines.Num() < Wanted; ++Try)
		{
			// Two thirds guard a place; the rest wander the open ground.
			const FSFSite& Site = Result.Sites[Random.RandRange(0, Result.Sites.Num() - 1)];
			const FVector Spot = Random.FRand() < 0.66f
				? Site.Location + OnRing(Random.FRandRange(0.f, 360.f), Random.FRandRange(2050.f, 2500.f))
				: FVector(Random.FRandRange(-10500.f, 10500.f), Random.FRandRange(-10500.f, 10500.f), 0.f);
			if (FMath::Max(FMath::Abs(Spot.X), FMath::Abs(Spot.Y)) > HalfSize - 700.f
				|| FVector::Dist2D(Spot, StartCentre) < 3800.f)
			{
				continue;
			}
			bool bBlocked = false;
			for (const FSFBlock& Block : Result.Blocks)
			{
				const float Reach = 0.6f * static_cast<float>(FMath::Max(Block.Size.X, Block.Size.Y)) + 120.f;
				if (Block.bSolid && Block.Size.X < 5000.f && FVector::Dist2D(Block.Location, Spot) < Reach)
				{
					bBlocked = true;
					break;
				}
			}
			if (bBlocked)
			{
				continue;
			}
			const float Pick = Random.FRand();
			AddMachine(Pick < 0.38f ? ESFMachineKind::Skitter : Pick < 0.58f ? ESFMachineKind::Cinderling : Pick < 0.76f ? ESFMachineKind::Lantern
				: Pick < 0.90f ? ESFMachineKind::Spindle : ESFMachineKind::Mender, Spot);
		}

		// The Colossus paces the open ring between the crater and the outer places.
		AddMachine(ESFMachineKind::Colossus, OnRing(GateTurn + 180.f, 3300.f));
		if (Threat == ESFThreat::Nightmare)
		{
			AddMachine(ESFMachineKind::Colossus, OnRing(GateTurn + 60.f, 3300.f));
		}
		if (Condition == ESFCondition::MalakorHunt)
		{
			AddMachine(ESFMachineKind::Malakor, OnRing(GateTurn + 120.f, 3300.f));
		}
		return Result;
	}
}
