// Copyright (c) PHONK AI Collective.
// Predictive Bug Watch — listens to GLog for Error / Warning categories and
// surfaces a "One-Click Fix" affordance when a qualifying event fires.
#pragma once

#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "PhonkAIBugWatch.generated.h"

USTRUCT(BlueprintType)
struct FPhonkBugSignal
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|BugWatch") FString Category;
	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|BugWatch") FString Verbosity;
	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|BugWatch") FString Message;
	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|BugWatch") FDateTime At = FDateTime::UtcNow();
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPhonkOnBugDetected, const FPhonkBugSignal&, Signal);

UCLASS()
class PHONKAI_API UPhonkAIBugWatchSubsystem : public UEditorSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UPROPERTY(BlueprintAssignable, Category = "PHONK AI|BugWatch")
	FPhonkOnBugDetected OnBugDetected;

	/** Latest N signals (for the Oracle to inject into context). */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|BugWatch")
	TArray<FPhonkBugSignal> GetRecentSignals() const;

	/** Dispatch a "one-click fix" prompt through the Bridge for the latest error. */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|BugWatch")
	void RequestOneClickFix();

	/** Internal — called by the log tap. */
	void Ingest(const FString& Category, const FString& Verbosity, const FString& Message);

private:
	mutable FCriticalSection Mutex;
	TArray<FPhonkBugSignal> Signals;
	TUniquePtr<class FPhonkBugLogTap> Tap;
};
