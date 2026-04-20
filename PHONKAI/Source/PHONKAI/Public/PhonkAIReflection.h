// Copyright (c) PHONK AI Collective.
// Project Reflection — scans user-defined Blueprints and loaded C++ UClasses
// so the AI can reference real symbol names (MyHP, PlayerRef) instead of
// inventing generic placeholders.
#pragma once

#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "PhonkAIReflection.generated.h"

USTRUCT(BlueprintType)
struct FPhonkSymbolInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|Reflect") FString Name;
	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|Reflect") FString Kind;    // "Variable" / "Function" / "Class"
	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|Reflect") FString TypeName;
	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|Reflect") FString Owner;   // class / BP path
	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|Reflect") FString Origin;  // "Blueprint" / "C++"
};

UCLASS()
class PHONKAI_API UPhonkAIReflectionSubsystem : public UEditorSubsystem
{
	GENERATED_BODY()

public:
	/** Enumerate Blueprint assets under /Game and surface their variables + functions. */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Reflect")
	TArray<FPhonkSymbolInfo> CollectBlueprintSymbols(int32 MaxBlueprints = 24) const;

	/** Walk loaded UClasses whose package starts with /Script/<ProjectName>. */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Reflect")
	TArray<FPhonkSymbolInfo> CollectNativeSymbols(int32 MaxSymbols = 96) const;

	/** Combined + trimmed markdown block for the Oracle. */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Reflect")
	FString BuildSymbolTable(int32 MaxSymbols = 80) const;
};
