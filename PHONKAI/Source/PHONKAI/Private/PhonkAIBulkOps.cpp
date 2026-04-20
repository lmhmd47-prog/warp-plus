// Copyright (c) PHONK AI Collective.
#include "PhonkAIBulkOps.h"
#include "PHONKAI.h"
#include "Editor.h"
#include "Subsystems/EditorActorSubsystem.h"
#include "GameFramework/Actor.h"
#include "ScopedTransaction.h"

namespace PhonkBulkPrivate
{
	static UEditorActorSubsystem* GetActorSys()
	{
		return GEditor ? GEditor->GetEditorSubsystem<UEditorActorSubsystem>() : nullptr;
	}
}

int32 UPhonkAIBulkOps::ApplyTransformDeltas(const TArray<FPhonkActorTransformDelta>& Deltas,
                                            const FString& TransactionLabel)
{
	UEditorActorSubsystem* ActorSys = PhonkBulkPrivate::GetActorSys();
	if (!ActorSys || Deltas.Num() == 0) return 0;

	FScopedTransaction Tx(FText::FromString(TransactionLabel));

	// Build an index by label for O(1) lookup instead of O(N*M) scanning.
	TArray<AActor*> AllActors = ActorSys->GetAllLevelActors();
	TMap<FString, AActor*> ByName;
	ByName.Reserve(AllActors.Num());
	for (AActor* A : AllActors)
	{
		if (IsValid(A)) ByName.Add(A->GetActorNameOrLabel(), A);
	}

	int32 Updated = 0;
	for (const FPhonkActorTransformDelta& D : Deltas)
	{
		AActor** Found = ByName.Find(D.ActorName);
		if (!Found || !IsValid(*Found)) continue;

		AActor* Actor = *Found;
		Actor->Modify();
		Actor->SetActorLocation(Actor->GetActorLocation() + D.LocationDelta, false, nullptr, ETeleportType::TeleportPhysics);
		Actor->SetActorRotation(Actor->GetActorRotation() + D.RotationDelta, ETeleportType::TeleportPhysics);
		const FVector S = Actor->GetActorScale3D();
		Actor->SetActorScale3D(FVector(S.X * D.ScaleMultiplier.X,
		                               S.Y * D.ScaleMultiplier.Y,
		                               S.Z * D.ScaleMultiplier.Z));
		++Updated;
	}

	UE_LOG(LogPHONKAI, Log, TEXT("PHONK AI BulkOps :: ApplyTransformDeltas touched %d actors."), Updated);
	return Updated;
}

int32 UPhonkAIBulkOps::OffsetActorsByTag(FName Tag, FVector Offset, const FString& TransactionLabel)
{
	UEditorActorSubsystem* ActorSys = PhonkBulkPrivate::GetActorSys();
	if (!ActorSys) return 0;

	FScopedTransaction Tx(FText::FromString(TransactionLabel));
	int32 Count = 0;
	for (AActor* A : ActorSys->GetAllLevelActors())
	{
		if (IsValid(A) && A->ActorHasTag(Tag))
		{
			A->Modify();
			A->SetActorLocation(A->GetActorLocation() + Offset, false, nullptr, ETeleportType::TeleportPhysics);
			++Count;
		}
	}
	return Count;
}

int32 UPhonkAIBulkOps::DeleteActorsOfClass(const FString& ClassName, const FString& TransactionLabel)
{
	UEditorActorSubsystem* ActorSys = PhonkBulkPrivate::GetActorSys();
	if (!ActorSys) return 0;

	FScopedTransaction Tx(FText::FromString(TransactionLabel));
	TArray<AActor*> ToKill;
	for (AActor* A : ActorSys->GetAllLevelActors())
	{
		if (IsValid(A) && A->GetClass()->GetName() == ClassName) ToKill.Add(A);
	}
	return ActorSys->DestroyActors(ToKill) ? ToKill.Num() : 0;
}
