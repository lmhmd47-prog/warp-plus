// Copyright (c) PHONK AI Collective.
// Neural Asset Radar — semantic search over the Asset Registry. Matches on
// display name, class, tags, metadata, and common description keywords.
// Ranking is a cheap TF weighted score so it stays fast for project-wide
// queries without needing an external embedding model.
#pragma once

#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "PhonkAIRadar.generated.h"

USTRUCT(BlueprintType)
struct FPhonkRadarHit
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|Radar") FString ObjectPath;
	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|Radar") FString AssetClass;
	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|Radar") float   Score = 0.0f;
	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|Radar") FString MatchedOn;
};

UCLASS()
class PHONKAI_API UPhonkAIRadarSubsystem : public UEditorSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/**
	 * Query-by-description. `Query` can be a natural-language phrase; the
	 * tokens are matched against asset name, class, and metadata tags.
	 */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Radar")
	TArray<FPhonkRadarHit> Search(const FString& Query, int32 MaxResults = 10) const;

	/** Pretty-print search results as a compact markdown list for the LLM. */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Radar")
	FString FormatForContext(const TArray<FPhonkRadarHit>& Hits) const;
};
