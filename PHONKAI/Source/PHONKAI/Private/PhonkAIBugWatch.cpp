// Copyright (c) PHONK AI Collective.
#include "PhonkAIBugWatch.h"
#include "PHONKAI.h"
#include "PhonkAIBridge.h"
#include "Editor.h"
#include "Misc/OutputDevice.h"
#include "Async/Async.h"

class FPhonkBugLogTap final : public FOutputDevice
{
public:
	explicit FPhonkBugLogTap(UPhonkAIBugWatchSubsystem* InOwner) : Owner(InOwner) {}

	virtual void Serialize(const TCHAR* V, ELogVerbosity::Type Verbosity, const FName& Category) override
	{
		if (!Owner.IsValid() || !V) return;
		// Listen only for signals that actually matter.
		if (Verbosity != ELogVerbosity::Error && Verbosity != ELogVerbosity::Warning) return;

		const FString Cat  = Category.ToString();
		const FString Verb = (Verbosity == ELogVerbosity::Error) ? TEXT("Error") : TEXT("Warning");
		const FString Msg  = V;

		// Marshal to Game Thread so delegate broadcast is safe.
		TWeakObjectPtr<UPhonkAIBugWatchSubsystem> Weak = Owner;
		AsyncTask(ENamedThreads::GameThread, [Weak, Cat, Verb, Msg]()
		{
			if (Weak.IsValid()) Weak->Ingest(Cat, Verb, Msg);
		});
	}

	virtual bool CanBeUsedOnAnyThread() const override { return true; }
	virtual bool CanBeUsedOnMultipleThreads() const override { return true; }

private:
	TWeakObjectPtr<UPhonkAIBugWatchSubsystem> Owner;
};

void UPhonkAIBugWatchSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Tap = MakeUnique<FPhonkBugLogTap>(this);
	if (GLog) GLog->AddOutputDevice(Tap.Get());
}

void UPhonkAIBugWatchSubsystem::Deinitialize()
{
	if (GLog && Tap.IsValid()) GLog->RemoveOutputDevice(Tap.Get());
	Tap.Reset();
	Super::Deinitialize();
}

void UPhonkAIBugWatchSubsystem::Ingest(const FString& Category, const FString& Verbosity, const FString& Message)
{
	FPhonkBugSignal S;
	S.Category = Category;
	S.Verbosity = Verbosity;
	S.Message = Message;
	S.At = FDateTime::UtcNow();

	{
		FScopeLock Lock(&Mutex);
		Signals.Insert(S, 0);
		if (Signals.Num() > 64) Signals.SetNum(64);
	}

	if (OnBugDetected.IsBound()) OnBugDetected.Broadcast(S);
}

TArray<FPhonkBugSignal> UPhonkAIBugWatchSubsystem::GetRecentSignals() const
{
	FScopeLock Lock(&Mutex);
	return Signals;
}

void UPhonkAIBugWatchSubsystem::RequestOneClickFix()
{
	TArray<FPhonkBugSignal> Snap = GetRecentSignals();
	if (Snap.Num() == 0 || !GEditor) return;

	UPhonkAIBridgeSubsystem* Bridge = GEditor->GetEditorSubsystem<UPhonkAIBridgeSubsystem>();
	if (!Bridge) return;

	FString Errors;
	for (int32 i = 0; i < FMath::Min(5, Snap.Num()); ++i)
	{
		Errors += FString::Printf(TEXT("[%s/%s] %s\n"),
			*Snap[i].Verbosity, *Snap[i].Category, *Snap[i].Message);
	}

	const FString Prompt = FString::Printf(TEXT(
		"A compiler or runtime error fired in the UE 5.7 Editor. Diagnose the root "
		"cause, cite the offending variable or class when known, and emit a single "
		"[PYTHON] block that applies the one-click fix via the modern subsystem API "
		"(no deprecated EditorLevelLibrary). Recent signals:\n\n%s"), *Errors);

	Bridge->Ask(Prompt);
}
