#include "PalmPackPaintTest.h"
#include "CollisionQueryParams.h"
#include "Components/BoxComponent.h"
#include "Components/MeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstance.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameters.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "StaticMeshResources.h"
#include "UObject/Package.h"
#include "UObject/UObjectIterator.h"

namespace
{
struct FPaintLine { FString Key; FString Value; };
typedef TMap<FString, TArray<FPaintLine>> FPaintSections;
typedef TMap<FMaterialParameterInfo, FMaterialParameterMetadata> FPaintParameters;

FString GPaintIni;
FString GPaintRead;
FDateTime GPaintStamp;
FPaintSections GPaintSections;
int32 GPaintTexCap = 0;

struct FPaintInstance { TWeakObjectPtr<UMaterialInstanceDynamic> Dynamic; FDateTime Stamp; int32 Set = 0; };
TMap<FString, FPaintInstance> GPaintInstances;

struct FPaintStand { TWeakObjectPtr<AActor> Actor; TArray<TWeakObjectPtr<AActor>> Fractured; FString Dressing; };
TMap<FString, FPaintStand> GPaintStands;

UWorld* PaintWorld(const UObject* WorldContext)
{
    return GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
}

const FPaintSections& PaintFile()
{
    const FString Path = UPalmPackPaint::IniPath();
    const FDateTime Stamp = IFileManager::Get().GetTimeStamp(*Path);
    if (Path == GPaintRead && Stamp == GPaintStamp) return GPaintSections;
    GPaintRead = Path;
    GPaintStamp = Stamp;
    GPaintSections.Reset();
    TArray<FString> Lines;
    if (!FFileHelper::LoadFileToStringArray(Lines, *Path))
    {
        UE_LOG(LogTemp, Warning, TEXT("PALM_PAINT ini not readable: %s"), *Path);
        return GPaintSections;
    }
    FString Section;
    for (FString Line : Lines)
    {
        Line.TrimStartAndEndInline();
        if (Line.IsEmpty() || Line.StartsWith(TEXT(";")) || Line.StartsWith(TEXT("#"))) continue;
        if (Line.StartsWith(TEXT("[")) && Line.EndsWith(TEXT("]")))
        {
            Section = Line.Mid(1, Line.Len() - 2).TrimStartAndEnd().ToLower();
            GPaintSections.FindOrAdd(Section);
            continue;
        }
        FString Key, Value;
        if (Section.IsEmpty() || !Line.Split(TEXT("="), &Key, &Value)) continue;
        Key.TrimStartAndEndInline();
        while (Key.StartsWith(TEXT("+")) || Key.StartsWith(TEXT("."))) Key.RightChopInline(1);
        GPaintSections.FindOrAdd(Section).Add({Key, Value.TrimStartAndEnd()});
    }
    UE_LOG(LogTemp, Display, TEXT("PALM_PAINT ini read: %s sections=%d"), *Path, GPaintSections.Num());
    return GPaintSections;
}

bool PaintDressing(const FPaintSections& Sections, const FString& Dressing, TArray<FPaintLine>& Out, int32 Depth)
{
    const TArray<FPaintLine>* Lines = Sections.Find((TEXT("dress.") + Dressing).ToLower());
    if (!Lines || Depth > 8) return false;
    for (const FPaintLine& Line : *Lines)
        if (Line.Key.Equals(TEXT("Base"), ESearchCase::IgnoreCase)) PaintDressing(Sections, Line.Value, Out, Depth + 1);
    for (const FPaintLine& Line : *Lines)
        if (!Line.Key.Equals(TEXT("Base"), ESearchCase::IgnoreCase)) Out.Add(Line);
    return true;
}

TArray<FString> PaintParts(const FString& Value)
{
    TArray<FString> Parts;
    Value.ParseIntoArray(Parts, TEXT(","), false);
    for (FString& Part : Parts) Part.TrimStartAndEndInline();
    return Parts;
}

bool PaintTargets(const FString& Target, const FString& Role, const FString& Shipped, const FString& Worn, const FString& Base)
{
    FString WantRole = TEXT("*"), WantMaterial = Target;
    if (Target.Contains(TEXT("/"))) Target.Split(TEXT("/"), &WantRole, &WantMaterial);
    if (WantRole != TEXT("*") && !WantRole.Equals(Role, ESearchCase::IgnoreCase)) return false;
    return WantMaterial == TEXT("*") || WantMaterial.Equals(Shipped, ESearchCase::IgnoreCase)
        || WantMaterial.Equals(Worn, ESearchCase::IgnoreCase) || WantMaterial.Equals(Base, ESearchCase::IgnoreCase);
}

FString PaintBaseName(UMaterialInterface* Material)
{
    UMaterial* Base = Material ? Material->GetBaseMaterial() : nullptr;
    return Base ? Base->GetName() : FString();
}

FString PaintQuote(const FString& Text)
{
    return TEXT("\"") + Text.ReplaceCharWithEscapedChar() + TEXT("\"");
}

FString PaintMaterialJson(UMaterialInterface* Material)
{
    FString Out = TEXT("{");
    Out += TEXT("\"path\": ") + PaintQuote(Material->GetPathName());
    Out += TEXT(", \"class\": ") + PaintQuote(Material->GetClass()->GetName());
    Out += TEXT(", \"base\": ") + PaintQuote(PaintBaseName(Material));
    FString Chain;
    for (UMaterialInterface* Walk = Material; Walk;)
    {
        UMaterialInstance* Instance = Cast<UMaterialInstance>(Walk);
        Walk = Instance ? Instance->Parent.Get() : nullptr;
        if (Walk) Chain += (Chain.IsEmpty() ? TEXT("") : TEXT(", ")) + PaintQuote(Walk->GetName());
    }
    Out += TEXT(", \"parents\": [") + Chain + TEXT("]");
    const TCHAR* Names[] = {TEXT("scalars"), TEXT("vectors"), TEXT("textures"), TEXT("switches")};
    const EMaterialParameterType Types[] = {EMaterialParameterType::Scalar, EMaterialParameterType::Vector, EMaterialParameterType::Texture, EMaterialParameterType::StaticSwitch};
    for (int32 Kind = 0; Kind < 4; ++Kind)
    {
        FPaintParameters Parameters;
        Material->GetAllParametersOfType(Types[Kind], Parameters);
        TArray<FString> Rows;
        for (const TPair<FMaterialParameterInfo, FMaterialParameterMetadata>& Pair : Parameters)
        {
            const FMaterialParameterValue& Value = Pair.Value.Value;
            if (Value.Type != Types[Kind]) continue;
            FString Text;
            if (Kind == 0) Text = FString::Printf(TEXT("%.6g"), Value.Float[0]);
            else if (Kind == 1) Text = FString::Printf(TEXT("[%.6g, %.6g, %.6g, %.6g]"), Value.Float[0], Value.Float[1], Value.Float[2], Value.Float[3]);
            else if (Kind == 2) Text = PaintQuote(Value.Texture ? Value.Texture->GetPathName() : FString());
            else Text = Value.Bool[0] ? TEXT("true") : TEXT("false");
            Rows.Add(PaintQuote(Pair.Key.Name.ToString()) + TEXT(": ") + Text);
        }
        Rows.Sort();
        Out += FString::Printf(TEXT(", \"%s\": {"), Names[Kind]) + FString::Join(Rows, TEXT(", ")) + TEXT("}");
    }
    return Out + TEXT("}");
}

void PaintStandMeshes(const FPaintStand& Stand, TArray<TPair<UMeshComponent*, FString>>& Out)
{
    if (AActor* Actor = Stand.Actor.Get())
    {
        TInlineComponentArray<UMeshComponent*> Meshes(Actor);
        for (UMeshComponent* Mesh : Meshes) Out.Add(TPair<UMeshComponent*, FString>(Mesh, TEXT("stand")));
    }
    for (const TWeakObjectPtr<AActor>& Weak : Stand.Fractured)
        if (AActor* Actor = Weak.Get())
        {
            TInlineComponentArray<UMeshComponent*> Meshes(Actor);
            for (UMeshComponent* Mesh : Meshes) Out.Add(TPair<UMeshComponent*, FString>(Mesh, TEXT("fractured ") + Actor->GetClass()->GetName()));
        }
}

FString PaintRole(const UActorComponent* Component, const TCHAR* Otherwise)
{
    for (const FName& Tag : Component->ComponentTags)
    {
        const FString Text = Tag.ToString();
        if (Text.StartsWith(TEXT("Role."))) return Text.RightChop(5);
    }
    return Otherwise;
}
}

FString UPalmPackPaint::IniPath()
{
    if (GPaintIni.IsEmpty())
    {
        if (!FParse::Value(FCommandLine::Get(), TEXT("-PalmPaintIni="), GPaintIni, false) || GPaintIni.IsEmpty())
            GPaintIni = FPaths::ConvertRelativePathToFull(FPaths::ProjectConfigDir() / TEXT("PalmPaint.ini"));
    }
    return GPaintIni;
}

int32 UPalmPackPaint::Dress(UPrimitiveComponent* Component, const FString& Dressing, const FString& Role)
{
    UMeshComponent* Mesh = Cast<UMeshComponent>(Component);
    if (!Mesh) return 0;
    const FPaintSections& Sections = PaintFile();
    TArray<FPaintLine> Lines;
    if (!PaintDressing(Sections, Dressing, Lines, 0))
    {
        UE_LOG(LogTemp, Warning, TEXT("PALM_PAINT dressing not found: %s (file %s)"), *Dressing, *GPaintRead);
        return 0;
    }
    Mesh->EmptyOverrideMaterials();
    int32 Total = 0;
    const int32 Slots = Mesh->GetNumMaterials();
    for (int32 Slot = 0; Slot < Slots; ++Slot)
    {
        UMaterialInterface* Shipped = Mesh->GetMaterial(Slot);
        if (!Shipped) continue;
        FPaintInstance& Cached = GPaintInstances.FindOrAdd(Dressing + TEXT("|") + Role + TEXT("|") + Shipped->GetPathName());
        UMaterialInstanceDynamic* Dynamic = Cached.Dynamic.Get();
        if (!Dynamic || Cached.Stamp != GPaintStamp)
        {
            const FString ShippedName = Shipped->GetName();
            const FString ShippedBase = PaintBaseName(Shipped);
            UMaterialInterface* Parent = Shipped;
            for (const FPaintLine& Line : Lines)
            {
                if (!Line.Key.Equals(TEXT("Swap"), ESearchCase::IgnoreCase)) continue;
                const TArray<FString> Parts = PaintParts(Line.Value);
                if (Parts.Num() < 2 || !PaintTargets(Parts[0], Role, ShippedName, ShippedName, ShippedBase)) continue;
                if (UMaterialInterface* Other = LoadObject<UMaterialInterface>(nullptr, *Parts[1])) Parent = Other;
                else UE_LOG(LogTemp, Warning, TEXT("PALM_PAINT swap material not found: %s"), *Parts[1]);
            }
            const FString Worn = Parent->GetName();
            const FString Base = PaintBaseName(Parent);
            FPaintParameters Scalars, Vectors, Textures;
            Parent->GetAllParametersOfType(EMaterialParameterType::Scalar, Scalars);
            Parent->GetAllParametersOfType(EMaterialParameterType::Vector, Vectors);
            Parent->GetAllParametersOfType(EMaterialParameterType::Texture, Textures);
            Dynamic = UMaterialInstanceDynamic::Create(Parent, GetTransientPackage());
            int32 Set = 0;
            for (const FPaintLine& Line : Lines)
            {
                const bool bScalar = Line.Key.Equals(TEXT("S"), ESearchCase::IgnoreCase);
                const bool bVector = Line.Key.Equals(TEXT("V"), ESearchCase::IgnoreCase);
                const bool bTexture = Line.Key.Equals(TEXT("T"), ESearchCase::IgnoreCase);
                if (!bScalar && !bVector && !bTexture) continue;
                const TArray<FString> Parts = PaintParts(Line.Value);
                if (Parts.Num() < 3 || !PaintTargets(Parts[0], Role, ShippedName, Worn, Base)) continue;
                const FName Parameter(*Parts[1]);
                const FMaterialParameterInfo Info(Parameter);
                if (bScalar)
                {
                    if (!Scalars.Contains(Info)) continue;
                    Dynamic->SetScalarParameterValue(Parameter, FCString::Atof(*Parts[2]));
                }
                else if (bVector)
                {
                    if (Parts.Num() < 5 || !Vectors.Contains(Info)) continue;
                    Dynamic->SetVectorParameterValue(Parameter, FLinearColor(FCString::Atof(*Parts[2]), FCString::Atof(*Parts[3]), FCString::Atof(*Parts[4]),
                        Parts.IsValidIndex(5) ? FCString::Atof(*Parts[5]) : 1.f));
                }
                else
                {
                    UTexture* Texture = Textures.Contains(Info) ? LoadObject<UTexture>(nullptr, *Parts[2]) : nullptr;
                    if (!Texture) continue;
                    Dynamic->SetTextureParameterValue(Parameter, Texture);
                }
                ++Set;
            }
            Cached.Dynamic = Dynamic;
            Cached.Stamp = GPaintStamp;
            Cached.Set = Set;
        }
        Total += Cached.Set;
        Mesh->SetMaterial(Slot, Dynamic);
    }

    Mesh->ComponentTags.RemoveAll([](const FName& Tag) { const FString Text = Tag.ToString(); return Text.StartsWith(TEXT("Paint.")) || Text.StartsWith(TEXT("Role.")); });
    Mesh->ComponentTags.Add(FName(*(TEXT("Paint.") + Dressing)));
    Mesh->ComponentTags.Add(FName(*(TEXT("Role.") + Role)));
    return Total;
}

int32 UPalmPackPaint::DressLike(AActor* Fractured, const UActorComponent* Module)
{
    if (!IsValid(Fractured) || !Module) return 0;
    FString Dressing, Role = TEXT("Wall");
    for (const FName& Tag : Module->ComponentTags)
    {
        const FString Text = Tag.ToString();
        if (Text.StartsWith(TEXT("Paint."))) Dressing = Text.RightChop(6);
        else if (Text.StartsWith(TEXT("Role."))) Role = Text.RightChop(5);
    }
    return Dressing.IsEmpty() ? 0 : DressActor(Fractured, Dressing, Role);
}

int32 UPalmPackPaint::DressActor(AActor* Actor, const FString& Dressing, const FString& Role)
{
    if (!IsValid(Actor)) return 0;
    int32 Total = 0;
    TInlineComponentArray<UMeshComponent*> Meshes(Actor);
    for (UMeshComponent* Mesh : Meshes) Total += Dress(Mesh, Dressing, Role);
    return Total;
}

int32 UPalmPackPaint::DressWorld(UObject* WorldContext, const FString& Dressing)
{
    UWorld* World = PaintWorld(WorldContext);
    if (!World) return 0;
    int32 Components = 0, Values = 0;
    for (TObjectIterator<UStaticMeshComponent> It; It; ++It)
    {
        UStaticMeshComponent* Component = *It;
        const UStaticMesh* Mesh = IsValid(Component) && Component->GetWorld() == World && Component->IsRegistered() ? Component->GetStaticMesh() : nullptr;
        if (!Mesh || !Mesh->GetPathName().StartsWith(TEXT("/Game/ConcreteCity/"))) continue;
        const FString Name = Mesh->GetName();
        Values += Dress(Component, Dressing, Name.Contains(TEXT("Pillar")) ? TEXT("Pillar") : Name.Contains(TEXT("Floor")) ? TEXT("Floor") : TEXT("Wall"));
        ++Components;
    }
    UE_LOG(LogTemp, Display, TEXT("PALM_PAINT world dressing=%s components=%d values=%d instances=%d"), *Dressing, Components, Values, GPaintInstances.Num());
    return Components;
}

FString UPalmPackPaint::Stand(UObject* WorldContext, const FString& Name, FVector At, float Yaw, const FString& Layout, const FString& Dressing)
{
    UWorld* World = PaintWorld(WorldContext);
    if (!World) return TEXT("no world");
    Remove(World, Name);
    const TArray<FPaintLine>* Found = PaintFile().Find((TEXT("stand.") + Layout).ToLower());
    if (!Found) return FString::Printf(TEXT("no layout %s in %s"), *Layout, *GPaintRead);
    const TArray<FPaintLine> Lines = *Found;
    double FootX = 700., FootY = 400., SlabHalf = 0.;
    for (const FPaintLine& Line : Lines)
    {
        const TArray<FString> Parts = PaintParts(Line.Value);
        if (Line.Key.Equals(TEXT("Foot"), ESearchCase::IgnoreCase) && Parts.Num() >= 2) { FootX = FCString::Atod(*Parts[0]); FootY = FCString::Atod(*Parts[1]); }
        if (Line.Key.Equals(TEXT("Slab"), ESearchCase::IgnoreCase) && Parts.Num() >= 1) SlabHalf = FCString::Atod(*Parts[0]);
    }

    const FTransform Flat(FRotator(0., Yaw, 0.), FVector(At.X, At.Y, 0.));
    double Ground = At.Z, GroundMax = At.Z;
    int32 Samples = 0;
    if (At.Z < -9000.)
    {
        double Low = 1.e9, High = -1.e9;
        for (int32 Corner = 0; Corner < 5; ++Corner)
        {
            const FVector Local(Corner == 4 ? 0. : ((Corner & 1) ? FootX : -FootX), Corner == 4 ? 0. : ((Corner & 2) ? FootY : -FootY), 0.);
            const FVector P = Flat.TransformPosition(Local);
            FHitResult Hit;
            if (!World->LineTraceSingleByObjectType(Hit, FVector(P.X, P.Y, 3000.), FVector(P.X, P.Y, -500.),
                    FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(PalmPaintGround), true)))
                continue;
            Low = FMath::Min(Low, Hit.ImpactPoint.Z);
            High = FMath::Max(High, Hit.ImpactPoint.Z);
            ++Samples;
        }
        Ground = Low < 1.e8 ? Low : 15.;
        GroundMax = High > -1.e8 ? High : Ground;
    }
    const FTransform ToWorld(FRotator(0., Yaw, 0.), FVector(At.X, At.Y, Ground));
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AActor* Actor = World->SpawnActor<AActor>(AActor::StaticClass(), ToWorld, Params);
    if (!Actor) return TEXT("no actor");
    USceneComponent* Root = NewObject<USceneComponent>(Actor, TEXT("PaintStandRoot"));
    Root->SetMobility(EComponentMobility::Static);
    Actor->SetRootComponent(Root);
    Root->SetWorldTransform(ToWorld);
    Root->RegisterComponent();

    int32 Modules = 0, Missing = 0, Values = 0;
    for (const FPaintLine& Line : Lines)
    {
        if (!Line.Key.Equals(TEXT("Module"), ESearchCase::IgnoreCase)) continue;

        const TArray<FString> Parts = PaintParts(Line.Value);
        UStaticMesh* Asset = Parts.Num() >= 7 ? LoadObject<UStaticMesh>(nullptr, *Parts[0]) : nullptr;
        if (!Asset)
        {
            ++Missing;
            UE_LOG(LogTemp, Warning, TEXT("PALM_PAINT stand %s: bad module line: %s"), *Name, *Line.Value);
            continue;
        }

        FVector Scale(1., 1., 1.);
        if (Parts.IsValidIndex(7) && !Parts[7].IsEmpty())
        {
            TArray<FString> Axes;
            Parts[7].ParseIntoArray(Axes, TEXT("|"), false);
            const double First = FCString::Atod(*Axes[0]);
            Scale = Axes.Num() >= 3 ? FVector(First, FCString::Atod(*Axes[1]), FCString::Atod(*Axes[2])) : FVector(First > 0. ? First : 1.);
        }
        UStaticMeshComponent* Module = NewObject<UStaticMeshComponent>(Actor);
        Module->SetMobility(EComponentMobility::Static);
        Module->SetStaticMesh(Asset);
        Module->SetCollisionProfileName(Parts[5].Equals(TEXT("Glow"), ESearchCase::IgnoreCase) ? TEXT("NoCollision") : TEXT("BlockAll"));
        Module->SetCanEverAffectNavigation(false);
        Module->ComponentTags.Add(FName(*Parts[6]));
        Module->ComponentTags.Add(FName(*(TEXT("Role.") + Parts[5])));
        Module->SetupAttachment(Root);
        Module->SetRelativeTransform(FTransform(FRotator(0., FCString::Atod(*Parts[4]), 0.),
            FVector(FCString::Atod(*Parts[1]), FCString::Atod(*Parts[2]), FCString::Atod(*Parts[3])), Scale));
        Module->RegisterComponent();
        Values += Dress(Module, Dressing, Parts[5]);
        ++Modules;
    }
    if (SlabHalf > 0.)
    {

        UBoxComponent* Box = NewObject<UBoxComponent>(Actor);
        Box->SetMobility(EComponentMobility::Static);
        Box->SetBoxExtent(FVector(SlabHalf, SlabHalf, 200.));
        Box->SetCollisionObjectType(ECC_WorldStatic);
        Box->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
        Box->SetCollisionResponseToAllChannels(ECR_Block);
        Box->SetGenerateOverlapEvents(false);
        Box->SetCanEverAffectNavigation(false);
        Box->SetupAttachment(Root);
        Box->SetRelativeLocation(FVector(0., 0., -202.));
        Box->RegisterComponent();
    }
    FPaintStand& Stand = GPaintStands.FindOrAdd(Name);
    Stand.Actor = Actor;
    Stand.Fractured.Reset();
    Stand.Dressing = Dressing;
    if (GPaintTexCap > 0) TexCap(GPaintTexCap);
    const FString Result = FString::Printf(TEXT("stand=%s layout=%s dressing=%s at=(%.0f,%.0f,%.1f) yaw=%.0f ground_samples=%d ground_min=%.1f ground_max=%.1f modules=%d bad_lines=%d values=%d instances=%d"),
        *Name, *Layout, *Dressing, At.X, At.Y, Ground, Yaw, Samples, Ground, GroundMax, Modules, Missing, Values, GPaintInstances.Num());
    UE_LOG(LogTemp, Display, TEXT("PALM_PAINT %s"), *Result);
    return Result;
}

FString UPalmPackPaint::Redress(UObject* WorldContext, const FString& Name, const FString& Dressing)
{
    FPaintStand* Stand = GPaintStands.Find(Name);
    AActor* Actor = Stand ? Stand->Actor.Get() : nullptr;
    if (!Actor) return TEXT("no such stand");
    int32 Components = 0, Values = 0;
    TInlineComponentArray<UMeshComponent*> Meshes(Actor);
    for (UMeshComponent* Mesh : Meshes)
    {
        Values += Dress(Mesh, Dressing, PaintRole(Mesh, TEXT("Wall")));
        ++Components;
    }
    for (const TWeakObjectPtr<AActor>& Weak : Stand->Fractured)
        if (AActor* Broken = Weak.Get())
        {
            FString Role = TEXT("Wall");
            for (const FName& Tag : Broken->Tags)
                if (Tag.ToString().StartsWith(TEXT("Role."))) Role = Tag.ToString().RightChop(5);
            Values += DressActor(Broken, Dressing, Role);
        }
    Stand->Dressing = Dressing;
    const FString Result = FString::Printf(TEXT("stand=%s dressing=%s components=%d values=%d instances=%d"), *Name, *Dressing, Components, Values, GPaintInstances.Num());
    UE_LOG(LogTemp, Display, TEXT("PALM_PAINT redress %s"), *Result);
    return Result;
}

FString UPalmPackPaint::Remove(UObject* WorldContext, const FString& Name)
{
    FPaintStand Stand;
    if (!GPaintStands.RemoveAndCopyValue(Name, Stand)) return TEXT("no such stand");
    for (const TWeakObjectPtr<AActor>& Weak : Stand.Fractured)
        if (AActor* Broken = Weak.Get()) Broken->Destroy();
    if (AActor* Actor = Stand.Actor.Get()) Actor->Destroy();
    return TEXT("removed");
}

FString UPalmPackPaint::Break(UObject* WorldContext, const FString& Name, const FString& Tag, int32 Index, const FString& Dressing, FVector FieldOffset, bool bField)
{
    UWorld* World = PaintWorld(WorldContext);
    FPaintStand* Stand = GPaintStands.Find(Name);
    AActor* Actor = Stand ? Stand->Actor.Get() : nullptr;
    if (!World || !Actor) return TEXT("no such stand");
    FString ClassPath, BombPath;
    if (const TArray<FPaintLine>* Lines = PaintFile().Find(TEXT("break")))
        for (const FPaintLine& Line : *Lines)
        {
            if (Line.Key.Equals(TEXT("Class.") + Tag, ESearchCase::IgnoreCase)) ClassPath = Line.Value;
            if (Line.Key.Equals(TEXT("Bomb"), ESearchCase::IgnoreCase)) BombPath = Line.Value;
        }
    UClass* Class = ClassPath.IsEmpty() ? nullptr : LoadClass<AActor>(nullptr, *ClassPath);
    if (!Class) return FString::Printf(TEXT("no fractured class for the tag %s"), *Tag);
    UStaticMeshComponent* Module = nullptr;
    int32 Seen = 0;
    TInlineComponentArray<UStaticMeshComponent*> Modules(Actor);
    for (UStaticMeshComponent* Candidate : Modules)
        if (Candidate->ComponentHasTag(FName(*Tag)) && Seen++ == Index) { Module = Candidate; break; }
    if (!Module) return FString::Printf(TEXT("no module %d with the tag %s"), Index, *Tag);
    const FTransform At = Module->GetComponentTransform();
    const FVector Middle = Module->Bounds.Origin;
    const FString Mesh = Module->GetStaticMesh() ? Module->GetStaticMesh()->GetName() : FString();
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AActor* Spawned = World->SpawnActor(Class, &At, Params);
    if (!Spawned) return TEXT("the fractured actor was not spawned");
    FString Slots;
    {
        TInlineComponentArray<UMeshComponent*> Meshes(Spawned);
        for (UMeshComponent* Piece : Meshes)
            for (int32 Slot = 0; Slot < Piece->GetNumMaterials(); ++Slot)
            {
                UMaterialInterface* Material = Piece->GetMaterial(Slot);
                Slots += FString::Printf(TEXT(" %s.%s[%d]=%s(%s)"), *Piece->GetClass()->GetName(), *Piece->GetName(), Slot,
                    Material ? *Material->GetName() : TEXT("none"), *PaintBaseName(Material));
            }
    }
    const FString Use = Dressing.IsEmpty() ? Stand->Dressing : Dressing;
    const FString Role = PaintRole(Module, TEXT("Wall"));
    if (!Dressing.IsEmpty()) Dress(Module, Dressing, Role);
    const int32 Values = DressLike(Spawned, Module);
    Spawned->Tags.Add(FName(*(TEXT("Role.") + Role)));
    Stand->Fractured.Add(Spawned);
    Module->DestroyComponent();
    bool bSpawnedField = false;
    FVector Where = Middle + Actor->GetActorTransform().TransformVector(FieldOffset);
    if (bField && !BombPath.IsEmpty())
        if (UClass* Bomb = LoadClass<AActor>(nullptr, *BombPath))
            if (AActor* Field = World->SpawnActor(Bomb, &Where, nullptr, Params))
            {
                Field->SetLifeSpan(3.f);
                bSpawnedField = true;
            }
    if (GPaintTexCap > 0) TexCap(GPaintTexCap);
    const FString Result = FString::Printf(TEXT("stand=%s tag=%s index=%d mesh=%s class=%s dressing=%s values=%d field=%d field_at=(%.0f,%.0f,%.0f) shipped_slots:%s"),
        *Name, *Tag, Index, *Mesh, *Class->GetName(), *Use, Values, bSpawnedField ? 1 : 0, Where.X, Where.Y, Where.Z, *Slots);
    UE_LOG(LogTemp, Display, TEXT("PALM_PAINT break %s"), *Result);
    return Result;
}

FString UPalmPackPaint::Dump(UObject* WorldContext, const FString& Name, const FString& File)
{
    const FPaintStand* Stand = GPaintStands.Find(Name);
    if (!Stand) return TEXT("no such stand");
    TArray<TPair<UMeshComponent*, FString>> Meshes;
    PaintStandMeshes(*Stand, Meshes);
    TMap<FString, FString> Materials;
    TArray<FString> Components;
    for (const TPair<UMeshComponent*, FString>& Pair : Meshes)
    {
        UMeshComponent* Mesh = Pair.Key;
        const UStaticMeshComponent* Module = Cast<UStaticMeshComponent>(Mesh);
        TArray<FString> Tags, Slots;
        for (const FName& Tag : Mesh->ComponentTags) Tags.Add(PaintQuote(Tag.ToString()));
        for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
        {
            UMaterialInterface* Worn = Mesh->GetMaterial(Slot);
            FString Row = Worn ? PaintQuote(Worn->GetName()) : TEXT("null");
            for (UMaterialInterface* Walk = Worn; Walk;)
            {
                if (!Materials.Contains(Walk->GetName())) Materials.Add(Walk->GetName(), PaintMaterialJson(Walk));
                UMaterialInstance* Instance = Cast<UMaterialInstance>(Walk);
                Walk = Instance ? Instance->Parent.Get() : nullptr;
            }
            UMaterialInstance* Instance = Cast<UMaterialInstance>(Worn);
            Slots.Add(FString::Printf(TEXT("{\"worn\": %s, \"over\": %s}"), *Row,
                Instance && Instance->Parent ? *PaintQuote(Instance->Parent->GetName()) : TEXT("null")));
        }
        const FBox Box = Mesh->Bounds.GetBox();
        const FVector Place = Mesh->GetComponentLocation();
        Components.Add(FString::Printf(TEXT("{\"owner\": %s, \"class\": %s, \"mesh\": %s, \"tags\": [%s], \"at\": [%.1f, %.1f, %.1f], \"yaw\": %.1f, \"min\": [%.1f, %.1f, %.1f], \"max\": [%.1f, %.1f, %.1f], \"slots\": [%s]}"),
            *PaintQuote(Pair.Value), *PaintQuote(Mesh->GetClass()->GetName()),
            *PaintQuote(Module && Module->GetStaticMesh() ? Module->GetStaticMesh()->GetName() : Mesh->GetName()), *FString::Join(Tags, TEXT(", ")),
            Place.X, Place.Y, Place.Z, Mesh->GetComponentRotation().Yaw, Box.Min.X, Box.Min.Y, Box.Min.Z, Box.Max.X, Box.Max.Y, Box.Max.Z, *FString::Join(Slots, TEXT(", "))));
    }
    TArray<FString> Names;
    Materials.GetKeys(Names);
    Names.Sort();
    TArray<FString> Rows;
    for (const FString& Material : Names) Rows.Add(PaintQuote(Material) + TEXT(": ") + Materials[Material]);
    const FString Json = FString::Printf(TEXT("{\"stand\": %s, \"dressing\": %s, \"ini\": %s,\n\"components\": [\n%s\n],\n\"materials\": {\n%s\n}}\n"),
        *PaintQuote(Name), *PaintQuote(Stand->Dressing), *PaintQuote(GPaintRead), *FString::Join(Components, TEXT(",\n")), *FString::Join(Rows, TEXT(",\n")));
    const bool bSaved = !File.IsEmpty() && FFileHelper::SaveStringToFile(Json, *File);
    const FString Result = FString::Printf(TEXT("stand=%s components=%d materials=%d saved=%d file=%s"), *Name, Components.Num(), Names.Num(), bSaved ? 1 : 0, *File);
    UE_LOG(LogTemp, Display, TEXT("PALM_PAINT dump %s"), *Result);
    return Result;
}

FString UPalmPackPaint::TexCap(int32 MaxSize)
{
    GPaintTexCap = FMath::Max(MaxSize, 0);
    int32 Seen = 0, Changed = 0, Limited = 0;
    for (TObjectIterator<UTexture2D> It; It; ++It)
    {
        UTexture2D* Texture = *It;
        if (!IsValid(Texture) || !Texture->GetPathName().StartsWith(TEXT("/Game/ConcreteCity/"))) continue;
        ++Seen;
#if WITH_EDITORONLY_DATA
        const int64 Size = FMath::Max<int64>(Texture->Source.GetSizeX(), Texture->Source.GetSizeY());
#else
        const int64 Size = FMath::Max<int64>(Texture->GetSizeX(), Texture->GetSizeY());
#endif
        int32 Bias = 0;
        while (GPaintTexCap > 0 && (Size >> Bias) > GPaintTexCap) ++Bias;
        if (Bias > 0) ++Limited;
        if (Texture->LODBias == Bias) continue;
        Texture->LODBias = Bias;
        Texture->UpdateResource();
        ++Changed;
    }
    const FString Result = FString::Printf(TEXT("cap=%d pack_textures_loaded=%d over_the_cap=%d changed_now=%d"), GPaintTexCap, Seen, Limited, Changed);
    UE_LOG(LogTemp, Display, TEXT("PALM_PAINT texcap %s"), *Result);
    return Result;
}

FString UPalmPackPaint::TexMem(UObject* WorldContext, const FString& Name, const FString& File)
{
    const FPaintStand* Stand = GPaintStands.Find(Name);
    if (!Stand) return TEXT("no such stand");
    TArray<TPair<UMeshComponent*, FString>> Meshes;
    PaintStandMeshes(*Stand, Meshes);
    TSet<UTexture*> Textures;
    for (const TPair<UMeshComponent*, FString>& Pair : Meshes)
        for (int32 Slot = 0; Slot < Pair.Key->GetNumMaterials(); ++Slot)
            if (UMaterialInterface* Material = Pair.Key->GetMaterial(Slot))
            {
                FPaintParameters Parameters;
                Material->GetAllParametersOfType(EMaterialParameterType::Texture, Parameters);
                for (const TPair<FMaterialParameterInfo, FMaterialParameterMetadata>& Parameter : Parameters)
                    if (Parameter.Value.Value.Type == EMaterialParameterType::Texture && Parameter.Value.Value.Texture) Textures.Add(Parameter.Value.Value.Texture);
            }
    TArray<FString> Rows;
    double Resident = 0., Biased = 0., All = 0.;
    int32 Pack = 0;
    for (UTexture* Texture : Textures)
    {
        const bool bPack = Texture->GetPathName().StartsWith(TEXT("/Game/ConcreteCity/"));
        const double R = Texture->CalcTextureMemorySizeEnum(TMC_ResidentMips), B = Texture->CalcTextureMemorySizeEnum(TMC_AllMipsBiased), A = Texture->CalcTextureMemorySizeEnum(TMC_AllMips);
        if (bPack) { Resident += R; Biased += B; All += A; ++Pack; }
        int64 SizeX = 0, SizeY = 0;
#if WITH_EDITORONLY_DATA
        SizeX = Texture->Source.GetSizeX();
        SizeY = Texture->Source.GetSizeY();
#endif
        Rows.Add(FString::Printf(TEXT("{\"texture\": %s, \"pack\": %s, \"source\": [%lld, %lld], \"lod_bias\": %d, \"resident_bytes\": %.0f, \"all_mips_biased_bytes\": %.0f, \"all_mips_bytes\": %.0f}"),
            *PaintQuote(Texture->GetPathName()), bPack ? TEXT("true") : TEXT("false"), SizeX, SizeY, Texture->LODBias, R, B, A));
    }
    Rows.Sort();
    const FString Totals = FString::Printf(TEXT("stand=%s cap=%d textures=%d pack_textures=%d resident_mb=%.1f all_mips_with_cap_mb=%.1f all_mips_as_authored_mb=%.1f"),
        *Name, GPaintTexCap, Textures.Num(), Pack, Resident / 1048576., Biased / 1048576., All / 1048576.);
    if (!File.IsEmpty())
        FFileHelper::SaveStringToFile(FString::Printf(TEXT("{\"totals\": %s,\n\"textures\": [\n%s\n]}\n"), *PaintQuote(Totals), *FString::Join(Rows, TEXT(",\n"))), *File);
    UE_LOG(LogTemp, Display, TEXT("PALM_PAINT texmem %s"), *Totals);
    return Totals;
}

FString UPalmPackPaint::WallColours(UObject* WorldContext, const FString& Material, FVector Min, FVector Max, const FString& File)
{
    UWorld* World = PaintWorld(WorldContext);
    if (!World) return TEXT("no world");
    const FBox Box(Min, Max);
    struct FSwatch { double Area = 0., Street = 0.; FVector2f UV = FVector2f::ZeroVector; int32 Triangles = 0; };
    TMap<FIntPoint, FSwatch> Swatches;
    UMaterialInterface* Found = nullptr;
    TArray<FString> Meshes;
    TSet<FString> SeenNames;
    int32 Triangles = 0, InBox = 0, WithData = 0, WithCpu = 0;
    double Area = 0.;
    for (TObjectIterator<UStaticMeshComponent> It; It; ++It)
    {
        UStaticMeshComponent* Component = *It;
        if (!IsValid(Component) || Component->GetWorld() != World || !Component->Bounds.GetBox().Intersect(Box)) continue;
        UStaticMesh* Mesh = Component->GetStaticMesh();
        ++InBox;
        const FStaticMeshRenderData* Data = Mesh ? Mesh->GetRenderData() : nullptr;
        if (!Data || Data->LODResources.Num() == 0) continue;
        ++WithData;
        const FStaticMeshLODResources& Lod = Data->LODResources[0];
        const FPositionVertexBuffer& Positions = Lod.VertexBuffers.PositionVertexBuffer;
        const FStaticMeshVertexBuffer& Vertices = Lod.VertexBuffers.StaticMeshVertexBuffer;
        for (const FStaticMeshSection& Section : Lod.Sections)
            if (UMaterialInterface* Worn = Component->GetMaterial(Section.MaterialIndex))
                if (Worn->GetName().Contains(TEXT("Paint")) || SeenNames.Num() < 12) SeenNames.Add(Worn->GetName());
        if (Positions.GetNumVertices() == 0 || !Positions.GetVertexData() || Vertices.GetNumTexCoords() == 0) continue;
        ++WithCpu;
        const FIndexArrayView Indices = Lod.IndexBuffer.GetArrayView();
        const FTransform ToWorld = Component->GetComponentTransform();
        int32 Here = 0;
        for (const FStaticMeshSection& Section : Lod.Sections)
        {
            UMaterialInterface* Worn = Component->GetMaterial(Section.MaterialIndex);
            if (!Worn || !Worn->GetName().Equals(Material, ESearchCase::IgnoreCase)) continue;
            Found = Worn;
            for (uint32 Triangle = 0; Triangle < Section.NumTriangles; ++Triangle)
            {
                const uint32 First = Section.FirstIndex + Triangle * 3;
                if (int32(First + 2) >= Indices.Num()) break;
                const uint32 I0 = Indices[First], I1 = Indices[First + 1], I2 = Indices[First + 2];
                const FVector A = ToWorld.TransformPosition(FVector(Positions.VertexPosition(I0)));
                const FVector B = ToWorld.TransformPosition(FVector(Positions.VertexPosition(I1)));
                const FVector C = ToWorld.TransformPosition(FVector(Positions.VertexPosition(I2)));
                const FVector Centre = (A + B + C) / 3.;
                if (!Box.IsInside(Centre)) continue;
                const FVector Cross = FVector::CrossProduct(B - A, C - A);
                const double Size = Cross.Size() * 0.5e-4;
                const FVector2f UV = Vertices.GetVertexUV(I0, 0);
                FSwatch& Swatch = Swatches.FindOrAdd(FIntPoint(FMath::FloorToInt32(FMath::Frac(UV.X) * 4096.f), FMath::FloorToInt32(FMath::Frac(UV.Y) * 4096.f)));
                Swatch.Area += Size;
                Swatch.UV = UV;
                ++Swatch.Triangles;
                if (FMath::Abs(Cross.GetSafeNormal().Y) > 0.7 && Centre.Y > 0.5 * (Min.Y + Max.Y)) Swatch.Street += Size;
                Area += Size;
                ++Triangles;
                ++Here;
            }
        }
        if (Here > 0) Meshes.Add(FString::Printf(TEXT("%s:%d"), *Mesh->GetName(), Here));
    }
    if (!Found)
        return FString::Printf(TEXT("no triangle wears %s in that box: components=%d with_render_data=%d with_vertices_in_memory=%d materials_seen=%s"),
            *Material, InBox, WithData, WithCpu, *FString::Join(SeenNames.Array(), TEXT(",")));

    struct FPicture { FString Parameter; FString Path; TArray64<uint8> Pixels; int32 X = 0, Y = 0, Bytes = 0; bool bSrgb = false; int32 Format = 0; };
    TArray<FPicture> Pictures;
    FPaintParameters Parameters;
    Found->GetAllParametersOfType(EMaterialParameterType::Texture, Parameters);
    for (const TPair<FMaterialParameterInfo, FMaterialParameterMetadata>& Pair : Parameters)
    {
        UTexture2D* Texture = Pair.Value.Value.Type == EMaterialParameterType::Texture ? Cast<UTexture2D>(Pair.Value.Value.Texture) : nullptr;
        if (!Texture) continue;
        FPicture& Picture = Pictures.AddDefaulted_GetRef();
        Picture.Parameter = Pair.Key.Name.ToString();
        Picture.Path = Texture->GetPathName();
        Picture.bSrgb = Texture->SRGB;
#if WITH_EDITORONLY_DATA
        Picture.Format = int32(Texture->Source.GetFormat());
        if (Texture->Source.IsValid() && (Texture->Source.GetFormat() == TSF_BGRA8 || Texture->Source.GetFormat() == TSF_G8) && Texture->Source.GetMipData(Picture.Pixels, 0))
        {
            Picture.X = int32(Texture->Source.GetSizeX());
            Picture.Y = int32(Texture->Source.GetSizeY());
            Picture.Bytes = Texture->Source.GetFormat() == TSF_BGRA8 ? 4 : 1;
        }
#endif
    }
    TArray<FIntPoint> Keys;
    Swatches.GetKeys(Keys);
    Keys.Sort([&Swatches](const FIntPoint& L, const FIntPoint& R) { return Swatches[L].Area > Swatches[R].Area; });
    TArray<FString> Rows;
    FString Top;
    for (int32 Index = 0; Index < Keys.Num(); ++Index)
    {
        const FSwatch& Swatch = Swatches[Keys[Index]];
        TArray<FString> Colours;
        for (const FPicture& Picture : Pictures)
        {
            if (Picture.Bytes == 0) continue;
            const int32 X = FMath::Clamp(FMath::FloorToInt32(FMath::Frac(Swatch.UV.X) * Picture.X), 0, Picture.X - 1);
            const int32 Y = FMath::Clamp(FMath::FloorToInt32(FMath::Frac(Swatch.UV.Y) * Picture.Y), 0, Picture.Y - 1);
            const uint8* Pixel = Picture.Pixels.GetData() + (int64(Y) * Picture.X + X) * Picture.Bytes;
            const FColor Colour = Picture.Bytes == 4 ? FColor(Pixel[2], Pixel[1], Pixel[0], Pixel[3]) : FColor(Pixel[0], Pixel[0], Pixel[0], 255);
            const FLinearColor Linear = Picture.bSrgb ? FLinearColor(Colour) : Colour.ReinterpretAsLinear();
            Colours.Add(FString::Printf(TEXT("%s: {\"linear\": [%.4f, %.4f, %.4f], \"stored8\": [%d, %d, %d, %d]}"), *PaintQuote(Picture.Parameter),
                Linear.R, Linear.G, Linear.B, Colour.R, Colour.G, Colour.B, Colour.A));
            if (Index < 3 && Picture.bSrgb)
                Top += FString::Printf(TEXT(" #%d %s uv=(%.4f,%.4f) %.0fm2 linear=(%.3f,%.3f,%.3f) srgb8=(%d,%d,%d)"), Index + 1, *Picture.Parameter, Swatch.UV.X, Swatch.UV.Y,
                    Swatch.Area, Linear.R, Linear.G, Linear.B, Colour.R, Colour.G, Colour.B);
        }
        Rows.Add(FString::Printf(TEXT("{\"uv\": [%.5f, %.5f], \"triangles\": %d, \"area_m2\": %.2f, \"share\": %.4f, \"upright_street_half_m2\": %.2f, \"colours\": {%s}}"),
            Swatch.UV.X, Swatch.UV.Y, Swatch.Triangles, Swatch.Area, Area > 0. ? Swatch.Area / Area : 0., Swatch.Street, *FString::Join(Colours, TEXT(", "))));
    }
    TArray<FString> Shown;
    for (const FPicture& Picture : Pictures)
        Shown.Add(FString::Printf(TEXT("{\"parameter\": %s, \"texture\": %s, \"srgb\": %s, \"source_size\": [%d, %d], \"source_format\": %d, \"read\": %s}"),
            *PaintQuote(Picture.Parameter), *PaintQuote(Picture.Path), Picture.bSrgb ? TEXT("true") : TEXT("false"), Picture.X, Picture.Y, Picture.Format, Picture.Bytes ? TEXT("true") : TEXT("false")));
    if (!File.IsEmpty())
        FFileHelper::SaveStringToFile(FString::Printf(TEXT("{\"material\": %s, \"box\": [[%.0f, %.0f, %.0f], [%.0f, %.0f, %.0f]], \"meshes\": %s, \"triangles\": %d, \"area_m2\": %.1f,\n\"material_record\": %s,\n\"textures\": [%s],\n\"swatches\": [\n%s\n]}\n"),
            *PaintQuote(Found->GetPathName()), Min.X, Min.Y, Min.Z, Max.X, Max.Y, Max.Z, *PaintQuote(FString::Join(Meshes, TEXT(" "))), Triangles, Area,
            *PaintMaterialJson(Found), *FString::Join(Shown, TEXT(", ")), *FString::Join(Rows, TEXT(",\n"))), *File);
    const FString Result = FString::Printf(TEXT("material=%s meshes=%s triangles=%d area_m2=%.0f swatches=%d top:%s"), *Found->GetName(), *FString::Join(Meshes, TEXT(",")), Triangles, Area, Keys.Num(), *Top);
    UE_LOG(LogTemp, Display, TEXT("PALM_PAINT wallcolours %s"), *Result);
    return Result;
}

FString UPalmPackPaint::FindMaterials(const FString& NamePart)
{
    TArray<FString> Rows;
    for (TObjectIterator<UMaterialInterface> It; It; ++It)
        if (IsValid(*It) && !It->IsA<UMaterialInstanceDynamic>() && It->GetName().Contains(NamePart) && It->GetPathName().StartsWith(TEXT("/Game/")))
            Rows.Add(FString::Printf(TEXT("%s(%s)"), *It->GetPathName(), *PaintBaseName(*It)));
    Rows.Sort();
    const FString Result = FString::Join(Rows, TEXT(" "));
    UE_LOG(LogTemp, Display, TEXT("PALM_PAINT findmaterials %s: %s"), *NamePart, *Result);
    return Result;
}

FString UPalmPackPaint::TextureMean(const FString& Path)
{
    UTexture2D* Texture = LoadObject<UTexture2D>(nullptr, *Path);
    if (!Texture) return FString::Printf(TEXT("no texture %s"), *Path);
    FString Result = FString::Printf(TEXT("texture=%s srgb=%d"), *Texture->GetName(), Texture->SRGB ? 1 : 0);
#if WITH_EDITORONLY_DATA
    TArray64<uint8> Pixels;
    const ETextureSourceFormat Format = Texture->Source.GetFormat();
    if (!Texture->Source.IsValid() || (Format != TSF_BGRA8 && Format != TSF_G8 && Format != TSF_RGBA16) || !Texture->Source.GetMipData(Pixels, 0))
        return Result + FString::Printf(TEXT(" source_format=%d not_read"), int32(Format));
    const int32 X = int32(Texture->Source.GetSizeX()), Y = int32(Texture->Source.GetSizeY()), Bytes = Format == TSF_BGRA8 ? 4 : 1;
    if (Format == TSF_RGBA16)
    {

        double Mean[4] = {0., 0., 0., 0.};
        int32 Zero[4] = {0, 0, 0, 0}, Faint[4] = {0, 0, 0, 0}, Tenth[4] = {0, 0, 0, 0}, Full[4] = {0, 0, 0, 0}, Grid = 0;
        for (int32 Row = 0; Row < 512; ++Row)
            for (int32 Column = 0; Column < 512; ++Column)
            {
                const uint16* Pixel = reinterpret_cast<const uint16*>(Pixels.GetData() + (int64((Row * 2 + 1) * Y / 1024) * X + (Column * 2 + 1) * X / 1024) * 8);
                for (int32 Channel = 0; Channel < 4; ++Channel)
                {
                    const double Value = Pixel[Channel] / 65535.;
                    Mean[Channel] += Value;
                    if (Pixel[Channel] == 0) ++Zero[Channel];
                    if (Value < 1. / 255.) ++Faint[Channel];
                    if (Value < 0.1) ++Tenth[Channel];
                    if (Value > 0.9) ++Full[Channel];
                }
                ++Grid;
            }
        Result += FString::Printf(TEXT(" source=%dx%d format=RGBA16"), X, Y);
        const TCHAR* Names[] = {TEXT("R"), TEXT("G"), TEXT("B"), TEXT("A")};
        for (int32 Channel = 0; Channel < 4; ++Channel)
            Result += FString::Printf(TEXT(" %s:mean=%.4f,zero=%.4f,under_1_of_255=%.4f,under_0.1=%.4f,over_0.9=%.4f"), Names[Channel], Mean[Channel] / Grid,
                double(Zero[Channel]) / Grid, double(Faint[Channel]) / Grid, double(Tenth[Channel]) / Grid, double(Full[Channel]) / Grid);
        UE_LOG(LogTemp, Display, TEXT("PALM_PAINT texturemean %s"), *Result);
        return Result;
    }
    FLinearColor Sum(0.f, 0.f, 0.f, 0.f), Low(1.f, 1.f, 1.f), High(0.f, 0.f, 0.f);
    double Alpha = 0.;
    int32 Count = 0;
    for (int32 Row = 0; Row < 128; ++Row)
        for (int32 Column = 0; Column < 128; ++Column)
        {
            const uint8* Pixel = Pixels.GetData() + (int64((Row * 2 + 1) * Y / 256) * X + (Column * 2 + 1) * X / 256) * Bytes;
            const FColor Colour = Bytes == 4 ? FColor(Pixel[2], Pixel[1], Pixel[0], Pixel[3]) : FColor(Pixel[0], Pixel[0], Pixel[0], 255);
            const FLinearColor Linear = Texture->SRGB ? FLinearColor(Colour) : Colour.ReinterpretAsLinear();
            Sum += Linear;
            Alpha += Colour.A / 255.;
            if (Linear.GetLuminance() < Low.GetLuminance()) Low = Linear;
            if (Linear.GetLuminance() > High.GetLuminance()) High = Linear;
            ++Count;
        }
    Sum = Sum / float(Count);
    Result += FString::Printf(TEXT(" source=%dx%d format=%d mean_linear=(%.4f,%.4f,%.4f) mean_alpha=%.3f darkest=(%.4f,%.4f,%.4f) lightest=(%.4f,%.4f,%.4f)"),
        X, Y, int32(Format), Sum.R, Sum.G, Sum.B, Alpha / Count, Low.R, Low.G, Low.B, High.R, High.G, High.B);
#endif
    UE_LOG(LogTemp, Display, TEXT("PALM_PAINT texturemean %s"), *Result);
    return Result;
}

static FAutoConsoleCommandWithWorldAndArgs CmdPalmPackPaintIni(TEXT("palm.PackPaint.Ini"),
    TEXT("palm.PackPaint.Ini <path>: the file the dressings and stand layouts are read from (default Config/PalmPaint.ini)."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld*)
    {
        if (Args.Num() >= 1) GPaintIni = Args[0];
        UE_LOG(LogTemp, Display, TEXT("PALM_PAINT ini=%s"), *UPalmPackPaint::IniPath());
    }));

static FAutoConsoleCommandWithWorldAndArgs CmdPalmPackPaintStand(TEXT("palm.PackPaint.Stand"),
    TEXT("palm.PackPaint.Stand <name> <x> <y> <z|auto> <yaw> <layout> <dressing>: spawns the test block of whole modules [Stand.<layout>], dressed with [Dress.<dressing>]."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
    {
        if (!World || Args.Num() < 7) return;
        const double Z = Args[3].Equals(TEXT("auto"), ESearchCase::IgnoreCase) ? -10000. : FCString::Atod(*Args[3]);
        UPalmPackPaint::Stand(World, Args[0], FVector(FCString::Atod(*Args[1]), FCString::Atod(*Args[2]), Z), FCString::Atof(*Args[4]), Args[5], Args[6]);
    }));

static FAutoConsoleCommandWithWorldAndArgs CmdPalmPackPaintDress(TEXT("palm.PackPaint.Dress"),
    TEXT("palm.PackPaint.Dress <name> <dressing>: another dressing on a stand that exists."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
    {
        if (World && Args.Num() >= 2) UPalmPackPaint::Redress(World, Args[0], Args[1]);
    }));

static FAutoConsoleCommandWithWorldAndArgs CmdPalmPackPaintBreak(TEXT("palm.PackPaint.Break"),
    TEXT("palm.PackPaint.Break <name> <tag> <index> [dressing] [field 0|1]: one module of the stand is replaced by its fractured actor, dressed as a piece."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
    {
        if (!World || Args.Num() < 3) return;
        UPalmPackPaint::Break(World, Args[0], Args[1], FCString::Atoi(*Args[2]), Args.IsValidIndex(3) ? Args[3] : FString(), FVector(0., 0., -100.),
            !Args.IsValidIndex(4) || FCString::Atoi(*Args[4]) != 0);
    }));

static FAutoConsoleCommandWithWorldAndArgs CmdPalmPackPaintRemove(TEXT("palm.PackPaint.Remove"),
    TEXT("palm.PackPaint.Remove <name>: removes a stand and its fractured actors."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
    {
        if (World && Args.Num() >= 1) UPalmPackPaint::Remove(World, Args[0]);
    }));

static FAutoConsoleCommandWithWorldAndArgs CmdPalmPackPaintDump(TEXT("palm.PackPaint.Dump"),
    TEXT("palm.PackPaint.Dump <name> <file>: every component, slot and material parameter of a stand as JSON."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
    {
        if (World && Args.Num() >= 2) UPalmPackPaint::Dump(World, Args[0], Args[1]);
    }));

static FAutoConsoleCommandWithWorldAndArgs CmdPalmPackPaintTexCap(TEXT("palm.PackPaint.TexCap"),
    TEXT("palm.PackPaint.TexCap <pixels>: the pack's textures limited to that size in this process (0 = as authored)."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld*)
    {
        if (Args.Num() >= 1) UPalmPackPaint::TexCap(FCString::Atoi(*Args[0]));
    }));

static FAutoConsoleCommandWithWorldAndArgs CmdPalmPackPaintTexMem(TEXT("palm.PackPaint.TexMem"),
    TEXT("palm.PackPaint.TexMem <name> [file]: memory of the textures a stand's materials name."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
    {
        if (World && Args.Num() >= 1) UPalmPackPaint::TexMem(World, Args[0], Args.IsValidIndex(1) ? Args[1] : FString());
    }));

static FAutoConsoleCommandWithWorldAndArgs CmdPalmPackPaintWallColours(TEXT("palm.PackPaint.WallColours"),
    TEXT("palm.PackPaint.WallColours <material name> <x0> <y0> <z0> <x1> <y1> <z1> [file]: the game's wall colours in a box, read from the texels its triangles point to."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
    {
        if (!World || Args.Num() < 7) return;
        UPalmPackPaint::WallColours(World, Args[0], FVector(FCString::Atod(*Args[1]), FCString::Atod(*Args[2]), FCString::Atod(*Args[3])),
            FVector(FCString::Atod(*Args[4]), FCString::Atod(*Args[5]), FCString::Atod(*Args[6])), Args.IsValidIndex(7) ? Args[7] : FString());
    }));

static FAutoConsoleCommandWithWorldAndArgs CmdPalmPackPaintWorld(TEXT("palm.PackPaint.World"),
    TEXT("palm.PackPaint.World <dressing>: every mesh of the bought pack that stands in the world (a placed pack building too) wears that dressing; the role is read from the mesh's name (Pillar, Floor, else Wall)."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
    {
        if (World && Args.Num() >= 1) UPalmPackPaint::DressWorld(World, Args[0]);
    }));
