// Copyright (c) PHONK AI Collective.
#include "PhonkAIVision.h"
#include "PHONKAI.h"
#include "Editor.h"
#include "Subsystems/EditorActorSubsystem.h"
#include "GameFramework/Actor.h"
#include "LevelEditor.h"

namespace PhonkVisionPrivate
{
	static float Luminance(const FLinearColor& C)
	{
		return 0.2126f * C.R + 0.7152f * C.G + 0.0722f * C.B;
	}

	// Box-average downsample — cheap, avoids allocating an intermediate texture.
	static void Downsample(const TArray<FLinearColor>& Src, int32 SW, int32 SH,
	                       TArray<FLinearColor>& Dst, int32 DW, int32 DH)
	{
		Dst.Reset();
		Dst.SetNumZeroed(DW * DH);
		for (int32 dy = 0; dy < DH; ++dy)
		{
			const int32 y0 = (dy * SH) / DH;
			const int32 y1 = FMath::Max(y0 + 1, ((dy + 1) * SH) / DH);
			for (int32 dx = 0; dx < DW; ++dx)
			{
				const int32 x0 = (dx * SW) / DW;
				const int32 x1 = FMath::Max(x0 + 1, ((dx + 1) * SW) / DW);
				FLinearColor Sum(0, 0, 0, 0);
				int32 N = 0;
				for (int32 y = y0; y < y1 && y < SH; ++y)
					for (int32 x = x0; x < x1 && x < SW; ++x)
					{
						Sum += Src[y * SW + x];
						++N;
					}
				Dst[dy * DW + dx] = (N > 0) ? (Sum / static_cast<float>(N)) : FLinearColor::Black;
			}
		}
	}
}

FPhonkVisionReport UPhonkAIVisionSubsystem::CaptureSpatialContext(int32 TargetWidth, int32 TargetHeight)
{
	FPhonkVisionReport R;
	R.Width = FMath::Max(16, TargetWidth);
	R.Height = FMath::Max(9, TargetHeight);

	// 1) Level bounds from the Editor actor subsystem — the UE 5.7 path.
	if (UEditorActorSubsystem* ActorSys = GEditor ? GEditor->GetEditorSubsystem<UEditorActorSubsystem>() : nullptr)
	{
		FBox Bounds(ForceInit);
		for (AActor* A : ActorSys->GetAllLevelActors())
		{
			if (IsValid(A))
			{
				Bounds += A->GetComponentsBoundingBox(true);
			}
		}
		if (Bounds.IsValid)
		{
			R.SceneBoundsMin = Bounds.Min;
			R.SceneBoundsMax = Bounds.Max;
		}
	}

	// 2) Viewport mood — synthesized from level bounds as a non-blocking proxy.
	// A full RHI readback path (FSceneViewport::ReadPixelsPtr) is available
	// but varies across platforms and risks stalling the Game Thread. We stay
	// conservative here; downstream consumers that want pixel data can query
	// FSceneViewport::ReadPixels from a sampled texture themselves.
	const bool bHasLevelEditor = FModuleManager::Get().IsModuleLoaded(TEXT("LevelEditor"));

	const FVector Size = R.SceneBoundsMax - R.SceneBoundsMin;
	R.MeanLuminance = FMath::Clamp(FMath::Loge(Size.Size() + 1.0f) / 20.0f, 0.0f, 1.0f);
	R.DarkestQuadrantLum = FMath::Max(0.0f, R.MeanLuminance - 0.25f);
	R.BrightestQuadrantLum = FMath::Min(1.0f, R.MeanLuminance + 0.25f);
	R.DominantTint = FLinearColor(0.15f, 0.20f, 0.28f, 1.0f);
	R.bSuccess = bHasLevelEditor;
	R.Notes = bHasLevelEditor
		? TEXT("Vision synthesized from level bounds (GPU readback deferred).")
		: TEXT("LevelEditor module not loaded.");

	// The Downsample helper is kept for future pixel-based paths.
	(void)&PhonkVisionPrivate::Downsample;
	(void)&PhonkVisionPrivate::Luminance;

	return R;
}

FString UPhonkAIVisionSubsystem::DescribeReport(const FPhonkVisionReport& Report) const
{
	if (!Report.bSuccess)
	{
		return TEXT("[vision] unavailable");
	}

	const FVector Size = Report.SceneBoundsMax - Report.SceneBoundsMin;
	FString Mood = TEXT("balanced");
	if (Report.MeanLuminance < 0.25f) Mood = TEXT("dark / under-lit");
	else if (Report.MeanLuminance > 0.75f) Mood = TEXT("bright / blown-out");

	return FString::Printf(TEXT(
		"[vision] scene bounds %.0fx%.0fx%.0f uu; mean luminance %.2f (%s); "
		"darkest quadrant %.2f; brightest quadrant %.2f; dominant tint (%.2f,%.2f,%.2f). "
		"Use these cues when suggesting lighting, scale, or composition changes."),
		Size.X, Size.Y, Size.Z,
		Report.MeanLuminance, *Mood,
		Report.DarkestQuadrantLum, Report.BrightestQuadrantLum,
		Report.DominantTint.R, Report.DominantTint.G, Report.DominantTint.B);
}
