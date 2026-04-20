// Copyright (c) PHONK AI Collective.
#include "PhonkAIPython.h"
#include "PHONKAI.h"
#include "PhonkAISettings.h"
#include "IPythonScriptPlugin.h"
#include "ScopedTransaction.h"

#define LOCTEXT_NAMESPACE "PhonkAIPython"

TArray<FString> UPhonkAIPythonSubsystem::ExtractPythonBlocks(const FString& AIResponse)
{
	TArray<FString> Result;

	static const FString Open  = TEXT("[PYTHON]");
	static const FString Close = TEXT("[/PYTHON]");

	int32 Cursor = 0;
	while (Cursor < AIResponse.Len())
	{
		const int32 Start = AIResponse.Find(Open, ESearchCase::IgnoreCase, ESearchDir::FromStart, Cursor);
		if (Start == INDEX_NONE) break;
		const int32 BodyStart = Start + Open.Len();
		const int32 End = AIResponse.Find(Close, ESearchCase::IgnoreCase, ESearchDir::FromStart, BodyStart);
		if (End == INDEX_NONE) break;
		Result.Add(AIResponse.Mid(BodyStart, End - BodyStart).TrimStartAndEnd());
		Cursor = End + Close.Len();
	}

	// Also accept fenced ```python blocks as a friendlier alias.
	static const FString Fence  = TEXT("```python");
	static const FString FenceE = TEXT("```");
	Cursor = 0;
	while (Cursor < AIResponse.Len())
	{
		const int32 Start = AIResponse.Find(Fence, ESearchCase::IgnoreCase, ESearchDir::FromStart, Cursor);
		if (Start == INDEX_NONE) break;
		const int32 BodyStart = Start + Fence.Len();
		const int32 End = AIResponse.Find(FenceE, ESearchCase::CaseSensitive, ESearchDir::FromStart, BodyStart);
		if (End == INDEX_NONE) break;
		Result.Add(AIResponse.Mid(BodyStart, End - BodyStart).TrimStartAndEnd());
		Cursor = End + FenceE.Len();
	}

	return Result;
}

FPhonkPythonResult UPhonkAIPythonSubsystem::ExecuteScript(const FString& Script, const FString& TransactionLabel)
{
	FPhonkPythonResult Result;

	if (!UPhonkAISettings::GetChecked()->bEnablePythonSandbox)
	{
		Result.bSuccess = false;
		Result.Error = TEXT("Python sandbox disabled in settings.");
		if (OnScriptComplete.IsBound()) OnScriptComplete.Broadcast(Result);
		return Result;
	}

	IPythonScriptPlugin* Py = IPythonScriptPlugin::Get();
	if (!Py || !Py->IsPythonAvailable())
	{
		Result.bSuccess = false;
		Result.Error = TEXT("Python scripting plugin not available.");
		if (OnScriptComplete.IsBound()) OnScriptComplete.Broadcast(Result);
		return Result;
	}

	// Wrap world-mutating execution in an undoable transaction.
	const FText Label = TransactionLabel.IsEmpty()
		? LOCTEXT("PhonkPyTx", "PHONK AI Python Execution")
		: FText::FromString(TransactionLabel);
	FScopedTransaction Tx(Label);

	FPythonCommandEx Cmd;
	Cmd.Command = Script;
	Cmd.ExecutionMode = EPythonCommandExecutionMode::ExecuteStatement;
	Cmd.Flags = EPythonCommandFlags::Unattended;

	const bool bOk = Py->ExecPythonCommandEx(Cmd);
	Result.bSuccess = bOk;
	if (!bOk)
	{
		for (const FPythonLogOutputEntry& Entry : Cmd.LogOutput)
		{
			Result.Error += Entry.Output;
			Result.Error.AppendChar('\n');
		}
		if (Result.Error.IsEmpty())
		{
			Result.Error = TEXT("Python execution failed (no log output).");
		}
	}

	if (OnScriptComplete.IsBound()) OnScriptComplete.Broadcast(Result);
	return Result;
}

#undef LOCTEXT_NAMESPACE
