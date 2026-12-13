#include "NRGame.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/PointLight.h"
#include "Materials/MaterialInterface.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/CapsuleComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "TimerManager.h"
#include "HAL/PlatformMisc.h"
#include "NRRepairedAssetsData.inl"

void ANRProp::TickRepairedPanels(float D)
{
    const float Next=FMath::FInterpConstantTo(RepairedFraction,Open?1.f:0.f,FMath::Min(D,.05f),1.4f);
    for(int32 I=0;I<RepairedPanels.Num();++I)
        RepairedPanels[I]->SetRelativeRotation(FQuat(RepairedAxes[I],FMath::DegreesToRadians(RepairedAngles[I]*Next)));
    // A player standing in a leaf's next pose pauses the hinge. Collision stays enabled.
    bool Blocked=false;
    for(auto* Panel:RepairedPanels) {
        const FBoxSphereBounds B=Panel->CalcBounds(Panel->GetComponentTransform());
        FCollisionQueryParams Q(SCENE_QUERY_STAT(RepairedLeafPawn),false,this);
        FCollisionObjectQueryParams O;O.AddObjectTypesToQuery(ECC_Pawn);
        if(GetWorld()->OverlapAnyTestByObjectType(B.Origin,FQuat::Identity,O,FCollisionShape::MakeBox(B.BoxExtent),Q)) {Blocked=true;break;}
    }
    if(Blocked) {
        for(int32 I=0;I<RepairedPanels.Num();++I)
            RepairedPanels[I]->SetRelativeRotation(FQuat(RepairedAxes[I],FMath::DegreesToRadians(RepairedAngles[I]*RepairedFraction)));
    } else RepairedFraction=Next;
    if(RepairedFraction==(Open?1.f:0.f))SetActorTickEnabled(false);
}

void ANRGameMode::BuildRepairedAssets()
{
    auto Add=[this](int32 Index,FString Id,FVector At,float Yaw=0.f)->ANRProp* {
        const auto& Spec=RepairedSpecs[Index];
        auto* P=Prop(TEXT("repaired_")+Id,Spec.Parts.Num()>1 && Spec.Parts[1].Axis>=0?TEXT("열기 / 닫기"):TEXT(""),At,FVector(1));
        P->SetActorScale3D(FVector(1));P->SetActorRotation(FRotator(0,Yaw,0));P->Label->SetVisibility(false);
        for(int32 I=0;I<Spec.Parts.Num();++I) {
            const auto& Part=Spec.Parts[I];
            const FString Path=TEXT("/Game/PrototypeAssets/RepairedAssets20261209/")+FString(Part.Name)+TEXT(".")+Part.Name;
            auto* Model=LoadObject<UStaticMesh>(nullptr,*Path);
            if(!Model) {UE_LOG(LogTemp,Error,TEXT("REPAIRED_MISSING %s"),*Path);continue;}
            UStaticMeshComponent* C=P->Mesh;
            if(I>0) {C=NewObject<UStaticMeshComponent>(P);P->AddInstanceComponent(C);C->SetupAttachment(P->Mesh);C->RegisterComponent();P->RepairedParts.Add(C);}
            C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(Model);C->EmptyOverrideMaterials();
            C->SetRelativeScale3D(FVector(1));if(I>0)C->SetRelativeLocation(Part.At);
            C->SetCollisionProfileName(TEXT("BlockAllDynamic"));C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            if(Part.Axis>=0) {
                P->RepairedPanels.Add(C);P->RepairedAngles.Add(Part.Angle);
                P->RepairedAxes.Add(Part.Axis==0?FVector(-1,0,0):Part.Axis==1?FVector(0,1,0):FVector(0,0,-1));
            }
        }
        P->Home=At;return P;
    };
    // Existing layout proposals with clear non-interactive floor/wall space.
    Add(2,TEXT("carton_2f"),FVector(-200,-810,320.2f));
    Add(2,TEXT("carton_3f"),FVector(-200,-810,640.2f));
    Add(3,TEXT("mop_1f"),FVector(-440,-620,.2f));
    Add(5,TEXT("crate_1f"),FVector(-90,-850,.2f));
    Add(6,TEXT("ac_1f"),FVector(800,-927,120),180);
    // Fixed mounting brackets support the original feet without stretching the generated unit.
    auto* BracketMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/PrototypeAssets/Dull_metal.Dull_metal"));
    for(float X:{772.f,828.f}) {
        auto* Rail=Prop(TEXT("ac_mount_rail"),TEXT(""),FVector(X,-928,118),FVector(5,44,4));
        auto* Plate=Prop(TEXT("ac_mount_plate"),TEXT(""),FVector(X,-909,104),FVector(5,4,28));
        if(BracketMaterial){Rail->Mesh->SetMaterial(0,BracketMaterial);Plate->Mesh->SetMaterial(0,BracketMaterial);}
    }
    Add(8,TEXT("vent_roof"),FVector(2650,-740,960.2f));
    // Exterior ground height is measured from actual world collision, never assumed to be z=0.
    for(int32 I:{9,10}) {
        const FVector XY=I==9?FVector(450,600,0):FVector(3200,850,0);
        FHitResult H;FCollisionQueryParams Q;Q.bTraceComplex=true;
        if(GetWorld()->LineTraceSingleByChannel(H,XY+FVector(0,0,50),XY-FVector(0,0,500),ECC_Visibility,Q))
            Add(I,I==9?TEXT("trash_exterior"):TEXT("ashtray_exterior"),FVector(XY.X,XY.Y,H.ImpactPoint.Z+.2f));
    }
    // Non-final placements are available only in the explicit game review mode.
    if(FParse::Param(FCommandLine::Get(),TEXT("NRRepairedAssetsTest")) || FParse::Param(FCommandLine::Get(),TEXT("NRRepairedReview"))) {
        Prop(TEXT("repaired_review_floor"),TEXT(""),FVector(12000,0,-10),FVector(7000,7000,20));
        for(int32 I=0;I<RepairedSpecs.Num();++I) {
            const FVector At(10000+(I%5)*1000,(I/5)*1100,.2f);
            Add(I,FString::Printf(TEXT("review_%d"),I),At);
            auto* L=GetWorld()->SpawnActor<APointLight>(At+FVector(0,100,380),FRotator::ZeroRotator);
            Cast<UPointLightComponent>(L->GetLightComponent())->SetIntensity(5000);Cast<UPointLightComponent>(L->GetLightComponent())->SetAttenuationRadius(1300);
        }
    }
}

void ANRGameMode::RepairedAssetsTest()
{
    FirstCall=999999;IntroComplete=true;IntroCallPending=false;Page.Empty();
    Player->SetActorLocation(FVector(15000,0,100));
    FTimerHandle T;GetWorld()->GetTimerManager().SetTimer(T,[this]{
        int32 Failures=0,Assemblies=0;
        auto Check=[&](bool OK,FString Name){UE_LOG(LogTemp,Display,TEXT("NR_REPAIRED %s %s"),OK?TEXT("PASS"):TEXT("FAIL"),*Name);if(!OK)++Failures;};
        auto Settle=[](ANRProp* P){for(int32 I=0;I<20;++I)P->Tick(.05f);};
        for(auto* P:Props) if(P->Id.StartsWith(TEXT("repaired_review_")) && P->Id!=TEXT("repaired_review_floor")) {
            ++Assemblies;const int32 Index=FCString::Atoi(*P->Id.Mid(16));const auto& Spec=RepairedSpecs[Index];
            FBox B=P->Mesh->CalcBounds(P->Mesh->GetComponentTransform()).GetBox();
            for(auto* C:P->RepairedParts)B+=C->CalcBounds(C->GetComponentTransform()).GetBox();
            Check(B.GetSize().Equals(Spec.Size,.3f),P->Id+TEXT(" imported assembly dimensions cm"));
            Check(P->GetActorScale3D().Equals(FVector(1),.001f),P->Id+TEXT(" unit scale"));
            Check(P->RepairedParts.Num()+1==Spec.Parts.Num(),P->Id+TEXT(" separate parts loaded"));
            if(P->RepairedPanels.IsEmpty())continue;
            const FVector A=P->GetActorLocation();
            const FVector Ray0=Index==2?A+FVector(8,8,90):A+FVector(-8,70,35);
            const FVector Ray1=Index==2?A+FVector(8,8,15):A+FVector(-8,-60,35);
            auto HitsLeaf=[&](){FHitResult H;FCollisionQueryParams Q;Q.bTraceComplex=true;return GetWorld()->LineTraceSingleByChannel(H,Ray0,Ray1,ECC_Visibility,Q) && P->RepairedPanels.Contains(Cast<UStaticMeshComponent>(H.GetComponent()));};
            Check(HitsLeaf(),P->Id+TEXT(" closed leaf blocks investigation ray"));
            Use(P);Settle(P);
            Check(P->Open && P->RepairedFraction>.99f,P->Id+TEXT(" E interaction opens 105 degrees"));
            Check(!HitsLeaf(),P->Id+TEXT(" open leaf clears interior ray"));
            // Physics queries use the leaf's new transform, not its closed pose.
            for(auto* C:P->RepairedPanels) {
                const FVector Center=C->Bounds.Origin;
                FHitResult H;FCollisionQueryParams Q;Q.bTraceComplex=true;
                const FVector Normal=C->GetComponentQuat().RotateVector(Index==2?FVector(0,0,1):FVector(0,1,0));
                Check(C->LineTraceComponent(H,Center+Normal*20,Center-Normal*20,Q),P->Id+TEXT(" open leaf collision follows mesh"));
            }
            Use(P);Settle(P);Check(!P->Open && P->RepairedFraction<.01f && HitsLeaf(),P->Id+TEXT(" closes and restores collision"));
            // A physical character capsule in the swing must stop the door.
            Player->GetCharacterMovement()->DisableMovement();
            Player->SetActorLocation(A+FVector(0,20,75));
            Use(P);Settle(P);
            Check(P->RepairedFraction<.99f,P->Id+TEXT(" player capsule stops opening leaf"));
            Player->SetActorLocation(FVector(15000,0,100));Settle(P);
            Check(P->RepairedFraction>.99f,P->Id+TEXT(" opening resumes after player moves"));
            Use(P);Settle(P);
        }
        Check(Assemblies==15,TEXT("all 15 repaired asset assemblies present"));
        int32 Brackets=0;for(auto* P:Props)if(P->Id==TEXT("ac_mount_rail")) {
            const FBox B=P->Mesh->Bounds.GetBox();
            Check(FMath::Abs(B.Max.Z-120)<.1f && B.Max.Y>=-908,P->Id+TEXT(" supports feet at 120cm and reaches exterior wall"));++Brackets;
        }
        Check(Brackets==2,TEXT("two air-conditioner supports installed"));
        for(auto* P:Props) if(P->Id==TEXT("repaired_carton_2f") || P->Id==TEXT("repaired_carton_3f")) {
            bool Clear=true;P->SetDoor(true);
            for(int32 Step=0;Step<20;++Step) {
                P->Tick(.05f);
                for(auto* C:P->RepairedPanels) {
                    const FBoxSphereBounds B=C->CalcBounds(C->GetComponentTransform());
                    FCollisionQueryParams Q(SCENE_QUERY_STAT(ActualCartonSwing),true,P);Q.AddIgnoredActor(Player);if(Ghost)Q.AddIgnoredActor(Ghost);
                    Clear&=!GetWorld()->OverlapBlockingTestByChannel(B.Origin,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeBox(B.BoxExtent),Q);
                }
            }
            Check(Clear,P->Id+TEXT(" opening arc clears actual room walls and furniture"));
            P->SetDoor(false);Settle(P);
        }
        for(int32 F=0;F<3;++F) {
            FHitResult H;FCollisionQueryParams Q;Q.bTraceComplex=true;Q.AddIgnoredActor(Player);if(Ghost)Q.AddIgnoredActor(Ghost);
            const FVector A(400,-135,F*320+90),B(3400,-135,F*320+90);
            Check(!GetWorld()->SweepSingleByChannel(H,A,B,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(28,80),Q),FString::Printf(TEXT("floor %d chase corridor capsule clear"),F+1));
        }
        // New storage routes are approached through opened, real room doors.
        for(auto* P:Props)if(P->Id.StartsWith(TEXT("door_arch_rear_"))){P->SetDoor(true);P->Tick(1.f);}
        for(int32 F=1;F<3;++F) {
            FHitResult H;FCollisionQueryParams Q;Q.bTraceComplex=true;Q.AddIgnoredActor(Player);if(Ghost)Q.AddIgnoredActor(Ghost);
            const float Z=F*320+90;
            Check(!GetWorld()->SweepSingleByChannel(H,FVector(290,-400,Z),FVector(290,-650,Z),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(28,80),Q),FString::Printf(TEXT("floor %d storage doorway capsule clear"),F+1));
            Check(!GetWorld()->SweepSingleByChannel(H,FVector(290,-650,Z),FVector(-200,-650,Z),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(28,80),Q),FString::Printf(TEXT("floor %d carton approach clear"),F+1));
        }
        UE_LOG(LogTemp,Display,TEXT("NR_REPAIRED_COMPLETE failures=%d"),Failures);
        FPlatformMisc::RequestExitWithStatus(false,Failures?1:0);
    },2.f,false);
}

void ANRGameMode::RepairedAssetsPreview()
{
    FirstCall=999999;IntroComplete=true;IntroCallPending=false;Page.Empty();Notice.Empty();SubtitleLines.Reset();
    int32 Index=2;FParse::Value(FCommandLine::Get(),TEXT("NRRepairIndex="),Index);
    const bool Map=FParse::Param(FCommandLine::Get(),TEXT("NRRepairMap"));
    FString Id=Map?TEXT("repaired_carton_2f"):FString::Printf(TEXT("repaired_review_%d"),Index);
    FParse::Value(FCommandLine::Get(),TEXT("NRRepairId="),Id);
    for(auto* P:Props) if(P->Id==Id) {
        FBox B=P->Mesh->Bounds.GetBox();for(auto* C:P->RepairedParts)B+=C->Bounds.GetBox();
        const float Extent=FMath::Max(70.f,B.GetSize().GetMax());
        const FVector Target=B.GetCenter();
        const FVector Eye=Target+P->GetActorQuat().RotateVector(FVector(.85f,1.35f,.9f)*Extent);
        Player->GetCharacterMovement()->DisableMovement();Player->SetActorEnableCollision(false);
        Player->SetActorLocation(Eye-(Player->Camera->GetComponentLocation()-Player->GetActorLocation()));
        Player->GetController()->SetControlRotation((Target-Eye).Rotation());
        Player->DisableInput(Player->GetController<APlayerController>());
        Player->GetController()->SetIgnoreLookInput(true);Player->GetController()->SetIgnoreMoveInput(true);
        if(FParse::Param(FCommandLine::Get(),TEXT("NRRepairOpen")))Use(P);
        break;
    }
    FTimerHandle Shot,Exit;GetWorld()->GetTimerManager().SetTimer(Shot,[this]{Player->GetController<APlayerController>()->ConsoleCommand(TEXT("Shot SHOWUI"));},6.f,false);
    GetWorld()->GetTimerManager().SetTimer(Exit,[]{FPlatformMisc::RequestExit(false);},9.f,false);
}
