// Copyright (c) PHONK AI Collective.
#include "PhonkAIOracle.h"
#include "PHONKAI.h"
#include "PhonkAISettings.h"
#include "Subsystems/EditorActorSubsystem.h"
#include "Editor.h"
#include "GameFramework/Actor.h"
#include "Components/ActorComponent.h"
#include "Engine/Selection.h"
#include "Misc/OutputDevice.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Interfaces/IPluginManager.h"

/** Output-device tap that streams engine log lines into the Oracle ring buffer. */
class FPhonkOracleLogTap final : public FOutputDevice
{
public:
	explicit FPhonkOracleLogTap(UPhonkAIOracleSubsystem* InOwner) : Owner(InOwner) {}

	virtual void Serialize(const TCHAR* V, ELogVerbosity::Type Verbosity, const FName& Category) override
	{
		if (Owner.IsValid() && V)
		{
			Owner->PushLogLine(FString::Printf(TEXT("[%s] %s"), *Category.ToString(), V));
		}
	}

	virtual bool CanBeUsedOnAnyThread() const override { return true; }
	virtual bool CanBeUsedOnMultipleThreads() const override { return true; }
	virtual bool CanBeUsedOnPanicThread() const override { return false; }

private:
	TWeakObjectPtr<UPhonkAIOracleSubsystem> Owner;
};

void UPhonkAIOracleSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const int32 Capacity = FMath::Max(20, UPhonkAISettings::GetChecked()->OutputLogLinesToInject);
	LogRing.Reserve(Capacity);

	LogTap = MakeUnique<FPhonkOracleLogTap>(this);
	if (GLog)
	{
		GLog->AddOutputDevice(LogTap.Get());
	}

	UE_LOG(LogPHONKAI, Log, TEXT("PHONK AI Oracle :: Online."));
}

void UPhonkAIOracleSubsystem::Deinitialize()
{
	if (GLog && LogTap.IsValid())
	{
		GLog->RemoveOutputDevice(LogTap.Get());
	}
	LogTap.Reset();
	Super::Deinitialize();
}

void UPhonkAIOracleSubsystem::PushLogLine(const FString& Line)
{
	FScopeLock Lock(&LogMutex);
	const int32 Cap = FMath::Max(20, UPhonkAISettings::GetChecked()->OutputLogLinesToInject);
	while (LogRing.Num() >= Cap)
	{
		LogRing.PopFront();
	}
	LogRing.Add(Line);
}

FString UPhonkAIOracleSubsystem::SnapshotOutputLog() const
{
	FScopeLock Lock(&LogMutex);
	FString Out;
	Out.Reserve(LogRing.Num() * 80);
	for (const FString& Line : LogRing)
	{
		Out.Append(Line);
		Out.AppendChar('\n');
	}
	return Out;
}

void UPhonkAIOracleSubsystem::RecordAssetTouch(const FString& AssetPath, const FString& AssetClass)
{
	FScopeLock Lock(&AssetMutex);
	const int32 Cap = FMath::Max(1, UPhonkAISettings::GetChecked()->AssetSlidingWindowSize);

	RecentAssets.RemoveAll([&AssetPath](const FPhonkAssetTouch& A) { return A.AssetPath == AssetPath; });

	FPhonkAssetTouch Touch;
	Touch.AssetPath = AssetPath;
	Touch.AssetClass = AssetClass;
	Touch.TouchedAt = FDateTime::UtcNow();
	RecentAssets.Insert(Touch, 0);

	while (RecentAssets.Num() > Cap)
	{
		RecentAssets.Pop();
	}
}

TArray<FPhonkAssetTouch> UPhonkAIOracleSubsystem::GetRecentAssets() const
{
	FScopeLock Lock(&AssetMutex);
	return RecentAssets;
}

FString UPhonkAIOracleSubsystem::SnapshotSceneHierarchy(int32 MaxActors) const
{
	FString Out;

	// UE 5.7: Prefer UEditorActorSubsystem over the deprecated UEditorLevelLibrary facade.
	UEditorActorSubsystem* ActorSubsystem = GEditor ? GEditor->GetEditorSubsystem<UEditorActorSubsystem>() : nullptr;
	if (!ActorSubsystem)
	{
		return TEXT("[scene] (editor subsystem unavailable)");
	}

	const TArray<AActor*> AllActors = ActorSubsystem->GetAllLevelActors();
	Out += FString::Printf(TEXT("[scene] ActorCount=%d (capped at %d)\n"), AllActors.Num(), MaxActors);

	const int32 Limit = FMath::Min(AllActors.Num(), MaxActors);
	for (int32 i = 0; i < Limit; ++i)
	{
		const AActor* Actor = AllActors[i];
		if (!IsValid(Actor)) continue;

		const FVector Loc = Actor->GetActorLocation();
		const FRotator Rot = Actor->GetActorRotation();

		Out += FString::Printf(TEXT("  - %s (%s) @ (%.0f,%.0f,%.0f) rot(%.0f,%.0f,%.0f)"),
			*Actor->GetActorNameOrLabel(),
			*Actor->GetClass()->GetName(),
			Loc.X, Loc.Y, Loc.Z, Rot.Pitch, Rot.Yaw, Rot.Roll);

		TArray<UActorComponent*> Comps;
		Actor->GetComponents(Comps);
		if (Comps.Num() > 0)
		{
			TArray<FString> CompNames;
			CompNames.Reserve(Comps.Num());
			for (const UActorComponent* C : Comps)
			{
				if (IsValid(C)) CompNames.Add(C->GetClass()->GetName());
			}
			Out += FString::Printf(TEXT("    components: %s"), *FString::Join(CompNames, TEXT(", ")));
		}
		Out.AppendChar('\n');
	}
	return Out;
}

FString UPhonkAIOracleSubsystem::LoadFewShotSnippets() const
{
	const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("PHONKAI"));
	if (!Plugin.IsValid())
	{
		return FString();
	}
	const FString PyDir = FPaths::Combine(Plugin->GetContentDir(), TEXT("Python"));
	if (!IFileManager::Get().DirectoryExists(*PyDir))
	{
		return FString();
	}

	TArray<FString> PyFiles;
	IFileManager::Get().FindFilesRecursive(PyFiles, *PyDir, TEXT("*.py"), true, false);

	FString Combined;
	Combined.Reserve(8 * 1024);
	for (const FString& File : PyFiles)
	{
		FString Content;
		if (FFileHelper::LoadFileToString(Content, *File))
		{
			Combined += FString::Printf(TEXT("### %s\n"), *FPaths::GetCleanFilename(File));
			Combined += Content;
			Combined += TEXT("\n\n");
		}
	}
	return Combined;
}

FString UPhonkAIOracleSubsystem::BuildContext() const
{
	FString Ctx;
	Ctx.Reserve(16 * 1024);

	Ctx += TEXT("# PHONK AI Oracle Context\n");
	Ctx += TEXT("## Scene Hierarchy\n");
	Ctx += SnapshotSceneHierarchy();
	Ctx += TEXT("\n## Output Log (tail)\n");
	Ctx += SnapshotOutputLog();

	Ctx += TEXT("\n## Recent Assets (sliding window)\n");
	for (const FPhonkAssetTouch& T : GetRecentAssets())
	{
		Ctx += FString::Printf(TEXT("  - %s (%s) @ %s\n"),
			*T.AssetPath, *T.AssetClass, *T.TouchedAt.ToIso8601());
	}

	Ctx += TEXT("\n## Few-Shot Python Snippets\n");
	Ctx += LoadFewShotSnippets();

	return Ctx;
}
