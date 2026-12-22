#include "AutopsySimulatorCharacter.h"
#include "Engine/StaticMeshActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerInput.h"

namespace
{
const FVector Rack(-314,-268,110), Cutter(-318,-230,109);
const FVector Rotor(-337,-94,124);
}

bool AAutopsySimulatorCharacter::NearLab() const
{
    const FVector P=GetActorLocation();
    return Cell<0 && (Tissue || Fluid) && !Pushing && P.X>-310 && P.X<-165 && P.Y>-365 && P.Y<5 && LabParts[0].IsValid();
}

bool AAutopsySimulatorCharacter::ToggleLab()
{
    if (!InLab && (!NearLab() || Report || Roster)) return false;
    if (InLab && LabStep==Pressing) { LabStep=Running; LabUntil=GetWorld()->GetTimeSeconds()+(Books.Fast?6.:15.); LabMotion=0; }
    if (InLab && LabStep==Loading) { LabStep=Loaded; LabMotion=0; }
    LabTouch=0;
    InLab=!InLab;
    LabDrag=false;
    if (LabStep==Choose) LabMotion=0;
    FirstPersonMesh->SetHiddenInGame(InLab);
    GetCharacterMovement()->StopMovementImmediately();
    if (InLab)
    {
        int W,H;
        CastChecked<APlayerController>(GetController())->GetViewportSize(W,H);
        Pointer=FVector2D(W*.5,H*.5);
        LabGrip=Rack+FVector(18,-7,19);
    }
    return true;
}

FVector2D AAutopsySimulatorCharacter::LabCard(int I) const
{
    const int Available=Tissue|(Fluid<<10);
    const int Slot=int(FMath::CountBits64(Available&((1<<I)-1)));
    const int Rows=(int(FMath::CountBits64(Available))+4)/5;
    return FVector2D(48+224*(Slot%5),LabHeight-22-58*(Rows-Slot/5))*LabScale;
}
void AAutopsySimulatorCharacter::LabClick()
{
    if (LabDrag || LabStep==Loading || LabStep==Pressing || LabStep==Running) return;
    if (LabStep==Ready)
    {
        LabStep=Results;
        return;
    }
    if (LabStep==Results) { LabStep=Choose; Batch=0; return; }
    if (Batch && (Pointer-LabFrom).Size()<60*LabScale)
    {
        LabDrag=true;
        LabTouch=.17f;
        LabGrip=LabStep==Loaded?((Batch>>10)?Rotor:Cutter):LabParts[2]->Bounds.Origin+FVector(0,0,8);
        return;
    }
    if (LabStep==Loaded) return;
    for(int I=0;I<20;++I)
    {
        const int Bit=1<<I;
        if(!((Tissue|(Fluid<<10))&Bit) || (Records[-Cell-1].Tests&Bit)) continue;
        const auto D=(Pointer-LabCard(I))/LabScale;
        if(D.X<0 || D.X>=216 || D.Y<0 || D.Y>=54) continue;
        if((Batch&Bit) || FMath::CountBits64(Batch)<4) Batch^=Bit;
        return;
    }
}

void AAutopsySimulatorCharacter::UpdateLab(float Dt)
{
    auto* PC=Cast<APlayerController>(GetController());
    if (!PC) return;
    if (!LabParts[0].IsValid())
    {
        const TCHAR* Id[]={TEXT("LabSpin"),TEXT("LabLid"),TEXT("LabRack"),TEXT("LabReader"),TEXT("LabVial"),TEXT("LabVial"),TEXT("LabVial"),TEXT("LabVial")};
        const FVector Position[]={{-337,-94,97},{-358.58,-94,121.9},{-315,-268,92.2},{-334,-36,97},Rack,Rack,Rack,Rack};
        for (int I=0;I<8;++I)
        {
            auto* A=GetWorld()->SpawnActor<AStaticMeshActor>();
            auto* M=A->GetStaticMeshComponent();
            M->SetMobility(EComponentMobility::Movable);
            M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Clinic/Patients/%s.%s"),Id[I],Id[I])));
            M->SetWorldTransform(FTransform(FRotator(0,-90,0),Position[I],FVector(I<2?.83:1.)));
            LabParts[I]=M;
        }
    }
    const double Now=GetWorld()->GetTimeSeconds();
    if (LabStep==Running && Now>=LabUntil)
    {
        auto& Record=Records[-Cell-1];
        Record.Tests|=Batch;
        const int Target=LesionMask();
        Record.Flags|=Batch&(Target|(Target<<10));
        if (Record.Answer==3) Record.Toxic|=Batch&~1023;
        LabStep=Ready;
        LabUntil=0;
        Receipt=TEXT("化验完成 · 已写入案件报告");
        ReceiptUntil=Now+5;
    }
    const bool Liquid=Batch>>10;

    const bool Sealed=Liquid && LabStep>=Loaded && LabStep<=Running;
    auto* Lid=LabParts[1].Get();
    Lid->SetWorldRotation(FMath::RInterpConstantTo(Lid->GetComponentRotation(),FRotator(0,-90,Sealed?101:0),Dt,200));
    for (int I=4;I<8;++I) LabParts[I]->SetVisibility(false);
    if (!InLab) return;
    int W,H;
    PC->GetViewportSize(W,H);
    if (W<=0 || H<=0) return;
    LabScale=FMath::Min(W/1440.f,H/900.f);
    LabHeight=H/LabScale;
    Pointer.X=FMath::Clamp(Pointer.X+PC->PlayerInput->GetRawKeyValue(EKeys::MouseX),0.,double(W));
    Pointer.Y=FMath::Clamp(Pointer.Y-PC->PlayerInput->GetRawKeyValue(EKeys::MouseY),0.,double(H));
    const FVector Source=LabStep==Loaded?(Liquid?Rotor:Cutter):LabParts[2]->Bounds.Origin;
    const FVector Destination=LabStep==Choose?(Liquid?Rotor:Cutter):LabParts[3]->Bounds.Origin;
    PC->ProjectWorldLocationToScreen(Source,LabFrom,true);
    PC->ProjectWorldLocationToScreen(Destination,LabTo,true);
    if (LabDrag)
    {
        if ((Pointer-LabTo).Size()<=64*LabScale)
        {
            LabDrag=false;
            if(LabStep==Loaded){
                const FString Error=Books.Test(Batch,Records[-Cell-1].Serial);
                if(!Error.IsEmpty()){VanHint(Error);LabStep=Choose;Batch=0;return;}
            }
            LabStep=LabStep==Choose?Loading:Pressing;
            LabMotion=0;
            LabGrip=Destination;
            LabTouch=.26f;
        }
        else if (!PC->IsInputKeyDown(EKeys::LeftMouseButton)) LabDrag=false;
    }
    if(LabStep==Loading)
    {
        LabMotion+=Dt;
        if(LabMotion>=.72f) { LabStep=Loaded; LabMotion=0; }
    }
    else if(LabStep==Pressing)
    {
        LabMotion+=Dt;
        if(LabMotion>=.38f)
        {
            LabStep=Running; LabUntil=Now+(Books.Fast?6.:15.); LabMotion=0;
            LabDemo=false;
        }
    }
    LabTouch=FMath::Max(0.f,LabTouch-Dt);
    if(LabStep==Choose && Batch && !LabDrag)
    {
        int Slot=0;
        for(int I=0;I<20 && Slot<4;++I)
        {
            if(!(Batch&(1<<I))) continue;
            auto* Tube=LabParts[4+Slot].Get();
            Tube->SetWorldLocation(Rack+FVector((Slot/2)*2.6,(Slot%2)*2.6-1.3,0));
            Tube->SetVisibility(true); ++Slot;
        }
    }
}
