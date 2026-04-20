// Copyright (c) PHONK AI Collective.
#include "PhonkAIPresets.h"
#include "PhonkAIBridge.h"
#include "Editor.h"

void UPhonkAIPresets::FireAsk(const FString& Prompt)
{
	if (!GEditor) return;
	if (UPhonkAIBridgeSubsystem* Bridge = GEditor->GetEditorSubsystem<UPhonkAIBridgeSubsystem>())
	{
		Bridge->Ask(Prompt);
	}
}

void UPhonkAIPresets::OptimizeScene()
{
	FireAsk(TEXT(
		"Analyze the current UE 5.7 scene (see Oracle context). Identify the 5 highest-"
		"impact optimization opportunities (LOD, Nanite eligibility, instancing, "
		"lighting, occlusion). For each, propose a [PYTHON] block that applies the fix "
		"through unreal.EditorActorSubsystem and unreal.EditorAssetLibrary — never use "
		"deprecated EditorLevelLibrary APIs."));
}

void UPhonkAIPresets::BlueprintDoctor()
{
	FireAsk(TEXT(
		"Act as the Blueprint Doctor. Inspect the currently open Blueprint (surface it "
		"via Oracle context). Flag anti-patterns (tick abuse, cast storms, hard refs, "
		"unused nodes). Return a concise triage list, then a [PYTHON] block that opens "
		"the offending assets via unreal.EditorAssetLibrary.load_asset."));
}

void UPhonkAIPresets::AutoCleanContentBrowser()
{
	FireAsk(TEXT(
		"Scan /Game for unused assets (use unreal.AssetRegistryHelpers and reference "
		"lookups). Produce a [PYTHON] block that prints a report of orphaned assets — "
		"do NOT delete anything. User must confirm manually."));
}

void UPhonkAIPresets::GenerateProjectWiki()
{
	FireAsk(TEXT(
		"Generate a Markdown project wiki: modules, major Blueprint classes, level "
		"overview, input mappings, and build config. Use Oracle scene + asset context. "
		"Emit a [PYTHON] block that writes the result to Saved/PhonkAI/Wiki.md using "
		"unreal.Paths.project_saved_dir()."));
}

void UPhonkAIPresets::MaterialOracle()
{
	FireAsk(TEXT(
		"You are the Material Oracle. Given the currently open Material (Oracle "
		"context will include the active material asset), return: (1) an analysis "
		"of its node graph, (2) suggested HLSL snippets for a Custom node that would "
		"replace the last 3 nodes more efficiently, (3) a [PYTHON] block that adds "
		"a comment node annotating the suggestion."));
}

void UPhonkAIPresets::BlueprintOracle()
{
	FireAsk(TEXT(
		"You are the Blueprint Oracle. Given the currently open Blueprint graph "
		"(Oracle context), propose a refactor: identify a node cluster that could be "
		"promoted to a function, and emit a [PYTHON] block using "
		"unreal.BlueprintEditorLibrary to compile and save the asset after your edits."));
}
