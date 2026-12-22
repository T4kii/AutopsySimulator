#include "AutopsySimulatorCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "StaticMeshResources.h"

void AAutopsySimulatorCharacter::PrepareHands()
{
    auto Make=[&](UStaticMesh* Asset)
    {
        auto* C=NewObject<UStaticMeshComponent>(Load.Get());
        C->SetupAttachment(Load->GetRootComponent());
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetStaticMesh(Asset);
        C->SetVisibility(false);
        C->RegisterComponent();
        return C;
    };
    auto* Sleeve=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Clinic/Patients/ScrubSleeve.ScrubSleeve"));
    for (int I=0;I<2;++I)
    {
        for (int J=0;J<3;++J)
        {
            const FString Path=FString::Printf(TEXT("/Game/Clinic/Patients/Nitrile%d%d.Nitrile%d%d"),I,J,I,J);
            Poses[I*3+J]=LoadObject<UStaticMesh>(nullptr,*Path);
        }
        Hands[I]=Make(Poses[I*3]);
        auto* Skin=NewObject<UProceduralMeshComponent>(Load.Get());
        Skin->SetupAttachment(Load->GetRootComponent());
        Skin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Skin->SetVisibility(false);
        Skin->RegisterComponent();
        Flexible[I]=Skin;
        BindPose[I]=-1;
        Sleeves[I]=Make(Sleeve);
    }
    const TCHAR* Names[]={TEXT("Blade"),TEXT("Retract"),TEXT("Tweezer"),TEXT("Suction"),TEXT("Barrel"),TEXT("Piston")};
    for (int J=0;J<6;++J)
    {
        const FString Path=FString::Printf(TEXT("/Game/Clinic/Patients/Fit%s.Fit%s"),Names[J],Names[J]);
        Equipment[J]=LoadObject<UStaticMesh>(nullptr,*Path);
    }
    for (auto& Part:Instruments) Part=Make(Equipment[0]);
}

void AAutopsySimulatorCharacter::UpdateHands(float Dt)
{
    if (!Hands[0].IsValid() || !Load.IsValid()) return;
    auto* PC=Cast<APlayerController>(GetController());
    const bool Show=PC && (InLab || (Examining && !WheelOpen() && Overhead>=.95f && (!SheetClear || CursorReady)));
    if (PinchTime>0)
    {
        PinchTime=FMath::Max(0.f,PinchTime-Dt);
        if (PinchTime==0 && Tool==3) Tool=-1;
    }
    const bool Down=Show && PC->IsInputKeyDown(EKeys::LeftMouseButton);
    const auto T=Load->GetActorTransform();
    int Used=0;
    auto Equip=[&](int Asset,FVector Tip,FVector Dir)
    {
        auto* C=Instruments[Used++].Get();
        if (C->GetStaticMesh()!=Equipment[Asset]) C->SetStaticMesh(Equipment[Asset]);
        const auto R=FRotationMatrix::MakeFromYZ(Dir,FVector::UpVector).Rotator();
        C->SetRelativeLocationAndRotation(Tip,R);
        C->SetRelativeScale3D(FVector(1,1,Asset==2?1.-.56*FMath::Clamp(PinchTime*10.f,0.f,1.f):1.));
        C->SetVisibility(true);
        return C->GetRelativeTransform();
    };
    bool Active[2]={};
    auto Place=[&](int I,int Pose,FVector P,float Yaw)
    {
        Active[I]=true;
        auto* H=Hands[I].Get();
        auto* Arm=Sleeves[I].Get();
        const bool Holding=Lifted && Selected>=0 && Pose==2;
        const float Curl=Holding ? (1.f-Slide)*(I? -1.f:1.f) : 0.f;
        const FRotator R(56*Curl,Yaw,InLab?-32:0);
        const bool Moving=Flexible[I]->IsVisible() && Pose==2 && !Tracking && !Down && SheetClear && !InLab;
        if (Moving) P=FMath::VInterpTo(H->GetRelativeLocation(),P,Dt,21.f);
        if (Holding && !Flexible[I]->IsVisible()) P+=FVector(I?6:-6,6,-3);
        if (H->GetStaticMesh()!=Poses[I*3+Pose]) H->SetStaticMesh(Poses[I*3+Pose]);
        H->SetRelativeLocationAndRotation(P,R);
        Flexible[I]->SetRelativeLocationAndRotation(P,R);
        if (SheetClear || InLab) FlexHand(I,Pose,Dt,Down);
        const FVector Wrist[]={FVector(0,9.5,3.1),FVector(0,12.5,3.9),FVector(0,15.9,1.9)};
        Arm->SetRelativeLocationAndRotation(P+R.RotateVector(Wrist[Pose]+FVector(0,4.6,0)),R);
        const float Detail=FMath::SmoothStep(0.f,1.f,CutZoom);
        Arm->SetRelativeScale3D(FVector(1,InLab?1.05f:!SheetClear?1.22f:FMath::Lerp(3.6f,1.15f,Detail),1));
    };
    if (Show && InLab)
    {
        if (LabTouch>0)
        {
            const double Z=8.+12.*FMath::Abs(LabTouch-.12f)*8.;
            Place(1,1,T.InverseTransformPosition(LabGrip+FVector(-4,1,Z)),90);
        }
    }
    else if (Show && !SheetClear && Nodes.Num()>16)
    {
        const double Exit=FMath::SmoothStep(0.,.29,SleepTime);
        for (int I=0;I<2;++I)
            Place(I,Down?1:2,Nodes[I?15:7]+FVector(0,1+62*Exit,1.45+7*Exit),I?-16:16);
    }
    else if (Show && Lifted && Selected>=0 && Tool<0)
    {
        const auto* O=Field[4+Selected].Get();
        const auto B=O->GetStaticMesh()->GetBounds().TransformBy(O->GetRelativeTransform());
        const auto C=B.Origin;
        for (int I=0;I<2;++I)
            Place(I,2,C+FVector((I?1:-1)*(B.BoxExtent.X-.4+6*Slide),-.6,-.6),I?-24:24);
    }
    else if (Show && Tool>=0)
    {
        if (Tool==1 || Tool==2)
        {
            for (int I=0;I<2;++I)
            {
                const double Side=I?1:-1;
                const FVector Tip=Tool==1 ? FVector(Side*(.8+10*Spread),-26,22) : FVector(Side*6,-33-28*Lift,23+18*Lift);
                const auto Shaft=Equip(1,Tip,FVector(Side*6,4,Tool==1?3:5));
                Place(I,0,Shaft.TransformPosition(FVector(0,Tool==1?7.4:9.,1.42)),-Side*(Tool==1?39:51));
            }
        }
        else
        {
            FVector Tip(-.65,-47.8+38*Cut,22);
            const bool Free=Lifted || Tool==4;
            if (Free)
            {
                FVector Origin,Direction;
                if (PC->DeprojectScreenPositionToWorld(Pointer.X,Pointer.Y,Origin,Direction))
                {
                    const FVector Start=T.InverseTransformPosition(Origin);
                    const FVector Dir=T.InverseTransformVector(Direction);
                    double Z=Tool==4?21:19;
                    if (Selected>=0)
                    {
                        const auto* Part=Field[4+Selected].Get();
                        const auto B=Part->GetStaticMesh()->GetBounds().TransformBy(Part->GetRelativeTransform());
                        Z=B.Origin.Z+B.BoxExtent.Z;
                    }
                    if (Dir.Z<-.001) Tip=Start+Dir*((Z-Start.Z)/Dir.Z);
                }
            }
            const FVector Direction=Tool==5?FVector(3,6,4):Tool==4?FVector(6,3,2):FVector(6,5,Down?3.:4.);
            const auto Shaft=Equip(Tool==0?0:Tool==3?2:Tool==4?3:4,Tip,Direction);
            const FVector Axis=Direction.GetSafeNormal();
            if (Tool==5) Equip(5,Tip+Axis*(DrawTime*1.45),Direction);
            const float Yaw=Tool==4?-35.f:Tool==3?-55.f:Tool==5?-44.f:-43.f;
            const FVector Pinch=Tool==4?FVector::ZeroVector:Tool==5?FVector(-2.95,0,.55):FVector(-2.25,0,.15);
            const FVector Contact=Shaft.TransformPosition(FVector(0,Tool==5?12.4:Tool==4?8.:7.3,Tool==4?1.2:0.));
            Place(1,Tool==4?0:1,Contact-FRotator(0,Yaw,0).RotateVector(Pinch),Yaw);
            if (Selected>=0 && Slide<1)
            {
                const auto* Part=Field[4+Selected].Get();
                const auto B=Part->GetStaticMesh()->GetBounds().TransformBy(Part->GetRelativeTransform());
                Place(0,2,B.Origin+FVector(-B.BoxExtent.X+.4,-.6,-.6),24);
            }
        }
    }
    for (int I=0;I<2;++I)
    {
        const bool Hem=Active[I] && !SheetClear && !InLab;
        Hands[I]->SetVisibility(Hem);
        Flexible[I]->SetVisibility(Active[I] && !Hem);
        Sleeves[I]->SetVisibility(Active[I]);
    }
    for (int I=Used;I<4;++I) Instruments[I]->SetVisibility(false);
}

// Resolve the nearest visible triangle, even when projected organ bounds overlap.
int32 AAutopsySimulatorCharacter::PickOrgan(FVector* LocalPoint) const
{
    FVector Eye,Ray;
    const auto* PC=Cast<APlayerController>(GetController());
    if (!PC || !PC->DeprojectScreenPositionToWorld(Pointer.X,Pointer.Y,Eye,Ray)) return -1;
    if (!LocalPoint && CachedChoice==Selected && CachedEye.Equals(Eye,.001) && CachedRay.Equals(Ray,.00001))
        return CachedHit;
    int Hit=-1;
    double Best=500.;
    for (int I=0;I<10;++I)
    {
        if (Selected>=0 && Selected!=I) continue;
        const auto* Part=Field[4+I].Get();
        if (!FMath::LineBoxIntersection(Part->Bounds.GetBox(),Eye,Eye+Ray*Best,Ray*Best)) continue;
        const auto& T=Part->GetComponentTransform();
        const auto Start=T.InverseTransformPosition(Eye);
        const auto Dir=T.InverseTransformVector(Ray);
        const auto& L=Part->GetStaticMesh()->GetRenderData()->LODResources[0];
        const auto& V=L.VertexBuffers.PositionVertexBuffer;
        const auto Indices=L.IndexBuffer.GetArrayView();
        for (int J=0;J+2<Indices.Num();J+=3)
        {
            const FVector A(V.VertexPosition(Indices[J]));
            const FVector B(V.VertexPosition(Indices[J+1]));
            const FVector C(V.VertexPosition(Indices[J+2]));
            FVector P,N;
            if (!FMath::SegmentTriangleIntersection(Start,Start+Dir*Best,A,B,C,P,N)) continue;
            Best=FVector::DotProduct(P-Start,Dir)/Dir.SizeSquared();
            Hit=I;
            if (LocalPoint) *LocalPoint=P;
        }
    }
    CachedChoice=Selected; CachedEye=Eye; CachedRay=Ray; CachedHit=Hit;
    return Hit;
}

// Refine triangles near the stroke and push the surface inward along its centre.
// One case mapping for surface, section and lab. Indices follow the organ wheel.
namespace
{
struct FClinicPattern
{
    int Mask;
    FColor Outside, Inside;
    float Extent;
    const TCHAR* Finding;
};
const FClinicPattern Patterns[]={
    {1,{100,37,39},{188,110,73},.48f,TEXT("局灶性心肌损害")},
    {2,{85,22,43},{124,26,42},.69f,TEXT("肺内暗红病灶")},
    {8,{83,17,21},{180,106,55},.75f,TEXT("出血伴坏死灶")},
    {16,{175,95,68},{152,59,49},.36f,TEXT("胃黏膜改变，结合毒理复核")},
    {16,{98,26,24},{62,10,12},.36f,TEXT("溃疡伴出血")},
    {16,{169,115,65},{53,18,13},.32f,TEXT("胃壁局灶破损")},
    {4,{158,90,37},{201,143,56},.86f,TEXT("大片组织坏死")},
    {4,{146,88,38},{214,152,82},1.12f,TEXT("结节伴纤维分隔")},
    {96,{184,124,99},{192,134,87},.85f,TEXT("肾组织弥漫损害")},
    {256,{116,41,46},{139,28,39},.48f,TEXT("局部狭窄与淤血")},
    {256,{48,17,32},{56,20,22},.68f,TEXT("缺血性坏死")},
    {512,{178,92,64},{210,156,81},.8f,TEXT("多发溃损伴渗出")},
    {1,{128,44,53},{208,140,101},.74f,TEXT("多灶性心肌损伤")},
    {2,{148,85,59},{197,136,73},.5f,TEXT("气道内异物")},
    {64,{191,145,67},{230,188,100},.65f,TEXT("化脓性病灶")},
    {128,{65,13,26},{74,8,16},.72f,TEXT("包膜破裂伴出血")}
};
}
int AAutopsySimulatorCharacter::LesionMask() const
{
    return Cell<0?Patterns[Records[-Cell-1].Answer].Mask:0;
}
FString AAutopsySimulatorCharacter::FindingFor(int File) const
{
    return Patterns[Records[File].Answer].Finding;
}
void AAutopsySimulatorCharacter::FormSection(FVector A,FVector B)
{
    PaintOrgan(Selected,A,B,true);
}
void AAutopsySimulatorCharacter::PaintOrgan(int Index,FVector A,FVector B,bool CutFace)
{
    auto* Part=Field[4+Index].Get();
    const int Case=Records[-Cell-1].Answer;
    const auto& Style=Patterns[Case];
    const bool Affected=(Style.Mask&(1<<Index))!=0;
    const auto Bounds=Part->GetStaticMesh()->GetBounds();
    const double Radius=FMath::Max(1.1,Style.Extent*Bounds.BoxExtent.GetMax());
    const auto& L=Part->GetStaticMesh()->GetRenderData()->LODResources[0];
    const auto& V=L.VertexBuffers;
    FVector Focus=Bounds.Origin;
    if(Affected)
    {
        FRandomStream RNG(CaseSeed^(Index*137+Case*73));
        FVector Aim=Bounds.Origin+Bounds.BoxExtent*FVector(RNG.FRandRange(-.33f,.33f),RNG.FRandRange(-.24f,.24f),1.);
        double Best=MAX_dbl;
        for(uint32 K=0;K<V.PositionVertexBuffer.GetNumVertices();++K)
        {
            FVector P(V.PositionVertexBuffer.VertexPosition(K));
            const double D=(P-Aim).SizeSquared();
            if(D<Best){ Best=D; Focus=P; }
        }
    }
    const auto Indices=L.IndexBuffer.GetArrayView();
    TArray<FVector> Points,Normals;
    TArray<FColor> Colors;
    TArray<int32> FacesOut;
    struct Corner { FVector P,N; FLinearColor C; };
    auto Read=[&](uint32 I)
    {
        return Corner{FVector(V.PositionVertexBuffer.VertexPosition(I)),FVector(V.StaticMeshVertexBuffer.VertexTangentZ(I)),
            V.ColorVertexBuffer.GetNumVertices()?V.ColorVertexBuffer.VertexColor(I).ReinterpretAsLinear():FLinearColor(.45f,.13f,.09f)};
    };
    auto Mid=[](Corner X,Corner Y){return Corner{(X.P+Y.P)*.5,(X.N+Y.N).GetSafeNormal(),(X.C+Y.C)*.5f};};
    auto Emit=[&](const Corner& X)
    {
        const auto Delta=X.P-FMath::ClosestPointOnSegment(X.P,A,B);
        const float Depth=CutFace?1.f-FMath::SmoothStep(.04f,.51f,float(Delta.Size())):0.f;
        FVector P=X.P-X.N*(Depth*.39);
        FLinearColor Surface=X.C, Core(.105f,.012f,.015f);
        if(Affected)
        {
            const FVector Q=X.P-Focus;
            const float Grain=FMath::PerlinNoise3D(X.P*2.6);
            const float Cloud=FMath::PerlinNoise3D(X.P*.76);
            const float R=float(Q.Size()/Radius);
            float Weight=1-FMath::SmoothStep(.39f,1.f,R+.32f*Cloud+.15f*Grain);
            const float Spot=FMath::SmoothStep(.04f,.39f,Grain+.42f*Cloud);
            float Relief=.06f*Grain;
            FLinearColor Tint=FLinearColor::FromSRGBColor(Style.Outside);
            FLinearColor Inner=FLinearColor::FromSRGBColor(Style.Inside);
            if(Case==4 || Case==5)
            {
                const float Rim=FMath::SmoothStep(.37f,.53f,R)*(1-FMath::SmoothStep(.53f,.7f,R));
                Relief=.19f*Rim-(Case==5?.54f:.29f)*(1-FMath::SmoothStep(.19f,.49f,R));
                Tint=FMath::Lerp(Inner,FLinearColor(.56,.27,.12),Rim);
            }
            if(Case==7)
            {
                const float Band=FMath::SmoothStep(.03f,.17f,FMath::Abs(Cloud+.14f*Grain));
                Relief=.21f*Band;
                Tint=FMath::Lerp(Inner,Tint,Band);
                Inner=FMath::Lerp(Inner,FLinearColor(.19,.047,.026),Band);
            }
            if(Case==11 || Case==12 || Case==13 || Case==14)
            {
                Relief=Spot*(Case==11?-.14f:.14f);
                Weight*=.36f+.64f*Spot;
            }
            if(Case==15)
            {
                float Split=1-FMath::SmoothStep(.06f,.42f,float(FMath::Abs(Q.X-.42*Q.Y+.17*Cloud)));
                Relief=-.36f*Split;
                Tint*=1-.86f*Split;
            }
            if(Case==9) Relief=-.35f*(1-FMath::SmoothStep(.1f,.65f,float(FMath::Abs(Q.Y))));
            if(Case==3) Weight*=.35f;
            P+=X.N*(Weight*Relief);
            const float Texture=.92f+.24f*Grain+.22f*Cloud;
            Surface=FMath::Lerp(Surface,Tint*Texture,Weight*.92f);
            Core=FMath::Lerp(Core,Inner*Texture,FMath::Clamp(Weight+.25f*(1-FMath::SmoothStep(.5f,1.24f,R)),0.f,1.f));
        }
        FacesOut.Add(Points.Add(P));
        Normals.Add((X.N-Delta*(Depth*2.4)).GetSafeNormal());
        auto Color=FMath::Lerp(Surface,Core,Depth).ToFColor(false);
        Color.A=255;
        Colors.Add(Color);
    };
    auto Split=[&](auto&& Self,Corner X,Corner Y,Corner Z,int D)->void
    {
        const double Edge=FMath::Max3((X.P-Y.P).Size(),(X.P-Z.P).Size(),(Y.P-Z.P).Size());
        if (D>0 && ((CutFace && Edge>.12 && FMath::PointDistToSegment(X.P,A,B)<Edge+.55) ||
            (Affected && Edge>.28 && (X.P-Focus).Size()<Radius*1.25+Edge)))
        {
            const auto U=Mid(X,Y),W=Mid(Y,Z),R=Mid(Z,X);
            Self(Self,X,U,R,D-1); Self(Self,U,Y,W,D-1); Self(Self,R,W,Z,D-1); Self(Self,U,W,R,D-1);
            return;
        }
        Emit(X); Emit(Y); Emit(Z);
    };
    for (int J=0;J+2<Indices.Num();J+=3)
        Split(Split,Read(Indices[J]),Read(Indices[J+1]),Read(Indices[J+2]),4);
    if (Sections[Index].IsValid()) Sections[Index]->DestroyComponent();
    auto* Patch=NewObject<UProceduralMeshComponent>(Load.Get());
    Patch->SetupAttachment(Part);
    Patch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Patch->SetMaterial(0,Part->GetMaterial(0));
    Patch->CreateMeshSection(0,Points,FacesOut,Normals,TArray<FVector2D>(),Colors,TArray<FProcMeshTangent>(),false);
    Patch->RegisterComponent();
    if(CutFace)
    {
        SectionEdges[2*Index]=A;
        SectionEdges[2*Index+1]=B;
    }
    Sections[Index]=Patch;
    Part->SetVisibility(false);
}

// Local axes in cm: fingertips face -Y, dorsal side +Z. Keep the original
// vertex stream as the bind pose so reopening never accumulates deformation.
void AAutopsySimulatorCharacter::FlexHand(int I,int Pose,float Dt,bool Pressed)
{
    auto* Proxy=Hands[I].Get();
    UStaticMesh* Source=Proxy->GetStaticMesh();
    auto* Skin=Flexible[I].Get();
    if (!Source || !Skin || !Source->GetRenderData()) return;
    const auto& L=Source->GetRenderData()->LODResources[0];
    const auto& V=L.VertexBuffers;
    const int Count=V.PositionVertexBuffer.GetNumVertices();
    const bool NewPose=BindPose[I]!=Pose;
    if (NewPose)
    {
        BindPose[I]=Pose;
        TArray<FColor> Colors;
        TArray<int32> Tris;
        TArray<FVector2D> UV;
        TArray<FProcMeshTangent> Tangents;
        HandPoints[I].SetNum(Count);
        HandNormals[I].SetNum(Count);
        for (int K=0;K<Count;++K)
        {
            HandPoints[I][K]=FVector(V.PositionVertexBuffer.VertexPosition(K));
            HandNormals[I][K]=FVector(V.StaticMeshVertexBuffer.VertexTangentZ(K));
            Colors.Add(V.ColorVertexBuffer.GetNumVertices()?V.ColorVertexBuffer.VertexColor(K):FColor(12,60,82));
        }
        const auto Index=L.IndexBuffer.GetArrayView();
        for (int K=0;K<Index.Num();++K) Tris.Add(Index[K]);
        Skin->SetMaterial(0,Source->GetMaterial(0));
        Skin->CreateMeshSection(0,HandPoints[I],Tris,HandNormals[I],UV,Colors,Tangents,false);
    }
    // Thumb through little finger, independent flexion targets in degrees.
    static constexpr float Targets[][5]={
        {9,7,11,21,26},{4,4,5,6,5},{8,7,6,5,3},{4,3,14,23,28},
        {3,7,5,3,2},{-8,5,10,17,23},{3,4,6,9,13},{8,9,8,5,4}};
    const int Mode=InLab || !SheetClear?7:(Pose==2 || Tool<0)?6:Tool;
    bool Changed=NewPose;
    for (int J=0;J<5;++J)
    {
        float Goal=Targets[Mode][J];
        if (Mode==3 && PinchTime>0) Goal+=J<2?12.f:2.f;
        if (Pressed) Goal+=(Mode==3 && J<2)?12.f:(Mode==5 && J==0)?-12.f:3.f;
        if (Mode==6) Goal*=Pickup*(1-Slide);
        if (Mode==5 && !J) Goal-=DrawTime*14;
        auto& Value=Flex[I][J];
        const float Next=FMath::FInterpTo(Value,Goal,Dt,22.f-2*J);
        Changed|=Value!=Next;
        Value=Next;
    }
    if (!Changed) return;
    const double Side=I?1.:-1.;
    const double Base=Pose==0?0.:Pose==1?3.:6.4;
    const double H=Pose==0?3.1:Pose==1?3.9:1.9;
    const auto Palm=Proxy->GetRelativeTransform();
    const int Slot=Tool==1 || Tool==2?I:0;
    const bool Guard=SheetClear && Tool>=0 && Pose!=2;
    const auto Shaft=Instruments[Slot]->GetRelativeTransform();
    const FVector Axis=Shaft.GetRotation().GetAxisY();
    const double Offset=Tool==4?1.2:(Tool==1||Tool==2)?1.42:0.;
    const FVector Centre=Shaft.TransformPosition(FVector(0,0,Offset));
    for (int K=0;K<Count;++K)
    {
        FVector P(V.PositionVertexBuffer.VertexPosition(K));
        FVector N(V.StaticMeshVertexBuffer.VertexTangentZ(K));
        const double X=P.X*Side;
        const double Thumb=FMath::SmoothStep(3.05,4.15,-X)+
            (1.-FMath::SmoothStep(3.05,4.15,-X))*FMath::SmoothStep(.4,2.4,H-P.Z)*FMath::SmoothStep(1.,2.5,-X);
        const double Id=FMath::Clamp((X+2.8)/1.85,0.,3.);
        const int Digit=FMath::Min(2,int(Id));
        const double Bend=FMath::Lerp(Flex[I][Digit+1],Flex[I][Digit+2],FMath::SmoothStep(.24,.76,Id-Digit));
        const double Weight=FMath::SmoothStep(0.,3.4,Base+1.3-P.Y);
        const double Pad=FMath::SmoothStep(0.,5.,Base+6.-P.Y)*Thumb;
        const double Angle=FMath::DegreesToRadians(Bend*Weight*(1.-Thumb));
        const FQuat Finger(FVector::ForwardVector,Angle);
        const FVector Joint(P.X,Base+.5,H);
        P=Joint+Finger.RotateVector(P-Joint);
        N=Finger.RotateVector(N);
        const FVector Pivot(-2.1*Side,Base+5,H-1.);
        const FQuat Oppose(FVector::UpVector,Side*FMath::DegreesToRadians(Flex[I][0]*Pad));
        P=Pivot+Oppose.RotateVector(P-Pivot);
        N=Oppose.RotateVector(N);
        if (Mode==5) P+=Pad*DrawTime*1.45*Palm.InverseTransformVector(Axis);
        if (Guard && P.Y<Base+6)
        {
            const FVector D=Palm.TransformPosition(P)-Centre;
            const double Along=D|Axis;
            const FVector Radial=D-Axis*Along;
            const double Radius=Tool==5?.87:Tool==4?.78:Tool==3?.79:Tool==0?.39:.62;
            if (Along>.8 && Along<14. && Radial.SizeSquared()<Radius*Radius)
                P+=Palm.InverseTransformVector((Radial.GetSafeNormal()*Radius-Radial).GetClampedToMaxSize(.28));
        }
        HandPoints[I][K]=P;
        HandNormals[I][K]=N;
    }
    Skin->UpdateMeshSection(0,HandPoints[I],HandNormals[I],TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>());
}
