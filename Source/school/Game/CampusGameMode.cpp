// Copyright Epic Games, Inc. All Rights Reserved.

#include "Game/CampusGameMode.h"

#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Game/CampusData.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#include "school.h"

namespace
{
	const TCHAR* CubePath = TEXT("/Engine/BasicShapes/Cube.Cube");
	constexpr float CubeSizeCm = 100.f;
}

ACampusGameMode::ACampusGameMode()
{
	// AGameModeBase already defaults to ADefaultPawn and APlayerController, which are the only
	// concrete classes that exist here: AschoolCharacter and AschoolPlayerController are abstract.
	PrimaryActorTick.bCanEverTick = false;
}

AStaticMeshActor* ACampusGameMode::SpawnCube(const FVector& Location, const FVector& SizeCm)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, CubePath);
	if (!Cube)
	{
		UE_LOG(Logschool, Error, TEXT("CAMPUS sala: nao carregou %s"), CubePath);
		return nullptr;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Location, FRotator::ZeroRotator, Params);
	if (!Actor)
	{
		return nullptr;
	}

	UStaticMeshComponent* Mesh = Actor->GetStaticMeshComponent();
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetStaticMesh(Cube);
	Actor->SetActorScale3D(SizeCm / CubeSizeCm);
	return Actor;
}

void ACampusGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	UWorld* World = GetWorld();
	if (!World)
	{
		UE_LOG(Logschool, Error, TEXT("CAMPUS sala: sem mundo em InitGame"));
		return;
	}

	int32 Spawned = 0;

	// Floor: 40 m x 40 m, 50 cm thick, top face at Z = 0.
	if (SpawnCube(FVector(0.f, 0.f, -25.f), FVector(RoomHalfSize * 2.f, RoomHalfSize * 2.f, 50.f)))
	{
		++Spawned;
	}

	// Four walls, 3 m high and 50 cm thick, standing on the floor edge.
	const FVector WallLong(RoomHalfSize * 2.f, 50.f, WallHeight);
	const FVector WallSide(50.f, RoomHalfSize * 2.f, WallHeight);
	const FVector WallZ(0.f, 0.f, WallHeight * 0.5f);
	const FVector Walls[] = {
		WallZ + FVector(RoomHalfSize, 0.f, 0.f),
		WallZ - FVector(RoomHalfSize, 0.f, 0.f),
		WallZ + FVector(0.f, RoomHalfSize, 0.f),
		WallZ - FVector(0.f, RoomHalfSize, 0.f)
	};
	const FVector Sizes[] = { WallSide, WallSide, WallLong, WallLong };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Walls); ++Index)
	{
		if (SpawnCube(Walls[Index], Sizes[Index]))
		{
			++Spawned;
		}
	}

	// One movable directional light: static lights would need a baked lighting build, and there is no map to bake.
	FActorSpawnParameters LightParams;
	LightParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ADirectionalLight* Light = World->SpawnActor<ADirectionalLight>(ADirectionalLight::StaticClass(), FVector(0.f, 0.f, 600.f), FRotator(-50.f, 35.f, 0.f), LightParams))
	{
		if (ULightComponent* LightComponent = Light->GetLightComponent())
		{
			LightComponent->SetMobility(EComponentMobility::Movable);
			LightComponent->SetIntensity(6.f);
		}
		++Spawned;
	}

	// Spawn point above the floor centre; the pawn itself is spawned by the engine after InitGame.
	FActorSpawnParameters StartParams;
	StartParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (World->SpawnActor<APlayerStart>(APlayerStart::StaticClass(), FVector(0.f, 0.f, 120.f), FRotator(0.f, -90.f, 0.f), StartParams))
	{
		++Spawned;
	}

	UE_LOG(Logschool, Log, TEXT("CAMPUS sala: %d atores montados (piso, 4 paredes, luz, PlayerStart) no mapa %s em %s"),
		Spawned, *MapName, *World->GetName());

	// Design data: the lesson and the circuit bench read these tables instead of imported assets.
	Data = NewObject<UCampusData>(this);
	Data->LoadFromProject();
	Data->LogSample();

	// Self-test: `-campusroomshot` asks the engine for a screenshot six seconds in, once the viewport exists.
	// PrintWindow/CopyFromScreen on this GPU window returns black, so the engine takes the picture itself.
	if (FParse::Param(FCommandLine::Get(), TEXT("campusroomshot")))
	{
		FTimerHandle ShotTimer;
		World->GetTimerManager().SetTimer(ShotTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			UWorld* TimerWorld = GetWorld();
			APlayerController* Controller = TimerWorld ? TimerWorld->GetFirstPlayerController() : nullptr;
			if (!Controller)
			{
				UE_LOG(Logschool, Error, TEXT("CAMPUS sala: print sem PlayerController"));
				return;
			}
			Controller->ConsoleCommand(TEXT("HighResShot 1280x720"), false);
			UE_LOG(Logschool, Log, TEXT("CAMPUS sala: print HighResShot 1280x720 pedido em %s"), *TimerWorld->GetName());
		}), 6.f, false);
	}
}
