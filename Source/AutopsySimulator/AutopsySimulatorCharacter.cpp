// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "AutopsySimulatorCharacter.h"
#include "Engine/SpotLight.h"
#include "ClinicShutter.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EngineUtils.h"
#include "Components/LightComponent.h"
#include "GameFramework/PlayerController.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "AutopsySimulator.h"

AAutopsySimulatorCharacter::AAutopsySimulatorCharacter()
{
	// Set size for collision capsule
	PrimaryActorTick.bCanEverTick=true;
    GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);
	
	// Create the first person mesh that will be viewed only by this character's owner
	FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("First Person Mesh"));

	FirstPersonMesh->SetupAttachment(GetMesh());
	FirstPersonMesh->SetOnlyOwnerSee(true);
	FirstPersonMesh->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	FirstPersonMesh->SetCollisionProfileName(FName("NoCollision"));

	// Create the Camera Component	
	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("First Person Camera"));
	FirstPersonCameraComponent->SetupAttachment(FirstPersonMesh, FName("head"));
	FirstPersonCameraComponent->SetRelativeLocationAndRotation(FVector(-2.8f, 5.89f, 0.0f), FRotator(0.0f, 90.0f, -90.0f));
	FirstPersonCameraComponent->bUsePawnControlRotation = true;
	FirstPersonCameraComponent->bEnableFirstPersonFieldOfView = true;
	FirstPersonCameraComponent->bEnableFirstPersonScale = true;
	FirstPersonCameraComponent->FirstPersonFieldOfView = 70.0f;
	FirstPersonCameraComponent->FirstPersonScale = 0.6f;

	// configure the character comps
	GetMesh()->SetOwnerNoSee(true);
	GetMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;

	GetCapsuleComponent()->SetCapsuleSize(34.0f, 96.0f);

	// Configure character movement
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
	GetCharacterMovement()->AirControl = 0.5f;
}

void AAutopsySimulatorCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{	
	// Set up action bindings
    StartCases();
    FindVan();
    LoadClinicAudio();
    PlayerInputComponent->BindKey(EKeys::F,IE_Pressed,this,&AAutopsySimulatorCharacter::ToggleExam);
    PlayerInputComponent->BindKey(EKeys::LeftMouseButton,IE_Pressed,this,&AAutopsySimulatorCharacter::ExamClick);
    PlayerInputComponent->BindKey(EKeys::G,IE_Pressed,this,&AAutopsySimulatorCharacter::ToggleRoster);
    PlayerInputComponent->BindKey(EKeys::R,IE_Pressed,this,&AAutopsySimulatorCharacter::ToggleTests);
    PlayerInputComponent->BindKey(EKeys::Tab,IE_Pressed,this,&AAutopsySimulatorCharacter::ReadReport);
    PlayerInputComponent->BindKey(EKeys::Up,IE_Pressed,this,&AAutopsySimulatorCharacter::PrevChoice);
    PlayerInputComponent->BindKey(EKeys::Down,IE_Pressed,this,&AAutopsySimulatorCharacter::NextChoice);
    PlayerInputComponent->BindKey(EKeys::Enter,IE_Pressed,this,&AAutopsySimulatorCharacter::FileReport);
    PlayerInputComponent->BindKey(EKeys::E, IE_Pressed, this, &AAutopsySimulatorCharacter::UseClinic);
    if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AAutopsySimulatorCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AAutopsySimulatorCharacter::DoJumpEnd);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AAutopsySimulatorCharacter::MoveInput);

		// Looking/Aiming
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AAutopsySimulatorCharacter::LookInput);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AAutopsySimulatorCharacter::LookInput);
	}
	else
	{
		UE_LOG(LogAutopsySimulator, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}


void AAutopsySimulatorCharacter::MoveInput(const FInputActionValue& Value)
{
	// get the Vector2D move axis
	FVector2D MovementVector = Value.Get<FVector2D>();

	// pass the axis values to the move input
	DoMove(MovementVector.X, MovementVector.Y);

}

void AAutopsySimulatorCharacter::LookInput(const FInputActionValue& Value)
{
	// get the Vector2D look axis
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// pass the axis values to the aim input
	DoAim(LookAxisVector.X, LookAxisVector.Y);

}

void AAutopsySimulatorCharacter::DoAim(float Yaw, float Pitch)
{
    if (Examining || InLab) return;
	if (GetController())
	{
		// pass the rotation inputs
		AddControllerYawInput(Yaw*LookFactor);
		AddControllerPitchInput(Pitch*LookFactor);
	}
}

void AAutopsySimulatorCharacter::DoMove(float Right, float Forward)
{
    if (Examining || InLab) return;
	if (GetController())
	{
		// pass the move inputs
		AddMovementInput(GetActorRightVector(), Right);
		AddMovementInput(GetActorForwardVector(), Forward);
	}
}

void AAutopsySimulatorCharacter::DoJumpStart()
{
    if (Examining || InLab) return;
	// pass Jump to the character
	Jump();
}

void AAutopsySimulatorCharacter::DoJumpEnd()
{
	// pass StopJumping to the character
	StopJumping();
}

void AAutopsySimulatorCharacter::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
    Super::CalcCamera(DeltaTime, OutResult);
    if (!Examining && !InLab) OutResult.FOV=WalkFov;
    if (LightBias!=0) {
        OutResult.PostProcessBlendWeight=1;
        OutResult.PostProcessSettings.bOverride_AutoExposureBias=true;
        OutResult.PostProcessSettings.AutoExposureBias=LightBias;
    }
    if (InLab)
    {
        OutResult.PostProcessBlendWeight=1;
        OutResult.PostProcessSettings.bOverride_MotionBlurAmount=true;
        OutResult.PostProcessSettings.MotionBlurAmount=0;
        OutResult.Location=FVector(-317,-153,245);
        OutResult.Rotation=FRotator(-90,0,0);
        int W,H;
        CastChecked<APlayerController>(GetController())->GetViewportSize(W,H);
        const double Framing=FMath::Max(1.,double(W)/FMath::Max(1,H)/1.6);
        const double Angle=100.;
        OutResult.FOV=FMath::RadiansToDegrees(2.*FMath::Atan(Framing*FMath::Tan(FMath::DegreesToRadians(Angle*.5))));
        return;
    }
    if (Examining && Load.IsValid())
    {
        const auto T=Load->GetActorTransform();
        const float Blend=FMath::SmoothStep(0.f,1.f,Overhead);
        const float Zoom=FMath::SmoothStep(0.f,1.f,Closeup);
        int32 Width=0,Height=0;
        if (auto* OwnerPC=Cast<APlayerController>(GetController())) OwnerPC->GetViewportSize(Width,Height);
        const double Aspect=Height>0 ? double(Width)/Height : 1.78;
        const double Distance=FMath::Min(198.,24.+101.*Aspect);
        const float Wide=FMath::RadiansToDegrees(2.f*FMath::Atan(float(101.*Aspect/(Distance-24.))));
        const float Detail=FMath::SmoothStep(0.f,1.f,CutZoom);
        // Keep a little of the remaining path visible ahead of the tip.
        const double FocusY=-28.+Detail*(3.5+.82*(-19.+38.*Cut));
        const bool Hem=Nodes.Num()>11 && Zoom<1;
        const FVector Start=Hem ? FVector(0,FMath::Min(63.,Nodes[11].Y)+7,82) : FVector(0,0,Distance);
        const FVector Focus=FMath::Lerp(Start,FVector(0,FocusY,Selected<0?118:82),Zoom);
        OutResult.Location=FMath::Lerp(OutResult.Location,T.TransformPosition(Focus),Blend);
        const FRotator Aim(-90,-90,0);
        OutResult.Rotation+= (Aim-OutResult.Rotation).GetNormalized()*Blend;
        OutResult.FOV=FMath::Lerp(OutResult.FOV,FMath::Lerp(Hem?66.f:Wide,Selected<0?70.f-21.f*Detail:62.f,Zoom),Blend);
        OutResult.PostProcessBlendWeight=1;
        auto& PP=OutResult.PostProcessSettings;
        PP.bOverride_MotionBlurAmount=true;
        PP.MotionBlurAmount=0;
        PP.bOverride_AutoExposureBias=true;
        PP.AutoExposureBias=-.85f;
        return;
    }
    const APlayerController* PC = Cast<APlayerController>(GetController());
    if (!PC) return;
    auto* Movement = GetCharacterMovement();
    Movement->MaxWalkSpeed = Pushing ? 145.f : PC->IsInputKeyDown(EKeys::LeftShift) ? 455.f : 235.f;
    const float Speed = Movement->IsMovingOnGround() ? GetVelocity().Size2D() : 0.f;
    BobWeight = FMath::FInterpTo(BobWeight, FMath::Min(Speed/235.f, 1.25f), DeltaTime, 9.f);
    StridePhase = FMath::Fmod(StridePhase + Speed*DeltaTime*0.021f, 2.f*PI);
    const FVector Right = FRotationMatrix(FRotator(0,OutResult.Rotation.Yaw,0)).GetUnitAxis(EAxis::Y);
    OutResult.Location += 0.45f*BobWeight*(Right*FMath::Sin(StridePhase) - FVector::UpVector*1.8f*FMath::Cos(2.f*StridePhase));
}

#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/Engine.h"

static void ClinicHint(const FString& Message)
{
    if (GEngine) GEngine->AddOnScreenDebugMessage(312,2.5f,FColor::White,Message);
}

void AAutopsySimulatorCharacter::UseClinic()
{
    if (InLab || (!Examining && ToggleLab())) return;
    if (Examining) { SlideBoard(); return; }
    if (Report || Roster) { Report=Roster=false; return; }
    if (TransferTime>=0) return;
    if (Pushing) { Pushing=false; ClinicHint(TEXT("已停放推床")); return; }
    APlayerController* PC=Cast<APlayerController>(GetController());
    if (!PC) return;
    FVector Eye;
    FRotator Aim;
    PC->GetPlayerViewPoint(Eye,Aim);
    FHitResult Hit;
    if (!GetWorld()->LineTraceSingleByChannel(Hit,Eye,Eye+Aim.Vector()*445.,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))) return;
    AActor* Target=Hit.GetActor();
    // Allow reaching over the parked stretcher, without extending other interactions.
    if (!Target || (Hit.Distance>325.f && !Target->ActorHasTag(TEXT("VanTray")))) return;
    if (UseVan(Target)) return;
    if (Target->ActorHasTag(TEXT("ShutterSwitch")))
    {
        if (auto* Door=Cast<AClinicShutter>(Target->GetAttachParentActor())) Door->Toggle();
        return;
    }
    if (Target->ActorHasTag(TEXT("Transport")))
    {
        Cart=Target;
        const FVector Gap=Target->GetActorLocation()-GetActorLocation();
        if (Gap.Size2D()>205 || FMath::Abs(Gap.GetSafeNormal2D() | Target->GetActorForwardVector())<.82)
        { ClinicHint(TEXT("请站在推床任一端操作")); return; }
        EndSign=(Gap | Target->GetActorForwardVector())>0 ? 1.f : -1.f;
        Pushing=true;
        ClinicHint(TEXT("转动视角控制推床，E 停放"));
        return;
    }
    for (int32 Slot=1;Slot<=8;Slot++)
    {
        if (!Target->ActorHasTag(FName(*FString::Printf(TEXT("Cell%d"),Slot)))) continue;
        if (Slot==Books.Pending && VanCase.IsValid()) { VanHint(TEXT("该委托还在转运车内")); return; }
        if(Cell==Slot && Load.IsValid() && Cart.IsValid() && FVector::Dist2D(Cart->GetActorLocation(),Target->GetActorLocation())<=415)
        { Load->Destroy(); Load.Reset(); Cell=0; VanHint(TEXT("已放回原柜")); return; }
        if(Books.Minutes>=360){VanHint(TEXT("已停止开案，请到电脑日结"));return;}
        if (Records[Slot-1].Filed) { ClinicHint(TEXT("空柜，案件已归档")); return; }
        if (Cell) { ClinicHint(TEXT("当前转运尚未结束")); return; }
        if (!Cart.IsValid()) { for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It) if (It->ActorHasTag(TEXT("Transport"))) { Cart=*It; break; } }
        if (!Cart.IsValid() || FVector::Dist2D(Cart->GetActorLocation(),Target->GetActorLocation())>415)
        { ClinicHint(TEXT("请先将推床停在冷柜旁")); return; }
        LoadBundle(Slot);
        if (!Load.IsValid()) return;
        ClinicHint(FString::Printf(TEXT("C-%02d 已装车，送至解剖台"),Slot));
        return;
    }
    if (!Target->ActorHasTag(TEXT("ExamTable"))) return;
    if (Cell>0 && Load.IsValid() && Cart.IsValid())
    {
        if (FVector::Dist2D(Cart->GetActorLocation(),Target->GetActorLocation())>255)
        { ClinicHint(TEXT("请把推床停在解剖台旁")); return; }
        if (!RevealPatient()) { ClinicHint(TEXT("人物资源加载失败，转运袋已保留")); return; }
        Cell=-Cell;
        ReceiptUntil=0;
        ClinicHint(TEXT("转运完成"));
        return;
    }
    for (TActorIterator<ASpotLight> It(GetWorld()); It; ++It)
        if (It->ActorHasTag(TEXT("ExamLamp"))) It->GetLightComponent()->ToggleVisibility();
}

bool AAutopsySimulatorCharacter::RevealPatient()
{
    const auto& Rec=Records[Cell-1];
    FRandomStream Style(Rec.Serial);
    const TCHAR* Shape=Rec.Age<18 ? TEXT("Youth") : Rec.Age>=53 ? TEXT("Senior") :
        Style.RandRange(0,1) ? TEXT("Alt") : TEXT("Adult");
    const TCHAR* Hair[]={TEXT("short01"),TEXT("short02"),TEXT("short04"),TEXT("bob01"),TEXT("bob02")};
    const FString Parts[]={FString(Rec.Female?TEXT("WholeF"):TEXT("WholeM"))+Shape,TEXT("Wristband"),
        Hair[Style.RandRange(Rec.Female?1:0,Rec.Female?4:2)],TEXT("eyebrow001"),TEXT("eyelashes01")};
    UStaticMesh* Meshes[UE_ARRAY_COUNT(Parts)];
    for (int32 i=0;i<UE_ARRAY_COUNT(Parts);++i)
    {
        Meshes[i]=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Clinic/Patients/%s.%s"),*Parts[i],*Parts[i]));
        if (!Meshes[i]) return false;
    }
    auto* Patient=GetWorld()->SpawnActor<AStaticMeshActor>();
    if (!Patient) return false;
    Patient->SetActorEnableCollision(false);
    auto* BaseMesh=Patient->GetStaticMeshComponent();
    BaseMesh->SetMobility(EComponentMobility::Movable);
    Patient->SetActorLocation(FVector(0,0,90.55));
    const float Height=Rec.Age<18 ? .80f+.023f*(Rec.Age-10) : (Rec.Female?.94f:1.f)+Style.FRandRange(-.04f,.045f);
    Patient->SetActorScale3D(FVector(Height*Style.FRandRange(.93f,1.07f),Height,FMath::Sqrt(Height)));
    const float Tone=Style.FRandRange(.42f,.76f);
    const float Grey=FMath::Max(0,Rec.Age-45)*.023f;
    for (int32 i=0;i<UE_ARRAY_COUNT(Parts);++i)
    {
        auto* Part=i ? NewObject<UStaticMeshComponent>(Patient) : BaseMesh;
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetStaticMesh(Meshes[i]);
        if (i==0) PatientBody=Part;
        if (i)
        {
            Part->SetupAttachment(BaseMesh);
            Part->RegisterComponent();
        }
        if (i==0 || i==2)
            if (auto* Mat=Part->CreateDynamicMaterialInstance(0))
                Mat->SetVectorParameterValue(TEXT("Tint"),i==0 ? FLinearColor(Tone,Tone*.96f,Tone*.95f)
                    : FLinearColor(.29f+Grey,.25f+Grey,.23f+Grey));
    }
    Load->Destroy();
    Load=Patient;
    StartSheet();
    return true;
}

void AAutopsySimulatorCharacter::Tick(float Dt)
{
    Super::Tick(Dt);
    TickClinicAudio(Dt);
    UpdateVan(Dt);
    UpdateSheet(Dt);
    UpdateExam(Dt);
    UpdateLab(Dt);
    UpdateHands(Dt);
    if (Report && !AtTable()) Report=false;
    if (!Pushing || !Cart.IsValid()) return;
    AActor* Bed=Cart.Get();
    const FVector From=Bed->GetActorLocation();
    const FRotator Goal(0,GetControlRotation().Yaw+(EndSign<0 ? 180 : 0),0);
    const FRotator Turn=FMath::RInterpConstantTo(Bed->GetActorRotation(),Goal,Dt,105.f);
    FVector To=GetActorLocation()+Turn.Vector()*(155.*EndSign);
    To.Z=From.Z;
    if (FVector::Dist2D(GetActorLocation(),From)>224)
    { Pushing=false; ClinicHint(TEXT("已松开推床")); return; }
    To=FMath::VInterpConstantTo(From,To,Dt,340.f);
    FCollisionQueryParams Params(NAME_None,false,this);
    Params.AddIgnoredActor(Bed);
    const FCollisionShape Shape=FCollisionShape::MakeBox(FVector(99,38,46));
    if (!GetWorld()->SweepTestByChannel(From,To,Turn.Quaternion(),ECC_Visibility,Shape,Params))
        Bed->SetActorLocationAndRotation(To,Turn);
}




void AAutopsySimulatorCharacter::LoadBundle(int32 Slot)
{
        auto* BundleMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Clinic/Vehicle/TransferCover.TransferCover"));
        auto* Cloth=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Clinic/Surfaces/M_VanCanvas.M_VanCanvas"));
        if (!BundleMesh || !Cloth) return;
        auto* Bundle=GetWorld()->SpawnActor<AStaticMeshActor>();
        if (!Bundle) return;
        Bundle->SetActorEnableCollision(false);
        auto* Body=Bundle->GetStaticMeshComponent();
        Body->SetMobility(EComponentMobility::Movable);
        Body->SetStaticMesh(BundleMesh);
        Body->SetMaterial(0,Cloth);
        Body->SetMaterial(1,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Clinic/Surfaces/M_Rubber.M_Rubber")));
        Body->SetMaterial(2,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Clinic/Surfaces/M_Vitreous.M_Vitreous")));
        Body->SetAbsolute(false,false,true);
        Bundle->SetActorLocationAndRotation(MattressCentre()+FVector(0,0,13),FRotator(0,Cart->GetActorRotation().Yaw+90,0));
        Bundle->AttachToActor(Cart.Get(),FAttachmentTransformRules::KeepWorldTransform);
        Load=Bundle;
        Cell=Slot;
}
