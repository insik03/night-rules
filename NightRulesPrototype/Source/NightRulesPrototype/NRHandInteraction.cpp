#include "NRGame.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInterface.h"

namespace
{
constexpr float Contact=.29f;
const FVector Dock(-6.9,-3,11.4);
UStaticMeshComponent* Part(AActor* Actor,USceneComponent* Parent,UStaticMesh* Model)
{
    auto* M=NewObject<UStaticMeshComponent>(Actor);
    Actor->AddInstanceComponent(M);
    M->SetupAttachment(Parent);
    M->SetStaticMesh(Model);
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetGenerateOverlapEvents(false);
    M->SetCastShadow(false);
    M->RegisterComponent();
    return M;
}
void Span(UStaticMeshComponent* M,FVector A,FVector B,double Radius)
{
    FVector V=B-A;
    M->SetWorldLocationAndRotation((A+B)*.5,FRotationMatrix::MakeFromZ(V).ToQuat());
    M->SetWorldScale3D(FVector(Radius*.02,Radius*.02,(V.Size()+Radius*.45)*.01));
}
}

void ANRGameMode::InstallHandProps()
{
    auto* Cradle=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/PrototypeAssets/CoreProps/SM_O03Cradle.SM_O03Cradle"));
    auto* Receiver=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/PrototypeAssets/CoreProps/SM_O03Receiver.SM_O03Receiver"));
    auto* Tube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto* Rubber=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/PrototypeAssets/CoreProps/M_FP_Rubber.M_FP_Rubber"));
    if(!Player || !Tube)return;
    ReachHand=Part(Player,Player->Camera,Player->LeftGrip->GetStaticMesh());
    ReachSleeve=Part(Player,Player->Camera,Tube);
    ReachSleeve->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/PrototypeAssets/Protagonist/M_FP_Cuff.M_FP_Cuff")));
    for(auto* M:{ReachHand,ReachSleeve}) {M->SetHiddenInSceneCapture(true);M->SetVisibility(false);}
    if(!Receiver || !Cradle)return;
    for(auto* P:Props)if(P->Id==TEXT("phone") || P->Id==TEXT("final_phone"))
    {
        P->Mesh->SetStaticMesh(Cradle);P->Mesh->EmptyOverrideMaterials();
        P->Receiver=Part(P,P->Mesh,Receiver);
        P->Receiver->SetRelativeLocation(Dock);
        P->Receiver->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        P->Receiver->SetCollisionResponseToAllChannels(ECR_Ignore);
        P->Receiver->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        for(int i=0;i<12;i++)
        {
            auto* M=Part(P,P->Mesh,Tube);M->SetMaterial(0,Rubber);P->Cord.Add(M);
        }
        P->LayCord();
    }
}

void ANRProp::LayCord()
{
    const FVector A=Mesh->GetComponentTransform().TransformPosition(FVector(-11,5,2.2));
    const FVector B=Receiver->GetComponentTransform().TransformPosition(FVector(-2.8,8,-3.8));
    const float Length=FVector::Dist(A,B);
    FVector Prev=A;
    for(int i=1;i<=Cord.Num();++i)
    {
        const float T=float(i)/Cord.Num(), Bow=4*T*(1-T);
        const FVector Point=FMath::Lerp(A,B,T)+Mesh->GetRightVector()*Bow*5+Mesh->GetForwardVector()*Bow*(-6)+FVector(0,0,-Bow*FMath::Min(19.f,Length*.2f));
        Span(Cord[i-1],Prev,Point,.24);Prev=Point;
    }
}

bool ANRGameMode::BeginReach(ANRProp* P)
{
    if(!P || !ReachHand || (!P->Receiver && !P->Id.StartsWith(TEXT("door_"))))return false;
    if(ReachTarget || Player->ReloadTime>=0)return true;
    ReachTarget=P; ReachClock=0; ReturnClock=-1; ReachUsed=false;
    const FVector Eye=Player->Camera->GetComponentLocation();
    ReachSide=P->GetActorTransform().InverseTransformPosition(Eye).Y>=0?1.f:-1.f;
    Player->GetCharacterMovement()->StopMovementImmediately();
    return true;
}
void ANRGameMode::StopReach()
{
    if(ReachTarget && ReachTarget->Receiver)
    {
        ReachTarget->Receiver->SetRelativeLocationAndRotation(Dock,FRotator::ZeroRotator);
        ReachTarget->Receiver->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        ReachTarget->LayCord();
    }
    ReachTarget=nullptr;HandLower=0;
    if(ReachHand){ReachHand->SetVisibility(false);ReachSleeve->SetVisibility(false);}
}
void ANRGameMode::TickReach(float D)
{
    auto* P=ReachTarget;
    if(!P)return;
    if(Dead || Finished || ExecutionActive || DreamActive || P->IsHidden()){StopReach();return;}
    if(Paused)return;
    const bool Calling=P->Receiver!=nullptr;
    ReachClock+=D;
    // Doors only start to swing after contact. A call starts as the handset reaches the ear.
    if(!ReachUsed && ReachClock>=(Calling?.85f:Contact))
    {
        ReachUsed=true;
        Use(P);
        if(ReachTarget!=P)return;
    }
    if(Calling && ReturnClock<0 && ReachClock>1.52f && !ConversationLocked() && !IntroCallPending && Page.IsEmpty() && !SubtitleLines.IsValidIndex(SubtitleIndex))
        ReturnClock=0;
    if(ReturnClock>=0)ReturnClock+=D;
    const float T=ReachClock;
    const auto Smooth=[](float A,float B,float X){return FMath::SmoothStep(A,B,X);};
    const float Withdraw=Calling?Smooth(.58f,.91f,ReturnClock):Smooth(.45f,.79f,T);
    if(Withdraw>=1){StopReach();return;}
    const float Grip=Smooth(0,Contact,T)*(1-Withdraw);
    HandLower=Smooth(0,.24f,T)*(1-Withdraw);
    const FTransform Cam=Player->Camera->GetComponentTransform();
    FVector Aim;
    FQuat Orientation;
    if(Calling)
    {
        const float Lift=Smooth(Contact,.91f,T)*(1-Smooth(0,.58f,ReturnClock));
        const FVector Rest=P->GetActorTransform().TransformPosition(Dock);
        const FVector Ear=Cam.TransformPosition(FVector(18,-16,-4));
        // Clear the two cradle hooks vertically before drawing the receiver back.
        const FVector Position=FMath::Lerp(Rest,Ear,Lift)+FVector(0,0,13*FMath::Sin(PI*Lift));
        const FQuat Rotation=FQuat::Slerp(P->GetActorQuat(),Cam.GetRotation()*FRotator(0,164,83).Quaternion(),Smooth(.1f,.95f,Lift));
        P->Receiver->SetWorldLocationAndRotation(Position,Rotation);
        P->Receiver->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        P->LayCord();
        Aim=Position;
        Orientation=Rotation*FRotator(0,-90,88).Quaternion();
    }
    else
    {
        // Both B01 levers were measured in leaf space, not world axes.
        Aim=P->GetActorTransform().TransformPosition(FVector(60,ReachSide*4.4,94));
        Orientation=P->GetActorQuat()*FRotator(0,ReachSide>0?180:0,12*FMath::Sin(PI*Smooth(.2f,.46f,T))).Quaternion();
    }
    const FVector Start=Cam.TransformPosition(FVector(29,-17,-35));
    const FVector Palm=FMath::Lerp(Start,Aim,Grip)+Cam.GetUnitAxis(EAxis::Z)*(4*FMath::Sin(Grip*PI));
    const FQuat Rotation=FQuat::Slerp(Cam.GetRotation(),Orientation,Grip);
    ReachHand->SetWorldLocationAndRotation(Palm,Rotation);
    const FVector Wrist=Palm+Rotation.RotateVector(FVector(-9,-4,-7));
    Span(ReachSleeve,Wrist,Cam.TransformPosition(FVector(4,-20,-35)),4.5);
    const bool Show=Page.IsEmpty() && FVector::DotProduct(Cam.GetUnitAxis(EAxis::X),Palm-Cam.GetLocation())>9;
    ReachHand->SetVisibility(Show);ReachSleeve->SetVisibility(Show);
}

void ANRGameMode::HandsTest()
{
    int Failures=0;
    auto Check=[&](bool Pass,const TCHAR* Case){
        if(!Pass)++Failures;
        UE_LOG(LogTemp,Display,TEXT("NR_HANDS %s %s"),Pass?TEXT("PASS"):TEXT("FAIL"),Case);
    };
    Check(bTitleActive && !Player->CanMove() && !Player->FlashlightVisual->IsVisible(),TEXT("title holds input"));
    ConfirmFinale();TickOpening(1);
    Check(bTitleActive && OpeningLoaded && PhoneStage==0,TEXT("title transition before ringing"));
    TickOpening(2);
    Check(!bTitleActive && Player->CanMove() && Player->FlashlightVisual->IsVisible(),TEXT("entry releases player"));
    ANRProp *Phone=nullptr,*Door=nullptr;
    for(auto* P:Props){if(P->Id==TEXT("phone"))Phone=P;if(P->Id==TEXT("door_office"))Door=P;}
    Check(Phone && Phone->Receiver && Door && ReachHand && ReachSleeve,TEXT("split telephone and door available"));
    if(Phone && Phone->Receiver && Door && ReachHand)
    {
        Player->Focus=Door;Player->Interact();TickReach(.32f);
        Check(!Door->Open,TEXT("initial lock preserved"));TickReach(.6f);
        const auto Home=Phone->Receiver->GetComponentLocation();
        PhoneStage=1;Player->Focus=Phone;Player->Interact();TickReach(.56f);
        Check(!Player->CanMove() && AnsweredStage==0 && FVector::Dist(Home,Phone->Receiver->GetComponentLocation())>6,TEXT("lift before dialogue"));
        TickReach(.42f);
        Check(AnsweredStage==1 && IntroCallPending,TEXT("pickup answers first call"));
        float Remaining=MessageTime;
        for(int I=SubtitleIndex+1;I<SubtitleLines.Num();++I)Remaining+=SubtitleLines[I].Duration;
        Tick(Remaining+.01f);
        Check(IntroComplete && !IntroCallPending && FirstComplaintRequired(),TEXT("call queues ledger entry"));
        TickReach(.7f);TickReach(.99f);
        Check(!ReachTarget && Phone->Receiver->GetComponentLocation().Equals(Home,.01),TEXT("receiver reseated"));
        OpenComplaintLog(); if(!ReadRules){SelectComplaintKey(EKeys::Five);Escape();}SelectComplaintKey(EKeys::One); SelectComplaintKey(EKeys::One); TickComplaintLog(10); Escape();
        // The ledger opens the office automatically. Close it by hand before testing re-opening.
        Door->Tick(1);
        Check(Door->Open && FirstComplaintWritten(),TEXT("ledger opens office"));
        Player->Focus=Door;Player->Interact();TickReach(.32f);Door->Tick(.1f);TickReach(.12f);
        Check(!Door->Open && ReachHand->GetComponentLocation().Equals(Door->GetActorTransform().TransformPosition(FVector(60,ReachSide*4.4,94)),.1),TEXT("hand tracks closing door"));
        TickReach(.45f);Door->Tick(1);
        Player->Focus=Door;Player->Interact();TickReach(.18f);
        Check(ReachTarget==Door && !Door->Open,TEXT("reach before latch"));
        TickReach(.14f);Door->Tick(.1f);TickReach(.12f);
        Check(Door->Open && (ReachHand->GetComponentLocation()-Door->GetActorTransform().TransformPosition(FVector(60,ReachSide*4.4,94))).Size()<.1,TEXT("hand follows rotating lever"));
        TickReach(.45f);Door->Tick(1);
        Check(!ReachTarget && Player->CanMove() && !ReachHand->IsVisible(),TEXT("release after opening"));
    }
    UE_LOG(LogTemp,Display,TEXT("NR_HANDS_COMPLETE failures=%d"),Failures);
    FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);
}

