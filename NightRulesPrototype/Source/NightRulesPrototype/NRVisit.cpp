#include "NRVisit.h"
#include "NRGame.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"

bool NRVisit::LookingAtMinseo(const ANRGameMode& G)
{
    if(!G.Player || G.Shift.Day!=2 || !G.Shift.Has(TEXT("2")))return false;
    const auto* Resident=G.ResidentActors.FindRef(203).Get();
    if(!Resident || Resident->IsHidden())return false;
    const FVector Eye=G.Player->Camera->GetComponentLocation();
    const FVector Forward=G.Player->Camera->GetForwardVector();
    const FVector Chest=Resident->GetActorLocation()+FVector(0,0,128);
    const double Distance=FVector::DotProduct(Chest-Eye,Forward);
    if(Distance<15 || Distance>215)return false;
    const FVector Offset=Eye+Forward*Distance-Chest;
    if(Offset.Size2D()>24 || FMath::Abs(Offset.Z)>41)return false;
    FCollisionQueryParams Query;Query.AddIgnoredActor(G.Player);Query.bTraceComplex=true;
    return !G.GetWorld()->LineTraceTestByChannel(Eye,Eye+Forward*Distance,ECC_Visibility,Query);
}

void NRVisit::Talk(ANRGameMode& G)
{
    const bool Echo=G.Shift.Has(TEXT("voice"));
    const FString Line=G.Shift.Has(TEXT("repair"))?TEXT("“물이 멎었는데… 아직 위에서 두드리네요.”"):
        Echo?TEXT("“제 방에서요? 저 아까부터 여기 있었어요.”\n“열쇠도 여기 있는데.”"):
        TEXT("“저 조리대 아래요. 아까부터 물이 새요.”\n“209호에 패킹이 있대요.”");
    const FString Key=Echo?TEXT("minseo_after"):TEXT("minseo_before");
    if(!G.Shift.Has(*Key)){G.Shift.Clues.Add(Key);G.Shift.Notes+=TEXT("2층 주방 · 민서\n")+Line+TEXT("\n\n");G.Record(TEXT("resident"),Key);}
    G.Message(Line,2,TEXT("민서"));G.LockConversation();
}

void NRVisit::Test(ANRGameMode& G)
{
    int32 Errors=0;
    auto Check=[&](bool Value,const TCHAR* Name){
        if(!Value)++Errors;
        UE_LOG(LogTemp,Display,TEXT("NR_VISIT %s %s"),Value?TEXT("PASS"):TEXT("FAIL"),Name);
    };
    auto Start=[&](int Day){
        G.Shift.Day=Day-1;G.NextNight();G.Page.Empty();G.Shift.Clues.Add(FString::FromInt(Day));G.TickResidentVisuals(.3f);
    };
    auto Visit=[&](int Floor,int Index){
        G.Player->SetActorLocation(NRLayout::DoorAnchor(Floor,Index)+FVector(0,-65,90));
        const FString Id=FString::Printf(TEXT("door_%d"),100*(Floor+1)+Index+1);
        for(auto* Door:G.Props)if(Door->Id==Id){
            G.Use(Door);Door->Tick(.4f);G.TickResidentVisuals(.1f);
            Check(!Door->Open && !G.Paused && G.Page.IsEmpty() && G.ResidentDoorChain.Num()==7 && FMath::Abs(FMath::FindDeltaAngleDegrees(Door->GetActorRotation().Yaw,Door->ClosedYaw))>8,*Id);
            return;
        }
        Check(false,TEXT("missing door"));
    };
    Start(2);
    G.Player->Camera->SetWorldRotation(FRotator(0,90,0));
    G.Player->Forward(1);G.Player->SprintStart();Visit(1,7);
    G.Player->Forward(1);G.Player->Right(1);G.Player->SprintStart();G.Player->CrouchStart();
    Check(!G.Player->CanMove() && G.Player->CanLook() && !G.Player->SprintHeld &&
        G.Player->GetPendingMovementInputVector().IsNearlyZero() && G.Player->GetVelocity().IsNearlyZero(),TEXT("conversation stops locomotion and keeps look"));
    for(int I=0;I<14;++I)G.TickResidentVisuals(.1f);
    Check(G.DoorShadow.Body.IsValid() && G.DoorShadow.Caster.IsValid() && G.DoorShadow.Blend>.9f && !G.Threat,TEXT("door silhouette"));
    G.Paused=true;const float Held=G.DoorShadow.Time;G.TickResidentVisuals(1);G.Paused=false;
    Check(Held==G.DoorShadow.Time,TEXT("pause preserves silhouette"));
    for(int I=0;I<16;++I)G.TickResidentVisuals(.1f);
    Check(!G.DoorShadow.Body.IsValid() && !G.DoorShadow.Caster.IsValid() && !G.Player->CanMove(),TEXT("shadow gone before speech ends"));
    G.Message(TEXT("..."));Check(G.Player->CanMove(),TEXT("dialogue interruption releases movement"));
    Visit(1,7);Check(!G.DoorShadow.Armed,TEXT("no repeated shadow"));G.EndResidentConversation();
    Start(2);
    auto* Minseo=G.ResidentActors.FindRef(203).Get();
    Check(Minseo && Minseo->GetActorLocation().Y<-700,TEXT("Minseo in kitchen"));
    Visit(1,2);
    Check(!G.Notice.Contains(TEXT("걸쇠")) && G.Shift.Has(TEXT("voice")),TEXT("203 no explanatory subtitle"));
    G.Player->SetActorLocation(FVector(1180,-585,410));G.TickResidentVisuals(.1f);
    Check(G.ResidentDoorChain.IsEmpty(),TEXT("walk away releases latch"));
    G.Player->Camera->SetWorldRotation(FRotator(-7,-90,0));
    Check(LookingAtMinseo(G),TEXT("kitchen eye ray"));
    Talk(G);Check(G.Shift.Has(TEXT("minseo_after")),TEXT("contradictory testimony logged"));
    Check(!G.Player->CanMove() && G.Player->CanLook(),TEXT("kitchen conversation stops movement"));
    G.Tick(20);Check(G.Player->CanMove(),TEXT("subtitle completion releases movement"));
    Start(3);Visit(0,4);Visit(2,0);
    Start(4);Visit(2,6);
    const float Time=G.ResidentConversationRemaining;G.Shift.RescueSeconds=419.95f;G.TickShift(.1f);
    Check(!G.Shift.Has(TEXT("late")),TEXT("door speech pauses rescue at deadline"));
    G.Paused=true;G.TickResidentVisuals(6);
    Check(Time==G.ResidentConversationRemaining,TEXT("pause preserves knocks"));G.Paused=false;
    for(int I=0;I<51;++I)G.TickResidentVisuals(.1f);
    Check(!G.Ghost->IsHidden() && !G.Threat,TEXT("third knock apparition without chase"));
    const double From=G.Ghost->GetActorLocation().X;
    G.TickResidentVisuals(.5f);Check(G.Ghost->GetActorLocation().X<From-50,TEXT("walk displacement"));
    G.TickResidentVisuals(2);Check(G.Ghost->IsHidden() && G.ResidentDoorChain.IsEmpty(),TEXT("cleanup"));
    G.Shift.Clues.Add(TEXT("saved"));G.TickResidentVisuals(.1f);
    Check(Minseo && Minseo->GetActorLocation().Z<1,TEXT("rescued lobby"));
    G.Shift.Day=5;G.StartFinale();G.TickResidentVisuals(.1f);
    Check(Minseo && Minseo->GetActorLocation().Z<1 && !Minseo->IsHidden(),TEXT("lobby on final night"));
    G.Finale.MinseoEvacuated=true;G.TickResidentVisuals(.1f);
    Check(Minseo && Minseo->IsHidden(),TEXT("evacuated"));
    UE_LOG(LogTemp,Display,TEXT("NR_VISIT_COMPLETE failures=%d"),Errors);
    FPlatformMisc::RequestExitWithStatus(false,Errors?1:0);
}
