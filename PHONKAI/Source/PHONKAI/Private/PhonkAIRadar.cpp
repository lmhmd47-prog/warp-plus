// Copyright (c) PHONK AI Collective.
#include "PhonkAIRadar.h"
#include "PHONKAI.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "AssetRegistry/ARFilter.h"

namespace PhonkRadarPrivate
{
	static TArray<FString> Tokenize(const FString& S)
	{
		TArray<FString> Out;
		FString Cur;
		for (const TCHAR C : S)
		{
			if (FChar::IsAlnum(C)) { Cur.AppendChar(FChar::ToLower(C)); }
			else if (!Cur.IsEmpty()) { Out.Add(MoveTemp(Cur)); Cur.Reset(); }
		}
		if (!Cur.IsEmpty()) Out.Add(MoveTemp(Cur));

		// Kill noise words.
		static const TSet<FString> Stop = { TEXT("the"), TEXT("a"), TEXT("an"), TEXT("of"),
			TEXT("for"), TEXT("to"), TEXT("with"), TEXT("my"), TEXT("asset"), TEXT("find") };
		Out.RemoveAll([](const FString& T){ return T.Len() < 2 || Stop.Contains(T); });
		return Out;
	}

	// Token overlap score weighted by where the match occurred.
	static float ScoreAsset(const FAssetData& A, const TArray<FString>& QueryTokens,
	                        FString& OutMatchedOn)
	{
		const FString Name  = A.AssetName.ToString().ToLower();
		const FString Cls   = A.AssetClassPath.GetAssetName().ToString().ToLower();
		const FString Path  = A.GetObjectPathString().ToLower();

		// Tag blob — cheap concatenation; registry tags vary per asset type.
		FString Tags;
		A.TagsAndValues.ForEach([&Tags](const TPair<FName, FAssetTagValueRef>& Pair)
		{
			Tags += TEXT(" ");
			Tags += Pair.Value.AsString().ToLower();
		});

		float Score = 0.0f;
		TArray<FString> Matches;
		for (const FString& Q : QueryTokens)
		{
			if (Name.Contains(Q)) { Score += 3.0f; Matches.AddUnique(FString::Printf(TEXT("name:%s"), *Q)); }
			if (Cls.Contains(Q))  { Score += 2.0f; Matches.AddUnique(FString::Printf(TEXT("class:%s"), *Q)); }
			if (Tags.Contains(Q)) { Score += 1.5f; Matches.AddUnique(FString::Printf(TEXT("tag:%s"), *Q)); }
			if (Path.Contains(Q)) { Score += 0.5f; Matches.AddUnique(FString::Printf(TEXT("path:%s"), *Q)); }
		}
		OutMatchedOn = FString::Join(Matches, TEXT(", "));
		return Score;
	}
}

void UPhonkAIRadarSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// Warm up the registry so the first query doesn't pay for a cold scan.
	FAssetRegistryModule::GetRegistry().SearchAllAssets(false);
}

TArray<FPhonkRadarHit> UPhonkAIRadarSubsystem::Search(const FString& Query, int32 MaxResults) const
{
	TArray<FPhonkRadarHit> Results;
	const TArray<FString> Tokens = PhonkRadarPrivate::Tokenize(Query);
	if (Tokens.Num() == 0) return Results;

	IAssetRegistry& AR = FAssetRegistryModule::GetRegistry();
	FARFilter F;
	F.PackagePaths.Add(TEXT("/Game"));
	F.bRecursivePaths = true;

	TArray<FAssetData> All;
	AR.GetAssets(F, All);

	Results.Reserve(FMath::Min(All.Num(), 256));
	for (const FAssetData& A : All)
	{
		FString Matched;
		const float S = PhonkRadarPrivate::ScoreAsset(A, Tokens, Matched);
		if (S > 0.0f)
		{
			FPhonkRadarHit Hit;
			Hit.ObjectPath = A.GetObjectPathString();
			Hit.AssetClass = A.AssetClassPath.GetAssetName().ToString();
			Hit.Score = S;
			Hit.MatchedOn = MoveTemp(Matched);
			Results.Add(MoveTemp(Hit));
		}
	}

	Results.Sort([](const FPhonkRadarHit& A, const FPhonkRadarHit& B){ return A.Score > B.Score; });
	if (Results.Num() > MaxResults) Results.SetNum(MaxResults);
	return Results;
}

FString UPhonkAIRadarSubsystem::FormatForContext(const TArray<FPhonkRadarHit>& Hits) const
{
	if (Hits.Num() == 0) return TEXT("[radar] no matches");
	FString Out = TEXT("[radar] semantic asset matches:\n");
	for (const FPhonkRadarHit& H : Hits)
	{
		Out += FString::Printf(TEXT("  - %s (%s)  score=%.1f  [%s]\n"),
			*H.ObjectPath, *H.AssetClass, H.Score, *H.MatchedOn);
	}
	return Out;
}
