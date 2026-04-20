# PHONK AI — UE 5.7.4 Plugin

Revolutionary AI co-architect for Unreal Engine 5.7+. C++20 core, procedural
Slate-in-UMG UI, multi-LLM bridge (OpenAI / Claude / Gemini / Local), agentic
Python sandbox, Oracle context memory, and a glass-morphism Phonk aesthetic.

## Install

1. Copy this `PHONKAI/` folder into `<YourProject>/Plugins/`.
2. Rebuild the project (`Generate Visual Studio Files` → build in IDE, or
   `dotnet UnrealBuildTool …`).
3. Launch the editor. The plugin loads at **PostEngineInit** as an Editor
   module and registers `Window → PHONK AI`.

## Using the widget

- Subclass `UPHONKAIWidgetBase` in UMG (Widget Blueprint).
- Bind these optional widget names in the designer (all use `BindWidgetOptional`):
  - `RootGlass` (Border) — the glass-morphism container
  - `PromptInput` (MultiLineEditableTextBox)
  - `SubmitButton` (Button)
  - `ChatTranscript` (RichTextBlock)
  - `ProviderSelector` (ComboBoxString)
  - `StatusLED` (Image)
  - `ApiKeyField` (EditableTextBox)
- Override `OnStatusPulse`, `OnAssistantMessage`, and `OnProcessingPulse`
  BP events for custom feel.

## Provider keys

API keys live in `EditorPerProjectIni` via `UPhonkAIVault` — never committed,
never in plaintext on disk, never in the Blueprint. Save a key through the
widget's `SetApiKeyForCurrentProvider` or the settings panel.

## Modern UE 5.7 compliance

- `UEditorActorSubsystem`, `UEditorAssetSubsystem`, `ULevelEditorSubsystem`
  (deprecated `EditorLevelLibrary` paths avoided).
- `TObjectPtr<>` everywhere, IWYU, C++20.
- `FScopedTransaction` wraps every AI-driven world change — Ctrl+Z always works.
- HTTP + JSON run off the Game Thread; completion is marshalled back via
  `AsyncTask(ENamedThreads::GameThread, …)`.

## RTL & Arabic

Flip `bEnableRTL` in settings, or call `ToggleRTL()` on the widget. The
widget also auto-mirrors when it detects Arabic-range codepoints in user
input.
