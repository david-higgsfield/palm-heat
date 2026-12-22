#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PalmWorldInstances.generated.h"

class UHierarchicalInstancedStaticMeshComponent;

UCLASS()
class GULFPROTOTYPE_API APalmWorldInstances : public AActor
{
    GENERATED_BODY()

public:
    APalmWorldInstances();
    virtual float TakeDamage(float Damage, const FDamageEvent& Event, AController* Instigator, AActor* Source) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Palm Heat")
    TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Instances;
};
