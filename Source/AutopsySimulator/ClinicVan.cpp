#include "AutopsySimulatorCharacter.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Components/SceneComponent.h"

void AAutopsySimulatorCharacter::FindVan()
{
    for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
    {
        if (It->ActorHasTag(TEXT("Transport"))) Cart=*It;
        else if (It->ActorHasTag(TEXT("VanLeft"))) VanLeft=*It;
        else if (It->ActorHasTag(TEXT("VanRight"))) VanRight=*It;
        else if (It->ActorHasTag(TEXT("VanCase"))) { VanCase=*It;VanOrigin=It->GetActorTransform(); }
    }
}

bool AAutopsySimulatorCharacter::Dispatch(int I)
{
    if(Cell || !Cart.IsValid() || VanCase.IsValid() || VanOrigin.Equals(FTransform::Identity))return false;
    LoadBundle(I+1);
    if(!Load.IsValid())return false;
    Load->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    Load->SetActorTransform(VanOrigin);
    Load->Tags.AddUnique(TEXT("VanCase"));
    VanCase=Load;Load.Reset();Cell=0;Books.Pending=I+1;
    return true;
}
bool AAutopsySimulatorCharacter::UseVan(AActor* Target)
{
    if (!VanLeft.IsValid() || !VanRight.IsValid()) return false;
    const FVector Rear=(VanLeft->GetActorLocation()+VanRight->GetActorLocation())*.5;
    if (Target->ActorHasTag(TEXT("VanDoor")))
    {
        const FVector D=GetActorLocation()-Rear;
        if (D.Size2D()<136. || (Cart.IsValid() && Cart->GetComponentsBoundingBox(true).Intersect(FBox(Rear-FVector(88,89,0),Rear+FVector(88,8,210)))))
        { VanHint(TEXT("请让开后门，推床停在黄色线内")); return true; }
        VanOpen=!VanOpen;
        return true;
    }
    if (!Target->ActorHasTag(TEXT("VanTray")) && Target!=VanCase.Get()) return false;
    if (!VanOpen || DoorAngle<100.f) VanHint(TEXT("请先完全打开车尾双门"));
    else if (!VanCase.IsValid() || !Books.Pending || Records[Books.Pending-1].Filed) VanHint(TEXT("车厢已清空"));
    else if (Cell) VanHint(TEXT("请先完成当前转运"));
    else if (!Cart.IsValid()) VanHint(TEXT("未找到推床"));
    else
    {
        const FVector Gap=Rear-Cart->GetActorLocation();
        if (FMath::Abs(Gap.X)>48 || Gap.Y<115 || Gap.Y>245 || FMath::Abs(Cart->GetActorForwardVector().Y)<.92)
        { VanHint(TEXT("请将推床纵向停在车尾黄线内，再按 E 停放")); return true; }
        Load=VanCase;
        VanCase.Reset();
        Load->SetActorEnableCollision(false);
        TransferFrom=Load->GetActorLocation();
        TransferTime=0;
        Cell=Books.Pending; Books.Pending=0;
        ReceiptUntil=0;
    }
    return true;
}

void AAutopsySimulatorCharacter::UpdateVan(float Dt)
{
    const float Goal=VanOpen ? 105.f : 0.f;
    if (DoorAngle!=Goal && VanLeft.IsValid() && VanRight.IsValid())
    {
        const FVector Rear=(VanLeft->GetActorLocation()+VanRight->GetActorLocation())*.5;
        if (FVector::Dist2D(GetActorLocation(),Rear)>136.)
        {
            DoorAngle=FMath::FInterpConstantTo(DoorAngle,Goal,Dt,96.f);
            const float Turn=105.f*FMath::SmoothStep(0.f,105.f,DoorAngle);
            VanLeft->SetActorRotation(FRotator(0,-Turn,0));
            VanRight->SetActorRotation(FRotator(0,Turn,0));
        }
    }
    if (TransferTime<0 || !Load.IsValid() || !Cart.IsValid()) return;
    TransferTime+=Dt;
    // Clear the end rail before sliding across, then lower onto the cushion.
    const double T=FMath::SmoothStep(.32f,1.44f,TransferTime);
    const FVector End=MattressCentre()+FVector(0,0,13);
    const double High=FMath::Max(TransferFrom.Z,End.Z+23.);
    FVector Pos=FMath::Lerp(TransferFrom,End,T);
    Pos.Z=FMath::Lerp(TransferFrom.Z,High,double(FMath::SmoothStep(0.f,.32f,TransferTime)))
        +(End.Z-High)*FMath::SmoothStep(1.44f,1.8f,TransferTime);
    const double Yaw=FRotator::NormalizeAxis(Cart->GetActorRotation().Yaw);
    Load->SetActorLocationAndRotation(Pos,FRotator(0,(Yaw+(Yaw>0 ? -90 : 90))*T,0));
    if (TransferTime>=1.8f)
    {
        Load->GetRootComponent()->SetAbsolute(false,false,true);
        Load->AttachToActor(Cart.Get(),FAttachmentTransformRules::KeepWorldTransform);
        TransferTime=-1.f;
        VanHint(TEXT("C-01 已装车，送至解剖台"));
    }
}

