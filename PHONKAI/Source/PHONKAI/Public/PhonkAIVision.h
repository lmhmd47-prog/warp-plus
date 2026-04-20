// Copyright (c) PHONK AI Collective.
// Visual Awareness — captures a low-res snapshot of the active viewport and
// derives a coarse spatial summary the LLM can reason about. Output is plain
// text (mean luminance, brightness distribution, dominant tint, scene bounds)
// so any provider can consume it alongside the Oracle system block.
#pragma once

#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "PhonkAIVision.generated.h"

USTRUCT(BlueprintType)
struct FPhonkVisionReport
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|Vision") bool   bSuccess = false;
	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|Vision") int32  Width = 0;
	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|Vision") int32  Height = 0;
	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|Vision") float  MeanLuminance = 0.0f;
	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|Vision") float  DarkestQuadrantLum = 0.0f;
	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|Vision") float  BrightestQuadrantLum = 0.0f;
	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|Vision") FLinearColor DominantTint = FLinearColor::Black;
	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|Vision") FVector SceneBoundsMin = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|Vision") FVector SceneBoundsMax = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly, Category = "PHONK AI|Vision") FString Notes;
};

UCLASS()
class PHONKAI_API UPhonkAIVisionSubsystem : public UEditorSubsystem
{
	GENERATED_BODY()

public:
	/** Grab a low-res viewport buffer + level bounds and distill into a report. */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Vision")
	FPhonkVisionReport CaptureSpatialContext(int32 TargetWidth = 160, int32 TargetHeight = 90);

	/** Render the report as a short natural-language paragraph for the LLM. */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Vision")
	FString DescribeReport(const FPhonkVisionReport& Report) const;
};
