#pragma once
#include "NRGame.h"
#include "NRWallSwitch.generated.h"

UCLASS()
class ANRWallSwitch : public ANRProp
{
    GENERATED_BODY()
public:
    static void Install(ANRGameMode& G);
    static void Test(ANRGameMode& G);
    void SetCircuit(ANRGameMode& G,bool On,bool Click=false);
    bool OnByDefault=true;
    bool IsOn=true;
private:
    int32 Index=INDEX_NONE;
    float Watts=0;
    FString RoomName;
    UPROPERTY() UStaticMeshComponent* Tube=nullptr;
    UPROPERTY() UStaticMeshComponent* Rocker=nullptr;
    UPROPERTY() UStaticMeshComponent* Pilot=nullptr;
    UPROPERTY() TArray<UMaterialInterface*> Lit;
};
