#pragma once
#include "GameFramework/HUD.h"
#include "GulfHUD.generated.h"
class UTexture2D;
struct FPalmWheelArt;
struct FDetailHUD;
UCLASS()
class GULFPROTOTYPE_API AGulfHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    void Label(const FString& Value,float X,float Y,float Scale,FLinearColor Color,bool Center=false);
private:
    TSharedPtr<FDetailHUD> Detail;
    void Map(FVector2D Origin, FVector2D Size, bool bLarge);

    bool WeaponWheel(float W,float H,float S);
    bool LauncherReticle(float W,float H,float S);
    void PrepareWheelArt(float S);
    TSharedPtr<FPalmWheelArt> WheelArt;
    UPROPERTY(Transient) TArray<TObjectPtr<UTexture2D>> WheelTextures;
};
