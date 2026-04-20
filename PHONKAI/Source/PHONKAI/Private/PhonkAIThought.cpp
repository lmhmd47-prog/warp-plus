// Copyright (c) PHONK AI Collective.
#include "PhonkAIThought.h"
#include "Async/Async.h"
#include "HAL/PlatformTime.h"

void FPhonkAIThoughtTask::DoWork()
{
	const double Start = FPlatformTime::Seconds();

	FPhonkThoughtOutput Out;
	Out.TrimmedHistory = MoveTemp(History);

	// Token budgeting — rough 4-chars-per-token heuristic. Trim oldest user/
	// assistant turns until we fit inside MaxContextChars for the system block.
	const int32 Budget = FMath::Max(4096, MaxContextChars);
	int32 Total = OracleSnapshot.Len();
	for (const FPhonkAIMessage& M : Out.TrimmedHistory) Total += M.Content.Len();

	while (Total > Budget && Out.TrimmedHistory.Num() > 2)
	{
		Total -= Out.TrimmedHistory[0].Content.Len();
		Out.TrimmedHistory.RemoveAt(0);
	}

	// If the snapshot itself is massive, keep only the tail.
	if (OracleSnapshot.Len() > Budget)
	{
		OracleSnapshot = OracleSnapshot.Right(Budget);
	}

	Out.AssembledContext = MoveTemp(OracleSnapshot);
	Out.ApproxTokenBudget = (Total / 4);
	Out.ElapsedMs = (FPlatformTime::Seconds() - Start) * 1000.0;

	// Hop back to the Game Thread before touching any UObject state.
	FPhonkThoughtCompleted Cb = MoveTemp(OnDone);
	AsyncTask(ENamedThreads::GameThread, [Cb = MoveTemp(Cb), Out = MoveTemp(Out)]() mutable
	{
		if (Cb.IsBound()) Cb.Execute(MoveTemp(Out));
	});
}
