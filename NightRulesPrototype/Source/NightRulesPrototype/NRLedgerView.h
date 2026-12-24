#pragma once
#include "NRGame.h"
#include "Widgets/Layout/SConstraintCanvas.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"

namespace NRLedgerView
{
using FGame=ANRGameMode;
inline bool Planning(const FGame& G){return G.ComplaintPlanning && !G.RoundFiled;}
inline bool Editing(const FGame& G){return G.ComplaintWriting==INDEX_NONE && G.ComplaintLog.Rows.IsValidIndex(G.ComplaintEditing);}
inline bool Review(const FGame& G){return !G.ReadRules && Editing(G) && !Planning(G) && G.ComplaintLog.Rows[G.ComplaintEditing].Source==TEXT("first_call");}
inline FString Heading(const FGame& G)
{
    if(Review(G))return TEXT("접수 전에 수칙을 확인하자");
    if(Planning(G))return TEXT("어떤 근거로 보고할까?");
    if(G.ComplaintWriting!=INDEX_NONE)return TEXT("기록하는 중…");
    if(Editing(G))return G.ComplaintStep?TEXT("무슨 일이 있었나?"):TEXT("어느 호실로 적을까?");
    return G.RoundFiled?TEXT("보고 완료"):G.ComplaintLog.Plan?TEXT("보고 전 확인"):TEXT("접수 완료");
}
inline FString Option(const FGame& G,int I)
{
    if(Review(G))return I==0?TEXT("5    야간수칙 펼치기"):I==1?TEXT("전화  /  김민서"):TEXT("접수 시각");
    if(Planning(G)){
        const TCHAR* Names[]={TEXT("입주민 증언"),TEXT("녹화와 설비"),TEXT("증언과 현장 기록 대조")};
        return FString(Names[I])+(G.ComplaintLog.Plan==I+1?TEXT("   ·   현재 방침"):TEXT(""));
    }
    if(Editing(G)){
        const auto& R=G.ComplaintLog.Rows[G.ComplaintEditing];
        const auto& Choices=G.ComplaintStep?R.Contents:R.Rooms;
        if(!Choices.IsValidIndex(I))return {};
        if(R.Source==TEXT("first_call") && !G.ComplaintStep){
            const TCHAR* Rooms[]={TEXT("203호"),TEXT("202호"),TEXT("호수 미상")};
            return Rooms[I];
        }
        return Choices[I];
    }
    if(G.ComplaintWriting!=INDEX_NONE || !G.FirstComplaintWritten())return {};
    if(G.ComplaintLog.Plan){
        if(I==0)return G.InvestigationPlanName();
        if(I==1)return G.CCTVReset?TEXT("CCTV 복구 완료"):TEXT("CCTV 복구 필요");
        return G.RoundFiled?TEXT("PC에 보고함"):G.InvestigationPlanComplete() && G.CCTVReset?TEXT("PC 보고 가능"):TEXT("추가 확인 필요");
    }
    return I==0?TEXT("첫 순찰"):I==1?TEXT("야간수칙 2번"):TEXT("근무 기록");
}
inline FString Targets(const FGame& G,int Plan)
{
    TArray<FString> Pending;
    if(Plan!=2){
        if(!G.Evidence.Contains(TEXT("resident_105")))Pending.Add(TEXT("105호"));
        if(!G.Evidence.Contains(TEXT("resident_203")) && !G.Evidence.Contains(TEXT("resident_203_safe")))Pending.Add(TEXT("203호"));
    }
    if(Plan!=1){
        if(!G.Evidence.Contains(TEXT("log_recording_reviewed")))Pending.Add(TEXT("2층 녹화 되감기"));
        if(!G.Evidence.Contains(TEXT("sealed_panel")))Pending.Add(TEXT("서쪽 점검구"));
        if(Plan==2 && G.Evidence.Contains(TEXT("receipt_recheck")) && !G.Evidence.Contains(TEXT("resident_203")) && !G.Evidence.Contains(TEXT("resident_203_safe")))Pending.Add(TEXT("203호 재확인"));
    }
    if(Pending.IsEmpty())return TEXT("필요한 증거를 모두 확인했다.");
    return TEXT("미확인   ")+FString::Join(Pending,TEXT(" · "));
}
inline FString Detail(const FGame& G,int I)
{
    if(Review(G))return I==0?TEXT("1번에 어떤 호수를 적을지 쓰여 있다."):I==1?TEXT("“옆방에서 계속 의자를 끌어요.”"):G.ComplaintLog.Rows[G.ComplaintEditing].Time+TEXT("   통화 시각이 자동으로 적힌다.");
    if(Planning(G))return Targets(G,I+1);
    if(Editing(G)){
        const auto& R=G.ComplaintLog.Rows[G.ComplaintEditing];
        if(R.Source==TEXT("first_call") && !G.ComplaintStep){
            const TCHAR* Why[]={TEXT("신고자 김민서의 방으로 접수한다."),TEXT("소음이 난 방으로 적고 203호 진술을 받는다."),TEXT("발신지 확인을 위해 203호 진술을 받는다.")};
            return Why[I];
        }
        return {};
    }
    if(G.ComplaintWriting!=INDEX_NONE || !G.FirstComplaintWritten())return {};
    if(G.ComplaintLog.Plan){
        if(I==0)return Targets(G,G.ComplaintLog.Plan);
        if(I==1)return G.CCTVReset?TEXT("복구 시각을 기록했다."):TEXT("야간수칙 3번 참조");
        return G.RoundFiled?TEXT("제출한 방침은 바꿀 수 없다."):TEXT("제출 전까지 4번으로 방침 변경 가능");
    }
    if(I==0)return TEXT("관리실 문이 열렸다. 203호에 들러 보자.");
    if(I==1)return TEXT("공실을 열기 전에 2번 옆의 글을 확인하자.");
    return TEXT("기입한 내용이 PC 보고서에 그대로 남는다.");
}
inline FString Tip(const FGame& G)
{
    if(Review(G))return TEXT("두 호수가 언급됐다. 장부에는 한 곳만 적을 수 있다.");
    if(Planning(G))return TEXT("선택한 증거만 필수다. CCTV 복구는 공통이다.");
    if(G.ComplaintWriting!=INDEX_NONE)return TEXT("마지막 글자까지 적으면 저장된다.");
    if(Editing(G)){
        const auto& R=G.ComplaintLog.Rows[G.ComplaintEditing];
        if(G.ComplaintStep)return R.Room+TEXT("   /   선택한 내용이 보고서에 남는다.");
        if(R.Source==TEXT("first_call"))return TEXT("수칙 1번을 참고하자. 호수에 따라 확인 절차가 달라진다.");
        FString Title=G.Documents.FindRef(R.Source);int32 Last;
        if(Title.FindChar(TEXT('\n'),Last))Title=Title.Left(Last);
        return R.Time+TEXT("   /   ")+Title;
    }
    if(G.RoundFiled)return TEXT("근무 기록에서 조사 결과를 다시 볼 수 있다.");
    if(G.ComplaintLog.Plan)return TEXT("확인한 증거는 방침을 바꿔도 남는다.");
    if(!G.FirstComplaintWritten())return TEXT("전화를 받으면 접수할 민원이 생긴다.");
    return G.Evidence.Contains(TEXT("receipt_recheck"))?TEXT("후속 보고 때 203호의 진술이 추가로 필요하다."):TEXT("접수한 시각과 발신 호수를 기록했다.");
}

inline TSharedRef<SWidget> Build(FGame* G)
{
    constexpr int W=1120,H=650;
    const auto White=FCoreStyle::Get().GetBrush("WhiteBrush");
    const FLinearColor Ink=FLinearColor::FromSRGBColor(FColor(38,35,29));
    const FLinearColor Pen=FLinearColor::FromSRGBColor(FColor(15,41,82));
    const FLinearColor Red=FLinearColor::FromSRGBColor(FColor(143,45,33));
    const FLinearColor Rule(.038f,.08f,.069f,.55f);
    auto Sheet=SNew(SConstraintCanvas);
    auto Place=[Sheet](float X,float Y,float Width,float Height,TSharedRef<SWidget> Widget){
        Sheet->AddSlot().Anchors(FAnchors(0,0)).Alignment(FVector2D::ZeroVector).Offset(FMargin(X,Y,Width,Height))[Widget];
    };
    // One shared paper surface. Keep the ink and rules at Slate resolution.
    const FString Key=TEXT("ledger_backing");
    auto* Paper=G->StoryTextures.FindRef(Key);
    if(!Paper && FApp::CanEverRender()){
        Paper=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8);
        auto& Data=Paper->GetPlatformData()->Mips[0].BulkData;
        auto* Pixels=static_cast<FColor*>(Data.Lock(LOCK_READ_WRITE));
        FRandomStream Grain(212);
        for(int X=0;X<W;++X){
            float D=FMath::Abs(X-559.5f),Edge=559.5f-D;
            float Fold=FMath::Exp(-D/18.f), Rim=FMath::Exp(-Edge/11.f);
            float Shade=1-0.49f*Fold-0.15f*Rim+.05f*FMath::Exp(-FMath::Square((D-40)/24));
            float Top=19+13*Fold+5*Rim+2*FMath::Sin(X*.013f);
            for(int Y=0;Y<H;++Y){
                float V=FMath::Min(float(Y),float(H-1-Y));
                int N=Grain.RandRange(-6,6);
                FColor C(40+N,52+N,45+N);
                if(Edge<4 || V<4)C=FColor::Transparent;
                else if(Edge>=12 && V>Top-7){
                    float A=Shade-.14f*FMath::Exp(-(V-Top)/17.f);
                    if(Edge<19 || V<Top)A*=((X+Y)%3==0?.55f:.81f);
                    if(D<1)A*=.58f;
                    C=FColor(int(245*A)+N,int(232*A)+N,int(201*A)+N);
                }
                Pixels[Y*W+X]=C;
            }
        }
        Data.Unlock();Paper->NeverStream=true;Paper->SRGB=true;Paper->UpdateResource();
        G->StoryTextures.Add(Key,Paper);
    }
    auto Back=MakeShared<FSlateBrush>();
    Back->SetResourceObject(Paper);Back->ImageSize=FVector2D(W,H);Back->DrawAs=ESlateBrushDrawType::Image;
    Place(0,0,W,H,SNew(SImage).Image_Lambda([Back]{return &Back.Get();}));
    auto Line=[=](int X,int Y,int Width,int Height,FLinearColor Color){
        Place(X,Y,Width,Height,SNew(SBorder).Padding(0).BorderImage(White).BorderBackgroundColor(Color));
    };
    auto Write=[=](int X,int Y,int Width,int Height,int Size,FLinearColor Color,TFunction<FString()> Value,bool Hand=false,bool Center=false){
        FSlateFontInfo Font(FPaths::ProjectContentDir()/(Hand?TEXT("Fonts/NanumBrushScript-Regular.ttf"):TEXT("Fonts/NanumMyeongjo-Bold.ttf")),Size);
        Place(X,Y,Width,Height,SNew(SScaleBox).HAlign(Center?HAlign_Center:HAlign_Left).VAlign(VAlign_Center)
            .Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
            [SNew(STextBlock).Font(Font).ColorAndOpacity(Color).Text_Lambda([Value]{return FText::FromString(Value());})]);
    };
    Write(52,49,180,36,16,Ink,[]{return TEXT("해담고시원");});
    Write(52,89,456,58,28,Ink,[]{return TEXT("야 간 근 무 일 지");},false,true);
    Line(449,49,63,2,Red);Line(449,83,63,2,Red);Line(449,50,2,34,Red);Line(510,50,2,34,Red);
    Write(450,49,61,36,16,Red,[]{return TEXT("당직");},false,true);
    for(int X:{50,151,520})Line(X,168,1,339,Rule);
    Line(154,168,1,339,Red);
    Line(50,168,471,2,Rule);Line(50,210,471,1,Rule);
    Write(51,169,99,40,16,Ink,[]{return TEXT("시 각");},false,true);
    Write(156,169,363,40,16,Ink,[]{return TEXT("호실 및 접수 내용");},false,true);
    for(int I=0;I<4;++I){
        auto Index=[G,I]{
            int Last=G->ComplaintLog.Rows.Num()-1;
            if(G->ComplaintWriting!=INDEX_NONE)Last=G->ComplaintWriting;
            else if(Editing(*G) && !Planning(*G))Last=G->ComplaintEditing;
            return FMath::Max(0,Last-3)+I;
        };
        int Y=211+74*I;
        Line(50,Y+73,471,1,Rule);
        Write(55,Y,92,70,25,Pen,[=]()->FString{
            int J=Index();return G->ComplaintLog.Rows.IsValidIndex(J)?G->ComplaintLog.Rows[J].Time:FString();
        },true,true);
        Write(166,Y,343,36,21,Pen,[=]()->FString{
            int J=Index();if(!G->ComplaintLog.Rows.IsValidIndex(J))return {};
            const auto& R=G->ComplaintLog.Rows[J];return R.Unauthored?FString():R.Room;
        },true);
        Write(166,Y+32,343,40,23,Pen,[=]()->FString{
            int J=Index();if(!G->ComplaintLog.Rows.IsValidIndex(J))return {};
            const auto& R=G->ComplaintLog.Rows[J];
            if(R.Unauthored)return R.Content.RightChop(R.Time.Len()+3);
            return R.Written?R.Content:R.Content.Left(FMath::Max(0,R.InkChars-R.Time.Len()-R.Room.Len()-6));
        },true);
    }
    Write(51,532,116,48,16,Ink,[]{return TEXT("조사 방침");});
    Write(180,531,336,50,24,Pen,[G]()->FString{return G->ComplaintLog.Plan?G->InvestigationPlanName():FString();},true);
    Line(50,582,471,1,Rule);
    Write(603,60,460,54,25,Ink,[G]()->FString{
        if(Planning(*G))return TEXT("후속 조사");
        if(Review(*G))return TEXT("전화 메모");
        if(Editing(*G))return G->ComplaintStep?TEXT("민원 내용"):TEXT("접수 호실");
        if(!G->FirstComplaintWritten())return TEXT("당직 메모");
        return Heading(*G);
    });
    Line(601,127,466,2,Rule);Line(601,132,466,1,Rule);
    Write(603,146,462,52,23,Pen,[G]()->FString{
        if(Review(*G)||(Editing(*G)&&!Planning(*G)&&!G->ComplaintStep&&G->ComplaintLog.Rows[G->ComplaintEditing].Source==TEXT("first_call")))
            return TEXT("“옆방에서 계속 의자를 끌어요.”");
        if(Planning(*G))return TEXT("보고 전, CCTV는 꼭 복구할 것.");
        return Tip(*G);
    },true);
    for(int I=0;I<3;++I){
        int Y=220+117*I;
        Line(601,Y+99,466,1,Rule);
        Write(606,Y,456,48,20,Ink,[=]()->FString{
            if(Review(*G))return I==0?TEXT("203호　김민서"):I==1?TEXT("202호　옆방"):TEXT("야간수칙 제1항");
            auto S=Option(*G,I);
            if(!S.IsEmpty()&&(Planning(*G)||Editing(*G)))S=FString::Printf(TEXT("%d.   "),I+1)+S;
            return S;
        });
        Write(609,Y+45,453,45,17,Pen,[=]()->FString{
            if(Review(*G))return I==0?TEXT("전화가 걸려 온 방"):I==1?TEXT("소리가 났다는 방"):TEXT("어느 쪽을 적을지 수칙부터 확인하자.");
            return Detail(*G,I);
        });
    }
    return SNew(SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor(0,0,0,.41f)).Padding(6)
        .Visibility_Lambda([G]{return G->ComplaintView && !G->RulesView && !G->Page.IsEmpty() && !G->Paused?EVisibility::HitTestInvisible:EVisibility::Collapsed;})
        [SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
         [SNew(SVerticalBox)
          +SVerticalBox::Slot().AutoHeight()[SNew(SBox).WidthOverride(W).HeightOverride(H)[Sheet]]
          +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,8)
           [SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",17)).ColorAndOpacity(FLinearColor::White)
            .ShadowOffset(FVector2D(1,2)).ShadowColorAndOpacity(FLinearColor::Black).Text_Lambda([G]{
                FString Keys;
                if(G->ComplaintWriting!=INDEX_NONE)return FText::FromString(TEXT("Esc   기입 취소"));
                if(!Review(*G)&&(Planning(*G)||Editing(*G)))Keys=TEXT("1 ~ 3   선택        ");
                if(G->FirstComplaintWritten() && G->Evidence.Contains(TEXT("manager_call")) && !Planning(*G) && !G->RoundFiled)Keys+=TEXT("4   방침 변경        ");
                return FText::FromString(Keys+TEXT("5   야간수칙        Esc   닫기"));
            })]]];
}
}
