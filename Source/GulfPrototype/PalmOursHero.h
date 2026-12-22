#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "PalmOursHero.generated.h"

class AGulfCharacter;
class APalmController;
class APalmVehicle;
class USkeletalMesh;
struct FStreamableHandle;

UCLASS()
class GULFPROTOTYPE_API UPalmOursHero : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void Tick(float DeltaTime) override;
    virtual bool IsTickable() const override { return bOn; }
    virtual bool IsTickableWhenPaused() const override { return true; }
    virtual TStatId GetStatId() const override;

    UFUNCTION(BlueprintCallable, Category = "Palm Heat|Ours", meta = (WorldContext = "WorldContext"))
    static FString Status(const UObject* WorldContext);

    UFUNCTION(BlueprintCallable, Category = "Palm Heat|Ours", meta = (WorldContext = "WorldContext"))
    static bool Ask(const UObject* WorldContext, const FString& Word);

    UFUNCTION(BlueprintCallable, Category = "Palm Heat|Ours", meta = (WorldContext = "WorldContext"))
    static int32 Changes(const UObject* WorldContext);

    bool AskWord(const FString& Word, const TCHAR* By);
    void Reload();
    FString StatusLine() const;

private:
    void Resolve();
    void Preload();
    void Preloaded();
    bool TrySet(APalmController& PC, AGulfCharacter& Hero);
    bool MayChange(APalmController& PC, AGulfCharacter& Hero, bool& bOnFoot, bool& bSeated, bool& bStill, APalmVehicle*& Car) const;
    int32 PlaceOf(int32 Preset) const;
    int32 ShownRow(const AGulfCharacter* Hero) const;

    UPROPERTY(Transient) TArray<TObjectPtr<USkeletalMesh>> Kept;
    TSharedPtr<FStreamableHandle> Loading;
    FKey Key;
    bool bOn = false, bKeyOn = true, bStartDone = false;
    int32 Wanted = INDEX_NONE;
    FString WantedBy, StartWord;
    double WantedAt = 0., PreloadAt = 0., PreloadTook = -1.;
    int32 Waited = 0, Count = 0, Asked = 0;
    int32 OwedRow = INDEX_NONE;
    int32 OwedFrom = INDEX_NONE;
    double MovedAt = 0.;
    void LendLabel(AGulfCharacter& Hero, const FString& Label);
    void ReturnLabel(AGulfCharacter& Hero);
    FString LentWas;
    int32 LentRow = INDEX_NONE;
};
