// Copyright Epic Games, Inc. All Rights Reserved.

#include "Game/CampusGameMode.h"

#include "Calculus/CalculusClassroom.h"
#include "Circuit/CircuitActors.h"
#include "Circuit/CircuitManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Game/CampusData.h"
#include "Game/CampusPlayerController.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "GameFramework/PlayerStart.h"
#include "InputCoreTypes.h"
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
	// AschoolPlayerController is abstract, so it could not be spawned at all: this concrete
	// subclass brings its circuit input (E/G/Esc) and circuit HUD into the room.
	PlayerControllerClass = ACampusPlayerController::StaticClass();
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
	if (World->SpawnActor<APlayerStart>(APlayerStart::StaticClass(), FVector(0.f, 0.f, 120.f), FRotator(0.f, 90.f, 0.f), StartParams))
	{
		++Spawned;
	}

	// Room layout: the pawn faces +Y, where the desk and the calculus classroom are.

	// Desk in front of the classroom, so the room has something to walk up to.
	if (SpawnCube(FVector(0.f, 1500.f, 45.f), FVector(320.f, 80.f, 90.f)))
	{
		++Spawned;
	}

	UE_LOG(Logschool, Log, TEXT("CAMPUS sala: %d atores montados (piso, 4 paredes, luz, PlayerStart) no mapa %s em %s"),
		Spawned, *MapName, *World->GetName());

	// Design data: the lesson and the circuit bench read these tables instead of imported assets.
	Data = NewObject<UCampusData>(this);
	Data->LoadFromProject();
	Data->LogSample();

	// Calculus lesson, fed straight from the CSV tables. InitGame runs before BeginPlay, so the
	// tables are already set when the classroom loads its content.
	FActorSpawnParameters ClassParams;
	ClassParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ACalculusClassroom* Classroom = World->SpawnActor<ACalculusClassroom>(ACalculusClassroom::StaticClass(), FVector(0.f, 1700.f, 0.f), FRotator(0.f, -90.f, 0.f), ClassParams))
	{
		Classroom->QuestionTable = Data->Questions;
		Classroom->BoardTable = Data->Boards;
		if (FParse::Param(FCommandLine::Get(), TEXT("campusinput")))
		{
			// The input self-test needs the bench, not the lesson: keep the classroom UI from
			// opening over the room and swallowing the E key.
			Classroom->StartDelay = 600.f;
		}
		UE_LOG(Logschool, Log, TEXT("CAMPUS aula: professor em (%.0f, %.0f), perguntas=%d quadros=%d"), Classroom->GetActorLocation().X, Classroom->GetActorLocation().Y,
			UCampusData::RowCount(Data->Questions), UCampusData::RowCount(Data->Boards));
	}
	else
	{
		UE_LOG(Logschool, Error, TEXT("CAMPUS aula: ACalculusClassroom nao nasceu"));
	}

	// Circuit bench on the left, across from the desk, with its parts taken from the CSV catalog
	// instead of the built-in fallback. Its front (label and loose parts) faces -Y, the door side.
	FActorSpawnParameters BenchParams;
	BenchParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ACircuitWorkbench* Bench = World->SpawnActor<ACircuitWorkbench>(ACircuitWorkbench::StaticClass(), FVector(-700.f, 900.f, 0.f), FRotator::ZeroRotator, BenchParams))
	{
		Workbench = Bench;
		Bench->ComponentCatalog = Data->Components;
		UE_LOG(Logschool, Log, TEXT("CAMPUS bancada: em (%.0f, %.0f), catalogo=%d pecas"),
			Bench->GetActorLocation().X, Bench->GetActorLocation().Y, UCampusData::RowCount(Data->Components));
	}
	else
	{
		UE_LOG(Logschool, Error, TEXT("CAMPUS bancada: ACircuitWorkbench nao nasceu"));
	}

	if (FParse::Param(FCommandLine::Get(), TEXT("campuscircuit")))
	{
		FTimerHandle CircuitTimer;
		World->GetTimerManager().SetTimer(CircuitTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			RunCircuitSelfTest();
		}), 1.f, false);
	}
	// Self-test: `-campusinput` presses E, then Esc, through the real input stack, to prove the
	// concrete player controller reaches the bench without a human at the keyboard.
	if (FParse::Param(FCommandLine::Get(), TEXT("campusinput")))
	{
		FTimerHandle InputTimer;
		World->GetTimerManager().SetTimer(InputTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			RunInputSelfTest();
		}), 2.f, false);
	}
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

void ACampusGameMode::RunCircuitSelfTest()
{
	ACircuitWorkbench* Bench = Workbench;
	if (!Bench)
	{
		for (TActorIterator<ACircuitWorkbench> It(GetWorld()); It; ++It)
		{
			Bench = *It;
			break;
		}
	}

	if (!Bench || !Bench->Circuit)
	{
		UE_LOG(Logschool, Error, TEXT("CAMPUS circuito teste: bancada ausente"));
		return;
	}

	Bench->InitializeLesson();

	AComponentBox* Source = nullptr;
	AComponentBox* Resistor = nullptr;
	AComponentBox* Bulb = nullptr;
	for (AComponentBox* Part : Bench->Components)
	{
		if (!Part)
		{
			continue;
		}
		if (Part->Data.Type == ECircuitPartType::PowerSource && !Source) Source = Part;
		if (Part->Data.Type == ECircuitPartType::Resistor && Part->Data.Resistance == 9.f) Resistor = Part;
		if (Part->Data.Type == ECircuitPartType::Bulb && !Bulb) Bulb = Part;
	}

	UE_LOG(Logschool, Log, TEXT("CAMPUS circuito teste: pecas=%d fonte=%s resistor=%s lampada=%s"),
		Bench->Components.Num(), Source ? TEXT("sim") : TEXT("nao"), Resistor ? TEXT("sim") : TEXT("nao"), Bulb ? TEXT("sim") : TEXT("nao"));

	const bool bPlaced = Bench->AddComponentToSlot(Source, TEXT("Source"))
		&& Bench->AddComponentToSlot(Resistor, TEXT("Resistor"))
		&& Bench->AddComponentToSlot(Bulb, TEXT("Bulb"));
	if (!bPlaced)
	{
		UE_LOG(Logschool, Error, TEXT("CAMPUS circuito teste: nao encaixou as 3 pecas"));
		return;
	}

	Bench->RunTest();
	const FCircuitResult& Result = Bench->Circuit->LastResult;
	UE_LOG(Logschool, Log, TEXT("CAMPUS circuito teste: V=%.2f R=%.2f I=%.3f nota=%.0f fase=%d aprovado=%s"),
		Result.Voltage, Result.Resistance, Result.Current, Result.Grade, int32(Bench->Circuit->Phase),
		Result.bPassed ? TEXT("sim") : TEXT("nao"));

	// Put the pawn in front of the bench so `-campusroomshot` photographs the assembled circuit
	// instead of the empty room wall.
	APlayerController* Controller = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (Controller && Controller->GetPawn())
	{
		Controller->GetPawn()->SetActorLocation(Bench->GetActorLocation() - FVector(0.f, 480.f, -60.f));
		Controller->SetControlRotation(FRotator(-16.f, 90.f, 0.f));
	}
}

void ACampusGameMode::RunInputSelfTest()
{
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	ACircuitWorkbench* Bench = Workbench;
	if (!PC || !Bench)
	{
		UE_LOG(Logschool, Error, TEXT("CAMPUS entrada teste: sem PlayerController ou bancada"));
		return;
	}

	UE_LOG(Logschool, Log, TEXT("CAMPUS entrada teste: controller=%s pawn=%s"), *PC->GetClass()->GetName(),
		PC->GetPawn() ? *PC->GetPawn()->GetClass()->GetName() : TEXT("nenhum"));

	// Two metres in front of the bench, looking at it; the interaction radius is 2,9 m.
	if (APawn* PawnActor = PC->GetPawn())
	{
		PawnActor->SetActorLocation(Bench->GetActorLocation() - FVector(0.f, 200.f, -60.f));
		PC->SetControlRotation(FRotator(-10.f, 90.f, 0.f));
	}

	// Real key events, so the test covers the binding in AschoolPlayerController and not just the call.
	// The press is handled on the next tick of the input stack, so the state is read back a second later.
	PC->InputKey(FInputKeyParams(EKeys::E, IE_Pressed, 1.0, false));

	FTimerHandle OpenedTimer;
	World->GetTimerManager().SetTimer(OpenedTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		UWorld* TimerWorld = GetWorld();
		APlayerController* TimerPC = TimerWorld ? TimerWorld->GetFirstPlayerController() : nullptr;
		if (!TimerPC)
		{
			UE_LOG(Logschool, Error, TEXT("CAMPUS entrada teste: sem PlayerController depois do E"));
			return;
		}
		UE_LOG(Logschool, Log, TEXT("CAMPUS entrada teste: depois do E cursor=%s movimento_ignorado=%s"),
			TimerPC->bShowMouseCursor ? TEXT("sim") : TEXT("nao"),
			TimerPC->IsMoveInputIgnored() ? TEXT("sim") : TEXT("nao"));

		// The panel stays open for ten seconds so the window can be photographed, then Esc closes it.
		FTimerHandle CloseTimer;
		TimerWorld->GetTimerManager().SetTimer(CloseTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			UWorld* CloseWorld = GetWorld();
			APlayerController* ClosePC = CloseWorld ? CloseWorld->GetFirstPlayerController() : nullptr;
			if (!ClosePC)
			{
				UE_LOG(Logschool, Error, TEXT("CAMPUS entrada teste: sem PlayerController ao fechar"));
				return;
			}
			ClosePC->InputKey(FInputKeyParams(EKeys::Escape, IE_Pressed, 1.0, false));

			FTimerHandle ClosedTimer;
			CloseWorld->GetTimerManager().SetTimer(ClosedTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				UWorld* ClosedWorld = GetWorld();
				APlayerController* ClosedPC = ClosedWorld ? ClosedWorld->GetFirstPlayerController() : nullptr;
				if (!ClosedPC)
				{
					UE_LOG(Logschool, Error, TEXT("CAMPUS entrada teste: sem PlayerController depois do Esc"));
					return;
				}
				UE_LOG(Logschool, Log, TEXT("CAMPUS entrada teste: depois do Esc cursor=%s movimento_ignorado=%s"),
					ClosedPC->bShowMouseCursor ? TEXT("sim") : TEXT("nao"),
					ClosedPC->IsMoveInputIgnored() ? TEXT("sim") : TEXT("nao"));
			}), 1.f, false);
		}), 10.f, false);
	}), 1.f, false);
}
