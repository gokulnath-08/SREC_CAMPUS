#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "QualityControlLibrary.generated.h"

/**
 * Library to control Game Quality Settings from Blueprint for Project SREC
 */
UCLASS()
class SREC_API UQualityControlLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	// Sets the game quality to Low (Scalability Level 0)
	UFUNCTION(BlueprintCallable, Category = "Game Quality")
	static void SetQualityLow();

	// Sets the game quality to Medium (Scalability Level 1)
	UFUNCTION(BlueprintCallable, Category = "Game Quality")
	static void SetQualityMedium();

	// Sets the game quality to High (Scalability Level 2)
	UFUNCTION(BlueprintCallable, Category = "Game Quality")
	static void SetQualityHigh();

	// Automatically detects hardware and applies the best settings
	// Checks RAM on Android/iOS, runs Benchmark on PC/Console
	UFUNCTION(BlueprintCallable, Category = "Game Quality")
	static void SetQualityAuto();
};