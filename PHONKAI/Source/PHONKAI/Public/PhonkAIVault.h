// Copyright (c) PHONK AI Collective.
#pragma once

#include "CoreMinimal.h"
#include "PhonkAITypes.h"
#include "PhonkAIVault.generated.h"

/**
 * Secure API-key vault.
 *
 * Keys are stored in the per-project editor ini via GConfig with a light
 * XOR-obfuscation + base64 layer so they are not pasted in plain text.
 * This is NOT enterprise cryptography — it is "don't screenshot my key"
 * protection. For hardened storage, swap the transform with the platform
 * secure-storage API (DPAPI / Keychain / libsecret).
 */
UCLASS()
class PHONKAI_API UPhonkAIVault : public UObject
{
	GENERATED_BODY()

public:
	static FString GetApiKey(EPhonkAIProvider Provider);
	static void SetApiKey(EPhonkAIProvider Provider, const FString& PlainKey);
	static void ClearApiKey(EPhonkAIProvider Provider);
	static bool HasApiKey(EPhonkAIProvider Provider);

private:
	static FString ProviderSectionName(EPhonkAIProvider Provider);
	static FString Obfuscate(const FString& In);
	static FString Deobfuscate(const FString& In);
};
