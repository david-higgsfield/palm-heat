#include "PalmPropFracture.h"
#include "PalmMap.h"
#include "PalmWorldDamage.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/PackageName.h"
#include "PhysicsEngine/BodySetup.h"

namespace
{
const FName CrateName(TEXT("Crate"));
const FName BoardName(TEXT("MenuBoard"));

void LoadPieces(FName Label, TArray<TObjectPtr<UStaticMesh>>& Out)
{
    for (int32 I = 1; I <= 12; ++I)
    {
        const FString Package = FString::Printf(TEXT("/Game/PalmHeat/World/Breakables/SM_%s_Shard%02d"), *Label.ToString(), I);
        if (!FPackageName::DoesPackageExist(Package)) break;
        UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Package);

        if (!Mesh || !Mesh->GetBodySetup() || !Mesh->GetBodySetup()->AggGeom.GetElementCount())
        {
            Out.Reset();
            return;
        }
        Out.Add(Mesh);
    }
}
}

void UPalmFractureLibrary::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    if (!PalmMap::Of(&World).bFracture) return;
    LoadPieces(CrateName, Crate);
    LoadPieces(BoardName, MenuBoard);
    UE_LOG(LogTemp, Display, TEXT("Palm prop fracture sets: crate=%d board=%d"), Crate.Num(), MenuBoard.Num());
}

const TArray<TObjectPtr<UStaticMesh>>* UPalmFractureLibrary::Find(FName Label) const
{
    if (Label == CrateName) return &Crate;
    if (Label == BoardName) return &MenuBoard;
    return nullptr;
}

bool FPalmPropFracture::TrySplit(AStaticMeshActor* Intact, FName Label, FVector Direction, float Speed, bool bPoint)
{
    if (!IsValid(Intact) || (Label != CrateName && Label != BoardName)) return false;
    const float Threshold = Label == CrateName ? (bPoint ? 245.f : 575.f) : (bPoint ? 200.f : 470.f);
    if (Speed < Threshold) return false;
    UWorld* World = Intact->GetWorld();
    const auto* Library = World->GetSubsystem<UPalmFractureLibrary>();
    const auto* Meshes = Library ? Library->Find(Label) : nullptr;
    if (!Meshes || Meshes->Num() < 2) return false;
    const FTransform Rest = Intact->GetActorTransform();
    const FVector ObjectCentre = Intact->GetStaticMeshComponent()->Bounds.Origin;
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    Params.ObjectFlags |= RF_Transient;
    TArray<AStaticMeshActor*,TInlineAllocator<12>> Pieces;
    for (UStaticMesh* Mesh : *Meshes)
    {
        AStaticMeshActor* Piece = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Rest, Params);
        if (!Piece)
        {
            for (AStaticMeshActor* Spawned : Pieces) Spawned->Destroy();
            return false;
        }
        UStaticMeshComponent* Body = Piece->GetStaticMeshComponent();
        Body->SetMobility(EComponentMobility::Movable);
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetCanEverAffectNavigation(false);
        Body->SetStaticMesh(Mesh);
        Body->SetWorldTransform(Rest);
        Piece->Tags.Add(TEXT("PalmImpactDebris"));
        Piece->Tags.Add(TEXT("PalmFracturePiece"));
        Piece->Tags.Add(Label);
        Pieces.Add(Piece);
    }
    const FVector Along = Direction.GetSafeNormal2D();
    float TotalVolume = 0.f;
    TArray<float, TInlineAllocator<12>> Volumes;
    for (AStaticMeshActor* Piece : Pieces)
    {
        const FVector Size = Piece->GetStaticMeshComponent()->GetStaticMesh()->GetBounds().BoxExtent.ComponentMax(FVector(1.f));
        const float Volume = float(Size.X * Size.Y * Size.Z);
        Volumes.Add(Volume);
        TotalVolume += Volume;
    }
    Intact->SetActorEnableCollision(false);
    Intact->Destroy();
    const float Kick = FMath::Clamp(Speed * .31f, 80.f, 570.f);
    UPalmWorldDebris* Budget = World->GetSubsystem<UPalmWorldDebris>();
    FRandomStream Random(HashCombine(GetTypeHash(Rest.GetLocation()), GetTypeHash(Label)));
    for (int32 I = 0; I < Pieces.Num(); ++I)
    {
        auto* Piece = Pieces[I];
        auto* Body = Piece->GetStaticMeshComponent();
        const FVector Centre = Rest.TransformPosition((*Meshes)[I]->GetBounds().Origin);
        FVector Out = (Centre - ObjectCentre).GetSafeNormal();
        if (Out.IsNearlyZero()) Out = Random.VRand();
        Body->SetCollisionObjectType(ECC_PhysicsBody);
        Body->SetCollisionResponseToAllChannels(ECR_Ignore);
        Body->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
        Body->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
        Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Body->SetMassOverrideInKg(NAME_None, FMath::Max(.30f, (Label == CrateName ? 16.f : 9.f) * Volumes[I] / TotalVolume));
        Body->SetLinearDamping(.36f);
        Body->SetAngularDamping(.72f);
        Body->SetSimulatePhysics(true);
        Body->SetPhysicsLinearVelocity(Along * Kick * Random.FRandRange(.55f,1.f) +
            Out * Kick * Random.FRandRange(.32f,.62f) + FVector::UpVector * Kick * .22f);
        Body->SetPhysicsAngularVelocityInDegrees(Random.VRand() * Random.FRandRange(70.f,230.f));
        Piece->SetLifeSpan(55.f);

        if (Budget) Budget->SeatShard(Piece);
        if (Budget) Budget->Track(Piece);
    }
    UE_LOG(LogTemp, Display, TEXT("PALM_PROP_FRACTURE type=%s pieces=%d speed=%.0f"), *Label.ToString(), Pieces.Num(), Speed);
    return true;
}
