#include "NRGame.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/PlatformMisc.h"

// Breaking a rule brings the caretaker into the corridors until the player writes down which one.
// State lives in Shift.Clues ("broke_<day>_<rule>", "owned_<day>_<rule>"), so checkpoints and
// handover saves carry it without a new save format. Everything in Haunt is transient.
namespace
{
constexpr float WestEnd=420,EastEnd=3300,StalkSpeed=120,WalkClipSpeed=145;
const TCHAR* RuleNames[]={TEXT("민원 호수와 시간 기록"),TEXT("공실에서 나는 소리"),TEXT("03:14에 멈춘 CCTV"),TEXT("이름을 부르는 소리"),TEXT("307호 전화"),TEXT("서쪽 비상문과 벽"),TEXT("퇴근 전 문 확인")};
const TCHAR* Owned[]={TEXT("호수를 틀리게 적었거나 적지 않고 나갔다."),TEXT("소리가 나는 공실 문을 열었다."),TEXT("멈춘 화면을 끄지 않고 봤다."),TEXT("복도에서 부르는 소리에 대답했다."),TEXT("307호에서 온 전화를 받았다."),TEXT("서쪽 비상문 쪽에 손을 댔다."),TEXT("객실 문을 열어 둔 채 퇴근했다.")};
FString LureDoor(int32 Floor,int32 Day)
{
    // Rooms the night's own investigation never needs.
    return Floor==0?TEXT("door_106"):Floor==1?TEXT("door_201"):Floor==2 && Day!=3?TEXT("door_302"):TEXT("");
}
int32 FloorOf(const ANRPlayer* P)
{
    const float Z=P->GetActorLocation().Z-(P->bIsCrouched?50.f:90.f);
    const int32 Floor=FMath::RoundToInt(Z/NRLayout::FloorHeight);
    return FMath::Abs(Z-Floor*NRLayout::FloorHeight)<25 && Floor>=0 && Floor<=2?Floor:INDEX_NONE;
}
}

const TCHAR* ANRGameMode::RuleName(int32 Rule) {return RuleNames[FMath::Clamp(Rule,1,7)-1];}

TArray<FString> ANRGameMode::OpenBreaks() const
{
    TArray<FString> Out;
    for(const FString& Clue:Shift.Clues)
        if(Clue.StartsWith(TEXT("broke_")) && !Shift.Clues.Contains(TEXT("owned_")+Clue.RightChop(6)))Out.Add(Clue.RightChop(6));
    Out.Sort();
    return Out;
}

void ANRGameMode::BreakRule(int32 Rule)
{
    if(Finale.Active || Shift.Day>4)return;
    const FString Key=FString::Printf(TEXT("broke_%d_%d"),Shift.Day,Rule);
    if(Shift.Clues.Contains(Key))return;
    // Two breaches of the same night stack: the second one arrives sooner.
    Haunt.Wait=OpenBreaks().IsEmpty()?14.f:7.f;
    Shift.Clues.Add(Key);
    DemoSound(TEXT("power_trip"),Player->GetActorLocation(),.4f);
    DemoSound(TEXT("chair_drag"),Player->GetActorLocation()+FVector(700,0,0),.5f);
    Record(TEXT("rule_broken"),Key);
    if(!Haunt.Live && !Threat && !ThreatPending)SaveCheckpoint();
}

bool ANRGameMode::Confessing() const
{
    return ComplaintView && !RulesView && !ComplaintPlanning && ComplaintWriting==INDEX_NONE && ComplaintEditing==INDEX_NONE && !OpenBreaks().IsEmpty();
}

int32 ANRGameMode::ConfessOption(int32 Choice) const
{
    const auto Open=OpenBreaks();
    if(Open.IsEmpty() || Choice<0 || Choice>2)return 0;
    const int32 Rule=FCString::Atoi(*Open[0].Right(1)),Slot=(Rule+Shift.Day)%3;
    if(Choice==Slot)return Rule;
    TSet<int32> Taken;for(const auto& Key:Open)Taken.Add(FCString::Atoi(*Key.Right(1)));
    int32 Skip=(Choice+3-Slot)%3; // 1 or 2: the first and second rule that was not broken
    int32 Last=0;
    for(int32 Step=1;Step<7;++Step){
        const int32 R=(Rule-1+Step*2)%7+1;
        if(Taken.Contains(R))continue;
        Last=R;if(--Skip==0)break;
    }
    return Last;
}

void ANRGameMode::Confess(int32 Choice)
{
    const int32 Rule=ConfessOption(Choice);
    if(!Rule)return;
    const FString Key=OpenBreaks()[0];
    if(FCString::Atoi(*Key.Right(1))!=Rule){
        Haunt.Refused=true;Haunt.Wait=FMath::Min(Haunt.Wait,4.f);
        DemoSound(TEXT("knock"),FVector(NRLayout::OfficeDoorX,-480,120),.6f);
        Record(TEXT("rule_denied"),Key);return;
    }
    Shift.Clues.Add(TEXT("owned_")+Key);
    FComplaintRow Row;
    Row.Source=TEXT("broke_")+Key;Row.Time=ComplaintClock();Row.Room=FString::Printf(TEXT("수칙 %d번"),Rule);
    Row.Content=Owned[Rule-1];Row.Written=true;Row.InkChars=Row.Time.Len()+Row.Room.Len()+Row.Content.Len()+6;
    ComplaintLog.Rows.Add(Row);
    Haunt.Refused=false;
    if(OpenBreaks().IsEmpty())EndHaunt();
    Page=ComplaintLogText(true);
    DemoSound(TEXT("power_return"),Player->GetActorLocation(),.3f);
    Record(TEXT("rule_owned"),Key);SaveCheckpoint();
}

void ANRGameMode::EndHaunt()
{
    if(Haunt.Chase){Threat=false;ApplyLightState(PowerOut);}
    if(Haunt.Live && Ghost)Ghost->SetActorHiddenInGame(true);
    Haunt.Live=Haunt.Chase=false;Haunt.Notice=Haunt.Lost=0;
    Haunt.Wait=FMath::Max(16.f,48.f-12.f*OpenBreaks().Num());
}

bool ANRGameMode::HauntSees() const
{
    const FVector At=Player->GetActorLocation(),From=Ghost->GetActorLocation();
    if(NRLayout::InOffice(At) || FMath::Abs(At.Z-From.Z)>120)return false;
    const float Range=(Player->LightOn?1300.f:900.f)-(Player->bIsCrouched?350.f:0.f);
    const FVector Delta=At-From;
    if(Delta.Size2D()>Range)return false;
    if(Delta.Size2D()>220 && FVector::DotProduct(Delta.GetSafeNormal2D(),Ghost->GetActorForwardVector())<.2f)return false;
    FHitResult Hit;FCollisionQueryParams Q;Q.AddIgnoredActor(Ghost);Q.AddIgnoredActor(Player);
    return !GetWorld()->LineTraceSingleByChannel(Hit,From+FVector(0,0,60),Player->Camera->GetComponentLocation(),ECC_Visibility,Q);
}

bool ANRGameMode::TrySpawnHaunt()
{
    const FVector At=Player->GetActorLocation();
    int32 Floor=FloorOf(Player);
    if(Floor==INDEX_NONE)return false;
    // From the office it is heard and seen on the monitors, one floor up.
    if(NRLayout::InOffice(At))Floor=1;
    const bool Same=Floor==FloorOf(Player);
    for(const float X:{At.X<(WestEnd+EastEnd)/2?EastEnd:WestEnd,At.X<(WestEnd+EastEnd)/2?WestEnd:EastEnd}){
        const FVector Spot(X,NRLayout::CorridorY,Floor*NRLayout::FloorHeight+90);
        const FVector To=Spot-At;
        if(Same && (To.Size2D()<900 || (To.Size2D()<1500 && FVector::DotProduct(To.GetSafeNormal(),Player->Camera->GetForwardVector())>.3f)))continue;
        SaveCheckpoint(); // The visit always starts out of reach, so a retry resumes here.
        Haunt.Live=true;Haunt.Notice=0;Haunt.Goal=X==WestEnd?EastEnd:WestEnd;Haunt.Drag=0;
        Ghost->SetActorLocation(Spot);Ghost->SetActorRotation(FRotator(0,Haunt.Goal>X?0:180,0));Ghost->SetActorHiddenInGame(false);
        if(GhostVisual){
            GhostVisual->PlayAnimation(LoadObject<UAnimSequence>(nullptr,TEXT("/Game/PrototypeAssets/Cinder/A_CinderWalk.A_CinderWalk")),true);
            GhostVisual->SetPlayRate(StalkSpeed/WalkClipSpeed);
        }
        Record(TEXT("encounter"),TEXT("rule_haunt"));
        return true;
    }
    return false;
}

void ANRGameMode::TickHaunt(float D)
{
    if(!Player || !Ghost || Finale.Active || Shift.Day>4)return;
    if(Haunt.Live && (ThreatPending || DreamActive || PowerOut)){EndHaunt();return;}
    if(Threat || Paused || Dead || Finished || (!Page.IsEmpty() && !CCTVView) || ConversationLocked())return;
    D=FMath::Clamp(D,0.f,.1f);
    if(Haunt.Live){
        const FVector From=Ghost->GetActorLocation(),Goal(Haunt.Goal,From.Y,From.Z);
        Ghost->SetActorLocation(FMath::VInterpConstantTo(From,Goal,D,StalkSpeed));
        if((Haunt.Drag-=D)<=0){Haunt.Drag=3.2f;DemoSound(TEXT("chair_drag"),From,.6f);}
        if((Haunt.Step-=D)<=0){Haunt.Step=.62f;PlayFootstep(true,From-FVector(0,0,80));}
        Haunt.Notice=HauntSees()?Haunt.Notice+D:FMath::Max(0.f,Haunt.Notice-D);
        if(Haunt.Notice>=.7f){
            Haunt.Chase=true;Haunt.Lost=0;Threat=true;ThreatTime=1.2f;GhostSpeed=0;GhostRouteTime=0;GhostStepTime=.2f;
            if(GhostVisual){GhostVisual->PlayAnimation(ChairRunClip?ChairRunClip:LoadObject<UAnimSequence>(nullptr,TEXT("/Game/PrototypeAssets/Cinder/A_CinderRun.A_CinderRun")),true);GhostVisual->SetPlayRate(0);}
            Record(TEXT("encounter"),TEXT("rule_chase"));
        }else if(FMath::Abs(From.X-Haunt.Goal)<5)EndHaunt();
        return;
    }
    const bool Night=Shift.Mid() && Shift.Has(*FString::FromInt(Shift.Day));
    const FVector At=Player->GetActorLocation();
    // Rule 1: the call is written down before the round starts.
    if(Night && At.Z<260 && At.Y>-400)
        for(const auto& Row:ComplaintLog.Rows)if(Row.Source==FString::Printf(TEXT("shift_%d"),Shift.Day) && !Row.Written){BreakRule(1);break;}
    if(NightEvent.Kind || ThreatPending || DreamActive || PowerOut || EndingPending || IntroCallPending || !IntroComplete || Rescue.Pending ||
       !Travel.Path.IsEmpty() || CrawlTime>=0 || WitnessUntil>0 || (Shift.Day==1 && (!PowerRepaired || PhoneStage>=3)))return;
    if(Night){TickLures(D);if(Haunt.Voice>0)return;}
    if(OpenBreaks().IsEmpty() || !Ghost->IsHidden())return;
    if((Haunt.Wait-=D)<=0 && !TrySpawnHaunt())Haunt.Wait=2;
}

void ANRGameMode::TickLures(float D)
{
    const FVector At=Player->GetActorLocation();
    const bool Corridor=At.X>365 && At.X<3400 && At.Y<-80 && At.Y>-190;
    const int32 Floor=FloorOf(Player);
    Haunt.Night+=D;
    // Rule 4: something down the corridor calls. Saying nothing is always enough.
    if(Haunt.Voice>0){
        Haunt.Voice-=D;
        if(Haunt.Voice<=0)DemoSound(TEXT("distant_steps"),Haunt.VoiceAt,.4f);
        return;
    }
    const FString Called=FString::Printf(TEXT("called_%d"),Shift.Day);
    if(Haunt.Night>90 && Corridor && Floor!=INDEX_NONE && SubtitleLines.IsEmpty() && !ResidentConversationDoor.IsValid() && !Player->Focus && !Haunt.Lure.IsValid() && !Shift.Clues.Contains(Called)){
        Shift.Clues.Add(Called);Haunt.Voice=8;
        const float Side=Player->Camera->GetForwardVector().X>0?-1.f:1.f;
        Haunt.VoiceAt=FVector(FMath::Clamp(At.X+Side*900,WestEnd,EastEnd),NRLayout::CorridorY,At.Z);
        DemoSound(TEXT("breath_near"),Haunt.VoiceAt,.7f);
        Message(TEXT("“총무님.”\n“거기 계시죠? 대답 좀 해 보세요.”"),2.5f,TEXT("등 뒤 복도"));
        Record(TEXT("lure"),Called);return;
    }
    // Rule 2: a vacant room knocks as the player passes it.
    if(auto* Door=Haunt.Lure.Get()){
        const float Was=Haunt.LureTime;Haunt.LureTime+=D;
        if(FMath::FloorToInt(Was/4)!=FMath::FloorToInt(Haunt.LureTime/4))DemoSound(TEXT("knock"),Door->Home+FVector(0,30,120),.7f);
        if(Haunt.LureTime>24){DemoSound(TEXT("metal_rattle"),Door->Home+FVector(0,30,100),.5f);Haunt.Lure.Reset();}
        return;
    }
    const FString Heard=FString::Printf(TEXT("lure_%d"),Shift.Day),Id=LureDoor(Floor,Shift.Day);
    if(Haunt.Night<35 || !Corridor || Id.IsEmpty() || Shift.Clues.Contains(Heard))return;
    for(auto* P:Props)if(P->Id==Id && !P->Open && FVector::Dist2D(P->Mesh->Bounds.Origin,At)<420){
        Shift.Clues.Add(Heard);Haunt.Lure=P;Haunt.LureTime=0;
        DemoSound(TEXT("knock"),P->Home+FVector(0,30,120),.8f);Record(TEXT("lure"),Id);break;
    }
}

bool ANRGameMode::AnswerVoice()
{
    if(Haunt.Voice<=0 || Player->Focus)return false;
    Haunt.Voice=0;
    DemoSound(TEXT("breath_near"),Player->GetActorLocation()-Player->GetActorForwardVector()*60,1.f);
    Message(TEXT("“…거기 계셨네요.”"),2.5f,TEXT("등 뒤 복도"));
    BreakRule(4);return true;
}

// Runs ahead of the night's own handling and returns true only when it consumed the use.
bool ANRGameMode::UseRuleTarget(ANRProp* P)
{
    if(Finale.Active || Shift.Day>4 || IntroCallPending || !IntroComplete)return false;
    if(P->Id==TEXT("sealed_panel") || P->Id==TEXT("west_jamb") || P->Id==TEXT("final_seal") || P->Id.StartsWith(TEXT("door_arch_escape_")))BreakRule(6);
    if(!Shift.Mid())return false;
    if(P==Haunt.Lure.Get()){
        Haunt.Lure.Reset();P->SetDoor(true);
        Message(TEXT("방 안에는 아무도 없다."),2.5f);
        BreakRule(2);return true;
    }
    if(P->Open && (P->Id==TEXT("door_106") || P->Id==TEXT("door_201"))){P->SetDoor(false);return true;}
    return false;
}

bool ANRGameMode::RoomLeftOpen() const
{
    for(auto* P:Props)if(P->Open && P->Id.StartsWith(TEXT("door_")) && FCString::Atoi(*P->Id.RightChop(5))>100)return true;
    return false;
}

FString ANRGameMode::HauntObjective() const
{
    if(Haunt.Chase)return TEXT("들켰다. 관리실이나 다른 층으로 피하자.\nShift를 누르면 달릴 수 있다.");
    if(Haunt.Live && Player && FMath::Abs(Player->GetActorLocation().Z-Ghost->GetActorLocation().Z)<160)return TEXT("무언가 복도를 걸어온다.\n불을 끄고 다른 방이나 층으로 피하자.");
    return {};
}

void ANRGameMode::RulesTest()
{
    int32 Failures=0;
    auto Check=[&](bool OK,const TCHAR* What){if(!OK)++Failures;UE_LOG(LogTemp,Display,TEXT("NR_RULES %s %s"),OK?TEXT("PASS"):TEXT("FAIL"),What);};
    auto Find=[this](const TCHAR* Id)->ANRProp*{for(auto* P:Props)if(P->Id==Id && !P->IsHidden())return P;return nullptr;};
    auto Clear=[&]{StopVoice();SubtitleLines.Reset();SubtitleIndex=0;MessageTime=0;Notice.Empty();Page.Empty();EndResidentConversation();CloseComplaintLog();SpeakingToResident=false;};
    auto Put=[this](FVector At){Player->SetActorLocation(At);Player->GetCharacterMovement()->StopMovementImmediately();};
    auto Run=[&](float Seconds,TFunction<bool()> Until){for(float T=0;T<Seconds && !Until();T+=.05f){TickHaunt(.05f);TickThreat(.05f);}return Until();};
    auto Night=[&](int32 Day){
        Evidence.Reset();ComplaintLog=FComplaintState();Shift=FShift();Shift.Day=Day-1;RoundFiled=true;ReadRules=true;NextNight();Clear();
        Use(Find(TEXT("phone")));Clear();
    };
    auto Write=[&](const TCHAR* Room){
        OpenComplaintLog();int32 I=INDEX_NONE;
        if(ComplaintLog.Rows.IsValidIndex(ComplaintEditing))I=ComplaintLog.Rows[ComplaintEditing].Rooms.IndexOfByPredicate([&](const FString& R){return R.StartsWith(Room);});
        Check(I!=INDEX_NONE,TEXT("night call leaves a blank line with the expected room"));
        SelectComplaint(I);SelectComplaint(0);TickComplaintLog(10);
    };
    const FVector Office=NRLayout::OfficePoint(FVector(85,-395,90)),Hall(900,NRLayout::CorridorY,410),Kitchen(1302.5f,-600,410);
    auto Live=[this]{return Haunt.Live;};auto Chase=[this]{return Haunt.Chase;};

    for(const TPair<int32,const TCHAR*>& C:{TPair<int32,const TCHAR*>(2,TEXT("203")),TPair<int32,const TCHAR*>(3,TEXT("307")),TPair<int32,const TCHAR*>(4,TEXT("203"))}){
        Night(C.Key);Write(C.Value);Check(OpenBreaks().IsEmpty(),TEXT("correct receipt keeps rule one"));Clear();
    }
    Night(2);Write(TEXT("203"));Clear();
    Shift.Clues.Add(TEXT("called_2"));Shift.Clues.Add(TEXT("lure_2"));Put(Hall);
    Check(!Run(150,Live),TEXT("a clean night never brings the caretaker"));

    Use(Find(TEXT("door_arch_escape_1")));Clear();Use(Find(TEXT("door_arch_escape_1")));Clear();
    Check(OpenBreaks().Num()==1,TEXT("touching the west door breaks rule six once"));
    Player->GetController()->SetControlRotation(FRotator(0,180,0));
    Check(Run(60,Live) && !Ghost->IsHidden() && FMath::Abs(Ghost->GetActorLocation().Z-410)<1,TEXT("the caretaker walks the player's floor"));
    Check(FVector::Dist2D(Ghost->GetActorLocation(),Player->GetActorLocation())>850,TEXT("it starts out of reach"));
    Check(Run(40,Chase) && Threat,TEXT("standing in the corridor starts a chase"));
    Check(Run(40,[this]{return Dead;}),TEXT("being reached is fatal"));
    RestoreCheckpoint();Clear();
    Check(!Dead && !Threat && !Haunt.Live && Ghost->IsHidden() && OpenBreaks().Num()==1,TEXT("retry is safe but the breach remains"));

    Put(Hall);Run(60,Live);Run(40,Chase);Put(Office);
    Check(Run(5,[this]{return !Threat;}) && !Dead && Ghost->IsHidden(),TEXT("the office ends a chase"));
    Put(Hall);Run(90,Live);Put(Kitchen);
    Check(!Run(35,Chase) && !Dead,TEXT("leaving the corridor lets it walk past"));
    Put(Hall);Run(90,Live);Run(40,Chase);Put(Kitchen);
    auto* Door=Find(TEXT("door_arch_shower_1"));if(Door){Door->SetDoor(false);Door->Tick(1);}
    Run(30,[this]{return !Threat;});
    UE_LOG(LogTemp,Display,TEXT("NR_RULES_NOTE hide_mid_chase dead=%d"),Dead);
    if(Dead)RestoreCheckpoint();
    Clear();Put(Office);OpenComplaintLog();
    Check(Confessing(),TEXT("the ledger asks which rule was broken"));
    int32 Right=INDEX_NONE;TSet<int32> Options;for(int32 I=0;I<3;++I){Options.Add(ConfessOption(I));if(ConfessOption(I)==6)Right=I;}
    Check(Right!=INDEX_NONE && Options.Num()==3,TEXT("one of three distinct rules is right"));
    SelectComplaint((Right+1)%3);Check(OpenBreaks().Num()==1 && Haunt.Refused,TEXT("a wrong entry settles nothing"));
    SelectComplaint(Right);
    Check(OpenBreaks().IsEmpty() && ComplaintLog.Rows.Last().Room.Contains(TEXT("6번")) && !Haunt.Live,TEXT("the right entry settles it and stays in the ledger"));
    Clear();Put(Hall);Check(!Run(150,Live),TEXT("it does not return after the entry"));

    for(int32 Floor=0;Floor<3;++Floor){
        // Fatal when ignored, survivable when the player runs for the open east stairs.
        for(const bool Flee:{false,true}){
            Night(2);Write(TEXT("203"));Clear();Shift.Clues.Add(TEXT("called_2"));Shift.Clues.Add(TEXT("lure_2"));
            const float Z=90+320*Floor;Put(FVector(2000,NRLayout::CorridorY,Z));SaveCheckpoint();BreakRule(6);
            Player->GetController()->SetControlRotation(FRotator::ZeroRotator);Haunt.Wait=0;TickHaunt(.05f);
            Ghost->SetActorLocation(FVector(420,NRLayout::CorridorY,Z));Ghost->SetActorRotation(FRotator::ZeroRotator);Haunt.Goal=3300;
            Check(Run(20,Chase),TEXT("noticed on this floor"));
            bool Out=false;
            for(float T=0;T<20 && !Dead && !Out;T+=.05f){
                if(Flee){const float X=Player->GetActorLocation().X+350*.05f;Out=X>3610;Put(FVector(X,NRLayout::CorridorY,Z));}
                TickThreat(.05f);
            }
            Check(Flee?Out && !Dead:Dead,Flee?TEXT("running reaches the stairs"):TEXT("standing still is fatal on every floor"));
            if(Dead)RestoreCheckpoint();
            Clear();EndHaunt();
        }
    }
    Night(2);Write(TEXT("203"));Clear();Shift.Clues.Add(TEXT("lure_2"));Put(Hall);
    Shift.Clues.Remove(TEXT("called_2"));Player->Focus=nullptr;Haunt.Night=100;
    Check(Run(5,[this]{return Haunt.Voice>0;}),TEXT("a voice calls in the corridor"));Clear();
    Run(12,[this]{return Haunt.Voice<=0;});Check(OpenBreaks().IsEmpty(),TEXT("silence keeps rule four"));
    Shift.Clues.Remove(TEXT("called_2"));Haunt.Night=100;Run(5,[this]{return Haunt.Voice>0;});AnswerVoice();Clear();
    Check(OpenBreaks().Num()==1,TEXT("answering breaks rule four"));

    Night(2);Write(TEXT("203"));Clear();Shift.Clues.Add(TEXT("called_2"));
    auto* Lure=Find(TEXT("door_201"));Put(FVector(Lure->Mesh->Bounds.Origin.X,NRLayout::CorridorY,410));Haunt.Night=40;
    Check(Run(3,[this]{return Haunt.Lure.IsValid();}),TEXT("a vacant room knocks"));
    Use(Lure);Clear();Check(Lure->Open && OpenBreaks().Num()==1,TEXT("opening it breaks rule two"));
    Check(RoomLeftOpen(),TEXT("an open room is seen at handover"));
    FinaleConfirm=3;Page=TEXT("인계");ConfirmFinale();NextNight();Clear();
    Check(OpenBreaks().Num()==2 && Shift.Has(TEXT("broke_3_7")),TEXT("unsettled breaches and the open room follow into the next night"));

    Night(2);Write(TEXT("모름"));Clear();Check(Shift.Has(TEXT("broke_2_1")),TEXT("a wrong receipt breaks rule one"));
    Night(3);Put(FVector(900,NRLayout::CorridorY,90));TickHaunt(.05f);Check(Shift.Has(TEXT("broke_3_1")),TEXT("leaving without writing breaks rule one"));
    UE_LOG(LogTemp,Display,TEXT("NR_RULES_COMPLETE failures=%d"),Failures);
    FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);
}
