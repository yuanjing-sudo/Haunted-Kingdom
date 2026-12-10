#include "HKDungeonLayoutGenerator.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"

AHKDungeonLayoutGenerator::AHKDungeonLayoutGenerator()
{
    PrimaryActorTick.bCanEverTick = false;
    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("DungeonLayoutRoot"));
    SetRootComponent(SceneRoot);
}
void AHKDungeonLayoutGenerator::ClearLayout()
{
    for (UBoxComponent* C : GeneratedVolumes) if (IsValid(C)) C->DestroyComponent();
    for (USceneComponent* C : GeneratedAnchors) if (IsValid(C)) C->DestroyComponent();
    GeneratedVolumes.Reset(); GeneratedAnchors.Reset();
}
void AHKDungeonLayoutGenerator::AddVolume(FName Id, const FTransform& Transform, const FVector& Extent, FName Tag)
{
    UBoxComponent* C = NewObject<UBoxComponent>(this, MakeUniqueObjectName(this,UBoxComponent::StaticClass(),Id),RF_Transactional);
    if (!C) return;
    C->SetBoxExtent(Extent); C->SetCollisionEnabled(ECollisionEnabled::NoCollision); C->SetGenerateOverlapEvents(false);
    C->ComponentTags.Add(TEXT("HK.Dungeon.SemanticVolume")); C->ComponentTags.Add(Tag);
    C->SetupAttachment(SceneRoot); C->SetRelativeTransform(Transform); AddInstanceComponent(C); C->RegisterComponent();
    GeneratedVolumes.Add(C);
}
void AHKDungeonLayoutGenerator::AddAnchor(FName Id, const FTransform& Transform)
{
    USceneComponent* C = NewObject<USceneComponent>(this,MakeUniqueObjectName(this,USceneComponent::StaticClass(),Id),RF_Transactional);
    if (!C) return;
    C->ComponentTags.Add(TEXT("HK.Dungeon.Anchor")); C->ComponentTags.Add(Id);
    C->SetupAttachment(SceneRoot); C->SetRelativeTransform(Transform); AddInstanceComponent(C); C->RegisterComponent();
    GeneratedAnchors.Add(C);
}
bool AHKDungeonLayoutGenerator::ValidateLayout()
{
    TSet<FName> Ids;
    TMap<FName,TArray<FName>> Adjacency;
    bool bValid=true;
    for (const FHKDungeonRoomNode& Room:Rooms)
    {
        if (Room.RoomId.IsNone() || Ids.Contains(Room.RoomId))
        { UE_LOG(LogTemp,Error,TEXT("Dungeon layout: empty or duplicate room ID.")); bValid=false; continue; }
        Ids.Add(Room.RoomId); Adjacency.Add(Room.RoomId,TArray<FName>());
        if (Room.HalfExtent.X<=0 || Room.HalfExtent.Y<=0 || Room.HalfExtent.Z<=0)
        { UE_LOG(LogTemp,Error,TEXT("Dungeon room '%s' has invalid bounds."),*Room.RoomId.ToString()); bValid=false; }
    }
    for (const FHKDungeonConnection& Link:Connections)
    {
        if (Link.FromRoom==Link.ToRoom || !Ids.Contains(Link.FromRoom) || !Ids.Contains(Link.ToRoom))
        { UE_LOG(LogTemp,Error,TEXT("Invalid dungeon connection '%s' -> '%s'."),*Link.FromRoom.ToString(),*Link.ToRoom.ToString()); bValid=false; continue; }
        Adjacency.FindOrAdd(Link.FromRoom).Add(Link.ToRoom); Adjacency.FindOrAdd(Link.ToRoom).Add(Link.FromRoom);
        if (Link.bLocked && Link.RequiredKeyId.IsNone())
        { UE_LOG(LogTemp,Error,TEXT("Locked connection '%s' -> '%s' has no key ID."),*Link.FromRoom.ToString(),*Link.ToRoom.ToString()); bValid=false; }
        if (Link.CorridorWidth<100 || Link.CorridorHeight<100)
        { UE_LOG(LogTemp,Error,TEXT("Dungeon connection has invalid corridor dimensions.")); bValid=false; }
    }
    if (!Ids.Contains(EntranceRoom) || !Ids.Contains(ExitRoom))
    { UE_LOG(LogTemp,Error,TEXT("Dungeon entrance or exit room is missing.")); bValid=false; }
    else
    {
        TSet<FName> Visited; TArray<FName> Queue; Queue.Add(EntranceRoom); Visited.Add(EntranceRoom);
        for (int32 Head=0;Head<Queue.Num();++Head)
            for (const FName Next:Adjacency.FindRef(Queue[Head]))
                if (!Visited.Contains(Next)) { Visited.Add(Next); Queue.Add(Next); }
        if (!Visited.Contains(ExitRoom))
        { UE_LOG(LogTemp,Error,TEXT("Dungeon exit '%s' is unreachable."),*ExitRoom.ToString()); bValid=false; }
        if (bRequireAllRoomsReachable && Visited.Num()!=Ids.Num())
        { UE_LOG(LogTemp,Error,TEXT("%d dungeon rooms are disconnected."),Ids.Num()-Visited.Num()); bValid=false; }
    }
    if (bValid)
        UE_LOG(LogTemp,Display,TEXT("Dungeon validation PASSED: %d rooms, %d links."),Rooms.Num(),Connections.Num());
    else
        UE_LOG(LogTemp,Error,TEXT("Dungeon validation FAILED: %d rooms, %d links."),Rooms.Num(),Connections.Num());
    return bValid;
}
void AHKDungeonLayoutGenerator::GenerateLayout()
{
    ClearLayout(); if (!ValidateLayout()) return;
    for (const FHKDungeonRoomNode& Room:Rooms)
    {
        AddVolume(FName(*FString::Printf(TEXT("Room_%s"),*Room.RoomId.ToString())),Room.Transform,Room.HalfExtent,
            Room.bIsCriticalPath?TEXT("HK.Dungeon.CriticalPath"):TEXT("HK.Dungeon.Room"));
        AddAnchor(FName(*FString::Printf(TEXT("Room_%s_Center"),*Room.RoomId.ToString())),Room.Transform);
        AddAnchor(FName(*FString::Printf(TEXT("Room_%s_Encounter"),*Room.RoomId.ToString())),
            Room.Transform*FTransform(FVector(0,0,80)));
    }
    for (int32 I=0;I<Connections.Num();++I)
    {
        const FHKDungeonConnection& Link=Connections[I];
        const FHKDungeonRoomNode* A=Rooms.FindByPredicate([&](const FHKDungeonRoomNode& R){return R.RoomId==Link.FromRoom;});
        const FHKDungeonRoomNode* B=Rooms.FindByPredicate([&](const FHKDungeonRoomNode& R){return R.RoomId==Link.ToRoom;});
        if (!A || !B) continue;
        const FVector Start=A->Transform.GetLocation(), End=B->Transform.GetLocation(), Delta=End-Start;
        const float Length=Delta.Size(); if (Length<100) continue;
        const FVector Direction=Delta.GetSafeNormal(); const FRotator Facing=Delta.Rotation();
        const FVector Mid=(Start+End)*0.5f;
        const FVector Extent(Length*0.5f,FMath::Max(80.0f,Link.CorridorWidth*0.5f),FMath::Max(100.0f,Link.CorridorHeight*0.5f));
        const FName Tag=Link.bSecretPassage?TEXT("HK.Dungeon.SecretPassage"):(Link.bLocked?TEXT("HK.Dungeon.LockedConnection"):TEXT("HK.Dungeon.Connection"));
        AddVolume(FName(*FString::Printf(TEXT("Link_%02d_%s_%s"),I,*Link.FromRoom.ToString(),*Link.ToRoom.ToString())),
            FTransform(Facing,Mid),Extent,Tag);
        AddAnchor(FName(*FString::Printf(TEXT("Door_%02d_A"),I)),FTransform(Facing,Start+Direction*A->HalfExtent.GetMax()));
        AddAnchor(FName(*FString::Printf(TEXT("Door_%02d_B"),I)),FTransform(Facing,End-Direction*B->HalfExtent.GetMax()));
    }
    UE_LOG(LogTemp,Display,TEXT("Generated dungeon semantic layout: %d volumes, %d anchors."),GeneratedVolumes.Num(),GeneratedAnchors.Num());
}
USceneComponent* AHKDungeonLayoutGenerator::FindDungeonAnchor(FName AnchorId) const
{
    for (USceneComponent* C:GeneratedAnchors) if (IsValid(C)&&C->ComponentTags.Contains(AnchorId)) return C;
    return nullptr;
}
