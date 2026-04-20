// Copyright (c) PHONK AI Collective.
#include "PhonkAISettings.h"

UPhonkAISettings::UPhonkAISettings()
{
	CategoryName = TEXT("Plugins");
	SectionName = TEXT("PHONK AI");
}

const UPhonkAISettings* UPhonkAISettings::GetChecked()
{
	const UPhonkAISettings* Settings = GetDefault<UPhonkAISettings>();
	check(Settings);
	return Settings;
}
