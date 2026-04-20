// Copyright (c) PHONK AI Collective.
#pragma once

#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "Containers/RingBuffer.h"
#include "PhonkAITypes.h"
#include "PhonkAIOracle.generated.h"

/**
 * UPhonkAIOracleSubsystem
 *
 * "Hyper-context" layer. Harvests:
 *   - Last N lines of the Output Log (via an attached FOutputDevice)
 *   - Current scene hierarchy (via UEditorActorSubsystem — the 5.7 replacement
 *     for the deprecated EditorLevelLibrary calls)
 *   - Sliding window of the last assets the user touched
 *   - Few-shot Python snippets bundled with the plugin
 *
 * Everything is assembled into a single prompt-ready string via BuildContext().
 */
UCLASS()
class PHONKAI_API UPhonkAIOracleSubsystem : public UEditorSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Called internally by the log tap. Not thread-safe with concurrent writers — use the public accessor. */
	void PushLogLine(const FString& Line);

	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Oracle")
	void RecordAssetTouch(const FString& AssetPath, const FString& AssetClass);

	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Oracle")
	FString SnapshotSceneHierarchy(int32 MaxActors = 64) const;

	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Oracle")
	FString SnapshotOutputLog() const;

	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Oracle")
	TArray<FPhonkAssetTouch> GetRecentAssets() const;

	/** Load bundled few-shot Python snippets (Content/Python/*.py) as a single block. */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Oracle")
	FString LoadFewShotSnippets() const;

	/** Assemble full oracle context for an outgoing request. */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Oracle")
	FString BuildContext() const;

private:
	/** Bounded, thread-aware log ring. */
	mutable FCriticalSection LogMutex;
	TRingBuffer<FString> LogRing;

	/** Last N assets touched. */
	mutable FCriticalSection AssetMutex;
	TArray<FPhonkAssetTouch> RecentAssets;

	/** Pipe into GLog. */
	TUniquePtr<class FPhonkOracleLogTap> LogTap;
};
