#include "QualityControlLibrary.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/PlatformMemory.h" 

void UQualityControlLibrary::SetQualityLow()
{
	if (UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
	{
		// 0 = Low Quality
		Settings->SetOverallScalabilityLevel(0);

		// Limit FPS to 30 to save battery on low-end devices
		Settings->SetFrameRateLimit(30.0f);

		Settings->ApplySettings(false);
		Settings->SaveSettings();
	}
}

void UQualityControlLibrary::SetQualityMedium()
{
	if (UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
	{
		// 1 = Medium Quality
		Settings->SetOverallScalabilityLevel(1);

		// Cap at 60 FPS for stability
		Settings->SetFrameRateLimit(60.0f);

		Settings->ApplySettings(false);
		Settings->SaveSettings();
	}
}

void UQualityControlLibrary::SetQualityHigh()
{
	if (UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
	{
		// 2 = High Quality (3 is Epic)
		Settings->SetOverallScalabilityLevel(2);

		// Uncap FPS (0 means unlimited)
		Settings->SetFrameRateLimit(0.0f);

		Settings->ApplySettings(false);
		Settings->SaveSettings();
	}
}

void UQualityControlLibrary::SetQualityAuto()
{
	// --- ANDROID / MOBILE LOGIC ---
#if PLATFORM_ANDROID || PLATFORM_IOS
	{
		// Get total physical RAM in GB
		int32 RamInGB = FPlatformMemory::GetPhysicalGBRam();

		if (RamInGB <= 4)
		{
			// 4GB or less -> Low (Optimized for your requirements)
			SetQualityLow();
		}
		else if (RamInGB <= 6)
		{
			// 6GB -> Medium
			SetQualityMedium();
		}
		else
		{
			// 8GB+ -> High
			SetQualityHigh();
		}
	}

	// --- PC / CONSOLE LOGIC ---
#else
	{
		if (UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
		{
			// Runs the internal UE5 benchmark (this freezes the screen for 1-2 seconds)
			Settings->RunHardwareBenchmark();

			// Applies the results (Window mode, Resolution, Scalability)
			Settings->ApplyHardwareBenchmarkResults();

			// Ensure settings are saved
			Settings->SaveSettings();
		}
	}
#endif
}