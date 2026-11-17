// Copyright Epic Games, Inc. All Rights Reserved.

#include "Game/CampusPlayerController.h"

#include "GameFramework/Pawn.h"
#include "school.h"

ACampusPlayerController::ACampusPlayerController()
{
	// The room is played with the keyboard and the mouse stays free for the bench panel.
	bShowMouseCursor = false;
}

void ACampusPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// One line so a `-game` log shows which controller and pawn the room actually got.
	UE_LOG(Logschool, Log, TEXT("CAMPUS jogador: controller=%s pawn=%s"), *GetClass()->GetName(),
		GetPawn() ? *GetPawn()->GetClass()->GetName() : TEXT("nenhum"));
}
