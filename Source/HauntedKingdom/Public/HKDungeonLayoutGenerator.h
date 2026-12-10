#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKDungeonLayoutGenerator.generated.h"
class UBoxComponent;
class USceneComponent;

USTRUCT(BlueprintType)
struct FHKDungeonRoomNode
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon") FName RoomId = NAME_None;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon") FTransform Transform = FTransform::Identity;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon", meta=(ClampMin="200.0")) FVector HalfExtent = FVector(700,700,350);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon") FName RoomType = TEXT("Exploration");
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon") bool bIsCriticalPath = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon") bool bIsOptionalSecret = false;
};
USTRUCT(BlueprintType)
struct FHKDungeonConnection
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon") FName FromRoom = NAME_None;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon") FName ToRoom = NAME_None;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon", meta=(ClampMin="100.0")) float CorridorWidth = 260.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon", meta=(ClampMin="100.0")) float CorridorHeight = 300.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon") bool bLocked = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon") FName RequiredKeyId = NAME_None;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon") bool bSecretPassage = false;
};

/** Authored dungeon topology. Generates semantic room/corridor volumes and named gameplay anchors, not placeholder architecture. */
UCLASS(Blueprintable)
class HAUNTEDKINGDOM_API AHKDungeonLayoutGenerator : public AActor
{
    GENERATED_BODY()
public:
    AHKDungeonLayoutGenerator();
    UFUNCTION(CallInEditor, BlueprintCallable, Category="Haunted Kingdom|Dungeon") void GenerateLayout();
    UFUNCTION(CallInEditor, BlueprintCallable, Category="Haunted Kingdom|Dungeon") void ClearLayout();
    UFUNCTION(CallInEditor, BlueprintCallable, Category="Haunted Kingdom|Dungeon") bool ValidateLayout();
    UFUNCTION(BlueprintPure, Category="Haunted Kingdom|Dungeon") USceneComponent* FindDungeonAnchor(FName AnchorId) const;
protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Dungeon") TObjectPtr<USceneComponent> SceneRoot;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon|Design") TArray<FHKDungeonRoomNode> Rooms;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon|Design") TArray<FHKDungeonConnection> Connections;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon|Design") FName EntranceRoom = TEXT("Entrance");
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon|Design") FName ExitRoom = TEXT("BossSanctum");
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dungeon|Design") bool bRequireAllRoomsReachable = true;
    UPROPERTY(Transient) TArray<TObjectPtr<UBoxComponent>> GeneratedVolumes;
    UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> GeneratedAnchors;
private:
    void AddAnchor(FName Id, const FTransform& Transform);
    void AddVolume(FName Id, const FTransform& Transform, const FVector& Extent, FName Tag);
};
