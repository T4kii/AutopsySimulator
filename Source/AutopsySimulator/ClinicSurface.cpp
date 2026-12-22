#include "AutopsySimulatorCharacter.h"
#include "ProceduralMeshComponent.h"
#include "StaticMeshResources.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"

namespace
{
struct FSurfacePatch
{
    TArray<FVector> P,N;
    TArray<int32> Tri;
    TArray<FVector2D> UV;
    TArray<FColor> C;
    TArray<FProcMeshTangent> Tangents;
    void Draw(UProceduralMeshComponent* M,int Index)
    {
        M->CreateMeshSection(Index,P,Tri,N,UV,C,Tangents,false);
    }
};
UProceduralMeshComponent* SurfaceOn(AActor* Parent)
{
    auto* M=NewObject<UProceduralMeshComponent>(Parent);
    M->SetupAttachment(Parent->GetRootComponent());
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetCanEverAffectNavigation(false);
    M->RegisterComponent();
    return M;
}
double Profile(double Y)
{
    const double V=FMath::Clamp((Y+47.)/38.,0.,1.);
    return FMath::Pow(FMath::Max(0.,4*V*(1-V)),.56)*(1+.046*FMath::Sin(Y*.33)+.008*FMath::Sin(Y*.97));
}
}

void AAutopsySimulatorCharacter::BuildSurface()
{
    UStaticMesh* BodyAsset=PatientBody->GetStaticMesh();
    if (!BodyAsset->GetRenderData() || (!WITH_EDITOR && !BodyAsset->bAllowCPUAccess)) return;
    const auto& L=BodyAsset->GetRenderData()->LODResources[0];
    const auto& V=L.VertexBuffers;
    const auto Ind=L.IndexBuffer.GetArrayView();
    FSurfacePatch Base,Patch;
    TMap<int32,int32> Remap;
    struct FPoint { FVector P,N,T; FVector2D UV; FColor C; };
    auto Read=[&](int K)->FPoint {
        return {FVector(V.PositionVertexBuffer.VertexPosition(K)),FVector(V.StaticMeshVertexBuffer.VertexTangentZ(K)),
            FVector(V.StaticMeshVertexBuffer.VertexTangentX(K)),FVector2D(V.StaticMeshVertexBuffer.GetVertexUV(K,0)),
            V.ColorVertexBuffer.GetNumVertices()?V.ColorVertexBuffer.VertexColor(K):FColor::White};
    };
    auto Put=[](FSurfacePatch& Out,const FPoint& A){
        Out.N.Add(A.N); Out.UV.Add(A.UV); Out.C.Add(A.C); Out.Tangents.Add(FProcMeshTangent(A.T,false));
        return Out.P.Add(A.P);
    };
    // Keep the rest of the body static. Clip crossing faces once to make two independent banks.
    for (int K=0;K+2<Ind.Num();K+=3)
    {
        FPoint Q[]={Read(Ind[K]),Read(Ind[K+1]),Read(Ind[K+2])};
        bool Local=false;
        for (auto& A:Q) Local|=A.P.Z>10 && FMath::Abs(A.P.X)<17 && FMath::Abs(A.P.Y+28)<21;
        if (!Local)
        {
            for (int J=0;J<3;++J)
            {
                int Id=Ind[K+J];
                if (!Remap.Contains(Id)) Remap.Add(Id,Put(Base,Q[J]));
                Base.Tri.Add(Remap[Id]);
            }
            continue;
        }
        for (int Side:{-1,1})
        {
            const int First=Patch.P.Num();
            for (int J=0;J<3;++J)
            {
                auto A=Q[J],B=Q[(J+1)%3];
                if (A.P.X*Side>=0)
                {
                    if (A.P.X==0) A.P.X=Side*.00001;
                    Put(Patch,A);
                }
                if (A.P.X*B.P.X<0)
                {
                    const double T=A.P.X/(A.P.X-B.P.X);
                    A.P=FMath::Lerp(A.P,B.P,T); A.P.X=Side*.00001;
                    A.UV=FMath::Lerp(A.UV,B.UV,T);
                    A.N=FMath::Lerp(A.N,B.N,T).GetSafeNormal();
                    Put(Patch,A);
                }
            }
            for (int J=First+2;J<Patch.P.Num();++J) Patch.Tri.Append({First,J-1,J});
        }
    }
    if (Patch.Tri.IsEmpty()) return;
    auto* M=SurfaceOn(Load.Get());
    SkinSurface=M;
    for (int J=0;J<2;++J) M->SetMaterial(J,PatientBody->GetMaterial(0));
    M->SetMaterial(2,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Clinic/Patients/M_Margin.M_Margin")));
    Base.Draw(M,0); Patch.Draw(M,1);
    SkinRest=MoveTemp(Patch.P);
    SkinNormal=MoveTemp(Patch.N);
}

void AAutopsySimulatorCharacter::MoveSurface()
{
    if (!SkinSurface.IsValid() && Cut>0) BuildSurface();
    auto* M=SkinSurface.Get();
    if (!M) return;
    PatientBody->SetVisibility(false);
    TArray<FVector> P=SkinRest,N=SkinNormal;
    FSurfacePatch Rim;
    for (int J=0;J<P.Num();++J)
    {
        auto& A=P[J];
        const double Y=A.Y,X=FMath::Abs(A.X);
        if (X>=16 || A.Z<=11 || Y<=-47 || Y>=-9) continue;
        const double Side=A.X>0?1.:-1.;
        const double Release=FMath::SmoothStep(0.,2.6,-47.+38.*Cut-Y);
        const double Width=Profile(Y)*Release*(.81+8.75*Spread)*(1.+Side*.032*FMath::Sin(.48*Y));
        const double W=FMath::SmoothStep(11.,16.,A.Z)*(1-X/16.);
        A.X+=Side*Width*W;
        A.Z-=Width*W*(.16+.18*FMath::Exp(-X));
        N[J]=(N[J]-FVector(Side*.65*W*Release*FMath::Exp(-X),0,0)).GetSafeNormal();
    }
    // Stitch each bank in table order. Imported face order and UV splits must
    // never change which side of the wall faces the camera.
    for (int Side:{-1,1})
    {
        TArray<FVector> Bank;
        for (int J=0;J<SkinRest.Num();++J)
        {
            const auto& Rest=SkinRest[J];
            if (Rest.X*Side>0 && FMath::Abs(Rest.X)<.00002 && Rest.Z>11)
                Bank.Add(P[J]);
        }
        Bank.Sort([Side](const FVector& A,const FVector& B){
            return A.Y==B.Y ? A.Z>B.Z : Side*A.Y<Side*B.Y;
        });
        int Prev=INDEX_NONE;
        for (const auto& V:Bank)
        {
            if (Prev>=0 && FMath::Abs(V.Y-Rim.P[Prev].Y)<.001) continue;
            const int Start=Rim.P.Num();
            const double R=FMath::Min(1.,FMath::Abs(V.X));
            const double Grain=.88+.12*FMath::Sin(V.Y*5+Side);
            const FColor Shade[]={{119,53,44},{148,62,53},{180,115,74},{111,40,36},{67,19,24},{26,6,9}};
            const double Depth[]={0,.13,.42,.88,2.4,15};
            for (int I=0;I<6;++I)
            {
                const double D=Depth[I];
                const double Lip=I==0?0:I==1?.21:I==2?.48:I==3?.66:.74;
                // The deep sides meet while closed and separate under tension.
                const double Fold=I>=3 ? FMath::Min(FMath::Abs(V.X)*(I==3?1.:.98),Lip*R+FMath::Abs(V.X)*(1.-FMath::SmoothStep(0.,.38,double(Spread)))) : Lip*R;
                Rim.P.Add(V-FVector(Side*Fold,0,D));
                const double Slope[]={1.65,1.15,.74,.37,.07,0};
                Rim.N.Add(FVector(-Side,0,Slope[I]).GetSafeNormal());
                Rim.Tangents.Add(FProcMeshTangent(FVector::RightVector,false));
                Rim.C.Add((FLinearColor::FromSRGBColor(Shade[I])*float(Grain)).ToFColorSRGB());
                if (Prev<0 || !I || (R<.001 && FMath::Abs(Rim.P[Prev].X)<.001)) continue;
                const int A=Prev+I,B=Start+I;
                Rim.Tri.Append({A-1,A,B,A-1,B,B-1});
            }
            Prev=Start;
        }
    }
    M->UpdateMeshSection(1,P,N,{},{},{});
    if (!Rim.Tri.IsEmpty()) Rim.Draw(M,2);
}

namespace
{
double WaterWidth(double Y,const float* Levels)
{
    const double Region=FMath::Clamp((Y+40.)/12.,0.,2.);
    const int I=FMath::Min(1,int(Region));
    const double F=FMath::Lerp(double(Levels[I]),double(Levels[I+1]),FMath::SmoothStep(.12,.88,Region-I));
    return Profile(Y)*FMath::Sqrt(F)*(6.65+.32*FMath::Sin(Y*1.13)+.55*FMath::Sin(Y*.56)+.16*FMath::Cos(Y*2.6));
}
double OffsetAt(double Y) { return Profile(Y)*(.68*FMath::Sin(.54*Y)+.28*FMath::Cos(Y*1.51)); }
}
void AAutopsySimulatorCharacter::DrawWater()
{
    if (!Water.IsValid())
    {
        Water=SurfaceOn(Load.Get());
        Water->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Clinic/Patients/M_Meniscus.M_Meniscus")));
        Water->SetCastShadow(false);
    }
    Water->SetVisibility(Wet());
    if (!Wet()) return;
    FSurfacePatch S;
    for (int I=0;I<=112;++I)
    {
        const double Y=-47.+38.*I/112;
        const double W=WaterWidth(Y,Pools);
        for (int J=0;J<=36;++J)
        {
            const double U=J/18.-1.;
            const double X=OffsetAt(Y)+W*U;
            const double A=X*.81+Y*.73+Collected()*13.+FMath::Sin(Y*.44+X*.62);
            const double B=Y*1.17-X*.43+1.35*FMath::Sin(X*.77+Y*.32);
            const double Edge=FMath::Pow(FMath::Abs(U),8.);
            const double Z=20.42-.91*Collected()+.038*FMath::Sin(A)+.026*FMath::Cos(B)-.28*Edge;
            S.P.Add({X,Y,Z});
            S.N.Add(FVector(.15*U*Edge-.061*FMath::Cos(A),.038*FMath::Sin(B)-.028*FMath::Cos(A),1).GetSafeNormal());
            const float Light=.79f+.17f*Edge+.11f*FMath::Sin(.85*X+.73*Y+FMath::Cos(B));
            S.C.Add((FLinearColor(.083f,.0038f,.005f)*Light).ToFColor(false));
            if (I && J) { int T=S.P.Num()-1; S.Tri.Append({T-38,T,T-37,T-38,T-1,T}); }
        }
    }
    if (Water->GetNumSections()) Water->UpdateMeshSection(0,S.P,S.N,{},S.C,{});
    else S.Draw(Water.Get(),0);
}

int32 AAutopsySimulatorCharacter::PoolAtPointer() const
{
    FVector Eye,Ray;
    auto* PC=Cast<APlayerController>(GetController());
    if (!PC || !Load.IsValid() || !PC->DeprojectScreenPositionToWorld(Pointer.X,Pointer.Y,Eye,Ray)) return -1;
    const auto T=Load->GetActorTransform();
    const FVector O=T.InverseTransformPosition(Eye),D=T.InverseTransformVector(Ray);
    if (D.Z>=-.01) return -1;
    const auto Hit=O+D*((20.42-.91*Collected()-O.Z)/D.Z);
    if (FMath::Abs(Hit.X-OffsetAt(Hit.Y))>WaterWidth(Hit.Y,Pools)+1.35) return -1;
    int Best=-1;
    double Distance=8.;
    for (int I=0;I<3;++I)
    {
        const double R=FMath::Abs(Hit.Y+40.-I*12.);
        if (Pools[I]>0 && R<Distance) { Best=I; Distance=R; }
    }
    return Best;
}
