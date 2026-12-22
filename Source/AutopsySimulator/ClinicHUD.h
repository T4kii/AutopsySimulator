#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "GameFramework/SaveGame.h"
#include "ClinicBusiness.h"
#include "ClinicHUD.generated.h"

UCLASS()
class UClinicSave : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY() FNightBooks Books;
    UPROPERTY() int32 Version=0;
    UPROPERTY() int32 TubePacks=0;
    UPROPERTY() int32 ReagentPacks=0;
    UPROPERTY() int32 Seed=0;
    UPROPERTY() int32 Cell=0;
    UPROPERTY() int32 Done=0;
    UPROPERTY() int64 Stamp=0;
    UPROPERTY() TArray<int32> Files;
    UPROPERTY() FTransform Player;
    UPROPERTY() FTransform Bed;
    UPROPERTY() FRotator View=FRotator::ZeroRotator;
    UPROPERTY() bool Van=false;
    UPROPERTY() bool Clear=false;
    UPROPERTY() int32 Inspected=0;
    UPROPERTY() int32 Tissue=0;
    UPROPERTY() int32 Fluid=0;
    UPROPERTY() int32 Batch=0;
    UPROPERTY() int32 Step=0;
    UPROPERTY() bool Exam=false;
    UPROPERTY() bool Lab=false;
    UPROPERTY() bool Demo=true;
    UPROPERTY() float Pull=0;
    UPROPERTY() double ExitTime=0;
    UPROPERTY() TArray<FVector> Cloth;
    UPROPERTY() TArray<FVector> Previous;
    UPROPERTY() FTransform Bundle;
    UPROPERTY() float Motion=0;
    UPROPERTY() int32 Pick=-1;
    UPROPERTY() int32 Instrument=-1;
    UPROPERTY() bool Board=false;
    UPROPERTY() float Tray=0;
    UPROPERTY() float Held=0;
    UPROPERTY() FQuat InspectPose=FQuat::Identity;
    UPROPERTY() int32 Sections=0;
    UPROPERTY() TArray<FVector> Edges;
    UPROPERTY() TArray<FVector2D> Sites;
    UPROPERTY() float Remain=0;
    UPROPERTY() FVector Progress=FVector::ZeroVector;
    UPROPERTY() FVector Levels=FVector::OneVector;
};

UCLASS()
class AClinicHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    bool MenuInput(FKey Key,EInputEvent Event);
    void Archive();
private:
    enum EPage { Play, Home, Opening, Pause, LoadList, SaveList, Settings, Display, Help, Confirm, Summary, Travel, Desktop, Supplies, Finance, IntakePC, AnalysisPC };
    UPROPERTY() TObjectPtr<class UTexture2D> Dial;
    UPROPERTY() TObjectPtr<class UTexture2D> DialOn;
    UPROPERTY() TObjectPtr<class UTexture2D> Folio;
    UPROPERTY() TObjectPtr<class UTexture2D> ScriptFace;
    EPage Page=Home,Parent=Home,Origin=Home;
    UPROPERTY() TObjectPtr<class UTexture2D> Art;
    UPROPERTY() TObjectPtr<class UTexture2D> Cover;
    UPROPERTY() TObjectPtr<class AAutopsySimulatorCharacter> User;
    UPROPERTY() TArray<TObjectPtr<UClinicSave>> Slots;
    TArray<int32> Order;
    bool AtComputer() const;
    int32 WindowTab=0,ScrollLine=0; bool Scored=false;
    int32 Active=-1,Index=0,Offset=0,Pending=-1;
    int32 Pref[5]={85,100,1,90,100};
    bool Erase=false,Initialized=false;
    FString Notice;
    FVector2D LastMouse=FVector2D(-1,-1);
    FKey Action;
    double Since=0;
    UPROPERTY() TObjectPtr<class UTexture2D> Ledger;
    void PrintInk(const FString& Str,float L,float T,float Size,FLinearColor C,float Limit,bool Centered,float S);
    void Scan();
    bool Save(int32 Slot);
    bool Restore(UClinicSave* Data);
    bool Menu();
    void Change(EPage Next);
    void ApplyPrefs(bool Write);
    void Run(int32 Slot);
    int EmptySlot() const;
};

