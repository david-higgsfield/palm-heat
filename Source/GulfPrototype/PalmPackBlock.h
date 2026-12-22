#pragma once

#include "CoreMinimal.h"
#include "Stats/Stats.h"
#include "Subsystems/WorldSubsystem.h"
#include "PalmPackBlock.generated.h"

class UGeometryCollectionComponent;
class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UParticleSystem;
class UParticleSystemComponent;
class UPrimitiveComponent;
class UStaticMesh;
class UStaticMeshComponent;

USTRUCT()
struct FPalmBlockKind
{
    GENERATED_BODY()

    UPROPERTY(Config) FString Letter;
    UPROPERTY(Config) FName Name;

    UPROPERTY(Config) FName Tag;
    UPROPERTY(Config) FString Mesh;

    UPROPERTY(Config) float Turn = 0.f;

    UPROPERTY(Config) float Lift = 0.f;
};

USTRUCT()
struct FPalmBlockRoad
{
    GENERATED_BODY()
    UPROPERTY(Config) FName Name;
    UPROPERTY(Config) FVector2D Min = FVector2D::ZeroVector;
    UPROPERTY(Config) FVector2D Max = FVector2D::ZeroVector;
};

USTRUCT()
struct FPalmBlockVolume
{
    GENERATED_BODY()
    UPROPERTY(Config) FName Name;
    UPROPERTY(Config) int32 Col = 0;
    UPROPERTY(Config) int32 Row = 0;
    UPROPERTY(Config) int32 Cols = 1;
    UPROPERTY(Config) int32 Rows = 1;

    UPROPERTY(Config) int32 Base = 0;
    UPROPERTY(Config) int32 Storeys = 1;

    UPROPERTY(Config) bool bOwnFloor = false;

    UPROPERTY(Config) TArray<FString> Front;
    UPROPERTY(Config) TArray<FString> Back;
    UPROPERTY(Config) TArray<FString> Left;
    UPROPERTY(Config) TArray<FString> Right;
};

UCLASS(Config=PalmHotelBlock)
class UPalmHotelBlockSettings : public UObject
{
    GENERATED_BODY()
public:
    UPalmHotelBlockSettings();

    UPROPERTY(Config) FVector Origin;
    UPROPERTY(Config) float Yaw;

    UPROPERTY(Config) bool bFloorOnGround;

    UPROPERTY(Config) float SlabMargin;

    UPROPERTY(Config) float CarpetTile;
    UPROPERTY(Config) float CarpetMinCell;

    UPROPERTY(Config) float CatchMargin;

    UPROPERTY(Config) bool bClearLot;

    UPROPERTY(Config) bool bOnAtStart;

    UPROPERTY(Config) bool bStartWithoutParkRuin;

    UPROPERTY(Config) float Bay;
    UPROPERTY(Config) float Storey;

    UPROPERTY(Config) int32 Columns;

    UPROPERTY(Config) float WallInset;

    UPROPERTY(Config) float PillarInset;

    UPROPERTY(Config) float PillarInsetEdge;

    UPROPERTY(Config) FString FloorLetter;
    UPROPERTY(Config) FString RoofLetter;
    UPROPERTY(Config) FString PillarLetter;

    UPROPERTY(Config) bool bPillarsOnOutline;

    UPROPERTY(Config) bool bActorPerModule;

    UPROPERTY(Config) TArray<FPalmBlockKind> Kinds;
    UPROPERTY(Config) TArray<FPalmBlockVolume> Volumes;

    UPROPERTY(Config) FName Dressing;

    UPROPERTY(Config) float GlowBehind;

    UPROPERTY(Config) bool bSkin;

    UPROPERTY(Config) float SkinOut;
    UPROPERTY(Config) float SkinDepth;

    UPROPERTY(Config) float SkinLap;

    UPROPERTY(Config) float WindowSill;
    UPROPERTY(Config) float WindowHead;

    UPROPERTY(Config) float DoorHalf;
    UPROPERTY(Config) float DoorTop;

    UPROPERTY(Config) float BandOut;
    UPROPERTY(Config) float BandHigh;

    UPROPERTY(Config) float RoofBandUp;

    UPROPERTY(Config) float PierOut;

    UPROPERTY(Config) bool bSkinShadows;

    UPROPERTY(Config) float CardWide;
    UPROPERTY(Config) float CardHigh;
    UPROPERTY(Config) float CardLift;

    UPROPERTY(Config) int32 GlowLooks;
    UPROPERTY(Config) float GlowDarkShare;

    UPROPERTY(Config) bool bGlowBack;

    UPROPERTY(Config) float StreetRubbleSeconds;

    UPROPERTY(Config) float StreetSinkSeconds;

    UPROPERTY(Config) bool bWarmInView;
    UPROPERTY(Config) FVector WarmAt;
    UPROPERTY(Config) int32 WarmFrames;

    UPROPERTY(Config) bool bWarmCapture;

    UPROPERTY(Config) bool bCollapse;

    UPROPERTY(Config) float CollapseDelay;
    UPROPERTY(Config) float CollapseDelayTop;

    UPROPERTY(Config) float CollapsePerSecond;

    UPROPERTY(Config) float HangMargin;

    UPROPERTY(Config) int32 HangSweep;
    UPROPERTY(Config) float HangSweepFrom;
    UPROPERTY(Config) float HangGap;
    UPROPERTY(Config) bool bHangKeepsBody;

    UPROPERTY(Config) bool bHangThenGoes;

    UPROPERTY(Config) bool bSinkUntilUnder;
    UPROPERTY(Config) float StreetSinkDepth;
    UPROPERTY(Config) float StreetSinkMaxSeconds;

    UPROPERTY(Config) float RoadSeconds;
    UPROPERTY(Config) float RoadSecondsSeen;
    UPROPERTY(Config) float RoadViewAngle;
    UPROPERTY(Config) float RoadViewFar;
    UPROPERTY(Config) TArray<FPalmBlockRoad> Roadways;

    UPROPERTY(Config) bool bClockSubsteps;

    UPROPERTY(Config) int32 CrumbsPerRubble;
    UPROPERTY(Config) int32 MaxCrumbs;
    UPROPERTY(Config) float CrumbSizeMin;
    UPROPERTY(Config) float CrumbSizeMax;
    UPROPERTY(Config) float CrumbReach;
    UPROPERTY(Config) float CrumbLow;
    UPROPERTY(Config) float CrumbSink;
    UPROPERTY(Config) bool bCrumbsOnLotOnly;
    UPROPERTY(Config) bool bCrumbShadows;
    UPROPERTY(Config) TArray<FString> CrumbMeshes;

    UPROPERTY(Config) int32 RoadGoing;
    UPROPERTY(Config) float RoadGoSeconds;
    UPROPERTY(Config) float RoadGoDelay;
    UPROPERTY(Config) FString RoadDustSystem;
    UPROPERTY(Config) float RoadDustScale;
    UPROPERTY(Config) float RoadDustScaleMin;
    UPROPERTY(Config) float RoadDustAge;
    UPROPERTY(Config) float RoadDustSeconds;
    UPROPERTY(Config) float RoadDustLife;
    UPROPERTY(Config) int32 RoadDustMost;
    UPROPERTY(Config) bool bRoadDustWarm;
    UPROPERTY(Config) int32 RoadCrumbs;
    UPROPERTY(Config) int32 RoadCrumbsMost;
    UPROPERTY(Config) float RoadCrumbSize;
    UPROPERTY(Config) float RoadCrumbSeconds;
    UPROPERTY(Config) float RoadCrumbSecondsSeen;

    UPROPERTY(Config) bool bWarmGlassBurst;
    UPROPERTY(Config) float WarmGlassScale;
    UPROPERTY(Config) float WarmGlassAhead;
    UPROPERTY(Config) int32 WarmGlassTick;

    UPROPERTY(Config) int32 MaxLivePieces;

    UPROPERTY(Config) int32 MaxKeptPieces;

    UPROPERTY(Config) int32 MaxSolidPieces;

    UPROPERTY(Config) int32 FreezeClock;

    UPROPERTY(Config) float FreezeMinAge;

    UPROPERTY(Config) float FreezeMaxAge;

    UPROPERTY(Config) float FreezeForcedAge;

    UPROPERTY(Config) float FreezeForcedFall;

    UPROPERTY(Config) bool bFallWhenRoom;

    UPROPERTY(Config) int32 FreezeMode;

    UPROPERTY(Config) int32 BreakBy;

    UPROPERTY(Config) float KickSpeed;
    UPROPERTY(Config) float KickReach;

    UPROPERTY(Config) int32 FieldFrames;

    UPROPERTY(Config) bool bGlassBurst;

    UPROPERTY(Config) bool bBreakGroundFloor;

    UPROPERTY(Config) bool bWarmSpawn;

    UPROPERTY(Config) bool bInsteadOfRuin;

    UPROPERTY(Config) FVector2D LotMin;
    UPROPERTY(Config) FVector2D LotMax;
};

UCLASS()
class UPalmPackBlock : public UTickableWorldSubsystem
{
    GENERATED_BODY()
public:
    virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

    virtual void PostInitialize() override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UPalmPackBlock, STATGROUP_Tickables); }

    static bool Standing(const UObject* WorldContext);

    UFUNCTION(BlueprintCallable, Category="PalmHotelBlock", meta=(WorldContext="WorldContext"))
    static FString Blast(UObject* WorldContext, FVector Where, float Radius, bool bField);

    UFUNCTION(BlueprintCallable, Category="PalmHotelBlock", meta=(WorldContext="WorldContext"))
    static FString Place(UObject* WorldContext, FVector Origin, float Yaw);

    UFUNCTION(BlueprintCallable, Category="PalmHotelBlock", meta=(WorldContext="WorldContext"))
    static FString Remove(UObject* WorldContext);

    UFUNCTION(BlueprintCallable, Category="PalmHotelBlock", meta=(WorldContext="WorldContext"))
    static FString Status(UObject* WorldContext);

    UFUNCTION(BlueprintCallable, Category="PalmHotelBlock", meta=(WorldContext="WorldContext"))
    static FString Support(UObject* WorldContext);

    UFUNCTION(BlueprintCallable, Category="PalmHotelBlock", meta=(WorldContext="WorldContext"))
    static FString Box(UObject* WorldContext, FVector Origin, float Yaw);

    UFUNCTION(BlueprintCallable, Category="PalmHotelBlock", meta=(WorldContext="WorldContext"))
    static FVector Cell(UObject* WorldContext, int32 Storey, float Column, float Row, float Out);

    static int32 Dress(UPrimitiveComponent* Component, FName Role, FName Dressing);

    void DressAll(FName Dressing);

    void Apply();
    bool IsPlaced() const { return bPlaced; }

    bool IsOnLot() const { return bPlaced && bOnLot; }

private:
    struct FKind
    {
        FPalmBlockKind Row;
        UStaticMesh* Mesh = nullptr;
        UClass* Class = nullptr;
        int32 Pieces = 0;
        int32 Standing = 0;
        uint8 Family = 0;
    };
    struct FCell
    {
        int32 Kind = -1;
        uint8 Family = 0;
        bool bRoof = false;
        bool bCorner = false;
        uint8 Edges = 0;
        int32 Level = 0;
        FVector Local = FVector::ZeroVector;
        float LocalYaw = 0.f;
    };
    struct FRubble
    {
        TWeakObjectPtr<AActor> Actor;
        TArray<TWeakObjectPtr<UGeometryCollectionComponent>> Parts;
        TArray<FVector> Last;
        TArray<int32> PlaceBone;
        TArray<int8> PlacePart;
        TArray<float> PlaceSize;
        TArray<uint8> Gone;
        FString Role;
        TArray<FBox> Waiting;
        double Born = 0.;
        double Fall = 1.e9;
        int32 WaitPieces = 0;
        int32 Pieces = 0;
        int32 LiveCount = 0;
        int32 Blast = 0;
        int32 Quiet = 0;
        int32 FrozenTick = -1;
        double FrozenAt = -1.;
        double SinkStart = -1.;
        int32 Sinking = 0;
        int32 SunkPieces = 0;
        bool bStreetDone = false;
        bool bRoadDone = false;
        int32 RoadSeenCounted = 0;
        bool bCrumbed = false;
        bool bGoSlow = false;
        TArray<int32> GoPieces;
        TArray<float> GoSpeed;
        TArray<float> GoFrom;
        double GoKickAt = -1.;
        double GoKicked = -1.;
        uint8 GoKicks = 0;
        uint8 GoSent = 0;
        double GoBegan = -1., GoBeganGame = -1.;
        bool bGoUnder = false;
        bool bTickOff = false;
        bool bGhost = false;
        uint8 HangWakes = 0;
        int32 HangLook = 0;
    };
    struct FCrumbKind
    {
        TWeakObjectPtr<UInstancedStaticMeshComponent> Part;
        double Largest = 1.;
        double Bottom = 0.;
        FVector Middle = FVector::ZeroVector;
        int32 Count = 0, Cursor = 0;
    };
    struct FGoDust
    {
        TWeakObjectPtr<UParticleSystemComponent> Part;
        double OffAt = -1.;
        double FreeAt = 0.;
        bool bWarm = false;
    };
    struct FGoCrumb
    {
        int32 Kind = 0, Instance = 0;
        FTransform Where;
        double Laid = 0.;
        double SinkFrom = -1.;
        float Height = 30.f;
        bool bLying = false;
        bool bWarm = false;
    };
    struct FBombField
    {
        TWeakObjectPtr<AActor> Actor;
        int32 Frames = 0;
    };
    struct FKick
    {
        FVector Where = FVector::ZeroVector;
        float Radius = 0.f;
        int32 Blast = 0;
        int32 Age = 0;
        bool bPush = true;
    };

    struct FStand
    {
        TWeakObjectPtr<UStaticMeshComponent> Module;
        int32 Kind = -1;
        uint8 Family = 0;
        int32 Storey = 0;
        FVector2D At = FVector2D::ZeroVector;
        TArray<int32> Under;
        int32 Need = 0;
        double Due = -1.;
    };

    struct FDrop
    {
        int32 FrozenFirst = 0, Dropped = 0, Gone = 0, Hanging = 0, Fall = 0, Waits = 0, LiveWoken = 0;
    };

    bool LoadKinds(FString& OutWhy);
    void LayOut(TArray<FCell>& Out) const;
    FString PlaceBlock(FVector InOrigin, float InYaw, bool bOnGround);
    FString RemoveBlock(const TCHAR* Reason);
    FString BlastHere(const FVector& Where, float Radius, bool bField);
    void Adopt(AActor* Fractured, const UActorComponent* Module, int32 BlastIndex);

    bool BreakModule(UStaticMeshComponent* Module, int32 KindIndex, int32 BlastIndex, bool bCrumble, class UPalmImpactFeedback* Feedback, int32& Glass, TArray<FBox>& FloorsGone, bool bRoomOverAnyKind);

    void DropOver(const TArray<FBox>& FloorsGone, int32 NotOfBlast, int32& Live, FDrop& Out);

    void BuildSupport(const TArray<FCell>& Cells, const TArray<UStaticMeshComponent*>& Modules);
    bool Carried(const FStand& Stand) const;

    void TendCollapse();

    void TendHang();

    void ScatterCrumbs(FRubble& Entry);

    bool GoReady();

    void GoBegin(FRubble& Entry, const TArray<int32>& Going, const TArray<int32>& Seen, double Now, double GameNow);

    void GoEnd(FRubble& Entry);
    bool GoPuff(const FVector& At, float Scale, bool bWarm, double GameNow);

    void GoTouched(UInstancedStaticMeshComponent* Part);
    int32 GoMounds(const FVector& Middle, double Reach, double Largest, double RoadZ, int32 Count, bool bWarm, double GameNow);
    bool GoInView(const FVector& Place) const;

    void TendGoing();
    bool FreezeOldest(double MinAge, int32 NotOfBlast);

    int32 WakeWaiting(FRubble& Entry);

    double RubbleClock() const;

    void StartValues();
    void Freeze(FRubble& Entry);
    void SetState(const FRubble& Entry, bool bStill) const;
    void TendRubble();
    int32 LivePieces() const;
    int32 FrozenPieces() const;
    FBox OuterBox(const TArray<FCell>& Cells, const FTransform& ToWorld) const;

    UPROPERTY()
    TObjectPtr<AActor> Block;
    UPROPERTY()
    TObjectPtr<AActor> Slab;
    UPROPERTY()
    TArray<TObjectPtr<UClass>> Classes;
    UPROPERTY()
    TArray<TObjectPtr<UStaticMesh>> Meshes;
    UPROPERTY()
    TObjectPtr<UClass> Bomb;

    TArray<FKind> Kinds;
    TArray<TWeakObjectPtr<AActor>> ModuleActors;
    TMap<FName, int32> KindOfTag;
    TArray<FRubble> Rubble;
    TArray<FBombField> Fields;
    TArray<FKick> Kicks;
    TArray<FStand> Stands;
    TArray<TWeakObjectPtr<AActor>> Warm;
    FVector Origin = FVector::ZeroVector;
    FName DressingNow;
    float Yaw = 0.f;
    double PlaceMs = 0., PreloadMs = 0.;
    double SimClock = 0.;
    int32 Walls = 0, Floors = 0, Pillars = 0;
    int32 Swapped = 0, Capped = 0, Blasts = 0, Ticks = 0, WarmTicks = 0;
    int32 RemovedPieces = 0, RemovedActors = 0, FieldsDestroyed = 0, FrozenByForce = 0, Woken = 0;
    int32 CarpetTiles = 0, GlowCards = 0;
    int32 SkinBoxes = 0, DarkCards = 0, StreetSunk = 0, StreetGone = 0;
    int32 PassedOver = 0, WaitedPieces = 0, FellLater = 0;

    double CollapseBudget = 0., CollapseClock = 0.;
    int32 TopStorey = 0, CollapseSerial = 0;
    int32 Collapsed = 0, CollapseWaves = 0, CollapseWaited = 0, CollapseQueued = 0;
    int32 StreetLate = 0;
    TArray<FCrumbKind> CrumbKinds;
    TWeakObjectPtr<AActor> CrumbHolder;
    FRandomStream CrumbRandom;
    int32 CrumbsLaid = 0, CrumbsLying = 0, CrumbsNoGround = 0;
    bool bCrumbsTried = false;
    int32 RoadPieces = 0, RoadRubble = 0, RoadSeen = 0;

    UPROPERTY()
    TObjectPtr<UParticleSystem> GoDustSystem;
    TArray<FCrumbKind> GoKinds;
    TArray<FGoDust> GoDusts;
    TArray<FGoCrumb> GoCrumbs;
    TWeakObjectPtr<AActor> GoHolder;
    FRandomStream GoRandom;
    int32 GoSlowPieces = 0, GoSlowRubble = 0, GoPuffs = 0, GoPuffsNone = 0, GoMoundsLaid = 0, GoMoundsLying = 0, GoMoundsNone = 0, GoRekicks = 0, GoWarmRounds = 0, GoDustCursor = 0;
    bool bGoTried = false;
    FVector GoLastAt = FVector::ZeroVector;
    int32 GoLastPuffs = 0;
    int32 GoUnder = 0;
    double GoTookMax = 0., GoTookSum = 0.;
    bool bSupportDirty = false;
    TArray<TWeakObjectPtr<AActor>> WarmBursts;
    int32 HangForGood = 0;
    int32 HangCursor = 0, HangWokenPieces = 0, HangWokenRubble = 0, HangNoRoom = 0, HangKept = 0;
    int32 PlacedTick = 0, WarmBurstRounds = 0;
    bool bBegun = false;
    bool bPlaced = false;
    bool bOnLot = false;
};
