// Copyright (c) PHONK AI Collective. Licensed under the repository LICENSE.
// UE 5.7.4 compliant build script for the PHONK AI editor plugin.

using UnrealBuildTool;
using System.IO;

public class PHONKAI : ModuleRules
{
	public PHONKAI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		IWYUSupport = IWYUSupport.Full;
		bUseUnity = false;
		CppStandard = CppStandardVersion.Cpp20;

		// IWYU is enforced on UE 5.7 — include-what-you-use everywhere.
		bLegacyPublicIncludePaths = false;

		PublicIncludePaths.AddRange(new string[]
		{
			Path.Combine(ModuleDirectory, "Public"),
		});

		PrivateIncludePaths.AddRange(new string[]
		{
			Path.Combine(ModuleDirectory, "Private"),
		});

		// Runtime dependencies exposed to consumers of this module.
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"Slate",
			"SlateCore",
			"UMG",
			"HTTP",
			"Json",
			"JsonUtilities",
			"DeveloperSettings"
		});

		// Editor / tooling dependencies (this is an Editor-type module).
		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Projects",
			"EditorStyle",
			"EditorSubsystem",
			"UnrealEd",
			"LevelEditor",
			"ToolMenus",
			"WorkspaceMenuStructure",
			"EditorScriptingUtilities",
			"Blutility",
			"UMGEditor",
			"PropertyEditor",
			"ApplicationCore",
			"AssetRegistry",
			"AssetTools",
			"ContentBrowser",
			"ContentBrowserData",
			"MainFrame",
			"PythonScriptPlugin",
			"RHI",
			"RenderCore",
			"MaterialEditor",
			"BlueprintGraph",
			"Kismet",
			"KismetCompiler",
			"ToolWidgets"
		});

		// Platform specific
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			// Enable Windows TTS (SAPI) via the OS, wired at runtime through PhonkTTS.
			PublicSystemLibraries.Add("sapi.lib");
		}

		// Strict compile flags for commercial-grade output.
		bEnableNonInlinedGenCppWarnings = true;
		bValidateFormatStrings = true;
	}
}
