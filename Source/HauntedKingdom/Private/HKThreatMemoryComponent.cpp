#include "HKThreatMemoryComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

UHKThreatMemoryComponent::UHKThreatMemoryComponent()
{
    PrimaryComponentTick.bCanEverTick=false;
}

void UHKThreatMemoryComponent::BeginPlay()
{
    Super::BeginPlay();
    Hearing=GetOwner()?GetOwner()->FindComponentByClass<UHKHearingComponent>():nullptr;
    if (Hearing) Hearing->OnHeardNoise.AddDynamic(this,&UHKThreatMemoryComponent::HandleHeardNoise);
    if (UWorld* World=GetWorld())
        World->GetTimerManager().SetTimer(DecayTimer,this,&UHKThreatMemoryComponent::DecayAndPrune,
            FMath::Max(0.1f,UpdateInterval),true);
}

void UHKThreatMemoryComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (Hearing) Hearing->OnHeardNoise.RemoveDynamic(this,&UHKThreatMemoryComponent::HandleHeardNoise);
    if (UWorld* World=GetWorld()) World->GetTimerManager().ClearTimer(DecayTimer);
    Hearing=nullptr;
    Records.Reset();
    Super::EndPlay(EndPlayReason);
}

int32 UHKThreatMemoryComponent::FindRecord(AActor* Suspect) const
{
    for (int32 Index=0;Index<Records.Num();++Index)
        if (Records[Index].SuspectedActor.Get()==Suspect) return Index;
    return INDEX_NONE;
}

void UHKThreatMemoryComponent::HandleHeardNoise(const FHKNoiseStimulus& Stimulus,float PerceivedStrength)
{
    AActor* Suspect=Stimulus.Instigator;
    if (!IsValid(Suspect)||Suspect==GetOwner()) return;
    const int32 Existing=FindRecord(Suspect);
    FHKThreatRecord* Record=Existing!=INDEX_NONE?&Records[Existing]:&Records.AddDefaulted_GetRef();
    if (Existing==INDEX_NONE) Record->SuspectedActor=Suspect;
    Record->LastKnownLocation=Stimulus.Location;
    Record->LastStimulusStrength=PerceivedStrength;
    Record->LastEvidenceTime=GetWorld()?GetWorld()->GetTimeSeconds():0.0;
    Record->Suspicion=FMath::Clamp(Record->Suspicion+PerceivedStrength*SuspicionGainPerStrength,0.0f,1.0f);
    UpdateRecordState(*Record);
}

void UHKThreatMemoryComponent::AddVisualEvidence(AActor* Suspect,FVector Location,float Confidence)
{
    if (!IsValid(Suspect)||Suspect==GetOwner()) return;
    const int32 Existing=FindRecord(Suspect);
    FHKThreatRecord* Record=Existing!=INDEX_NONE?&Records[Existing]:&Records.AddDefaulted_GetRef();
    if (Existing==INDEX_NONE) Record->SuspectedActor=Suspect;
    Record->LastKnownLocation=Location;
    Record->LastStimulusStrength=FMath::Clamp(Confidence,0.0f,1.0f);
    Record->LastEvidenceTime=GetWorld()?GetWorld()->GetTimeSeconds():0.0;
    Record->Suspicion=FMath::Clamp(Record->Suspicion+Confidence*0.55f,0.0f,1.0f);
    UpdateRecordState(*Record);
}

void UHKThreatMemoryComponent::UpdateRecordState(FHKThreatRecord& Record)
{
    const EHKThreatState Previous=Record.State;
    if (Record.Suspicion>=AlertThreshold) Record.State=EHKThreatState::Alerted;
    else if (Record.Suspicion>=InvestigateThreshold) Record.State=EHKThreatState::Investigating;
    else if (Record.Suspicion>=CuriousThreshold) Record.State=EHKThreatState::Curious;
    else Record.State=EHKThreatState::Unaware;
    if (Previous!=Record.State)
        OnThreatStateChanged.Broadcast(Record.SuspectedActor.Get(),Record.State,Record.LastKnownLocation);
}

void UHKThreatMemoryComponent::DecayAndPrune()
{
    if (!GetWorld()) return;
    const double Now=GetWorld()->GetTimeSeconds();
    for (int32 Index=Records.Num()-1;Index>=0;--Index)
    {
        FHKThreatRecord& Record=Records[Index];
        if (!Record.SuspectedActor.IsValid()||Now-Record.LastEvidenceTime>ForgetAfterSeconds)
        {
            Records.RemoveAtSwap(Index,1,EAllowShrinking::No);
            continue;
        }
        const float Old=Record.Suspicion;
        Record.Suspicion=FMath::Max(0.0f,Record.Suspicion-SuspicionDecayPerSecond*UpdateInterval);
        if (!FMath::IsNearlyEqual(Old,Record.Suspicion)) UpdateRecordState(Record);
        if (Record.Suspicion<=KINDA_SMALL_NUMBER&&Record.State==EHKThreatState::Unaware)
        {
            const EHKThreatState Previous=Record.State;
            Record.State=EHKThreatState::Lost;
            if (Previous!=Record.State)
                OnThreatStateChanged.Broadcast(Record.SuspectedActor.Get(),Record.State,Record.LastKnownLocation);
        }
    }
}

void UHKThreatMemoryComponent::ClearEvidence(AActor* Suspect)
{
    const int32 Index=FindRecord(Suspect);
    if (Index!=INDEX_NONE) Records.RemoveAtSwap(Index,1,EAllowShrinking::No);
}

void UHKThreatMemoryComponent::ClearAllEvidence()
{
    Records.Reset();
}

bool UHKThreatMemoryComponent::GetHighestThreat(FHKThreatRecord& OutRecord) const
{
    const FHKThreatRecord* Best=nullptr;
    for (const FHKThreatRecord& Record:Records)
        if (!Best||Record.Suspicion>Best->Suspicion) Best=&Record;
    if (!Best) return false;
    OutRecord=*Best;
    return true;
}
