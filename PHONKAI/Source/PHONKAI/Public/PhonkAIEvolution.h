// Copyright (c) PHONK AI Collective.
// Evolution Log — records Ctrl+Z events that reverted a PHONK-authored change
// and derives a style bias ("user rejected shadow-softening 3x in a row →
// prefer to preserve existing lighting").
#pragma once

#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "PhonkAIEvolution.generated.h"

USTRUCT(BlueprintType)
struct FPhonkEvolutionEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI|Evo") FString TransactionLabel;
	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI|Evo") FString Summary;
	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI|Evo") bool    bReverted = false;
	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI|Evo") FDateTime At = FDateTime::UtcNow();
};

UCLASS()
class PHONKAI_API UPhonkAIEvolutionSubsystem : public UEditorSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Remember that PHONK authored `Label`/`Summary` — call right before the transaction. */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Evo")
	void NotePhonkAction(const FString& Label, const FString& Summary);

	/** Mark the most recent entry as reverted (wired to GEditor's undo delegate). */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Evo")
	void NoteUndo(const FString& UndoneLabel);

	/** Derive a short "user style bias" paragraph for the Oracle. */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Evo")
	FString BuildStyleBias() const;

	/** Full entry list (for UI + Tembo sync). */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Evo")
	TArray<FPhonkEvolutionEntry> GetEntries() const;

	/** Restore entries from an external source (e.g. Tembo sync). */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Evo")
	void ReplaceEntries(const TArray<FPhonkEvolutionEntry>& NewEntries);

private:
	FString GetDbPath() const;
	void Load();
	void Save() const;

	mutable FCriticalSection Mutex;
	TArray<FPhonkEvolutionEntry> Entries;

	FDelegateHandle UndoHandle;
};
