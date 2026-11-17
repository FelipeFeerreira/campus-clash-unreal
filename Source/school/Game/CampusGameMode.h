// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CampusGameMode.generated.h"

class ACircuitWorkbench;
class AStaticMeshActor;
class UCampusData;

/**
 *  Concrete entry point for the C++-only room.
 *
 *  There is no map, Blueprint or Content in this repository, so the room is built from
 *  /Engine primitives at InitGame time: a floor, four walls, a light and a PlayerStart.
 *  Everything else (circuit bench, calculus classroom) is added by later steps.
 */
UCLASS()
class ACampusGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACampusGameMode();

	/** Builds the room before the pawn is spawned (InitGame runs before BeginPlay). */
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;

	/** Room size in Unreal units (cm). 40 m x 40 m, walls 3 m high. */
	static constexpr float RoomHalfSize = 2000.f;
	static constexpr float WallHeight = 300.f;

	/** Design data (CSVs) loaded at InitGame; null tables mean the CSV was missing. */
	UPROPERTY()
	TObjectPtr<UCampusData> Data;

	UCampusData* GetData() const { return Data; }

	/** Circuit bench in the room; its parts come from the CSV catalog. Null if spawn failed. */
	UPROPERTY()
	TObjectPtr<ACircuitWorkbench> Workbench;

private:
	/** Spawns one cube from /Engine/BasicShapes, scaled in cm. */
	AStaticMeshActor* SpawnCube(const FVector& Location, const FVector& SizeCm);

	/** Self-test `-campuscircuit`: assembles 10 V + 9 ohm + bulb and runs the bench test. */
	void RunCircuitSelfTest();

	/** Self-test `-campusinput`: stands in front of the bench and presses E/G/Esc through the input stack. */
	void RunInputSelfTest();
};
