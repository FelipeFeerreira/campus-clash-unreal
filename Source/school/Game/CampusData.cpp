// Copyright Epic Games, Inc. All Rights Reserved.

#include "Game/CampusData.h"

#include "Calculus/CalculusTypes.h"
#include "Circuit/CircuitTypes.h"
#include "Internationalization/Text.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/Class.h"
#include "school.h"

namespace
{
	/** Splits one CSV line, honouring quoted cells and doubled quotes inside them. */
	void ParseCsvLine(const FString& Line, TArray<FString>& OutCells)
	{
		OutCells.Reset();
		FString Cell;
		bool bInQuotes = false;

		for (int32 Index = 0; Index < Line.Len(); ++Index)
		{
			const TCHAR Char = Line[Index];
			if (bInQuotes)
			{
				if (Char == TEXT('"'))
				{
					if (Index + 1 < Line.Len() && Line[Index + 1] == TEXT('"'))
					{
						Cell.AppendChar(TEXT('"'));
						++Index;
					}
					else
					{
						bInQuotes = false;
					}
				}
				else
				{
					Cell.AppendChar(Char);
				}
			}
			else if (Char == TEXT('"'))
			{
				bInQuotes = true;
			}
			else if (Char == TEXT(','))
			{
				OutCells.Add(Cell);
				Cell.Reset();
			}
			else
			{
				Cell.AppendChar(Char);
			}
		}

		OutCells.Add(Cell);
	}

	/** Reads a file as UTF-8 regardless of BOM, because the data uses accents. */
	bool ReadUtf8File(const FString& Path, FString& OutText)
	{
		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToArray(Bytes, *Path))
		{
			return false;
		}

		int32 Offset = 0;
		if (Bytes.Num() >= 3 && Bytes[0] == 0xEF && Bytes[1] == 0xBB && Bytes[2] == 0xBF)
		{
			Offset = 3;
		}

		FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Bytes.GetData() + Offset), Bytes.Num() - Offset);
		OutText = FString(Converter.Length(), Converter.Get());
		OutText.ReplaceInline(TEXT("\r\n"), TEXT("\n"));
		OutText.ReplaceInline(TEXT("\r"), TEXT("\n"));
		return true;
	}
}

int32 UCampusData::RowCount(const UDataTable* Table)
{
	return Table ? Table->GetRowMap().Num() : 0;
}

UDataTable* UCampusData::LoadCsv(const FString& CsvPath, UScriptStruct* RowStruct, const TCHAR* Label)
{
	if (!RowStruct)
	{
		UE_LOG(Logschool, Error, TEXT("CAMPUS dados: %s sem RowStruct"), Label);
		return nullptr;
	}

	FString Text;
	if (!ReadUtf8File(CsvPath, Text))
	{
		UE_LOG(Logschool, Warning, TEXT("CAMPUS dados: %s nao encontrado em %s"), Label, *CsvPath);
		return nullptr;
	}

	TArray<FString> Lines;
	Text.ParseIntoArray(Lines, TEXT("\n"), false);

	UDataTable* Table = NewObject<UDataTable>(this);
	Table->RowStruct = RowStruct;

	TArray<FString> Cells;
	TArray<FString> Header;
	int32 Loaded = 0;

	for (int32 LineIndex = 0; LineIndex < Lines.Num(); ++LineIndex)
	{
		const FString& Line = Lines[LineIndex];
		if (Line.TrimStartAndEnd().IsEmpty())
		{
			continue;
		}

		ParseCsvLine(Line, Cells);

		// First non-empty line is the header: property names, with the row name in column 0.
		if (Header.Num() == 0)
		{
			Header = Cells;
			continue;
		}

		if (Cells.Num() == 0 || Cells[0].TrimStartAndEnd().IsEmpty())
		{
			continue;
		}

		const FName RowName(*Cells[0].TrimStartAndEnd());

		uint8* RowMemory = static_cast<uint8*>(FMemory::Malloc(RowStruct->GetStructureSize(), RowStruct->GetMinAlignment()));
		RowStruct->InitializeStruct(RowMemory);

		for (int32 Column = 1; Column < Cells.Num() && Column < Header.Num(); ++Column)
		{
			FProperty* Property = RowStruct->FindPropertyByName(FName(*Header[Column].TrimStartAndEnd()));
			if (!Property)
			{
				continue;
			}

			void* Value = Property->ContainerPtrToValuePtr<void>(RowMemory);
			const FString& Cell = Cells[Column];

			// FText does not take a bare string through ImportText; the other types do.
			if (FTextProperty* TextProperty = CastField<FTextProperty>(Property))
			{
				TextProperty->SetPropertyValue(Value, FText::FromString(Cell));
			}
			else
			{
				Property->ImportText_Direct(*Cell, Value, nullptr, PPF_None);
			}
		}

		Table->AddRow(RowName, *reinterpret_cast<FTableRowBase*>(RowMemory));
		RowStruct->DestroyStruct(RowMemory);
		FMemory::Free(RowMemory);
		++Loaded;
	}

	if (Loaded == 0)
	{
		UE_LOG(Logschool, Warning, TEXT("CAMPUS dados: %s sem linhas em %s"), Label, *CsvPath);
		return nullptr;
	}

	UE_LOG(Logschool, Log, TEXT("CAMPUS dados: %s = %d linhas"), Label, Loaded);
	return Table;
}

int32 UCampusData::LoadFromProject(const FString& RelativeDirectory)
{
	const FString Directory = FPaths::Combine(FPaths::ProjectDir(), RelativeDirectory);
	if (!FPaths::DirectoryExists(Directory))
	{
		UE_LOG(Logschool, Warning, TEXT("CAMPUS dados: pasta ausente %s; a sala abre sem aulas"), *Directory);
		return 0;
	}

	Questions = LoadCsv(FPaths::Combine(Directory, TEXT("CalculusQuestions.csv")), FCalcQuestionRow::StaticStruct(), TEXT("perguntas"));
	Boards = LoadCsv(FPaths::Combine(Directory, TEXT("CalculusBoard.csv")), FCalcBoardRow::StaticStruct(), TEXT("quadros"));
	Components = LoadCsv(FPaths::Combine(Directory, TEXT("CircuitComponents.csv")), FCircuitComponentData::StaticStruct(), TEXT("pecas"));
	Lessons = LoadCsv(FPaths::Combine(Directory, TEXT("Lessons.csv")), FLessonRow::StaticStruct(), TEXT("licoes"));
	Access = LoadCsv(FPaths::Combine(Directory, TEXT("Access.csv")), FCampusAccessRow::StaticStruct(), TEXT("acessos"));

	const int32 Loaded = (Questions ? 1 : 0) + (Boards ? 1 : 0) + (Components ? 1 : 0) + (Lessons ? 1 : 0) + (Access ? 1 : 0);
	UE_LOG(Logschool, Log, TEXT("CAMPUS dados: %d de 5 tabelas | perguntas=%d quadros=%d pecas=%d licoes=%d acessos=%d (de %s)"),
		Loaded, RowCount(Questions), RowCount(Boards), RowCount(Components), RowCount(Lessons), RowCount(Access), *Directory);
	return Loaded;
}

void UCampusData::LogSample() const
{
	// One known row per table: proves enums, accents and booleans survived the parse.
	if (const FCalcQuestionRow* Question = Questions ? Questions->FindRow<FCalcQuestionRow>(TEXT("Medium_01"), TEXT("CAMPUS")) : nullptr)
	{
		UE_LOG(Logschool, Log, TEXT("CAMPUS dados: pergunta Medium_01 [%s/%s] \"%s\" certa=\"%s\" provisoria=%s"),
			*UEnum::GetValueAsString(Question->Difficulty), *UEnum::GetValueAsString(Question->Topic),
			*Question->Question.ToString(), *Question->Correct.ToString(), Question->bProvisional ? TEXT("sim") : TEXT("nao"));
	}
	if (const FCalcBoardRow* Board = Boards ? Boards->FindRow<FCalcBoardRow>(TEXT("Easy_01"), TEXT("CAMPUS")) : nullptr)
	{
		UE_LOG(Logschool, Log, TEXT("CAMPUS dados: quadro Easy_01 \"%s\" com %d passos"),
			*Board->Problem.ToString(), Board->GetSteps().Num());
	}
	if (const FCircuitComponentData* Component = Components ? Components->FindRow<FCircuitComponentData>(TEXT("Source10V"), TEXT("CAMPUS")) : nullptr)
	{
		UE_LOG(Logschool, Log, TEXT("CAMPUS dados: peca Source10V \"%s\" tipo=%s tensao=%.0f V"),
			*Component->DisplayName.ToString(), *UEnum::GetValueAsString(Component->Type), Component->Voltage);
	}
	if (const FLessonRow* Lesson = Lessons ? Lessons->FindRow<FLessonRow>(TEXT("Calculus_01"), TEXT("CAMPUS")) : nullptr)
	{
		UE_LOG(Logschool, Log, TEXT("CAMPUS dados: licao Calculus_01 curso=%s nota minima=%d reputacao=%d ponto=%s"),
			*Lesson->Course, Lesson->PassingScore, Lesson->ReputationReward, *Lesson->PointType.ToString());
	}
	if (const FCampusAccessRow* Area = Access ? Access->FindRow<FCampusAccessRow>(TEXT("LibraryTunnels"), TEXT("CAMPUS")) : nullptr)
	{
		UE_LOG(Logschool, Log, TEXT("CAMPUS dados: area LibraryTunnels reputacao=%d desbloqueio=%s puzzle=%s"),
			Area->MinimumReputation, *Area->RequiredUnlock.ToString(), *Area->RequiredPuzzle.ToString());
	}
}
