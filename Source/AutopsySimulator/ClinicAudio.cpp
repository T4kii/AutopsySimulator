#include "AutopsySimulatorCharacter.h"
#include "Components/AudioComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundWave.h"

void AAutopsySimulatorCharacter::LoadClinicAudio()
{
    if(!GetWorld()->GetMapName().EndsWith(TEXT("L_Night")) || !ClinicSounds.IsEmpty()) return;
    auto Add=[this](const FString& Id)
    {
        auto* Wave=LoadObject<USoundWave>(nullptr,*FString::Printf(TEXT("/Game/Clinic/Audio/%s.%s"),*Id,*Id));
        if(!Wave) UE_LOG(LogTemp,Warning,TEXT("Clinic audio missing %s"),*Id);
        ClinicSounds.Add(Wave);
    };
    Add(TEXT("rain")); Add(TEXT("distant_thunder")); Add(TEXT("hinge")); Add(TEXT("latch"));
    for(int I=1;I<=8;++I) Add(FString::Printf(TEXT("tile_%02d"),I));
    for(int I=1;I<=6;++I) Add(FString::Printf(TEXT("wood_%02d"),I));
}
void AAutopsySimulatorCharacter::TickClinicAudio(float Dt)
{
    if(ClinicSounds.IsEmpty() || !IsLocallyControlled()) return;
    if(!RainStarted && ClinicSounds[0])
    {
        if(auto* Rain=UGameplayStatics::SpawnSound2D(this,ClinicSounds[0],.19f))
            Rain->FadeIn(1.4f);
        RainStarted=true;
    }
    ThunderDelay-=Dt;
    if(ThunderDelay<=0)
    {
        UGameplayStatics::PlaySound2D(this,ClinicSounds[1],.42f,FMath::FRandRange(.9f,1.04f));
        ThunderDelay=FMath::FRandRange(38.f,78.f);
    }
    StepDelay-=Dt;
    const double Speed=GetVelocity().Size2D();
    if(Examining || InLab || Speed<15 || !GetCharacterMovement()->IsMovingOnGround())
    { StepDistance=104; return; }
    StepDistance+=Speed*Dt;
    if(StepDistance<74 || StepDelay>0) return;

    const auto* Ground=GetCharacterMovement()->CurrentFloor.HitResult.GetComponent();
    const auto* Mat=Ground?Ground->GetMaterial(0):nullptr;
    const bool Wood=Mat && Mat->GetName().Contains(TEXT("Oak"));
    if(!Wood && StepDistance<104) return;
    StepDistance=0; StepDelay=Wood?.27f:.36f;
    const int First=Wood?12:4, Count=Wood?6:8;
    int& Prev=LastFoot[Wood?1:0];
    int Next=FMath::RandRange(0,Count-2);
    if(Prev<0) Next=FMath::RandRange(0,Count-1);
    else if(Next>=Prev) ++Next;
    Prev=Next;
    UGameplayStatics::PlaySound2D(this,ClinicSounds[First+Next],(Wood?.32f:.38f)*(Pushing?.83f:1.f)*FMath::FRandRange(.92f,1.08f),FMath::FRandRange(.978f,1.022f));
}
void AAutopsySimulatorCharacter::ClinicDoorSound(FVector Point,bool Closing)
{
    if(ClinicSounds.IsEmpty()) return;
    const double Now=GetWorld()->GetTimeSeconds();
    if(Now<DoorCooldown[Closing]) return;
    DoorCooldown[Closing]=Now+.25;
    if(auto* Sound=UGameplayStatics::SpawnSoundAtLocation(this,ClinicSounds[Closing?3:2],Point,FRotator::ZeroRotator,.44f,FMath::FRandRange(.96f,1.04f)))
    {
        FSoundAttenuationSettings Att;
        Att.AttenuationShapeExtents=FVector(180,0,0);
        Att.FalloffDistance=650;
        Sound->AdjustAttenuation(Att);
    }
}

