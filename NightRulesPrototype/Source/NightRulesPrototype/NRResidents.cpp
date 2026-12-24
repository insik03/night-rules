#include "NRGame.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace {
struct FResidentSpec { int32 Room; const TCHAR* Asset; };
const FResidentSpec Residents[]={{203,TEXT("Minseo")},{301,TEXT("Taeo")},{105,TEXT("Jeongsuk")},
    {204,TEXT("Junho")},{208,TEXT("Jiwoo")},{104,TEXT("Arun")}};
FVector ResidentHome(int32 Room) {
    // Existing occupied rooms; feet clear the room door, bed and wardrobe fronts.
    const float SideOffset=(Room==204 || Room==104)?-2.f:-10.f;
    return NRLayout::DoorAnchor(Room/100-1,Room%100-1)+FVector(SideOffset,85,.5f);
}
}

void ANRGameMode::BuildResidentVisuals()
{
    for(const auto& Spec:Residents) {
        const FString Base=FString(TEXT("/Game/PrototypeAssets/ResidentsV1/"))+Spec.Asset+TEXT("/");
        const FString Name=FString(TEXT("SK_"))+Spec.Asset;
        auto* Mesh=LoadObject<USkeletalMesh>(nullptr,*(Base+Name+TEXT(".")+Name));
        const FString ClipName=FString(TEXT("A_"))+Spec.Asset+TEXT("_Idle");
        auto* Clip=LoadObject<UAnimSequence>(nullptr,*(Base+ClipName+TEXT(".")+ClipName));
        if(!Mesh || !Clip) { UE_LOG(LogTemp,Warning,TEXT("Resident asset missing: %s"),Spec.Asset); continue; }
        auto* Actor=GetWorld()->SpawnActor<AActor>();
        if(!Actor)continue;
        auto* Visual=NewObject<USkeletalMeshComponent>(Actor,TEXT("ResidentVisual"));
        Actor->AddInstanceComponent(Visual);Actor->SetRootComponent(Visual);
        Visual->SetSkeletalMesh(Mesh);Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Visual->SetCanEverAffectNavigation(false);
        Visual->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
        Visual->bEnableUpdateRateOptimizations=true;Visual->RegisterComponent();
        Actor->SetActorLocation(ResidentHome(Spec.Room));Face(Actor,FVector2D(0,-1));
        Actor->Tags.Add(FName(*FString::Printf(TEXT("Resident_%d"),Spec.Room)));
        Visual->PlayAnimation(Clip,true);Visual->SetPosition((Spec.Room%7)*.31f,false);
        ResidentActors.Add(Spec.Room,Actor);
        if(Spec.Room==203){
            MinseoIdle=Clip;
            MinseoWalk=LoadObject<UAnimSequence>(nullptr,*(Base+TEXT("A_Minseo_Walk.A_Minseo_Walk")));
            MinseoDown=LoadObject<UAnimSequence>(nullptr,*(Base+TEXT("A_Minseo_Descend.A_Minseo_Descend")));
        }
    }
    // Optional greetings are authored in day1.json; they grant no new clues.
}

void ANRGameMode::LockConversation()
{
    if(!Player || SubtitleLines.IsEmpty() || Threat || ThreatPending || DreamActive || Dead || Finished)return;
    SpeakingToResident=true;
    Player->SprintHeld=false;
    Player->ConsumeMovementInputVector();
    Player->GetCharacterMovement()->StopMovementImmediately();
}

void ANRGameMode::EndResidentConversation()
{
    SpeakingToResident=false;
    ClearDoorShadow();
    if(auto* Door=ResidentConversationDoor.Get()){
        Door->SetDoor(false);
        if(Door->Id==TEXT("door_307") && !Threat && Ghost)Ghost->SetActorHiddenInGame(true);
    }
    ResidentConversationDoor.Reset();ResidentConversationRemaining=0;
    for(auto& Link:ResidentDoorChain)if(auto* Part=Link.Get())Part->DestroyComponent();
    ResidentDoorChain.Empty();
}

void ANRGameMode::BeginResidentConversation(const FString& Key)
{
    int32 Room=0;
    if(Key==TEXT("first_call") || Key==TEXT("second_call") || Key.StartsWith(TEXT("final_minseo_"))){LockConversation();return;}
    if(Key==TEXT("minseo") || Key==TEXT("resident_203") || Key==TEXT("resident_203_safe"))Room=203;
    else if(Key==TEXT("final_floor1"))Room=105;
    else if(Key==TEXT("final_floor2"))Room=204;
    else if(Key.StartsWith(TEXT("final_floor3")))Room=301;
    else if(Key==TEXT("echo307") && Shift.Day==4)Room=307;
    else if(Key==TEXT("resident_104"))Room=104;
    else if(Key==TEXT("resident_105") || Key==TEXT("resident_105_early"))Room=105;
    else if(Key==TEXT("resident_204_greeting"))Room=204;
    else if(Key==TEXT("resident_208_greeting"))Room=208;
    else if(Key==TEXT("resident_301_greeting"))Room=301;
    const bool Visitor=Key.StartsWith(TEXT("incident_"));
    if(Visitor)Room=FCString::Atoi(*Key.Right(3));
    if(!Room || !Player || Threat || Dead)return;
    LockConversation();
    if(Finale.Active && !Visitor && (Finale.Evacuating || (Finale.EvacuatedFloors & (1<<(Room/100-1)))))return;
    const bool BehindDoor=Room!=307 && !ResidentActors.FindRef(Room).IsValid();
    if(BehindDoor && !Visitor)return;
    ANRProp* Door=nullptr;
    const FString Id=FString::Printf(TEXT("door_%d"),Room);
    for(auto* P:Props)if(P->Id==Id){Door=P;break;}
    if(!Door || FVector::Dist(Player->GetActorLocation(),Door->GetActorLocation()+FVector(0,0,85))>240)return;
    EndResidentConversation();ResidentConversationDoor=Door;LockConversation();
    if((Shift.Day==1 && Key==TEXT("resident_105")) || (Shift.Day==2 && Room==208) || (Shift.Day==4 && Room==301 && Shift.Has(TEXT("saved")))){
        DoorShadow.Key=FString::Printf(TEXT("shadow_%d_%d"),Shift.Day,Room);
        DoorShadow.Armed=!Shift.Has(*DoorShadow.Key);
    }
    // Locked occupancy remains false for saving/story logic. Only a 10-degree slit opens.
    Door->SetDoor(false);Door->TargetYaw=Door->ClosedYaw+(BehindDoor?3.f:10.f)*NRLayout::FrontSign;
    Door->SetActorTickEnabled(true);
    ResidentConversationRemaining=FMath::Max(1.f,MessageTime);
    for(int32 I=SubtitleIndex+1;I<SubtitleLines.Num();++I)ResidentConversationRemaining+=SubtitleLines[I].Duration;
    // Let the player back away after the invitation, while the chain is still visible.
    if(Shift.Day==2 && Room==203 && !Shift.Has(TEXT("chain_attempt")))ResidentConversationRemaining+=2.7f;
    if(auto* LinkMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"))) {
        for(int32 I=0;I<7;++I) {
            auto* Link=NewObject<UStaticMeshComponent>(Door);Door->AddInstanceComponent(Link);
            Link->SetStaticMesh(LinkMesh);Link->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Link->SetCanEverAffectNavigation(false);Link->RegisterComponent();ResidentDoorChain.Add(Link);
        }
    }
}

void ANRGameMode::StartMinseoWalk(ANRProp* Exit,bool Kitchen)
{
    Travel={};
    Travel.Exit=Exit;
    Travel.Wait=.85f;
    auto& Path=Travel.Path;
    if(Kitchen){
        Path.Add(FVector(1170,-365,640.5));
        Path.Add(FVector(1302.5,-315,640.5));
    }else Path.Add(FVector(2375,-320,640.5));
    Path.Add(FVector(Kitchen?1302.5:2375,-122,640.5));
    Travel.ClearAt=Path.Num()-1;
    for(int32 F=2;F>0;--F){
        const double Z=320*F+.5;
        Path.Add(FVector(3790,-122,Z));
        Path.Add(FVector(3790,-300,Z));
        Path.Add(FVector(3790,-700,Z-160));
        Path.Add(FVector(3790,-780,Z-160));
        Path.Add(FVector(3610,-780,Z-160));
        Path.Add(FVector(3610,-700,Z-160));
        Path.Add(FVector(3610,-300,Z-320));
        Path.Add(FVector(3610,-122,Z-320));
    }
    Path.Add(FVector(208,-122,.5));
    Path.Add(FVector(208,90,.5));
}

void ANRGameMode::TickMinseoWalk(float Delta,AActor* Actor,USkeletalMeshComponent* Body)
{
    if(Delta>.101f && !Travel.Path.IsEmpty()){
        for(float Left=FMath::Min(Delta,.5f);Left>0 && !Travel.Path.IsEmpty();Left-=.1f)
            TickMinseoWalk(FMath::Min(Left,.1f),Actor,Body);
        return;
    }
    const bool Frozen=Paused || Dead || Finished || (!Page.IsEmpty() && !CCTVView);
    if(Travel.Path.IsEmpty()){
        if(Travel.Mode){Body->PlayAnimation(MinseoIdle,true);Travel.Mode=0;}
        Body->bPauseAnims=Frozen;
        return;
    }
    const FVector A=Travel.Path[Travel.Index],B=Travel.Path[Travel.Index+1];
    const bool Down=A.Z>B.Z;
    const double Len=FVector::Dist2D(A,B);
    const auto* Clip=Down?MinseoDown:MinseoWalk;
    const double ResidentWalkSpeed=Clip?100./FMath::Max(.1f,Clip->GetPlayLength()):100.;
    const double Step=FMath::Min(Len-Travel.Along,ResidentWalkSpeed*FMath::Clamp(Delta,0.f,.1f));
    const FVector Next=FMath::Lerp(A,B,(Travel.Along+Step)/Len);
    const FVector Other=Player->GetActorLocation();
    const bool Blocked=FMath::Abs(Other.Z-Next.Z-85)<150 && FVector::Dist2D(Other,Next)<48 &&
        FVector::Dist2D(Other,Next)<FVector::Dist2D(Other,FMath::Lerp(A,B,Travel.Along/Len));
    if(!Frozen)Travel.Wait=FMath::Max(0.f,Travel.Wait-Delta);
    const bool Move=!Frozen && !Blocked && Travel.Wait<=0;
    if(Move){
        Travel.Along+=Step;
        Travel.Phase=FMath::Fmod(Travel.Phase+Step,100.);
    }
    FVector Pos=FMath::Lerp(A,B,Travel.Along/Len);
    // The first tread is level with the landing, 10 cm above its midpoint on the collision ramp.
    if(Down)Pos.Z+=FMath::Min(10.,.4*FMath::Min(Travel.Along,Len-Travel.Along));
    Actor->SetActorLocation(Pos);
    if(!Frozen)Actor->SetActorRotation(FMath::RInterpConstantTo(Actor->GetActorRotation(),
        FRotator(0,(B-A).Rotation().Yaw+90*NRLayout::FrontSign,0),Delta,330));
    const int32 Mode=(Move && Clip)?(Down?2:1):0;
    if(!Frozen && Travel.Mode!=Mode){
        Body->PlayAnimation(Mode==2?MinseoDown:Mode==1?MinseoWalk:MinseoIdle,true);
        Travel.Mode=Mode;
    }
    Body->bPauseAnims=Frozen;
    Body->SetPlayRate(Mode?0.f:1.f);
    if(Mode)Body->SetPosition(Clip->GetPlayLength()*Travel.Phase/100.,false);
    if(Travel.Along>=Len-.001){
        Travel.Along=0;
        if(++Travel.Index==Travel.ClearAt)Travel.Exit.Reset();
        if(Travel.Index+1==Travel.Path.Num()){
            Travel.Path.Reset();
            Record(TEXT("rescue"),TEXT("minseo_lobby"));
        }else if(Travel.Path[Travel.Index+1].Z<B.Z)Travel.Phase=0;
    }
}

void ANRGameMode::MinseoWalkTest()
{
    int32 Errors=0;
    auto* Actor=ResidentActors.FindRef(203).Get();
    auto* Body=Actor?Actor->FindComponentByClass<USkeletalMeshComponent>():nullptr;
    if(!Body || !MinseoWalk || !MinseoDown || !MinseoIdle)++Errors;
    for(bool Kitchen:{false,true}){
        ANRProp* Exit=nullptr;
        for(auto* P:Props)if(P->Id==(Kitchen?TEXT("door_arch_kitchen_2"):TEXT("door_arch_shower_2")))Exit=P;
        if(!Exit || !Body){++Errors;continue;}
        Exit->SetDoor(true);Exit->Tick(1);
        StartMinseoWalk(Exit,Kitchen);
        Page.Empty();Paused=true;
        TickMinseoWalk(.1f,Actor,Body);
        if(Travel.Wait<.84f)++Errors;
        Paused=false;
        Player->SetActorLocation(Travel.Path[0]+(Travel.Path[1]-Travel.Path[0]).GetSafeNormal()*40+FVector(0,0,85));
        for(int32 N=0;N<20;++N)TickMinseoWalk(.1f,Actor,Body);
        if(Travel.Along>0)++Errors;
        Player->SetActorLocation(FVector(700,0,90));
        int32 Frames=0,Stairs=0;
        TSet<FString> Hits;
        while(!Travel.Path.IsEmpty() && ++Frames<2200){
            const FVector Last=Actor->GetActorLocation();
            TickMinseoWalk(.05f,Actor,Body);
            const FVector Pos=Actor->GetActorLocation();
            if(FVector::Dist(Last,Pos)>7)++Errors;
            if(Travel.Mode==2)++Stairs;
            FHitResult Hit;
            FCollisionQueryParams Query;Query.AddIgnoredActor(Player);Query.AddIgnoredActor(Actor);
            const FVector Center=Pos+FVector(0,0,89);
            if(GetWorld()->SweepSingleByChannel(Hit,Center,Center+FVector(0,0,.1),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(22,76),Query)){
                auto* P=Cast<ANRProp>(Hit.GetActor());
                const FString Key=P?P->Id:GetNameSafe(Hit.GetActor());
                if(!Hits.Contains(Key)){Hits.Add(Key);++Errors;UE_LOG(LogTemp,Display,TEXT("NR_WALK obstruction %s at %s"),*Key,*Pos.ToString());}
            }
        }
        if(!Actor->GetActorLocation().Equals(FVector(208,90,.5),.1) || Stairs<350 || Travel.Exit.IsValid())++Errors;
        UE_LOG(LogTemp,Display,TEXT("NR_WALK kitchen=%d seconds=%.2f stair_samples=%d"),int32(Kitchen),Frames*.05,Stairs);
    }
    UE_LOG(LogTemp,Display,TEXT("NR_WALK_COMPLETE failures=%d"),Errors);
    FPlatformMisc::RequestExitWithStatus(false,Errors?1:0);
}

void ANRGameMode::TickResidentVisuals(float Delta)
{
    for(const auto& Pair:ResidentActors)if(auto* Actor=Pair.Value.Get()) {
        bool Hidden=false;FVector At=ResidentHome(Pair.Key);
        bool PublicSpace=false;
        if(Pair.Key==203 && (Finale.Active || Shift.Day==4 || Shift.Day==2)){
            PublicSpace=true;
            if(Shift.Day==2)At=FVector(1180,-742,320.5);
            else if(Finale.Active?Finale.MinseoRescued:Shift.Has(TEXT("saved")))At=FVector(208,90,.5);
            else At=Shift.Has(TEXT("repair"))?FVector(1170,-365,640.5):FVector(2375,-320,640.5);
            Hidden=Finale.Active?Finale.MinseoEvacuated:Shift.Day==4 && Shift.Has(TEXT("late"));
        }else if(Finale.Active)Hidden=(Finale.EvacuatedFloors & (1<<(Pair.Key/100-1)))!=0;
        Actor->SetActorHiddenInGame(Hidden);
        if(Pair.Key==203 && (Travel.Mode || !Travel.Path.IsEmpty())){
            if(auto* Body=Actor->FindComponentByClass<USkeletalMeshComponent>()){
                if(Hidden){Travel.Exit.Reset();Travel.Path.Reset();}
                TickMinseoWalk(Delta,Actor,Body);
                if(!Travel.Path.IsEmpty())continue;
                Body->SetPlayRate(1);
            }
        }
        if(Pair.Key==203 && Shift.Day==2 && !Finale.Active && Player && MinseoWalk && MinseoIdle){
            auto& L=Life;
            auto* Body=Actor->FindComponentByClass<USkeletalMeshComponent>();
            const bool Freeze=Paused || Dead || Finished || (!Page.IsEmpty() && !CCTVView);
            Body->bPauseAnims=Freeze;
            if(Freeze)continue;
            const FVector Other=Player->GetActorLocation();
            At.X+=L.Along;
            const bool Near=FMath::Abs(Other.Z-At.Z)<200 && FVector::Dist2D(Other,At)<135;
            const bool Stop=Near || ConversationLocked() || Threat || ThreatPending;
            if(!Stop)L.Wait=FMath::Max(0.f,L.Wait-Delta);
            const bool Walk=!Stop && L.Wait<=0;
            if(Walk){
                const float Before=L.Along;
                L.Along=FMath::Clamp(Before+L.Direction*FMath::Min(Delta,.1f)*100.f/FMath::Max(.1f,MinseoWalk->GetPlayLength()),0.f,275.f);
                At.X+=L.Along-Before;
                const float Last=L.Stride;
                L.Stride=FMath::Fmod(L.Stride+FMath::Abs(L.Along-Before),100.f);
                if((L.Stride<Last || (Last<50 && L.Stride>=50)) && FVector::Dist(Other,At)<550)
                    DemoSound(TEXT("Footsteps/step_player_01"),At,.14f);
                if(L.Along>=275 || L.Along<=0){L.Direction*=-1;L.Wait=L.Direction<0?8.f:13.f;}
            }
            if(Walk!=L.Walking){
                Body->PlayAnimation(Walk?MinseoWalk:MinseoIdle,true);
                Body->SetPlayRate(Walk?0.f:1.f);L.Walking=Walk;
            }
            if(Walk)Body->SetPosition(MinseoWalk->GetPlayLength()*L.Stride/100.f,false);
            Actor->SetActorLocation(At);
            const FVector Dir=Near?Other-At:Walk?FVector(L.Along>=275?1:L.Along<=0?-1:L.Direction,0,0):FVector(0,-1,0);
            Actor->SetActorRotation(FMath::RInterpConstantTo(Actor->GetActorRotation(),FRotator(0,Dir.Rotation().Yaw-90,0),Delta,270));
            continue;
        }
        Actor->SetActorLocation(At);
        if(PublicSpace && Player){
            const FVector To=Player->GetActorLocation()-At;
            const FVector2D Direction=To.Size()<320?FVector2D(To.X,To.Y):FVector2D(0,At.Z<10?-1:1);
            const FRotator Desired(0,FMath::RadiansToDegrees(FMath::Atan2(Direction.Y,Direction.X))+90*NRLayout::FrontSign,0);
            Actor->SetActorRotation(FMath::RInterpTo(Actor->GetActorRotation(),Desired,Delta,5.f));
        }else Face(Actor,FVector2D(0,-1));
        if(auto* Visual=Actor->FindComponentByClass<USkeletalMeshComponent>())
            Visual->bPauseAnims=Paused || Dead || Finished || (!Page.IsEmpty() && !CCTVView);
    }
    auto* Door=ResidentConversationDoor.Get();if(!Door)return;
    const bool Invitation=Shift.Day==2 && Door->Id==TEXT("door_203") && !Shift.Has(TEXT("chain_attempt"));
    const bool Waiting=Invitation && SubtitleLines.IsEmpty();
    if(Dead || Finished || Threat || DreamActive || (Finale.Active && (Finale.Evacuating || !Finale.Outcome.IsEmpty())) || (!Waiting && SubtitleLines.IsEmpty()) ||
        FVector::Dist(Player->GetActorLocation(),Door->GetActorLocation()+FVector(0,0,85))>260) {
        EndResidentConversation();return;
    }
    if(Paused || !Page.IsEmpty())return;
    TickDoorShadow(Door,Delta);
    const float Before=ResidentConversationRemaining;
    ResidentConversationRemaining-=Delta;
    auto Crossed=[&](float Time){return Before>Time && ResidentConversationRemaining<=Time;};
    const FVector SoundAt=Door->Home+FVector(-35,10,145);
    auto Tug=[&](float Angle){
        Door->TargetYaw=Door->ClosedYaw+Angle*NRLayout::FrontSign;
        Door->SetActorTickEnabled(true);
    };
    if(Invitation){
        if(Crossed(2.92f))Tug(0);
        if(Waiting){
            if(FVector::Dist(Player->GetActorLocation(),Door->Mesh->Bounds.Origin)>182 ||
                FVector::DotProduct(Player->Camera->GetForwardVector(),(Door->Mesh->Bounds.Origin-Player->Camera->GetComponentLocation()).GetSafeNormal())<.55f){
                Shift.Clues.Add(TEXT("chain_attempt"));Record(TEXT("choice"),TEXT("203_stepped_away"));
                EndResidentConversation();return;
            }
            if(Crossed(2.f))DemoSound(TEXT("metal_rattle"),SoundAt,.32f);
            if(Crossed(.74f)){
                Tug(11);DemoSound(TEXT("door_slam"),SoundAt,.65f);Record(TEXT("encounter"),TEXT("203_chain_caught"));
                Shift.Clues.Add(TEXT("chain_caught"));
            }
            if(Crossed(.61f)){Tug(5);DemoSound(TEXT("metal_rattle"),SoundAt,.48f);}
            if(Crossed(.39f))Tug(8);
            if(Crossed(.22f)){Tug(0);Shift.Clues.Add(TEXT("chain_attempt"));}
        }
    }
    if(Shift.Day==4 && Door->Id==TEXT("door_307")){
        for(float Beat:{3.05f,2.68f,2.05f}){
            if(Crossed(Beat)){Tug(5);DemoSound(TEXT("knock"),SoundAt,.58f);Record(TEXT("knock"),TEXT("307_echo"));}
            if(Crossed(Beat-.14f))Tug(10);
        }
        if(Crossed(2.05f)){
            DemoSound(TEXT("chair_drag"),FVector(2200,-135,645),.46f);
            Record(TEXT("encounter"),TEXT("third_knock"));
        }
        if(ResidentConversationRemaining<=2.05f && ResidentConversationRemaining>.3f && Ghost && GhostVisual){
            const float Progress=2.05f-ResidentConversationRemaining;
            const FVector EchoAt(2165-Progress*107,-135,730);
            if(FVector::Dist2D(Player->GetActorLocation(),EchoAt)<95){
                EndResidentConversation();return;
            }
            Ghost->SetActorLocation(EchoAt);
            Ghost->SetActorRotation(FRotator(0,180,0));GhostVisual->SetPlayRate(.86f);
            Ghost->SetActorHiddenInGame(false);
        }
        if(Crossed(.3f)){Tug(0);Ghost->SetActorHiddenInGame(true);DemoSound(TEXT("door_slam"),SoundAt,.48f);}
    }
    if(ResidentConversationRemaining<=0){EndResidentConversation();LockConversation();return;}
    const FVector Start=Door->Home+FRotator(0,Door->ClosedYaw,0).RotateVector(FVector(80,-1,145));
    const FVector End=Door->GetActorLocation()+Door->GetActorRotation().RotateVector(FVector(70,2.3,145));
    // Seven small metal segments follow the changing gap; never a collision barrier.
    for(int32 I=0;I<ResidentDoorChain.Num();++I)if(auto* Link=ResidentDoorChain[I].Get()) {
        const float T0=float(I)/ResidentDoorChain.Num(),T1=float(I+1)/ResidentDoorChain.Num();
        const FVector A=FMath::Lerp(Start,End,T0)-FVector(0,0,3*FMath::Sin(T0*PI));
        const FVector B=FMath::Lerp(Start,End,T1)-FVector(0,0,3*FMath::Sin(T1*PI));
        Link->SetWorldLocation((A+B)*.5f);Link->SetWorldRotation(FRotationMatrix::MakeFromZ(B-A).Rotator());
        Link->SetWorldScale3D(FVector(.012f,.012f,FMath::Max(.5f,(B-A).Size())/100.f));
    }
}

void ANRGameMode::ClearDoorShadow()
{
    if(auto* A=DoorShadow.Body.Get())A->Destroy();
    if(auto* A=DoorShadow.Caster.Get())A->Destroy();
    DoorShadow={};
}

void ANRGameMode::TickDoorShadow(ANRProp* Door,float Delta)
{
    auto& S=DoorShadow;
    if(!S.Armed || !GhostVisual || !Player || !Door)return;
    if(!Ghost->IsHidden() || ThreatPending || NightEvent.Kind || !Player->LightOn){
        if(S.Body.IsValid())ClearDoorShadow();
        return;
    }
    const FVector Eye=Player->Camera->GetComponentLocation();
    const FVector DoorFace=Door->Home+FVector(-39,0,Eye.Z-Door->Home.Z);
    const FVector Sight=Player->Camera->GetForwardVector();
    const bool Watching=Sight.Y>.45 && FVector::DotProduct(Sight,(DoorFace-Eye).GetSafeNormal())>.65;
    if(!S.Body.IsValid()){
        if(!Watching || Eye.Y>=-85 || Eye.Y<-205 || ResidentConversationRemaining<2.35f)return;
        if(Shift.Day==1 && !Notice.Contains(TEXT("두 사람이")) && !Notice.Contains(TEXT("두 사람")))return;
        S.Time+=FMath::Min(Delta,.1f);
        if(S.Time<.32f)return;
        auto SpawnFigure=[&](bool Proxy){
            auto* A=GetWorld()->SpawnActor<AActor>();
            if(!A)return A;
            auto* Mesh=NewObject<USkeletalMeshComponent>(A);
            A->SetRootComponent(Mesh);A->AddInstanceComponent(Mesh);
            Mesh->SetSkeletalMesh(GhostVisual->GetSkeletalMeshAsset());
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetCastShadow(Proxy);Mesh->SetCastHiddenShadow(Proxy);Mesh->SetHiddenInGame(Proxy);
            Mesh->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
            Mesh->RegisterComponent();
            Mesh->PlayAnimation(LoadObject<UAnimSequence>(nullptr,TEXT("/Game/PrototypeAssets/Cinder/A_CinderWalk.A_CinderWalk")),true);
            Mesh->SetPlayRate(.42f);
            return A;
        };
        S.Body=SpawnFigure(false);S.Caster=SpawnFigure(true);
        if(!S.Body.IsValid() || !S.Caster.IsValid()){ClearDoorShadow();return;}
        auto* Beam=NewObject<USpotLightComponent>(S.Body.Get());
        S.Body->AddInstanceComponent(Beam);Beam->SetMobility(EComponentMobility::Movable);
        Beam->SetAbsolute(true,true,true);Beam->SetAttenuationRadius(305);Beam->SetIntensity(0);
        Beam->SetInnerConeAngle(22);Beam->SetOuterConeAngle(43);Beam->SetCastShadows(true);
        Beam->SetLightColor(Player->Lamp->GetLightColor());Beam->SetSourceRadius(1.5f);Beam->RegisterComponent();
        S.Light=Beam;S.Time=0;
        Shift.Clues.Add(S.Key);Record(TEXT("door_shadow"),S.Key);
        DemoSound(TEXT("breath_near"),Eye-Sight*55,.36f);
    }
    if(!S.Light.IsValid() || !S.Caster.IsValid()){ClearDoorShadow();return;}
    S.Time+=FMath::Min(.1f,Delta);
    const float T=S.Time;
    if(T>=2.25f){ClearDoorShadow();return;}
    const float Enter=FMath::SmoothStep(0.f,.86f,T);
    const float Leave=FMath::SmoothStep(1.43f,2.25f,T);
    const float Side=Shift.Day==2?1.f:-1.f;
    const float Weight=FMath::SmoothStep(0.f,.5f,T)*(1-FMath::SmoothStep(1.73f,2.25f,T));
    S.Blend=Weight*FMath::SmoothStep(.15f,.8f,float(Sight.Y));
    // The corridor is 130 cm deep. Keep the nonblocking apparition over the rear shoulder.
    const FVector BodyAt(Eye.X+Side*(145-84*Enter+104*Leave),FMath::Max(-181.,Eye.Y-36),Door->Home.Z);
    S.Body->SetActorLocationAndRotation(BodyAt,FRotator(0,(Eye-BodyAt).Rotation().Yaw-90,0));
    // A hidden, synchronised copy inside the light cone projects the same animated mesh on the moving leaf.
    const FVector Source(Eye.X,-190,Eye.Z+14);
    const FVector Aim=DoorFace+FVector(0,0,-9);
    auto* Light=S.Light.Get();
    Light->SetWorldLocationAndRotation(Source,(Aim-Source).Rotation());
    Light->SetIntensity((Player->UV?1550.f:1400.f)*S.Blend);
    const FVector Feet=DoorFace+FVector(Side*(74-72*Enter+94*Leave),0,-184+6*Enter);
    constexpr double Fraction=.55;
    S.Caster->SetActorScale3D(FVector(Fraction));
    S.Caster->SetActorLocationAndRotation(FMath::Lerp(Source,Feet,Fraction),FRotator(0,180,0));
}
