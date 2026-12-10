#include "HKEnemySquadSubsystem.h"
#include "HKEnemyCharacter.h"
#include "HKThreatMemoryComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "NavigationSystem.h"

void UHKEnemySquadSubsystem::ShareThreat(AHKEnemyCharacter* Source,AActor* Suspect,FVector Location,float Confidence,float Radius)
{
    if (!GetWorld()||!IsValid(Source)||!IsValid(Suspect)) return;
    PruneInvalid();
    FHKSquadContact& Contact=Contacts.FindOrAdd(Suspect);
    Contact.Suspect=Suspect; Contact.LastKnownLocation=Location; Contact.Confidence=FMath::Max(Contact.Confidence,FMath::Clamp(Confidence,0.0f,1.0f));
    Contact.LastUpdateTime=GetWorld()->GetTimeSeconds();
    TArray<TWeakObjectPtr<AHKEnemyCharacter>>& Team=Responders.FindOrAdd(Suspect);
    for (TActorIterator<AHKEnemyCharacter> It(GetWorld());It;++It)
    {
        AHKEnemyCharacter* Candidate=*It;
        if (!IsValid(Candidate)||Candidate==Source||FVector::DistSquared(Candidate->GetActorLocation(),Source->GetActorLocation())>FMath::Square(Radius)) continue;
        if (Team.Contains(Candidate)) continue;
        Team.Add(Candidate);
        if (Candidate->GetThreatMemory()) Candidate->GetThreatMemory()->AddVisualEvidence(Suspect,Location,FMath::Clamp(Confidence*0.72f,0.12f,0.65f));
    }
    Team.RemoveAll([](const TWeakObjectPtr<AHKEnemyCharacter>& Item){return !Item.IsValid();});
    Contact.RespondingEnemies=Team.Num();
}
void UHKEnemySquadSubsystem::ClearThreat(AActor* Suspect)
{
    if (!IsValid(Suspect)) return;
    Contacts.Remove(Suspect); Responders.Remove(Suspect);
}
bool UHKEnemySquadSubsystem::GetSquadContact(AActor* Suspect,FHKSquadContact& OutContact) const
{
    const FHKSquadContact* Found=Contacts.Find(Suspect); if (!Found) return false; OutContact=*Found; return true;
}
bool UHKEnemySquadSubsystem::GetTacticalPosition(AHKEnemyCharacter* Enemy,AActor* Suspect,FVector& OutLocation,float Radius) const
{
    if (!IsValid(Enemy)||!IsValid(Suspect)||!GetWorld()) return false;
    const TArray<TWeakObjectPtr<AHKEnemyCharacter>>* Team=Responders.Find(Suspect);
    int32 Slot=0;
    if (Team)
    {
        for (int32 Index=0;Index<Team->Num();++Index) if ((*Team)[Index].Get()==Enemy) { Slot=Index+1; break; }
    }
    const float Angle=(static_cast<float>(Slot)*2.39996323f)+FMath::DegreesToRadians(static_cast<float>(Enemy->GetUniqueID()%37));
    const FVector Desired=Suspect->GetActorLocation()+FVector(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius,0.0f);
    if (UNavigationSystemV1* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
    {
        FNavLocation Projected;
        if (Nav->ProjectPointToNavigation(Desired,Projected,FVector(220,220,400))) { OutLocation=Projected.Location; return true; }
        return false;
    }
    OutLocation=Desired; return true;
}
int32 UHKEnemySquadSubsystem::GetRespondingEnemyCount(AActor* Suspect) const
{
    const TArray<TWeakObjectPtr<AHKEnemyCharacter>>* Team=Responders.Find(Suspect); if (!Team) return 0;
    int32 Count=0; for (const auto& Enemy: *Team) if (Enemy.IsValid()) ++Count; return Count;
}
void UHKEnemySquadSubsystem::PruneInvalid()
{
    for (auto It=Contacts.CreateIterator();It;++It) if (!It.Key().IsValid()) It.RemoveCurrent();
    for (auto It=Responders.CreateIterator();It;++It)
    {
        if (!It.Key().IsValid()) { It.RemoveCurrent(); continue; }
        It.Value().RemoveAll([](const TWeakObjectPtr<AHKEnemyCharacter>& Enemy){return !Enemy.IsValid();});
    }
}
void UHKEnemySquadSubsystem::Deinitialize() { Contacts.Reset(); Responders.Reset(); Super::Deinitialize(); }
