#include "HKBatColonySubsystem.h"
#include "HKBatCreature.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimationAsset.h"
#include "HKBatRoostActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "HKWorldSimulationSubsystem.h"
#include "HKWildlifeHabitatSubsystem.h"

void UHKBatColonySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Random.Initialize(0xB47C01);
}

void UHKBatColonySubsystem::Deinitialize()
{
    if (UWorld* World=GetWorld())
    {
        World->GetTimerManager().ClearTimer(SimulationTimer);
        World->GetTimerManager().ClearTimer(DepartureTimer);
    }
    for (FResident& Resident:Residents)
    {
        if (Resident.Roost.IsValid()) Resident.Roost->ReleaseSlot(Resident.Slot,Resident.StableId);
    }
    Residents.Reset();
    Roosts.Reset();
    Super::Deinitialize();
}

void UHKBatColonySubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);
    for (TActorIterator<AHKBatRoostActor> It(&InWorld);It;++It) RegisterRoost(*It);
    InWorld.GetTimerManager().SetTimer(SimulationTimer,this,&UHKBatColonySubsystem::SimulationStep,
        FMath::Max(0.1f,SimulationInterval),true);
    bInitialized=true;
    RefreshPopulation();
}

void UHKBatColonySubsystem::RegisterRoost(AHKBatRoostActor* Roost)
{
    if (!IsValid(Roost)) return;
    Roosts.RemoveAll([](const TWeakObjectPtr<AHKBatRoostActor>& Item){return !Item.IsValid();});
    if (!Roosts.Contains(Roost)) Roosts.Add(Roost);
    if (bInitialized) RefreshPopulation();
}

void UHKBatColonySubsystem::UnregisterRoost(AHKBatRoostActor* Roost)
{
    if (!Roost) return;
    for (FResident& Resident:Residents)
    {
        if (Resident.Roost.Get()==Roost)
        {
            if (Resident.Actor.IsValid())
                Resident.Actor->TakeOffTo(Resident.Actor->GetActorLocation()+FVector(0,0,500));
            Resident.Roost.Reset();
            Resident.Slot=INDEX_NONE;
        }
    }
    Roosts.RemoveAll([Roost](const TWeakObjectPtr<AHKBatRoostActor>& Item){return !Item.IsValid()||Item.Get()==Roost;});
}

void UHKBatColonySubsystem::ConfigureColony(TSubclassOf<AHKBatCreature> CreatureClass,int32 Population,int32 Seed)
{
    if (CreatureClass) BatClass=CreatureClass;
    DesiredPopulation=FMath::Clamp(Population,0,256);
    Random.Initialize(Seed);
    RefreshPopulation();
}

void UHKBatColonySubsystem::SetHabitatContext(FName SpeciesId,FName BiomeId)
{
    if(!SpeciesId.IsNone())HabitatSpeciesId=SpeciesId;
    if(!BiomeId.IsNone())HabitatBiomeId=BiomeId;
    if(UHKWorldSimulationSubsystem* Simulation=GetWorld()?GetWorld()->GetSubsystem<UHKWorldSimulationSubsystem>():nullptr)
    {
        FHKBiomeEcologyState Existing;
        if(!Simulation->GetBiomeState(HabitatBiomeId,Existing))
            Simulation->RegisterBiome(HabitatBiomeId,0.58f,0.0f);
    }
}

void UHKBatColonySubsystem::SetAppearanceAssets(USkeletalMesh* Mesh,UAnimationAsset* Hanging,UAnimationAsset* Perched,
    UAnimationAsset* Takeoff,UAnimationAsset* Flying,UAnimationAsset* Landing,UAnimationAsset* Grooming)
{
    if(Mesh)BatSkeletalMesh=Mesh;
    if(Hanging)HangAnimation=Hanging;
    if(Perched)PerchAnimation=Perched;
    if(Takeoff)TakeoffAnimation=Takeoff;
    if(Flying)FlightAnimation=Flying;
    if(Landing)LandingAnimation=Landing;
    if(Grooming)GroomAnimation=Grooming;
    for(FResident& Resident:Residents)
        if(Resident.Actor.IsValid())
            Resident.Actor->ConfigureAppearance(BatSkeletalMesh,HangAnimation,PerchAnimation,
                TakeoffAnimation,FlightAnimation,LandingAnimation,GroomAnimation);
}

void UHKBatColonySubsystem::SetDayProgress(float NormalizedDayProgress)
{
    DayProgress=FMath::Fmod(FMath::Max(0.0f,NormalizedDayProgress),1.0f);
}

bool UHKBatColonySubsystem::IsNight() const
{
    // The day wraps at 1.0; night occupies the interval after dusk and before dawn.
    return DayProgress>=NightStart||DayProgress<DawnStart;
}

int32 UHKBatColonySubsystem::CountAvailableSlots() const
{
    int32 Count=0;
    for (const TWeakObjectPtr<AHKBatRoostActor>& Roost:Roosts)
        if (Roost.IsValid()) Count+=Roost->GetAvailableSlotCount();
    return Count;
}

void UHKBatColonySubsystem::RefreshPopulation()
{
    if (!GetWorld()||!BatClass) return;
    PruneInvalidResidents();
    const int32 Needed=FMath::Max(0,DesiredPopulation-Residents.Num());
    if (Needed==0) return;
    AssignRoosts();
}

void UHKBatColonySubsystem::AssignRoosts()
{
    if (!GetWorld()||!BatClass) return;
    int32 Attempts=0;
    while (Residents.Num()<DesiredPopulation&&Attempts<DesiredPopulation*4)
    {
        ++Attempts;
        AHKBatRoostActor* Chosen=nullptr;
        int32 BestSlots=0;
        for (const TWeakObjectPtr<AHKBatRoostActor>& Candidate:Roosts)
        {
            if (!Candidate.IsValid()) continue;
            const int32 Slots=Candidate->GetAvailableSlotCount();
            if (Slots>BestSlots) { BestSlots=Slots; Chosen=Candidate.Get(); }
        }
        if (!Chosen) break;
        int32 SlotIndex=INDEX_NONE;
        for (int32 Index=0;Index<Chosen->GetSlotCount();++Index)
        {
            FTransform SlotTransform;
            if (Chosen->GetWorldSlot(Index,SlotTransform))
            {
                // Reservation is performed before spawn to prevent duplicate
                // assignment if construction scripts trigger re-entrant refresh.
                const int32 Id=NextResidentId++;
                if (!Chosen->ReserveSlot(Index,Id)) continue;
                FActorSpawnParameters Params;
                Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
                AHKBatCreature* Bat=GetWorld()->SpawnActor<AHKBatCreature>(BatClass,SlotTransform,Params);
                if (!Bat)
                {
                    Chosen->ReleaseSlot(Index,Id);
                    continue;
                }
                Bat->ConfigureAppearance(BatSkeletalMesh,HangAnimation,PerchAnimation,
                    TakeoffAnimation,FlightAnimation,LandingAnimation,GroomAnimation);
                Bat->HangFrom(Chosen->RoostRoot,SlotTransform.GetLocation(),SlotTransform.Rotator());
                FResident& Resident=Residents.AddDefaulted_GetRef();
                Resident.Actor=Bat;
                Resident.Roost=Chosen;
                Resident.Slot=Index;
                Resident.StableId=Id;
                SlotIndex=Index;
                break;
            }
        }
        if (SlotIndex==INDEX_NONE) break;
    }
}

void UHKBatColonySubsystem::PruneInvalidResidents()
{
    for (int32 Index=Residents.Num()-1;Index>=0;--Index)
    {
        FResident& Resident=Residents[Index];
        if (Resident.Actor.IsValid()) continue;
        if (Resident.Roost.IsValid()) Resident.Roost->ReleaseSlot(Resident.Slot,Resident.StableId);
        Residents.RemoveAtSwap(Index,1,false);
    }
}

void UHKBatColonySubsystem::SimulationStep()
{
    if (!GetWorld()) return;
    PruneInvalidResidents();
    if (const UHKWorldSimulationSubsystem* WorldSimulation = GetWorld()->GetSubsystem<UHKWorldSimulationSubsystem>())
        DayProgress = static_cast<float>(WorldSimulation->GetSnapshot().WorldHours / 24.0);
    if (UHKWorldSimulationSubsystem* WorldSimulation = GetWorld()->GetSubsystem<UHKWorldSimulationSubsystem>())
        WorldSimulation->ReportWildlifePopulation(HabitatBiomeId, Residents.Num());
    PhaseElapsed+=SimulationInterval;
    if (IsNight())
    {
        if (Phase==EHKBatColonyPhase::Roosting||Phase==EHKBatColonyPhase::Settling)
            BeginEmergence();
        if (Phase==EHKBatColonyPhase::Waking) SetPhase(EHKBatColonyPhase::Emergence);
        if (Phase==EHKBatColonyPhase::Emergence&&DepartureCursor>=Residents.Num())
            SetPhase(EHKBatColonyPhase::Foraging);
        if (Phase==EHKBatColonyPhase::Foraging)
        {
            for (FResident& Resident:Residents)
            {
                if (!Resident.bInFlight||!Resident.Actor.IsValid()) continue;
                if (Random.FRand()<0.08f)
                    Resident.Actor->TakeOffTo(ChooseForageTarget(Resident.Actor.Get()));
            }
        }
    }
    else if (Phase!=EHKBatColonyPhase::Roosting&&Phase!=EHKBatColonyPhase::Returning)
    {
        BeginReturn();
    }
    if (Phase==EHKBatColonyPhase::Returning) ReturnResidents();
    if (Residents.Num()<DesiredPopulation&&Phase==EHKBatColonyPhase::Roosting) AssignRoosts();
}

void UHKBatColonySubsystem::SetPhase(EHKBatColonyPhase NewPhase)
{
    Phase=NewPhase;
    PhaseElapsed=0.0f;
}

void UHKBatColonySubsystem::BeginEmergence()
{
    SetPhase(EHKBatColonyPhase::Waking);
    DepartureCursor=0;
    if (GetWorld())
        GetWorld()->GetTimerManager().SetTimer(DepartureTimer,this,&UHKBatColonySubsystem::ReleaseNextBat,
            FMath::Max(0.05f,DepartureStaggerSeconds),true);
}

void UHKBatColonySubsystem::ReleaseNextBat()
{
    while (DepartureCursor<Residents.Num())
    {
        FResident& Resident=Residents[DepartureCursor++];
        if (!Resident.Actor.IsValid()) continue;
        if (!Resident.bInFlight)
        {
            Resident.bInFlight=true;
            Resident.Actor->TakeOffTo(ChooseForageTarget(Resident.Actor.Get()));
            break;
        }
    }
    if (DepartureCursor>=Residents.Num())
    {
        if (GetWorld()) GetWorld()->GetTimerManager().ClearTimer(DepartureTimer);
        SetPhase(EHKBatColonyPhase::Foraging);
    }
}

FVector UHKBatColonySubsystem::ChooseForageTarget(const AHKBatCreature* Bat) const
{
    const FVector Origin=Bat?Bat->GetActorLocation():FVector::ZeroVector;
    const float Angle=Random.FRandRange(0.0f,2.0f*PI);
    const float Radius=FMath::Sqrt(Random.FRand())*ForageRadius;
    const float Height=Random.FRandRange(180.0f,850.0f);
    FVector Best=Origin+FVector(FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius,Height);
    float BestScore=-1.0f;
    if(const UHKWildlifeHabitatSubsystem* Habitat=GetWorld()?GetWorld()->GetSubsystem<UHKWildlifeHabitatSubsystem>():nullptr)
    {
        for(int32 CandidateIndex=0;CandidateIndex<10;++CandidateIndex)
        {
            const float CandidateAngle=Random.FRandRange(0.0f,2.0f*PI);
            const float CandidateRadius=FMath::Sqrt(Random.FRand())*ForageRadius;
            const FVector Candidate=Origin+FVector(FMath::Cos(CandidateAngle)*CandidateRadius,
                FMath::Sin(CandidateAngle)*CandidateRadius,Random.FRandRange(180.0f,850.0f));
            const FHKWildlifeHabitatSample Sample=Habitat->EvaluateHabitat(Candidate,HabitatSpeciesId);
            if(Sample.bHasData&&Sample.Suitability>BestScore){BestScore=Sample.Suitability;Best=Candidate;}
        }
    }
    return Best;
}

FVector UHKBatColonySubsystem::ChooseEscapeTarget(const AHKBatCreature* Bat,const FVector& Direction,float Strength) const
{
    const FVector Origin=Bat?Bat->GetActorLocation():FVector::ZeroVector;
    const FVector Away=Direction.GetSafeNormal();
    const FVector Side=FVector::CrossProduct(Away,FVector::UpVector).GetSafeNormal();
    return Origin+Away*FMath::Max(300.0f,Strength*900.0f)+Side*Random.FRandRange(-500.0f,500.0f)+FVector(0,0,Random.FRandRange(250.0f,900.0f));
}

void UHKBatColonySubsystem::ScareRoost(AHKBatRoostActor* Roost,FVector EscapeDirection,float Strength)
{
    if (!Roost) return;
    for (FResident& Resident:Residents)
    {
        if (Resident.Roost.Get()!=Roost||!Resident.Actor.IsValid()) continue;
        Resident.Actor->TakeOffTo(ChooseEscapeTarget(Resident.Actor.Get(),EscapeDirection,Strength));
        Resident.bInFlight=true;
        Roost->ReleaseSlot(Resident.Slot,Resident.StableId);
        Resident.Roost.Reset();
        Resident.Slot=INDEX_NONE;
    }
    if (UHKWildlifeHabitatSubsystem* Habitat=GetWorld()?GetWorld()->GetSubsystem<UHKWildlifeHabitatSubsystem>():nullptr)
        Habitat->ReportDisturbance(Roost->GetActorLocation(),FMath::Clamp(Strength*0.12f,0.0f,0.35f));
    if (Phase==EHKBatColonyPhase::Roosting||Phase==EHKBatColonyPhase::Settling)
        SetPhase(EHKBatColonyPhase::Foraging);
}

void UHKBatColonySubsystem::BeginReturn()
{
    SetPhase(EHKBatColonyPhase::Returning);
    if (GetWorld()) GetWorld()->GetTimerManager().ClearTimer(DepartureTimer);
    for (FResident& Resident:Residents)
    {
        if (!Resident.Actor.IsValid() || !Resident.bInFlight) continue;
        if (!Resident.Roost.IsValid() || Resident.Slot == INDEX_NONE) TryAssignRoost(Resident);
        if (Resident.Roost.IsValid())
        {
            FTransform SlotTransform;
            if (Resident.Roost->GetWorldSlot(Resident.Slot,SlotTransform))
                Resident.Actor->TakeOffTo(SlotTransform.GetLocation());
        }
    }
}

bool UHKBatColonySubsystem::TryAssignRoost(FResident& Resident)
{
    if (!Resident.Actor.IsValid() || !GetWorld()) return false;
    AHKBatRoostActor* BestRoost = nullptr;
    int32 BestSlot = INDEX_NONE;
    float BestDistance = TNumericLimits<float>::Max();
    for (const TWeakObjectPtr<AHKBatRoostActor>& Candidate : Roosts)
    {
        AHKBatRoostActor* Roost = Candidate.Get();
        if (!IsValid(Roost) || Roost->GetAvailableSlotCount() <= 0) continue;
        for (int32 Slot = 0; Slot < Roost->GetSlotCount(); ++Slot)
        {
            FTransform Transform;
            if (!Roost->IsSlotAvailable(Slot) || !Roost->GetWorldSlot(Slot, Transform)) continue;
            const float Distance = FVector::DistSquared(Resident.Actor->GetActorLocation(), Transform.GetLocation());
            if (Distance < BestDistance)
            {
                BestDistance = Distance;
                BestRoost = Roost;
                BestSlot = Slot;
            }
        }
    }
    if (!BestRoost || BestSlot == INDEX_NONE || !BestRoost->ReserveSlot(BestSlot, Resident.StableId))
        return false;
    Resident.Roost = BestRoost;
    Resident.Slot = BestSlot;
    return true;
}

void UHKBatColonySubsystem::ReturnResidents()
{
    int32 StillReturning=0;
    for (FResident& Resident:Residents)
    {
        if (!Resident.Actor.IsValid()||!Resident.bInFlight) continue;
        if (!Resident.Roost.IsValid()||Resident.Slot==INDEX_NONE)
        {
            if (!TryAssignRoost(Resident)){++StillReturning;continue;}
        }
        FTransform SlotTransform;
        if (!Resident.Roost->GetWorldSlot(Resident.Slot,SlotTransform)) continue;
        if (FVector::DistSquared(Resident.Actor->GetActorLocation(),SlotTransform.GetLocation())<150.0f*150.0f)
        {
            Resident.Actor->HangFrom(Resident.Roost->RoostRoot,SlotTransform.GetLocation(),SlotTransform.Rotator());
            Resident.bInFlight=false;
        }
        else ++StillReturning;
    }
    if (StillReturning==0) SetPhase(EHKBatColonyPhase::Settling);
}

FHKBatColonyStats UHKBatColonySubsystem::GetStats() const
{
    FHKBatColonyStats Stats;
    Stats.Alive=Residents.Num();
    Stats.AvailableRoostSlots=CountAvailableSlots();
    Stats.NightProgress=DayProgress;
    Stats.Phase=Phase;
    for (const FResident& Resident:Residents)
    {
        if (Resident.bInFlight) ++Stats.InFlight;
        else ++Stats.Roosted;
    }
    return Stats;
}
