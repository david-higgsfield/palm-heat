#pragma once
#include "GameFramework/GameModeBase.h"
#include "GulfGameMode.generated.h"
UCLASS()
class GULFPROTOTYPE_API AGulfGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AGulfGameMode();
    virtual void StartPlay() override;

    virtual void RestartPlayer(AController* NewPlayer) override;
};
