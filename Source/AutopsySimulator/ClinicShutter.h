#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ClinicShutter.generated.h"

UCLASS()
class AClinicShutter : public AActor
{
    GENERATED_BODY()
public:
    AClinicShutter();
    void Toggle();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
private:
    TMap<TWeakObjectPtr<AActor>,FVector> Slats;
    bool bOpening = false;
    float Lift = 0;
};
