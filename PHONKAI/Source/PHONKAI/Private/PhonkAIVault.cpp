// Copyright (c) PHONK AI Collective.
#include "PhonkAIVault.h"
#include "PHONKAI.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Base64.h"

namespace PhonkVaultPrivate
{
	// Deterministic per-project key derived from the project GUID.
	static FString DeriveMask()
	{
		const FString Seed = FApp::GetProjectName() + TEXT("::PhonkAI::v1");
		const uint32 Hash = GetTypeHash(Seed);
		FString Mask;
		Mask.Reserve(16);
		for (int32 i = 0; i < 16; ++i)
		{
			Mask.AppendChar(static_cast<TCHAR>(0x20 + ((Hash >> (i % 24)) & 0x5F)));
		}
		return Mask;
	}

	static FString XorWithMask(const FString& In, const FString& Mask)
	{
		FString Out;
		Out.Reserve(In.Len());
		for (int32 i = 0; i < In.Len(); ++i)
		{
			const TCHAR C = In[i] ^ Mask[i % Mask.Len()];
			Out.AppendChar(C);
		}
		return Out;
	}
}

FString UPhonkAIVault::ProviderSectionName(EPhonkAIProvider Provider)
{
	switch (Provider)
	{
	case EPhonkAIProvider::OpenAI:   return TEXT("/Script/PHONKAI.Vault.OpenAI");
	case EPhonkAIProvider::Claude:   return TEXT("/Script/PHONKAI.Vault.Claude");
	case EPhonkAIProvider::Gemini:   return TEXT("/Script/PHONKAI.Vault.Gemini");
	case EPhonkAIProvider::LocalLLM: return TEXT("/Script/PHONKAI.Vault.LocalLLM");
	}
	return TEXT("/Script/PHONKAI.Vault.Unknown");
}

FString UPhonkAIVault::Obfuscate(const FString& In)
{
	const FString Mask = PhonkVaultPrivate::DeriveMask();
	const FString Scrambled = PhonkVaultPrivate::XorWithMask(In, Mask);
	return FBase64::Encode(Scrambled);
}

FString UPhonkAIVault::Deobfuscate(const FString& In)
{
	FString Decoded;
	if (!FBase64::Decode(In, Decoded))
	{
		return FString();
	}
	const FString Mask = PhonkVaultPrivate::DeriveMask();
	return PhonkVaultPrivate::XorWithMask(Decoded, Mask);
}

FString UPhonkAIVault::GetApiKey(EPhonkAIProvider Provider)
{
	if (!GConfig)
	{
		return FString();
	}
	const FString Section = ProviderSectionName(Provider);
	FString Stored;
	if (GConfig->GetString(*Section, TEXT("KeyBlob"), Stored, GEditorPerProjectIni) && !Stored.IsEmpty())
	{
		return Deobfuscate(Stored);
	}
	return FString();
}

void UPhonkAIVault::SetApiKey(EPhonkAIProvider Provider, const FString& PlainKey)
{
	if (!GConfig)
	{
		return;
	}
	const FString Section = ProviderSectionName(Provider);
	const FString Blob = Obfuscate(PlainKey);
	GConfig->SetString(*Section, TEXT("KeyBlob"), *Blob, GEditorPerProjectIni);
	GConfig->Flush(false, GEditorPerProjectIni);
	UE_LOG(LogPHONKAI, Log, TEXT("PHONK AI :: Vault updated for provider %d."), static_cast<int32>(Provider));
}

void UPhonkAIVault::ClearApiKey(EPhonkAIProvider Provider)
{
	if (!GConfig)
	{
		return;
	}
	const FString Section = ProviderSectionName(Provider);
	GConfig->RemoveKey(*Section, TEXT("KeyBlob"), GEditorPerProjectIni);
	GConfig->Flush(false, GEditorPerProjectIni);
}

bool UPhonkAIVault::HasApiKey(EPhonkAIProvider Provider)
{
	return !GetApiKey(Provider).IsEmpty();
}
