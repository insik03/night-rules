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
    if(G.ComplaintWriting!=INDEX_NONE)return TEXT("적는 중");
    if(Editing(G))return G.ComplaintStep?TEXT("무슨 일이라고 적을까?"):TEXT("어느 호실로 적을까?");
    if(G.Confessing())return TEXT("어떤 수칙을 어겼나?");
    return TEXT("야간수칙 확인");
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
    if(G.Confessing())return G.RuleName(G.ConfessOption(I));
    return {};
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
    if(G.Confessing())return FString::Printf(TEXT("야간수칙 %d번"),G.ConfessOption(I));
    return {};
}
inline FString Tip(const FGame& G)
{
    if(Review(G))return TEXT("두 호수가 언급됐다. 장부에는 한 곳만 적을 수 있다.");
    if(Planning(G))return TEXT("선택한 증거만 필수다. CCTV 복구는 공통이다.");
    if(G.ComplaintWriting!=INDEX_NONE)return TEXT("마지막 글자까지 적으면 저장된다.");
    if(Editing(G)){
        const auto& R=G.ComplaintLog.Rows[G.ComplaintEditing];
        if(R.Source.StartsWith(TEXT("shift_")) && !G.ComplaintStep)return TEXT("수칙 1번. 전화를 건 호실을 적는다.");
        if(G.ComplaintStep)return R.Room+TEXT("   /   선택한 내용이 보고서에 남는다.");
        if(R.Source==TEXT("first_call"))return TEXT("수칙 1번을 참고하자. 호수에 따라 확인 절차가 달라진다.");
        FString Title=G.Documents.FindRef(R.Source);int32 Last;
        if(Title.FindChar(TEXT('\n'),Last))Title=Title.Left(Last);
        return R.Time+TEXT("   /   ")+Title;
    }
    if(G.Confessing())return G.Haunt.Refused?TEXT("그 수칙이 아니다. 발소리가 가까워진다."):TEXT("맞게 적으면 그것이 물러난다.");
    return TEXT("어긴 수칙은 여기에 적어야 끝난다.");
}

// The printed form is plain and sans-serif; blue is what the player wrote, and brush script in red is only ever someone else.
inline bool Asking(const FGame& G){return Review(G) || Planning(G) || Editing(G) || G.Confessing();}
inline FString Follow(const FGame& G)
{
    for(const auto& R:G.ComplaintLog.Rows)if(!R.Written)return TEXT("빈 칸에 민원 적기");
    if(!G.OpenBreaks().IsEmpty())return FString::Printf(TEXT("적지 않은 위반 %d건"),G.OpenBreaks().Num());
    if(G.Shift.Day==1 && G.ComplaintLog.Plan)return G.InvestigationPlanName()+TEXT("\n")+(G.RoundFiled?TEXT("보고를 마쳤다."):Targets(G,G.ComplaintLog.Plan)+(G.CCTVReset?TEXT(""):TEXT(" · CCTV 복구")));
    if(G.ComplaintLog.Rows.IsEmpty())return TEXT("접수한 민원이 없다.");
    return G.Evidence.Contains(TEXT("receipt_recheck")) && G.Shift.Day==1?TEXT("발신 호수를 203호에 다시 확인할 것."):TEXT("없음");
}
inline TSharedRef<SWidget> Build(FGame* G)
{
    constexpr int W=1180,H=664,Rows=6;
    const auto White=FCoreStyle::Get().GetBrush("WhiteBrush");
    auto Color=[](uint8 R,uint8 Gr,uint8 B){return FLinearColor::FromSRGBColor(FColor(R,Gr,B));};
    const FLinearColor Ink=Color(34,38,40),Faint=Color(88,97,96),Pen=Color(20,52,120),Red=Color(158,28,22),Rule=Color(151,163,156),Paper=Color(228,229,218);
    auto Sheet=SNew(SConstraintCanvas);
    auto Place=[Sheet](float X,float Y,float Width,float Height,TSharedRef<SWidget> Widget){
        Sheet->AddSlot().Anchors(FAnchors(0,0)).Alignment(FVector2D::ZeroVector).Offset(FMargin(X,Y,Width,Height))[Widget];
    };
    using FShow=TFunction<bool()>;
    auto Fill=[=](float X,float Y,float Width,float Height,FLinearColor C,FShow Show=nullptr){
        Place(X,Y,Width,Height,SNew(SBorder).Padding(0).BorderImage(White).BorderBackgroundColor(C)
            .Visibility_Lambda([Show]{return !Show || Show()?EVisibility::HitTestInvisible:EVisibility::Hidden;}));
    };
    auto Print=[](const TCHAR* Weight,int Size){return FCoreStyle::GetDefaultFontStyle(Weight,Size);};
    auto Write=[=](float X,float Y,float Width,float Height,FSlateFontInfo Font,TFunction<FSlateColor()> C,TFunction<FString()> Value,EHorizontalAlignment Side=HAlign_Left,EVerticalAlignment Up=VAlign_Center){
        Place(X,Y,Width,Height,SNew(SBox).HAlign(Side).VAlign(Up)
            [SNew(STextBlock).Font(Font).WrapTextAt(Width).ColorAndOpacity_Lambda([C]{return C();}).Text_Lambda([Value]{return FText::FromString(Value());})]);
    };
    auto In=[](FLinearColor C){return [C]{return FSlateColor(C);};};
    // Cover edge, two flat sheets, and one thin gutter.
    Fill(0,0,W,H,Color(38,44,42));Fill(8,8,W-16,H-16,Paper);
    Fill(W/2-7,8,14,H-16,Color(205,207,196));Fill(W/2,8,1,H-16,Color(120,126,118));

    constexpr int L=40,LW=516,R=624,RW=516;
    Write(L,26,340,46,Print(TEXT("Bold"),24),In(Ink),[]{return TEXT("민원 접수부");});
    Write(L+LW-300,30,300,42,Print(TEXT("Regular"),15),In(Faint),[G]{return FString::Printf(TEXT("해담고시원  ·  %d일째 밤"),G->Shift.Day);},HAlign_Right);
    Fill(L,76,LW,3,Ink);
    Write(L,82,80,32,Print(TEXT("Regular"),14),In(Faint),[]{return TEXT("시각");});
    Write(L+88,82,120,32,Print(TEXT("Regular"),14),In(Faint),[]{return TEXT("호실");});
    Write(L+212,82,300,32,Print(TEXT("Regular"),14),In(Faint),[]{return TEXT("내용");});
    Fill(L,116,LW,1,Ink);
    for(int I=0;I<Rows;++I){
        const float Y=117+66*I;
        auto Row=[G,I]()->const FGame::FComplaintRow*{
            int Last=G->ComplaintLog.Rows.Num()-1;
            if(G->ComplaintWriting!=INDEX_NONE)Last=G->ComplaintWriting;
            else if(Editing(*G) && !Planning(*G))Last=G->ComplaintEditing;
            const int J=FMath::Max(0,Last-Rows+1)+I;
            return G->ComplaintLog.Rows.IsValidIndex(J)?&G->ComplaintLog.Rows[J]:nullptr;
        };
        auto Broken=[Row]{const auto* Q=Row();return Q && Q->Source.StartsWith(TEXT("broke_"));};
        // The line being written now.
        Fill(L,Y,LW,65,Color(214,221,226),[=]{const auto* Q=Row();return Q && !Q->Written && !Planning(*G);});
        Fill(L,Y+65,LW,1,Rule);
        auto Tone=[=]{return FSlateColor(Broken()?Red:Pen);};
        Write(L+4,Y,80,65,Print(TEXT("Bold"),18),Tone,[=]()->FString{const auto* Q=Row();return Q && !Q->Unauthored?Q->Time:FString();});
        Write(L+88,Y,118,65,Print(TEXT("Bold"),18),Tone,[=]()->FString{
            const auto* Q=Row();if(!Q || Q->Unauthored)return {};
            FString Room=Q->Room;int32 Cut;if(Room.FindChar(TEXT('('),Cut))Room.LeftInline(Cut);
            return Room;
        });
        Write(L+212,Y,300,65,Print(TEXT("Regular"),16),Tone,[=]()->FString{
            const auto* Q=Row();if(!Q || Q->Unauthored)return {};
            return Q->Written?Q->Content:Q->Content.Left(FMath::Max(0,Q->InkChars-Q->Time.Len()-Q->Room.Len()-6));
        });
        Write(L+4,Y,LW-8,65,FSlateFontInfo(FPaths::ProjectContentDir()/TEXT("Fonts/NanumBrushScript-Regular.ttf"),27),In(Red),[=]()->FString{const auto* Q=Row();return Q && Q->Unauthored?Q->Content:FString();});
    }
    Write(L,528,110,34,Print(TEXT("Regular"),14),In(Faint),[]{return TEXT("남은 일");},HAlign_Left,VAlign_Top);
    Write(L+88,526,LW-88,92,Print(TEXT("Regular"),16),[=]{return FSlateColor(G->OpenBreaks().IsEmpty()?Ink:Red);},[G]{return Follow(*G);},HAlign_Left,VAlign_Top);

    Write(R,26,RW,46,Print(TEXT("Bold"),24),In(Ink),[G]{return Heading(*G);});
    Fill(R,76,RW,3,Ink);
    Write(R,84,RW,64,Print(TEXT("Regular"),17),[=]{return FSlateColor(G->Haunt.Refused && G->Confessing()?Red:Faint);},[G]()->FString{
        if(Review(*G) || (Editing(*G) && !Planning(*G) && !G->ComplaintStep && G->ComplaintLog.Rows[G->ComplaintEditing].Source==TEXT("first_call")))return TEXT("“옆방에서 계속 의자를 끌어요.”");
        return Tip(*G);
    });
    for(int I=0;I<3;++I){
        const float Y=156+126*I;
        auto Show=[G,I]{return Asking(*G) && !Option(*G,I).IsEmpty();};
        auto Key=[=]{return Show() && !Review(*G);};
        Fill(R,Y,RW,114,Color(240,241,233),Show);Fill(R,Y+113,RW,1,Rule,Show);
        Fill(R+16,Y+18,40,40,Ink,Key);
        Write(R+16,Y+18,40,40,Print(TEXT("Bold"),19),In(Paper),[=]{return Key()?FString::FromInt(I+1):FString();},HAlign_Center);
        Write(R+74,Y+12,RW-88,52,Print(TEXT("Bold"),20),In(Ink),[=]()->FString{
            if(Review(*G))return I==0?TEXT("203호  김민서"):I==1?TEXT("202호  옆방"):TEXT("야간수칙 1번");
            return Asking(*G)?Option(*G,I):FString();
        });
        Write(R+74,Y+62,RW-88,46,Print(TEXT("Regular"),15),In(Faint),[=]()->FString{
            if(Review(*G))return I==0?TEXT("전화를 건 방"):I==1?TEXT("소리가 났다는 방"):TEXT("어느 쪽을 적을지 5번 키로 확인하자.");
            return Asking(*G)?Detail(*G,I):FString();
        });
    }
    for(int I=1;I<=7;++I){
        const float Y=156+66*(I-1);
        auto Show=[G]{return !Asking(*G) && G->ComplaintWriting==INDEX_NONE;};
        auto Marked=[G,I]{return G->Shift.Clues.Contains(FString::Printf(TEXT("owned_%d_%d"),G->Shift.Day,I));};
        Fill(R,Y+65,RW,1,Rule,Show);
        Write(R+4,Y,40,65,Print(TEXT("Bold"),19),In(Faint),[=]{return Show()?FString::FromInt(I):FString();});
        Write(R+48,Y,330,65,Print(TEXT("Regular"),18),In(Ink),[=]{return Show()?FString(G->RuleName(I)):FString();});
        Write(R+RW-130,Y,126,65,Print(TEXT("Bold"),16),In(Red),[=]{return Show() && Marked()?TEXT("어김"):TEXT("");},HAlign_Right);
    }
    return SNew(SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor(0,0,0,.55f)).Padding(6)
        .Visibility_Lambda([G]{return G->ComplaintView && !G->RulesView && !G->Page.IsEmpty() && !G->Paused?EVisibility::HitTestInvisible:EVisibility::Collapsed;})
        [SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
         [SNew(SVerticalBox)
          +SVerticalBox::Slot().AutoHeight()[SNew(SBox).WidthOverride(W).HeightOverride(H)[Sheet]]
          +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0,8)
           [SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",17)).ColorAndOpacity(FLinearColor::White)
            .ShadowOffset(FVector2D(1,2)).ShadowColorAndOpacity(FLinearColor::Black).Text_Lambda([G]{
                FString Keys;
                if(G->ComplaintWriting!=INDEX_NONE)return FText::FromString(TEXT("Esc   기입 취소"));
                if(!Review(*G) && Asking(*G))Keys=TEXT("1 ~ 3   선택        ");
                if(G->FirstComplaintWritten() && G->Shift.Day==1 && G->Evidence.Contains(TEXT("manager_call")) && !Planning(*G) && !G->RoundFiled)Keys+=TEXT("4   방침 변경        ");
                return FText::FromString(Keys+TEXT("5   야간수칙        Esc   닫기"));
            })]]];
}
}
