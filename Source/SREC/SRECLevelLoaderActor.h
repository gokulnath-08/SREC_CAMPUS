#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/StreamableManager.h"
#include "SRECLevelLoaderActor.generated.h"

UCLASS()
class SREC_API ASRECLevelLoaderActor : public AActor
{
    GENERATED_BODY()

public:
    ASRECLevelLoaderActor();

    UFUNCTION(BlueprintCallable, Category = "SREC|Loading")
    void StartLoading();

    UFUNCTION(BlueprintCallable, Category = "SREC|Loading")
    float GetProgress() const { return Progress; }

    // UI hooks
    UFUNCTION(BlueprintImplementableEvent)
    void BP_OnProgress(float Percent);

    UFUNCTION(BlueprintImplementableEvent)
    void BP_OnLevelReady();

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

    // USE THIS LIST in Blueprint to pick heavy items (Ground, Buildings) 
    // instead of scanning the whole game.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SREC|Loading")
    TArray<TSoftObjectPtr<UObject>> HeavyAssetsToPreload;

private:
    void StartAsyncLoad();
    void TickProgress();
    void OnAssetsLoaded();
    void OnMapLoaded(UWorld* LoadedWorld);
    void FinalizeLevelAndRemoveUI();

private:
    TSharedPtr<FStreamableHandle> Handle;
    float Progress = 0.f;
    FTimerHandle ProgressTimer;

    // We need to keep this actor alive during transition if possible, 
    // or rely on the delegate firing before destruction cleanup completes.
};