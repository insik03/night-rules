#include "NRGame.h"
#include "Widgets/Layout/SScrollBox.h"
#include "HAL/PlatformMisc.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"

void ANRGameMode::NextNight()
{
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
    if(Restock){Page+=TEXT("\n\n보급 메모  /  관리실 책상 서랍에 UV 카트리지 한 개 넣어 뒀습니다.");Shift.Notes+=TEXT("관리실 책상 서랍  /  UV 한 개 보충.\n");}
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
        if(!Shift.Has(TEXT("repair")))return TEXT("209호와 옥상 세탁기를 살피거나 PC에 보류로 남기자.");
    }
    if(Shift.Day==3){
        if(!Shift.Has(TEXT("105")))return TEXT("105호에 목소리를 확인하자.");
        if(!Shift.Has(TEXT("port")))return TEXT("관리실 반환 단자를 살피자.");
        if(!Shift.Has(TEXT("note")))return TEXT("302호 책상에 남은 기록을 찾자.");
        if(!Shift.Has(TEXT("box")))return TEXT("307호 문턱과 회선함을 조사하거나 PC에 미확인으로 남기자.");
    }
    if(Shift.Day==4){
        if(!Shift.Has(TEXT("hood")))return TEXT("3층 주방 조리대를 살피자.");
        if(!Shift.Has(TEXT("receipt")))return TEXT("310호에서 공사 기록을 찾자.");
        if(Shift.Has(TEXT("found")) && !Shift.Has(TEXT("saved")) && !Shift.Has(TEXT("late")))return Shift.Has(TEXT("repair"))?TEXT("주방 문을 열고 민서를 안내하자."):TEXT("샤워실 바깥 걸쇠를 풀자.");
        if(!Shift.Has(TEXT("saved")) && !Shift.Has(TEXT("late")))return TEXT("3층에서 민서의 두드리는 소리를 찾자.");
        if(!Shift.Has(TEXT("seal")))return TEXT("옥상 공구와 3층 비상문을 점검하거나 인계하자.");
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
    if(Id==TEXT("phone") && Day==4 && Shift.Has(TEXT("case_03_verified")))
        return Read(Call,Shift.Has(TEXT("repair"))?TEXT("민서  /  휴대전화\n“저번에 지우가 녹음한 거 들었죠? 같은 소리 나도 따라오지 마세요. 저 밥 냄새 나는 데 있어요.”"):TEXT("민서  /  휴대전화\n“지우가 녹음한 목소리가 또 들려요. 여기선 물이 잘 안 빠져요. 문틀에 뭔가 걸렸어요.”"));
    if(Id==TEXT("phone") && Day==4 && Shift.Has(TEXT("repair")))
        return Read(Call,TEXT("민서  /  휴대전화\n“3층에 올라왔는데 제 목소리가 복도 끝에서 들려요. 밥 냄새 나는 데서 기다릴게요. 두 번씩 칠게요.”"));
    if(Id==TEXT("phone"))return Read(Call,Day==2?TEXT("민서  /  203호\n“샤워실에서 물이 거꾸로 올라와요. 저 지금 주방이에요. 제 방에는 아무도 없어요.”"):
        Day==3?TEXT("발신 307  /  정숙의 목소리\n“총무님, 나 105호야. 307호 안에서 문 닫고 다시 걸어 줘요. 전에도 그렇게 했잖아.”"):
        TEXT("민서  /  휴대전화\n“3층에 왔는데 문이 안 열려요. 목소리 따라오지 마세요. 두 번씩 칠게요.”"));
    if(Id==TEXT("complaint_log")){OpenJournal();return true;}
    if(Id==TEXT("roster")){
        const bool Ready=Shift.Clues.Contains(Call) && (Day==2?(Shift.Has(TEXT("wet")) && Shift.Has(TEXT("pipe")) && Shift.Has(TEXT("voice"))):
            Day==3?(Shift.Has(TEXT("105")) && Shift.Has(TEXT("port")) && Shift.Has(TEXT("note"))):
            (Shift.Has(TEXT("hood")) && Shift.Has(TEXT("receipt")) && (Shift.Has(TEXT("saved")) || Shift.Has(TEXT("late")))));
        if(!Ready){Page=ShiftObjective();return true;}
        const FString Pending=EventHint(true);
        FinaleConfirm=3;
        Page=Pending+FString(TEXT("근무 인계  /  "))+(Day==2?(Shift.Has(TEXT("repair"))?TEXT("누수 수리 완료"):TEXT("누수 수리 보류")):
            Day==3?(Shift.Has(TEXT("box"))?TEXT("회선함 확인"):TEXT("회선함 미확인")):
            (Shift.Has(TEXT("saved"))?TEXT("민서 구조"):TEXT("민서 미구조")))+TEXT("\n\n[Enter] 인계 확정    [Esc] 돌아가 더 조사한다.");
        return true;
    }
    if(!Shift.Clues.Contains(Call)){
        if(Id==TEXT("door_office"))return false;
        Page=TEXT("관리실에서 전화가 울린다.");return true;
    }
    if(Id==TEXT("cctv_power")){MonitorOff=!MonitorOff;LiveCCTV();Page=MonitorOff?TEXT("모니터 꺼짐"):TEXT("모니터 켜짐");return true;}
    if(Id==TEXT("cctv") || Id.StartsWith(TEXT("cctv_display_"))){
        if(MonitorOff){Page=TEXT("모니터 전원이 꺼져 있다.");return true;}
        if(Day==4)Read(TEXT("recent4"),Shift.Has(TEXT("repair"))?TEXT("3층 복도 / 최근 감지  건너편 주방으로 들어가는 사람."):TEXT("3층 복도 / 최근 감지  샤워실 쪽으로 뛰어가는 사람."));
        else if(Day==3)Read(TEXT("overlap"),TEXT("보존된 감지 기록  /  03:14\n105호 오정숙 주방 출입. 같은 시각 307호에서 정숙의 목소리로 관리실에 발신."));
        else Page=TEXT("실시간 감시 화면");
        CCTVView=true;LiveCCTV();return true;
    }
    if(Day==2){
        if(Id==TEXT("door_arch_shower_1") && !Shift.Has(TEXT("wet"))){
            P->SetDoor(true);return Read(TEXT("wet"),TEXT("2층 샤워실\n수도꼭지는 잠겨 있다. 벽 너머 주방 쪽에서 물이 한 번씩 튄다."));
        }
        if(Counter){
            if(Shift.Has(TEXT("pipe")) && Shift.Has(TEXT("part")) && Shift.Has(TEXT("washer")))return Read(TEXT("repair"),TEXT("2층 주방\n패킹을 바꾸고 밸브를 돌렸다. 물이 멎자 천장에서 두 번, 두 번, 소리가 났다."));
            return Read(TEXT("pipe"),TEXT("2층 주방  /  배관에 매달린 정비표\n누수 시 옥상 세탁기 급수 차단 후 패킹 교체.\n예비품은 209호 책상 위에.\n\n마지막 점검자  한도윤"));
        }
        if(Id==TEXT("door_203")){
            DemoSound(TEXT("knock"),P->GetActorLocation(),.4f);
            return Speak(TEXT("voice"),TEXT("203호 안쪽"),TEXT("“저 지금 주방이에요.”\n“제 방에는 아무도 없어요.”"),TEXT("minseo"),2.6f);
        }
        if(Id==TEXT("shift_packet")){P->SetActorHiddenInGame(true);P->SetActorEnableCollision(false);return Read(TEXT("part"),TEXT("209호 책상  /  패킹을 챙겼다.\n봉투 뒷면에 ‘옥상 잠근 뒤 2층 조리대 밑 교체’라고 적혀 있다."));}
        if(Id==TEXT("recent_washer"))return Read(TEXT("washer"),TEXT("옥상  /  급수 밸브를 잠갔다. 2층 조리대 밑에서 패킹을 교체할 수 있다."));
        if(Id==TEXT("service_ledger"))return Read(TEXT("ledger"),TEXT("창고 대장  /  2015.03.14  서편 비상문 봉인 유지. 박성진 지시."));
    }
    if(Day==3){
        if(Id==TEXT("door_105"))return Speak(TEXT("105"),TEXT("105호 · 오정숙"),TEXT("“전화? 방에 두고 주방에 다녀왔지.”\n“태오한테 물어봐. 302호 짐을 그 애가 치웠어.”"),TEXT("resident_105"));
        if(Id==TEXT("door_301"))return Speak(TEXT("301"),TEXT("301호 · 이태오"),TEXT("“도윤 형 쪽지는 302호 책상에 뒀어요.”\n“관리실 반환 단자랑 같은 번호였어요.”"),TEXT("resident_301_greeting"));
        if(Id==TEXT("final_note"))return Read(TEXT("note"),TEXT("302호  /  한도윤\n‘03:14. 307에서 걸려왔다. 문턱의 열쇠로 함을 열었다. 방문을 닫고 관리실로 전화했다. 그런데 내가 받았다.’"));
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
    if(Rescue.Pending || Paused || Finished || Dead || !Page.IsEmpty() || Shift.Day!=4 || !Shift.Has(TEXT("4")) || Shift.Has(TEXT("late")) || Shift.Has(TEXT("saved")))return;
    if(ResidentConversationDoor.IsValid())return;
    const float Before=Shift.RescueSeconds;
    Shift.RescueSeconds+=D;
    if(Shift.RescueSeconds>=420){Shift.Clues.Add(TEXT("late"));DemoSound(TEXT("metal_rattle"),Player->GetActorLocation(),.45f);Shift.Notes+=TEXT("민서의 응답이 끊겼다. 다음 근무에 재확인.\n");Message(TEXT("노크가 끊겼다. 다음 근무에 다시 찾아야 한다."));return;}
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
    for(int32 Route=0;Route<3;++Route){
        const bool Full=Route>0;
        Shift=FShift();Finale=FFinaleState();EndDemo();ConfirmFinale();
        Act(TEXT("phone"));Act(TEXT("door_arch_shower_1"));Act(TEXT("counter"),1);Act(TEXT("door_203"));
        if(Full){Act(TEXT("door_209"));Act(TEXT("shift_packet"));Act(TEXT("recent_washer"));Act(TEXT("counter"),1);}
        Act(TEXT("roster"));Escape();Check(!Finished && !FinaleConfirm,TEXT("cancel report"));
        End();Check(Shift.Day==3,TEXT("third"));
        Act(TEXT("phone"));Act(TEXT("door_105"));Act(TEXT("final_port"));Act(TEXT("final_note"));
        if(Full){Act(TEXT("final_key"));Act(TEXT("final_box"));}
        End();Check(Shift.Day==4,TEXT("fourth"));
        Act(TEXT("phone"));Act(TEXT("door_301"));Act(TEXT("counter"),2);Act(TEXT("door_310"));Act(TEXT("shift_receipt"));
        TickShift(421);Check(!Shift.Has(TEXT("late")),TEXT("reading pauses clock"));
        if(Full){Act(TEXT("door_arch_kitchen_2"));Act(TEXT("door_arch_kitchen_2"));Check(Page.Contains(TEXT("안내")) || Page.Contains(TEXT("대기 장소")),TEXT("kitchen escort"));Act(TEXT("final_tools"));Act(TEXT("final_seal"));}
        else {Page.Empty();TickShift(421);}
        End();Check(Shift.Day==5 && Finale.Active && Finale.ReturnPortKnown && Finale.MinseoRescued==Full && Finale.KeyHeld==Full && Finale.BoxUnlocked==Full && Finale.Sealed!=Full,TEXT("carry"));
        Act(TEXT("phone"));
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
        UE_LOG(LogTemp,Display,TEXT("NR_SHIFT_ROUTE %s actual=%s card=%d"),*Expected,*Finale.Outcome,Finished);
    }
    Shift=FShift();Shift.Day=3;NextNight();Act(TEXT("phone"));Act(TEXT("door_arch_shower_2"));
    Check(Page.Contains(TEXT("걸쇠")),TEXT("unrepaired shower latch"));
    Act(TEXT("door_arch_shower_2"));Check(!Shift.Has(TEXT("saved")),TEXT("door alone cannot release bolt"));
    Act(TEXT("rescue_bolt"));TickRescueLatch(.5f);Check(Shift.Has(TEXT("saved")),TEXT("shower rescue"));
    UE_LOG(LogTemp,Display,TEXT("NR_SHIFT_COMPLETE failures=%d"),Fail);
    FPlatformMisc::RequestExitWithStatus(false,Fail?1:0);
}

