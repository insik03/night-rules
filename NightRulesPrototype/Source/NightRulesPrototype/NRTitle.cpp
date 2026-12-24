#include "NRGame.h"
#include "NRHandover.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"

void ANRGameMode::OfferTitle()
{
    if(!FParse::Param(FCommandLine::Get(),TEXT("NRHandsTest")) && !FParse::Param(FCommandLine::Get(),TEXT("NRHandsCapture")) &&
        (FParse::Param(FCommandLine::Get(),TEXT("unattended")) || FString(FCommandLine::Get()).Contains(TEXT("-NR"))))return;
    if(!Page.IsEmpty() && FinaleConfirm!=4)return; // Keep damaged-save recovery.
    bTitleActive=true; OpeningTime=-1; Notice.Empty(); SubtitleLines.Reset(); SubtitleSource.Empty(); MessageTime=0;
    StartView=Player->GetControlRotation();TitleView=StartView;
    for(auto* P:Props)if(P->Id==TEXT("phone"))
        TitleView=(P->Mesh->Bounds.Origin-Player->Camera->GetComponentLocation()).Rotation();
    TitleView.Yaw-=12; TitleView.Pitch+=4;
    Player->GetController()->SetControlRotation(TitleView);
    Player->Camera->SetFieldOfView(57);
    Player->FlashlightVisual->SetVisibility(false,true);Player->LightOn=false;
    UpdatePointerInput(true);
}
void ANRGameMode::ChooseStart(bool Continue)
{
    if(!bTitleActive || OpeningTime>=0)return;
    ResumeRequested=Continue && FinaleConfirm==4;
    OpeningTime=0;
    UpdatePointerInput(true);
}
void ANRGameMode::TickOpening(float D)
{
    if(OpeningTime<0)return;
    OpeningTime+=D;
    if(OpeningTime>=.55f && !OpeningLoaded)
    {
        OpeningLoaded=true; Page.Empty();
        if(ResumeRequested)NRHandover::Resume(*this);
        else FinaleConfirm=0;
        Player->LightOn=true;
        Player->FlashlightVisual->SetVisibility(true);
    }
    const float A=FMath::SmoothStep(.6f,2.65f,OpeningTime);
    Player->GetController()->SetControlRotation(FQuat::Slerp(TitleView.Quaternion(),StartView.Quaternion(),A).Rotator());
    Player->Camera->SetFieldOfView(FMath::Lerp(57.f,85.f,A));
    HandLower=1-FMath::SmoothStep(2.f,2.8f,OpeningTime);
    if(OpeningTime>=2.85f)
    {
        bTitleActive=false; HandLower=0;
        Record(TEXT("play_begin"),ResumeRequested?TEXT("resume"):TEXT("new"));
        if(!ResumeRequested)Message(TEXT("WASD 이동   ·   마우스 시점   ·   E 조사   ·   F 손전등   ·   J 기록"),6);
        UpdatePointerInput(true);
    }
}
TSharedRef<SWidget> ANRGameMode::BuildTitle()
{
    const auto Paper=FLinearColor(.91f,.86f,.73f);
    const auto Gold=FLinearColor(.68f,.49f,.27f);
    const FString Font=FPaths::ProjectContentDir()/TEXT("Fonts/NanumMyeongjo-Bold.ttf");
    auto Option=[this,Paper](const TCHAR* Text,int32 Action){
        return SNew(SButton).ButtonStyle(&FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder"))
        .ContentPadding(FMargin(0,10)).OnClicked_Lambda([this,Action]{
            if(Action==2)FPlatformMisc::RequestExit(false);else ChooseStart(Action==1);return FReply::Handled();})
        [SNew(STextBlock).Text(FText::FromString(Text)).Font(FCoreStyle::GetDefaultFontStyle("Regular",18)).ColorAndOpacity(Paper)];
    };
    return SNew(SOverlay).Visibility_Lambda([this]{return bTitleActive?EVisibility::SelfHitTestInvisible:EVisibility::Collapsed;})
    +SOverlay::Slot()[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
      .BorderBackgroundColor_Lambda([this]{
        const float A=FMath::Lerp(.62f,1.f,FMath::SmoothStep(0.f,.5f,OpeningTime))*(1-FMath::SmoothStep(1.52f,2.85f,OpeningTime));
        return FSlateColor(FLinearColor(.004f,.006f,.005f,A));})]
    +SOverlay::Slot().VAlign(VAlign_Center).HAlign(HAlign_Left).Padding(90,0)
    [SNew(SVerticalBox).Visibility_Lambda([this]{return OpeningTime<0?EVisibility::Visible:EVisibility::Collapsed;})
      +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("해담고시원     /     관리실"))).Font(FSlateFontInfo(Font,17)).ColorAndOpacity(Gold)]
      +SVerticalBox::Slot().AutoHeight().Padding(0,13,0,26)[SNew(STextBlock).Text(FText::FromString(TEXT("야간수칙"))).Font(FSlateFontInfo(Font,67)).ColorAndOpacity(Paper)]
      +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left)[SNew(SBox).HeightOverride(1).WidthOverride(262)[SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Gold)]]
      +SVerticalBox::Slot().AutoHeight().Padding(0,20,0,0)[SNew(SBox).Visibility_Lambda([this]{return FinaleConfirm==4?EVisibility::Visible:EVisibility::Collapsed;})[Option(TEXT("이어하기"),1)]]
      +SVerticalBox::Slot().AutoHeight()[Option(TEXT("새 근무 시작"),0)]
      +SVerticalBox::Slot().AutoHeight()[Option(TEXT("게임 종료"),2)]
      +SVerticalBox::Slot().AutoHeight().Padding(0,24,0,0)[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular",12)).ColorAndOpacity(Gold)
        .Text_Lambda([this]{return FText::FromString(FinaleConfirm==4?TEXT("Enter  이어하기    ·    Esc  첫날부터"):TEXT("Enter  근무 시작"));})]]
    +SOverlay::Slot().VAlign(VAlign_Center).HAlign(HAlign_Center)
    [SNew(STextBlock).Font(FSlateFontInfo(Font,26))
     .Text_Lambda([this]{return FText::FromString(FString::Printf(TEXT("해담고시원     /     야간 근무  %02d"),Shift.Day));})
     .ColorAndOpacity_Lambda([this,Paper]{auto C=Paper;C.A=FMath::SmoothStep(.55f,.92f,OpeningTime)*(1-FMath::SmoothStep(1.58f,2.16f,OpeningTime));return FSlateColor(C);})];
}

