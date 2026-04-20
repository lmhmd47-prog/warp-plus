// Copyright (c) PHONK AI Collective.
// UE 5.7.4 commercial-grade PHONK AI widget base.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UObject/ObjectPtr.h"
#include "Components/Widget.h"
#include "Styling/SlateColor.h"
#include "PhonkAITypes.h"
#include "PHONKAIWidgetBase.generated.h"

class UEditableTextBox;
class UMultiLineEditableTextBox;
class URichTextBlock;
class UButton;
class UBorder;
class UComboBoxString;
class UImage;
class UPhonkAIBridgeSubsystem;
class UPhonkAIOracleSubsystem;
class UPhonkAIPythonSubsystem;
class UPhonkAIBugWatchSubsystem;
class UPhonkAIEvolutionSubsystem;
class UPhonkAIGhostPreviewSubsystem;
class UPhonkAIRadarSubsystem;
class UPhonkAITemboSyncSubsystem;

/**
 * UPHONKAIWidgetBase
 *
 * The flagship C++-backed UMG base class. Subclass this in a WBP to lay out
 * the glass-morphism Phonk deck — bind named widgets (see BindWidget metas)
 * and the C++ core drives:
 *   - multi-provider chat through UPhonkAIBridgeSubsystem
 *   - Oracle context injection (scene, logs, recent assets)
 *   - agentic [PYTHON] extraction + sandboxed execution
 *   - neon status LED (Online / Offline / Processing / Error)
 *   - RTL mirroring for Arabic UX
 *   - TTS playback of assistant replies
 *
 * All AI world changes flow through FScopedTransaction via the Python
 * subsystem, so Ctrl+Z is a first-class citizen.
 */
UCLASS(Abstract, BlueprintType, meta = (DisplayName = "PHONK AI Widget Base"))
class PHONKAI_API UPHONKAIWidgetBase : public UUserWidget
{
	GENERATED_BODY()

public:
	UPHONKAIWidgetBase(const FObjectInitializer& ObjectInitializer);

	//~ UUserWidget
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeOnInitialized() override;
	virtual void SynchronizeProperties() override;

	//~ Public API for BP
	UFUNCTION(BlueprintCallable, Category = "PHONK AI")
	void SubmitUserPrompt();

	UFUNCTION(BlueprintCallable, Category = "PHONK AI")
	void SelectProvider(EPhonkAIProvider NewProvider);

	UFUNCTION(BlueprintCallable, Category = "PHONK AI")
	void SetApiKeyForCurrentProvider(const FString& PlainKey);

	UFUNCTION(BlueprintCallable, Category = "PHONK AI")
	void RunPresetOptimizeScene();

	UFUNCTION(BlueprintCallable, Category = "PHONK AI")
	void RunPresetBlueprintDoctor();

	UFUNCTION(BlueprintCallable, Category = "PHONK AI")
	void RunPresetAutoCleanContentBrowser();

	UFUNCTION(BlueprintCallable, Category = "PHONK AI")
	void RunPresetProjectWiki();

	UFUNCTION(BlueprintCallable, Category = "PHONK AI")
	void ToggleRTL();

	UFUNCTION(BlueprintCallable, Category = "PHONK AI")
	void SpeakLastResponse();

	// ── Sentient ──────────────────────────────────────────────────────────

	/** Submit via FAsyncTask-backed thought pipeline — pre-assembles context off-thread. */
	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Sentient")
	void SubmitUserPromptAsync();

	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Sentient")
	void RequestOneClickFix();

	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Sentient")
	void SearchAssetsSemantic(const FString& Query);

	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Sentient")
	void CommitGhostPreview(bool bCommit);

	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Sentient")
	void TemboSyncPush();

	UFUNCTION(BlueprintCallable, Category = "PHONK AI|Sentient")
	void TemboSyncPull();

	//~ BP events subclasses can override for custom feel.
	UFUNCTION(BlueprintImplementableEvent, Category = "PHONK AI")
	void OnStatusPulse(EPhonkAIStatus NewStatus, FLinearColor NeonColor);

	UFUNCTION(BlueprintImplementableEvent, Category = "PHONK AI")
	void OnAssistantMessage(const FString& Markdown);

	UFUNCTION(BlueprintImplementableEvent, Category = "PHONK AI")
	void OnProcessingPulse(float NormalizedPhase);

protected:
	// ── Designer-bound widgets ────────────────────────────────────────────
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder>                  RootGlass;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UMultiLineEditableTextBox> PromptInput;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton>                  SubmitButton;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<URichTextBlock>           ChatTranscript;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UComboBoxString>          ProviderSelector;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage>                   StatusLED;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UEditableTextBox>         ApiKeyField;

	// ── Palette ───────────────────────────────────────────────────────────
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PHONK AI|Aesthetic")
	FLinearColor NeonOnline = FLinearColor(0.0f, 1.0f, 0.48f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PHONK AI|Aesthetic")
	FLinearColor NeonOffline = FLinearColor(0.45f, 0.05f, 0.06f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PHONK AI|Aesthetic")
	FLinearColor NeonProcessing = FLinearColor(0.0f, 0.85f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PHONK AI|Aesthetic")
	FLinearColor NeonError = FLinearColor(1.0f, 0.23f, 0.35f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PHONK AI|Aesthetic", meta = (ClampMin = "0", ClampMax = "32"))
	float GlassCornerRadius = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PHONK AI|Aesthetic")
	float ProcessingPulseHz = 3.2f;

	/** Seconds over which glass-morph transitions ease. Keep small for 60fps feel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PHONK AI|Aesthetic", meta = (ClampMin = "0.05", ClampMax = "1.5"))
	float TransitionSeconds = 0.22f;

	// ── Runtime ───────────────────────────────────────────────────────────
	UPROPERTY(Transient) EPhonkAIProvider CurrentProvider = EPhonkAIProvider::Claude;
	UPROPERTY(Transient) FString          LastAssistantMarkdown;
	UPROPERTY(Transient) TArray<FPhonkAIMessage> ConversationHistory;

private:
	// Subsystem cache (use TObjectPtr per UE 5.7 standards).
	UPROPERTY(Transient) TObjectPtr<UPhonkAIBridgeSubsystem>        CachedBridge;
	UPROPERTY(Transient) TObjectPtr<UPhonkAIOracleSubsystem>        CachedOracle;
	UPROPERTY(Transient) TObjectPtr<UPhonkAIPythonSubsystem>        CachedPython;
	UPROPERTY(Transient) TObjectPtr<UPhonkAIBugWatchSubsystem>      CachedBugWatch;
	UPROPERTY(Transient) TObjectPtr<UPhonkAIEvolutionSubsystem>     CachedEvolution;
	UPROPERTY(Transient) TObjectPtr<UPhonkAIGhostPreviewSubsystem>  CachedGhost;
	UPROPERTY(Transient) TObjectPtr<UPhonkAIRadarSubsystem>         CachedRadar;
	UPROPERTY(Transient) TObjectPtr<UPhonkAITemboSyncSubsystem>     CachedTembo;

	float PulseAccumulatorSeconds = 0.0f;

	// Bound handlers
	UFUNCTION() void HandleStatusChanged(EPhonkAIStatus NewStatus);
	UFUNCTION() void HandleResponse(const FPhonkAIResponse& Response);
	UFUNCTION() void HandleSubmitClicked();
	UFUNCTION() void HandleProviderSelection(FString SelectedItem, ESelectInfo::Type SelectionType);

	void ApplyGlassMorphismStyling();
	void BuildProviderDropdown();
	void ApplyRTLIfNeeded();
	void DriveProcessingPulse(float InDeltaTime);
	void AppendToTranscript(EPhonkAIRole Role, const FString& Text);
	FLinearColor ColorForStatus(EPhonkAIStatus Status) const;
	void InvokeTTS(const FString& Text) const;

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
};
