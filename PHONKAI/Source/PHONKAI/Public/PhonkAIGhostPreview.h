// Copyright (c) PHONK AI Collective.
// Ghost Implementation — spawns semi-transparent preview actors the user
// confirms before the real, transacted mutation runs. Confirmation either
// commits the real change or cleanly deletes the ghosts.
#pragma once

#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "PhonkAIGhostPreview.generated.h"

class AActor;

USTRUCT(BlueprintType)
struct FPhonkGhostSpec
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI|Ghost") FString MeshAssetPath;
	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI|Ghost") FTransform WorldTransform;
	UPROPERTY(BlueprintReadWrite, Category = "PHONK AI|Ghost") FLinearColor TintColor = FLinearColor(0.0f, 1.0f, 0.64f, 0.35f);
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPhonkGhostOnResolved, bool, bCommitted);

UCLASS()
class PHONKAI_API UPhonkAIGhostPreviewSubsystem : public UEditorSubsystem
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "PHONK AI|Ghost")
	FPhonkGhostOnResolved OnResolved;

	/** Spawn a batch of ghost meshes for confirmation. Returns how many succeeded. */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Ghost")
	int32 SpawnGhosts(const TArray<FPhonkGhostSpec>& Specs);

	/** Remove any live ghosts. If bCommit is true, caller is responsible for
	 *  performing the real (transacted) action. */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Ghost")
	void Resolve(bool bCommit);

	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Ghost")
	bool HasPendingGhosts() const { return LiveGhosts.Num() > 0; }

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<AActor>> LiveGhosts;
};
