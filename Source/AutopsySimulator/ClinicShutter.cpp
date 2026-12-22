#include "ClinicShutter.h"
#include "Components/SceneComponent.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"

AClinicShutter::AClinicShutter()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Rail")));
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
}
void AClinicShutter::BeginPlay()
{
    Super::BeginPlay();
    TArray<AActor*> Parts;
    GetAttachedActors(Parts);
    for (AActor* Part : Parts)
        if (Part->ActorHasTag(TEXT("Curtain")))
            Slats.Add(TWeakObjectPtr<AActor>(Part),Part->GetActorLocation());
}
void AClinicShutter::Toggle()
{
    bOpening = !bOpening;
    SetActorTickEnabled(true);
}
void AClinicShutter::Tick(float Dt)
{
    Super::Tick(Dt);
    const FVector Base = GetActorLocation();
    if (!bOpening)
    {
        const FBox Opening(Base-FVector(131,15,0),Base+FVector(131,15,258));
        for (TActorIterator<AActor> It(GetWorld()); It; ++It)
            if ((It->IsA<APawn>() || It->ActorHasTag(TEXT("Transport"))) &&
                Opening.Intersect(It->GetComponentsBoundingBox(true)))
            {
                bOpening = true;
                break;
            }
    }
    const float Goal = bOpening ? 260.f : 0.f;
    Lift = FMath::FInterpConstantTo(Lift,Goal,Dt,99.f);
    for (const auto& Pair : Slats)
        if (AActor* Part = Pair.Key.Get())
        {
            FVector P = Pair.Value;
            P.Z = FMath::Min(P.Z+Lift,Base.Z+271.);
            Part->SetActorLocation(P);
        }
    if (Lift == Goal) SetActorTickEnabled(false);
}
