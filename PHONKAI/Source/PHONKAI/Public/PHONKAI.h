// Copyright (c) PHONK AI Collective.
#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

DECLARE_LOG_CATEGORY_EXTERN(LogPHONKAI, Log, All);

class FPHONKAIModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	static FPHONKAIModule& Get();
	static bool IsAvailable();

private:
	void RegisterMenus();
	void OpenPhonkAIDock();

	TSharedPtr<class FUICommandList> PluginCommands;
	FDelegateHandle ToolMenusHandle;
};
