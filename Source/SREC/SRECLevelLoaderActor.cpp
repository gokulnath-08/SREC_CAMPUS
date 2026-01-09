#include "SRECLevelLoaderActor.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Engine/AssetManager.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "ContentStreaming.h" // <--- CRITICAL for fixing the blur/pop-in
#include "UObject/UObjectGlobals.h"

ASRECLevelLoaderActor::ASRECLevelLoaderActor()
{
    PrimaryActorTick.bCanEverTick = false;
}

void ASRECLevelLoaderActor::BeginPlay()
{
    Super::BeginPlay();

    // Register for the Map Load callback
    FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(
        this,
        &ASRECLevelLoaderActor::OnMapLoaded
    );
}

void ASRECLevelLoaderActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    // Clean up delegate to prevent crashes if actor is destroyed
    FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
    Super::EndPlay(EndPlayReason);
}

void ASRECLevelLoaderActor::StartLoading()
{
    Progress = 0.f;
    StartAsyncLoad();
}

void ASRECLevelLoaderActor::StartAsyncLoad()
{
    TArray<FSoftObjectPath> AssetsToLoad;

    // 1. Prioritize the manual list (Better for Mobile/4GB RAM)
    for (const TSoftObjectPtr<UObject>& AssetPtr : HeavyAssetsToPreload)
    {
        AssetsToLoad.Add(AssetPtr.ToSoftObjectPath());
    }

    // 2. If list is empty, Fallback to scanning /Game (Dangerous on Mobile!)
    if (AssetsToLoad.Num() == 0)
    {
        // Warn the developer
        UE_LOG(LogTemp, Warning, TEXT("SREC: No HeavyAssets defined. Scanning entire project. This may crash on mobile."));

        FAssetRegistryModule& ARM = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
        FARFilter Filter;
        Filter.PackagePaths.Add("/Game");
        Filter.bRecursivePaths = true;

        TArray<FAssetData> Found;
        ARM.Get().GetAssets(Filter, Found);
        for (const FAssetData& Data : Found)
        {
            AssetsToLoad.Add(Data.ToSoftObjectPath());
        }
    }

    // Request Async Load
    Handle = UAssetManager::GetStreamableManager().RequestAsyncLoad(
        AssetsToLoad,
        FStreamableDelegate::CreateUObject(this, &ASRECLevelLoaderActor::OnAssetsLoaded),
        FStreamableManager::AsyncLoadHighPriority
    );

    // Start Fake Progress Bar
    GetWorld()->GetTimerManager().SetTimer(
        ProgressTimer,
        this,
        &ASRECLevelLoaderActor::TickProgress,
        0.05f,
        true
    );
}

void ASRECLevelLoaderActor::TickProgress()
{
    if (!Handle.IsValid()) return;

    // Scale to 85%
    Progress = Handle->GetProgress() * 85.f;
    BP_OnProgress(Progress);
}

void ASRECLevelLoaderActor::OnAssetsLoaded()
{
    GetWorld()->GetTimerManager().ClearTimer(ProgressTimer);

    Progress = 90.f;
    BP_OnProgress(Progress);

    // Open the Level
    UGameplayStatics::OpenLevel(this, "SREC_CAMPUS");
}

void ASRECLevelLoaderActor::OnMapLoaded(UWorld* LoadedWorld)
{
    // Verify this is the correct map
    if (!LoadedWorld || LoadedWorld->GetName() != TEXT("SREC_CAMPUS"))
        return;

    // --- THE FIX: Force Texture Streaming ---
    // This forces the engine to load high-res textures immediately.
    // It prevents the "blurry" look when the level first opens.
    IStreamingManager& StreamingManager = IStreamingManager::Get();
    StreamingManager.StreamAllResources(10.0f); // Give it a 10s budget to load textures

    // --- THE FIX: Add a Delay for the GPU ---
    // Even after textures load, the GPU needs 1-2 frames to actually draw them.
    // We wait 1.5 seconds before removing the UI.

    if (UWorld* World = GetWorld())
    {
        FTimerHandle FinalizeTimer;
        World->GetTimerManager().SetTimer(
            FinalizeTimer,
            this,
            &ASRECLevelLoaderActor::FinalizeLevelAndRemoveUI,
            1.5f, // Wait 1.5 seconds
            false
        );
    }
}

void ASRECLevelLoaderActor::FinalizeLevelAndRemoveUI()
{
    Progress = 100.f;
    BP_OnProgress(Progress);

    // NOW it is safe to remove the Loading Screen
    BP_OnLevelReady();
}