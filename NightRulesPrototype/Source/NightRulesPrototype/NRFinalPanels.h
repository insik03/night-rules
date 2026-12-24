#pragma once
#include "NRGame.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

// Coordinates in cm from the bottom left as viewed from the corridor.
// Depth is measured from the back. The root alone receives collision and traces.
namespace NRFinalPanels
{
inline void Build(ANRProp* P)
{
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Tube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/PrototypeAssets/M_ClueMetal_v1.M_ClueMetal_v1"));
    if(!Cube || !Tube || !Surface)return;
    const FVector Size=P->GetActorScale3D()*100;
    const double W=Size.X,D=Size.Y,H=Size.Z;
    const FTransform Frame(P->GetActorRotation(),P->GetActorLocation());
    auto At=[&](double X,double Y,double Z){return Frame.TransformPosition(FVector(X,Y,Z)-Size*.5);};
    auto Finish=[&](FColor Color){
        auto* M=UMaterialInstanceDynamic::Create(Surface,P);
        M->SetVectorParameterValue(TEXT("Tint"),FLinearColor::FromSRGBColor(Color));
        return M;
    };
    auto* Enamel=Finish(FColor(174,174,153));
    auto* Black=Finish(FColor(36,39,37));
    auto* Steel=Finish(FColor(102,106,100));
    auto* Copper=Finish(FColor(185,141,88));
    auto* Rust=Finish(FColor(157,59,30));
    auto Part=[&](UStaticMesh* Shape,FVector Pos,FQuat Rotation,FVector Cm,UMaterialInterface* Mat,FName Tag){
        auto* C=NewObject<UStaticMeshComponent>(P);
        C->SetupAttachment(P->Mesh);
        C->SetAbsolute(false,true,true);
        C->SetStaticMesh(Shape);
        C->SetMaterial(0,Mat);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCanEverAffectNavigation(false);
        C->SetCastShadow(false);
        if(!Tag.IsNone())C->ComponentTags.Add(Tag);
        C->SetRelativeLocation(P->GetActorTransform().InverseTransformPosition(Pos));
        C->SetWorldRotation(Rotation);
        C->SetWorldScale3D(Cm/100.);
        C->RegisterComponent();
    };
    auto Plate=[&](double X,double Z,double Back,double Width,double Height,double Depth,UMaterialInterface* Mat,FName Tag=NAME_None){
        Part(Cube,At(X,Back+Depth*.5,Z),Frame.GetRotation(),FVector(Width,Depth,Height),Mat,Tag);
    };
    auto Rod=[&](FVector A,FVector B,double Dia,UMaterialInterface* Mat,FName Tag=NAME_None){
        Part(Tube,(A+B)*.5,FRotationMatrix::MakeFromZ(B-A).ToQuat(),FVector(Dia,Dia,(A-B).Size()),Mat,Tag);
    };
    auto Disc=[&](double X,double Z,double Back,double Dia,double Depth,UMaterialInterface* Mat,FName Tag=NAME_None){
        Rod(At(X,Back,Z),At(X,Back+Depth,Z),Dia,Mat,Tag);
    };
    P->Mesh->SetVisibility(false,false);
    Plate(W/2,H/2,0,W,H,D-3,Steel);
    Plate(W/2,H/2,D-3,W-1.4,H-1.4,.5,Enamel);
    Plate(W/2,H-4.75,D-2.5,W-8,4.5,.25,Black);
    for(double X:{2.,W-2})for(double Z:{2.,H-2})Disc(X,Z,D-2.5,.94,.2,Steel);
    P->Label->SetWorldLocation(At(W/2,D-2.13,H-3.45));
    P->Label->SetWorldSize(2.6);
    if(P->Id==TEXT("final_seal")){
        // 24 x 8 x 32 cm. The same bolt slides 6 cm clear of the keeper.
        Plate(12,13,5.5,19,14,.35,Black);
        Plate(12,13,5.85,18,12.5,.2,Steel);
        for(double X:{5.,10.,19.}){
            Plate(X,14,6.05,2.2,5.4,.45,Copper);
            for(double Z:{12.,16.})Disc(X,Z,6.5,.7,.25,Black);
            Plate(X,14,6.5,2.2,2.5,1.45,Enamel);
        }
        for(bool Locked:{false,true}){
            const FName State=Locked?TEXT("Bolted"):TEXT("Released");
            const double Start=Locked?8.:2.;
            Rod(At(Start,7.17,14),At(Start+13,7.17,14),1.28,Steel,State);
            Rod(At(Start+5,7.17,14),At(Start+5,7.17,9),.86,Copper,State);
            Disc(Start+5,9,6.38,2.4,1.57,Rust,State);
        }
    }else if(P->Id==TEXT("final_depart")){
        // 24 x 4 x 20 cm enamel stair marker, fixed at the existing landing.
        Plate(12,7,1.5,20,9,.24,Finish(FColor(31,76,64)));
        for(int I=0;I<4;++I){
            const double X=5+3*I,Z=10-2*I;
            Plate(X,Z,1.74,3.5,.6,.2,Enamel);
            if(I<3)Plate(X+1.5,Z-1,1.74,.55,2,.2,Enamel);
        }
        Plate(18.5,8.5,1.74,.75,5,.24,Enamel);
        for(double Side:{-1.,1.})Rod(At(18.5,2.15,5.8),At(18.5+Side*2,2.15,8),.68,Enamel);
    }else if(P->Id==TEXT("final_port")){
        Plate(13,17,D-2.5,18,14,.45,Black);
        for(double X:{8.,13.,18.})for(double Z:{14.,19.}){
            Disc(X,Z,6,3.3,.8,Copper);
            Disc(X,Z,6.8,2.3,.08,Black);
        }
        Disc(7,6,5.5,2.9,.65,Black);
        Disc(7,6,6.15,2,.5,Rust,TEXT("Live"));
        for(int I=0;I<5;++I)Plate(12+I*1.6,6,5.5,.65,3,.15,Steel);
    }else if(P->Id==TEXT("final_isolator")){
        Plate(13,14.5,5.5,10,19,.4,Steel);
        Plate(13,14.5,5.9,4,17,.2,Black);
        for(bool On:{true,false}){
            FName Tag=On?TEXT("Live"):TEXT("Off");
            double Z=On?20:9;
            Rod(At(13,6,14.5),At(13,7,Z),1.3,Copper,Tag);
            Plate(13,Z,6.5,12,4,1.3,Black,Tag);
            Plate(13,Z+.6,7.8,10,.7,.2,Rust,Tag);
        }
    }else if(P->Id==TEXT("final_box")){
        Plate(17.5,23.5,5.5,27,25,.2,Black);
        for(double X:{11.,24.}){
            Disc(X,29,5.7,5.5,.36,Copper);
            Disc(X,29,6.06,3.5,.1,Black);
        }
        for(bool Connected:{true,false}){
            FName Tag=Connected?TEXT("Linked"):TEXT("Loose");
            FVector A=At(11,6.55,29);
            for(int I=1;I<=12;++I){
                double T=I/12.;
                FVector B=At(11+13*T,6.55,29-44*T*(1-T)-(Connected?0:9*T));
                const FVector Overlap=(B-A).GetSafeNormal()*.12;
                Rod(A-Overlap,B+Overlap,1.1,Rust,Tag); A=B;
            }
            Rod(A,Connected?At(24,5.9,29):At(25.4,6.55,23),1.5,Copper,Tag);
        }
        Plate(17.5,23.5,7.35,28,26,.6,Steel,TEXT("Shut"));
        for(int I=0;I<3;++I)Plate(17.5,18+2*I,7.95,18,.7,.05,Black,TEXT("Shut"));
        Disc(26,6,5.5,4.4,.7,Steel);
        Plate(26,6,6.2,.7,2,.1,Black);
    }else{
        Plate(21,22.5,9.5,34,31,.45,Black);
        for(double X:{12.,21.,30.}){
            Plate(X,31,9.95,4,.8,1.75,Copper);
            Plate(X,22,10,1.7,18,1,Steel,TEXT("Kit"));
            Plate(X,16,10,2.6,10,2,X==30?Copper:Rust,TEXT("Kit"));
            if(X!=30){
                Disc(X,29,10,5,1.3,Enamel,TEXT("Kit"));
                Disc(X,29,11.3,2.8,.12,Black,TEXT("Kit"));
            }
        }
        for(int I=0;I<6;++I)Plate(8+4.6*I,3.5,9.5,3.6,.55,.15,Black);
    }
}

inline void Sync(ANRGameMode* G)
{
    const auto& F=G->Finale;
    const bool Open=F.Active?F.BoxUnlocked:G->Shift.Has(TEXT("box"));
    const bool Locked=F.Active?F.Sealed:!G->Shift.Has(TEXT("seal"));
    const bool Taken=F.Active?F.Tools:G->Shift.Has(TEXT("tools"));
    for(auto* P:G->FinaleProps){
        if(P->IsHidden())continue;
        TInlineComponentArray<UStaticMeshComponent*> Parts(P);
        for(auto* C:Parts){
            if(C->ComponentHasTag(TEXT("Bolted")))C->SetVisibility(Locked);
            else if(C->ComponentHasTag(TEXT("Released")))C->SetVisibility(!Locked);
            else if(C->ComponentHasTag(TEXT("Kit")))C->SetVisibility(!Taken);
            else if(C->ComponentHasTag(TEXT("Live")))C->SetVisibility(F.LineEnabled);
            else if(C->ComponentHasTag(TEXT("Off")))C->SetVisibility(!F.LineEnabled);
            else if(C->ComponentHasTag(TEXT("Shut")))C->SetVisibility(!Open);
            else if(C->ComponentHasTag(TEXT("Loose")))C->SetVisibility(Open && !F.LureConnected);
            else if(C->ComponentHasTag(TEXT("Linked")))C->SetVisibility(Open && F.LureConnected);
        }
    }
}
}

