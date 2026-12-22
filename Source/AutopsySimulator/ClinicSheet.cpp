#include "AutopsySimulatorCharacter.h"
#include "ProceduralMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
constexpr int32 W=23,H=35;
constexpr double Step=1./90.;
double Support(const FVector& P,const FVector& Scale)
{
    const double X=FMath::Abs(P.X),Y=P.Y;
    if (X*Scale.X>42 || FMath::Abs(Y)*Scale.Y>108) return -90./Scale.Z;
    const double Rail=X*Scale.X>37 ? 4./Scale.Z : .4;
    if (Y < -88 || Y > 87) return Rail;
    const double Shoulder=FMath::SmoothStep(-71.,-55.,Y)*(1.-FMath::SmoothStep(-18.,2.,Y));
    const double Width=Y < -60 ? 13. : 20.+10.*Shoulder;
    const double Feet=FMath::SmoothStep(65.,77.,Y);
    const double Top=25.5+1.6*Shoulder-11.*FMath::SmoothStep(3.,65.,Y)+12.*Feet;
    const double Body=Top*(1.-FMath::SmoothStep(.48*Width,Width+4.,X))*FMath::Clamp((89.-FMath::Abs(Y))/9.,0.,1.);
    const double Arms=11.*(1.-FMath::SmoothStep(4.,10.,FMath::Abs(X-24.)))*(1.-FMath::SmoothStep(21.,30.,FMath::Abs(Y+2.)));
    return FMath::Max(Rail,1.+FMath::Max(Body,Arms));
}
}
void AAutopsySimulatorCharacter::StartSheet()
{
    auto* Cloth=NewObject<UProceduralMeshComponent>(Load.Get());
    Cloth->SetupAttachment(Load->GetRootComponent());
    Cloth->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Cloth->SetCanEverAffectNavigation(false);
    Cloth->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Clinic/Patients/M_Sheet.M_Sheet")));
    if (auto* Dye=Cloth->CreateDynamicMaterialInstance(0))
        Dye->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.18f,.38f,.39f));
    Cloth->RegisterComponent();
    Sheet=Cloth;
    const FVector Scale=Load->GetActorScale3D();
    for (int32 j=0;j<H;++j)
    for (int32 i=0;i<W;++i)
    {
        const int32 K=j*W+i;
        FVector P((i-11)*3.25,j*3.51-56.,0);
        P.Z=Support(P,Scale)+1.35+.8*FMath::Sin(i*1.17+j*.33)+.32*FMath::Cos(j*1.6-i*.46);
        Nodes.Add(P);
        ClothColors.Add(j==1 || j==H-2 ? FColor(36,86,92) : FColor(145,163,177));
        if (i && j) Faces.Append({K-W-1,K-1,K-W,K-W,K-1,K});
        auto Link=[&](int32 B){ Springs.Add({K,B,FVector::Distance(P,Nodes[B])}); };
        if (i) Link(K-1);
        if (j) Link(K-W);
        if (i && j) Link(K-W-1);
        if (j && i<W-1) Link(K-W+1);
        if (i>1) Link(K-2);
        if (j>1) Link(K-2*W);
    }
    LastNodes=Nodes;
    DrawSheet(true);

}
void AAutopsySimulatorCharacter::DrawSheet(bool First)
{
    TArray<FVector> Normals;
    Normals.Init(FVector::ZeroVector,Nodes.Num());
    for (int32 k=0;k<Faces.Num();k+=3)
    {
        int32 A=Faces[k],B=Faces[k+1],C=Faces[k+2];
        FVector N=(Nodes[C]-Nodes[A])^(Nodes[B]-Nodes[A]);
        Normals[A]+=N; Normals[B]+=N; Normals[C]+=N;
    }
    for (auto& N:Normals) N.Normalize();
    if (First) Sheet->CreateMeshSection(0,Nodes,Faces,Normals,{},ClothColors,{},false);
    else Sheet->UpdateMeshSection(0,Nodes,Normals,{},ClothColors,{});
}
void AAutopsySimulatorCharacter::UpdateSheet(float Dt)
{
    if (!Sheet.IsValid() || !Load.IsValid() || (!Examining && !SheetClear)) return;
    Overhead=FMath::Min(1.f,Overhead+Dt*2.5f);
    auto* PC=Cast<APlayerController>(GetController());
    if (!PC) return;
    const bool Down=PC->IsInputKeyDown(EKeys::LeftMouseButton);
    if (!Down) WaitRelease=false;
    if (SheetClear) Closeup=FMath::Min(1.f,Closeup+Dt*3.f);
    if (SheetClear) return;
    if (SleepTime>0)
    {
        SleepTime+=Dt;
        const double Exit=FMath::SmoothStep(0.,.29,SleepTime);
        Sheet->SetRelativeLocation(FVector(0,Exit*62.,Exit*7.));
        if (Exit>=1)
        {
            SheetClear=true;
            Sheet->SetVisibility(false);
            WaitRelease=Down;
            RefreshField();
        }
        return;
    }

    // UE reports downward mouse travel as negative Y. A short stroke carries the hem past the feet.
    if (!SheetClear && Down && Pull<1.f)
    {
        float DX,DY;
        PC->GetInputMouseDelta(DX,DY);
        Pull=FMath::Clamp(Pull-DY/155.f,0.f,1.f);
    }
    if ((!SheetClear && Overhead<1.f) || (Pull==0.f && SleepTime==0. && Nodes[W/2].Y<=-55.)) return;
    const FVector Scale=Load->GetActorScale3D();
    Accum+=FMath::Min(Dt,.067f);
    if (Accum<Step) return;
    while (Accum>=Step)
    {
        Accum-=Step;
        const double GoalY=FMath::Lerp(-56.,68.,double(Pull));
        const double Advance=SheetClear?0.:FMath::Clamp(GoalY-Nodes[W/2].Y,-5.,5.);
        for (int32 i=0;i<Nodes.Num();++i)
        {
            auto& P=Nodes[i];
            const FVector Vel=(P-LastNodes[i]).GetClampedToMaxSize(5.);
            LastNodes[i]=P;
            P+=Vel*(P.Z<=Support(P,Scale)+.08?.54:.96);
            P.Z-=980*Step*Step;
            if (!SheetClear)
            {
                P.Y+=Advance*(1.-.27*i/Nodes.Num());
                if (i<W*2) P.Z+=.16*(Support(P,Scale)+2.+FMath::Abs(Advance)*2.7-P.Z);
                LastNodes[i].Y=P.Y;
            }
        }
        for (int32 pass=0;pass<6;++pass)
        {
            for (const auto& S:Springs)
            {
                FVector D=Nodes[S.A]-Nodes[S.B];
                double Length=D.Size();
                if (Length<.001) continue;
                const FVector Delta=D*((Length-S.Rest)*.46/Length);
                Nodes[S.A]-=Delta;
                Nodes[S.B]+=Delta;
            }
            for (auto& P:Nodes) P.Z=FMath::Max(P.Z,Support(P,Scale));
        }
        if (!SheetClear && Nodes[W/2].Y>=63.)
        {
            SleepTime=Step;
            Pull=1;
            break;
        }

    }
    DrawSheet(false);
}
