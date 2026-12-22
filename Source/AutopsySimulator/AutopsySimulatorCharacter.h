// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "ClinicBusiness.h"
#include "AutopsySimulatorCharacter.generated.h"

class UInputComponent;
class USkeletalMeshComponent;
class UCameraComponent;
class UInputAction;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  A basic first person character
 */
UCLASS(abstract)
class AAutopsySimulatorCharacter : public ACharacter
{
	GENERATED_BODY()

    float StridePhase = 0.f;
    float BobWeight = 0.f;
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;
    friend class AClinicHUD;
    struct FRecord
    {
        FString Label;
        int32 Serial=0, Age=0;
        bool Female=false;
        int32 Answer=0, Choice=0, Options[3]={};
        bool Filed=false;
        int32 Tests=0,Flags=0,Toxic=0;
    };
    FRecord Records[8];
    FNightBooks Books;
    FTransform VanOrigin;
    void AssignOrder(int I);
    bool Dispatch(int I);
    bool Roster=false, Report=false;
    FString Receipt;
    double ReceiptUntil=0;
    void StartCases();
    int32 CaseSeed=0; float LookFactor=1,WalkFov=90,LightBias=0; bool Hints=true;
    void LoadBundle(int32 Slot);
    bool RevealPatient();
    TWeakObjectPtr<UStaticMeshComponent> PatientBody;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Field;
    bool AutoLift=false, InLab=false, LabDrag=false;
    enum EBatchStep { Choose, Loading, Loaded, Pressing, Running, Ready, Results };
    int32 Batch=0, LabStep=Choose, FileIndex=0;
    bool ShowTests=false;
    float LabHeight=900;
    float LabScale=1, LabTouch=0;
    bool LabDemo=true;
    int LesionMask() const;
    FString FindingFor(int File) const;
    void PaintOrgan(int Index,FVector A,FVector B,bool CutFace);
    float LabUntil=0, LabMotion=0;
    FVector LabGrip=FVector::ZeroVector;
    FVector2D LabFrom{}, LabTo{};
    TWeakObjectPtr<UStaticMeshComponent> LabParts[8];
    bool NearLab() const;
    bool ToggleLab();
    void LabClick();
    FVector2D LabCard(int I) const;
    void ToggleTests();
    void UpdateLab(float Dt);
    FString SampleName(int Index) const;
    bool Examining=false, Lifted=false;
    float Cut=0, Spread=0, Lift=0;
    float CutZoom=0;
    FVector2D BladeAnchor=FVector2D::ZeroVector;
    int32 Tool=-1;
    bool Tracking=false, CursorReady=false;
    FVector2D Pointer=FVector2D::ZeroVector;
    int32 Phase() const { return Cut<1 ? 0 : Spread<1 ? 1 : Lifted ? 3 : 2; }
    float Progress() const { return Cut<1 ? Cut : Spread<1 ? Spread : Lift; }
    FVector2D Guide(float T) const;
    float WheelHold=0;
    bool WheelOpen() const { return WheelHold>=.23f; }
    int32 WheelSector() const;
    int32 PickOrgan(FVector* LocalPoint=nullptr) const;
    void PrepareHands();
    void FlexHand(int I,int Pose,float Dt,bool Pressed);
    TWeakObjectPtr<class UProceduralMeshComponent> Flexible[2];
    TArray<FVector> HandPoints[2],HandNormals[2];
    float Flex[2][5]{};
    int32 BindPose[2]={-1,-1};
    UPROPERTY(Transient)
    TObjectPtr<UStaticMesh> Equipment[6];
    void UpdateHands(float Dt);
    void FormSection(FVector A,FVector B);
    FVector StrokeLocal;
    mutable FVector CachedEye=FVector::ZeroVector, CachedRay=FVector::ZeroVector;
    mutable int32 CachedChoice=-2, CachedHit=-1;
    float Pickup=0, PinchTime=0;
    UPROPERTY(Transient)
    TObjectPtr<UStaticMesh> Poses[6];
    TWeakObjectPtr<UStaticMeshComponent> Hands[2], Sleeves[2], Instruments[4];
    TWeakObjectPtr<class UProceduralMeshComponent> Sections[10];
    bool ReadyToFile() const { return Lifted && !Wet() && Inspected==1023; }
    int32 Selected=-1, Inspected=0;
    TWeakObjectPtr<UStaticMeshComponent> SampleBoard;
    FQuat InspectPose=FQuat::Identity;
    float InspectHold=0;
    bool InspectDrag=false;
    bool InspectInput(float Dt,float DX,float DY,bool Pressed,bool Held,bool Released);
    bool BoardOut=false;
    float Slide=0, DrawTime=0;
    int32 Tissue=0, Fluid=0, Sectioned=0, TargetOrgan=-1;
    FVector2D StrokeStart, StrokeEnd;
    FVector SectionEdges[20]{};
    FVector2D CutSites[10]{}, CutAxes[10]{};
    bool CanEquip(int32 Index) const;
    float Pools[3]={1,1,1};
    TWeakObjectPtr<UStaticMeshComponent> Tank;
    TWeakObjectPtr<class UProceduralMeshComponent> SkinSurface,Water;
    TArray<FVector> SkinRest,SkinNormal;
    void BuildSurface();
    void MoveSurface();
    void DrawWater();
    bool Wet() const { return Spread>=1 && (Pools[0]+Pools[1]+Pools[2])>0; }
    float Collected() const { return 1.f-(Pools[0]+Pools[1]+Pools[2])/3.f; }
    void SetupSuction();
    void RefreshPools();
    int32 PoolAtPointer() const;
    void Aspirate(float Dt);
    void SlideBoard();
    void PositionSample();
    void ResetSample();
    void SampleClick();
    void UpdateSample(float Dt, bool Down);
    FVector2D SampleSite() const;
    FString SamplePrompt() const;
    FString SampleStatus() const;
    void ToggleExam();
    void PrepareField();
    struct FLink { int32 A,B; double Rest; };
    TArray<FLink> Springs;
    TArray<FVector> Nodes,LastNodes;
    TArray<int32> Faces;
    TArray<FColor> ClothColors;
    TWeakObjectPtr<class UProceduralMeshComponent> Sheet;
    float Pull=0, Overhead=0, Closeup=0;
    double Accum=0, SleepTime=0;
    bool SheetClear=false, WaitRelease=false;
    void StartSheet();
    void DrawSheet(bool First);
    void UpdateSheet(float Dt);
    void RefreshField();
    void ExamClick();
    void CycleOrgan(int32 Step);
    void UpdateExam(float Dt);
    FString ExamPrompt() const;
    void ToggleRoster();
    void ReadReport();
    void NextChoice();
    void PrevChoice();
    void FileReport();
    bool AtTable() const;
    void UseClinic();
    UPROPERTY() TArray<TObjectPtr<class USoundWave>> ClinicSounds;
    bool RainStarted=false;
    float ThunderDelay=9, StepDistance=74, StepDelay=0;
    int LastFoot[2]={-1,-1};
    double DoorCooldown[2]={};
    void LoadClinicAudio();
    void TickClinicAudio(float Dt);
    virtual void Tick(float Dt) override;
    TWeakObjectPtr<AActor> Cart;
    TWeakObjectPtr<AActor> Load;
    TWeakObjectPtr<AActor> VanLeft, VanRight, VanCase;
    bool VanOpen=false;
    float DoorAngle=0, TransferTime=-1;
    FVector TransferFrom=FVector::ZeroVector;
    // Mattress surface at 82 cm, transport pivot at 54 cm. Centre between the two end rails.
    FVector MattressCentre() const
    {
        return Cart->GetActorLocation()+Cart->GetActorForwardVector()*8.0+FVector(0,0,28.2);
    }
    void FindVan();
    bool UseVan(AActor* Target);
    void UpdateVan(float Dt);
    void VanHint(const FString& Text) { Receipt=Text; ReceiptUntil=GetWorld()->GetTimeSeconds()+3; }
    bool Pushing=false;
    int32 Cell=0;
    float EndSign=1.f;
public:
    void ClinicDoorSound(FVector Point,bool Closing);
    AActor* GetTransport() const { return Cart.Get(); }
private:

	/** Pawn mesh: first person view (arms; seen only by self) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* FirstPersonMesh;

	/** First person camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FirstPersonCameraComponent;

protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	class UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	class UInputAction* MouseLookAction;
	
public:
	AAutopsySimulatorCharacter();

protected:

	/** Called from Input Actions for movement input */
	void MoveInput(const FInputActionValue& Value);

	/** Called from Input Actions for looking input */
	void LookInput(const FInputActionValue& Value);

	/** Handles aim inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoAim(float Yaw, float Pitch);

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles jump start inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump end inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

protected:

	/** Set up input action bindings */
	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;
	

public:

	/** Returns the first person mesh **/
	USkeletalMeshComponent* GetFirstPersonMesh() const { return FirstPersonMesh; }

	/** Returns first person camera component **/
	UCameraComponent* GetFirstPersonCameraComponent() const { return FirstPersonCameraComponent; }

};




