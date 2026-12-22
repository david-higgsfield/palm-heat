#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PalmMapBeachOursStart.generated.h"

class UWorld;

struct GULFPROTOTYPE_API FPalmBeachOursStart
{

    static FString Status(const UWorld* World);

    static FString Preset();
};

UCLASS()
class GULFPROTOTYPE_API UPalmMapBeachOursStart : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;

private:
    void PutRow();
    bool bOurs = false;
    FString Cars;
};
