#include "NRHandover.h"
#include "NRGame.h"
#include "Kismet/GameplayStatics.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Crc.h"
#include "HAL/PlatformMisc.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "InputKeyEventArgs.h"

namespace NRHandover {
namespace {
constexpr uint32 Format=0x4E520001;
constexpr int32 MaxBytes=2*1024*1024;
struct FRecord {
    int64 Serial=0;
    ANRGameMode::FShift Shift;
    ANRGameMode::FComplaintState Log;
    TSet<FString> Evidence,Collected;
    TMap<FString,FString> Journal;
    int32 Carts=0;
    float UV=0,Elapsed=0,Ink=0;
    bool ReadRules=false,Red=false,Entered=false,Witnessed=false,RoundFiled=false;
    void Serialize(FArchive& Ar){
        Ar<<Serial<<Shift.Day<<Shift.Clues<<Shift.Notes<<Evidence<<Collected<<Journal;
        Ar<<Carts<<UV<<Elapsed<<Ink<<ReadRules<<Red<<Entered<<Witnessed<<RoundFiled;
        Ar<<Log.Plan<<Log.LedgerLine<<Log.Sources<<Log.Reports<<Log.AnomalyReady<<Log.AnomalySeen<<Log.Entered;
        int32 Count=Log.Rows.Num();Ar<<Count;
        if(Count<0 || Count>256){Ar.SetError();return;}
        if(Ar.IsLoading())Log.Rows.SetNum(Count);
        for(auto& Row:Log.Rows)Ar<<Row.Source<<Row.Time<<Row.Room<<Row.Content<<Row.Rooms<<Row.Contents<<Row.Written<<Row.Unauthored<<Row.InkChars;
    }
};
int32 TestDay(){
    int32 Day=0;FParse::Value(FCommandLine::Get(),TEXT("NRSaveDay="),Day);
    return Day>=1 && Day<=5?Day:0;
}
bool Fixture(){
    if(TestDay())return true;
    return FParse::Param(FCommandLine::Get(),TEXT("NRSaveWrite")) || FParse::Param(FCommandLine::Get(),TEXT("NRSaveRead"));
}
bool Enabled(){
    return Fixture() || (!FString(FCommandLine::Get()).Contains(TEXT("-NR")) && !FParse::Param(FCommandLine::Get(),TEXT("unattended")));
}
FString Slot(int32 Index){
    return FString(Fixture()?TEXT("NR_Automation_Handover_"):TEXT("NR_Handover_"))+FString::FromInt(Index);
}
bool ReadSlot(int32 Index,FRecord& Out){
    TArray<uint8> Bytes;
    if(!UGameplayStatics::LoadDataFromSlot(Bytes,Slot(Index),0) || Bytes.Num()<16 || Bytes.Num()>MaxBytes)return false;
    FMemoryReader Reader(Bytes,true);Reader.SetLimitSize(Bytes.Num());
    uint32 Version=0,CRC=0;Reader<<Version<<CRC;
    if(Version!=Format || CRC!=FCrc::MemCrc32(Bytes.GetData()+8,Bytes.Num()-8))return false;
    FRecord Data;Data.Serialize(Reader);
    if(Reader.IsError() || Reader.Tell()!=Bytes.Num() || Data.Serial<=0 || Data.Serial>=MAX_int64-1 ||
        Data.Shift.Day<1 || Data.Shift.Day>4 || Data.Carts<0 || !FMath::IsFinite(Data.UV) || Data.UV<0 ||
        !FMath::IsFinite(Data.Elapsed) || !FMath::IsFinite(Data.Ink) || Data.Log.Plan<0 || Data.Log.Plan>3)return false;
    Out=MoveTemp(Data);return true;
}
int32 Latest(FRecord& Out){
    int32 Best=INDEX_NONE;
    for(int32 I=0;I<2;++I){
        FRecord Candidate;
        if(ReadSlot(I,Candidate) && Candidate.Serial>Out.Serial){Best=I;Out=MoveTemp(Candidate);}
    }
    return Best;
}
bool Write(ANRGameMode& G){
    FRecord Previous;
    const int32 Target=Latest(Previous)==0?1:0;
    FRecord Data;Data.Serial=Previous.Serial+1;
    Data.Shift=G.Shift;Data.Log=G.ComplaintLog;Data.Evidence=G.Evidence;Data.Collected=G.Collected;
    for(const auto& Id:G.Evidence)if(const FString* Value=G.Documents.Find(Id))Data.Journal.Add(Id,*Value);
    Data.Carts=G.Player->Cartridges;Data.UV=G.Player->UVRemaining;Data.Elapsed=G.Elapsed;Data.Ink=G.RuleInk;
    Data.ReadRules=G.ReadRules;Data.Red=G.Red;Data.Entered=G.RoomEntered;Data.Witnessed=G.Witnessed;Data.RoundFiled=G.RoundFiled;
    TArray<uint8> Bytes;FMemoryWriter Writer(Bytes,true);
    uint32 Version=Format,CRC=0;Writer<<Version<<CRC;Data.Serialize(Writer);
    if(Writer.IsError() || Bytes.Num()>MaxBytes)return false;
    CRC=FCrc::MemCrc32(Bytes.GetData()+8,Bytes.Num()-8);
    Writer.Seek(4);Writer<<CRC;
    FRecord Verify;
    return UGameplayStatics::SaveDataToSlot(Bytes,Slot(Target),0) && ReadSlot(Target,Verify) && Verify.Serial==Data.Serial;
}
void Test(ANRGameMode* G){
    bool OK=true;
    if(const int32 Day=TestDay()){
        auto Act=[&](const TCHAR* Id,int Floor=-1){
            G->Page.Empty();
            for(auto* P:G->Props)if(P->Id==Id && (Floor<0 || FMath::Abs(P->GetActorLocation().Z-320*Floor)<110)){
                if(P->IsHidden())OK=false;
                G->Use(P);return;
            }
            OK=false;
        };
        if(Day==1){
            G->FinaleConfirm=0;G->Evidence.Add(TEXT("final_call"));G->EndDemo();
        }else{
            OK=G->Shift.Day==Day && G->Evidence.Contains(TEXT("final_call")) && !G->Page.IsEmpty();
            Act(TEXT("phone"));
            if(Day==2){
                Act(TEXT("door_arch_shower_1"));Act(TEXT("counter"),1);Act(TEXT("door_203"));
                Act(TEXT("door_209"));Act(TEXT("shift_packet"));Act(TEXT("recent_washer"));Act(TEXT("counter"),1);
            }else if(Day==3){
                OK=OK && G->Shift.Has(TEXT("repair"));
                Act(TEXT("door_105"));Act(TEXT("final_port"));Act(TEXT("final_note"));Act(TEXT("final_key"));Act(TEXT("final_box"));
            }else if(Day==4){
                OK=OK && G->Shift.Has(TEXT("key")) && G->Shift.Has(TEXT("box"));
                Act(TEXT("counter"),2);Act(TEXT("door_310"));Act(TEXT("shift_receipt"));
                Act(TEXT("door_arch_kitchen_2"));Act(TEXT("door_arch_kitchen_2"));Act(TEXT("final_tools"));Act(TEXT("final_seal"));
            }else{
                OK=OK && G->Finale.MinseoRescued && G->Finale.KeyHeld && G->Finale.BoxUnlocked && !G->Finale.Sealed;
                Act(TEXT("door_105"));Act(TEXT("door_204"));Act(TEXT("door_301"));
                G->Player->SetActorLocation(FVector(-400,-135,730));Act(TEXT("door_arch_escape_2"));Act(TEXT("door_arch_escape_2"));G->Page.Empty();
                for(int32 I=0;I<300 && G->Finale.Evacuating;++I)G->Tick(.5f);
                G->Player->SetActorLocation(FVector(-650,-135,730));Act(TEXT("final_depart"));
                for(int32 I=0;I<180 && !G->Finished;++I)G->Tick(.5f);
                OK=OK && G->Finished && G->EvacuatedCount()==15 && G->Finale.Outcome==TEXT("TRUE");
            }
            if(Day<5){Act(TEXT("roster"));G->ConfirmFinale();}
        }
        FRecord Data;OK=OK && G->Finished && Latest(Data)!=INDEX_NONE && Data.Shift.Day==FMath::Min(Day,4);
        UE_LOG(LogTemp,Display,TEXT("NR_RESUME day=%d restored=%d outcome=%s evac=%d"),Day,G->Shift.Day,*G->Finale.Outcome,G->EvacuatedCount());
    }else if(FParse::Param(FCommandLine::Get(),TEXT("NRSaveWrite"))){
        G->Shift.Day=3;G->Shift.Notes=TEXT("민서의 연락");G->Shift.Clues.Add(TEXT("repair"));
        G->Evidence.Add(TEXT("final_call"));G->Evidence.Add(TEXT("202_avoided"));
        G->ComplaintLog.Plan=2;auto& Row=G->ComplaintLog.Rows.AddDefaulted_GetRef();Row.Room=TEXT("203호");Row.Content=TEXT("누수");Row.Written=true;
        G->Player->Cartridges=3;G->Player->UVRemaining=19.5f;
        G->Collected.Add(TEXT("cart_start"));
        OK=Write(*G);
        G->Shift.Day=4;
        for(const TCHAR* Key:{TEXT("saved"),TEXT("key"),TEXT("port"),TEXT("box"),TEXT("tools"),TEXT("seal")})G->Shift.Clues.Add(Key);
        G->FinaleConfirm=3;G->Page=TEXT("인계");G->ConfirmFinale();
        FRecord Check;OK=OK && Latest(Check)!=INDEX_NONE && Check.Shift.Day==4 && G->Finished;
    }else{
        OK=G->FinaleConfirm==4 && G->Page.Contains(TEXT("DAY 5"));
        G->ConfirmFinale();
        OK=OK && G->Shift.Day==5 && G->Finale.Active && G->Finale.KeyHeld && G->Finale.ReturnPortKnown &&
            G->Finale.BoxUnlocked && G->Finale.MinseoRescued && !G->Finale.Sealed && G->Finale.Tools &&
            G->Evidence.Contains(TEXT("final_call")) && G->Evidence.Contains(TEXT("202_avoided")) &&
            G->Player->Cartridges==3 && G->Player->UVRemaining==19.5f && G->ComplaintLog.Plan==2 &&
            G->ComplaintLogText().Contains(TEXT("누수")) && G->Shift.Notes.Contains(TEXT("민서의 연락"));
        for(auto* P:G->Props)if(P->Id==TEXT("cart_start") || P->Id==TEXT("final_key"))OK=OK && P->IsHidden();
        FRecord LatestData;const int32 I=Latest(LatestData);
        if(I!=INDEX_NONE){
            TArray<uint8> Bytes;UGameplayStatics::LoadDataFromSlot(Bytes,Slot(I),0);
            if(Bytes.Num()>8){Bytes.Last()^=1;UGameplayStatics::SaveDataToSlot(Bytes,Slot(I),0);}
            FRecord Backup;OK=OK && Latest(Backup)==1-I && Backup.Shift.Day==3;
        }else OK=false;
    }
    UE_LOG(LogTemp,Display,TEXT("NR_HANDOVER_COMPLETE failures=%d"),OK?0:1);
    FPlatformMisc::RequestExitWithStatus(false,OK?0:1);
}
}
void Offer(ANRGameMode& G){
    if(!Enabled())return;
    FRecord Data;
    if(Latest(Data)!=INDEX_NONE){
        G.FinaleConfirm=4;
        G.Page=FString::Printf(TEXT("해담고시원  /  야간 근무\n\nDAY %d  ·  근무 시작부터 이어하기\n\n이전 근무의 인계 기록이 남아 있습니다.\n새로 시작해도 첫날 근무를 마칠 때까지 기존 기록은 유지됩니다."),Data.Shift.Day+1);
    }else if(UGameplayStatics::DoesSaveGameExist(Slot(0),0) || UGameplayStatics::DoesSaveGameExist(Slot(1),0)){
        G.Page=TEXT("인계 기록을 읽을 수 없습니다.\n[Esc] 첫날부터 시작");
    }
    if(TestDay()>1){
        FTimerHandle Input,Verify;
        G.GetWorld()->GetTimerManager().SetTimer(Input,FTimerDelegate::CreateWeakLambda(&G,[&G]{
            auto* V=G.GetWorld()->GetGameViewport();
            for(auto Event:{IE_Pressed,IE_Released})V->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Enter,Event,Event==IE_Pressed?1.f:0.f,1,FInputDeviceId::CreateFromInternalId(0),false,V->Viewport));
        }),.6f,false);
        G.GetWorld()->GetTimerManager().SetTimer(Verify,FTimerDelegate::CreateWeakLambda(&G,[&G]{Test(&G);}),1.2f,false);
    }else if(Fixture())G.GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(&G,[&G]{Test(&G);}));
}
void Store(ANRGameMode& G){
    if(!Enabled() || G.Finale.Active || G.Shift.Day<1 || G.Shift.Day>4)return;
    G.Page+=Write(G)?TEXT("\n\n다음 근무부터 이어할 수 있습니다."):TEXT("\n\n자동 저장 실패. 게임을 종료하면 이번 인계가 사라집니다.");
}
void Resume(ANRGameMode& G){
    G.FinaleConfirm=0;FRecord Data;
    if(Latest(Data)==INDEX_NONE){G.Page=TEXT("인계 기록을 불러오지 못했습니다. [Esc] 첫날부터 시작");return;}
    G.Shift=MoveTemp(Data.Shift);G.ComplaintLog=MoveTemp(Data.Log);
    G.Evidence=MoveTemp(Data.Evidence);G.Collected=MoveTemp(Data.Collected);
    G.Documents.Append(Data.Journal);
    G.Player->Cartridges=Data.Carts;G.Player->UVRemaining=Data.UV;G.Elapsed=Data.Elapsed;G.RuleInk=Data.Ink;
    G.ReadRules=Data.ReadRules;G.Red=Data.Red;G.RoomEntered=Data.Entered;G.Witnessed=Data.Witnessed;G.RoundFiled=Data.RoundFiled;
    for(auto* P:G.Props)if(G.Collected.Contains(P->Id) && (P->Id.StartsWith(TEXT("cart_")) || P->Id==TEXT("spare_fuse"))){
        P->SetActorHiddenInGame(true);P->SetActorEnableCollision(false);
    }
    const bool Wake=G.Evidence.Contains(TEXT("dream_wake"));
    if(G.WakeTrace){G.WakeTrace->SetActorHiddenInGame(!Wake);G.WakeTrace->SetActorEnableCollision(Wake);}
    G.NextNight();
}
}
