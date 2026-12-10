#include "HKEncounterDirectorSubsystem.h"
#include "HKEnemyCharacter.h"
#include "HKWorldSimulationSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "NavigationSystem.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

void UHKEncounterDirectorSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection); RandomStream.Initialize(GetWorld()?GetWorld()->GetUniqueID()+7331:7331);
    if (UWorld* World=GetWorld()) World->GetTimerManager().SetTimer(EvaluationTimer,this,&UHKEncounterDirectorSubsystem::EvaluateEncounterPressure,FMath::Max(2.0f,EvaluationInterval),true);
}
void UHKEncounterDirectorSubsystem::Deinitialize()
{
    if (UWorld* World=GetWorld()) World->GetTimerManager().ClearTimer(EvaluationTimer);
    Profiles.Reset(); ActiveEnemies.Reset(); LastSpawnTimes.Reset(); Super::Deinitialize();
}
void UHKEncounterDirectorSubsystem::RegisterProfile(const FHKEncounterProfile& Profile)
{
    if (Profile.ProfileId.IsNone()||Profile.AllowedEnemies.Num()==0) return;
    for (FHKEncounterProfile& Existing:Profiles) if (Existing.ProfileId==Profile.ProfileId) { Existing=Profile; return; }
    Profiles.Add(Profile);
}
void UHKEncounterDirectorSubsystem::SetThreatPressure(float Pressure) { ThreatPressure=FMath::Clamp(Pressure,0.0f,1.0f); UpdateIntensity(); }
void UHKEncounterDirectorSubsystem::SetEncounterEnabled(bool bValue) { bEnabled=bValue; }
bool UHKEncounterDirectorSubsystem::TrySpawnEncounter(FName ProfileId)
{
    if (!bEnabled||!GetWorld()) return false;
    const FHKEncounterProfile* Profile=FindProfile(ProfileId); if (!Profile) return false;
    PruneActiveEnemies(); if (ActiveEnemies.Num()>=MaximumActiveEnemies) return false;
    const double Now=GetWorld()->GetTimeSeconds();
    if (const double* Last=LastSpawnTimes.Find(ProfileId)) if (Now-*Last<Profile->CooldownSeconds) return false;
    ACharacter* Player=UGameplayStatics::GetPlayerCharacter(this,0); if (!IsValid(Player)) return false;
    if (Profile->bNightOnly)
    {
        const UHKWorldSimulationSubsystem* Simulation=GetWorld()->GetSubsystem<UHKWorldSimulationSubsystem>();
        if (!Simulation||(Simulation->GetWorldPhase()!=EHKWorldPhase::Night&&Simulation->GetWorldPhase()!=EHKWorldPhase::DeepNight)) return false;
    }
    FTransform SpawnTransform; if (!FindSpawnTransform(*Profile,SpawnTransform)) return false;
    const int32 Available=MaximumActiveEnemies-ActiveEnemies.Num();
    const int32 Low=FMath::Clamp(Profile->MinimumGroupSize,1,Available);
    const int32 High=FMath::Clamp(Profile->MaximumGroupSize,Low,Available);
    const int32 Count=RandomStream.RandRange(Low,High); int32 Spawned=0;
    for (int32 Index=0;Index<Count;++Index)
    {
        const int32 ClassIndex=RandomStream.RandRange(0,Profile->AllowedEnemies.Num()-1);
        TSubclassOf<AHKEnemyCharacter> Class=Profile->AllowedEnemies[ClassIndex]; if (!Class) continue;
        FTransform Candidate=SpawnTransform;
        Candidate.AddToTranslation(FVector(RandomStream.FRandRange(-180.0f,180.0f),RandomStream.FRandRange(-180.0f,180.0f),0.0f));
        AHKEnemyCharacter* Enemy=GetWorld()->SpawnActorDeferred<AHKEnemyCharacter>(Class,Candidate,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding);
        if (!Enemy) continue;
        Enemy->FinishSpawning(Candidate); ActiveEnemies.Add(Enemy); ++Spawned;
    }
    if (Spawned==0) return false;
    LastSpawnTimes.Add(ProfileId,Now); OnEncounterSpawned.Broadcast(ProfileId,Spawned); return true;
}
void UHKEncounterDirectorSubsystem::EvaluateEncounterPressure()
{
    if (!bEnabled||!GetWorld()) return;
    PruneActiveEnemies(); if (!IsValid(UGameplayStatics::GetPlayerCharacter(this,0))) return;
    float NightBonus=0.0f;
    if (const UHKWorldSimulationSubsystem* Simulation=GetWorld()->GetSubsystem<UHKWorldSimulationSubsystem>())
    {
        const EHKWorldPhase Phase=Simulation->GetWorldPhase();
        NightBonus=(Phase==EHKWorldPhase::Night||Phase==EHKWorldPhase::DeepNight)?0.2f:0.0f;
    }
    const float PopulationPressure=FMath::Clamp(ActiveEnemies.Num()/static_cast<float>(FMath::Max(1,MaximumActiveEnemies)),0.0f,1.0f);
    const float Combined=FMath::Clamp(ThreatPressure*0.65f+NightBonus-PopulationPressure*0.35f,0.0f,1.0f);
    SetThreatPressure(Combined);
    if (Profiles.Num()==0||RandomStream.FRand()>AmbientSpawnChance*(0.35f+Combined)) return;
    TrySpawnEncounter(Profiles[RandomStream.RandRange(0,Profiles.Num()-1)].ProfileId);
}
void UHKEncounterDirectorSubsystem::PruneActiveEnemies()
{
    ActiveEnemies.RemoveAll([](const TObjectPtr<AHKEnemyCharacter>& Enemy){ return !IsValid(Enemy)||Enemy->IsActorBeingDestroyed(); });
}
void UHKEncounterDirectorSubsystem::UpdateIntensity()
{
    EHKEncounterIntensity Next=EHKEncounterIntensity::Quiet;
    if (ThreatPressure>=0.82f) Next=EHKEncounterIntensity::Critical;
    else if (ThreatPressure>=0.62f) Next=EHKEncounterIntensity::Dangerous;
    else if (ThreatPressure>=0.4f) Next=EHKEncounterIntensity::Threatened;
    else if (ThreatPressure>=0.18f) Next=EHKEncounterIntensity::Uneasy;
    if (Next!=Intensity) { const EHKEncounterIntensity Previous=Intensity; Intensity=Next; OnIntensityChanged.Broadcast(Previous,Intensity); }
}
bool UHKEncounterDirectorSubsystem::FindSpawnTransform(const FHKEncounterProfile& Profile,FTransform& OutTransform) const
{
    ACharacter* Player=UGameplayStatics::GetPlayerCharacter(this,0); if (!IsValid(Player)||!GetWorld()) return false;
    UNavigationSystemV1* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
    if (Profile.bRequireNavigation&&!Nav) return false;
    const FVector Origin=Player->GetActorLocation();
    for (int32 Attempt=0;Attempt<28;++Attempt)
    {
        const float Angle=RandomStream.FRandRange(0.0f,2.0f*PI);
        const float Distance=RandomStream.FRandRange(Profile.MinimumPlayerDistance,Profile.MaximumPlayerDistance);
        FVector Candidate=Origin+FVector(FMath::Cos(Angle)*Distance,FMath::Sin(Angle)*Distance,0.0f);
        if (Nav) { FNavLocation Projected; if (!Nav->ProjectPointToNavigation(Candidate,Projected,FVector(350,350,500))) continue; Candidate=Projected.Location; }
        if (Profile.bAvoidPlayerView&&!IsSpawnPointHidden(Candidate,Player)) continue;
        bool bCrowded=false;
        for (const TObjectPtr<AHKEnemyCharacter>& Existing:ActiveEnemies)
            if (IsValid(Existing)&&FVector::DistSquared(Existing->GetActorLocation(),Candidate)<FMath::Square(Profile.MinimumSpawnSpacing)) { bCrowded=true; break; }
        if (bCrowded) continue;
        OutTransform=FTransform(FRotator(0.0f,(Origin-Candidate).Rotation().Yaw,0.0f),Candidate); return true;
    }
    return false;
}
bool UHKEncounterDirectorSubsystem::IsSpawnPointHidden(FVector Point,AActor* Player) const
{
    if (!IsValid(Player)||!GetWorld()) return false;
    const FVector Eye=Player->GetActorLocation()+FVector(0,0,60.0f);
    if (FVector::DotProduct(Player->GetActorForwardVector(),(Point-Eye).GetSafeNormal())<0.15f) return true;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(HKEncounterSpawnVisibility),true,Player); FHitResult Hit;
    return GetWorld()->LineTraceSingleByChannel(Hit,Eye,Point+FVector(0,0,70.0f),ECC_Visibility,Params);
}
const FHKEncounterProfile* UHKEncounterDirectorSubsystem::FindProfile(FName ProfileId) const
{
    return Profiles.FindByPredicate([ProfileId](const FHKEncounterProfile& Profile){return Profile.ProfileId==ProfileId;});
}
