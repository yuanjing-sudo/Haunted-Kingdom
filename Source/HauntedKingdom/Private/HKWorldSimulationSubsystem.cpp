#include "HKWorldSimulationSubsystem.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UHKWorldSimulationSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    RandomStream.Initialize(GetWorld()?GetWorld()->GetUniqueID():9173);
    Snapshot.WorldHours=18.0; Snapshot.DayNumber=1; Snapshot.Weather=EHKWeatherState::Mist; Snapshot.WeatherIntensity=0.28f;
    RecalculateDerivedWorldState();
    if (UWorld* World=GetWorld())
    {
        if (bAdvanceTimeAutomatically) World->GetTimerManager().SetTimer(ClockTimer,this,&UHKWorldSimulationSubsystem::ClockStep,1.0f,true);
        World->GetTimerManager().SetTimer(WeatherTimer,this,&UHKWorldSimulationSubsystem::ChooseNextWeather,FMath::Max(30.0f,WeatherTransitionInterval),true);
        World->GetTimerManager().SetTimer(EcologyTimer,this,&UHKWorldSimulationSubsystem::EcologyStep,FMath::Max(1.0f,EcologyStepSeconds),true);
    }
}
void UHKWorldSimulationSubsystem::Deinitialize()
{
    if (UWorld* World=GetWorld()) { World->GetTimerManager().ClearTimer(ClockTimer); World->GetTimerManager().ClearTimer(WeatherTimer); World->GetTimerManager().ClearTimer(EcologyTimer); }
    Biomes.Reset(); HabitatDisturbanceById.Reset(); Super::Deinitialize();
}
void UHKWorldSimulationSubsystem::SetWorldTime(double Hours,int32 Day)
{
    const EHKWorldPhase Previous=Snapshot.Phase;
    Snapshot.WorldHours=FMath::Fmod(FMath::Max(0.0,Hours),24.0); Snapshot.DayNumber=FMath::Max(1,Day);
    Snapshot.Phase=CalculatePhase(Snapshot.WorldHours);
    if (Previous!=Snapshot.Phase) OnWorldPhaseChanged.Broadcast(Previous,Snapshot.Phase);
    RecalculateDerivedWorldState(); OnSnapshotUpdated.Broadcast(Snapshot);
}
void UHKWorldSimulationSubsystem::AdvanceWorldHours(double Hours)
{
    if (Hours<=0.0) return;
    double Total=Snapshot.WorldHours+Hours; int32 Day=Snapshot.DayNumber;
    while (Total>=24.0) { Total-=24.0; ++Day; }
    SetWorldTime(Total,Day);
}
void UHKWorldSimulationSubsystem::SetWeather(EHKWeatherState NewWeather,float Intensity)
{
    const EHKWeatherState Previous=Snapshot.Weather;
    Snapshot.Weather=NewWeather; Snapshot.WeatherIntensity=FMath::Clamp(Intensity,0.0f,1.0f);
    switch(NewWeather)
    {
        case EHKWeatherState::Clear: Snapshot.WindStrength=0.12f; break;
        case EHKWeatherState::Overcast: Snapshot.WindStrength=0.2f; break;
        case EHKWeatherState::Mist: Snapshot.WindStrength=0.08f; break;
        case EHKWeatherState::Rain: Snapshot.WindStrength=0.32f; break;
        case EHKWeatherState::HeavyRain: Snapshot.WindStrength=0.55f; break;
        case EHKWeatherState::Storm: Snapshot.WindStrength=0.9f; break;
        case EHKWeatherState::Snow: Snapshot.WindStrength=0.38f; break;
        case EHKWeatherState::SupernaturalFog: Snapshot.WindStrength=0.04f; break;
    }
    if (Previous!=NewWeather) OnWeatherChanged.Broadcast(Previous,NewWeather);
    RecalculateDerivedWorldState(); OnSnapshotUpdated.Broadcast(Snapshot);
}
void UHKWorldSimulationSubsystem::RequestWeatherTransition() { ChooseNextWeather(); }
void UHKWorldSimulationSubsystem::RegisterBiome(FName BiomeId,float InitialMoisture,float InitialCorruption)
{
    if (BiomeId.IsNone()) return;
    FHKBiomeEcologyState& State=Biomes.FindOrAdd(BiomeId);
    State.BiomeId=BiomeId; State.Moisture=FMath::Clamp(InitialMoisture,0.0f,1.0f);
    State.Corruption=FMath::Clamp(InitialCorruption,0.0f,1.0f);
    State.LastSimulationTime=GetWorld()?GetWorld()->GetTimeSeconds():0.0;
    OnBiomeStateChanged.Broadcast(State);
}
void UHKWorldSimulationSubsystem::AddBiomePressure(FName BiomeId,float PredatorDelta,float CorruptionDelta,float MoistureDelta)
{
    FHKBiomeEcologyState* State=Biomes.Find(BiomeId); if (!State) return;
    State->PredatorPressure=FMath::Clamp(State->PredatorPressure+PredatorDelta,0.0f,1.0f);
    State->Corruption=FMath::Clamp(State->Corruption+CorruptionDelta,0.0f,1.0f);
    State->Moisture=FMath::Clamp(State->Moisture+MoistureDelta,0.0f,1.0f);
    State->AmbientDanger=FMath::Clamp(State->PredatorPressure*0.45f+State->Corruption*0.55f,0.0f,1.0f);
    OnBiomeStateChanged.Broadcast(*State);
}
void UHKWorldSimulationSubsystem::ReportWildlifePopulation(FName BiomeId,int32 PopulationEstimate)
{
    if (FHKBiomeEcologyState* State=Biomes.Find(BiomeId))
    {
        State->ActivePopulationEstimate=FMath::Max(0,PopulationEstimate);
        const float CapacityFactor=FMath::Clamp(State->ActivePopulationEstimate/30.0f,0.0f,1.0f);
        State->WildlifeActivity=FMath::Clamp(CapacityFactor*(1.0f-State->PredatorPressure),0.0f,1.0f);
        OnBiomeStateChanged.Broadcast(*State);
    }
}
void UHKWorldSimulationSubsystem::CaptureBiomeStates(TArray<FHKBiomeEcologyState>& OutStates) const
{
    OutStates.Reset();
    TArray<FName> Keys;
    Biomes.GetKeys(Keys);
    Keys.Sort([](const FName& A,const FName& B){return A.ToString()<B.ToString();});
    for(int32 Index=0;Index<Keys.Num()&&Index<256;++Index)
        if(const FHKBiomeEcologyState* State=Biomes.Find(Keys[Index]))OutStates.Add(*State);
}
void UHKWorldSimulationSubsystem::RestoreBiomeStates(const TArray<FHKBiomeEcologyState>& SavedStates)
{
    Biomes.Reset();
    const int32 RestoreLimit=FMath::Min(SavedStates.Num(),256);
    for(int32 Index=0;Index<RestoreLimit;++Index)
    {
        FHKBiomeEcologyState State=SavedStates[Index];
        if(State.BiomeId.IsNone())continue;
        State.WildlifeActivity=FMath::IsFinite(State.WildlifeActivity)?FMath::Clamp(State.WildlifeActivity,0.0f,1.0f):0.5f;
        State.PredatorPressure=FMath::IsFinite(State.PredatorPressure)?FMath::Clamp(State.PredatorPressure,0.0f,1.0f):0.1f;
        State.VegetationHealth=FMath::IsFinite(State.VegetationHealth)?FMath::Clamp(State.VegetationHealth,0.0f,1.0f):1.0f;
        State.Corruption=FMath::IsFinite(State.Corruption)?FMath::Clamp(State.Corruption,0.0f,1.0f):0.0f;
        State.Moisture=FMath::IsFinite(State.Moisture)?FMath::Clamp(State.Moisture,0.0f,1.0f):0.5f;
        State.AmbientDanger=FMath::IsFinite(State.AmbientDanger)?FMath::Clamp(State.AmbientDanger,0.0f,1.0f):0.0f;
        State.ActivePopulationEstimate=FMath::Clamp(State.ActivePopulationEstimate,0,100000);
        State.LastSimulationTime=GetWorld()?GetWorld()->GetTimeSeconds():0.0;
        Biomes.Add(State.BiomeId,State);
        OnBiomeStateChanged.Broadcast(State);
    }
}
void UHKWorldSimulationSubsystem::RegisterHabitatRegion(const FGuid& RegionId, float& InOutDisturbance)
{
    if (!RegionId.IsValid()) return;
    if (const float* SavedValue = HabitatDisturbanceById.Find(RegionId)) InOutDisturbance = *SavedValue;
    InOutDisturbance = FMath::IsFinite(InOutDisturbance) ? FMath::Clamp(InOutDisturbance, 0.0f, 1.0f) : 0.0f;
    HabitatDisturbanceById.Add(RegionId, InOutDisturbance);
}
void UHKWorldSimulationSubsystem::UnregisterHabitatRegion(const FGuid& RegionId, float HumanDisturbance)
{
    if (!RegionId.IsValid()) return;
    const float SafeValue = FMath::IsFinite(HumanDisturbance) ? FMath::Clamp(HumanDisturbance, 0.0f, 1.0f) : 0.0f;
    HabitatDisturbanceById.Add(RegionId, SafeValue);
}
void UHKWorldSimulationSubsystem::CaptureHabitatDisturbanceStates(TArray<FHKHabitatDisturbanceState>& OutStates) const
{
    OutStates.Reset(); TArray<FGuid> Keys; HabitatDisturbanceById.GetKeys(Keys);
    Keys.Sort([](const FGuid& A, const FGuid& B) { return A.ToString() < B.ToString(); });
    for (const FGuid& Key : Keys)
    {
        if (OutStates.Num() >= 4096) break;
        if (const float* Value = HabitatDisturbanceById.Find(Key))
        { FHKHabitatDisturbanceState& State = OutStates.AddDefaulted_GetRef(); State.RegionId = Key; State.HumanDisturbance = *Value; }
    }
}
void UHKWorldSimulationSubsystem::RestoreHabitatDisturbanceStates(const TArray<FHKHabitatDisturbanceState>& SavedStates)
{
    HabitatDisturbanceById.Reset();
    for (int32 Index = 0; Index < FMath::Min(SavedStates.Num(), 4096); ++Index)
    {
        const FHKHabitatDisturbanceState& State = SavedStates[Index]; if (!State.RegionId.IsValid()) continue;
        const float Value = FMath::IsFinite(State.HumanDisturbance) ? FMath::Clamp(State.HumanDisturbance, 0.0f, 1.0f) : 0.0f;
        HabitatDisturbanceById.Add(State.RegionId, Value);
    }
}
bool UHKWorldSimulationSubsystem::GetBiomeState(FName BiomeId,FHKBiomeEcologyState& OutState) const
{
    const FHKBiomeEcologyState* Found=Biomes.Find(BiomeId); if (!Found) return false; OutState=*Found; return true;
}
void UHKWorldSimulationSubsystem::ClockStep() { AdvanceWorldHours(1.0/FMath::Max(1.0f,RealSecondsPerGameHour)); }
void UHKWorldSimulationSubsystem::EcologyStep()
{
    if (!GetWorld()) return;
    const double Now=GetWorld()->GetTimeSeconds();
    for (TPair<FName,FHKBiomeEcologyState>& Pair:Biomes)
    {
        FHKBiomeEcologyState& State=Pair.Value; const float Delta=FMath::Max(0.0f,EcologyStepSeconds);
        const bool bNight=Snapshot.Phase==EHKWorldPhase::Night||Snapshot.Phase==EHKWorldPhase::DeepNight;
        const float NightFactor=bNight?1.0f:0.25f;
        const bool bWet=Snapshot.Weather==EHKWeatherState::Rain||Snapshot.Weather==EHKWeatherState::HeavyRain||Snapshot.Weather==EHKWeatherState::Storm;
        const float MoistureBias=bWet?1.0f:-0.2f;
        State.Moisture=FMath::Clamp(State.Moisture+MoistureBias*Delta*0.0008f,0.0f,1.0f);
        const float Spread=CorruptionSpreadRate*Delta*(0.3f+NightFactor*0.7f)*(0.4f+State.Moisture);
        State.Corruption=FMath::Clamp(State.Corruption+Spread-VegetationRecoveryRate*Delta*(1.0f-State.Corruption),0.0f,1.0f);
        State.VegetationHealth=FMath::Clamp(State.VegetationHealth+VegetationRecoveryRate*Delta*(1.0f-State.Corruption)-State.Corruption*Delta*0.0005f,0.0f,1.0f);
        State.AmbientDanger=FMath::Clamp(State.PredatorPressure*0.42f+State.Corruption*0.58f,0.0f,1.0f);
        State.WildlifeActivity=FMath::Clamp((0.25f+NightFactor*0.45f)*(1.0f-State.PredatorPressure)*(1.0f-State.Corruption*0.7f),0.0f,1.0f);
        State.LastSimulationTime=Now; OnBiomeStateChanged.Broadcast(State);
    }
    RecalculateDerivedWorldState();
}
void UHKWorldSimulationSubsystem::ChooseNextWeather()
{
    const float Roll=RandomStream.FRand(); EHKWeatherState Next=EHKWeatherState::Overcast;
    if (Snapshot.Weather==EHKWeatherState::Storm) Next=Roll<0.55f?EHKWeatherState::HeavyRain:EHKWeatherState::Overcast;
    else if (Snapshot.Weather==EHKWeatherState::HeavyRain) Next=Roll<0.45f?EHKWeatherState::Rain:(Roll<0.75f?EHKWeatherState::Storm:EHKWeatherState::Mist);
    else if (Roll<0.16f) Next=EHKWeatherState::Clear;
    else if (Roll<0.36f) Next=EHKWeatherState::Overcast;
    else if (Roll<0.56f) Next=EHKWeatherState::Mist;
    else if (Roll<0.76f) Next=EHKWeatherState::Rain;
    else if (Roll<0.88f) Next=EHKWeatherState::HeavyRain;
    else if (Roll<0.96f) Next=EHKWeatherState::Snow;
    else Next=EHKWeatherState::SupernaturalFog;
    SetWeather(Next,RandomStream.FRandRange(0.2f,0.95f));
}
void UHKWorldSimulationSubsystem::RecalculateDerivedWorldState()
{
    const float Daylight=CalculateDaylight(Snapshot.WorldHours);
    Snapshot.TemperatureC=7.0f+Daylight*8.0f-Snapshot.WeatherIntensity*4.0f;
    Snapshot.SupernaturalInfluence=FMath::Clamp((1.0f-Daylight)*0.5f+(Snapshot.Weather==EHKWeatherState::SupernaturalFog?0.5f:0.0f),0.0f,1.0f);
}
EHKWorldPhase UHKWorldSimulationSubsystem::CalculatePhase(double Hours) const
{
    if (Hours>=5.0&&Hours<7.0) return EHKWorldPhase::Dawn;
    if (Hours>=7.0&&Hours<17.0) return EHKWorldPhase::Day;
    if (Hours>=17.0&&Hours<19.0) return EHKWorldPhase::Dusk;
    if (Hours>=19.0&&Hours<23.0) return EHKWorldPhase::Night;
    return EHKWorldPhase::DeepNight;
}
float UHKWorldSimulationSubsystem::CalculateDaylight(double Hours) const
{
    if (Hours<5.0||Hours>=19.0) return 0.0f;
    if (Hours<7.0) return FMath::Clamp(static_cast<float>((Hours-5.0)/2.0),0.0f,1.0f);
    if (Hours<17.0) return 1.0f;
    return FMath::Clamp(static_cast<float>((19.0-Hours)/2.0),0.0f,1.0f);
}
