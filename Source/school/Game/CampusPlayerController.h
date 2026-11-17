// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "schoolPlayerController.h"
#include "CampusPlayerController.generated.h"

/**
 *  Concrete player controller for the C++-only room.
 *
 *  AschoolPlayerController owns the circuit input (E opens the bench panel, G grabs or
 *  places a part, Esc closes) and the circuit HUD, but it is abstract, so the engine could
 *  not spawn it: the room ran on the bare APlayerController and nothing was interactable.
 *  This subclass adds no behaviour of its own; it makes the existing input and HUD reachable.
 */
UCLASS()
class ACampusPlayerController : public AschoolPlayerController
{
	GENERATED_BODY()

public:
	ACampusPlayerController();

protected:
	virtual void BeginPlay() override;
};
