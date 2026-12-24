#include "NRGame.h"
#include "NRDoyunNote.h"
#include "Camera/CameraComponent.h"
#include "Widgets/Layout/SScrollBox.h"
#include "HAL/PlatformMisc.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"

namespace
{
// Use the same conditions for the handover, the notebook, and the actual tool unlock.
struct FWestSurvey
{
    bool Account, Former, Current, Referral, Started;
    explicit FWestSurvey(const ANRGameMode::FShift& S)
        : Account(S.Has(TEXT("ledger")) || S.Has(TEXT("west_105"))),
          Former(S.Has(TEXT("west_jamb")) || S.Has(TEXT("west_scan"))),
          Current(S.Has(TEXT("west_exit"))),
          Referral(S.Has(TEXT("part")) || S.Has(TEXT("west_panel"))),
          Started(Account || Former || Current || Referral) {}
    bool Complete() const {return Account && Former && Current;}
    FString Summary(bool Tools) const
    {
        if(!Started)return {};
        if(Complete())return Tools?TEXT("서편 대조 완료  /  정비 공구 인수\n"):
            TEXT("서편 대조 완료  /  정비 공구 미수령 · 옥상 계단실\n");
        if(!Account)return Current?TEXT("서편 비상문  /  창고 인계 장부와 대조하지 못했다.\n"):
            Referral?TEXT("서편 철물  /  105호에 내력을 묻지 못했다.\n"):TEXT("서편 벽  /  문이 있던 자리인지 확인하지 못했다.\n");
        if(!Former && !Current)return TEXT("서편 이설 기록  /  옛 문 자리와 지금 문을 확인하지 못했다.\n");
        if(!Former)return TEXT("서편 이설 기록  /  창가 쪽 옛 문 자리가 미확인이다.\n");
        return TEXT("서편 이설 기록  /  지금 비상문 쪽은 아직 확인하지 못했다.\n");
    }
};
}

void ANRGameMode::CheckWestRoute()
{
    if(Shift.Day!=2 || Shift.Has(TEXT("west_route")) || !FWestSurvey(Shift).Complete())return;
    Shift.Clues.Add(TEXT("west_route"));
    Shift.Notes+=TEXT("서편 대조  /  막힌 문틀과 지금의 비상문은 서로 다른 자리다.\n"
                      "옥상 출입문 옆 정비함에서 미리 공구를 챙길 수 있다.\n");
    ApplyFinaleWorld();
    Record(TEXT("night_clue"),TEXT("west_route"));
}

void ANRGameMode::NextNight()
{
    Shift.ListenSeconds=0;
    ++Shift.Day;
    if(Shift.Day==5){StartFinale();return;}
    ResetNight();
    // Fourth shift supply delivery. Reuse the measured starting drawer and its own item.
    const bool Restock=Shift.Day==4 && Player->Cartridges==0 && Player->UVRemaining<10 && Collected.Contains(TEXT("cart_start"));
    if(Restock)for(auto* Drawer:Props)if(Drawer->Sliding && Drawer->StoredItem && Drawer->StoredItem->Id==TEXT("cart_start")){
        auto* Spare=Drawer->StoredItem;Collected.Remove(Spare->Id);
        Drawer->SetDoor(false);Drawer->Tick(1.f);Spare->SetActorLocation(Spare->Home);
        Spare->SetActorHiddenInGame(true);Spare->SetActorEnableCollision(false);break;
    }
    Shift.Notes+=FString::Printf(TEXT("\nDAY %d  /  당직 수첩\n"),Shift.Day);
    ApplyFinaleWorld();TickRescueLatch(0);
    for(auto* P:Props){
        if(P->Id==TEXT("door_office"))P->SetDoor(true);
        if(P->Id==TEXT("recent_washer"))P->Caption=TEXT("옥상 세탁기 급수 밸브");
        if(P->Id==TEXT("final_seal"))P->Caption=TEXT("비상문 봉인 점검");
    }
    Page=Shift.Day==2?TEXT("둘째 밤  /  천장에서 내리는 비\n\n어제 장부를 말려 놓았는데 203호 칸만 젖어 있다.\n관리실 전화가 울린다."):
        Shift.Day==3?TEXT("셋째 밤  /  두 번 울리는 전화\n\n수화기를 들기도 전에 105호 정숙 씨 목소리가 샌다.\n발신 표시에는 307이 떠 있다."):
        TEXT("넷째 밤  /  교체한 후드\n\n관리인이 남긴 문자 한 통.\n‘주방 공사 영수증 보이면 버려요. 묵은 거니까.’");
    if(Shift.Day==2 && (Evidence.Contains(TEXT("resident_203_safe")) || Evidence.Contains(TEXT("resident_203")) || Shift.Has(TEXT("case_01_verified")))){
        const FString Memo=TEXT("203호 민서  /  어제 와 주셔서 고맙습니다. 오늘은 야식 먹으러 2층 주방에 가요. 방은 잠가 뒀어요.");
        Page+=TEXT("\n\n")+Memo;Shift.Notes+=Memo+TEXT("\n");Shift.Clues.Add(TEXT("meal_note"));
    }
    if(Shift.Day==3 && Shift.Has(TEXT("pipe_reply"))){
        const FString Memo=TEXT("야간 녹화기  /  어젯밤에 표시해 둔 구간의 감지 기록이다.\n"
            "03:14:07   3층 복도  CAM 06\n03:14:07   관리실  CAM 01\n두 화면에 찍힌 시각이 같다.");
        Page+=TEXT("\n\n")+Memo;Shift.Notes+=Memo+TEXT("\n");
    }
    if(Shift.Day==4 && Shift.Has(TEXT("west_route"))){
        Page+=Shift.Has(TEXT("tools"))?TEXT("\n\n둘째 밤 수첩  /  미리 챙긴 공구를 들고 나왔다."):
            TEXT("\n\n둘째 밤 수첩  /  서편 비상문 공구는 옥상 계단실 벽에 있다.");
        Shift.Notes+=Shift.Has(TEXT("tools"))?TEXT("서편 정비함  /  둘째 밤에 받은 공구를 챙겼다.\n"):
            TEXT("서편 비상문 표기  /  옥상 계단실에 공구 보관. 수령 전.\n");
    }
    if(Restock){Page+=TEXT("\n\n보급 메모  /  관리실 책상 서랍에 UV 카트리지 한 개 넣어 뒀습니다.");Shift.Notes+=TEXT("관리실 책상 서랍  /  UV 한 개 보충.\n");}
    if(Shift.Day==2 && Evidence.Contains(TEXT("final_call")))BreakRule(5);
    if(Shift.Has(*FString::Printf(TEXT("left_open_%d"),Shift.Day-1)))BreakRule(7);
    if(!OpenBreaks().IsEmpty())Page+=TEXT("\n\n책상 위 장부가 펼쳐져 있다. 어긴 수칙을 적을 칸이 비어 있다.");
    if(DocumentScroll)DocumentScroll->ScrollToStart();
    SaveCheckpoint();Record(TEXT("chapter"),FString::FromInt(Shift.Day));
}

FString ANRGameMode::ShiftObjective() const
{
    if(!Shift.Has(*FString::FromInt(Shift.Day)))return TEXT("관리실 전화를 받자.");
    if(Shift.Day==2){
        if(!Shift.Has(TEXT("wet")))return TEXT("2층 샤워실을 확인하자.");
        if(!Shift.Has(TEXT("pipe")))return TEXT("2층 주방 조리대 아래를 살피자.");
        if(!Shift.Has(TEXT("voice")))return TEXT("203호에서 응답이 있는지 듣자.");
        if(Shift.Has(TEXT("part")) && Shift.Has(TEXT("washer")) && !Shift.Has(TEXT("repair")))return TEXT("2층 조리대에서 패킹을 교체하자.");
        if(!Shift.Has(TEXT("repair")))return TEXT("209호와 옥상 세탁기를 확인하자.\n보류는 관리실 PC에서.");
        if(Shift.Has(TEXT("pipe_upper")) && !Shift.Has(TEXT("pipe_reply")))return TEXT("203호 문을 두드리기 전에 잠시 들어 보자.\n관리실 PC에서 인계할 수 있다.");

        if(!Shift.Has(TEXT("knock_pact")) && Shift.Has(TEXT("minseo_before")))
            return TEXT("주방에 있던 민서도 들었을까?\n관리실 PC에서 인계할 수 있다.");
        if(!Shift.Has(TEXT("pipe_upper")))return TEXT("3층 샤워실 문 앞에서 귀를 기울여 보자.\n관리실 PC에서 바로 인계할 수도 있다.");
    }
    if(Shift.Day==3){
        if(!Shift.Has(TEXT("105")))return TEXT("105호에서 들린 목소리를 확인하자.");
        if(!Shift.Has(TEXT("port")))return TEXT("관리실 반환 단자를 살피자.");
        if(!Shift.Has(TEXT("note")) && !Shift.Has(TEXT("overlap"))){
            if(Shift.Has(TEXT("return_cut")))return TEXT("302호에 남은 도윤의 기록을 찾자.");
            return Shift.Has(TEXT("cam06_return"))?TEXT("관리실 감지 시각을 대조하자.\n302호에도 기록이 남아 있다."):TEXT("302호 쪽지나 3층 복도 영상을 확인하자.");
        }
        if(!Shift.Has(TEXT("box")))return TEXT("307호 문턱과 회선함을 살피자.\n미확인 보고는 관리실 PC에서.");
    }
    if(Shift.Day==4){
        if(!Shift.Has(TEXT("hood")))return TEXT("3층 주방 조리대를 살피자.");
        if(!Shift.Has(TEXT("receipt")))return TEXT("310호에서 공사 기록을 찾자.");
        if(Shift.Has(TEXT("found")) && !Shift.Has(TEXT("saved")) && !Shift.Has(TEXT("late")))return Shift.Has(TEXT("repair"))?TEXT("주방 문을 열고 민서를 안내하자."):TEXT("샤워실 바깥 걸쇠를 풀자.");
        if(!Shift.Has(TEXT("saved")) && !Shift.Has(TEXT("late")))return TEXT("3층에서 민서의 두드리는 소리를 찾자.");
        if(Shift.Has(TEXT("tools")) && !Shift.Has(TEXT("seal")))return TEXT("3층 서편 비상문 봉인을 살피자.");
        if(!Shift.Has(TEXT("seal")))return TEXT("옥상 공구와 3층 비상문을 살피자.\n점검 전에도 인계할 수 있다.");
    }
    return TEXT("관리실 PC에서 근무를 인계하자.");
}

bool ANRGameMode::UseShift(ANRProp* P)
{
    const FString& Id=P->Id;
    const int32 Day=Shift.Day;
    const FString Call=FString::FromInt(Day);
    const bool Counter=Id==TEXT("counter") && FMath::Abs(P->GetActorLocation().Z-(Day==2?320:640))<110;
    auto Read=[&](FString Key,FString Line){
        if(!Shift.Clues.Contains(Key)){
            Shift.Clues.Add(Key);Shift.Notes+=Line+TEXT("\n\n");Record(TEXT("night_clue"),Key);
            if(Key==TEXT("tools") || Key==TEXT("box") || Key==TEXT("seal"))ApplyFinaleWorld();
        }
        Page=Line;if(DocumentScroll)DocumentScroll->ScrollToStart();
        return true;
    };
    auto Speak=[&](const TCHAR* Key,const TCHAR* Speaker,const TCHAR* Lines,const TCHAR* DoorKey,float Hold=2.f){
        Read(Key,FString(Speaker)+TEXT("\n")+Lines);
        Page.Empty();
        Message(Lines,Hold,Speaker);
        BeginResidentConversation(DoorKey);
        return true;
    };
    if(Id==TEXT("phone")){BeginComplaintDialogue(TEXT("shift_")+Call);FinishComplaintDialogue();}
    if(Id==TEXT("phone") && Day==4 && Shift.Has(TEXT("knock_pact"))){
        FString Line=TEXT("민서  /  휴대전화\n“총무님, 3층이에요. 문 앞에서 기다려요. 주방에서 약속한 거… 열쇠, 아직 있어요.”");
        if(Shift.Has(TEXT("case_03_verified")))Line+=TEXT("\n“지우가 녹음한 그 목소리도 여기 있어요.”");
        Line+=Shift.Has(TEXT("repair"))?TEXT("\n“기름 타는 냄새가 나요.”"):TEXT("\n“발밑에 물이 차요.”");
        return Read(Call,Line);
    }
    if(Id==TEXT("phone") && Day==4 && Shift.Has(TEXT("case_03_verified")))
        return Read(Call,Shift.Has(TEXT("repair"))?TEXT("민서  /  휴대전화\n“저번에 지우가 녹음한 거 들었죠? 같은 소리 나도 따라오지 마세요. 저 밥 냄새 나는 데 있어요.”"):TEXT("민서  /  휴대전화\n“지우가 녹음한 목소리가 또 들려요. 여기선 물이 잘 안 빠져요. 문틀에 뭔가 걸렸어요.”"));
    if(Id==TEXT("phone") && Day==4 && Shift.Has(TEXT("repair")))
        return Read(Call,TEXT("민서  /  휴대전화\n“3층에 올라왔는데 제 목소리가 복도 끝에서 들려요. 밥 냄새 나는 데서 기다릴게요. 두 번씩 칠게요.”"));
    if(Id==TEXT("phone") && Day==2 && !Shift.Has(TEXT("meal_note")))
        return Read(Call,TEXT("민서  /  휴대전화\n“샤워실에서 물이 거꾸로 올라와요. 지금 제 방에 누가 있어요? 문은 잠가 놨는데…”"));
    if(Id==TEXT("phone"))return Read(Call,Day==2?TEXT("민서  /  휴대전화\n“샤워실에서 물이 거꾸로 올라와요. 저 지금 주방이에요. 제 방에는 아무도 없어요.”"):
        Day==3?TEXT("발신 307  /  정숙의 목소리\n“총무님, 나 105호야. 307호 안에서 문 닫고 다시 걸어 줘요. 전에도 그렇게 했잖아.”"):
        TEXT("민서  /  휴대전화\n“3층에 왔는데 문이 안 열려요. 목소리 따라오지 마세요. 두 번씩 칠게요.”"));
    if(Id==TEXT("complaint_log")){OpenComplaintLog();return true;}
    if(Id==TEXT("roster")){
        const bool Ready=Shift.Clues.Contains(Call) && (Day==2?(Shift.Has(TEXT("wet")) && Shift.Has(TEXT("pipe")) && Shift.Has(TEXT("voice"))):
            Day==3?(Shift.Has(TEXT("105")) && Shift.Has(TEXT("port")) && (Shift.Has(TEXT("note")) || Shift.Has(TEXT("overlap")))):
            (Shift.Has(TEXT("hood")) && Shift.Has(TEXT("receipt")) && (Shift.Has(TEXT("saved")) || Shift.Has(TEXT("late")))));
        if(!Ready){Page=ShiftObjective();return true;}
        FString Pending=EventHint(true);
        if(Day==2){
            Pending+=TEXT("203호 문 안쪽   /   민서 목소리\n");
            Pending+=Shift.Has(TEXT("minseo_before")) || Shift.Has(TEXT("minseo_after"))?
                TEXT("2층 주방   /   민서와 직접 대화\n\n"):TEXT("민서 대면 위치   /   미확인\n\n");
            if(Shift.Has(TEXT("pipe_reply")))Pending+=TEXT("야간 녹화기  /  배관 소리가 난 시각을 표시했다. 다음 근무에 대조.\n\n");
            else if(Shift.Has(TEXT("pipe_upper")))Pending+=TEXT("3층 샤워실  /  아래층에서 돌아온 소리는 확인하지 못했다.\n\n");
            if(Shift.Has(TEXT("knock_pact")))
                Pending+=TEXT("민서와 정한 신호   /   두 번 두드린 뒤 열쇠로 긁기\n\n");
            else if(Shift.Has(TEXT("minseo_before")))
                Pending+=TEXT("203호에서 들은 말을 주방의 민서에게 아직 묻지 않았다.\n\n");
        }
        if(Day==2)Pending+=FWestSurvey(Shift).Summary(Shift.Has(TEXT("tools")));
        FinaleConfirm=3;
        Page=Pending+FString(TEXT("근무 인계  /  "))+(Day==2?(Shift.Has(TEXT("repair"))?TEXT("누수 수리 완료"):TEXT("누수 수리 보류")):
            Day==3?(Shift.Has(TEXT("box"))?TEXT("회선함 확인"):TEXT("회선함 미확인")):
            (Shift.Has(TEXT("saved"))?TEXT("민서 구조"):TEXT("민서 미구조")))+TEXT("\n\n야간수칙 7번  /  객실 문은 모두 닫았는가?\n\n[Enter] 인계 확정    [Esc] 돌아가 더 조사한다.");
        return true;
    }
    if(!Shift.Clues.Contains(Call)){
        if(Id==TEXT("door_office"))return false;
        Page=TEXT("관리실에서 전화가 울린다.");return true;
    }
    if(Id==TEXT("final_tools") && Shift.Has(TEXT("tools"))){
        Page=TEXT("옥상 정비함  /  걸이에 공구 자국만 남았다.");
        return true;
    }
    if(Id==TEXT("cctv_power")){
        MonitorOff=!MonitorOff;LiveCCTV();Page=MonitorOff?TEXT("모니터 꺼짐"):TEXT("모니터 켜짐");
        if(Day==3 && MonitorOff && !Shift.Has(TEXT("overlap")) && !Shift.Has(TEXT("return_cut"))){
            if(NightEvent.Kind==7 || NightEvent.Kind==8)ResetEvent();
            return Read(TEXT("return_cut"),TEXT("03:14   신호 끊김\n\n모니터 전원 차단. 복구 뒤에도 03:14 영상은 남지 않았다."));
        }
        return true;
    }
    if(Id==TEXT("cctv") || Id.StartsWith(TEXT("cctv_display_"))){
        if(MonitorOff){Page=TEXT("모니터 전원이 꺼져 있다.");return true;}
        if(Day==4)Read(TEXT("recent4"),Shift.Has(TEXT("repair"))?TEXT("3층 복도 / 최근 감지  건너편 주방으로 들어가는 사람."):TEXT("3층 복도 / 최근 감지  샤워실 쪽으로 뛰어가는 사람."));
        else if(Day==3){
            if(Shift.Has(TEXT("overlap")))Page=TEXT("03:14:07   관리실   수신\n03:14:07   307호   발신\n03:14:07   관리실   수신");
            else if(Shift.Has(TEXT("return_cut")))Page=TEXT("03:14   신호 끊김   /   이후 정상 녹화");
            else if(Shift.Has(TEXT("cam06_return")))Page=TEXT("03:14:07   CAM 06   307호 앞\n03:14:07   CAM 01   관리실 동작 감지");
            else Page=TEXT("03:14:00   CAM 06   동작 감지\n03:14:00   CAM 06   시각 동기화 실패");
        }
        else Page=TEXT("실시간 감시 화면");
        CCTVView=true;LiveCCTV();return true;
    }
    if(Day==2){
        if(Id==TEXT("final_tools") && Shift.Has(TEXT("west_route")))
            return Read(TEXT("tools"),TEXT("서편 정비함  /  봉인 해제용 공구를 관리실에 보관했다."));
        if(Id==TEXT("west_jamb")){
            if(!Shift.Has(TEXT("west_jamb"))){
                Shift.Clues.Add(TEXT("west_jamb"));Shift.Notes+=TEXT("2층 서쪽 벽  /  예전 문틀의 철물.\n");
                West.Echo=1.26f;DemoSound(TEXT("metal_rattle"),P->Home,.55f);
                DemoSound(TEXT("distant_steps"),P->Home+FVector(-115,0,-70),.38f);
                Record(TEXT("encounter"),TEXT("west_jamb"));CheckWestRoute();
            }
            return true;
        }
        if(Id==TEXT("sealed_panel")){
            DemoSound(TEXT("pipe_knock"),P->Home,.42f);
            return Read(TEXT("west_panel"),TEXT("2층 서편 점검구  /  공사 스티커\n기존 문짝 철거. 남은 쇠붙이는 209호에 보관.\n열쇠 인수인  105호 오정숙"));
        }
        if(Id==TEXT("door_105")){
            const FWestSurvey Survey(Shift);
            const bool Revisit=Shift.Has(TEXT("west_105"));
            if(Revisit && Survey.Complete()){
                Speak(TEXT("west_105_return"),TEXT("105호 · 오정숙"),
                    TEXT("“두 군데 다 보고 왔어?”\n“그럼 이상하네. 난 지금도 창가 쪽에서 계단 오르는 소리가 나.”"),TEXT("resident_105"));
            }else if(Revisit && Survey.Current && !Survey.Former){
                Speak(TEXT("west_105_window"),TEXT("105호 · 오정숙"),
                    TEXT("“지금 문 말고, 창가 쪽 벽을 봐.”\n“옛날 문고리 달렸던 높이에 쇳조각 하나 남았을 거야.”"),TEXT("resident_105"));
            }else if(Revisit && Survey.Former && !Survey.Current){
                Speak(TEXT("west_105_exit"),TEXT("105호 · 오정숙"),
                    TEXT("“그 쇳조각에선 발소리가 나면 안 돼.”\n“지금 계단이랑 붙은 건 배관 쪽 문이야. 한번 두드려 봐.”"),TEXT("resident_105"));
            }else{
                Speak(TEXT("west_105"),TEXT("105호 · 오정숙"),TEXT("“옛날엔 창가로 붙어서 나갔지.”\n“문을 옮기고 벽에 쇳조각만 남겼어.”\n“새 문을 두드려 봐. 밖에 계단이 울릴 거야.”"),TEXT("resident_105"));
            }
            CheckWestRoute();return true;
        }
        if(Id==TEXT("door_arch_escape_1")){
            DemoSound(TEXT("metal_rattle"),P->Home+FVector(-80,0,80),.58f);
            Read(TEXT("west_exit"),TEXT("2층 서쪽 비상문  /  야간 봉인\n점검 공구  ·  옥상 계단실 보관\n인계 장부  ·  1층 창고"));
            CheckWestRoute();return true;
        }
        if(Id==TEXT("door_arch_shower_1") && !Shift.Has(TEXT("wet"))){
            P->SetDoor(true);return Read(TEXT("wet"),TEXT("2층 샤워실\n수도꼭지는 잠겨 있다. 벽 너머 주방 쪽에서 물이 한 번씩 튄다."));
        }
        if(Counter){
            if(Shift.Has(TEXT("repair"))){
                Page=TEXT("교체한 패킹이 말라 있다. 더는 물이 새지 않는다.");return true;
            }
            if(Shift.Has(TEXT("pipe")) && Shift.Has(TEXT("part")) && Shift.Has(TEXT("washer"))){
                DemoSound(TEXT("pipe_knock"),P->GetActorLocation()+FVector(0,0,145),.52f);
                return Read(TEXT("repair"),TEXT("2층 주방  /  패킹 교체 완료\n물은 멎었다. 천장 너머로 쇠붙이 부딪치는 소리가 난다.\n\n정비표 뒷면에 연필로 적혀 있다.\n‘위층 샤워실. 문 열면 멎음. 밖에서 들어 볼 것.’"));
            }
            return Read(TEXT("pipe"),TEXT("2층 주방  /  배관에 매달린 정비표\n누수 시 옥상 세탁기 급수 차단 후 패킹 교체.\n예비품은 209호 책상 위에.\n\n마지막 점검자  한도윤"));
        }
        if(Id==TEXT("door_203")){
            DemoSound(TEXT("knock"),P->GetActorLocation(),.4f);
            return Speak(TEXT("voice"),TEXT("203호 안쪽"),Shift.Has(TEXT("minseo_before"))?TEXT("“주방에 있던 애, 아직 거기 있어요?”\n“잠깐 들어와 봐요.”"):TEXT("“총무님, 복도에 듣는 사람이 있어요.”\n“잠깐 들어오실래요?”"),TEXT("minseo"),2.6f);
        }
        if(Id==TEXT("shift_packet")){P->SetActorHiddenInGame(true);P->SetActorEnableCollision(false);return Read(TEXT("part"),TEXT("209호 책상  /  패킹을 챙겼다.\n봉투에 끼인 종이  ·  서편 옛 문틀 부속은 105호에 문의.\n봉투 뒷면에 ‘옥상 잠근 뒤 2층 조리대 밑 교체’라고 적혀 있다."));}
        if(Id==TEXT("recent_washer"))return Read(TEXT("washer"),TEXT("옥상  /  급수 밸브를 잠갔다. 2층 조리대 밑에서 패킹을 교체할 수 있다."));
        if(Id==TEXT("service_ledger")){
            Read(TEXT("ledger"),TEXT("창고 대장  /  2015.03.14  서편 비상문 봉인 유지. 박성진 지시.\n"
                 "보수 도면  /  창가 쪽 문 폐쇄. 배관 쪽으로 이설.\n현장 대조  ·  기존 철물 또는 UV 표식과 새 문을 따로 확인할 것."));
            CheckWestRoute();return true;
        }
    }
    if(Day==3){
        if(Id==TEXT("door_105"))return Speak(TEXT("105"),TEXT("105호 · 오정숙"),TEXT("“전화? 방에 두고 주방에 다녀왔지.”\n“태오한테 물어봐. 302호 짐을 그 애가 치웠어.”"),TEXT("resident_105"));
        if(Id==TEXT("door_301") && Shift.Has(TEXT("return_cut")))return Speak(TEXT("301"),TEXT("301호 · 이태오"),TEXT("“도윤 형이 전화 받고 나왔어요. 307호 앞에서 뭘 줍더니 문을 닫았어요.”\n“형이 놓고 간 쪽지는 302호 책상에 있어요.”"),TEXT("resident_301_greeting"),3.8f);
        if(Id==TEXT("door_301"))return Speak(TEXT("301"),TEXT("301호 · 이태오"),TEXT("“도윤 형 쪽지는 302호 책상에 뒀어요.”\n“관리실 반환 단자랑 같은 번호였어요.”"),TEXT("resident_301_greeting"));
        if(Id==TEXT("final_note")){
            if(!Shift.Has(TEXT("note"))){
                Shift.Clues.Add(TEXT("note"));
                Record(TEXT("night_clue"),TEXT("note"));
            }
            NRDoyunNote::Open(*this,false);
            return true;
        }
        if(Id==TEXT("final_port"))return Read(TEXT("port"),TEXT("관리실  /  반환 단자\n307 → 관리실. 수화기를 내려놔도 통화 표시가 꺼지지 않는다."));
        if(Id==TEXT("final_key")){Read(TEXT("key"),TEXT("307호 문턱  /  작은 열쇠에 ‘회선함 전용’이 새겨져 있다."));ApplyFinaleWorld();return true;}
        if(Id==TEXT("final_box")){
            if(!Shift.Has(TEXT("key"))){Page=TEXT("잠겨 있다. 문턱에 금속이 떨어지는 소리가 났다.");return true;}
            return Read(TEXT("box"),TEXT("307호 회선함  /  문을 닫으면 반환 회로가 이어진다. 연결선은 뽑아 둔다."));
        }
    }
    if(Day==4){
        if(Counter)return Read(TEXT("hood"),TEXT("3층 주방  /  후드 교체일 2015.03.15\n새 타일 뒤에 검은 띠가 남아 있다. 영수증 보관처는 310호."));
        if(Id==TEXT("shift_receipt")){return Read(TEXT("receipt"),TEXT("310호  /  공사 내역\n3월 14일 화재 복구. 307호 서윤 씨 유류품은 인계처 없음. 비상문 봉인은 재사용."));}
        if(Id==TEXT("door_301"))return Speak(TEXT("witness4"),TEXT("301호 · 이태오"),Shift.Has(TEXT("saved"))?
            (Travel.Path.IsEmpty()?TEXT("“민서 씨 내려갔는데… 또 부르던데요?”"):TEXT("“방금 민서 씨가 나왔는데… 안에서 또 부르던데요?”")):Shift.Has(TEXT("repair"))?
            TEXT("“방금 컵 들고 주방 쪽으로 갔어요.”"):TEXT("“샤워실 쪽으로 뛰어가던데요.”"),TEXT("resident_301_greeting"));
        if(Id==TEXT("door_307")){
            if(Shift.Has(TEXT("false307"))){if(!ResidentConversationDoor.IsValid())DemoSound(TEXT("metal_rattle"),P->GetActorLocation(),.24f);return true;}
            return Speak(TEXT("false307"),TEXT("307호 안쪽"),TEXT("“총무님. 저예요.”\n“두 번씩 칠게요.”"),TEXT("echo307"),3.5f);
        }
        if(Id==(Shift.Has(TEXT("repair"))?TEXT("door_arch_kitchen_2"):TEXT("door_arch_shower_2")) && !Shift.Has(TEXT("late")) && !Shift.Has(TEXT("saved"))){
            if(Shift.Has(TEXT("repair"))){
                if(!Shift.Has(TEXT("found")))return Read(TEXT("found"),TEXT("주방 안쪽  /  “총무님, 저예요. 아까 고쳐 주신 물소리가 위에서도 들려요.”"));
                P->SetDoor(true);StartMinseoWalk(P,true);return Read(TEXT("saved"),TEXT("주방 문을 열어 민서에게 1층 대기 장소를 알려줬다.\n“다시 제 목소리가 들려도 따라가지 마세요.”"));
            }
            if(!Shift.Has(TEXT("found")))return Read(TEXT("found"),TEXT("민서  /  “여기요. 바깥 걸쇠 좀 풀어 주세요.”"));
            DemoSound(TEXT("metal_rattle"),P->GetActorLocation(),.4f);return true;
        }
        if(Id==TEXT("final_tools"))return Read(TEXT("tools"),TEXT("옥상  /  비상문 정비 공구를 챙겼다."));
        if(Id==TEXT("final_seal")){
            if(!Shift.Has(TEXT("tools"))){Page=TEXT("정비 공구 보관처  /  옥상");return true;}
            return Read(TEXT("seal"),TEXT("3층 서편  /  봉인을 풀었다. 문은 닫아 두었다."));
        }
    }
    if(Id.StartsWith(TEXT("door_arch_escape_"))){Page=TEXT("서편 비상문  /  관리인 지시로 폐쇄 중");return true;}
    if(Id.StartsWith(TEXT("door_")) && !Id.StartsWith(TEXT("door_arch_")) && Id!=TEXT("door_office") && Id!=TEXT("door_302") && Id!=TEXT("door_307") && Id!=TEXT("door_310") && Id!=TEXT("door_209")){Message(TEXT("안쪽은 조용하다."));return true;}
    return false;
}

void ANRGameMode::TickShift(float D)
{
    // Listen without touching the door. An open page, an interrupted call or
    // walking away must never count as time spent hearing the entire pattern.
    if(Shift.Day==2 && Shift.Has(TEXT("repair")) && !Shift.Has(TEXT("pipe_reply"))){
        const bool Upper=Shift.Has(TEXT("pipe_upper"));
        auto* Door=Player->Focus;
        if(Paused || Finished || Dead || !Page.IsEmpty() || Threat || ConversationLocked() ||
           ResidentConversationDoor.IsValid() || !Door || Door->Open ||
           Door->Id!=(Upper?TEXT("door_203"):TEXT("door_arch_shower_2")) ||
           Player->GetVelocity().Size2D()>=12 || FVector::Dist(Player->GetActorLocation(),Door->Mesh->Bounds.Origin)>=190){
            Shift.ListenSeconds=0;return;
        }
        const float Last=Shift.ListenSeconds;
        Shift.ListenSeconds+=FMath::Clamp(D,0.f,.1f);
        const FVector At=Door->Mesh->Bounds.Origin;
        for(float Beat:{.4f,.78f})if(Last<Beat && Shift.ListenSeconds>=Beat)
            DemoSound(Upper?TEXT("knock"):TEXT("pipe_knock"),At,.51f);
        if(Last<2.1f && Shift.ListenSeconds>=2.1f)
            DemoSound(Upper?TEXT("chair_drag"):TEXT("knock"),Upper?At:At-FVector(0,0,152),.54f);
        if(Shift.ListenSeconds>=2.7f){
            Shift.ListenSeconds=0;
            const FString Key=Upper?TEXT("pipe_reply"):TEXT("pipe_upper");
            Shift.Clues.Add(Key);
            Shift.Notes+=Upper?TEXT("203호  /  같은 간격으로 두 번. 이번엔 의자를 끄는 소리. 녹화기에서 대조할 시각을 적어 뒀다.\n"):
                TEXT("3층 샤워실  /  배관이 두 번 울리자 아래층에서 한 번 받았다. 203호에서도 들릴까?\n");
            Record(TEXT("night_clue"),Key);
            Message(Upper?TEXT("[문 안쪽에서 의자 끄는 소리]"):TEXT("[아래층에서 한 번 더 울린다]"));
            SaveCheckpoint();
        }
        return;
    }
    if(Rescue.Pending || Paused || Finished || Dead || !Page.IsEmpty() || Threat || Shift.Day!=4 || !Shift.Has(TEXT("4")) || Shift.Has(TEXT("late")) || Shift.Has(TEXT("saved")))return;
    if(ResidentConversationDoor.IsValid())return;
    // Waiting at a door is optional. E and the UV latch still work immediately.
    auto* Focus=Player->Focus;
    const bool Kitchen=Shift.Has(TEXT("repair"));
    const bool Listening=Shift.Has(TEXT("knock_pact")) && !Shift.Has(TEXT("found")) &&
        Focus && Focus->Id==(Kitchen?TEXT("door_arch_kitchen_2"):TEXT("door_arch_shower_2")) &&
        !Focus->Open && !ConversationLocked() && !Threat && Player->GetVelocity().Size2D()<12 &&
        FVector::Dist(Player->GetActorLocation(),Focus->Mesh->Bounds.Origin)<190;
    if(!Listening)Shift.ListenSeconds=0;
    const float Before=Shift.RescueSeconds;
    Shift.RescueSeconds+=D;
    if(Shift.RescueSeconds>=420){Shift.Clues.Add(TEXT("late"));DemoSound(TEXT("metal_rattle"),Player->GetActorLocation(),.45f);Shift.Notes+=TEXT("민서의 응답이 끊겼다. 다음 근무에 재확인.\n");Message(TEXT("노크가 끊겼다. 다음 근무에 다시 찾아야 한다."));return;}
    if(Listening){
        const float Last=Shift.ListenSeconds;
        Shift.ListenSeconds+=FMath::Min(D,.1f);
        const FVector Inside=Focus->Mesh->Bounds.Origin+FVector(0,-18,0);
        for(float Beat:{.58f,1.03f})
            if(Last<Beat && Shift.ListenSeconds>=Beat)DemoSound(TEXT("knock"),Inside,.78f);
        if(Last<1.95f && Shift.ListenSeconds>=1.95f){
            DemoSound(TEXT("metal_rattle"),Inside+FVector(20,0,-35),.64f);
            Shift.Clues.Add(TEXT("found"));Shift.Clues.Add(TEXT("key_reply"));
            Shift.Notes+=Kitchen?TEXT("3층 주방 문  /  쿵, 쿵. 아래쪽에서 쇳소리.\n"):TEXT("3층 샤워실 문  /  쿵, 쿵. 아래쪽에서 쇳소리.\n");
            Record(TEXT("knock"),Kitchen?TEXT("kitchen_reply"):TEXT("shower_reply"));
        }
        return;
    }
    if(Before<240 && Shift.RescueSeconds>=240)Message(TEXT("민서  /  “총무님… 아직 거기 있어요?”"));
    if(FMath::FloorToInt(Before/9)!=FMath::FloorToInt(Shift.RescueSeconds/9) || FMath::FloorToInt((Before+.45f)/9)!=FMath::FloorToInt((Shift.RescueSeconds+.45f)/9))
        for(auto* P:Props)if(P->Id==(Shift.Has(TEXT("repair"))?TEXT("door_arch_kitchen_2"):TEXT("door_arch_shower_2")))DemoSound(TEXT("knock"),P->GetActorLocation(),.6f);
}

void ANRGameMode::CampaignTest()
{
    int32 Fail=0;
    auto Check=[&](bool Ok,const TCHAR* What){if(!Ok){++Fail;UE_LOG(LogTemp,Error,TEXT("NR_SHIFT FAIL %s"),What);}};
    auto Act=[&](const TCHAR* Key,int Floor=-1){
        Page.Empty();
        for(auto* P:Props)if(P->Id==Key && (Floor<0 || FMath::Abs(P->GetActorLocation().Z-Floor*320)<110)){
            Check(!P->IsHidden(),Key);
            if(P->Id.StartsWith(TEXT("shift_")) || P->Id==TEXT("counter") || P->Id==TEXT("recent_washer")){
                const FVector Aim=P->Mesh->Bounds.Origin;
                const FVector Eye=P->Id.StartsWith(TEXT("shift_"))?FVector(Aim.X+35,55,Floor<0 && P->Id==TEXT("shift_packet")?469:789):
                    FVector(Aim.X,Aim.Y+145,FMath::RoundToInt(Aim.Z/320.)*320+149);
                FHitResult Hit;FCollisionQueryParams Q;Q.bTraceComplex=true;Q.AddIgnoredActor(Player);
                GetWorld()->LineTraceSingleByChannel(Hit,Eye,Aim+(Aim-Eye).GetSafeNormal()*8,ECC_Visibility,Q);
                UE_LOG(LogTemp,Display,TEXT("NR_SHIFT_TRACE %s center=%s size=%s hit=%s"),Key,*Aim.ToString(),*P->Mesh->Bounds.GetBox().GetSize().ToString(),*GetNameSafe(Hit.GetActor()));
                Check(Hit.GetActor()==P && FVector::Dist(Eye,Aim)<260,Key);
            }
            Use(P);return;
        }
        Check(false,Key);
    };
    auto End=[&]{Act(TEXT("roster"));Check(FinaleConfirm==3,TEXT("report"));ConfirmFinale();Check(Finished,TEXT("end"));ConfirmFinale();};
    for(int32 Branch=0;Branch<2;++Branch)for(int32 Route=0;Route<3;++Route){
        const bool Full=Route>0;
        Evidence.Remove(TEXT("doyun_front"));Evidence.Remove(TEXT("doyun_reverse"));
        Shift=FShift();Finale=FFinaleState();EndDemo();ConfirmFinale();
        Act(TEXT("phone"));Act(TEXT("door_arch_shower_1"));Act(TEXT("counter"),1);Act(TEXT("door_203"));
        if(Full){Act(TEXT("door_209"));Act(TEXT("shift_packet"));Act(TEXT("recent_washer"));Act(TEXT("counter"),1);}
        if(Route==2){
            EndResidentConversation();SubtitleLines.Reset();Notice.Empty();Page.Empty();
            const FVector Start=Player->GetActorLocation();
            auto Listen=[&](bool Upstairs){
                const FString Id=Upstairs?TEXT("door_arch_shower_2"):TEXT("door_203");
                auto* Target=Props.FindByPredicate([&](ANRProp* P){return P->Id==Id;});
                if(!Target){Check(false,TEXT("missing sound source"));return;}
                ANRProp* Door=*Target;
                const FVector Aim=Door->Mesh->Bounds.Origin+FVector(-17,0,20);
                const FVector Eye=Aim+FVector(0,Upstairs?103:-103,26);
                Player->SetActorLocation(Eye-FVector(0,0,60));
                FCollisionQueryParams Q;Q.bTraceComplex=true;Q.AddIgnoredActor(Player);
                FHitResult Hit;GetWorld()->LineTraceSingleByChannel(Hit,Eye,Aim+(Aim-Eye).GetSafeNormal()*10,ECC_Visibility,Q);
                Player->Focus=Cast<ANRProp>(Hit.GetActor());
                UE_LOG(LogTemp,Display,TEXT("NR_LEAK_TRACE %s eye=%s size=%s hit=%s open=%d"),*Id,*Eye.ToString(),*Door->Mesh->Bounds.GetBox().GetSize().ToString(),*GetNameSafe(Hit.GetActor()),Door->Open);
                Check(Player->Focus==Door,TEXT("closed door accessible from corridor"));
                auto Wait=[&](int N){for(int I=0;I<N;++I)TickShift(.05f);};
                Wait(32);Player->Focus=nullptr;Wait(1);Player->Focus=Cast<ANRProp>(Hit.GetActor());Wait(28);
                const TCHAR* Key=Upstairs?TEXT("pipe_upper"):TEXT("pipe_reply");
                Check(!Shift.Has(Key),TEXT("partial listening discarded"));
                Wait(30);Check(Shift.Has(Key),TEXT("complete listening grants one sound clue"));
                const FString Notes=Shift.Notes;Wait(60);Check(Notes==Shift.Notes,TEXT("no duplicate pipe note"));
                SubtitleLines.Reset();Notice.Empty();Player->Focus=nullptr;
            };
            Listen(true);Listen(false);Player->SetActorLocation(Start);
        }
        Act(TEXT("roster"));Escape();Check(!Finished && !FinaleConfirm,TEXT("cancel report"));
        End();Check(Shift.Day==3,TEXT("third"));
        Check(Page.Contains(TEXT("CAM 01"))==(Route==2),TEXT("paired recorder clue only after both door sounds"));
        Act(TEXT("phone"));Act(TEXT("door_105"));Act(TEXT("final_port"));
        EndResidentConversation();SubtitleLines.Reset();Notice.Empty();
        Act(TEXT("cctv"));SelectCCTV(5);
        for(int I=0;I<155;++I)TickEvent(.05f);
        Check(Shift.Has(TEXT("cam06_return")) && !Shift.Has(TEXT("overlap")),TEXT("hall only"));
        if(Branch){
            SelectCCTV(0);
            for(int I=0;I<80;++I)TickEvent(.05f);
            Check(Shift.Has(TEXT("overlap")) && !Shift.Has(TEXT("note")),TEXT("camera route"));
            Escape();
        }else{
            Escape();Act(TEXT("cctv_power"));Act(TEXT("door_301"));Act(TEXT("final_note"));
            Check(Shift.Has(TEXT("return_cut")) && Shift.Has(TEXT("note")) && !Shift.Has(TEXT("overlap")),TEXT("paper route"));
            Check(Page.Contains(TEXT("내가 받았다.")) && !Evidence.Contains(TEXT("doyun_reverse")),TEXT("front alone grants paper route"));
            if(Full){
                Player->Interact();
                Check(Page.Contains(TEXT("뒷면")) && Evidence.Contains(TEXT("doyun_reverse")),TEXT("turn note via interact"));
                Player->Interact();
                Check(Page==Documents.FindRef(TEXT("doyun_front")),TEXT("turn back without another pickup"));
            }
        }
        if(Full){Act(TEXT("final_key"));Act(TEXT("final_box"));}
        End();Check(Shift.Day==4,TEXT("fourth"));
        Act(TEXT("phone"));Act(TEXT("door_301"));Act(TEXT("counter"),2);Act(TEXT("door_310"));Act(TEXT("shift_receipt"));
        TickShift(421);Check(!Shift.Has(TEXT("late")),TEXT("reading pauses clock"));
        if(Full){Act(TEXT("door_arch_kitchen_2"));Act(TEXT("door_arch_kitchen_2"));Check(Page.Contains(TEXT("안내")) || Page.Contains(TEXT("대기 장소")),TEXT("kitchen escort"));Act(TEXT("final_tools"));Act(TEXT("final_seal"));}
        else {Page.Empty();TickShift(421);}
        End();Check(Shift.Day==5 && Finale.Active && Finale.ReturnPortKnown && Finale.MinseoRescued==Full && Finale.KeyHeld==Full && Finale.BoxUnlocked==Full && Finale.Sealed!=Full,TEXT("carry"));
        const int32 OpeningCarts=Player->Cartridges;
        const float OpeningUV=Player->UVRemaining;
        const FString OpeningNotes=Shift.Notes;
        Act(TEXT("phone"));
        Act(TEXT("final_note"));Player->Interact();
        Check(Evidence.Contains(TEXT("doyun_reverse")),TEXT("last night can reveal the reverse"));
        Player->Cartridges=OpeningCarts+1;Player->UVRemaining=OpeningUV+5;
        SaveCheckpoint();
        if(Route==0){
            Act(TEXT("final_isolator"));Act(TEXT("roster"));ConfirmFinale();Act(TEXT("entrance"));
            Player->SetActorLocation(FVector(0,300,90));TickFinale(.1f);
        }else if(Route==1){
            Act(TEXT("final_box"));Player->SetActorLocation(NRLayout::RoomCenter(2,6)+FVector(0,0,90));Act(TEXT("final_phone"));
        }else{
            Act(TEXT("door_105"));Act(TEXT("door_204"));Act(TEXT("door_301"));
            Player->SetActorLocation(FVector(-400,-135,730));Act(TEXT("door_arch_escape_2"));Act(TEXT("door_arch_escape_2"));Page.Empty();
            for(int32 I=0;I<300 && Finale.Evacuating;++I)Tick(.5f);
            Check(EvacuatedCount()==15,TEXT("full evacuation"));
            Player->SetActorLocation(FVector(-650,-135,730));Act(TEXT("final_depart"));
        }
        const FString Expected=Route==0?TEXT("BLACK"):Route==1?TEXT("RED"):TEXT("TRUE");
        Check(Finale.Outcome==Expected,*Expected);
        for(int32 I=0;I<180 && !Finished;++I)Tick(.5f);
        Check(Finished && Page.Contains(Expected),TEXT("ending card"));
        UE_LOG(LogTemp,Display,TEXT("NR_SHIFT_ROUTE %s actual=%s card=%d branch=%s"),*Expected,*Finale.Outcome,Finished,Branch?TEXT("CCTV"):TEXT("PAPER"));
        ConfirmFinale();
        const bool RetryOK=Shift.Day==5 && Finale.Active && !Finished && Finale.Outcome.IsEmpty()
            && Shift.Notes==OpeningNotes && !Finale.Contacted && !Evidence.Contains(TEXT("final_manager"))
            && Evidence.Contains(TEXT("doyun_front"))==!Branch && Evidence.Contains(TEXT("doyun_reverse"))==(!Branch && Full)
            && Player->Cartridges==OpeningCarts && Player->UVRemaining==OpeningUV
            && Finale.MinseoRescued==Full && Finale.KeyHeld==Full && Finale.BoxUnlocked==Full && Finale.Sealed!=Full;
        Check(RetryOK,TEXT("ending replay restores exactly the handover including paper sides and UV"));
        UE_LOG(LogTemp,Display,TEXT("NR_SHIFT_RETRY %s branch=%s match=%d"),*Expected,Branch?TEXT("CCTV"):TEXT("PAPER"),RetryOK);
    }
    Shift=FShift();Shift.Day=3;NextNight();Act(TEXT("phone"));Act(TEXT("door_arch_shower_2"));
    Check(Page.Contains(TEXT("걸쇠")),TEXT("unrepaired shower latch"));
    Act(TEXT("door_arch_shower_2"));Check(!Shift.Has(TEXT("saved")),TEXT("door alone cannot release bolt"));
    Act(TEXT("rescue_bolt"));TickRescueLatch(.5f);Check(Shift.Has(TEXT("saved")),TEXT("shower rescue"));
    for(bool Kitchen:{false,true}){
        Shift=FShift();Shift.Day=3;
        if(Kitchen)Shift.Clues.Add(TEXT("repair"));
        NextNight();Act(TEXT("phone"));Page.Empty();
        auto* Door=Props.FindByPredicate([&](ANRProp* P){return P->Id==(Kitchen?TEXT("door_arch_kitchen_2"):TEXT("door_arch_shower_2"));});
        if(!Door){Check(false,TEXT("response target"));continue;}
        const FVector Aim=(*Door)->Mesh->Bounds.Origin+FVector(-17,0,20);
        const FVector Eye=Aim+FVector(0,103,26);
        Player->SetActorLocation(Eye-FVector(0,0,60));
        FCollisionQueryParams Params;Params.bTraceComplex=true;Params.AddIgnoredActor(Player);
        FHitResult Hit;GetWorld()->LineTraceSingleByChannel(Hit,Eye,Aim+(Aim-Eye).GetSafeNormal()*10,ECC_Visibility,Params);
        Player->Focus=Cast<ANRProp>(Hit.GetActor());
        Check(Player->Focus==*Door,TEXT("door reached from hallway"));
        auto WaitAtDoor=[&](int Frames){for(int I=0;I<Frames;++I)TickShift(.05f);};
        WaitAtDoor(44);Check(!Shift.Has(TEXT("found")),TEXT("no agreement"));
        Shift.Clues.Add(TEXT("knock_pact"));
        WaitAtDoor(24);Paused=true;WaitAtDoor(40);Paused=false;
        Check(!Shift.Has(TEXT("found")) && Shift.ListenSeconds>1,TEXT("pause after two beats"));
        Player->Focus=nullptr;TickShift(.05f);Player->Focus=*Door;
        WaitAtDoor(20);Check(!Shift.Has(TEXT("found")),TEXT("looking away breaks sequence"));
        WaitAtDoor(22);Check(Shift.Has(TEXT("key_reply")) && !Shift.Has(TEXT("saved")),TEXT("knock twice then metal"));
        Act(Kitchen?TEXT("door_arch_kitchen_2"):TEXT("rescue_bolt"));TickRescueLatch(.5f);
        Check(Shift.Has(TEXT("saved")),TEXT("physical release after reply"));
        Player->Focus=nullptr;
    }
    for(int Mask=0;Mask<8;++Mask){
        FShift Sample;
        if(Mask&1)Sample.Clues.Add(TEXT("west_105"));
        if(Mask&2)Sample.Clues.Add(TEXT("west_jamb"));
        if(Mask&4)Sample.Clues.Add(TEXT("west_exit"));
        const FWestSurvey Survey(Sample);
        const FString Report=Survey.Summary(false);
        Check(Report.IsEmpty()==(Mask==0) && Survey.Complete()==(Mask==7),TEXT("west handover follows each actual observation"));
        Check(Report.Contains(TEXT("옥상"))==(Mask==7) && !Report.Contains(TEXT("공구 인수")),TEXT("survey is not a tool pickup"));
        if(Mask==5)Check(Report.Contains(TEXT("옛 문 자리")),TEXT("missing old site does not ask for a second witness"));
        if(Mask==3)Check(Report.Contains(TEXT("지금 비상문")),TEXT("missing exit is not a missing witness"));
    }
    for(bool Scan:{true,false}){
        Shift=FShift();NextNight();Act(TEXT("phone"));Page.Empty();
        TickWest(0);
        auto* Plate=West.Jamb.Get();auto* OldLeaf=West.Image.Get();
        if(!Plate || !OldLeaf || West.Arrow.Num()!=3){Check(false,TEXT("west pieces"));continue;}
        const FVector At=Plate->GetActorLocation();
        Player->SetActorLocation(FVector(-365,40,410));
        const FVector Eye=Player->Camera->GetComponentLocation();
        FCollisionQueryParams Q;Q.bTraceComplex=true;Q.AddIgnoredActor(Player);
        FHitResult Hit;GetWorld()->LineTraceSingleByChannel(Hit,Eye,At+FVector(-10,0,0),ECC_Visibility,Q);
        Check(Hit.GetActor()==Plate,TEXT("west jamb reachable"));
        Player->Camera->SetWorldRotation((West.Arrow[0]->Home-Eye).Rotation());
        Player->UV=false;Player->LightOn=true;Player->UVRemaining=25;TickWest(.05f);
        Check(West.Arrow[0]->IsHidden() && !Plate->IsHidden(),TEXT("white beam leaves only jamb"));
        Player->UV=true;TickWest(.05f);
        for(auto& A:West.Arrow)Check(!A->IsHidden(),TEXT("UV arrow visible"));
        Player->UV=false;TickWest(.05f);
        if(Scan){
            Act(TEXT("service_ledger"));Act(TEXT("door_arch_escape_1"));Page.Empty();
            Check(!Shift.Has(TEXT("west_route")),TEXT("no automatic route from ledger"));
            Evidence.Remove(TEXT("sealed_panel"));Evidence.Remove(TEXT("panel_early"));
            const FVector Palm=UVHandMarker->GetActorLocation();
            Player->SetActorLocation(Palm+FVector(105,0,-42));
            Player->Camera->SetWorldRotation((Palm-Player->Camera->GetComponentLocation()).Rotation());
            Player->UV=true;TickUV();
            Check(ReadUVClue() && Shift.Has(TEXT("west_scan")) && !Evidence.Contains(TEXT("sealed_panel")) &&
                !Evidence.Contains(TEXT("panel_early")) && !Shift.Has(TEXT("west_jamb")),TEXT("UV avoids old leaf and day one events"));
            Player->UV=false;
        }else{
            Act(TEXT("west_jamb"));TickWest(.45f);
            Check(!OldLeaf->IsHidden() && !Threat && OldLeaf->Mesh->GetCollisionEnabled()==ECollisionEnabled::NoCollision,TEXT("false doorway"));
            GetWorld()->LineTraceSingleByChannel(Hit,Eye,FVector(-520,101,455),ECC_Visibility,Q);
            Check(Hit.GetActor() && Hit.GetActor()!=OldLeaf && Hit.ImpactPoint.X>-501,TEXT("solid wall behind echo"));
            TickWest(1);Check(OldLeaf->IsHidden(),TEXT("door gone"));
            Act(TEXT("door_105"));Check(!Shift.Has(TEXT("west_route")),TEXT("must visit current exit"));
            Act(TEXT("door_arch_escape_1"));
        }
        Check(Shift.Has(TEXT("west_route")) && !Shift.Has(TEXT("tools")),TEXT("route unlocks physical pickup only"));
        Act(TEXT("final_tools"));Check(Shift.Has(TEXT("tools")),TEXT("pick tools up early"));
        NextNight();TickWest(0);Check(Plate->IsHidden() && West.Arrow[0]->IsHidden() && OldLeaf->IsHidden(),TEXT("no stale second-night clues"));
        NextNight();Act(TEXT("phone"));
        const FString NotesBefore=Shift.Notes;
        Act(TEXT("final_tools"));
        Check(Page.Contains(TEXT("공구 자국")) && Shift.Notes==NotesBefore,TEXT("no second pickup in fourth shift"));
        Act(TEXT("final_seal"));Check(Shift.Has(TEXT("seal")),TEXT("early tools usable fourth shift"));
        UE_LOG(LogTemp,Display,TEXT("NR_WEST scan=%d center=%s size=%s seal=%d"),Scan,*OldLeaf->Mesh->Bounds.Origin.ToString(),*OldLeaf->Mesh->Bounds.GetBox().GetSize().ToString(),Shift.Has(TEXT("seal")));
    }
    UE_LOG(LogTemp,Display,TEXT("NR_SHIFT_COMPLETE failures=%d"),Fail);
    FPlatformMisc::RequestExitWithStatus(false,Fail?1:0);
}

