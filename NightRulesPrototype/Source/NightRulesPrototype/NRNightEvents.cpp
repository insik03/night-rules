#include "Components/CapsuleComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/SkeletalMesh.h"
#include "NRGame.h"
#include "NRShakes.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Widgets/Layout/SScrollBox.h"

namespace {
struct FCaseFile {
    int32 Room, Witness;
    const TCHAR *Title,*Site,*Place,*Call,*Answer,*Sound,*Note,*Partial,*Full;
};
// Two leads per shift. Either source suffices to return the call, the other remains accessible.
const FCaseFile Cases[]={
{101,107,TEXT("형광등 아래"),TEXT("door_arch_kitchen_0"),TEXT("1층 주방"),
 TEXT("불 꺼질 때마다 누가 의자를 당겨요. 107호도 들었대요. 주방에 아직 누구 있어요?"),
 TEXT("제가 끌었어요. 밥 먹고 밀어 넣었는데… 그 뒤에 한 번 더 났어요."),
 TEXT("chair_drag"),TEXT("의자 다리가 타일에 걸렸다가 풀리는 소리. 등 뒤에서 같은 간격으로 한 번 더."),
 TEXT("그러면 오늘은 불 켜 놓고 잘게요."),TEXT("107호가 마지막으로 밀어 넣은 거죠? 지금 또 하나 끌려 나왔어요.")},
{102,211,TEXT("젖은 교대복"),TEXT("door_arch_shower_0"),TEXT("1층 샤워실"),
 TEXT("아룬 씨가 아까 젖은 옷 가지러 갔는데 발소리는 위로 갔어요. 211호랑 마주쳤을 거예요."),
 TEXT("계단에서 만난 건 아룬 씨예요. 그분은 내려가고, 물 떨어지는 소리만 위로 올라갔어요."),
 TEXT("pipe_knock"),TEXT("물이 멎은 뒤 천장 쪽 배관에서 두 번씩 울린다."),
 TEXT("누가 올라갔다고 적지는 마세요. 전 발소리만 들었어요."),TEXT("그럼 민서 씨한테도 말할게요. 내일 주방 가면 총무님한테 먼저 연락하라고.")},
{204,308,TEXT("끝나지 않는 탈수"),TEXT("door_arch_roof"),TEXT("옥상 출입문 안쪽"),
 TEXT("빨래가 돌아갈 때마다 책상이 울려요. 오늘 마지막으로 돌린 분이 308호래요."),
 TEXT("젖은 채로 다 꺼냈어요. 뚜껑을 열었는데도 밑에서 통이 도는 것 같았어요."),
 TEXT("metal_rattle"),TEXT("옥상 문을 넘자 금속이 툭툭 닿는다. 세탁기와 반대 방향, 서쪽이다."),
 TEXT("건조대일 수도 있겠네요. 아침에 같이 봐요."),TEXT("서쪽이면 비상계단 쪽이네요. 빨래집게 떨어뜨렸을 때 밖에서 주워 준 사람이 있었어요.")},
{208,206,TEXT("녹음에 남은 대답"),TEXT("door_arch_toilet_1"),TEXT("2층 화장실"),
 TEXT("과제 녹음 중에 ‘저 지금 주방이에요’가 두 번 들어갔어요. 206호가 한쪽을 들었대요."),
 TEXT("203호 문 안에서요. 그 말이 끝나기도 전에 화장실 환풍기에서 또 나왔어요."),
 TEXT("radio_static"),TEXT("환풍기 아래에서 짧은 잡음 뒤 수화기를 내려놓는 소리가 난다."),
 TEXT("제 녹음은 지우지 않고 둘게요."),TEXT("첫 번째 목소리 앞에만 숨이 있어요. 두 번째는 끝의 딸깍 소리까지 똑같아요.")},
{303,102,TEXT("면접 연습"),TEXT("door_arch_kitchen_0"),TEXT("1층 주방"),
 TEXT("내일 면접이라 102호랑 통화 연습을 했어요. 끊었는데 주방에서 제 답이 계속 들린대요."),
 TEXT("정숙 아주머니가 물을 받으실 때였어요. 주방 시계가 세 시 십사 분에서 멎어 있었고요."),
 TEXT("phone_ring"),TEXT("수신음 한 번. 관리실 전화까지는 닫힌 문이 두 개다."),
 TEXT("말하다 만 문장까지 따라 하더라고요."),TEXT("질문한 건 102호인데 녹음엔 제 대답만 남았어요. 먼저 말하는 쪽은 안 들려요.")},
{305,208,TEXT("도윤의 시험 통화"),TEXT("door_arch_toilet_2"),TEXT("3층 화장실"),
 TEXT("도윤 씨가 여기서 수화기를 들고 환풍구까지 걸었어요. 208호가 아래서 받아 적었대요."),
 TEXT("아래층에서 세 번 두드리면 위에서 두 번만 돌려줬어요. 세 번째 소리는 제 방에서 났고요."),
 TEXT("knock"),TEXT("칸막이 너머 두 번. 한 박자 늦게 복도 쪽 한 번."),
 TEXT("그날도 세 번째가 늦었어요."),TEXT("도윤 씨가 마지막에 그러더군요. 307호 열쇠로는 바깥문을 못 연다고.")},
{311,105,TEXT("새 벽지 뒤"),TEXT("door_arch_kitchen_0"),TEXT("1층 주방"),
 TEXT("불난 방이 307호라고 들었는데 왜 주방 위에만 새 벽지를 붙였을까요? 정숙 씨는 그날 있었대요."),
 TEXT("그날 난 아래에서 밥을 했어. 위층 후드에서 떨어진 게 이쪽 환풍구로 들어왔지. 서윤이는 문을 두드리고 있었고."),
 TEXT("power_trip"),TEXT("1층 후드가 멎는다. 위층에서만 팬이 헛돈다."),
 TEXT("307호 사람이 불을 냈다는 얘기는 어디서 나온 걸까요?"),TEXT("그럼 서윤 씨가 두드린 건 살려 달라는 소리였겠네요. 전 그날 소음으로 신고했어요.")},
{308,211,TEXT("건조대의 작업복"),TEXT("door_arch_roof"),TEXT("옥상 출입문 안쪽"),
 TEXT("분명 빨래를 걷었는데 작업복이 한 벌 더 있어요. 211호가 저랑 같이 널었어요."),
 TEXT("등에 총무라고 적힌 옷이요? 집게 없이 난간에 걸쳐 있었어요. 소매는 계단 쪽에 묶였고요."),
 TEXT("metal_rattle"),TEXT("바람이 멎었는데 서쪽 난간 아래에서 금속이 맞부딪친다."),
 TEXT("제 옷은 아니니 그냥 둘게요."),TEXT("아래서 당기면 위에 있는 사람이 알 수 있게 묶어 둔 거네요. 출구가 열리면 제가 잡고 있을게요.")},
{107,104,TEXT("다섯 번째 그릇"),TEXT("door_arch_kitchen_0"),TEXT("1층 주방"),
 TEXT("나가려는데 아룬 씨 밥이 그대로예요. 오늘 야간조 아니에요?"),
 TEXT("오늘은 조를 바꿨어요. 제가 늦어서 네 분 먼저 모여 계시라고 했어요. 다섯 번째가 저예요."),
 TEXT("distant_steps"),TEXT("주방 쪽에서 합류하는 한 사람의 걸음. 현관 쪽 네 사람의 발소리가 멈춘다."),
 TEXT("한 분이 비면 정숙 씨한테 다시 물어봐 주세요."),TEXT("아룬 씨 왔어요. 여기 저까지 다섯 명이에요. 다 같이 움직일게요.")},
{206,211,TEXT("빈방의 출석"),TEXT("door_arch_toilet_1"),TEXT("2층 화장실"),
 TEXT("저까지 넷이 줄을 섰는데 화장실에서 하나가 더 대답해요. 211호가 맨 뒤예요."),
 TEXT("저 뒤엔 없어요. 민서 씨는 저희랑 안 내려왔어요. 저 앞에 셋, 저까지 넷이에요."),
 TEXT("knock"),TEXT("빈 칸 안에서 네 번. 문밖에서 다섯 번째 소리가 겹친다."),
 TEXT("준호 씨한테 다시 세 달라고 할게요."),TEXT("지금 네 사람 손을 다 잡았어요. 더 대답해도 이대로 갈게요. 민서 씨는 따로 확인해 주세요.")}
};
FString CaseKey(int32 I,const TCHAR* Part){return FString::Printf(TEXT("case_%02d_%s"),I,Part);}
int32 FirstCase(const ANRGameMode& G){return (G.Shift.Day-1)*2;}
bool Available(const ANRGameMode& G){
    if(!G.Player || G.Dead || G.Finished || G.Threat || G.ThreatPending || G.DreamActive || G.PowerOut ||
       G.EndingPending || G.ExecutionActive || G.Shift.Day<1 || G.Shift.Day>5)return false;
    if(G.Finale.Active)return G.Shift.Day==5 && G.Finale.Contacted && !G.Finale.Evacuating && !G.Finale.ExitOpen && G.Finale.Outcome.IsEmpty();
    if(G.Shift.Day==1)return G.IntroComplete && !G.FirstComplaintRequired();
    return G.Shift.Mid() && G.Shift.Has(*FString::FromInt(G.Shift.Day));
}
bool Live(const ANRGameMode& G,int32 I){
    return G.Shift.Has(*CaseKey(I,TEXT("call"))) && !G.Shift.Has(*CaseKey(I,TEXT("closed")));
}
FString Lead(const ANRGameMode& G,int32 I){
    const auto& C=Cases[I];
    if(!Live(G,I))return FString::Printf(TEXT("%d호에 노크"),C.Room);
    const bool Site=G.Shift.Has(*CaseKey(I,TEXT("site"))),Talk=G.Shift.Has(*CaseKey(I,TEXT("talk")));
    if(Site && Talk)return FString::Printf(TEXT("%d호에 돌아가기"),C.Room);
    if(Site)return FString::Printf(TEXT("%d호 증언 또는 %d호에 회신"),C.Witness,C.Room);
    if(Talk)return FString::Printf(TEXT("%s에서 듣기 또는 %d호에 회신"),C.Place,C.Room);
    return FString::Printf(TEXT("%s · %d호"),C.Place,C.Witness);
}
}
FString ANRGameMode::EventHint(bool Full) const
{
    if(!Available(*this))return {};
    if(!Full && (Rescue.Pending || (Shift.Day==4 && !Shift.Has(TEXT("saved")) && !Shift.Has(TEXT("late"))) || Finale.PursuitTime>0))return {};
    FString Out;
    for(int Pass=0;Pass<2;++Pass)for(int I=FirstCase(*this);I<FirstCase(*this)+2;++I){
        if(Shift.Has(*CaseKey(I,TEXT("closed"))) || Live(*this,I)!=(Pass==0))continue;
        if(!Full)return Lead(*this,I);
        Out+=FString::Printf(TEXT("선택 민원   /   %s\n%s\n"),Cases[I].Title,*Lead(*this,I));
    }
    return Out.IsEmpty()?Out:Out+TEXT("현장에서 잠시 소리를 듣거나 다른 주민에게 물어본 뒤 돌아가자.\n조사하지 않은 건은 그대로 인계할 수 있다.\n\n");
}

bool ANRGameMode::InvestigateEvent(ANRProp* P)
{
    if(!Available(*this) || !P->Id.StartsWith(TEXT("door_")))return false;
    const int32 Room=FCString::Atoi(*P->Id.RightChop(5));
    if(Room<101 || Room>312 || (Finale.Active && (Finale.EvacuatedFloors & (1<<(Room/100-1)))))return false;
    for(int I=FirstCase(*this);I<FirstCase(*this)+2;++I){
        const auto& C=Cases[I];
        const bool Caller=Room==C.Room;
        if(!Caller && (Room!=C.Witness || !Live(*this,I)))continue;
        const bool Talk=Shift.Has(*CaseKey(I,TEXT("talk"))),Site=Shift.Has(*CaseKey(I,TEXT("site")));
        const bool Done=Shift.Has(*CaseKey(I,TEXT("closed")));
        const bool Closing=Caller && !Done && (Talk || Site);
        const FString Key=CaseKey(I,!Caller?TEXT("talk"):Closing || Done?TEXT("closed"):TEXT("call"));
        FString Line=!Caller?C.Answer:Closing || Done?(Talk && Site?C.Full:C.Partial):C.Call;
        if(I==2 && Caller && !Closing && !Done && Shift.Has(TEXT("case_01_verified")))
            Line=TEXT("민서 씨가 주방에 간다고 전해 달래요.\n")+Line;
        if(I==7 && Caller && !Closing && !Done && Shift.Has(TEXT("case_02_verified")))
            Line=TEXT("그때 204호가 얘기한 서쪽 난간 기억하세요?\n")+Line;
        if(I==6 && !Caller && Shift.Has(TEXT("case_04_verified")))
            Line=TEXT("그날도 주방 시계가 세 시 십사 분에 멎었지.\n")+Line;
        if(Closing && Talk && Site){
            Shift.Clues.Add(CaseKey(I,TEXT("verified")));
            if(Shift.Day==5)Finale.CheckedFloors|=I==8?1:2;
        }
        const FString Who=Room==104?TEXT("104호 · 아룬"):Room==105?TEXT("105호 · 정숙"):Room==204?TEXT("204호 · 준호"):Room==208?TEXT("208호 · 지우"):FString::Printf(TEXT("%d호"),Room);
        if(!Shift.Has(*Key)){
            Shift.Clues.Add(Key);
            Shift.Notes+=FString::Printf(TEXT("%s  /  %s%s\n%s\n\n"),C.Title,*Who,Closing?TEXT(" 회신"):TEXT(""),*Line);
            Record(TEXT("incident"),Key);
            if(Closing && Finale.Active)SaveCheckpoint();
        }
        DemoSound(TEXT("knock"),P->Home+FVector(0,0,135),.27f);
        Message(FString(TEXT("“"))+Line.Replace(TEXT("\n"),TEXT("”\n“"))+TEXT("”"),2,Who);
        BeginResidentConversation(FString::Printf(TEXT("incident_%d"),Room));
        return true;
    }
    return false;
}

void ANRGameMode::ResetEvent()
{
    if(NightEvent.Tilt && Player && Player->Camera)Player->Camera->ClearAdditiveOffset();
    if(auto* A=NightEvent.Figure.Get())A->Destroy();
    NightEvent={};
}

namespace {
bool InSite(int I,FVector Feet)
{
    // Coordinates are cm inside the three doors, never in the adjacent corridor.
    const int Floor=I==2 || I==7?3:I==3 || I==9?1:I==5?2:0;
    if(FMath::Abs(Feet.Z-320*Floor)>45)return false;
    if(Floor==3)return Feet.Y>-165 && Feet.Y<205 && Feet.X>2800 && Feet.X<3880;
    if(Feet.Y>-270 || Feet.Y<-885)return false;
    if(I==1)return Feet.X>2560 && Feet.X<3480;
    if(Floor>0)return Feet.X>2585 && Feet.X<3480;
    return Feet.X>440 && Feet.X<1665;
}
void Layer(ANRGameMode& G,int I,int N,FVector Origin)
{
    const FVector Back=Origin-G.NightEvent.Forward*120;
    auto Play=[&](const TCHAR* Id,FVector At,float Gain){G.DemoSound(Id,At,Gain);};
    if(N==0){Play(Cases[I].Sound,Origin+FVector(0,0,65),.56f);return;}
    if(I==0){if(N==4)Play(TEXT("chair_drag"),Back,.72f);}
    else if(I==1){
        if(N==1)Play(TEXT("pipe_knock"),Origin+FVector(0,0,120),.32f);
        if(N>=3 && N<=5)Play(N==3?TEXT("Footsteps/step_player_01"):N==4?TEXT("Footsteps/step_ghost_02"):TEXT("Footsteps/step_ghost_00"),
            Origin+FVector(0,0,80+55*(N-3)),.35f+.1f*(N-3));
    }
    else if(I==2 || I==7){if(N==2 || N==5)Play(TEXT("metal_rattle"),Origin-FVector(215,0,20),.7f);}
    else if(I==3){if(N==3)Play(TEXT("metal_rattle"),Back,.44f);}
    else if(I==4){if(N==4)Play(TEXT("breath_near"),Back,.46f);}
    else if(I==5){if(N==1 || N==5)Play(TEXT("knock"),N==5?Back:Origin,.57f);}
    else if(I==6){if(N==3)Play(TEXT("fluorescent_hum"),Origin+FVector(0,0,130),.32f);}
    else if(I==8){if(N==3)Play(TEXT("step"),Back,.48f);}
    else if(N<=3 || N==6)Play(TEXT("knock"),N==6?Back:Origin,.51f);
}
}
void ANRGameMode::ResetEcho()
{
    if(Player)Player->RecorderYaw=0;
    if(auto* Chair=Echo.Chair.Get())Chair->SetActorTransform(Echo.Seat);
    if(auto* Door=Echo.Door.Get();Door && !Door->Open)Door->SetDoor(false);
    Echo={};
    if(Life.Walking && MinseoIdle){
        if(auto* Actor=ResidentActors.FindRef(203).Get())
            if(auto* Body=Actor->FindComponentByClass<USkeletalMeshComponent>()){
                Body->PlayAnimation(MinseoIdle,true);Body->SetPlayRate(1);
            }
    }
    Life={};
    if(LaundryFigure)LaundryFigure->SetActorHiddenInGame(true);
}

void ANRGameMode::CloseKitchenFridge()
{
    if(Shift.Day!=1 || !Available(*this) || Echo.Rest>0 || NightEvent.Kind || ConversationLocked() ||
       Shift.Has(TEXT("moved_chair")) || !SubtitleLines.IsEmpty() || Echo.Chair.IsValid())return;
    for(auto* P:Props){
        if(P->Id!=TEXT("commonchair") || !P->GetActorLocation().Equals(FVector(1330,-415,0),3))continue;
        // Stay on the table side of the main aisle. Never move it under a player.
        const FVector To=P->GetActorLocation()-Player->GetActorLocation();
        if(To.Size2D()<180 || FVector::DotProduct(To.GetSafeNormal2D(),Player->Camera->GetForwardVector())>-.2)return;
        Echo.Seat=P->GetActorTransform();
        P->SetActorLocationAndRotation(P->GetActorLocation()+FVector(-38,34,0),P->GetActorRotation()+FRotator(0,56,0));
        Echo.Chair=P;Echo.Rest=9;
        Shift.Clues.Add(TEXT("moved_chair"));Record(TEXT("scare"),TEXT("moved_chair"));
        DemoSound(TEXT("chair_drag"),P->GetActorLocation(),.55f);return;
    }
}

void ANRGameMode::TickEcho(float D)
{
    auto& A=Echo;
    if(Paused)return;
    const float Dt=FMath::Clamp(D,0.f,.1f);
    const FVector At=Player->GetActorLocation();
    const bool Ready=Shift.Day==1 && Available(*this) && !NightEvent.Kind && !ConversationLocked() &&
        SubtitleLines.IsEmpty() && CrawlTime<0 && (!Ghost || Ghost->IsHidden());
    const bool Watch=Ready && CCTVView && CCTVSelected==0 && ReplayIndex<0 && !MonitorOff && !Shift.Has(TEXT("cam_turn"));
    A.Watch=Watch?A.Watch+Dt:0;
    Player->RecorderYaw=165.f*FMath::SmoothStep(1.4f,2.4f,A.Watch)*(1-FMath::SmoothStep(3.45f,4.1f,A.Watch));
    if(A.Watch>=4.1f){
        Shift.Clues.Add(TEXT("cam_turn"));Record(TEXT("scare"),TEXT("cam_turn"));A.Rest=8;
    }
    if(auto* Door=A.Door.Get()){
        A.DoorTime+=Dt;
        if(Door->Open || !Ready || A.DoorTime>=3.8f){
            if(!Door->Open)Door->SetDoor(false);
            A.Door.Reset();
        }else{
            Door->TargetYaw=Door->ClosedYaw+NRLayout::FrontSign*13.f*FMath::SmoothStep(0.f,1.25f,A.DoorTime);
            Door->SetActorTickEnabled(true);
        }
    }
    if(!Ready || CCTVView || !Page.IsEmpty()){
        A.Bed=A.Still=A.Steps=A.Moving=0;A.Passed=false;return;
    }
    A.Rest=FMath::Max(0.f,A.Rest-Dt);
    if(A.Steps>0){
        A.Steps-=Dt;
        if(A.Steps<=0)DemoSound(TEXT("Footsteps/step_ghost_03"),A.LastStep+FVector(0,0,-20),.55f);
    }
    if(A.Rest>0)return;
    auto Mark=[&](const TCHAR* Key){Shift.Clues.Add(Key);Record(TEXT("scare"),Key);A.Rest=9;};
    if(At.X>3510 && At.X<3890 && At.Y<-210 && At.Y>-890 && !Shift.Has(TEXT("extra_steps"))){
        if(Player->GetVelocity().Size2D()>40){
            A.Still=0;A.Moving+=Dt;A.LastStep=At-Player->GetVelocity().GetSafeNormal2D()*105-FVector(0,0,76);
        }else if(A.Moving>.36f && Player->GetVelocity().Size2D()<4 && (A.Still+=Dt)>.24f){
            Mark(TEXT("extra_steps"));DemoSound(TEXT("Footsteps/step_ghost_01"),A.LastStep,.43f);A.Steps=.49f;
        }
    }else A.Still=A.Moving=0;
    if(At.Z>235 || At.Z<0)return;
    const FVector DoorAt=NRLayout::DoorAnchor(0,5);
    if(At.Y<-78 && At.Y>-195 && !Shift.Has(TEXT("empty_door"))){
        const double Gap=At.X-DoorAt.X;
        if(FMath::Abs(Gap)<68)A.Passed=true;
        if(A.Passed && FMath::Abs(Gap)>160 && FMath::Abs(Gap)<350 &&
           Gap*Player->Camera->GetForwardVector().X>90){
            for(auto* P:Props)if(P->Id==TEXT("door_106") && !P->Open){
                A.Door=P;A.DoorTime=0;Mark(TEXT("empty_door"));
                DemoSound(TEXT("metal_rattle"),DoorAt+FVector(0,0,100),.24f);return;
            }
        }
    }else A.Passed=false;
    // Only empty rooms with an actual bed frame.
    bool Near=false;
    if(At.Y>-35 && At.Y<218 && !Shift.Has(TEXT("under_bed"))){
        for(int Index:{2,5,8}){
            const float X=At.X-NRLayout::RoomLeft(Index);
            if(X<8 || X>176)continue;
            const FVector Under(NRLayout::RoomLeft(Index)+179,113,14);
            if(FVector::Dist2D(At,Under)<148){
                Near=true;
                if((A.Bed+=Dt)>.95f){Mark(TEXT("under_bed"));DemoSound(TEXT("breath_near"),Under,.53f);}
            }
        }
    }
    if(!Near)A.Bed=0;
}

namespace
{
// An impossible timestamp belongs to the signal, not to the live shift clock.
// Only the selected LIVE feed advances the incident. A replay can show frames
// that were actually recorded, but cannot finish the investigation by itself.
bool WatchReturnLine(ANRGameMode& G,float Delta)
{
    auto& E=G.NightEvent;
    constexpr int Hall=7, Office=8;
    const bool Active=E.Kind==Hall || E.Kind==Office;
    if(E.Kind && !Active)return false;
    if(G.Paused)return Active;
    const bool First= !G.Shift.Has(TEXT("cam06_return"));
    const bool Watching=G.Shift.Day==3 && G.Shift.Has(TEXT("3")) && G.CCTVView &&
        !G.MonitorOff && G.ReplayIndex<0 && !G.Shift.Has(TEXT("overlap")) &&
        !G.Shift.Has(TEXT("return_cut")) && G.CCTVSelected==(First?5:0);
    if(!Watching)
    {
        if(Active)G.ResetEvent();
        return false;
    }
    E.Kind=First?Hall:Office;
    E.Time+=FMath::Clamp(Delta,0.f,.1f);
    const float T=E.Time;
    if(T<.65f)return true;
    auto* Figure=E.Figure.Get();
    if(!Figure)
    {
        auto* Model=G.Player->PlayerVisual?G.Player->PlayerVisual->GetSkeletalMeshAsset():nullptr;
        auto* Walk=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/PrototypeAssets/Protagonist/A_PlayerWalk.A_PlayerWalk"));
        if(!Model || !Walk){G.ResetEvent();return false;}
        Figure=G.GetWorld()->SpawnActor<AActor>();
        if(!Figure){G.ResetEvent();return false;}
        E.Figure=Figure;
        auto* Body=NewObject<USkeletalMeshComponent>(Figure);
        Figure->SetRootComponent(Body);Figure->AddInstanceComponent(Body);
        Body->SetSkeletalMesh(Model);Body->SetCanEverAffectNavigation(false);
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetVisibleInSceneCaptureOnly(true);Body->SetCastShadow(false);
        Body->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        Body->RegisterComponent(); Body->PlayAnimation(Walk,true);
        G.DemoSound(TEXT("radio_static"),G.Player->GetActorLocation(),.18f);
    }
    const auto Leg=[&](FVector A,FVector B,float Start,float End){
        const float F=FMath::Clamp((T-Start)/(End-Start),0.f,1.f);
        Figure->SetActorLocationAndRotation(FMath::Lerp(A,B,F),FRotator(0,(B-A).Rotation().Yaw-90,0));
        auto* Body=CastChecked<USkeletalMeshComponent>(Figure->GetRootComponent());
        Body->SetPlayRate(F>=1?0.f:float(FVector::Dist(A,B)/(End-Start)/145.));
    };
    if(First)
    {
        const FVector Door=NRLayout::DoorAnchor(2,6); // includes the floor elevation
        if(T<3.25f)Leg(Door+FVector(-325,-62,0),Door+FVector(0,-62,0),.65f,3.25f);
        else if(T<3.85f)Leg(Door+FVector(0,-62,0),Door+FVector(0,-12,0),3.25f,3.85f);
        else if(T<4.36f)
        {
            Figure->SetActorHiddenInGame(true);
            if(!E.Hit){E.Hit=true;G.DemoSound(TEXT("radio_static"),G.Player->GetActorLocation(),.32f);}
        }
        else
        {
            Figure->SetActorHiddenInGame(false);
            Leg(FVector(969,-137,640),FVector(651,-137,640),4.36f,6.96f);
        }
        if(T<7.45f)return true;
        G.Shift.Clues.Add(TEXT("cam06_return"));
        G.Page=TEXT("03:14:07   CAM 06   307호 앞\n03:14:07   CAM 01   관리실 동작 감지");
        G.Shift.Notes+=TEXT("03:14  /  307호 앞에서 사라진 회색 점퍼가 계단 쪽에 다시 잡혔다. 관리실 감지 시각도 같은 초였다.\n");
        G.Record(TEXT("sighting"),TEXT("cam06_return"));
        G.DemoSound(TEXT("distant_steps"),FVector(NRLayout::OfficeDoorX,-432,12),.34f);
    }
    else
    {
        Leg(FVector(389,-790,0),FVector(250,-619,0),.65f,2.68f);
        if(T<3.8f)return true;
        G.DemoSound(TEXT("metal_rattle"),G.Player->GetActorLocation()-G.Player->GetActorForwardVector()*65,.22f);
        G.Shift.Clues.Add(TEXT("overlap"));
        G.Page=TEXT("03:14:07   관리실   수신\n03:14:07   307호   발신\n03:14:07   관리실   수신");
        G.Shift.Notes+=TEXT("03:14  /  관리실 카메라 밑에 같은 점퍼가 멈췄다. 307호에서 돌아온 전화가 두 번 찍혔다. 등 뒤에서 수화기 내려놓는 소리가 났다.\n");
        G.Record(TEXT("sighting"),TEXT("cam01_return"));
        G.BreakRule(3); // Watched the stopped screen instead of cutting it.
    }
    G.ResetEvent();G.NightEvent.Quiet=10;
    return true;
}
}

void ANRGameMode::TickEvent(float D)
{
    auto& E=NightEvent;
    auto* Cam=Player->Camera;
    if(E.Tilt){Cam->ClearAdditiveOffset();E.Tilt=false;}
    if(Dead || Finished || ExecutionActive || Threat || ThreatPending || DreamActive || PowerOut ||
       EndingPending || !Finale.Outcome.IsEmpty() || Finale.PursuitTime>0 || CrawlTime>=0 || (Ghost && !Ghost->IsHidden())){
        if(E.Kind)ResetEvent();
        return;
    }
    static const bool FeedShot=FParse::Param(FCommandLine::Get(),TEXT("NRFeedShot"));
    if(FeedShot && Shift.Day==3 && GetWorld()->GetTimeSeconds()>1 && !CCTVView){
        for(auto* P:Props)if(P->Id==TEXT("cctv") || P->Id.StartsWith(TEXT("cctv_display_"))){Use(P);break;}
        SwitchCCTVChannel(1,1);
    }
    if(FeedShot && CCTVView && ReplayIndex<0 && GetWorld()->GetTimeSeconds()>5.3f)ReplayCCTV(.59f);
    if(WatchReturnLine(*this,D))return;
    // Night three: render the echo into the kitchen recorder. Replay copies the actual recorded frames.
    if(!Paused && Shift.Day==3 && (E.Kind==6 || (!E.Kind && CCTVView && (CCTVSelected==2 || FeedShot) &&
       ReplayIndex<0 && !MonitorOff && Shift.Has(TEXT("3")) && !Shift.Has(TEXT("kitchen_echo"))))){
        if(!CCTVView || ReplayIndex>=0 || MonitorOff || (CCTVSelected!=2 && !FeedShot)){ResetEvent();return;}
        E.Kind=6;
        E.Time+=FMath::Min(D,.1f);
        if(E.Time>=3.45f){ResetEvent();NightEvent.Quiet=10;return;}
        if(E.Time<1.f || !GhostVisual)return;
        auto* Figure=E.Figure.Get();
        if(!Figure){
            Figure=GetWorld()->SpawnActor<AActor>();
            if(!Figure){ResetEvent();return;}
            E.Figure=Figure;
            auto* Visual=NewObject<USkeletalMeshComponent>(Figure);
            Figure->SetRootComponent(Visual);Figure->AddInstanceComponent(Visual);
            Visual->SetSkeletalMesh(GhostVisual->GetSkeletalMeshAsset());
            Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Visual->SetCanEverAffectNavigation(false);Visual->SetVisibleInSceneCaptureOnly(true);
            Visual->SetCastShadow(false);Visual->RegisterComponent();
            Visual->PlayAnimation(LoadObject<UAnimSequence>(nullptr,TEXT("/Game/PrototypeAssets/Cinder/A_CinderWalk.A_CinderWalk")),true);
            Visual->SetPlayRate(.32f);
            Shift.Clues.Add(TEXT("kitchen_echo"));Record(TEXT("sighting"),TEXT("cam03_echo"));
            DemoSound(TEXT("radio_static"),Player->GetActorLocation(),.36f);
        }
        Figure->SetActorLocationAndRotation(FVector(1060-42*(E.Time-1),-369-96*(E.Time-1),0),FRotator(0,129,0));
        return;
    }
    if(ConversationLocked() && E.Kind>0 && E.Kind<=5){ResetEvent();return;}
    if(Paused || !Page.IsEmpty()){
        if(auto* A=E.Figure.Get())A->SetActorHiddenInGame(true);
        return;
    }
    static const bool Preview=FParse::Param(FCommandLine::Get(),TEXT("NREventShot"));
    if(Preview && Shift.Mid()){
        if(GetWorld()->GetTimeSeconds()<(Shift.Day==3?4.8f:4.35f))return;
        Shift.Clues.Add(Shift.Day==3?TEXT("note"):Shift.Day==2?TEXT("voice"):TEXT("late"));
    }
    const FVector At=Player->GetActorLocation();
    const FVector Feet=At-FVector(0,0,Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
    const FVector Dir=Cam->GetForwardVector();
    E.Quiet=FMath::Max(0.f,E.Quiet-D);
    if(E.Kind==0){
        if(!Available(*this) || !SubtitleLines.IsEmpty() || ResidentConversationDoor.IsValid())return;
        for(int I=FirstCase(*this);I<FirstCase(*this)+2;++I){
            if(Live(*this,I) && !Shift.Has(*CaseKey(I,TEXT("site"))) && InSite(I,Feet)){
                E.Kind=10+I;E.Origin=At;E.Forward=Dir;E.Time=0;
                Layer(*this,I,0,At);break;
            }
        }
        if(E.Kind==0){
            if(E.Quiet>0 || At.Y<-187 || At.Y>-84 || At.X<365 || At.X>3300 ||
               FMath::Abs(Dir.X)<.83 || FMath::Abs(Dir.Z)>.42 || !Travel.Path.IsEmpty())return;
            const int Day=Shift.Day;
            const int Floor=FMath::RoundToInt(Feet.Z/320.);
            if(FMath::Abs(Feet.Z-Floor*320)>20 || Floor<0 || Floor>2)return;
            const bool Armed=Day==1?(Floor==0 && (Evidence.Contains(TEXT("minseo")) || Shift.Has(TEXT("case_00_call")))):
                Day==2?(Floor==1 && Shift.Has(TEXT("voice"))):
                Day==3?(Floor==2 && (Shift.Has(TEXT("note")) || Shift.Has(TEXT("overlap")))):
                Day==4?(Floor==2 && (Shift.Has(TEXT("receipt")) || Shift.Has(TEXT("saved")) || Shift.Has(TEXT("late")))):
                (Floor==1 && (Finale.CheckedFloors&2));
            const FString Key=FString::Printf(TEXT("night_sighting_%d"),Day);
            if(!Armed || Shift.Has(*Key))return;
            const bool Far=Day==2 || Day==4;
            const FVector Axis(FMath::Sign(Dir.X),0,0);
            const FVector Spawn(At.X+Axis.X*(Far?475:215),NRLayout::CorridorY,Floor*320+90);
            if(Spawn.X<350 || Spawn.X>3380)return;
            FCollisionQueryParams Q;Q.AddIgnoredActor(Player);
            if(GetWorld()->LineTraceTestByChannel(Cam->GetComponentLocation(),Spawn+FVector(0,0,43),ECC_Visibility,Q))return;
            Shift.Clues.Add(Key);Record(TEXT("sighting"),Key);
            E.Kind=Day;E.Time=0;E.Origin=Spawn;E.Forward=Axis;E.Hit=false;
            DemoSound(Day==1?TEXT("chair_drag"):Far?TEXT("distant_steps"):TEXT("breath_near"),Spawn,.42f);
        }
    }
    if(!E.Kind)return;
    const float Was=E.Time;
    E.Time+=FMath::Clamp(D,0.f,.1f);
    const float T=E.Time;
    auto Finish=[&](){ResetEvent();NightEvent.Quiet=14;};
    if(E.Kind>=10){
        const int I=E.Kind-10;
        if(!Live(*this,I) || !InSite(I,Feet)){Finish();return;}
        for(int N=1;N<=6;++N)if(Was<.42f*N && T>=.42f*N)Layer(*this,I,N,E.Origin);
        if(T>=2.95f){
            const FString Key=CaseKey(I,TEXT("site"));
            Shift.Clues.Add(Key);Record(TEXT("incident"),Key);
            Shift.Notes+=FString::Printf(TEXT("%s  /  %s\n%s\n\n"),Cases[I].Title,Cases[I].Place,Cases[I].Note);
            Finish();
        }
        return;
    }
    const int Kind=E.Kind;
    const bool Fake=Kind==1,Slow=Kind==2 || Kind==4;
    const float Begin=Slow?.36f:Fake?1.85f:Kind==3?.93f:.46f;
    const float Duration=Slow?2.85f:Fake?.9f:.76f;
    const float U=(T-Begin)/Duration;
    if(U>=1 || FMath::Abs(At.Z-E.Origin.Z)>99 || FMath::Abs(At.Y-E.Origin.Y)>85){Finish();return;}
    const bool Reduced=FParse::Param(FCommandLine::Get(),TEXT("NRReducedMotion"));
    const float Pulse=FMath::Clamp(T/Begin,0.f,1.f)*FMath::Clamp((1.f-U)*3.f,0.f,1.f);
    auto& PP=Cam->PostProcessSettings;
    PP.bOverride_VignetteIntensity=true;PP.VignetteIntensity=.4f+Pulse*(Reduced?.2f:.49f);
    if(!Reduced){
        const float Warp=Slow?Pulse:Pulse*FMath::Exp(-FMath::Abs(U)*5.f);
        PP.bOverride_SceneFringeIntensity=true;PP.SceneFringeIntensity=Warp*3.9f;
        PP.bOverride_FilmGrainIntensity=true;PP.FilmGrainIntensity=Warp*.64f;
        const float Tilt=(Kind%2?1.f:-1.f)*(Slow?2.6f:1.7f)*Pulse;
        Cam->AddAdditiveOffset(FTransform(FRotator(0,0,Tilt)),-Pulse*(Slow?7.f:4.f));
        E.Tilt=true;
    }
    if(U<0)return;
    if(!E.Hit){
        E.Hit=true;
        if(Fake){
            DemoSound(TEXT("metal_rattle"),E.Origin,.8f);
            Message(TEXT("“죄송해요! 텀블러 떨어뜨렸어요. 안 깨졌어요.”"),2,TEXT("107호"));
        }else if(Slow)DemoSound(Kind==2?TEXT("pipe_knock"):TEXT("knock"),E.Origin,.46f);
        else{
            DemoSound(TEXT("door_slam"),E.Origin-E.Forward*105,.89f);
            if(!Reduced)if(auto* PC=Player->GetController<APlayerController>())if(PC->PlayerCameraManager)
                PC->PlayerCameraManager->StartCameraShake(UNRJoltShake::StaticClass(),.66f);
        }
    }
    // All five ambient beats finish unseen. Leave a displaced answer behind the listener.
    if(!Fake && Was<Begin+Duration*.55f && T>=Begin+Duration*.55f)
        DemoSound(Kind==3?TEXT("phone_ring"):Kind==5?TEXT("metal_rattle"):TEXT("step"),At-E.Forward*125,.32f);
}
void ANRGameMode::EventTest()
{
    int32 Failures=0;
    auto Verify=[&](bool Good,const TCHAR* Label,int I){
        if(!Good){++Failures;UE_LOG(LogTemp,Display,TEXT("NR_EVENTS FAIL %d %s"),I,Label);}
    };
    auto Find=[this](const FString& Id)->ANRProp* {for(auto* P:Props)if(P->Id==Id)return P;return nullptr;};
    auto Clear=[&](){EndResidentConversation();Page.Empty();SubtitleLines.Reset();MessageTime=0;};
    auto Go=[&](FVector Pos){Player->SetActorLocation(Pos);Player->Camera->SetWorldRotation(FRotator::ZeroRotator);};
    ResetNight();Clear();Evidence.Remove(TEXT("first_call"));
    for(int Mode=0;Mode<3;++Mode){
        Shift=FShift();Finale=FFinaleState();
        for(int I=0;I<10;++I){
            ResetEvent();Clear();
            Shift.Day=I/2+1;Shift.Clues.Add(FString::FromInt(Shift.Day));
            Finale.Active=Finale.Contacted=Shift.Day==5;
            const auto& C=Cases[I];
            auto* Door=Find(FString::Printf(TEXT("door_%d"),C.Room));
            auto* Witness=Find(FString::Printf(TEXT("door_%d"),C.Witness));
            Verify(Door && Witness && Find(C.Site),TEXT("existing doors"),I);if(!Door || !Witness)continue;
            Go(Door->Home+FVector(35,-72,90));Use(Door);
            Verify(SubtitleSource.Contains(FString::FromInt(C.Room)),TEXT("speaker"),I);
            Verify(ResidentConversationDoor.Get()==Door && ResidentDoorChain.Num()==7,TEXT("chain"),I);
            Clear();
            Verify(Live(*this,I),TEXT("call"),I);
            auto Talk=[&](){Go(Witness->Home+FVector(35,-72,90));Use(Witness);Clear();Verify(Shift.Has(*CaseKey(I,TEXT("talk"))),TEXT("witness"),I);};
            if(Mode!=2)Talk();
            if(Mode!=1){
                const auto* Site=Find(C.Site);
                Go(Site->Home+FVector(0,I==2 || I==7?150:-150,90));
                TickEvent(.05f);Paused=true;const float Before=NightEvent.Time;TickEvent(.1f);Paused=false;
                Verify(NightEvent.Time==Before,TEXT("pause"),I);
                for(int N=0;N<35;++N)TickEvent(.1f);
                Verify(Shift.Has(*CaseKey(I,TEXT("site"))),TEXT("audio"),I);
            }
            if(Mode==2 && I%2==0)Talk();
            Go(Door->Home+FVector(35,-72,90));Use(Door);Clear();
            Verify(Shift.Has(*CaseKey(I,TEXT("closed"))),TEXT("report"),I);
            Verify(Shift.Has(*CaseKey(I,TEXT("verified")))==(Mode==0 || (Mode==2 && I%2==0)),TEXT("sources"),I);
            const int Count=Shift.Clues.Num();Use(Door);Clear();Verify(Count==Shift.Clues.Num(),TEXT("no duplication"),I);
        }
        Verify(Finale.CheckedFloors==(Mode==0?3:Mode==1?0:1),TEXT("delegated attendance"),Mode);
    }
    for(int Day=1;Day<=5;++Day){
        ResetEvent();Clear();Shift=FShift();Shift.Day=Day;Finale=FFinaleState();
        Shift.Clues.Append(TSet<FString>{FString::FromInt(Day),TEXT("case_00_call"),TEXT("voice"),TEXT("note"),TEXT("late")});
        Finale.Active=Finale.Contacted=Day==5;Finale.CheckedFloors=2;
        Go(FVector(1110,-135,90+320*(Day==1?0:Day==2 || Day==5?1:2)));
        bool Seen=false,Hit=false;
        for(int N=0;N<90;++N){
            TickEvent(.05f);
            Seen|=NightEvent.Figure.IsValid();Hit|=NightEvent.Hit;
        }
        Verify(!NightEvent.Kind && Hit && !Seen && !Threat && !Dead && !NightEvent.Tilt,TEXT("retract without pursuit"),Day);
        Clear();NightEvent.Quiet=0;TickEvent(.05f);
        Verify(!NightEvent.Kind,TEXT("only once"),Day);
    }
    ResetNight();Clear();Shift=FShift();Shift.Day=1;Evidence.Remove(TEXT("first_call"));
    auto WaitEcho=[&](int N){for(int I=0;I<N;++I)TickEcho(.1f);};
    CCTVView=true;CCTVSelected=0;ReplayIndex=-1;
    WaitEcho(27);Verify(Player->RecorderYaw>150,TEXT("live monitor turn"),0);
    WaitEcho(17);Verify(Shift.Has(TEXT("cam_turn")) && Player->RecorderYaw==0,TEXT("camera reset"),0);
    CCTVView=false;ResetEcho();
    Go(FVector(1625,-680,90));Player->Camera->SetWorldRotation(FRotator(0,-90,0));
    CloseKitchenFridge();Verify(Echo.Chair.IsValid(),TEXT("kitchen chair"),0);
    ResetEcho();Go(FVector(1555,-135,90));WaitEcho(2);Go(FVector(1760,-135,90));WaitEcho(17);
    auto* Empty=Find(TEXT("door_106"));
    Verify(Empty && Echo.Door.IsValid() && !Empty->Open && FMath::Abs(Empty->TargetYaw-Empty->ClosedYaw)>12,TEXT("door ajar"),0);
    WaitEcho(28);Verify(Empty && Empty->TargetYaw==Empty->ClosedYaw,TEXT("door closes"),0);
    ResetEcho();Go(FVector(910,95,90));WaitEcho(13);Verify(Shift.Has(TEXT("under_bed")),TEXT("breath"),0);
    ResetEcho();Go(FVector(3610,-450,150));Echo.Moving=.6f;WaitEcho(4);
    Verify(Echo.Steps>0,TEXT("first step"),0);WaitEcho(6);Verify(Echo.Steps<=0,TEXT("second step"),0);
    ResetNight();Clear();Shift=FShift();Shift.Day=2;Shift.Clues.Add(TEXT("2"));
    Go(FVector(1300,-408,410));
    for(int N=0;N<32;++N)TickResidentVisuals(.1f);
    Verify(Life.Walking && Life.Along>1,TEXT("kitchen routine"),2);
    const float WasAlong=Life.Along;Go(FVector(1190+WasAlong,-684,410));TickResidentVisuals(.1f);
    Verify(!Life.Walking && Life.Along==WasAlong,TEXT("yields to player"),2);
    auto LookAt=[&](FVector Target){Player->Camera->SetWorldRotation((Target-Player->Camera->GetComponentLocation()).Rotation());};
    Go(FVector(2730,-620,410));LookAt(FVector(2585,-620,477));
    TickDailyLife(.1f);Verify(Basin && Life.Floor==1 && Life.Stare==0,TEXT("basin before call"),2);
    Shift.Clues.Add(TEXT("case_03_call"));for(int N=0;N<29;++N)TickDailyLife(.1f);
    Verify(Shift.Has(TEXT("basin_echo")),TEXT("basin echo"),2);
    Go(FVector(2100,14,1050));LookAt(FVector(1970,-300,995));TickDailyLife(.1f);
    Verify(LaundryFigure && LaundryFigure->IsHidden(),TEXT("empty clothesline"),2);
    Shift.Clues.Add(TEXT("pipe"));for(int N=0;N<5;++N)TickDailyLife(.1f);
    Verify(LaundryFigure && !LaundryFigure->IsHidden(),TEXT("laundry glimpse"),2);
    Player->Camera->SetWorldRotation(FRotator::ZeroRotator);TickDailyLife(.1f);
    Verify(LaundryFigure && LaundryFigure->IsHidden() && Shift.Has(TEXT("linen_feet")),TEXT("glimpse gone"),2);
    // Sample the actual figure inside the camera frustum and trace the chest to
    // check corridor partitions and office fixtures even on the no-render test runner.
    auto CheckFrame=[&](int Channel){
        auto* A=NightEvent.Figure.Get();
        Verify(A && CCTVCameras.IsValidIndex(Channel),TEXT("figure camera"),Channel);
        if(!A || !CCTVCameras.IsValidIndex(Channel))return;
        auto* Camera=CCTVCameras[Channel];
        Verify(FMath::IsNearlyEqual(A->GetActorLocation().Z,Channel==5?640.:0.,.1),TEXT("feet on monitored floor"),Channel);
        const FVector Chest=A->GetActorLocation()+FVector(0,0,125);
        const FVector Local=Camera->GetComponentTransform().InverseTransformPosition(Chest);
        const float Half=Local.X*FMath::Tan(FMath::DegreesToRadians(Camera->FOVAngle*.5f));
        FCollisionQueryParams Q;Q.bTraceComplex=true;Q.AddIgnoredActor(Player);
        FHitResult Hit;
        const bool Blocked=GetWorld()->LineTraceSingleByChannel(Hit,Camera->GetComponentLocation(),Chest,ECC_Visibility,Q);
        auto* Block=Cast<ANRProp>(Hit.GetActor());
        UE_LOG(LogTemp,Display,TEXT("NR_ECHO_CAM %d cm=%s camera=%s blocked=%s"),Channel+1,*Chest.ToString(),*Local.ToString(),Block?*Block->Id:*GetNameSafe(Hit.GetActor()));
        Verify(Local.X>0 && FMath::Abs(Local.Y)<Half && FMath::Abs(Local.Z)<Half*9/16,TEXT("inside camera frame"),Channel);
        Verify(!Blocked,TEXT("camera unobstructed"),Channel);
    };
    // Day 3: no evidence merely for opening CCTV. Exercise both branches and retries.
    for(int Mode=0;Mode<2;++Mode)
    {
        ResetNight();Clear();Shift=FShift();Shift.Day=3;Finale=FFinaleState();
        auto Act=[&](const TCHAR* Key){auto* P=Find(Key);Verify(P!=nullptr,Key,Mode);if(P)Use(P);};
        auto Wait=[&](int Frames){for(int N=0;N<Frames;++N)TickEvent(.05f);};
        Act(TEXT("phone"));Clear();Act(TEXT("cctv"));SelectCCTV(0);Wait(20);
        Verify(CCTVView && !Shift.Has(TEXT("overlap")) && !NightEvent.Kind,TEXT("office alone grants no evidence"),Mode);
        SelectCCTV(5);Wait(21);
        Verify(NightEvent.Kind==7 && NightEvent.Figure.IsValid(),TEXT("hall figure"),Mode);
        CheckFrame(5);auto FirstFigure=NightEvent.Figure;
        const float Before=NightEvent.Time;Paused=true;Wait(10);Paused=false;
        Verify(Before==NightEvent.Time,TEXT("pause freezes incident"),Mode);
        ReplayIndex=0;Wait(2);LiveCCTV();
        Verify(!FirstFigure.IsValid() && !Shift.Has(TEXT("cam06_return")),TEXT("replay clears unfinished shot"),Mode);
        Wait(69);CheckFrame(5);Wait(66);CheckFrame(5);Wait(18);
        Verify(Shift.Has(TEXT("cam06_return")) && !Shift.Has(TEXT("overlap")) && !NightEvent.Figure.IsValid(),TEXT("hall alone incomplete"),Mode);
        if(Mode==0)
        {
            SelectCCTV(0);Wait(26);CheckFrame(0);Wait(38);CheckFrame(0);Wait(16);
            Verify(Shift.Has(TEXT("overlap")) && !NightEvent.Figure.IsValid() && !Threat,TEXT("matched both feeds"),Mode);
            const FString Journal=Shift.Notes;
            Wait(100);Verify(Journal==Shift.Notes,TEXT("no duplicate entry"),Mode);
            Escape();Act(TEXT("roster"));Verify(!FinaleConfirm,TEXT("still needs real witnesses"),Mode);Clear();
        }
        else
        {
            Escape();Act(TEXT("cctv_power"));Clear();Act(TEXT("cctv_power"));Clear();
            Act(TEXT("cctv"));SelectCCTV(0);Wait(100);
            Verify(Shift.Has(TEXT("return_cut")) && !Shift.Has(TEXT("overlap")) && !NightEvent.Figure.IsValid(),TEXT("power erases anomaly"),Mode);
            Escape();Act(TEXT("door_301"));Clear();Act(TEXT("final_note"));Clear();
            Verify(Shift.Has(TEXT("301")) && Shift.Has(TEXT("note")),TEXT("physical backup"),Mode);
        }
        Act(TEXT("door_105"));Clear();Act(TEXT("final_port"));Clear();Act(TEXT("roster"));
        Verify(FinaleConfirm==3,TEXT("both routes can submit"),Mode);
        Escape();
    }
    UE_LOG(LogTemp,Display,TEXT("NR_EVENTS_COMPLETE failures=%d"),Failures);
    FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);
}

