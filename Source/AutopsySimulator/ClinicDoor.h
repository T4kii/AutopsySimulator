#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ClinicDoor.generated.h"

UCLASS()
class AClinicDoor : public AActor
{
    GENERATED_BODY()
public:
    AClinicDoor();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    UPROPERTY(EditAnywhere) float LeafWidth = 90;
private:
    FTransform Closed;
    float Side = 0, Angle = 0, Hold = 0;
};
