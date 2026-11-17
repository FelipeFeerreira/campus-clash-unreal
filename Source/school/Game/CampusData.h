// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "UObject/Object.h"
#include "CampusData.generated.h"

class UDataTable;

/** One row of Lessons.csv: what a class rewards and which unlock it grants. */
USTRUCT(BlueprintType)
struct SCHOOL_API FLessonRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Course;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 PassingScore = 60;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 ReputationReward = 0;
	/** "None", "Math" or "Engineering": which optional point pool the lesson feeds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName PointType;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 PointReward = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName UnlockID;
};

/** One row of Access.csv: the reputation and prerequisites a campus area needs. */
USTRUCT(BlueprintType)
struct SCHOOL_API FCampusAccessRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 MinimumReputation = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName RequiredQuest;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName RequiredUnlock;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName RequiredPuzzle;
};

/**
 *  Loads the design CSVs into runtime DataTables.
 *
 *  The repository has no Content and no imported DataTable assets, so the tables are
 *  built here from DesignData/CampusClash/*.csv with a small parser (quoted cells,
 *  CRLF, UTF-8) instead of the editor-only CSV importer. That keeps it working in a
 *  packaged build, as long as the CSVs are shipped next to the executable.
 */
UCLASS()
class SCHOOL_API UCampusData : public UObject
{
	GENERATED_BODY()

public:
	/** Loads every known CSV from ProjectDir/RelativeDirectory. Returns how many tables loaded. */
	int32 LoadFromProject(const FString& RelativeDirectory = TEXT("DesignData/CampusClash"));

	/** Loads one CSV into a fresh DataTable using RowStruct. Returns null when the file is missing or empty. */
	UDataTable* LoadCsv(const FString& CsvPath, UScriptStruct* RowStruct, const TCHAR* Label);

	/** Logs one known row per table, so a session log proves the values were parsed. */
	void LogSample() const;

	UPROPERTY() TObjectPtr<UDataTable> Questions;
	UPROPERTY() TObjectPtr<UDataTable> Boards;
	UPROPERTY() TObjectPtr<UDataTable> Components;
	UPROPERTY() TObjectPtr<UDataTable> Lessons;
	UPROPERTY() TObjectPtr<UDataTable> Access;

	static int32 RowCount(const UDataTable* Table);
};
