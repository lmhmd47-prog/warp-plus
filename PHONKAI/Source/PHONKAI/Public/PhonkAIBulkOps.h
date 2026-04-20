// Copyright (c) PHONK AI Collective.
// Direct-memory bulk operations. Replaces unreal.py round-trips for high-
// frequency world mutations (e.g. moving >100 actors). Stays on the Game
// Thread but bypasses per-call Python marshalling to reach near-zero latency.
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PhonkAIBulkOps.generated.h"

USTRUCT(BlueprintType)
struct FPhonkActorTransformDelta
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI|Bulk") FString ActorName;
	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI|Bulk") FVector  LocationDelta = FVector::ZeroVector;
	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI|Bulk") FRotator RotationDelta = FRotator::ZeroRotator;
	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI|Bulk") FVector  ScaleMultiplier = FVector::OneVector;
};

UCLASS()
class PHONKAI_API UPhonkAIBulkOps : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Apply per-actor transform deltas in a single transaction. Uses
	 * UEditorActorSubsystem to resolve actors in O(N) and mutates transforms
	 * directly — no Python, no per-call reflection cost.
	 *
	 * Returns the number of actors successfully updated.
	 */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Bulk")
	static int32 ApplyTransformDeltas(const TArray<FPhonkActorTransformDelta>& Deltas,
	                                  const FString& TransactionLabel = TEXT("PHONK AI Bulk Transform"));

	/** Offset every actor whose tag matches — commonly used to "ground" a scene. */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Bulk")
	static int32 OffsetActorsByTag(FName Tag, FVector Offset,
	                               const FString& TransactionLabel = TEXT("PHONK AI Tag Offset"));

	/** Delete every actor matching a predicate expressed as a class name. */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Bulk")
	static int32 DeleteActorsOfClass(const FString& ClassName,
	                                 const FString& TransactionLabel = TEXT("PHONK AI Bulk Delete"));
};
