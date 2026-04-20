// Copyright (c) PHONK AI Collective.
#include "PhonkAIEvolution.h"
#include "PHONKAI.h"
#include "Editor.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonWriter.h"
#include "Serialization/JsonSerializer.h"
#include "Policies/CondensedJsonPrintPolicy.h"

FString UPhonkAIEvolutionSubsystem::GetDbPath() const
{
	return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("PhonkAI"), TEXT("Evolution.json"));
}

void UPhonkAIEvolutionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Load();

	// UE 5.7: GEditor->OnPostUndoRedo broadcasts after every transaction revert.
	// We can't always recover the exact label at this seam (it varies across
	// engine builds), so we pass an empty label and mark the most recent
	// un-reverted PHONK entry instead.
	if (GEditor)
	{
		UndoHandle = GEditor->OnPostUndoRedo().AddLambda([this]()
		{
			NoteUndo(FString());
		});
	}
}

void UPhonkAIEvolutionSubsystem::Deinitialize()
{
	if (GEditor && UndoHandle.IsValid())
	{
		GEditor->OnPostUndoRedo().Remove(UndoHandle);
		UndoHandle.Reset();
	}
	Save();
	Super::Deinitialize();
}

void UPhonkAIEvolutionSubsystem::NotePhonkAction(const FString& Label, const FString& Summary)
{
	FPhonkEvolutionEntry E;
	E.TransactionLabel = Label;
	E.Summary = Summary;
	E.bReverted = false;
	E.At = FDateTime::UtcNow();

	{
		FScopeLock Lock(&Mutex);
		Entries.Insert(E, 0);
		if (Entries.Num() > 512) Entries.SetNum(512);
	}
	Save();
}

void UPhonkAIEvolutionSubsystem::NoteUndo(const FString& UndoneLabel)
{
	{
		FScopeLock Lock(&Mutex);
		for (FPhonkEvolutionEntry& E : Entries)
		{
			if (!E.bReverted && (UndoneLabel.IsEmpty() || E.TransactionLabel == UndoneLabel))
			{
				E.bReverted = true;
				UE_LOG(LogPHONKAI, Log, TEXT("PHONK AI Evo :: User reverted '%s'."), *E.TransactionLabel);
				break;
			}
		}
	}
	Save();
}

TArray<FPhonkEvolutionEntry> UPhonkAIEvolutionSubsystem::GetEntries() const
{
	FScopeLock Lock(&Mutex);
	return Entries;
}

void UPhonkAIEvolutionSubsystem::ReplaceEntries(const TArray<FPhonkEvolutionEntry>& NewEntries)
{
	{
		FScopeLock Lock(&Mutex);
		Entries = NewEntries;
	}
	Save();
}

FString UPhonkAIEvolutionSubsystem::BuildStyleBias() const
{
	FScopeLock Lock(&Mutex);
	if (Entries.Num() == 0) return FString();

	int32 Total = 0, Reverted = 0;
	TMap<FString, int32> RevertedByLabel;
	for (const FPhonkEvolutionEntry& E : Entries)
	{
		++Total;
		if (E.bReverted)
		{
			++Reverted;
			RevertedByLabel.FindOrAdd(E.TransactionLabel)++;
		}
	}

	const float RevertRate = Total > 0 ? static_cast<float>(Reverted) / Total : 0.0f;
	FString Out = FString::Printf(TEXT("[evolution] %d past actions, %d reverted (%.0f%%).\n"),
		Total, Reverted, RevertRate * 100.0f);

	TArray<TPair<FString, int32>> Sorted;
	for (const auto& Pair : RevertedByLabel) Sorted.Add(Pair);
	Sorted.Sort([](const TPair<FString,int32>& A, const TPair<FString,int32>& B){ return A.Value > B.Value; });

	if (Sorted.Num() > 0)
	{
		Out += TEXT("[evolution] user tends to reject:\n");
		for (int32 i = 0; i < FMath::Min(3, Sorted.Num()); ++i)
		{
			Out += FString::Printf(TEXT("  - '%s' (reverted %dx) — be cautious or propose a lighter variant.\n"),
				*Sorted[i].Key, Sorted[i].Value);
		}
	}
	return Out;
}

void UPhonkAIEvolutionSubsystem::Load()
{
	const FString Path = GetDbPath();
	FString Raw;
	if (!FFileHelper::LoadFileToString(Raw, *Path)) return;

	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> R = TJsonReaderFactory<>::Create(Raw);
	if (!FJsonSerializer::Deserialize(R, Root) || !Root.IsValid()) return;

	const TArray<TSharedPtr<FJsonValue>>* Arr = nullptr;
	if (!Root->TryGetArrayField(TEXT("entries"), Arr)) return;

	FScopeLock Lock(&Mutex);
	Entries.Reset();
	for (const TSharedPtr<FJsonValue>& V : *Arr)
	{
		const TSharedPtr<FJsonObject> O = V->AsObject();
		if (!O.IsValid()) continue;
		FPhonkEvolutionEntry E;
		E.TransactionLabel = O->GetStringField(TEXT("label"));
		E.Summary = O->GetStringField(TEXT("summary"));
		E.bReverted = O->GetBoolField(TEXT("reverted"));
		FDateTime::ParseIso8601(*O->GetStringField(TEXT("at")), E.At);
		Entries.Add(MoveTemp(E));
	}
}

void UPhonkAIEvolutionSubsystem::Save() const
{
	const FString Path = GetDbPath();
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);

	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	TArray<TSharedPtr<FJsonValue>> Arr;
	{
		FScopeLock Lock(&Mutex);
		Arr.Reserve(Entries.Num());
		for (const FPhonkEvolutionEntry& E : Entries)
		{
			TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
			O->SetStringField(TEXT("label"), E.TransactionLabel);
			O->SetStringField(TEXT("summary"), E.Summary);
			O->SetBoolField(TEXT("reverted"), E.bReverted);
			O->SetStringField(TEXT("at"), E.At.ToIso8601());
			Arr.Add(MakeShared<FJsonValueObject>(O));
		}
	}
	Root->SetArrayField(TEXT("entries"), Arr);

	FString Out;
	const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> W =
		TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Out);
	FJsonSerializer::Serialize(Root, W);
	FFileHelper::SaveStringToFile(Out, *Path);
}
