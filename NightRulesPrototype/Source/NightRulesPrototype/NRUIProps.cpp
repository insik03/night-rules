#include "NRGame.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

// Meshy props generated 2026-12-14, imported at real size by tools/import_ui_props.py (cm).
// Runs after RelocateOffice, so every office position read here is final.
void ANRGameMode::BuildUIProps()
{
    auto Load=[](const TCHAR* Name)->UStaticMesh* {
        const FString Path=FString(TEXT("/Game/PrototypeAssets/UIProps20261214/"))+Name+TEXT(".")+Name;
        auto* Model=LoadObject<UStaticMesh>(nullptr,*Path);
        if(!Model) UE_LOG(LogTemp,Error,TEXT("UI prop missing: %s"),*Path);
        return Model;
    };
    auto Find=[this](const TCHAR* Id)->ANRProp* { for(auto* P:Props) if(P->Id==Id) return P; return nullptr; };
    auto Bounds=[](ANRProp* P){ return P->Mesh->CalcBounds(P->Mesh->GetComponentTransform()).GetBox(); };
    auto Report=[&](ANRProp* P){ const FBox B=Bounds(P); UE_LOG(LogTemp,Display,TEXT("NR_UI_PROP id=%s min=%s max=%s"),*P->Id,*B.Min.ToString(),*B.Max.ToString()); };
    // Decoration only: no collision, so existing interaction traces are unchanged.
    auto Visual=[&](const TCHAR* Id,UStaticMesh* Model,FRotator Rotation)->ANRProp* {
        auto* P=Prop(Id,TEXT(""),FVector::ZeroVector,FVector(1));
        P->Mesh->SetStaticMesh(Model); P->Mesh->EmptyOverrideMaterials(); P->SetActorScale3D(FVector(1));
        P->SetActorRotation(Rotation); P->Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); P->Label->SetVisibility(false);
        return P;
    };

    // Ledger: same prop, same desk spot and footprint (30 x 23 cm) as the old logbook.
    if(auto* Log=Find(TEXT("complaint_log"))) if(auto* Model=Load(TEXT("SM_UI_Ledger")))
    {
        const FBox Old=Bounds(Log);
        Log->Mesh->SetStaticMesh(Model); Log->Mesh->SetWorldScale3D(FVector(1)); Log->Mesh->EmptyOverrideMaterials();
        // The mesh is imported standing on its bottom edge; roll lays the open pages face up.
        Log->SetActorRotation(FRotator(0,180,-90));
        const FBox New=Bounds(Log);
        Log->SetActorLocation(Log->GetActorLocation()+FVector(Old.GetCenter().X-New.GetCenter().X,Old.GetCenter().Y-New.GetCenter().Y,Old.Min.Z-New.Min.Z));
        Log->Home=Log->GetActorLocation(); Report(Log);
        // The pen was cut off the right page (tools/split_ledger_pen.py); it lies on the desk beside the book.
        if(auto* PenModel=Load(TEXT("SM_UI_Pen")))
        {
            auto* Pen=Visual(TEXT("ui_pen"),PenModel,FRotator(0,180,-90));
            const FBox Book=Bounds(Log),B=Bounds(Pen);
            Pen->SetActorLocation(FVector(Book.Min.X-2-B.Max.X,Book.GetCenter().Y-B.GetCenter().Y,Book.Min.Z-B.Min.Z));
            Pen->Home=Pen->GetActorLocation(); Report(Pen);
        }
    }

    // DVR and keypad: the desk top is full, so it sits on the upper monitor pair, front edges flush.
    if(auto* Model=Load(TEXT("SM_UI_DVR")))
    {
        FBox Top(ForceInit);
        for(auto* P:Props) if(P->Id==TEXT("cctv_display_3") || P->Id==TEXT("cctv_display_4")) Top+=Bounds(P);
        if(Top.IsValid)
        {
            // Imported front (buttons, keypad) is +Y; the room side of the stack is -Y.
            auto* DVR=Visual(TEXT("ui_dvr"),Model,FRotator(0,180,0));
            const FBox B=Bounds(DVR);
            DVR->SetActorLocation(FVector(Top.GetCenter().X-B.GetCenter().X,Top.Min.Y-B.Min.Y,Top.Max.Z-B.Min.Z+.05f));
            DVR->Home=DVR->GetActorLocation(); Report(DVR);
            UE_LOG(LogTemp,Display,TEXT("NR_UI_PROP monitors min=%s max=%s"),*Top.Min.ToString(),*Top.Max.ToString());
        }
    }

    // Notice board on the rear wall; the rules sheet moves forward to hang on its felt.
    auto* Rules=Find(TEXT("rules")); auto* Model=Rules?Load(TEXT("SM_UI_Board")):nullptr;
    UStaticMeshComponent* Sheet=nullptr;
    if(Rules) for(auto* C:TInlineComponentArray<UStaticMeshComponent*>(Rules)) if(C->GetName()==TEXT("RulesSurface")) Sheet=C;
    if(Model && Sheet)
    {
        const FVector SheetAt=Sheet->GetComponentLocation();
        FHitResult Hit; FCollisionQueryParams Query; Query.bTraceComplex=true; Query.AddIgnoredActor(Rules); Query.AddIgnoredActor(Player);
        const bool Found=GetWorld()->LineTraceSingleByChannel(Hit,SheetAt+FVector(0,20,0),SheetAt-FVector(0,40,0),ECC_Visibility,Query);
        const float Wall=Found?Hit.ImpactPoint.Y:Bounds(Rules).Min.Y;
        auto* Board=Visual(TEXT("ui_board"),Model,FRotator::ZeroRotator);
        const FBox B=Bounds(Board);
        Board->SetActorLocation(FVector(SheetAt.X-B.GetCenter().X,Wall-B.Min.Y+.1f,SheetAt.Z-B.GetCenter().Z));
        Board->Home=Board->GetActorLocation();
        // The generated board carries its own blank sheet and pins (up to 4.7 cm proud of centre); hang the rules over them.
        const float SheetY=Bounds(Board).Max.Y+.2f;
        Rules->SetActorLocation(Rules->GetActorLocation()+FVector(0,SheetY-SheetAt.Y,0)); Rules->Home=Rules->GetActorLocation();
        Sheet->SetWorldLocation(FVector(SheetAt.X,SheetY,SheetAt.Z));
        // The old wooden backing stays as the interaction volume only.
        Rules->Mesh->SetVisibility(false);
        Report(Board);
        UE_LOG(LogTemp,Display,TEXT("NR_UI_PROP rules wall_y=%.1f traced=%d sheet_y=%.1f"),Wall,Found?1:0,SheetY);
    }
}
