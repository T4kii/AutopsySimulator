#pragma once
#include "CoreMinimal.h"
#include "ClinicBusiness.generated.h"

USTRUCT()
struct FNightOrder
{
    GENERATED_BODY()
    UPROPERTY() int32 Serial=0;
    UPROPERTY() int32 Kind=-1;
    UPROPERTY() int32 Fee=180;
    UPROPERTY() int32 Prior=-1;
    FString Description() const;
    FString Goal() const;
};

USTRUCT()
struct FNightBooks
{
    GENERATED_BODY()
    UPROPERTY() int32 Funds=1000;
    UPROPERTY() int32 Opening=1000;
    UPROPERTY() int32 Day=1;
    UPROPERTY() int32 Minutes=0;
    UPROPERTY() int32 Reputation=0;
    UPROPERTY() int32 Income=0;
    UPROPERTY() int32 LabCost=0;
    UPROPERTY() int32 Completed=0;
    UPROPERTY() int32 Correct=0;
    UPROPERTY() int32 Delta=0;
    UPROPERTY() int32 Tubes=8;
    UPROPERTY() int32 Reagents=6;
    UPROPERTY() bool Fast=false;
    UPROPERTY() bool Pump=false;
    UPROPERTY() int32 Next=0;
    UPROPERTY() int32 Pending=1;
    UPROPERTY() TArray<FNightOrder> Offers;
    UPROPERTY() TArray<FNightOrder> Slots;
    UPROPERTY() TArray<FString> Journal;
    UPROPERTY() TArray<FString> History;
    UPROPERTY() TArray<int32> Draft;
    int Stars() const {return 1+(Reputation>=3)+(Reputation>=9)+(Reputation>=18)+(Reputation>=30);}
    int Overtime() const {return FMath::Max(0,Minutes-300)/30*50;}
    FString Time() const {return FString::Printf(TEXT("%02d:%02d"),(22+Minutes/60)%24,Minutes%60);}
    FString Rank() const;
    void Init(int First);
    void Roll(int Index);
    void Post(FString Item,int Amount,int Elapsed=0);
    FString Buy(int I);
    FString Test(int Batch,int Serial);
    int Settle(int Slot,int Tissue,int Fluid,int Tested,bool Match);
    void Close();
};
