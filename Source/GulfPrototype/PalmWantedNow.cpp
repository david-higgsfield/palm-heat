#include "PalmWantedNow.h"

#include "PalmMap.h"

#include "PalmPoliceNear.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/DelayedAutoRegister.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "TextureResource.h"

namespace
{
int32 GPalmWantedNow = 1;
bool GPalmWantedNowRead = false;
FAutoConsoleVariableRef CVarPalmWantedNow(TEXT("palm.WantedNow"), GPalmWantedNow,
    TEXT("WANTED-NOW: 1 = a shot of the player raises the wanted level in its own frame (bullets 1, rocket and grenade 2) and the HUD shows five stars; 0 = as before."));

FDelayedAutoRegisterHelper GPalmWantedNowStart(EDelayedRegisterRunPhase::EndOfEngineInit, [] { PalmWantedNow::Value(); });

void StarPoints(const FVector2D& Centre, float Radius, FVector2D Out[10])
{
    for (int32 K = 0; K < 10; ++K)
    {
        const float Angle = (-90.f + 36.f * K) * (PI / 180.f), R = (K & 1) ? Radius * .4f : Radius;
        Out[K] = Centre + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * R;
    }
}
void StarFill(UCanvas* Canvas, const FVector2D& Centre, float Radius, const FLinearColor& Color)
{
    FVector2D P[10];
    StarPoints(Centre, Radius, P);
    TArray<FCanvasUVTri> Tris;
    Tris.Reserve(10);
    for (int32 K = 0; K < 10; ++K)
    {
        FCanvasUVTri T;
        T.V0_Pos = Centre; T.V1_Pos = P[K]; T.V2_Pos = P[(K + 1) % 10];
        T.V0_UV = T.V1_UV = T.V2_UV = FVector2D(.5, .5);
        T.V0_Color = T.V1_Color = T.V2_Color = Color;
        Tris.Add(T);
    }
    if (const FTexture* White = Canvas->DefaultTexture ? Canvas->DefaultTexture->GetResource() : nullptr)
    {
        FCanvasTriangleItem Item(Tris, White);
        Item.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(Item);
    }
}
void StarLine(UCanvas* Canvas, const FVector2D& Centre, float Radius, const FLinearColor& Color, float Thickness)
{
    FVector2D P[10];
    StarPoints(Centre, Radius, P);
    for (int32 K = 0; K < 10; ++K)
    {
        FCanvasLineItem Line(P[K], P[(K + 1) % 10]);
        Line.SetColor(Color);
        Line.LineThickness = Thickness;
        Line.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(Line);
    }
}
}

int32 PalmWantedNow::Value()
{
    if (!GPalmWantedNowRead)
    {
        GPalmWantedNowRead = true;
        FConfigFile Ini;
        Ini.Read(FPaths::ProjectConfigDir() / TEXT("DefaultPalmWantedNow.ini"));
        const TCHAR* From = TEXT("code");
        int32 Wanted = 0;
        if (Ini.GetInt(TEXT("PalmWantedNow"), TEXT("WantedNow"), Wanted)) { GPalmWantedNow = Wanted; From = TEXT("config"); }
        if (FParse::Value(FCommandLine::Get(), TEXT("-PalmWantedNow="), Wanted)) { GPalmWantedNow = Wanted; From = TEXT("command-line"); }
        CVarPalmWantedNow->Set(GPalmWantedNow, ECVF_SetByCode);
        UE_LOG(LogTemp, Display, TEXT("PALM_WANTEDNOW start value=%d from=%s bullet_level=1 blast_level=2"), GPalmWantedNow, From);
    }
    return GPalmWantedNow;
}

bool PalmWantedNow::Rises(const UObject* WorldContext)
{

    if (FPalmPoliceNear::ClipOn(WorldContext)) return true;

    return PalmMap::Of(WorldContext).bWantedRises;
}

int32 PalmWantedNow::Least(bool bExplosive)
{
    return On() ? (bExplosive ? 2 : 1) : 0;
}

bool PalmWantedNow::Stars(UCanvas* Canvas, float W, float S, int32 Level, double Now, const FLinearColor& Lit, const FLinearColor& Unlit)
{
    if (!On()) return false;
    static int32 Last = 0;
    static double RoseAt = -10.;
    if (Level > Last || Now < RoseAt) RoseAt = Level > Last ? Now : -10.;
    Last = Level;
    if (!Canvas || Level <= 0) return true;
    const float Since = float(Now - RoseAt);
    const float Swell = Since < .5f ? FMath::Sin(Since / .5f * PI) : 0.f;
    const float Radius = 22.f * S, Pitch = 54.f * S, Y = 46.f * S;
    const float LitRadius = Radius * (1.f + .22f * Swell);
    const FLinearColor Rim(Unlit.R, Unlit.G, Unlit.B, 1.f);
    auto Centre = [&](int32 I) { return FVector2D(W * .5f + (I - 2) * Pitch, Y); };
    for (int32 I = 0; I < 5; ++I)
    {
        if (I < Level) StarFill(Canvas, Centre(I), LitRadius * 1.22f, Rim);
        else StarLine(Canvas, Centre(I), Radius, Rim, FMath::Max(2.f, 2.6f * S));
    }
    for (int32 I = 0; I < Level && I < 5; ++I)
        StarFill(Canvas, Centre(I), LitRadius, FMath::Lerp(Lit, FLinearColor(1.f, .93f, .72f, 1.f), .55f * Swell));
    return true;
}
