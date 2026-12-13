#include "NRGame.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "HAL/PlatformMisc.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace {
constexpr float Stroke=16.f;
constexpr float Speed=60.f;
bool Locked(const ANRGameMode& G)
{
    if(G.Shift.Has(TEXT("repair")))return false;
    if(G.Finale.Active)return !G.Finale.MinseoRescued;
    return G.Shift.Day==4 && !G.Shift.Has(TEXT("saved"));
}
}

void ANRGameMode::SetupRescueLatch()
{
    for(auto* P:Props)if(P->Id==TEXT("door_arch_shower_2")){Rescue.Door=P;break;}
    if(!Rescue.Door.IsValid())return;
    // 78 cm leaf, 87 cm opening. Hinge is at left when viewed from inside.
    const auto* Door=Rescue.Door.Get();
    const FVector Center=Door->Home+FRotator(0,Door->ClosedYaw,0).RotateVector(FVector(39,0,0));
    const FVector Origin=Center+FVector(0,0,130);
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/PrototypeAssets/M_ClueMetal_v1.M_ClueMetal_v1"));
    auto Piece=[&](FVector Offset,FVector Size,FLinearColor Color,bool Moving=false){
        auto* P=Prop(Moving?TEXT("rescue_bolt"):TEXT("rescue_fixed"),Moving?TEXT("걸쇠"):TEXT(""),Origin+Offset,Size);
        if(!Moving)Rescue.Fixed.Add(P);
        P->Mesh->SetCollisionEnabled(Moving?ECollisionEnabled::QueryOnly:ECollisionEnabled::NoCollision);
        P->Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
        if(Moving)P->Mesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        if(Base){
            auto* M=UMaterialInstanceDynamic::Create(Base,P);
            M->SetVectorParameterValue(TEXT("Tint"),Color);P->Mesh->SetMaterial(0,M);
        }
        return P;
    };
    const FLinearColor Dark(.052f,.045f,.034f),Rust(.22f,.105f,.048f),Steel(.145f,.123f,.092f);
    Piece(FVector(60,6.65,0),FVector(29,1.5,11),Dark);
    Piece(FVector(60,7.5,0),FVector(27,.3,9.8),Rust);
    for(float X:{48.f,72.f})for(float Z:{-3.5f,3.5f})
        Piece(FVector(X,7.85,Z),FVector(.9,.45,.9),Steel);
    for(float X:{63.f,69.f}){
        for(float Z:{-2.45f,2.45f})Piece(FVector(X,9.1,Z),FVector(3,3,.9),Dark);
        Piece(FVector(X,10.9,0),FVector(3,.8,5.8),Steel);
    }
    auto* Bar=Piece(FVector(51,9.1,0),FVector(40,2.6,3.5),Steel,true);
    Rescue.Bolt=Bar;
    // A pull tab travels with the bolt. Its query returns the same actor as the bar.
    auto* Tab=NewObject<UStaticMeshComponent>(Bar);Bar->AddInstanceComponent(Tab);
    Tab->SetStaticMesh(Bar->Mesh->GetStaticMesh());Tab->SetMaterial(0,Bar->Mesh->GetMaterial(0));
    Tab->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Tab->SetCollisionResponseToAllChannels(ECR_Ignore);
    Tab->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Tab->RegisterComponent();Tab->SetWorldLocation(Origin+FVector(43,12.7,0));Tab->SetWorldScale3D(FVector(.037,.055,.075));
    Tab->AttachToComponent(Bar->Mesh,FAttachmentTransformRules::KeepWorldTransform);
    // Hand residue on the corridor side of the wall, immediately above the keeper.
    auto* Palm=Prop(TEXT("rescue_palm"),TEXT(""),Origin+FVector(59,6.85,21),FVector(1));
    Rescue.Palm=Palm;Palm->SetActorScale3D(FVector(1));
    Palm->Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));
    Palm->Mesh->SetRelativeScale3D(FVector(.202,-.256,1));
    Palm->SetActorRotation(FRotator(0,0,-90));Palm->Mesh->SetCastShadow(false);
    Palm->Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    auto* Ink=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/PrototypeAssets/M_UVHandResidue_v2.M_UVHandResidue_v2"));
    if(Ink){
        auto* M=UMaterialInstanceDynamic::Create(Ink,Palm);
        M->SetTextureParameterValue(TEXT("Feed"),LoadObject<UTexture2D>(nullptr,TEXT("/Game/PrototypeAssets/T_ClueHandprint.T_ClueHandprint")));
        Palm->Mesh->SetMaterial(0,M);
    }
    TickRescueLatch(0);
}

void ANRGameMode::TickRescueLatch(float D)
{
    auto* Bolt=Rescue.Bolt.Get();auto* Door=Rescue.Door.Get();auto* Palm=Rescue.Palm.Get();
    if(!Door || !Bolt || !Palm)return;
    const bool Active=Shift.Day==4 || Finale.Active;
    const bool Engaged=Locked(*this);
    if(Bolt->IsHidden()==Active){
        Bolt->SetActorHiddenInGame(!Active);Palm->SetActorHiddenInGame(!Active);
        for(auto& Part:Rescue.Fixed)if(Part.IsValid())Part->SetActorHiddenInGame(!Active);
    }
    if(Bolt->GetActorEnableCollision()!=(Active && Engaged))Bolt->SetActorEnableCollision(Active && Engaged);
    Palm->Mesh->SetVisibility(Active && Engaged && !Rescue.Pending && UVVisible(Palm));
    if(!Active)return;
    if(!Rescue.Pending)Rescue.Travel=Engaged?0.f:Stroke;
    else if(!Paused && !Dead && Page.IsEmpty())Rescue.Travel=FMath::Min(Stroke,Rescue.Travel+Speed*D);
    const FVector At=Bolt->Home+FVector(Rescue.Travel,0,0);
    if(!Bolt->GetActorLocation().Equals(At,.001))Bolt->SetActorLocation(At);
    if(!Rescue.Pending || Rescue.Travel<Stroke)return;
    Rescue.Pending=false;Bolt->SetActorEnableCollision(false);Door->SetDoor(true);StartMinseoWalk(Door,false);
    DemoSound(TEXT("metal_rattle"),At,.35f);
    if(Finale.Active){
        Finale.MinseoLocated=Finale.MinseoRescued=true;
        ShowDocument(TEXT("final_minseo_rescued"));SaveCheckpoint();
    }else{
        Shift.Clues.Add(TEXT("saved"));Shift.Notes+=TEXT("3층 샤워실  /  민서를 1층 대기 장소로 안내했다.\n\n");
        Message(TEXT("“열렸어요… 저 먼저 내려갈게요.”\n“위에서 또 불러도 대답하지 마세요.”"),2,TEXT("민서"));LockConversation();
    }
    Record(TEXT("rescue"),TEXT("shower_released"));
}

bool ANRGameMode::UseRescueLatch(ANRProp* P)
{
    if(Rescue.Pending)return true;
    if(P==Rescue.Door.Get() && Shift.Day==4 && Shift.Has(TEXT("late")) && Locked(*this)){
        DemoSound(TEXT("metal_rattle"),P->GetActorLocation(),.28f);return true;
    }
    if(P!=Rescue.Bolt.Get())return false;
    if(!Locked(*this) || Dead || Paused || Finished || !Page.IsEmpty() || !Finale.Outcome.IsEmpty())return true;
    if(!Finale.Active && (!Shift.Has(TEXT("4")) || Shift.Has(TEXT("late"))))return true;
    const bool Heard=Finale.Active?Finale.MinseoLocated:Shift.Has(TEXT("found"));
    const bool Lit=UVVisible(Rescue.Palm.Get()) || Evidence.Contains(TEXT("uv_shower"));
    if(!Lit && !Heard){
        Use(Rescue.Door.Get());return true;
    }
    Record(TEXT("release"),Lit?TEXT("uv"):TEXT("response"));
    Rescue.Pending=true;Rescue.Travel=0;
    DemoSound(TEXT("metal_rattle"),P->GetActorLocation(),.3f);
    return true;
}

void ANRGameMode::RescueLatchTest()
{
    int32 Errors=0;
    auto Check=[&](bool Ok,const TCHAR* Name){
        if(!Ok)++Errors;
        UE_LOG(LogTemp,Display,TEXT("NR_RESCUE %s %s"),Ok?TEXT("PASS"):TEXT("FAIL"),Name);
    };
    auto* Door=Rescue.Door.Get();auto* Bolt=Rescue.Bolt.Get();auto* Palm=Rescue.Palm.Get();
    if(!Door || !Bolt || !Palm){FPlatformMisc::RequestExitWithStatus(false,1);return;}
    Check(Bolt->IsHidden() && !Bolt->GetActorEnableCollision(),TEXT("earlier shifts unaffected"));
    auto Reset=[&]{
        Shift=FShift();Shift.Day=3;NextNight();Page.Empty();Shift.Clues.Add(TEXT("4"));
        Player->SetActorLocation(FVector(2420,-110,730));
        Player->Camera->SetWorldRotation(FRotator(-11,-90,0));Player->LightOn=true;Player->UV=false;Player->UVRemaining=40;
        TickRescueLatch(0);
    };
    Collected.Add(TEXT("cart_start"));Player->Cartridges=0;Player->UVRemaining=0;Reset();
    ANRProp* Drawer=nullptr;
    for(auto* P:Props)if(P->Sliding && P->StoredItem && P->StoredItem->Id==TEXT("cart_start"))Drawer=P;
    if(Drawer){
        auto* Spare=Drawer->StoredItem;
        Check(Spare->IsHidden() && !Drawer->Open && !Collected.Contains(Spare->Id),TEXT("one replacement inside closed drawer"));
        Use(Drawer);Drawer->Tick(1);Use(Spare);Use(Spare);
        Check(Spare->IsHidden() && Player->Cartridges==1 && Collected.Contains(Spare->Id),TEXT("drawer cannot duplicate supply"));
    }else Check(false,TEXT("drawer exists"));
    Reset();
    UE_LOG(LogTemp,Display,TEXT("NR_RESCUE door=%s bolt=%s palm=%s"),*Door->Home.ToString(),*Bolt->Home.ToString(),*Palm->Home.ToString());
    Check(!Palm->Mesh->IsVisible(),TEXT("ordinary beam invisible"));
    Player->UV=true;TickRescueLatch(0);Check(Palm->Mesh->IsVisible(),TEXT("live UV visible"));
    Player->UVRemaining=0;TickRescueLatch(0);Check(!Palm->Mesh->IsVisible(),TEXT("empty UV invisible"));
    Player->UVRemaining=40;Player->LightOn=false;TickRescueLatch(0);Check(!Palm->Mesh->IsVisible(),TEXT("off invisible"));
    Player->LightOn=true;Player->Camera->SetWorldRotation(FRotator(0,90,0));TickRescueLatch(0);Check(!Palm->Mesh->IsVisible(),TEXT("away invisible"));
    Player->SetActorLocation(FVector(2434,-305,730));TickRescueLatch(0);Check(!Palm->Mesh->IsVisible(),TEXT("occluded from inside"));
    Reset();Player->UV=true;
    Player->Camera->SetWorldRotation((Palm->Home-Player->Camera->GetComponentLocation()).Rotation());
    Player->Focus=nullptr;TickRescueLatch(0);
    Check(ReadUVClue() && Evidence.Contains(TEXT("uv_shower")) && !Shift.Has(TEXT("saved")) && !Door->Open,TEXT("silent palm log alone does not open door"));
    Player->UV=false;Use(Bolt);TickRescueLatch(.4f);
    Check(Shift.Has(TEXT("saved")) && Door->Open,TEXT("stored observation survives depleted UV"));
    Evidence.Remove(TEXT("uv_shower"));Reset();Player->UV=true;
    FCollisionQueryParams Q;Q.AddIgnoredActor(Player);Q.bTraceComplex=true;
    FHitResult Hit;const FVector Eye=Player->Camera->GetComponentLocation();
    const FVector Aim=Bolt->Home+FVector(-8,4,0);
    Player->Camera->SetWorldRotation((Aim-Eye).Rotation());TickRescueLatch(0);
    GetWorld()->LineTraceSingleByChannel(Hit,Eye,Aim+(Aim-Eye).GetSafeNormal()*20,ECC_Visibility,Q);
    Check(Hit.GetActor()==Bolt && Palm->Mesh->IsVisible(),TEXT("interaction ray finds bolt in UV beam"));
    Player->Focus=Cast<ANRProp>(Hit.GetActor());Player->Interact();TickRescueLatch(.12f);
    Check(Rescue.Pending && !Door->Open && Rescue.Travel>0 && Rescue.Travel<Stroke,TEXT("movement before door"));
    Paused=true;TickRescueLatch(1);Paused=false;Check(!Door->Open,TEXT("pause during release"));
    TickRescueLatch(.3f);Door->Tick(1);
    Check(Door->Open && Shift.Has(TEXT("saved")) && !Shift.Has(TEXT("found")) && !Bolt->GetActorEnableCollision(),TEXT("UV shortcut without response"));
    Check(Bolt->Mesh->Bounds.GetBox().Min.X>Door->Home.X+78,TEXT("bar clears swing"));
    auto Blocked=[&](){FHitResult H;return GetWorld()->SweepSingleByChannel(H,FVector(2375,-130,730),FVector(2375,-285,730),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(28,85),Q);};
    Check(!Blocked(),TEXT("capsule through released doorway"));
    Reset();Check(Blocked(),TEXT("closed door blocks capsule"));
    Use(Door);Page.Empty();Use(Door);Check(!Door->Open && !Shift.Has(TEXT("saved")),TEXT("door spam cannot rescue"));
    Use(Bolt);TickRescueLatch(.5f);Check(Shift.Has(TEXT("saved")),TEXT("no UV rescue"));
    Reset();TickShift(425);Use(Door);Check(!Door->Open,TEXT("late door remains latched"));Use(Bolt);TickRescueLatch(.5f);Check(!Shift.Has(TEXT("saved")),TEXT("late cannot undo timeout"));
    Shift.Day=5;StartFinale();Page.Empty();Use(Door);Page.Empty();Use(Bolt);TickRescueLatch(.5f);
    Check(Finale.MinseoRescued && Door->Open,TEXT("final retry"));
    Reset();Shift.Clues.Add(TEXT("repair"));TickRescueLatch(0);
    Check(!Bolt->GetActorEnableCollision() && !Palm->Mesh->IsVisible(),TEXT("kitchen branch leaves shower clear"));
    ANRProp* Taeo=nullptr;
    for(auto* P:Props)if(P->Id==TEXT("door_301"))Taeo=P;
    Shift.Day=5;StartFinale();Page.Empty();
    Use(Taeo);Check(Evidence.Contains(TEXT("final_floor3_kitchen")),TEXT("kitchen testimony"));
    Finale.MinseoRescued=true;Use(Taeo);Check(Evidence.Contains(TEXT("final_floor3_safe")),TEXT("lobby testimony"));
    Finale.MinseoEvacuated=true;Use(Taeo);Check(Evidence.Contains(TEXT("final_floor3_out")),TEXT("outside testimony"));
    UE_LOG(LogTemp,Display,TEXT("NR_RESCUE_COMPLETE failures=%d"),Errors);
    FPlatformMisc::RequestExitWithStatus(false,Errors?1:0);
}
