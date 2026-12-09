#include "HKCastleWorldGenerator.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AHKCastleWorldGenerator::AHKCastleWorldGenerator()
{
    PrimaryActorTick.bCanEverTick = false;
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(SceneRoot);

    auto MakeHISM = [this](const TCHAR* Name)
    {
        UHierarchicalInstancedStaticMeshComponent* C = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(Name);
        C->SetupAttachment(SceneRoot);
        C->SetMobility(EComponentMobility::Static);
        C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        C->SetGenerateOverlapEvents(false);
        return C;
    };
    TerrainTiles = MakeHISM(TEXT("LandscapeTileInstances"));
    Stonework = MakeHISM(TEXT("CastleStoneInstances"));
    Towers = MakeHISM(TEXT("CastleTowerInstances"));
    Roofs = MakeHISM(TEXT("CastleRoofInstances"));
    Windows = MakeHISM(TEXT("CastleWindowInstances"));
    Paths = MakeHISM(TEXT("RoadAndCourtyardInstances"));
    LandscapeDetails = MakeHISM(TEXT("LandscapeDetailInstances"));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (Cube.Succeeded()) CubeMesh = Cube.Object;
    if (Cylinder.Succeeded()) CylinderMesh = Cylinder.Object;
    if (Cone.Succeeded()) ConeMesh = Cone.Object;
    if (Sphere.Succeeded()) SphereMesh = Sphere.Object;

    TerrainTiles->SetStaticMesh(CubeMesh);
    Stonework->SetStaticMesh(CubeMesh);
    Towers->SetStaticMesh(CylinderMesh);
    Roofs->SetStaticMesh(ConeMesh);
    Windows->SetStaticMesh(CubeMesh);
    Paths->SetStaticMesh(CubeMesh);
    LandscapeDetails->SetStaticMesh(SphereMesh);
}

void AHKCastleWorldGenerator::AddBox(UHierarchicalInstancedStaticMeshComponent* Component,
    const FVector& Location, const FVector& Scale, const FRotator& Rotation)
{
    if (!Component || !Component->GetStaticMesh()) return;
    Component->AddInstance(FTransform(Rotation, Location, Scale));
}

void AHKCastleWorldGenerator::ClearGeneratedWorld()
{
    TerrainTiles->ClearInstances();
    Stonework->ClearInstances();
    Towers->ClearInstances();
    Roofs->ClearInstances();
    Windows->ClearInstances();
    Paths->ClearInstances();
    LandscapeDetails->ClearInstances();
}

void AHKCastleWorldGenerator::GenerateCastleAndLandscape()
{
    ClearGeneratedWorld();
    FRandomStream Random(Seed);
    BuildLandscape(Random);
    BuildCastle();
    BuildDetails(Random);
    UE_LOG(LogTemp, Display, TEXT("HK Castle Generator: built %d terrain tiles, %d stone pieces, %d tower pieces, %d roof pieces and %d dressing instances."),
        TerrainTiles->GetInstanceCount(), Stonework->GetInstanceCount(), Towers->GetInstanceCount(),
        Roofs->GetInstanceCount(), LandscapeDetails->GetInstanceCount());
}

void AHKCastleWorldGenerator::BuildLandscape(FRandomStream& Random)
{
    const int32 Resolution = FMath::Clamp(LandscapeResolution, 20, 100);
    const float Half = (Resolution - 1) * LandscapeTileSize * 0.5f;
    for (int32 Y = 0; Y < Resolution; ++Y)
    {
        for (int32 X = 0; X < Resolution; ++X)
        {
            const float WX = (X * LandscapeTileSize - Half) / 6500.0f;
            const float WY = (Y * LandscapeTileSize - Half) / 6500.0f;
            const float Broad = FMath::PerlinNoise2D(FVector2D(WX * 0.75f, WY * 0.75f));
            const float Fine = FMath::PerlinNoise2D(FVector2D(WX * 2.8f + 17.0f, WY * 2.8f - 9.0f));
            const float Ridge = FMath::Max(0.0f, FMath::PerlinNoise2D(FVector2D(WX * 0.42f + 50.0f, WY * 0.42f + 30.0f)));
            const float Height = Broad * LandscapeHeight * 0.52f + Fine * 110.0f + Ridge * LandscapeHeight * 0.32f;
            const FVector Location(X * LandscapeTileSize - Half, Y * LandscapeTileSize - Half, Height - 180.0f);
            AddBox(TerrainTiles, Location, FVector(LandscapeTileSize / 100.0f, LandscapeTileSize / 100.0f, 2.0f));
        }
    }

    // A broad stone approach, courtyard apron and radial road toward the gate.
    for (int32 I = 0; I < 34; ++I)
    {
        const float Y = -CastleHalfExtent - 850.0f - I * 380.0f;
        AddBox(Paths, FVector(0.0f, Y, 12.0f), FVector(5.2f, 1.85f, 0.12f));
        AddBox(Paths, FVector(-6500.0f + I * 390.0f, 0.0f, 10.0f), FVector(1.7f, 5.0f, 0.10f));
    }
}

void AHKCastleWorldGenerator::BuildCastle()
{
    const float H = CastleHalfExtent;
    const float SegmentLength = (H * 2.0f) / WallSegmentsPerSide;
    const float WallZ = WallHeight * 0.5f;
    const float WallThickness = 1.25f;

    // Four curtain walls, repeated stone courses and crenellated parapets.
    for (int32 Side = 0; Side < 4; ++Side)
    {
        for (int32 I = 0; I < WallSegmentsPerSide; ++I)
        {
            const float Along = -H + SegmentLength * (I + 0.5f);
            FVector P;
            FRotator R = FRotator::ZeroRotator;
            if (Side == 0) P = FVector(Along, -H, WallZ);
            else if (Side == 1) P = FVector(Along, H, WallZ);
            else if (Side == 2) { P = FVector(-H, Along, WallZ); R.Yaw = 90.0f; }
            else { P = FVector(H, Along, WallZ); R.Yaw = 90.0f; }

            // Lower wall plinth, main wall and upper coping as distinct courses.
            AddBox(Stonework, P + FVector(0,0,-WallHeight*0.34f), FVector(SegmentLength/100.0f, WallThickness, 3.2f), R);
            AddBox(Stonework, P, FVector(SegmentLength/100.0f, WallThickness, 7.2f), R);
            AddBox(Stonework, P + FVector(0,0,WallHeight*0.39f), FVector(SegmentLength/100.0f, WallThickness*1.12f, 0.65f), R);
            for (int32 C = 0; C < 3; ++C)
            {
                const float Offset = (C - 1) * SegmentLength * 0.27f;
                FVector Merlon = P + FVector(0,0,WallHeight*0.57f);
                if (Side < 2) Merlon.X += Offset; else Merlon.Y += Offset;
                AddBox(Stonework, Merlon, FVector(1.0f, 1.45f, 1.15f), R);
            }
        }
    }

    // Four massive round corner towers with tiered shafts, parapets and conical roofs.
    for (int32 SX : {-1, 1})
    {
        for (int32 SY : {-1, 1})
        {
            const FVector P(SX * H, SY * H, 0.0f);
            AddBox(Towers, P + FVector(0,0,WallHeight*0.34f), FVector(4.7f,4.7f,WallHeight*0.72f/100.0f));
            AddBox(Towers, P + FVector(0,0,WallHeight*0.76f), FVector(2.65f,2.65f,0.65f));
            AddBox(Roofs, P + FVector(0,0,WallHeight*1.25f), FVector(2.8f,2.8f,2.7f));
            for (int32 Level = 0; Level < 4; ++Level)
            {
                const float Z = 280.0f + Level * 300.0f;
                AddBox(Windows, P + FVector(0,0,Z), FVector(0.12f,0.48f,0.95f));
            }
        }
    }

    // Central keep: broad base, tall main block, four smaller turrets and roofline.
    AddBox(Stonework, FVector(0,0,650), FVector(20.0f,16.0f,13.0f));
    AddBox(Stonework, FVector(0,0,1550), FVector(17.0f,13.0f,7.0f));
    AddBox(Stonework, FVector(0,0,2050), FVector(17.8f,13.8f,0.8f));
    AddBox(Roofs, FVector(0,0,2750), FVector(10.0f,8.0f,6.5f));
    for (int32 SX : {-1,1})
    {
        for (int32 SY : {-1,1})
        {
            const FVector P(SX * 1450.0f, SY * 1150.0f, 0.0f);
            AddBox(Towers, P + FVector(0,0,1850), FVector(2.3f,2.3f,23.0f));
            AddBox(Roofs, P + FVector(0,0,3150), FVector(1.55f,1.55f,3.0f));
        }
    }

    // Gatehouse, twin gate towers, raised portcullis frame and a drawbridge.
    AddBox(Stonework, FVector(0,-H,WallHeight*0.75f), FVector(5.4f,2.0f,4.0f));
    for (int32 SX : {-1,1})
    {
        const FVector P(SX * 850.0f, -H - 120.0f, 0.0f);
        AddBox(Towers, P + FVector(0,0,1050), FVector(1.7f,1.7f,21.0f));
        AddBox(Roofs, P + FVector(0,0,2300), FVector(2.0f,2.0f,2.5f));
    }
    AddBox(Stonework, FVector(0,-H-780.0f,100.0f), FVector(8.0f,8.0f,0.55f));
    AddBox(Stonework, FVector(0,-H-100.0f,850.0f), FVector(0.25f,0.25f,12.0f));

    // Inner courtyard cloisters, four wings, covered walkways and corner arcades.
    for (int32 I = 0; I < 18; ++I)
    {
        const float X = -3300.0f + I * 390.0f;
        AddBox(Stonework, FVector(X,-3100,340), FVector(1.75f,0.9f,3.4f));
        AddBox(Stonework, FVector(X,3100,340), FVector(1.75f,0.9f,3.4f));
        AddBox(Stonework, FVector(-3100,X,340), FVector(0.9f,1.75f,3.4f));
        AddBox(Stonework, FVector(3100,X,340), FVector(0.9f,1.75f,3.4f));
        AddBox(Stonework, FVector(X,-3100,690), FVector(1.8f,0.95f,0.25f));
        AddBox(Stonework, FVector(X,3100,690), FVector(1.8f,0.95f,0.25f));
    }

    // Repeated slit windows on the exterior and the keep facade.
    for (int32 I = 0; I < WallSegmentsPerSide * 2; ++I)
    {
        const float Along = -H + (I + 0.5f) * SegmentLength;
        AddBox(Windows, FVector(Along,-H-64,WallHeight*0.52f), FVector(0.10f,0.12f,0.62f));
        AddBox(Windows, FVector(Along,H+64,WallHeight*0.52f), FVector(0.10f,0.12f,0.62f));
        AddBox(Windows, FVector(-H-64,Along,WallHeight*0.52f), FVector(0.12f,0.10f,0.62f));
        AddBox(Windows, FVector(H+64,Along,WallHeight*0.52f), FVector(0.12f,0.10f,0.62f));
    }
    for (int32 Floor = 0; Floor < 5; ++Floor)
    {
        for (int32 I = 0; I < 7; ++I)
        {
            const float X = -1200.0f + I * 400.0f;
            const float Z = 500.0f + Floor * 420.0f;
            AddBox(Windows, FVector(X,-810,Z), FVector(0.12f,0.16f,0.72f));
            AddBox(Windows, FVector(X,810,Z), FVector(0.12f,0.16f,0.72f));
        }
    }
}

void AHKCastleWorldGenerator::BuildDetails(FRandomStream& Random)
{
    const float H = CastleHalfExtent;
    for (int32 I = 0; I < DetailCandidates; ++I)
    {
        const float Angle = Random.FRandRange(0.0f, 2.0f * PI);
        const float Distance = Random.FRandRange(H + 900.0f, H + 9500.0f);
        const float X = FMath::Cos(Angle) * Distance;
        const float Y = FMath::Sin(Angle) * Distance;
        if (FMath::Abs(X) < H + 700.0f && FMath::Abs(Y) < H + 700.0f) continue;

        const float Scale = Random.FRandRange(0.45f, 2.4f);
        const float Z = FMath::PerlinNoise2D(FVector2D(X/6500.0f,Y/6500.0f))*LandscapeHeight*0.25f;
        const FRotator Rotation(0.0f, Random.FRandRange(0.0f,360.0f), Random.FRandRange(-12.0f,12.0f));
        AddBox(LandscapeDetails, FVector(X,Y,Z+40.0f), FVector(Scale,Scale,Scale*Random.FRandRange(0.4f,1.8f)), Rotation);
    }

    // Courtyard paving: thousands of small, offset stone slabs, not one flat plane.
    for (int32 Y = -12; Y <= 12; ++Y)
    {
        for (int32 X = -12; X <= 12; ++X)
        {
            const float JX = Random.FRandRange(-38.0f,38.0f);
            const float JY = Random.FRandRange(-38.0f,38.0f);
            AddBox(Paths, FVector(X*245.0f+JX,Y*245.0f+JY,18.0f),
                FVector(Random.FRandRange(1.0f,2.25f),Random.FRandRange(0.75f,1.5f),0.10f),
                FRotator(0.0f,Random.FRandRange(-5.0f,5.0f),0.0f));
        }
    }
}
