// Copyright (c) PHONK AI Collective.

#include "PHONKAI.h"
#include "Modules/ModuleManager.h"
#include "ToolMenus.h"
#include "LevelEditor.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Framework/Commands/UICommandList.h"
#include "Framework/Commands/Commands.h"
#include "Widgets/Docking/SDockTab.h"
#include "WorkspaceMenuStructure.h"
#include "WorkspaceMenuStructureModule.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

DEFINE_LOG_CATEGORY(LogPHONKAI);

#define LOCTEXT_NAMESPACE "FPHONKAIModule"

namespace PhonkAI
{
	static const FName PhonkAITabName(TEXT("PhonkAIDock"));
}

FPHONKAIModule& FPHONKAIModule::Get()
{
	return FModuleManager::LoadModuleChecked<FPHONKAIModule>("PHONKAI");
}

bool FPHONKAIModule::IsAvailable()
{
	return FModuleManager::Get().IsModuleLoaded("PHONKAI");
}

void FPHONKAIModule::StartupModule()
{
	UE_LOG(LogPHONKAI, Log, TEXT("PHONK AI :: Igniting neon core…"));

	ToolMenusHandle = UToolMenus::RegisterStartupCallback(
		FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FPHONKAIModule::RegisterMenus));

	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(
		PhonkAI::PhonkAITabName,
		FOnSpawnTab::CreateLambda([](const FSpawnTabArgs& Args) -> TSharedRef<SDockTab>
		{
			return SNew(SDockTab)
				.TabRole(ETabRole::NomadTab)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(12.0f)
					[
						SNew(STextBlock).Text(LOCTEXT("PhonkTagline",
							"PHONK AI — host the UPHONKAIWidgetBase widget here from UMG."))
					]
				];
		}))
		.SetDisplayName(LOCTEXT("PhonkAITabTitle", "PHONK AI"))
		.SetTooltipText(LOCTEXT("PhonkAITabTooltip", "Open the PHONK AI control deck."))
		.SetGroup(WorkspaceMenu::GetMenuStructure().GetToolsCategory());
}

void FPHONKAIModule::ShutdownModule()
{
	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);

	if (FGlobalTabmanager::Get()->HasTabSpawner(PhonkAI::PhonkAITabName))
	{
		FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(PhonkAI::PhonkAITabName);
	}

	UE_LOG(LogPHONKAI, Log, TEXT("PHONK AI :: Neon core offline."));
}

void FPHONKAIModule::OpenPhonkAIDock()
{
	FGlobalTabmanager::Get()->TryInvokeTab(PhonkAI::PhonkAITabName);
}

void FPHONKAIModule::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	if (UToolMenu* WindowMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Window"))
	{
		FToolMenuSection& Section = WindowMenu->FindOrAddSection("PhonkAI");
		Section.Label = LOCTEXT("PhonkSection", "PHONK AI");
		Section.AddMenuEntry(
			"OpenPhonkAI",
			LOCTEXT("OpenPhonk", "Open PHONK AI"),
			LOCTEXT("OpenPhonkTooltip", "Open the PHONK AI neon console."),
			FSlateIcon(),
			FUIAction(FExecuteAction::CreateRaw(this, &FPHONKAIModule::OpenPhonkAIDock)));
	}
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FPHONKAIModule, PHONKAI)
