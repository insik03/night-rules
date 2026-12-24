#include "NRGame.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Paths.h"
#include "Slate/WidgetRenderer.h"
#include "Widgets/Layout/SBorder.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Text/STextBlock.h"

// CCTV and the complaint ledger are read on the physical props: the view moves to a fixed
// camera square-on to the monitor stack or the open ledger, and Slate text is pinned to the
// projected screen/page rectangles. Driven from state flags, so every existing close path works.
// The ledger's handwriting is drawn into textures laid on its pages, so it stays readable from the room.
// ponytail: one renderer for the process, never freed; release it with BeginCleanup if levels ever reload.
static FWidgetRenderer* LedgerRenderer=nullptr;

void ANRGameMode::DrawLedgerPages()
{
    if(LedgerPages.IsEmpty())
    {
        ANRProp* Log=nullptr; for(auto* P:Props) if(P->Id==TEXT("complaint_log")) Log=P;
        auto* Ink=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/PrototypeAssets/UIProps20261214/M_UI_PageInk.M_UI_PageInk"));
        if(!Log || !Ink) return;
        // Seen from above with +Y up on screen, +X is the left page.
        const FBox Book=Log->Mesh->CalcBounds(Log->Mesh->GetComponentTransform()).GetBox(); const FVector C=Book.GetCenter(); const float Edge=2.4f,Spine=1.2f,Top=Book.Max.Z;
        DeskRects[5]=FBox(FVector(C.X+Spine,Book.Min.Y+Edge,Top),FVector(Book.Max.X-Edge,Book.Max.Y-Edge,Top));
        DeskRects[6]=FBox(FVector(Book.Min.X+Edge,Book.Min.Y+Edge,Top),FVector(C.X-Spine,Book.Max.Y-Edge,Top));
        if(!LedgerRenderer) LedgerRenderer=new FWidgetRenderer(true);
        for(int32 I=0;I<2;++I)
        {
            auto* Target=NewObject<UTextureRenderTarget2D>(this); Target->ClearColor=FLinearColor::White; Target->InitCustomFormat(680,1088,PF_B8G8R8A8,false); LedgerPages.Add(Target);
            LedgerShown[I]=TEXT("\x01");
            // White multiplies to nothing; only the ink darkens the page. Long nights shrink instead of overflowing.
            LedgerSheet[I]=SNew(SBox).WidthOverride(340).HeightOverride(544)
            [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor::White).Padding(0)
             [SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left).VAlign(VAlign_Top)
              [SAssignNew(LedgerText[I],STextBlock).Font(FSlateFontInfo(FPaths::ProjectContentDir()/TEXT("Fonts/NanumMyeongjo-Bold.ttf"),I?17:18))
               .ColorAndOpacity(FLinearColor::Black).WrapTextAt(340).LineHeightPercentage(I?1.f:1.12f)]]];
            auto* Sheet=NewObject<UStaticMeshComponent>(Log,I?TEXT("PageRight"):TEXT("PageLeft")); Log->AddInstanceComponent(Sheet); Sheet->SetupAttachment(Log->Mesh);
            Sheet->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"))); Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision); Sheet->SetCastShadow(false); Sheet->RegisterComponent();
            const FBox& R=DeskRects[5+I];
            Sheet->SetWorldLocationAndRotation(R.GetCenter()+FVector(0,0,.12f),FRotator(0,180,0)); Sheet->SetWorldScale3D(FVector(R.GetSize().X/100,R.GetSize().Y/100,1));
            auto* Material=UMaterialInstanceDynamic::Create(Ink,Sheet); Material->SetTextureParameterValue(TEXT("Page"),Target); Sheet->SetMaterial(0,Material);
        }
    }
    if(GetWorld()->GetTimeSeconds()>3 && !LedgerShown[0].IsEmpty() && FParse::Param(FCommandLine::Get(),TEXT("NRLedgerDebug"))) { static bool Once=false; if(!Once) { Once=true; for(int32 I=0;I<2;++I) { TArray<FColor> Px; UKismetRenderingLibrary::ReadRenderTarget(this,LedgerPages[I],Px,false); int32 Dark=0,Tint=0; for(const FColor& C:Px) { if(C.R<128) ++Dark; if(C.R<250) ++Tint; } UE_LOG(LogTemp,Display,TEXT("NR_LEDGER_PAGE %d chars=%d dark=%d tint=%d of %d"),I,LedgerShown[I].Len(),Dark,Tint,Px.Num()); } } }
    const FString Written=ComplaintLogText(false);
    const FString Text[2]={Written,ComplaintView && Page.StartsWith(Written)?Page.RightChop(Written.Len()).TrimStart():FString()};
    // A draw issued before the target's first rendered frame is lost, so keep drawing briefly after each change.
    static float LedgerDrawUntil[2]={0,0}; const float Now=GetWorld()->GetTimeSeconds();
    for(int32 I=0;I<2;++I)
    {
        if(Text[I]!=LedgerShown[I]) { LedgerShown[I]=Text[I]; LedgerText[I]->SetText(FText::FromString(Text[I])); LedgerDrawUntil[I]=Now+.5f; }
        if(Now<=LedgerDrawUntil[I] || Now<1) LedgerRenderer->DrawWidget(LedgerPages[I],LedgerSheet[I].ToSharedRef(),2.f,FVector2D(680,1088),0.f);
    }
}

// Only three small print surfaces. Refresh on a second frame for the initial render-target allocation.
void ANRGameMode::DrawShiftPapers()
{
    if(ShiftPrintPass>=2 || !LedgerRenderer)return;
    auto* Paper=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/PrototypeAssets/StoryProps/M_StoryPaper.M_StoryPaper"));
    auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    if(!Paper || !Plane)return;
    for(auto* P:FinaleProps){
        const bool Note=P->Id==TEXT("final_note"), Bag=P->Id==TEXT("shift_packet");
        if(!Note && !Bag && P->Id!=TEXT("shift_receipt"))continue;
        // Use the same five handwritten lines at the desk and in the reader.
        TArray<FString> Lines;
        FString Body;
        if(Note){
            Documents.FindRef(TEXT("doyun_front")).ParseIntoArrayLines(Lines,true);
            if(Lines.Num()!=5)continue;
            Body=Lines[1]+TEXT("\n")+Lines[2]+TEXT("\n")+Lines[3];
        }
        const FBox B=P->Mesh->Bounds.GetBox();
        const int32 W=FMath::RoundToInt(B.GetSize().X*14),H=FMath::RoundToInt(B.GetSize().Y*14);
        auto* Face=FindObject<UStaticMeshComponent>(P,TEXT("ShiftPrint"));
        UTextureRenderTarget2D* Target=nullptr;
        if(!Face){
            Face=NewObject<UStaticMeshComponent>(P,TEXT("ShiftPrint"));P->AddInstanceComponent(Face);
            Face->SetStaticMesh(Plane);Face->SetCollisionEnabled(ECollisionEnabled::NoCollision);Face->SetCastShadow(false);
            Face->RegisterComponent();
            Face->SetWorldLocationAndRotation(FVector(B.GetCenter().X,B.GetCenter().Y,B.Max.Z+.04),FRotator(0,180,0));
            Face->SetWorldScale3D(FVector(B.GetSize().X/100,B.GetSize().Y/100,1));
            Face->AttachToComponent(P->Mesh,FAttachmentTransformRules::KeepWorldTransform);
            Target=NewObject<UTextureRenderTarget2D>(P);Target->ClearColor=FLinearColor::White;
            Target->InitCustomFormat(W*2,H*2,PF_B8G8R8A8,false);
            auto* Mat=UMaterialInstanceDynamic::Create(Paper,Face);Mat->SetTextureParameterValue(TEXT("Feed"),Target);Face->SetMaterial(0,Mat);
        }else if(auto* Mat=Cast<UMaterialInstanceDynamic>(Face->GetMaterial(0))){
            Target=Cast<UTextureRenderTarget2D>(Mat->K2_GetTextureParameterValue(TEXT("Feed")));
        }
        if(!Target)continue;
        const FLinearColor Base=Bag?FLinearColor(.58f,.36f,.16f):Note?FLinearColor(.92f,.85f,.64f):FLinearColor(.83f,.85f,.80f);
        const auto* Fill=FCoreStyle::Get().GetBrush("WhiteBrush");
        const FString Fonts=FPaths::ProjectContentDir()/TEXT("Fonts");
        auto Line=[&](const TCHAR* Text,int Size,FLinearColor Color,bool Hand=false){
            return SNew(STextBlock).Text(FText::FromString(Text)).ColorAndOpacity(Color)
                .Font(FSlateFontInfo(Fonts/(Hand?TEXT("NanumBrushScript-Regular.ttf"):TEXT("NanumMyeongjo-Bold.ttf")),Size));
        };
        const FLinearColor Ink(.025f,.035f,.054f),Stamp(.32f,.045f,.022f);
        auto Widget=SNew(SBorder).BorderImage(Fill).BorderBackgroundColor(Base).Padding(14)
        [SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight()
            [Line(Bag?TEXT("수전 패킹"):Note?*Lines[0]:TEXT("화재 복구 공사 내역서"),Bag?21:19,Ink,Note)]
            +SVerticalBox::Slot().AutoHeight().Padding(0,7)
            [SNew(SBox).HeightOverride(2)[SNew(SImage).Image(Fill).ColorAndOpacity(Ink)]]
            +SVerticalBox::Slot().FillHeight(1)
            [Line(Bag?TEXT("2층 주방  /  교체용\n옥상 먼저 잠글 것"):Note?*Body:TEXT("화재일     2015. 03. 14\n\n3층 복도     도배 및 장판\n307호        유류품 정리\n                인계처 없음\n\n비상문       기존 봉인 재사용"),Bag?16:Note?23:13,Ink,Bag||Note)]
            +SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
            [Line(Bag?TEXT("설비반"):Note?*Lines[4]:TEXT("현장 보관용"),Note?26:14,Note?Ink:Stamp,Note)]];
        LedgerRenderer->DrawWidget(Target,Widget,2.f,FVector2D(W*2,H*2),0.f);
    }
    ++ShiftPrintPass;
}

void ANRGameMode::TickDeskView()
{
    DrawLedgerPages();
    DrawShiftPapers();
    const int32 Want=Paused || Dead || Finished || ExecutionActive || Page.IsEmpty()?0:CCTVView?1:ComplaintView?2:0;
    if(Want==DeskView) return;
    auto* PC=Player->GetController<APlayerController>(); if(!PC) return;
    DeskView=Want; DeskViewSince=GetWorld()->GetTimeSeconds();
    Player->FlashlightVisual->SetVisibility(!Want);
    if(!DeskCamera)
    {
        DeskCamera=GetWorld()->SpawnActor<ACameraActor>();
        DeskCamera->GetCameraComponent()->SetConstraintAspectRatio(false);
        DeskCamera->GetCameraComponent()->SetFieldOfView(60);
        // Reading light: the page must stay legible when the flashlight is off or aimed elsewhere.
        DeskLight=NewObject<UPointLightComponent>(DeskCamera,TEXT("ReadingLight"));
        DeskLight->SetupAttachment(DeskCamera->GetRootComponent()); DeskCamera->AddInstanceComponent(DeskLight); DeskLight->RegisterComponent();
        PC->InputComponent->BindKey(EKeys::Left,IE_Pressed,this,&ANRGameMode::CCTVKey); PC->InputComponent->BindKey(EKeys::Right,IE_Pressed,this,&ANRGameMode::CCTVKey);
        DeskLight->SetIntensity(60); DeskLight->SetAttenuationRadius(140); DeskLight->SetCastShadows(false); DeskLight->SetLightColor(FLinearColor(1,.9f,.74f));
    }
    DeskLight->SetVisibility(Want==2);
    if(!Want) { PC->SetViewTargetWithBlend(Player,.25f,VTBlend_Cubic); return; }
    auto Bounds=[](UPrimitiveComponent* C){return C->CalcBounds(C->GetComponentTransform()).GetBox();};
    // 60 degree horizontal view at 16:9: visible width 1.155 x distance, height 0.65 x distance.
    if(Want==1)
    {
        // Open on the channel of the monitor the player pressed.
        if(Player->Focus) { const FString& Id=Player->Focus->Id; if(Id==TEXT("cctv") || Id.StartsWith(TEXT("cctv_display_"))) CCTVSelected=CCTVChannels[Id==TEXT("cctv")?0:FMath::Clamp(FCString::Atoi(*Id.RightChop(13)),0,CCTVMonitorCount-1)]; }
        FBox Stack(ForceInit);
        for(auto* P:Props) if(P->Id==TEXT("cctv") || P->Id.StartsWith(TEXT("cctv_display_")))
        {
            Stack+=Bounds(P->Mesh);
            for(auto* C:TInlineComponentArray<UStaticMeshComponent*>(P)) if(C->GetName()==TEXT("DisplaySurface")) DeskRects[P->Id==TEXT("cctv")?0:FCString::Atoi(*P->Id.RightChop(13))]=Bounds(C);
        }
        // The stack sits in the upper part of the frame; the strip below it holds the recorder controls.
        const float Distance=FMath::Max(Stack.GetSize().X/(.80f*1.155f),Stack.GetSize().Z/(.64f*.65f));
        DeskCamera->SetActorLocationAndRotation(FVector(Stack.GetCenter().X,Stack.Min.Y-Distance,Stack.GetCenter().Z-.06f*.65f*Distance),FRotator(0,90,0));
    }
    else for(auto* P:Props) if(P->Id==TEXT("complaint_log"))
    {
        const FBox Book=Bounds(P->Mesh); const FVector C=Book.GetCenter(); const float Top=Book.Max.Z;
        DeskCamera->SetActorLocationAndRotation(FVector(C.X,C.Y,Top+Book.GetSize().X/(.64f*1.155f)),FRotator(-90,90,0));
    }
    PC->SetViewTargetWithBlend(DeskCamera,.35f,VTBlend_Cubic);
}

void ANRGameMode::SelectCCTV(int32 Channel)
{
    CCTVSelected=(Channel+CCTVChannelCount)%CCTVChannelCount;
    // The physical monitor that owns this channel follows, so events keyed on monitor channels still fire.
    for(int32 M=0;M<CCTVMonitorCount;++M) if(CCTVSelected>=CCTVFirstChannel(M) && CCTVSelected<CCTVFirstChannel(M)+CCTVChannelSpan(M))
        for(int32 Step=0;Step<CCTVChannelSpan(M) && CCTVChannels[M]!=CCTVSelected;++Step) SwitchCCTVChannel(M,1);
}
void ANRGameMode::CCTVKey(FKey Key) { if(DeskView==1 && !Paused) SelectCCTV(CCTVSelected+(Key==EKeys::Left?-1:1)); }

// The recorder's viewer software: one channel large, all eight as thumbnails, one shared timeline.
TSharedRef<SWidget> ANRGameMode::BuildDeskOverlay()
{
    auto Settled=[this](int32 View){return DeskView==View && GetWorld()->GetTimeSeconds()-DeskViewSince>.36f;};
    const FLinearColor Ink(.82f,.87f,.85f),Dim(.42f,.48f,.47f),Accent(.95f,.6f,.16f),Panel(.03f,.035f,.04f,1),Edge(.1f,.12f,.13f,1);
    auto Font=[](const TCHAR* Weight,int32 Size){return FCoreStyle::GetDefaultFontStyle(Weight,Size);};
    auto OSD=[](int32 Size){auto F=FCoreStyle::GetDefaultFontStyle("Bold",Size);F.OutlineSettings.OutlineSize=2;F.OutlineSettings.OutlineColor=FLinearColor(0,0,0,.85f);return F;};
    auto White=FCoreStyle::Get().GetBrush("WhiteBrush");
    auto Status=[this]{
        if(!MonitorOff && ReplayIndex<0 && (NightEvent.Kind==7 || NightEvent.Kind==8))
            return FText::FromString(NightEvent.Kind==7 && NightEvent.Time<3.85f?TEXT("● REC  03:14:00"):TEXT("● REC  03:14:07"));
        return FText::FromString(MonitorOff?FString(TEXT("NO SIGNAL")):ReplayIndex>=0?TEXT("▶ PLAY  ")+ShiftClock(ReplayTime,true):ReportFiled && !CCTVReset?TEXT("■ STOP  ")+ShiftClock(CCTVStoppedAt,true):TEXT("● REC  ")+ShiftClock(Elapsed,true));};
    auto Feed=[this](int32 Channel){return SNew(SImage).Image_Lambda([this,Channel]{return &CCTVBrushes[Channel<0?CCTVSelected:Channel];}).Visibility_Lambda([this]{return MonitorOff?EVisibility::Hidden:EVisibility::HitTestInvisible;});};
    auto Step=[this,OSD,Ink](const TCHAR* Glyph,int32 Direction)
    {
        return SNew(SButton).ButtonStyle(FCoreStyle::Get(),"NoBorder").ContentPadding(FMargin(18,40)).OnClicked_Lambda([this,Direction]{SelectCCTV(CCTVSelected+Direction);return FReply::Handled();})
            [SNew(STextBlock).Text(FText::FromString(Glyph)).Font(OSD(30)).ColorAndOpacity(Ink)];
    };

    auto Thumbs=SNew(SVerticalBox);
    for(int32 Row=0;Row<4;++Row)
    {
        auto Line=SNew(SHorizontalBox);
        for(int32 C=Row*2;C<Row*2+2;++C) Line->AddSlot().AutoWidth().Padding(0,0,8,8)
        [SNew(SButton).ButtonStyle(FCoreStyle::Get(),"NoBorder").ContentPadding(0).OnClicked_Lambda([this,C]{SelectCCTV(C);return FReply::Handled();})
         [SNew(SBorder).BorderImage(White).Padding(3).BorderBackgroundColor_Lambda([this,C,Accent,Edge]{return FSlateColor(C==CCTVSelected?Accent:Edge);})
          [SNew(SBox).WidthOverride(192).HeightOverride(108)
           [SNew(SOverlay)
            +SOverlay::Slot()[SNew(SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor::Black).Padding(0)[Feed(C)]]
            +SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(6,0,0,4)[SNew(STextBlock).Font(OSD(10)).ColorAndOpacity(Ink).Text(FText::FromString(CCTVChannelName(C)))]]]]];
        Thumbs->AddSlot().AutoHeight()[Line];
    }

    return SNew(SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor::Black).Padding(0)
    .Visibility_Lambda([Settled]{return Settled(1)?EVisibility::Visible:EVisibility::Collapsed;})
    [SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
     [SNew(SBox).WidthOverride(1600).HeightOverride(790)
      [SNew(SBorder).BorderImage(White).BorderBackgroundColor(Panel).Padding(16)
       [SNew(SVerticalBox)
        +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,10)
        [SNew(SHorizontalBox)
         +SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Font(Font(TEXT("Bold"),15)).ColorAndOpacity(Ink).Text(FText::FromString(TEXT("HAEDAM DVR-8")))]
         +SHorizontalBox::Slot().AutoWidth().Padding(14,2,0,0)[SNew(STextBlock).Font(Font(TEXT("Regular"),13)).ColorAndOpacity(Dim).Text(FText::FromString(TEXT("해담고시원 관리실 · 8채널")))]
         +SHorizontalBox::Slot().FillWidth(1)
         +SHorizontalBox::Slot().AutoWidth()[SNew(STextBlock).Font(Font(TEXT("Bold"),15)).Text_Lambda(Status).ColorAndOpacity_Lambda([this,Ink]{return FSlateColor(ReplayIndex<0 && !MonitorOff && (!ReportFiled || CCTVReset)?FLinearColor(.92f,.25f,.2f):Ink);})]]
        +SVerticalBox::Slot().AutoHeight()
        [SNew(SHorizontalBox)
         +SHorizontalBox::Slot().AutoWidth().Padding(0,0,12,0)
         [SNew(SBox).WidthOverride(1150).HeightOverride(647)
          [SNew(SOverlay)
           +SOverlay::Slot()[SNew(SBorder).BorderImage(White).BorderBackgroundColor(FLinearColor::Black).Padding(0)[Feed(-1)]]
           +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(STextBlock).Font(OSD(26)).ColorAndOpacity(Dim).Text(FText::FromString(TEXT("NO SIGNAL"))).Visibility_Lambda([this]{return MonitorOff?EVisibility::HitTestInvisible:EVisibility::Collapsed;})]
           +SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(18,14)[SNew(STextBlock).Font(OSD(20)).ColorAndOpacity(Ink).Text_Lambda([this]{return FText::FromString(CCTVChannelName(CCTVSelected));})]
           +SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(18,14)[SNew(STextBlock).Font(OSD(20)).ColorAndOpacity(Ink).Text_Lambda(Status)]
           +SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center)[Step(TEXT("◀"),-1)]
           +SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center)[Step(TEXT("▶"),1)]]]
         +SHorizontalBox::Slot().AutoWidth()
         [SNew(SVerticalBox)
          +SVerticalBox::Slot().AutoHeight()[Thumbs]
          +SVerticalBox::Slot().AutoHeight().Padding(0,6,0,6)[SNew(STextBlock).Font(Font(TEXT("Bold"),12)).ColorAndOpacity(Dim).Text(FText::FromString(TEXT("EVENT LOG")))]
          +SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(Font(TEXT("Regular"),13)).ColorAndOpacity(Ink).WrapTextAt(400).Text_Lambda([this]{return FText::FromString(Page);})]]]
        +SVerticalBox::Slot().AutoHeight().Padding(0,14,0,0)
        [SNew(SHorizontalBox)
         +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,14,0)[SNew(STextBlock).Font(Font(TEXT("Bold"),13)).ColorAndOpacity(Dim).Text(FText::FromString(TEXT("◀◀")))]
         +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
         [SNew(SSlider).SliderBarColor(Edge).SliderHandleColor(Accent)
          .Value_Lambda([this]{return ReplayIndex<0?1.f:(HistoryCount>1?float(ReplayIndex)/(HistoryCount-1):1.f);})
          .IsEnabled_Lambda([this]{return !MonitorOff && HistoryCount>1;}).OnValueChanged_Lambda([this](float V){ReplayCCTV(V);})]
         +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(14,0,0,0)
         [SNew(SButton).ButtonStyle(FCoreStyle::Get(),"NoBorder").OnClicked_Lambda([this]{LiveCCTV();return FReply::Handled();})
          [SNew(STextBlock).Font(Font(TEXT("Bold"),14)).Text(FText::FromString(TEXT("● LIVE"))).ColorAndOpacity_Lambda([this,Ink]{return FSlateColor(ReplayIndex<0?FLinearColor(.92f,.25f,.2f):Ink);})]]
         +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(28,0,0,0)[SNew(STextBlock).Font(Font(TEXT("Regular"),13)).ColorAndOpacity(Dim).Text(FText::FromString(TEXT("← → 채널    Esc 닫기")))]]]]]];
}
