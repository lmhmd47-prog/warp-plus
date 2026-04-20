// Copyright (c) PHONK AI Collective.
// Asynchronous "Thought" pipeline. Runs heavy pre-processing (prompt
// assembly, context summarization, token budgeting, embedding math) off
// the Game Thread via FAsyncTask so the Editor UI stays at 60 fps.
#pragma once

#include "CoreMinimal.h"
#include "Async/AsyncWork.h"
#include "PhonkAITypes.h"

class UPhonkAIOracleSubsystem;

/** POD payload produced on a worker thread, consumed on the Game Thread. */
struct FPhonkThoughtOutput
{
	FString AssembledContext;
	TArray<FPhonkAIMessage> TrimmedHistory;
	int32 ApproxTokenBudget = 0;
	double ElapsedMs = 0.0;
};

/** Called on the Game Thread with the finished thought. */
DECLARE_DELEGATE_OneParam(FPhonkThoughtCompleted, FPhonkThoughtOutput /*Output*/);

/**
 * FPhonkAIThoughtTask
 *
 * Implements FNonAbandonableTask for use with FAsyncTask<>. Snapshots oracle
 * context and history on the Game Thread (constructor), then does the heavy
 * string-building on a worker. Completion hops back to the Game Thread via
 * AsyncTask(ENamedThreads::GameThread, …).
 */
class PHONKAI_API FPhonkAIThoughtTask : public FNonAbandonableTask
{
public:
	FPhonkAIThoughtTask(FString InOracleSnapshot,
	                    TArray<FPhonkAIMessage> InHistory,
	                    int32 InMaxContextChars,
	                    FPhonkThoughtCompleted InOnDone)
		: OracleSnapshot(MoveTemp(InOracleSnapshot))
		, History(MoveTemp(InHistory))
		, MaxContextChars(InMaxContextChars)
		, OnDone(MoveTemp(InOnDone))
	{}

	FORCEINLINE TStatId GetStatId() const
	{
		RETURN_QUICK_DECLARE_CYCLE_STAT(FPhonkAIThoughtTask, STATGROUP_ThreadPoolAsyncTasks);
	}

	void DoWork();

private:
	FString OracleSnapshot;
	TArray<FPhonkAIMessage> History;
	int32 MaxContextChars = 48 * 1024;
	FPhonkThoughtCompleted OnDone;
};
