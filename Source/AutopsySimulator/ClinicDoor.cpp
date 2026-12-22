#include "ClinicDoor.h"
#include "AutopsySimulatorCharacter.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

AClinicDoor::AClinicDoor()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Hinge")));
    PrimaryActorTick.bCanEverTick = true;
}
void AClinicDoor::BeginPlay()
{
    Super::BeginPlay();
    Closed = GetActorTransform();
}
void AClinicDoor::Tick(float Dt)
{
    Super::Tick(Dt);
    APawn* P = UGameplayStatics::GetPlayerPawn(this,0);
    if (!P) return;
    FVector V = Closed.InverseTransformPosition(P->GetActorLocation());
    if (auto* User=Cast<AAutopsySimulatorCharacter>(P))
        if (AActor* Bed=User->GetTransport())
            for (double D : {-98.,0.,98.})
            {
                const FVector Q=Closed.InverseTransformPosition(Bed->GetActorLocation()+Bed->GetActorForwardVector()*D);
                if (Q.Y > -12 && Q.Y < LeafWidth+43 && FMath::Abs(Q.X)<FMath::Abs(V.X)) V=Q;
            }
    const double Radius = V.Size2D();
    const double Gap = FMath::Abs(V.X);
    const bool Near = Gap < 115 && V.Y > -12 && V.Y < LeafWidth + 43;
    if (Near && Side == 0) Side = V.X > 0 ? 1 : -1;
    float Target = 0;
    if (Side != 0)
    {
        if (Near && Side*V.X >= 0)
        {
            const float Depth = FMath::Clamp(float((115-Gap)/87),0.f,1.f);
            Target = 93.f*Depth*Depth*(3-2*Depth);
            Hold = .38f;
        }
        else if ((Radius < LeafWidth+50 && V.Y > -42 && Side*V.X < 0) || Hold > 0)
        {
            Hold -= Dt;
            Target = Near ? 93.f : Angle;
        }
    }
    const float Before=Angle;
    Angle = FMath::FInterpTo(Angle,Target,Dt,Target>Angle ? 14.f : 3.6f);
    if (Angle < .05f && Target == 0) { Angle=0; Side=0; }
    if ((Before<6 && Angle>=6) || (Before>1 && Angle<=1 && Target==0))
        if(auto* Listener=Cast<AAutopsySimulatorCharacter>(P))
            Listener->ClinicDoorSound(Closed.TransformPosition(FVector(0,LeafWidth*.65,95)),Angle<=1);
    if (Angle != 0 || GetActorQuat().AngularDistance(Closed.GetRotation()) > 0.00001)
        SetActorRotation(Closed.GetRotation()*FQuat(FVector::UpVector,FMath::DegreesToRadians(Side*Angle)));
}

