#include "AutopsySimulatorCharacter.h"
#include "GameFramework/PlayerInput.h"
#include "ProceduralMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#if WITH_EDITOR
#include "StaticMeshCompiler.h"
#endif
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
enum { Open, Lining, Ribs, Knife, Organs };
const TCHAR* Names[]={TEXT("心脏"),TEXT("双肺"),TEXT("肝脏"),TEXT("胰腺"),TEXT("胃"),TEXT("左肾"),TEXT("右肾"),TEXT("脾脏"),TEXT("小肠"),TEXT("结肠")};
}
FString AAutopsySimulatorCharacter::SampleName(int Index) const
{
    return FString(Names[Index%10])+(Index<10?TEXT(" · 组织"):TEXT(" · 体液"));
}

void AAutopsySimulatorCharacter::ToggleExam()
{
    if (!Examining && ToggleLab()) return;
    if (Examining)
    {
        Examining=Tracking=CursorReady=false;
        CutZoom=0;
        WheelHold=0;
        FirstPersonMesh->SetHiddenInGame(false);
        if (Lifted) ResetSample();
        Selected=-1;
        RefreshField();
        return;
    }
    if (!AtTable() || Report || Roster || Pushing || !PatientBody.IsValid()) return;
    if (Field.IsEmpty()) PrepareField();
    if (Field.IsEmpty()) return;
    Overhead=0;
    Closeup=SheetClear?1.f:0.f;
    Examining=true;
    FirstPersonMesh->SetHiddenInGame(true);
    GetCharacterMovement()->StopMovementImmediately();
    RefreshField();
}

void AAutopsySimulatorCharacter::PrepareField()
{
    {
        TArray<FString> Keys={PatientBody->GetStaticMesh()->GetName()+TEXT("Exam"),TEXT("FieldBase"),TEXT("FieldRibs"),TEXT("scalpel")};
        for (int32 i=0;i<10;++i) Keys.Add(i==0 ? FString(TEXT("AtlasCardiac")) : FString(i==3 || i>=8 ? TEXT("FieldOrgan") : TEXT("AtlasOrgan"))+FString::FromInt(i));
        // Prime the two procedural materials before the first stroke.
        LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Clinic/Patients/M_Meniscus.M_Meniscus"));
        LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Clinic/Patients/M_Margin.M_Margin"));
        TArray<UStaticMesh*> Assets;
        for (const FString& Key:Keys)
        {
            FString Path=Key==TEXT("scalpel") ? TEXT("/Game/Clinic/Kit/Scalpel/scalpel/StaticMeshes/scalpel.scalpel") :
                FString::Printf(TEXT("/Game/Clinic/Patients/%s.%s"),*Key,*Key);
            auto* FieldMesh=LoadObject<UStaticMesh>(nullptr,*Path);
            if (!FieldMesh) { VanHint(TEXT("检查部件缺失，已保留转运记录")); return; }
            Assets.Add(FieldMesh);
        }
#if WITH_EDITOR
        FStaticMeshCompilingManager::Get().FinishCompilation(Assets);
#endif
        for (auto* Asset:Assets)
        {
            auto* Part=NewObject<UStaticMeshComponent>(Load.Get());
            Part->SetupAttachment(Load->GetRootComponent());
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetStaticMesh(Asset);
            if (Field.Num()==Open) Part->SetMaterial(0,PatientBody->GetMaterial(0));
            Part->SetVisibility(false);
            Part->RegisterComponent();
            Field.Add(Part);
        }
        auto* Back=NewObject<UStaticMeshComponent>(Load.Get());
        Back->SetupAttachment(Load->GetRootComponent());
        Back->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Back->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
        Back->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Clinic/Patients/M_Sheet.M_Sheet")));
        if (auto* Dye=Back->CreateDynamicMaterialInstance(0))
            Dye->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.038f,.005f,.009f));
        Back->SetRelativeScale3D(FVector(.22,.48,.02));
        Back->SetRelativeLocation(FVector(0,-28,8));
        Back->RegisterComponent();

        // All dimensions are in table-local centimetres. The tray travels under the held specimen.
        auto* Board=NewObject<UStaticMeshComponent>(Load.Get());
        Board->SetupAttachment(Load->GetRootComponent());
        Board->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Board->SetStaticMesh(Back->GetStaticMesh());

        if (auto* Mat=Board->CreateDynamicMaterialInstance(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Clinic/Patients/M_Sheet.M_Sheet"))))
            Mat->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.42f,.53f,.51f));
        Board->SetRelativeScale3D(FVector(.42,.32,.012));
        Board->SetVisibility(false);
        Board->RegisterComponent();
        SampleBoard=Board;
        PrepareHands();
        const int Mask=LesionMask();
        for(int I=0;I<10;++I)
            if(Mask&(1<<I)) PaintOrgan(I,FVector::ZeroVector,FVector::ZeroVector,false);

    }
    RefreshField();
}

void AAutopsySimulatorCharacter::RefreshField()
{
    if (Field.IsEmpty() || !Load.IsValid() || !PatientBody.IsValid()) return;
    if (auto* PC=Cast<APlayerController>(GetController()))
        if (PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    if (Cut>0 && !SkinSurface.IsValid()) MoveSurface();
    PatientBody->SetVisibility(!SkinSurface.IsValid() && Spread<1);
    Field[Open]->SetVisibility(!SkinSurface.IsValid() && Spread>=1);
    Field[Lining]->SetVisibility(Cut>0);
    Field[Ribs]->SetVisibility(Cut>0 && !Lifted);
    Field[Ribs]->SetRelativeLocation(FVector(0,-28*Lift,18*Lift));
    Field[Knife]->SetRelativeLocationAndRotation(FVector(4.3,-42.8+38*Cut,24.95),FRotator(0,134,34));
    Field[Knife]->SetVisibility(false);

    for (int32 i=0;i<10;++i)
    {
        auto* Part=Field[Organs+i].Get();
        const bool Visible=Cut>0 && (Selected<0 || i==Selected);
        Part->SetVisibility(Visible && !Sections[i].IsValid());
        if (Sections[i].IsValid()) Sections[i]->SetVisibility(Visible);
        if (i!=Selected) Part->SetRelativeLocationAndRotation(FVector::ZeroVector,FQuat::Identity);
    }
    PositionSample();
    CachedChoice=-2;
    if (Wet() && !Tank.IsValid()) SetupSuction();
    if (Tank.IsValid()) RefreshPools();
}


FVector2D AAutopsySimulatorCharacter::Guide(float T) const
{
    FVector Local(0,-47+38*T,21.5);
    if (Phase()==1) Local=FVector(11*T,-26,21.5);
    if (Phase()==2) Local=FVector(0,-33-28*T,22+18*T);
    FVector2D Screen=FVector2D::ZeroVector;
    CastChecked<APlayerController>(GetController())->ProjectWorldLocationToScreen(
        Load->GetActorTransform().TransformPosition(Local),Screen,true);
    return Screen;
}

int32 AAutopsySimulatorCharacter::WheelSector() const
{
    int32 W,H;
    CastChecked<APlayerController>(GetController())->GetViewportSize(W,H);
    const float S=FMath::Min(W/1440.f,H/900.f);
    const FVector2D D=Pointer-FVector2D(W*.5,H*.5);
    if (S<=0 || D.Size()<105*S || D.Size()>272*S) return -1;
    return (FMath::RoundToInt(FMath::Atan2(D.X,-D.Y)*3/UE_DOUBLE_PI)+6)%6;
}

void AAutopsySimulatorCharacter::ExamClick()
{
    if (InLab)
    {
        LabClick();
        return;
    }
    if (AutoLift || InspectHold>0) return;
    if (!Examining || !CursorReady || WaitRelease || PinchTime>0) return;
    if (WheelOpen())
    {
        const int32 Choice=WheelSector();
        if (CanEquip(Choice))
        {
            Tool=Lifted && Tool==Choice ? -1 : Choice;
            WheelHold=-1;
            RefreshField();
        }
        return;
    }
    WheelHold=-1;
    if (Wet()) return;
    if (Lifted) { SampleClick(); return; }
    if (Tool!=Phase()) return;
    const double Radius=FMath::Max(14.,(Guide(1)-Guide(0)).Size()*.09);
    BladeAnchor=Guide(Progress());
    Tracking=(Pointer-BladeAnchor).Size()<=FMath::Max(Radius,Phase()==0?14.:30.);
}
void AAutopsySimulatorCharacter::CycleOrgan(int32 Step)
{
    if (!Examining || !Lifted || !CursorReady || WheelOpen() || Slide>0 || BoardOut || Tracking) return;
    ResetSample();
    Selected=Selected<0 ? (Step>0?0:9) : (Selected+Step+10)%10;
    RefreshField();
}
void AAutopsySimulatorCharacter::UpdateExam(float Dt)
{
    if (!Examining) return;
    if (!AtTable()) { ToggleExam(); return; }
    auto* PC=Cast<APlayerController>(GetController());
    const bool Cutting=SheetClear && Tool==0 && Cut<1 && !Lifted;
    CutZoom=FMath::Clamp(CutZoom+Dt*(Cutting?2.6f:-2.1f),0.f,1.f);
    if (!PC || !SheetClear || WaitRelease || Closeup<1 || Overhead<1) return;
    int32 W,H;
    PC->GetViewportSize(W,H);
    if (W<=0 || H<=0) { CursorReady=Tracking=false; return; }
    if (!CursorReady)
    {
        Pointer=FVector2D(W*.5,H*.5);
        CursorReady=true;
    }
    if (AutoLift)
    {
        Lift=FMath::Min(1.f,Lift+Dt*1.65f);
        Field[Ribs]->SetRelativeLocation(FVector(0,-28*Lift,18*Lift));
        if (Lift>=1) { AutoLift=false; Lifted=true; Tool=-1; WaitRelease=true; RefreshField(); }
        return;
    }
    const float DX=PC->PlayerInput->GetRawKeyValue(EKeys::MouseX);
    const float DY=PC->PlayerInput->GetRawKeyValue(EKeys::MouseY);
    const float S=FMath::Min(W/1440.f,H/900.f);
    if (Lifted && !WheelOpen() && !PC->IsInputKeyDown(EKeys::Q))
    {
        if (InspectInput(Dt,DX,DY,PC->WasInputKeyJustPressed(EKeys::RightMouseButton),
            PC->IsInputKeyDown(EKeys::RightMouseButton),PC->WasInputKeyJustReleased(EKeys::RightMouseButton))) return;
    }
    else InspectHold=0;
    // Reproject the previous contact before applying input so camera travel never counts as a stroke.
    if (Tracking && Cut<1) Pointer+=Guide(Cut)-BladeAnchor;
    Pointer.X=FMath::Clamp(Pointer.X+DX,0.,double(W));
    Pointer.Y=FMath::Clamp(Pointer.Y-DY,0.,double(H));
    const bool Down=PC->IsInputKeyDown(EKeys::LeftMouseButton);
    if (!Down) Tracking=false;
    if (!PC->IsInputKeyDown(EKeys::Q)) WheelHold=0;
    else if (WheelHold>=0 && !Down && !Tracking) WheelHold+=Dt;
    if (WheelOpen())
    {
        if (PC->WasInputKeyJustPressed(EKeys::RightMouseButton)) WheelHold=-1;
        return;
    }
    if (Wet())
    {
        if (Tool==4 && Down) Aspirate(Dt);
        return;
    }
    if (Lifted) { UpdateSample(Dt,Down); return; }
    if (!Tracking) return;
    const int32 Stage=Phase();
    const FVector2D A=Guide(0), Axis=Guide(Stage==2?.18f:1.f)-A;
    const double Length2=FMath::Max(1.,Axis.SizeSquared());
    float& Value=Stage==0 ? Cut : Spread;
    const double T=FMath::Clamp(((Pointer-A)|Axis)/Length2,0.,1.);
    if (Stage==2)
    {
        const double Along=((Pointer-A)|Axis)/Length2;
        if ((Pointer-A-Axis*Along).Size()>FMath::Max(30.,36.*S)) { Tracking=false; return; }
        Lift=FMath::Max(Lift,float(T*.18));
        Field[Ribs]->SetRelativeLocation(FVector(0,-28*Lift,18*Lift));
        if (T>=.82) { Tracking=false; AutoLift=true; }
        return;
    }
    if ((Pointer-A-Axis*T).Size()>FMath::Max(30.,36.*S)) { Tracking=false; return; }
    if (Stage==0)
    {
        BladeAnchor=Guide(Cut);
        if (DY>=0) return;
    }
    if (T<=Value) return;
    const bool First=Cut==0;
    Value=T>=.98 ? 1.f : float(T);
    MoveSurface();
    if (First) RefreshField();
    if (Stage==0)
    {
        if (Cut<1) BladeAnchor=Guide(Cut);
        Field[Knife]->SetRelativeLocation(FVector(4.3,-42.8+38*Cut,24.95));
    }
    if (Value>=1)
    {
        Tracking=false;
        Tool=-1;
        WaitRelease=true;
    }
    if (Value>=1) RefreshField();
}
FString AAutopsySimulatorCharacter::ExamPrompt() const
{
    if (!SheetClear) return TEXT("按住鼠标左键向下拉，揭开覆布");
    if (AutoLift) return TEXT("正在移开");
    if (WaitRelease) return TEXT("松开左键，进入下一步");
    if (WheelOpen()) return TEXT("左键选择器械    松开 Q 取消");
    if (Wet()) return Tool==4 ? TEXT("对准血水按住左键，移开暂停") : TEXT("先清理积液    长按 Q 选择吸引器");
    if (!Lifted && Tool!=Phase()) return TEXT("长按 Q 打开器械盘，左键选择");
    if (Cut<1) return TEXT("按住左键沿虚线向下划开    松手暂停");
    if (Spread<1) return TEXT("从箭尾按住左键向右牵开");
    if (!Lifted) return TEXT("按住箭尾向上轻提，随后自动移开");
    return SamplePrompt();
}

bool AAutopsySimulatorCharacter::CanEquip(int32 Index) const
{
    if (Wet()) return Index==4;
    if (!Lifted) return Index==Phase();
    if (Index==5) return true;
    if (Selected<0 || Slide<1 || !BoardOut || (Tissue & (1<<Selected))) return false;
    return Index==((Sectioned & (1<<Selected)) ? 3 : 0);
}

void AAutopsySimulatorCharacter::ResetSample()
{
    InspectPose=FQuat::Identity;
    InspectHold=0;
    PinchTime=Pickup=0;
    BoardOut=Tracking=false;
    Slide=DrawTime=0;
    TargetOrgan=Tool=-1;
}

void AAutopsySimulatorCharacter::SlideBoard()
{
    if (!Lifted || Selected<0 || WheelOpen() || Tracking || !SampleBoard.IsValid()) return;
    InspectHold=0;
    BoardOut=!BoardOut;
    if (Tool!=5) Tool=-1;
}

bool AAutopsySimulatorCharacter::InspectInput(float Dt,float DX,float DY,bool Pressed,bool Held,bool Released)
{
    if(Selected<0 || BoardOut || Slide>0 || Tool>=0 || Tracking)
    {
        InspectHold=0;
        return false;
    }
    if(Pressed) { InspectHold=0; InspectDrag=false; }
    if(!Pressed && InspectHold<=0) return false;
    if(Held || Pressed)
    {
        InspectHold+=Dt;
        if(Pickup<1) { Pickup=FMath::Min(1.f,Pickup+Dt*4); PositionSample(); }
        if(DX!=0 || DY!=0)
        {
            InspectDrag=true;
            const FQuat Turn(FVector::RightVector,DX*.009);
            const FQuat Tilt(FVector::ForwardVector,DY*.009);
            InspectPose=(Tilt*Turn*InspectPose).GetNormalized();
            PositionSample();
        }
    }
    if(Released || !Held)
    {
        if(Released && !InspectDrag && InspectHold<.22f)
        {
            ResetSample(); Selected=-1; RefreshField();
        }
        InspectHold=0;
    }
    return true;
}

void AAutopsySimulatorCharacter::PositionSample()
{
    if (!SampleBoard.IsValid()) return;
    SampleBoard->SetVisibility(Selected>=0 && Slide>0);
    if (Selected<0) return;
    const float Travel=FMath::SmoothStep(0.f,.68f,Slide);
    const float Lower=FMath::SmoothStep(.68f,1.f,Slide);
    SampleBoard->SetRelativeLocation(FVector(58*(1-Travel),-28,30));
    auto* Organ=Field[Organs+Selected].Get();
    const auto Box=Organ->GetStaticMesh()->GetBounds();
    const float Pick=FMath::SmoothStep(0.f,1.f,Pickup);
    if(Slide>=1) InspectPose=FQuat::Identity;
    const FQuat Pose=FQuat::Slerp(FQuat::Identity,InspectPose,Pick*(1-Travel));
    const FVector Centre=FMath::Lerp(Box.Origin,FVector(0,-28,30.6+Box.BoxExtent.Z+7*(1-Lower)),double(Pick));
    Organ->SetRelativeLocationAndRotation(Centre-Pose.RotateVector(Box.Origin*Load->GetActorScale3D())/Load->GetActorScale3D(),Pose);
    CachedChoice=-2;
}

// Remember the cut relative to the projected organ centre so it follows the board on subsequent visits.
FVector2D AAutopsySimulatorCharacter::SampleSite() const
{
    FVector2D Point=FVector2D::ZeroVector;
    if (Selected<0) return Point;
    const auto& B=Field[Organs+Selected]->Bounds;
    CastChecked<APlayerController>(GetController())->ProjectWorldLocationToScreen(B.Origin,Point,true);
    int32 W,H;
    CastChecked<APlayerController>(GetController())->GetViewportSize(W,H);
    return Point+CutSites[Selected]*FMath::Min(W/1440.f,H/900.f);
}

void AAutopsySimulatorCharacter::SampleClick()
{
    if ((Selected>=0 && Pickup<1) || Slide!=(BoardOut?1.f:0.f)) return;
    const int32 I=PickOrgan(&StrokeLocal);
    if (Tool==3 && CanEquip(3))
    {
        int32 W,H;
        CastChecked<APlayerController>(GetController())->GetViewportSize(W,H);
        if ((Pointer-SampleSite()).Size()>FMath::Max(16.f,30.f*FMath::Min(W/1440.f,H/900.f))) return;
        Tissue|=1<<Selected;
        Inspected|=1<<Selected;
        PinchTime=.24f;
        return;
    }
    if (I<0) return;
    if (Tool==5 || (Tool==0 && CanEquip(0)))
    {
        if (Tool==5 && (Fluid & (1<<I))) return;
        Tracking=true;
        TargetOrgan=I;
        StrokeStart=StrokeEnd=Pointer;
        DrawTime=0;
        return;
    }
    if (Selected<0) { Selected=I; Pickup=0; }
    else if (!BoardOut) { Inspected|=1<<I; ResetSample(); Selected=-1; }
    RefreshField();
}

void AAutopsySimulatorCharacter::UpdateSample(float Dt,bool Down)
{
    auto* PC=CastChecked<APlayerController>(GetController());
    if (PC->WasInputKeyJustPressed(EKeys::RightMouseButton))
    {
        if (Tool>=0) { Tool=TargetOrgan=-1; Tracking=false; DrawTime=0; }
        else if (Slide>0) BoardOut=false;
        else { ResetSample(); Selected=-1; RefreshField(); }
        return;
    }
    if (Selected>=0 && Pickup<1)
    {
        Pickup=FMath::Min(1.f,Pickup+Dt*4.f);
        PositionSample();
        return;
    }
    const float Goal=BoardOut?1.f:0.f;
    if (Slide!=Goal)
    {
        Slide=FMath::Clamp(Slide+(BoardOut?1.f:-1.f)*Dt*1.6f,0.f,1.f);
        PositionSample();
        return;
    }
    FVector Contact;
    if (!Down || !Tracking || TargetOrgan<0 || PickOrgan(&Contact)!=TargetOrgan)
    {
        Tracking=false;
        TargetOrgan=-1;
        DrawTime=0;
        return;
    }
    const int32 Bit=1<<TargetOrgan;
    if (Tool==5)
    {
        DrawTime+=Dt;
        if (DrawTime<1.f) return;
        if(!(Fluid&Bit)){
            if(Books.Tubes<=0){ VanHint(TEXT("试管用完，请采购或做组织切片"));DrawTime=0;return; }
            --Books.Tubes;Books.Post(FString::Printf(TEXT("#%06d 消耗试管"),Records[-Cell-1].Serial),0);
        }
        Fluid|=Bit;
        Inspected|=Bit;
    }
    else if (Tool==0 && CanEquip(0))
    {
        int32 W,H;
        PC->GetViewportSize(W,H);
        const float S=FMath::Max(.01f,FMath::Min(W/1440.f,H/900.f));
        StrokeEnd=Pointer;
        if ((StrokeEnd-StrokeStart).Size()<32*S) return;
        CutAxes[Selected]=(StrokeEnd-StrokeStart).GetSafeNormal();
        CutSites[Selected]=FVector2D::ZeroVector;
        CutSites[Selected]=((StrokeStart+StrokeEnd)*.5-SampleSite())/S;
        FormSection(StrokeLocal,Contact);
        Sectioned|=Bit;
    }
    Tracking=false;
    TargetOrgan=Tool=-1;
    DrawTime=0;
}

FString AAutopsySimulatorCharacter::SamplePrompt() const
{
    if (Slide!=(BoardOut?1.f:0.f)) return BoardOut?TEXT("滑入切片板，放下器官…"):TEXT("拿起器官，收回切片板…");
    if (Tool==5) return TEXT("对准器官按住左键抽液    右键收起");
    if (Tool==0) return TEXT("在器官上按住左键划一小段");
    if (Tool==3) return PinchTime>0 ? TEXT("组织已采集") : TEXT("左键夹取切口处的组织");
    if (Selected<0) return TEXT("左键拿起器官    长按 Q 选针筒");
    if (!BoardOut) return TEXT("按住右键拖动旋转    左键记录放回    E 切片板");
    if (Tissue & (1<<Selected)) return TEXT("组织已装管    Q 针筒    E 收板");
    return (Sectioned & (1<<Selected))?TEXT("长按 Q 选取样钳    E 收板"):TEXT("长按 Q 选切开刀或针筒    E 收板");
}

FString AAutopsySimulatorCharacter::SampleStatus() const
{
    const int32 I=Selected>=0 ? Selected : TargetOrgan>=0 ? TargetOrgan : PickOrgan();
    if (I<0) return TEXT("↑ ↓  切换器官");
    return FString(Names[I])+((Tissue & (1<<I))?TEXT("    组织已采"):TEXT("    组织未采"))+
        ((Fluid & (1<<I))?TEXT("    液体已采"):TEXT("    液体未采"));
}

void AAutopsySimulatorCharacter::SetupSuction()
{
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Clinic/Patients/M_Sheet.M_Sheet"));
    auto Add=[&](UStaticMesh* ShapeAsset,FVector P,FVector Size,FLinearColor Color)
    {
        auto* Part=NewObject<UStaticMeshComponent>(Load.Get());
        Part->SetupAttachment(Load->GetRootComponent());
        Part->SetStaticMesh(ShapeAsset);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetRelativeLocation(P);
        Part->SetRelativeScale3D(Size/100.);
        if (auto* Mat=Part->CreateDynamicMaterialInstance(0,Surface))
            Mat->SetVectorParameterValue(TEXT("Tint"),Color);
        Part->RegisterComponent();
        return Part;
    };
    const FLinearColor Wine(.29f,.034f,.029f), Steel(.34f,.43f,.43f), Rubber(.018f,.04f,.05f);
    // Rail-mounted pump with an exposed collection gauge.
    Add(Cube,{32,-28,1},{15,28,3},Rubber);
    Add(Cube,{37,-28,9},{16,26,15},Steel);
    Add(Cube,{37,-33,16.6},{13,12,.6},Rubber);
    Add(Cylinder,{37,-33,17.3},{7,7,1.2},Steel);
    Add(Cube,{37,-33,18},{.55,5,.4},Rubber);
    Add(Cylinder,{37,-21,17},{10,10,1.5},Rubber);
    Add(Cylinder,{37,-21,21},{3,3,7},Steel);
    Add(Cylinder,{37,-21,25},{10,10,1.5},Rubber);
    Tank=Add(Cylinder,{37,-21,18},{9,9,.1},Wine);
    for (int I=0;I<5;++I) Add(Cube,{31,-37+I*2.,17},{.5,1,.4},FLinearColor(.15f,.8f,.57f));
}

void AAutopsySimulatorCharacter::RefreshPools()
{
    DrawWater();
    const float Height=6*Collected();
    Tank->SetVisibility(Height>0);
    Tank->SetRelativeLocation(FVector(37,-21,17.75+Height*.5));
    Tank->SetRelativeScale3D(FVector(.09,.09,FMath::Max(.001f,Height/100)));
}

void AAutopsySimulatorCharacter::Aspirate(float Dt)
{
    const int32 I=PoolAtPointer();
    if (I<0) return;
    Pools[I]=FMath::Max(0.f,Pools[I]-Dt*.58f*(Books.Pump?1.55f:1.f));
    RefreshPools();
    if (!Wet())
    {
        Tool=-1;
        WaitRelease=true;
        RefreshField();
    }
}
