// Copyright (c) PHONK AI Collective.
// UE 5.7.4 commercial-grade PHONK AI widget base — implementation.

#include "PHONKAIWidgetBase.h"

#include "PHONKAI.h"
#include "PhonkAIBridge.h"
#include "PhonkAIOracle.h"
#include "PhonkAIPython.h"
#include "PhonkAISettings.h"
#include "PhonkAIVault.h"
#include "PhonkAIPresets.h"
#include "PhonkAIBugWatch.h"
#include "PhonkAIEvolution.h"
#include "PhonkAIGhostPreview.h"
#include "PhonkAIRadar.h"
#include "PhonkAITemboSync.h"
#include "PhonkAIThought.h"
#include "PhonkAIEmpathy.h"
#include "Async/AsyncWork.h"

#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ComboBoxString.h"
#include "Components/EditableTextBox.h"
#include "Components/Image.h"
#include "Components/MultiLineEditableTextBox.h"
#include "Components/RichTextBlock.h"

#include "Editor.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Styling/SlateBrush.h"

#define LOCTEXT_NAMESPACE "PHONKAIWidgetBase"

namespace PhonkWidgetPrivate
{
	static FString ProviderToString(EPhonkAIProvider P)
	{
		switch (P)
		{
		case EPhonkAIProvider::OpenAI:   return TEXT("OpenAI");
		case EPhonkAIProvider::Claude:   return TEXT("Claude");
		case EPhonkAIProvider::Gemini:   return TEXT("Gemini");
		case EPhonkAIProvider::LocalLLM: return TEXT("Local LLM");
		}
		return TEXT("Unknown");
	}

	static EPhonkAIProvider ProviderFromString(const FString& S)
	{
		if (S == TEXT("OpenAI"))    return EPhonkAIProvider::OpenAI;
		if (S == TEXT("Claude"))    return EPhonkAIProvider::Claude;
		if (S == TEXT("Gemini"))    return EPhonkAIProvider::Gemini;
		if (S == TEXT("Local LLM")) return EPhonkAIProvider::LocalLLM;
		return EPhonkAIProvider::Claude;
	}

	/**
	 * Very small Arabic-range heuristic. Full ICU bidi lives in the Slate text
	 * shaper — this just decides overall flow direction for the container.
	 */
	static bool ContainsRTLText(const FString& S)
	{
		for (const TCHAR C : S)
		{
			if ((C >= 0x0590 && C <= 0x08FF) || (C >= 0xFB1D && C <= 0xFEFC))
			{
				return true;
			}
		}
		return false;
	}
}

UPHONKAIWidgetBase::UPHONKAIWidgetBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
}

void UPHONKAIWidgetBase::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (GEditor)
	{
		CachedBridge    = GEditor->GetEditorSubsystem<UPhonkAIBridgeSubsystem>();
		CachedOracle    = GEditor->GetEditorSubsystem<UPhonkAIOracleSubsystem>();
		CachedPython    = GEditor->GetEditorSubsystem<UPhonkAIPythonSubsystem>();
		CachedBugWatch  = GEditor->GetEditorSubsystem<UPhonkAIBugWatchSubsystem>();
		CachedEvolution = GEditor->GetEditorSubsystem<UPhonkAIEvolutionSubsystem>();
		CachedGhost     = GEditor->GetEditorSubsystem<UPhonkAIGhostPreviewSubsystem>();
		CachedRadar     = GEditor->GetEditorSubsystem<UPhonkAIRadarSubsystem>();
		CachedTembo     = GEditor->GetEditorSubsystem<UPhonkAITemboSyncSubsystem>();
	}

	if (const UPhonkAISettings* Settings = UPhonkAISettings::GetChecked())
	{
		CurrentProvider = Settings->DefaultProvider;
	}
}

void UPHONKAIWidgetBase::NativeConstruct()
{
	Super::NativeConstruct();

	if (CachedBridge)
	{
		CachedBridge->OnStatusChanged.AddDynamic(this, &UPHONKAIWidgetBase::HandleStatusChanged);
		CachedBridge->OnResponse.AddDynamic(this, &UPHONKAIWidgetBase::HandleResponse);
	}

	if (SubmitButton)
	{
		SubmitButton->OnClicked.AddDynamic(this, &UPHONKAIWidgetBase::HandleSubmitClicked);
	}

	BuildProviderDropdown();
	ApplyGlassMorphismStyling();
	ApplyRTLIfNeeded();

	// Initial LED state.
	HandleStatusChanged(CachedBridge ? CachedBridge->GetStatus() : EPhonkAIStatus::Offline);
}

void UPHONKAIWidgetBase::NativeDestruct()
{
	if (CachedBridge)
	{
		CachedBridge->OnStatusChanged.RemoveDynamic(this, &UPHONKAIWidgetBase::HandleStatusChanged);
		CachedBridge->OnResponse.RemoveDynamic(this, &UPHONKAIWidgetBase::HandleResponse);
	}
	if (SubmitButton)
	{
		SubmitButton->OnClicked.RemoveDynamic(this, &UPHONKAIWidgetBase::HandleSubmitClicked);
	}

	Super::NativeDestruct();
}

void UPHONKAIWidgetBase::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyGlassMorphismStyling();
}

void UPHONKAIWidgetBase::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	DriveProcessingPulse(InDeltaTime);
}

// ─────────────────────────────────────────────────────────────────────────────
// Public API
// ─────────────────────────────────────────────────────────────────────────────

void UPHONKAIWidgetBase::SubmitUserPrompt()
{
	if (!CachedBridge || !PromptInput) return;

	const FString UserText = PromptInput->GetText().ToString().TrimStartAndEnd();
	if (UserText.IsEmpty()) return;

	AppendToTranscript(EPhonkAIRole::User, UserText);

	FPhonkAIRequest Req;
	Req.Provider = CurrentProvider;
	Req.Temperature = UPhonkAISettings::GetChecked()->DefaultTemperature;
	if (CachedOracle)
	{
		Req.OracleContext = CachedOracle->BuildContext();
	}

	// Keep prior turns so the model has conversational memory.
	ConversationHistory.Add({ EPhonkAIRole::User, UserText, FDateTime::UtcNow() });
	Req.Messages = ConversationHistory;

	CachedBridge->Send(Req);
	PromptInput->SetText(FText::GetEmpty());
}

void UPHONKAIWidgetBase::SelectProvider(EPhonkAIProvider NewProvider)
{
	CurrentProvider = NewProvider;
}

void UPHONKAIWidgetBase::SetApiKeyForCurrentProvider(const FString& PlainKey)
{
	if (PlainKey.IsEmpty())
	{
		UPhonkAIVault::ClearApiKey(CurrentProvider);
	}
	else
	{
		UPhonkAIVault::SetApiKey(CurrentProvider, PlainKey);
	}
}

void UPHONKAIWidgetBase::RunPresetOptimizeScene()         { UPhonkAIPresets::OptimizeScene(); }
void UPHONKAIWidgetBase::RunPresetBlueprintDoctor()       { UPhonkAIPresets::BlueprintDoctor(); }
void UPHONKAIWidgetBase::RunPresetAutoCleanContentBrowser(){ UPhonkAIPresets::AutoCleanContentBrowser(); }
void UPHONKAIWidgetBase::RunPresetProjectWiki()           { UPhonkAIPresets::GenerateProjectWiki(); }

void UPHONKAIWidgetBase::ToggleRTL()
{
	if (UPhonkAISettings* Settings = GetMutableDefault<UPhonkAISettings>())
	{
		Settings->bEnableRTL = !Settings->bEnableRTL;
		Settings->SaveConfig();
	}
	ApplyRTLIfNeeded();
}

void UPHONKAIWidgetBase::SpeakLastResponse()
{
	if (!LastAssistantMarkdown.IsEmpty())
	{
		InvokeTTS(LastAssistantMarkdown);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// Sentient features
// ─────────────────────────────────────────────────────────────────────────────

void UPHONKAIWidgetBase::SubmitUserPromptAsync()
{
	if (!CachedBridge || !PromptInput) return;

	const FString UserText = PromptInput->GetText().ToString().TrimStartAndEnd();
	if (UserText.IsEmpty()) return;

	AppendToTranscript(EPhonkAIRole::User, UserText);
	ConversationHistory.Add({ EPhonkAIRole::User, UserText, FDateTime::UtcNow() });
	PromptInput->SetText(FText::GetEmpty());

	// Snapshot oracle context on the Game Thread, then build the rest off-thread.
	const FString OracleSnap = CachedOracle ? CachedOracle->BuildContext() : FString();
	TArray<FPhonkAIMessage> HistSnap = ConversationHistory;

	TWeakObjectPtr<UPHONKAIWidgetBase> Weak(this);
	FPhonkThoughtCompleted OnDone;
	OnDone.BindLambda([Weak](FPhonkThoughtOutput Out)
	{
		if (!Weak.IsValid()) return;
		UPHONKAIWidgetBase* Self = Weak.Get();

		FPhonkAIRequest Req;
		Req.Provider = Self->CurrentProvider;
		Req.Temperature = UPhonkAISettings::GetChecked()->DefaultTemperature;
		Req.OracleContext = MoveTemp(Out.AssembledContext);
		Req.Messages = MoveTemp(Out.TrimmedHistory);
		UE_LOG(LogPHONKAI, Log, TEXT("PHONK AI Thought :: assembled in %.2f ms (%d tokens)."),
			Out.ElapsedMs, Out.ApproxTokenBudget);
		Self->CachedBridge->Send(Req);
	});

	auto* Task = new FAsyncTask<FPhonkAIThoughtTask>(
		OracleSnap, MoveTemp(HistSnap), /*MaxContextChars=*/ 48 * 1024, MoveTemp(OnDone));
	Task->StartBackgroundTask();
	// Task self-destructs when DoWork returns — the final delegate runs on Game Thread
	// via AsyncTask inside FPhonkAIThoughtTask::DoWork.
}

void UPHONKAIWidgetBase::RequestOneClickFix()
{
	if (CachedBugWatch) CachedBugWatch->RequestOneClickFix();
}

void UPHONKAIWidgetBase::SearchAssetsSemantic(const FString& Query)
{
	if (!CachedRadar || !CachedBridge) return;

	const TArray<FPhonkRadarHit> Hits = CachedRadar->Search(Query, 10);
	const FString Formatted = CachedRadar->FormatForContext(Hits);
	AppendToTranscript(EPhonkAIRole::Tool, Formatted);

	// Feed the hits back to the LLM so it can reason about them.
	const FString Prompt = FString::Printf(TEXT(
		"User searched for: '%s'. Here are the semantic asset matches. Explain "
		"which of these best fit, and if the user likely meant something else, "
		"propose what to search for instead.\n\n%s"), *Query, *Formatted);
	CachedBridge->Ask(Prompt);
}

void UPHONKAIWidgetBase::CommitGhostPreview(bool bCommit)
{
	if (CachedGhost) CachedGhost->Resolve(bCommit);
}

void UPHONKAIWidgetBase::TemboSyncPush()
{
	if (CachedTembo) CachedTembo->Push();
}

void UPHONKAIWidgetBase::TemboSyncPull()
{
	if (CachedTembo) CachedTembo->Pull();
}

// ─────────────────────────────────────────────────────────────────────────────
// Handlers
// ─────────────────────────────────────────────────────────────────────────────

void UPHONKAIWidgetBase::HandleSubmitClicked()
{
	SubmitUserPrompt();
}

void UPHONKAIWidgetBase::HandleProviderSelection(FString SelectedItem, ESelectInfo::Type /*SelectionType*/)
{
	CurrentProvider = PhonkWidgetPrivate::ProviderFromString(SelectedItem);
}

void UPHONKAIWidgetBase::HandleStatusChanged(EPhonkAIStatus NewStatus)
{
	const FLinearColor Color = ColorForStatus(NewStatus);

	if (StatusLED)
	{
		StatusLED->SetColorAndOpacity(Color);
	}

	OnStatusPulse(NewStatus, Color);
}

void UPHONKAIWidgetBase::HandleResponse(const FPhonkAIResponse& Response)
{
	if (!Response.bSuccess)
	{
		AppendToTranscript(EPhonkAIRole::Assistant,
			FString::Printf(TEXT("**[ERROR]** %s"), *Response.ErrorMessage));
		return;
	}

	LastAssistantMarkdown = Response.Content;
	ConversationHistory.Add({ EPhonkAIRole::Assistant, Response.Content, FDateTime::UtcNow() });
	AppendToTranscript(EPhonkAIRole::Assistant, Response.Content);
	OnAssistantMessage(Response.Content);

	// Agent Mode: extract [PYTHON] blocks and execute them in a sandbox.
	// FScopedTransaction inside UPhonkAIPythonSubsystem guarantees Ctrl+Z support.
	if (CachedPython && UPhonkAISettings::GetChecked()->bEnablePythonSandbox)
	{
		const TArray<FString> Blocks = UPhonkAIPythonSubsystem::ExtractPythonBlocks(Response.Content);
		for (const FString& Block : Blocks)
		{
			const FString TxLabel = TEXT("PHONK AI Agent");
			const FPhonkPythonResult R = CachedPython->ExecuteScript(Block, TxLabel);
			if (!R.bSuccess)
			{
				AppendToTranscript(EPhonkAIRole::Tool,
					FString::Printf(TEXT("**[python error]** %s"), *R.Error));
			}
			else
			{
				AppendToTranscript(EPhonkAIRole::Tool, TEXT("*Python block executed within a Ctrl+Z transaction.*"));
				if (CachedEvolution && UPhonkAISettings::GetChecked()->bEnableEvolutionLog)
				{
					CachedEvolution->NotePhonkAction(TxLabel, Block.Left(200));
				}
			}
		}
	}

	if (UPhonkAISettings::GetChecked()->bEnableTTS)
	{
		InvokeTTS(Response.Content);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// Styling / helpers
// ─────────────────────────────────────────────────────────────────────────────

void UPHONKAIWidgetBase::ApplyGlassMorphismStyling()
{
	if (!RootGlass) return;

	// Cyberpunk dark, translucent, 12 px rounded — baseline palette.
	FSlateBrush Brush;
	Brush.TintColor = FSlateColor(FLinearColor(0.04f, 0.05f, 0.08f, 0.72f));
	Brush.OutlineSettings.CornerRadii = FVector4(GlassCornerRadius);
	Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
	Brush.OutlineSettings.Width = 1.0f;
	Brush.OutlineSettings.Color = FSlateColor(FLinearColor(0.0f, 1.0f, 0.64f, 0.35f));
	Brush.DrawAs = ESlateBrushDrawType::RoundedBox;

	RootGlass->SetBrush(Brush);
	RootGlass->SetPadding(FMargin(14.0f));
}

void UPHONKAIWidgetBase::BuildProviderDropdown()
{
	if (!ProviderSelector) return;

	ProviderSelector->ClearOptions();
	ProviderSelector->AddOption(TEXT("OpenAI"));
	ProviderSelector->AddOption(TEXT("Claude"));
	ProviderSelector->AddOption(TEXT("Gemini"));
	ProviderSelector->AddOption(TEXT("Local LLM"));

	ProviderSelector->SetSelectedOption(PhonkWidgetPrivate::ProviderToString(CurrentProvider));
	ProviderSelector->OnSelectionChanged.AddDynamic(this, &UPHONKAIWidgetBase::HandleProviderSelection);
}

void UPHONKAIWidgetBase::ApplyRTLIfNeeded()
{
	const bool bRTL = UPhonkAISettings::GetChecked()->bEnableRTL;
	if (!GetCachedWidget().IsValid()) return;

	GetCachedWidget()->SetFlowDirectionPreference(
		bRTL ? EFlowDirectionPreference::RightToLeft : EFlowDirectionPreference::LeftToRight);
}

void UPHONKAIWidgetBase::DriveProcessingPulse(float InDeltaTime)
{
	if (!CachedBridge || CachedBridge->GetStatus() != EPhonkAIStatus::Processing) return;

	PulseAccumulatorSeconds += InDeltaTime;
	const float Phase = FMath::Sin(PulseAccumulatorSeconds * ProcessingPulseHz * 2.0f * PI);
	const float Raw = 0.5f + 0.5f * Phase;
	// Cubic easing gives the high-frequency neon pulse a smoother, more
	// expensive-looking decay instead of a raw sinusoid.
	const float Normalized = UPhonkAIEmpathy::EaseInOutCubic(Raw);

	if (StatusLED)
	{
		FLinearColor Color = NeonProcessing;
		Color.A = FMath::Lerp(0.35f, 1.0f, Normalized);
		StatusLED->SetColorAndOpacity(Color);
	}
	OnProcessingPulse(Normalized);
}

void UPHONKAIWidgetBase::AppendToTranscript(EPhonkAIRole Role, const FString& Text)
{
	if (!ChatTranscript) return;

	const TCHAR* RolePrefix = TEXT("");
	switch (Role)
	{
	case EPhonkAIRole::User:       RolePrefix = TEXT("**you** — "); break;
	case EPhonkAIRole::Assistant:  RolePrefix = TEXT("**phonk** — "); break;
	case EPhonkAIRole::Tool:       RolePrefix = TEXT("**tool** — "); break;
	case EPhonkAIRole::System:     RolePrefix = TEXT("**system** — "); break;
	}

	const FString Line = FString::Printf(TEXT("\n%s%s\n"), RolePrefix, *Text);
	const FString Existing = ChatTranscript->GetText().ToString();
	ChatTranscript->SetText(FText::FromString(Existing + Line));

	// Auto-mirror paragraph direction if the user wrote in Arabic.
	if (PhonkWidgetPrivate::ContainsRTLText(Text) && !UPhonkAISettings::GetChecked()->bEnableRTL)
	{
		if (GetCachedWidget().IsValid())
		{
			GetCachedWidget()->SetFlowDirectionPreference(EFlowDirectionPreference::RightToLeft);
		}
	}
}

FLinearColor UPHONKAIWidgetBase::ColorForStatus(EPhonkAIStatus Status) const
{
	switch (Status)
	{
	case EPhonkAIStatus::Online:     return NeonOnline;
	case EPhonkAIStatus::Offline:    return NeonOffline;
	case EPhonkAIStatus::Processing: return NeonProcessing;
	case EPhonkAIStatus::Error:      return NeonError;
	}
	return NeonOffline;
}

void UPHONKAIWidgetBase::InvokeTTS(const FString& Text) const
{
	if (!CachedPython || !UPhonkAISettings::GetChecked()->bEnableTTS) return;

	// Cross-platform fallback: call through Python since PythonScriptPlugin is
	// already a hard dependency. On Windows, pyttsx3 (if installed by the user)
	// drives SAPI; on macOS the 'say' command is shelled; on Linux, espeak.
	const FString EscapedText = Text.Replace(TEXT("\""), TEXT("\\\""))
	                                .Replace(TEXT("\n"), TEXT(" "));
	const FString Script = FString::Printf(TEXT(
		"import sys, subprocess, shutil\n"
		"text = \"\"\"%s\"\"\"\n"
		"try:\n"
		"    import pyttsx3\n"
		"    e = pyttsx3.init(); e.say(text); e.runAndWait()\n"
		"except Exception:\n"
		"    if sys.platform == 'darwin' and shutil.which('say'):\n"
		"        subprocess.Popen(['say', text])\n"
		"    elif shutil.which('espeak'):\n"
		"        subprocess.Popen(['espeak', text])\n"
	), *EscapedText);

	// Cast away constness for the one-shot play — we never mutate widget state.
	const_cast<UPhonkAIPythonSubsystem*>(CachedPython.Get())
		->ExecuteScript(Script, TEXT("PHONK AI TTS"));
}

#undef LOCTEXT_NAMESPACE
