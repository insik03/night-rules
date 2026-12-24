#include "NRGame.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace {
FVector WashGlass(int Floor){return FVector(Floor?2585:1690,-620,157+320*Floor);}
}
void ANRGameMode::BuildDailyLife()
{
    auto* Enamel=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/PrototypeAssets/M_Ceiling.M_Ceiling"));
    auto* Dark=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/PrototypeAssets/M_Asphalt.M_Asphalt"));
    auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/PrototypeAssets/M_Display.M_Display"));
    auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    auto Trim=[&](FVector At,FVector Size,UMaterialInterface* Mat){
        auto* Piece=Prop(TEXT("daily_detail"),TEXT(""),At,Size);
        Piece->Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->Mesh->SetMaterial(0,Mat);return Piece;
    };
    // Only one basin is visible at a time. A shared target is refreshed on approach.
    auto* Mount=GetWorld()->SpawnActor<AActor>();
    Basin=NewObject<USceneCaptureComponent2D>(Mount);
    Mount->SetRootComponent(Basin);Mount->AddInstanceComponent(Basin);
    Basin->bCaptureEveryFrame=false;Basin->bCaptureOnMovement=false;
    Basin->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
    Basin->bUseCustomProjectionMatrix=true;Basin->FOVAngle=150;
    Basin->TextureTarget=NewObject<UTextureRenderTarget2D>(Basin);
    Basin->TextureTarget->InitCustomFormat(384,432,PF_B8G8R8A8,false);
    Basin->RegisterComponent();
    auto* Glass=UMaterialInstanceDynamic::Create(Surface,this);
    Glass->SetTextureParameterValue(TEXT("Feed"),Basin->TextureTarget);
    for(int F=0;F<3;F++){
        const FVector C=WashGlass(F);
        auto* Panel=Trim(C,FVector(1),Glass);
        Panel->Mesh->SetStaticMesh(Plane);
        Panel->SetActorRotation(FRotator(0,-90,90));
        Panel->SetActorScale3D(FVector(-.64,.72,1));
        Panel->Mesh->SetCastShadow(false);
        Basin->HideActorComponents(Panel);
        for(int Sign:{-1,1}){
            Trim(C+FVector(-.6,Sign*33,0),FVector(2,2,76),Dark);
            Trim(C+FVector(-.6,0,Sign*37),FVector(2,64,2),Dark);
        }
        Trim(C+FVector(4,0,-40),FVector(14,69,2),Enamel);
    }
    // Folded linen follows the existing 180 cm high drying wire.
    auto Linen=[&](float X,float Y,float W,float H,UMaterialInterface* Mat){
        const int Count=FMath::CeilToInt(W/12.f);
        const double Span=W/Count;
        for(int I=0;I<Count;I++){
            const double Sag=2.4*FMath::Sin(PI*(I+.5)/Count);
            const double Edge=H+Sag+1.2*FMath::Sin(I*1.7);
            auto* Fold=Trim(FVector(X-W*.5+Span*(I+.5),Y,1140-Edge*.5),FVector(Span*1.065,1.2,Edge),Mat);
            Fold->SetActorRotation(FRotator(0,I%2?16:-16,0));
        }
        for(int S:{-1,1})Trim(FVector(X+S*(W*.5-6),Y,1140),FVector(2,4,8),Dark);
    };
    Linen(1970,-300,143,137,Enamel);Linen(1815,-300,54,80,Dark);
    Linen(1585,-520,114,119,Enamel);Linen(1690,-520,58,72,Enamel);
    Linen(1250,-740,125,126,Enamel);
    auto* Lamp=GetWorld()->SpawnActor<APointLight>(FVector(2060,-100,1150),FRotator::ZeroRotator);
    auto* Point=CastChecked<UPointLightComponent>(Lamp->GetLightComponent());
    Point->SetMobility(EComponentMobility::Movable);Point->SetCastShadows(false);
    Point->SetAttenuationRadius(510);Point->SetIntensity(680);Point->SetLightColor(FLinearColor(.65f,.77f,1));
    // Keep the extra resident separate from the real door and rescue actors.
    if(auto* Resident=ResidentActors.FindRef(104).Get()){
        auto* Source=Resident->FindComponentByClass<USkeletalMeshComponent>();
        if(!Source)return;
        LaundryFigure=GetWorld()->SpawnActor<AActor>();
        auto* Body=NewObject<USkeletalMeshComponent>(LaundryFigure);
        LaundryFigure->SetRootComponent(Body);LaundryFigure->AddInstanceComponent(Body);
        Body->SetSkeletalMesh(Source->GetSkeletalMeshAsset());
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);Body->SetCastShadow(false);
        Body->SetCanEverAffectNavigation(false);Body->RegisterComponent();
        LaundryFigure->SetActorLocation(FVector(1970,-332,960.5));
        LaundryFigure->SetActorHiddenInGame(true);
        Body->PlayAnimation(LoadObject<UAnimSequence>(nullptr,TEXT("/Game/PrototypeAssets/ResidentsV1/Arun/A_Arun_Idle.A_Arun_Idle")),true);
    }
}

void ANRGameMode::TickDailyLife(float D)
{
    if(!Player || !Basin || Paused)return;
    auto& L=Life;
    const float Dt=FMath::Clamp(D,0.f,.1f);
    const FVector Eye=Player->Camera->GetComponentLocation(),Look=Player->Camera->GetForwardVector();
    const int F=FMath::Clamp(FMath::RoundToInt((Eye.Z-155)/320),0,2);
    const FVector C=WashGlass(F),V=Eye-C;
    const bool Quiet=!Dead && !Finished && !Threat && !ThreatPending && !PowerOut && !DreamActive &&
        !ExecutionActive && !ConversationLocked() && !Rescue.Pending && !Finale.Active && Page.IsEmpty() && SubtitleLines.IsEmpty();
    const bool AtSink=V.X>28 && V.X<430 && FMath::Abs(V.Y)<220 && FMath::Abs(V.Z)<115 &&
        Eye.Y<-255 && FVector::DotProduct(-V.GetSafeNormal(),Look)>.42;
    if(AtSink && Page.IsEmpty()){
        const bool EchoLight=Quiet && F==1 && Shift.Day==2 && Shift.Has(TEXT("case_03_call")) &&
            !Shift.Has(TEXT("basin_echo")) && !NightEvent.Kind;
        L.Stare=EchoLight?L.Stare+Dt:0;
        if(L.Stare>=2.6f){
            Shift.Clues.Add(TEXT("basin_echo"));Record(TEXT("scare"),TEXT("basin_echo"));
            DemoSound(TEXT("metal_rattle"),C,.16f);
        }
        L.Refresh-=Dt;
        if(L.Refresh<=0 || L.Floor!=F){
            L.Refresh=.066f;L.Floor=F;
            // Reflect the eye behind the glass. The off-axis frustum starts at the wall.
            Basin->SetWorldLocationAndRotation(C+FVector(-V.X,V.Y,V.Z),FRotator::ZeroRotator);
            Basin->CustomProjectionMatrix=FMatrix(FPlane(V.X/32.,0,0,0),FPlane(0,V.X/36.,0,0),
                FPlane(V.Y/32.,V.Z/36.,0,1),FPlane(0,0,V.X+.5,0));
            const bool Dip=(L.Stare>1.18f && L.Stare<1.37f)||(L.Stare>1.68f && L.Stare<2.05f);
            Basin->PostProcessSettings.bOverride_AutoExposureBias=true;
            Basin->PostProcessSettings.AutoExposureBias=Dip?-3.5f:1.f;
            Basin->PostProcessSettings.bOverride_ColorGain=true;
            Basin->PostProcessSettings.ColorGain=FVector4(.88,1,.96,Dip?.09:1.);
            Basin->CaptureScene();
        }
    }else{L.Stare=0;L.Floor=-1;}
    if(!LaundryFigure)return;
    const FVector Hem(1970,-300,995);
    const bool View=Quiet && Shift.Day==2 && !Shift.Has(TEXT("linen_feet")) &&
        (Shift.Has(TEXT("case_02_call")) || Shift.Has(TEXT("pipe"))) && Eye.Z>1010 && Eye.Z<1140 &&
        Eye.Y>-190 && Eye.Y<205 && FMath::Abs(Eye.X-1970)<(Eye.Y+300)*1.08 &&
        FVector::DotProduct((Hem-Eye).GetSafeNormal(),Look)>.82;
    if(View){
        if(L.Glimpse==0)DemoSound(TEXT("metal_rattle"),Hem,.22f);
        L.Glimpse+=Dt;
    }
    if(L.Glimpse>0 && (!View || L.Glimpse>1.65f)){
        if(L.Glimpse>.18f){
            Shift.Clues.Add(TEXT("linen_feet"));Record(TEXT("scare"),TEXT("linen_feet"));
        }
        L.Glimpse=0;
    }
    LaundryFigure->SetActorHiddenInGame(L.Glimpse<=0);
}
