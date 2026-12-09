#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HKPCGWorldActor.generated.h"
class UPCGComponent;
class UPCGGraph;

/**
 * Runtime/editor bridge to Unreal's native Procedural Content Generation framework.
 * The actual PCG graph is an Unreal asset authored with the PCG graph editor.
 */
UCLASS(Blueprintable)
class HAUNTEDKINGDOM_API AHKPCGWorldActor : public AActor
{
 GENERATED_BODY()
public:
 AHKPCGWorldActor();
 UFUNCTION(CallInEditor, BlueprintCallable, Category="World Generation") void GenerateWorld();
 UFUNCTION(CallInEditor, BlueprintCallable, Category="World Generation") void CleanupGeneratedWorld();
 UFUNCTION(BlueprintPure, Category="World Generation") UPCGComponent* GetPCGComponent() const { return PCGComponent; }
protected:
 virtual void BeginPlay() override;
 UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="PCG") TObjectPtr<UPCGComponent> PCGComponent;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="PCG") TObjectPtr<UPCGGraph> GenerationGraph;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="PCG|Runtime") bool bGenerateAtBeginPlay=false;
 UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="PCG|Runtime") bool bRegenerateOnGraphChange=false;
};