#include "NRWallSwitch.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/PointLight.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundWaveProcedural.h"
#include "Sound/SoundAttenuation.h"
#include "TimerManager.h"

namespace {
void RockerSound(ANRGameMode& G,FVector At,bool On)
{
    if(!G.GetWorld()->AllowAudioPlayback())return;
    constexpr int Rate=24000;
    auto* Wave=NewObject<USoundWaveProcedural>(&G);
    Wave->SetSampleRate(Rate);Wave->NumChannels=1;Wave->Duration=.085f;
    TArray<int16> Samples;Samples.SetNumZeroed(2040);
    FRandomStream Noise(912);
    for(int I=0;I<Samples.Num();I++){
        const float T=I/float(Rate);
        const float S=T-(On?.014f:.021f);
        const float Tap=FMath::Exp(-T*390)*(.22f*Noise.FRandRange(-1.f,1.f)+.2f*FMath::Sin(14500*T));
        const float Catch=S<0?0:FMath::Exp(-S*122)*(.34f*FMath::Sin((On?5200:4500)*S)+.18f*Noise.FRandRange(-1.f,1.f));
        Samples[I]=int16((Tap+Catch)*31000);
    }
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
    if(auto* Audio=UGameplayStatics::SpawnSoundAtLocation(&G,Wave,At,FRotator::ZeroRotator,.63f,1,0,G.LocalAudioAttenuation)){
        FTimerHandle Stop;
        G.GetWorldTimerManager().SetTimer(Stop,FTimerDelegate::CreateWeakLambda(Audio,[Audio]{Audio->Stop();}),.18f,false);
    }
}
}
void ANRWallSwitch::SetCircuit(ANRGameMode& G,bool On,bool Click)
{
    IsOn=On;
    Caption=RoomName+(On?TEXT(" 불 끄기"):TEXT(" 불 켜기"));
    Rocker->SetRelativeRotation(FRotator(0,0,On?7:-7));
    Pilot->SetVisibility(!On);
    G.LightIntensities[Index]=On?Watts:0.f;
    auto* Light=G.InteriorLights[Index];
    Light->SetIntensity(G.LastAppliedOut || G.PowerOut?0.f:G.LightIntensities[Index]*(G.DimmedLights.Contains(Index)?.12f:1.f));
    if(Tube){
        // The blackout and chase code restores this table. Keep the factory materials separately.
        auto& Normal=G.FixtureMaterials.FindChecked(Tube);
        auto* Unlit=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/PrototypeAssets/M_Ceiling.M_Ceiling"));
        for(int I=0;I<Lit.Num();I++){
            Normal[I]=On?Lit[I]:Unlit;
            Tube->SetMaterial(I,G.LastAppliedOut || G.PowerOut?Unlit:Normal[I]);
        }
    }
    if(Click){
        RockerSound(G,GetActorLocation(),On);
        G.Record(TEXT("light"),Id+(On?TEXT("_on"):TEXT("_off")));
    }
}
void ANRWallSwitch::Install(ANRGameMode& G)
{
    auto* Ivory=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/PrototypeAssets/M_Ceiling.M_Ceiling"));
    auto* Dark=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/PrototypeAssets/M_Asphalt.M_Asphalt"));
    auto* Amber=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/PrototypeAssets/M_LitWindow.M_LitWindow"));
    auto Add=[&](FString Key,FString Name,FVector Plate,float Yaw,FVector Bulb,bool Bedroom=false){
        int32 Idx=G.InteriorLights.IndexOfByPredicate([&](UPointLightComponent* C){return C && C->GetComponentLocation().Equals(Bulb,1);});
        if(Bedroom){
            auto* Actor=G.GetWorld()->SpawnActor<APointLight>(Bulb,FRotator::ZeroRotator);
            auto* C=CastChecked<UPointLightComponent>(Actor->GetLightComponent());
            C->SetMobility(EComponentMobility::Movable);
            C->SetAttenuationRadius(320);C->SetSourceRadius(8);C->SetSourceLength(42);
            C->SetLightColor(FLinearColor(.88f,.86f,.77f));C->SetIntensity(0);
            Idx=G.InteriorLights.Add(C);G.LightIntensities.Add(1700.f);
        }
        if(Idx==INDEX_NONE){UE_LOG(LogTemp,Error,TEXT("Missing light for %s"),*Key);return;}
        auto* S=G.GetWorld()->SpawnActor<ANRWallSwitch>(Plate,FRotator(0,Yaw,0));
        G.Props.Add(S);S->Configure(TEXT("light_")+Key,Name,FVector(10,1.7,15));
        S->Index=Idx;S->Watts=G.LightIntensities[Idx];S->RoomName=Name;
        S->Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        S->Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
        S->Mesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        S->Mesh->SetMaterial(0,Ivory);
        for(auto& Pair:G.FixtureMaterials)if(Pair.Key->GetComponentLocation().Equals(Bulb+FVector(0,0,22),2)){
            S->Tube=Pair.Key;S->Lit=Pair.Value;break;
        }
        auto Part=[&](FVector Offset,FVector Size,UMaterialInterface* Mat){
            auto* M=NewObject<UStaticMeshComponent>(S);S->AddInstanceComponent(M);M->SetupAttachment(S->Mesh);
            M->SetStaticMesh(S->Mesh->GetStaticMesh());M->SetMaterial(0,Mat);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            M->SetAbsolute(false,false,true);M->SetRelativeLocation(Offset/FVector(.1,.017,.15));
            M->SetWorldScale3D(Size/100);M->RegisterComponent();return M;
        };
        Part(FVector(0,.89,0),FVector(7.7,.28,8.8),Dark);
        S->Rocker=Part(FVector(0,1.28,0),FVector(7.1,1.16,8.2),Ivory);
        S->Pilot=Part(FVector(0,1,5.8),FVector(2.3,.36,.48),Amber);
        for(int Sign:{-1,1})Part(FVector(0,.94,Sign*5.85),FVector(.48,.12,.48),Dark);
        S->OnByDefault=!Bedroom;S->SetCircuit(G,S->OnByDefault);
    };
    for(int F=0;F<3;++F){
        const float Z=320*F;
        auto Common=[&](FString Key,FString Name,float Center){
            Add(Key+FString::FromInt(F),Name,FVector(Center+68,-207,Z+125),180,FVector(Center,-520,Z+235));
        };
        Common(TEXT("kitchen_"),TEXT("주방"),F?1302.5f:1055.f);
        Common(TEXT("shower_"),TEXT("샤워실"),F?2375.f:3025.f);
        Common(TEXT("toilet_"),TEXT("화장실"),F?3037.5f:2115.f);
    }
    for(int Room:{103,106,109,201,202,209,302,307,310}){
        const int F=Room/100-1,N=Room%100-1;
        Add(FString::FromInt(Room),FString::Printf(TEXT("%d호"),Room),
            NRLayout::DoorAnchor(F,N)+FVector(68,11,125),0,NRLayout::RoomCenter(F,N)+FVector(0,0,235),true);
    }
    Add(TEXT("office"),TEXT("관리실"),FVector(-28,-610,125),-90,NRLayout::OfficePoint(FVector(0,-340,235)));
    Add(TEXT("store"),TEXT("창고"),FVector(NRLayout::StoreDoorX+68,-487,125),180,FVector(NRLayout::StoreDoorX,-690,235));
}

void ANRWallSwitch::Test(ANRGameMode& G)
{
    int Errors=0,Count=0;
    G.IntroCallPending=false;G.IntroComplete=true;G.Page.Empty();G.SetPower(false);
    for(auto* P:G.Props)if(P->Id.StartsWith(TEXT("door_"))) {P->SetDoor(true);P->Tick(1);}
    for(auto* P:G.Props)if(auto* S=Cast<ANRWallSwitch>(P)){
        Count++;
        auto Check=[&](bool OK,const TCHAR* Why){if(!OK){++Errors;UE_LOG(LogTemp,Display,TEXT("NR_SWITCH FAIL %s %s"),*S->Id,Why);}};
        const FVector End=S->GetActorLocation(),Start=End+S->GetActorRightVector()*72+FVector(0,0,32);
        FHitResult Hit;FCollisionQueryParams Q;Q.AddIgnoredActor(G.Player);
        G.GetWorld()->LineTraceSingleByChannel(Hit,Start,End,ECC_Visibility,Q);
        Check(Hit.GetActor()==S,TEXT("aim with door open"));
        Check(S->Mesh->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Ignore,TEXT("walking"));
        Check(S->Tube || S->Id==TEXT("light_store"),TEXT("ceiling fixture"));
        const auto Before=G.LightIntensities;
        G.Use(S);Check(S->IsOn!=S->OnByDefault,TEXT("toggle"));
        for(int I=0;I<Before.Num();++I)if(I!=S->Index)Check(Before[I]==G.LightIntensities[I],TEXT("isolation"));
        auto* C=G.InteriorLights[S->Index];
        Check((C->Intensity>0)==S->IsOn,TEXT("light"));
        G.SetPower(true);Check(C->Intensity==0,TEXT("blackout"));
        G.SetPower(false);Check((C->Intensity>0)==S->IsOn,TEXT("power return"));
        G.Threat=true;G.ThreatTime=.02f;G.ApplyLightState(false);G.Threat=false;G.ApplyLightState(false);
        Check((C->Intensity>0)==S->IsOn,TEXT("pursuit end"));
        G.Use(S);
    }
    if(Count!=20)Errors++;
    UE_LOG(LogTemp,Display,TEXT("NR_SWITCH_COMPLETE count=%d failures=%d"),Count,Errors);
    FPlatformMisc::RequestExitWithStatus(false,Errors?1:0);
}
