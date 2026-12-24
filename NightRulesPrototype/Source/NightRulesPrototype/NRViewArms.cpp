#include "NRGame.h"
#include "Engine/World.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"

// The imported grip origins lie on the cylinders' axes, in centimetres.
// Moving these around a shared frame prevents finger slip during the stride.
void ANRPlayer::CreateViewArms()
{
    Camera->SetEnableFirstPersonScale(true);
    Camera->SetFirstPersonScale(.67f);
    RightGrip=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TorchHand"));
    LeftGrip=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LoadingHand"));
    ViewCell=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LoadingCell"));
    RightGrip->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/PrototypeAssets/Protagonist/SM_GripRight.SM_GripRight")));
    LeftGrip->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/PrototypeAssets/Protagonist/SM_GripLeft.SM_GripLeft")));
    ViewCell->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/PrototypeAssets/CoreProps/SM_CP_Cartridge.SM_CP_Cartridge")));
    for(auto* Part:{FlashlightVisual,RightGrip,LeftGrip,ViewCell})
    {
        if(Part!=FlashlightVisual) Part->SetupAttachment(FlashlightVisual);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCastShadow(false);
        Part->SetHiddenInSceneCapture(true);
        Part->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
    }
    RightGrip->SetRelativeLocation(FVector(-2.9,0,3.75));
    FlashlightVisual->SetRelativeLocationAndRotation(FVector(35,14,-15),FRotator(0,-7,-13));
    LeftGrip->SetVisibility(false);
    ViewCell->SetVisibility(false);
}

void ANRPlayer::TickViewArms(float D)
{
    const bool Visible=FlashlightVisual->IsVisible();
    RightGrip->SetVisibility(Visible);
    if(!CanMove()) ReloadTime=-1.f;
    const float Previous=ReloadTime;
    if(ReloadTime>=0) ReloadTime+=D;
    constexpr float Seat=1.07f;
    if(Previous>=0 && Previous<Seat && ReloadTime>=Seat)
    {
        if(Cartridges>0 && UVRemaining<=0) FinishReload();
        else ReloadTime=-1.f;
    }
    if(ReloadTime>=1.78f) ReloadTime=-1.f;
    const float T=ReloadTime;
    auto Ease=[T](float A,float B){return FMath::SmoothStep(A,B,T);};
    const float Raise=Ease(0,.52f)-Ease(1.26f,1.78f);
    const float SeatKick=Ease(.96f,Seat)-Ease(Seat,1.22f);
    const float Speed=GetCharacterMovement()->IsMovingOnGround()?GetVelocity().Size2D():0;
    const float Pace=FMath::Clamp(Speed/(bIsCrouched?110.f:220.f),0.f,1.f);
    ArmWeight=FMath::FInterpTo(ArmWeight,Pace,D,9.f);
    ArmRun=FMath::FInterpTo(ArmRun,FMath::GetMappedRangeValueClamped(FVector2D(220,350),FVector2D(0,1),Speed),D,7.f);
    // One left/right cycle per two footfalls. Blend amplitudes without restarting phase.
    const float Interval=bIsCrouched?.8f:FMath::Lerp(.55f,.35f,ArmRun);
    ArmPhase=FMath::Fmod(ArmPhase+D*PI/Interval,2.f*PI);
    ArmBreath=FMath::Fmod(ArmBreath+D*1.65f,2.f*PI);
    const float Weight=ArmWeight*(bIsCrouched?.46f:1.f)*(1-.87f*Raise);
    const float Sway=Weight*FMath::Sin(ArmPhase);
    const float Lift=Weight*FMath::Sin(2*ArmPhase-.6f);
    const float Swing=Weight*FMath::Cos(ArmPhase-.36f);
    const float Run=ArmRun*(1-Raise);
    const FVector Offset(Swing*(.55f+1.9f*Run)+.53f*SeatKick,Sway*(.72f+1.1f*Run),Lift*(.44f+.66f*Run)+.13f*FMath::Sin(ArmBreath));
    const FVector Base=FMath::Lerp(FVector(35,14,-15),FVector(39,7,-9.6),Raise);
    const FRotator Angles(.9f*Lift+Swing*Run*4-Run*3-1.8f*SeatKick,-7+57*Raise+Sway*(1+3*Run),-13+13*Raise+Swing*(1.6f+Run*4));
    const auto* Game=GetWorld()->GetAuthGameMode<ANRGameMode>();
    const float Lower=Game?Game->HandLower:0;
    FlashlightVisual->SetRelativeLocationAndRotation(Base+Offset+FVector(0,4,-16)*Lower,Angles+FRotator(-17*Lower,0,0));
    // Keep the beam near the aiming dot during locomotion. Dip it during loading.
    Lamp->SetRelativeRotation(FRotator(-12*Raise+.55f*Lift,5*Raise+.65f*Sway,0));
    LeftGrip->SetVisibility(Visible && T>.23f && T<1.53f);
    ViewCell->SetVisibility(Visible && T>.23f && T<Seat);
    if(T<0) return;
    const float Reach=Ease(.23f,.81f), Push=Ease(.82f,Seat), Return=Ease(1.09f,1.53f);
    const FVector Axis(-19+6.65f*Push,-12*(1-Reach),3.75-32*(1-Reach));
    const FRotator Twist(-16*(1-Reach),-11*(1-Reach),-24*Push);
    ViewCell->SetRelativeLocationAndRotation(Axis+Twist.RotateVector(FVector(0,0,-2)),Twist);
    LeftGrip->SetRelativeLocationAndRotation(Axis+FVector(-3.7*Push-4*Return,-10*Return,-30*Return),Twist+FRotator(-25*Return,-15*Return,0));
}

