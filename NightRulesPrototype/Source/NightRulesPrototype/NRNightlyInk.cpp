#include "NRGame.h"
#include "Camera/CameraComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Compression.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHITypes.h"
#include "Serialization/JsonSerializer.h"
#include "Widgets/Layout/SScrollBox.h"

namespace NRPrint
{
constexpr int W=1024,H=1320,Strip=W*64,PageBytes=W*H*4;
bool InReader(int Y,float Top,float Height)
{
    return Y*900.f/W>=Top && (Y+64)*900.f/W<=Top+Height;
}
void Paint(uint8* Out,const uint8* Base,const uint8* Mask,int Edge)
{
    FMemory::Memcpy(Out,Base,Strip*4);
    constexpr int Ink[]={22,25,139};
    for(int P=0;P<Strip;++P){
        int A=Mask[P];
        if(!A || P%W+(P/W-32)/5>=Edge)continue;
        for(int C=0;C<3;++C) Out[4*P+C]=(Base[4*P+C]*(255-A)+Ink[C]*A+127)/255;
    }
}
}

void ANRGameMode::InitNightlyInk()
{
    using namespace NRPrint;
    if(!RulesMaterial || !RulesUIMaterial)return;
    FString Json;
    TArray<TSharedPtr<FJsonValue>> Rows;
    TArray<uint8> Packed;
    const FString Dir=FPaths::ProjectContentDir()/TEXT("Data");
    if(!FFileHelper::LoadFileToString(Json,*(Dir/TEXT("rules-print.json"))) ||
       !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Rows) || Rows.Num()!=4 ||
       !FFileHelper::LoadFileToArray(Packed,*(Dir/TEXT("rules-print.bin")))){
        UE_LOG(LogTemp,Warning,TEXT("Missing nightly rule sheet. Using original page."));
        return;
    }
    for(int I=0;I<4;++I){
        auto Obj=Rows[I]->AsObject();
        auto& B=RuleBands[I];
        int32 Day=0;
        if(!Obj || !Obj->TryGetNumberField(TEXT("day"),Day) || Day!=I+2 ||
            !Obj->TryGetNumberField(TEXT("rule"),B.Clause) ||
            !Obj->TryGetNumberField(TEXT("y"),B.Y) || B.Y<0 || B.Y>H-64 ||
            !Obj->TryGetStringField(TEXT("first"),B.First) || !Obj->TryGetStringField(TEXT("reply"),B.Reply))return;
        B.FirstKey=FString::Printf(TEXT("ink_%d_first"),B.Clause);
        B.ReplyKey=FString::Printf(TEXT("ink_%d_reply"),B.Clause);
    }
    RulePrintData.SetNumUninitialized(PageBytes+4*Strip);
    if(!FCompression::UncompressMemory(NAME_Zlib,RulePrintData.GetData(),RulePrintData.Num(),Packed.GetData(),Packed.Num()))return;
    PrintedRules=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8,NAME_None,TConstArrayView64<uint8>(RulePrintData.GetData(),PageBytes));
    if(!PrintedRules)return;
    PrintedRules->SRGB=true;
    PrintedRules->NeverStream=true;
    PrintedRules->UpdateResource();
    RulesMaterial->SetTextureParameterValue(TEXT("Feed"),PrintedRules);
    RulesUIMaterial->SetTextureParameterValue(TEXT("Feed"),PrintedRules);
}

void ANRGameMode::TickNightlyInk(float Delta)
{
    using namespace NRPrint;
    if(!PrintedRules || !Player)return;
    const int Day=Finale.Active?5:Shift.Day;
    const FVector Board=NRLayout::OfficeWallPoint(FVector(0,-469.9f,140));
    for(int I=0;I<4;++I){
        auto& B=RuleBands[I];
        const bool First=Shift.Clues.Contains(B.FirstKey),Reply=Shift.Clues.Contains(B.ReplyKey);
        if(Reply) B.Time=6;
        else if(Day!=I+2 || B.Time>=6 || (!First && B.Time>=3)) B.Time=First?3:0;
        else if(First && B.Time<3) B.Time=3;
        if(Day==I+2 && !Reply && !Paused && !Dead && !Finished && !bTitleActive && !Threat && !DreamActive &&
           !ExecutionActive && !ConversationLocked() && Finale.Outcome.IsEmpty() &&
           (Finale.Active?Finale.Contacted:Shift.Clues.Contains(FString::FromInt(Day)))){
            FVector At=Board+FVector(0,0,44-(B.Y+32)*88.f/H);
            FVector Ray=At-Player->Camera->GetComponentLocation();
            bool Visible=Page.IsEmpty() && NRLayout::InOffice(Player->GetActorLocation()) && Ray.Size()<240 &&
                FVector::DotProduct(Ray.GetSafeNormal(),Player->Camera->GetForwardVector())>.93f;
            if(RulesView && DocumentScroll) Visible=InReader(B.Y,DocumentScroll->GetScrollOffset(),DocumentScroll->GetCachedGeometry().GetLocalSize().Y);
            if(Visible && Delta>0){
                float Before=B.Time;
                B.Time=FMath::Min(First?6.f:3.f,B.Time+Delta);
                if(Before==0 || (Before<3.6f && B.Time>=3.6f)) DemoSound(TEXT("pen_scratch"),At,.22f);
                if(B.Time>Before && B.Time==(First?6.f:3.f)){
                    Shift.Clues.Add(First?B.ReplyKey:B.FirstKey);
                    Shift.Notes+=FString::Printf(TEXT("%d일차  /  수칙 %d번 옆  「%s」\n"),Day,B.Clause,First?*B.Reply:*B.First);
                    Record(TEXT("red"),First?B.ReplyKey:B.FirstKey);
                }
            }
        }
        int Edge=B.Time==0?0:B.Time<3?80+int(530*B.Time/3):610+int(414*FMath::Max(0.f,B.Time-3.6f)/2.4f+.01f);
        if(B.Shown==Edge)continue;
        B.Shown=Edge;
        if(!PrintedRules->GetResource())continue;
        auto* Pixels=static_cast<uint8*>(FMemory::Malloc(Strip*4));
        Paint(Pixels,RulePrintData.GetData()+B.Y*W*4,RulePrintData.GetData()+PageBytes+I*Strip,Edge);
        PrintedRules->UpdateTextureRegions(0,1,new FUpdateTextureRegion2D(0,B.Y,0,0,W,64),W*4,4,Pixels,
            [](uint8* Data,const FUpdateTextureRegion2D* Region){FMemory::Free(Data);delete Region;});
    }
}
void ANRGameMode::NightlyInkTest()
{
    using namespace NRPrint;
    int Errors=0;
    auto Check=[&](bool OK,const TCHAR* Label){
        if(!OK){++Errors;UE_LOG(LogTemp,Error,TEXT("NR_INK FAIL %s day=%d"),Label,Shift.Day);}
    };
    ANRProp* Board=nullptr;
    for(auto* P:Props)if(P->Id==TEXT("rules"))Board=P;
    Check(PrintedRules && Board,TEXT("paper loaded"));
    if(PrintedRules && Board){
        Check(RulesMaterial->K2_GetTextureParameterValue(TEXT("Feed"))==PrintedRules &&
            RulesUIMaterial->K2_GetTextureParameterValue(TEXT("Feed"))==PrintedRules,TEXT("shared paper"));
        Player->SetActorLocation(FVector(270,-710,100));
        Player->Camera->SetWorldRotation(FRotator(0,-90,0));
        for(int I=0;I<4;++I){
            auto& B=RuleBands[I];
            Shift.Day=I+2;
            Finale.Active=Shift.Day==5;
            TickNightlyInk(1);
            Check(B.Time==0,TEXT("before call"));
            if(Finale.Active)Finale.Contacted=true;
            else Shift.Clues.Add(FString::FromInt(Shift.Day));
            Use(Board);
            Check(RulesView && InReader(B.Y,B.Y*900.f/W-175,300) && !InReader(B.Y,0,200),TEXT("reader"));
            Escape();
            Player->Camera->SetWorldRotation(FRotator(0,90,0));
            TickNightlyInk(7);
            Check(B.Time==0,TEXT("look away"));
            Player->Camera->SetWorldRotation(FRotator(-5,-90,0));
            TickNightlyInk(3);
            Check(B.Shown==610 && Shift.Notes.Contains(B.First) && !Shift.Notes.Contains(B.Reply),TEXT("first only"));
            const auto Saved=Shift;
            TickNightlyInk(3);
            Check(B.Shown==1024 && Shift.Notes.Contains(B.Reply),TEXT("reply"));
            Shift=Saved;
            TickNightlyInk(0);
            Check(B.Shown==610 && !Shift.Notes.Contains(B.Reply),TEXT("restore"));
            TickNightlyInk(3);
            TArray<uint8> Out;
            Out.SetNumUninitialized(Strip*4);
            const auto* Base=RulePrintData.GetData()+B.Y*W*4;
            Paint(Out.GetData(),Base,RulePrintData.GetData()+PageBytes+I*Strip,610);
            int Left=0,Right=0;
            for(int P=0;P<Strip;++P)if(Out[4*P]!=Base[4*P]) ++(P%W<610?Left:Right);
            Check(Left>100 && Right==0,TEXT("reply concealed"));
        }
        Finale.Active=false;
        Shift=FShift();
        TickNightlyInk(0);
        for(auto& B:RuleBands)Check(B.Shown==0,TEXT("reset"));
    }
    UE_LOG(LogTemp,Display,TEXT("NR_INK_COMPLETE failures=%d"),Errors);
    FPlatformMisc::RequestExitWithStatus(false,Errors?1:0);
}
