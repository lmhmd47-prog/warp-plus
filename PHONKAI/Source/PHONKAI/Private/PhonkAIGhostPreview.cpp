// Copyright (c) PHONK AI Collective.
#include "PhonkAIGhostPreview.h"
#include "PHONKAI.h"
#include "Editor.h"
#include "Subsystems/EditorActorSubsystem.h"
#include "Subsystems/EditorAssetSubsystem.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

int32 UPhonkAIGhostPreviewSubsystem::SpawnGhosts(const TArray<FPhonkGhostSpec>& Specs)
{
	UEditorActorSubsystem* ActorSys = GEditor ? GEditor->GetEditorSubsystem<UEditorActorSubsystem>() : nullptr;
	UEditorAssetSubsystem* AssetSys = GEditor ? GEditor->GetEditorSubsystem<UEditorAssetSubsystem>() : nullptr;
	if (!ActorSys || !AssetSys) return 0;

	// Ghost spawns deliberately skip the undo system — they are scaffolding,
	// not real edits. Resolve() either commits (triggers transacted work) or
	// cleans them up silently.
	int32 Count = 0;
	for (const FPhonkGhostSpec& Spec : Specs)
	{
		UStaticMesh* Mesh = Cast<UStaticMesh>(AssetSys->LoadAsset(Spec.MeshAssetPath));
		if (!Mesh) continue;

		AStaticMeshActor* Ghost = Cast<AStaticMeshActor>(
			ActorSys->SpawnActorFromObject(Mesh,
				Spec.WorldTransform.GetLocation(),
				Spec.WorldTransform.GetRotation().Rotator()));
		if (!Ghost) continue;

		Ghost->SetActorLabel(FString::Printf(TEXT("PHONK_GHOST_%d"), Count));
		Ghost->SetActorScale3D(Spec.WorldTransform.GetScale3D());
		Ghost->Tags.Add(FName(TEXT("PhonkGhost")));

		if (UStaticMeshComponent* Smc = Ghost->GetStaticMeshComponent())
		{
			Smc->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			// Tint via a dynamic material instance on slot 0 where possible.
			if (UMaterialInterface* BaseMat = Smc->GetMaterial(0))
			{
				UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat, Smc);
				if (MID)
				{
					MID->SetVectorParameterValue(TEXT("TintColor"), Spec.TintColor);
					Smc->SetMaterial(0, MID);
				}
			}
			Smc->SetRenderCustomDepth(true);
			Smc->SetCustomDepthStencilValue(250); // reserved PHONK stencil ID
		}

		LiveGhosts.Add(Ghost);
		++Count;
	}

	UE_LOG(LogPHONKAI, Log, TEXT("PHONK AI Ghost :: %d preview(s) spawned."), Count);
	return Count;
}

void UPhonkAIGhostPreviewSubsystem::Resolve(bool bCommit)
{
	UEditorActorSubsystem* ActorSys = GEditor ? GEditor->GetEditorSubsystem<UEditorActorSubsystem>() : nullptr;
	if (ActorSys)
	{
		TArray<AActor*> ToDestroy;
		ToDestroy.Reserve(LiveGhosts.Num());
		for (const TObjectPtr<AActor>& G : LiveGhosts)
		{
			if (IsValid(G)) ToDestroy.Add(G.Get());
		}
		if (ToDestroy.Num() > 0) ActorSys->DestroyActors(ToDestroy);
	}
	LiveGhosts.Reset();

	if (OnResolved.IsBound()) OnResolved.Broadcast(bCommit);
}
