#include "HKBatRoostActor.h"
#include "Components/SceneComponent.h"
#include "Components/BoxComponent.h"

AHKBatRoostActor::AHKBatRoostActor()
{
    PrimaryActorTick.bCanEverTick = false;
    RoostRoot = CreateDefaultSubobject<USceneComponent>(TEXT("RoostRoot"));
    SetRootComponent(RoostRoot);
    RoostBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("RoostBounds"));
    RoostBounds->SetupAttachment(RoostRoot);
    RoostBounds->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    RoostBounds->SetCollisionResponseToAllChannels(ECR_Ignore);
    RoostBounds->SetBoxExtent(FVector(220,160,140));
}

void AHKBatRoostActor::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    RebuildRoostSlots();
}

void AHKBatRoostActor::BeginPlay()
{
    Super::BeginPlay();
    // Rebuild only if an editor-authored slot list is absent. Existing occupied
    // runtime slots must never be reset by a cosmetic refresh.
    if (Slots.IsEmpty()) RebuildRoostSlots();
}

void AHKBatRoostActor::RebuildRoostSlots()
{
    const int32 Count = FMath::Clamp(SlotCount,1,64);
    Slots.Reset(Count);
    FRandomStream Random(StableSeed);
    const int32 Columns = FMath::Max(1,FMath::CeilToInt(FMath::Sqrt(static_cast<float>(Count))));
    const int32 Rows = FMath::Max(1,FMath::CeilToInt(static_cast<float>(Count)/Columns));
    const float Width = (Columns-1)*SlotSpacing;
    const float Depth = (Rows-1)*SlotSpacing;
    for (int32 Index=0; Index<Count; ++Index)
    {
        const int32 Column = Index%Columns;
        const int32 Row = Index/Columns;
        const float X = -Width*0.5f + Column*SlotSpacing;
        const float Y = -Depth*0.5f + Row*SlotSpacing;
        const float Z = Random.FRandRange(-VerticalJitter,VerticalJitter)*SlotSpacing;
        const FRotator Facing(180.0f,Random.FRandRange(-18.0f,18.0f),0.0f);
        FHKRoostSlot& Slot = Slots.AddDefaulted_GetRef();
        Slot.LocalTransform = FTransform(Facing,LocalSlotOrigin+FVector(X,Y,Z),FVector::OneVector);
        Slot.bOccupied = false;
        Slot.OccupantId = INDEX_NONE;
    }
}

int32 AHKBatRoostActor::GetAvailableSlotCount() const
{
    int32 Available=0;
    for (const FHKRoostSlot& Slot:Slots) if (!Slot.bOccupied) ++Available;
    return Available;
}
bool AHKBatRoostActor::IsSlotAvailable(int32 Index) const
{
    return Slots.IsValidIndex(Index) && !Slots[Index].bOccupied;
}

bool AHKBatRoostActor::GetWorldSlot(int32 Index,FTransform& OutTransform) const
{
    if (!Slots.IsValidIndex(Index)) return false;
    OutTransform=Slots[Index].LocalTransform*RoostRoot->GetComponentTransform();
    return true;
}

bool AHKBatRoostActor::ReserveSlot(int32 Index,int32 OccupantId)
{
    if (!Slots.IsValidIndex(Index)||Slots[Index].bOccupied||OccupantId==INDEX_NONE) return false;
    Slots[Index].bOccupied=true;
    Slots[Index].OccupantId=OccupantId;
    return true;
}

void AHKBatRoostActor::ReleaseSlot(int32 Index,int32 OccupantId)
{
    if (!Slots.IsValidIndex(Index)) return;
    FHKRoostSlot& Slot=Slots[Index];
    if (Slot.bOccupied&&(OccupantId==INDEX_NONE||Slot.OccupantId==OccupantId))
    {
        Slot.bOccupied=false;
        Slot.OccupantId=INDEX_NONE;
    }
}

void AHKBatRoostActor::ReleaseAllSlots()
{
    for (FHKRoostSlot& Slot:Slots)
    {
        Slot.bOccupied=false;
        Slot.OccupantId=INDEX_NONE;
    }
}
