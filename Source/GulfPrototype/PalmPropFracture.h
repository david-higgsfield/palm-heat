#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "PalmPropFracture.generated.h"

class AStaticMeshActor;
class UStaticMesh;

UCLASS()
class UPalmFractureLibrary : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    const TArray<TObjectPtr<UStaticMesh>>* Find(FName Label) const;
private:
    UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Crate;
    UPROPERTY() TArray<TObjectPtr<UStaticMesh>> MenuBoard;
};

struct FPalmPropFracture
{
    static bool TrySplit(AStaticMeshActor* Intact, FName ModelLabel, FVector Direction, float Speed, bool bPoint);
};
