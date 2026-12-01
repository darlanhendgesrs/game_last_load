#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CargaGameMode.generated.h"

class ACameraActor;
class AStaticMeshActor;
class APlayerController;
struct FKey;

UCLASS()
class ACargaGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ACargaGameMode();
    virtual void StartPlay() override;
    virtual void Tick(float DeltaSeconds) override;

private:
    struct FObstacle
    {
        FVector Center;
        FVector Extent;
    };

    UPROPERTY() TObjectPtr<ACameraActor> Camera;
    UPROPERTY() TObjectPtr<AStaticMeshActor> Maintenance;
    UPROPERTY() TObjectPtr<AStaticMeshActor> Explorer;
    UPROPERTY() TObjectPtr<AStaticMeshActor> Gate;
    UPROPERTY() TObjectPtr<AStaticMeshActor> Battery;
    TArray<FObstacle> Obstacles;
    FVector MaintenanceStart;
    FVector ExplorerStart;
    FVector GateStart;
    FVector BatteryStart;
    FVector Panel;
    FVector Exit;
    float Energy = 100.f;
    float GateHeight = 0.f;
    bool bCarrying = false;
    bool bDelivered = false;
    bool bWon = false;
    bool bFailed = false;
    bool bReady = false;

    bool CanStandAt(const FVector& Position) const;
    void Move(AStaticMeshActor* Robot, const FVector& Direction, float DeltaSeconds);
    void ResetPuzzle();
    void ShowStatus() const;
};
