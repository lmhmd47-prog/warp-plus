// Copyright (c) PHONK AI Collective.
#include "PhonkAIReflection.h"
#include "PHONKAI.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Engine/Blueprint.h"
#include "UObject/UObjectIterator.h"
#include "UObject/Class.h"
#include "Misc/App.h"

TArray<FPhonkSymbolInfo> UPhonkAIReflectionSubsystem::CollectBlueprintSymbols(int32 MaxBlueprints) const
{
	TArray<FPhonkSymbolInfo> Out;
	IAssetRegistry& AR = FAssetRegistryModule::GetRegistry();

	FARFilter F;
	F.PackagePaths.Add(TEXT("/Game"));
	F.bRecursivePaths = true;
	F.ClassPaths.Add(UBlueprint::StaticClass()->GetClassPathName());

	TArray<FAssetData> Assets;
	AR.GetAssets(F, Assets);
	if (Assets.Num() > MaxBlueprints) Assets.SetNum(MaxBlueprints);

	for (const FAssetData& A : Assets)
	{
		const UBlueprint* BP = Cast<UBlueprint>(A.GetAsset());
		if (!BP || !BP->GeneratedClass) continue;

		const FString BPPath = A.GetObjectPathString();

		// Blueprint-declared variables.
		for (const FBPVariableDescription& V : BP->NewVariables)
		{
			FPhonkSymbolInfo S;
			S.Name = V.VarName.ToString();
			S.Kind = TEXT("Variable");
			S.TypeName = V.VarType.PinCategory.ToString();
			if (!V.VarType.PinSubCategory.IsNone())
			{
				S.TypeName += TEXT("/") + V.VarType.PinSubCategory.ToString();
			}
			S.Owner = BPPath;
			S.Origin = TEXT("Blueprint");
			Out.Add(MoveTemp(S));
		}

		// Custom BP functions (skip auto-generated K2 nodes).
		if (UClass* Gen = BP->GeneratedClass)
		{
			for (TFieldIterator<UFunction> It(Gen, EFieldIteratorFlags::ExcludeSuper); It; ++It)
			{
				FPhonkSymbolInfo S;
				S.Name = It->GetName();
				S.Kind = TEXT("Function");
				S.TypeName = TEXT("UFunction");
				S.Owner = BPPath;
				S.Origin = TEXT("Blueprint");
				Out.Add(MoveTemp(S));
			}
		}
	}
	return Out;
}

TArray<FPhonkSymbolInfo> UPhonkAIReflectionSubsystem::CollectNativeSymbols(int32 MaxSymbols) const
{
	TArray<FPhonkSymbolInfo> Out;
	const FString ProjectPackage = FString::Printf(TEXT("/Script/%s"), FApp::GetProjectName());

	for (TObjectIterator<UClass> It; It; ++It)
	{
		UClass* Cls = *It;
		if (!Cls || Cls->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated)) continue;

		const FString PkgName = Cls->GetPackage() ? Cls->GetPackage()->GetName() : FString();
		if (!PkgName.StartsWith(ProjectPackage)) continue;

		// Class itself
		{
			FPhonkSymbolInfo S;
			S.Name = Cls->GetName();
			S.Kind = TEXT("Class");
			S.TypeName = Cls->GetSuperClass() ? Cls->GetSuperClass()->GetName() : FString(TEXT("UObject"));
			S.Owner = PkgName;
			S.Origin = TEXT("C++");
			Out.Add(MoveTemp(S));
		}

		// Properties
		for (TFieldIterator<FProperty> P(Cls, EFieldIteratorFlags::ExcludeSuper); P; ++P)
		{
			FPhonkSymbolInfo S;
			S.Name = P->GetName();
			S.Kind = TEXT("Variable");
			S.TypeName = P->GetCPPType();
			S.Owner = Cls->GetName();
			S.Origin = TEXT("C++");
			Out.Add(MoveTemp(S));
			if (Out.Num() >= MaxSymbols) return Out;
		}

		if (Out.Num() >= MaxSymbols) break;
	}
	return Out;
}

FString UPhonkAIReflectionSubsystem::BuildSymbolTable(int32 MaxSymbols) const
{
	FString Out = TEXT("[project-symbols] user-declared identifiers — prefer these names in generated code:\n");
	int32 Budget = MaxSymbols;

	auto Dump = [&Out, &Budget](const TArray<FPhonkSymbolInfo>& Ss)
	{
		for (const FPhonkSymbolInfo& S : Ss)
		{
			if (Budget-- <= 0) return;
			Out += FString::Printf(TEXT("  - [%s] %s : %s  (in %s, %s)\n"),
				*S.Kind, *S.Name, *S.TypeName, *S.Owner, *S.Origin);
		}
	};

	Dump(CollectBlueprintSymbols());
	if (Budget > 0) Dump(CollectNativeSymbols(Budget));
	return Out;
}
