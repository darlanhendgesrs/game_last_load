#include "CargaGameMode.h"

#include "Camera/CameraActor.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

namespace
{
struct FRoomMesh
{
    const TCHAR* Name;
    FVector Location;
    FVector Extent;
};

const FRoomMesh Room[] = {
#include "RoomMeshes.inl"
};

constexpr float RobotRadius = 42.f;
constexpr float GateTravel = 250.f;

FVector Movement(const APlayerController& Controller, const FKey& Forward,
                 const FKey& Back, const FKey& Left, const FKey& Right)
{
    return FVector(
        int32(Controller.IsInputKeyDown(Forward)) - int32(Controller.IsInputKeyDown(Back)),
        int32(Controller.IsInputKeyDown(Right)) - int32(Controller.IsInputKeyDown(Left)), 0
    ).GetClampedToMaxSize(1.f);
}
}

ACargaGameMode::ACargaGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    DefaultPawnClass = nullptr;
    HUDClass = nullptr;
}

void ACargaGameMode::StartPlay()
{
    Super::StartPlay();
    UWorld* World = GetWorld();

    for (const FRoomMesh& Item : Room)
    {
        const FString Name(Item.Name);
        UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr,
            *FString::Printf(TEXT("/Game/UltimaCarga/Meshes/%s.%s"), *Name, *Name));
        if (!Mesh)
        {
            UE_LOG(LogTemp, Error, TEXT("Malha ausente: %s. Execute Tools/import_meshes.py."), *Name);
            return;
        }

        auto* Actor = World->SpawnActor<AStaticMeshActor>(Item.Location, FRotator::ZeroRotator);
        auto* Component = Actor->GetStaticMeshComponent();
        Component->SetMobility(EComponentMobility::Movable);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetStaticMesh(Mesh);

        if (Name == TEXT("SM_Robo_Manutencao")) { Maintenance = Actor; MaintenanceStart = Item.Location; }
        if (Name == TEXT("SM_Robo_Explorador")) { Explorer = Actor; ExplorerStart = Item.Location; }
        if (Name == TEXT("SM_Porta")) { Gate = Actor; GateStart = Item.Location; }
        if (Name == TEXT("SM_Bateria")) { Battery = Actor; BatteryStart = Item.Location; }
        if (Name == TEXT("SM_Painel")) { Panel = Item.Location; }
        if (Name == TEXT("Saida_Base")) { Exit = Item.Location + FVector(100, 0, 0); }

        if (Name.StartsWith(TEXT("Pilar")) || Name.StartsWith(TEXT("Divisoria")) ||
            Name.StartsWith(TEXT("Parede")) || Name.StartsWith(TEXT("Saida_")))
        {
            Obstacles.Add({Item.Location, Item.Extent});
        }
    }

    const FVector CameraPosition(-650, 950, 1300);
    const FVector CameraTarget(0, 0, 80);
    Camera = World->SpawnActor<ACameraActor>(CameraPosition, (CameraTarget - CameraPosition).Rotation());

    auto* KeyLight = World->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-60, -125, 0));
    auto* KeyComponent = CastChecked<UDirectionalLightComponent>(KeyLight->GetLightComponent());
    KeyComponent->SetMobility(EComponentMobility::Movable);
    KeyComponent->SetIntensity(2.f);

    const auto AddRoomLight = [World](const FVector& Position, const FColor& Color, float Intensity)
    {
        auto* Light = World->SpawnActor<APointLight>(Position, FRotator::ZeroRotator);
        auto* Component = CastChecked<UPointLightComponent>(Light->GetLightComponent());
        Component->SetMobility(EComponentMobility::Movable);
        Component->SetAttenuationRadius(1400.f);
        Component->SetLightColor(Color);
        Component->SetIntensity(Intensity);
        Component->SetCastShadows(false);
    };

    // Fill each side of the partition, with a warmer entrance and a cooler battery area.
    AddRoomLight(FVector(-340, 210, 280), FColor(255, 226, 192), 3800.f);
    AddRoomLight(FVector(340, 210, 280), FColor(185, 225, 255), 3800.f);
    AddRoomLight(FVector(0, -175, 270), FColor::White, 2400.f);
    bReady = Maintenance && Explorer && Gate && Battery && Camera;
}

bool ACargaGameMode::CanStandAt(const FVector& Position) const
{
    if (FMath::Abs(Position.X) > 540.f || FMath::Abs(Position.Y) > 345.f)
    {
        return false;
    }
    if (GateHeight < 155.f && FMath::Abs(Position.X - GateStart.X) < 56.f &&
        FMath::Abs(Position.Y - GateStart.Y) < 165.f)
    {
        return false;
    }
    for (const FObstacle& Block : Obstacles)
    {
        if (FMath::Abs(Position.X - Block.Center.X) < Block.Extent.X + RobotRadius &&
            FMath::Abs(Position.Y - Block.Center.Y) < Block.Extent.Y + RobotRadius)
        {
            return false;
        }
    }
    return true;
}

void ACargaGameMode::Move(AStaticMeshActor* Robot, const FVector& Direction, float DeltaSeconds)
{
    if (Direction.IsNearlyZero()) { return; }
    const FVector Step = Direction * (260.f * DeltaSeconds);
    FVector Position = Robot->GetActorLocation();
    const FVector AlongX = Position + FVector(Step.X, 0, 0);
    if (CanStandAt(AlongX)) { Position = AlongX; }
    const FVector AlongY = Position + FVector(0, Step.Y, 0);
    if (CanStandAt(AlongY)) { Position = AlongY; }
    Robot->SetActorLocationAndRotation(Position, Direction.Rotation());
}

void ACargaGameMode::ResetPuzzle()
{
    Energy = 100.f;
    GateHeight = 0.f;
    bCarrying = bDelivered = bWon = bFailed = false;
    Maintenance->SetActorLocationAndRotation(MaintenanceStart, FRotator::ZeroRotator);
    Explorer->SetActorLocationAndRotation(ExplorerStart, FRotator::ZeroRotator);
    Battery->SetActorHiddenInGame(false);
    Gate->SetActorLocation(GateStart);
}

void ACargaGameMode::ShowStatus() const
{
    if (!GEngine) { return; }
    FString Goal;
    if (!bReady) { Goal = TEXT("Falha ao carregar as malhas. Confira o Output Log do Unreal."); }
    else if (bWon) { Goal = TEXT("Os dois robos escaparam! R para reiniciar."); }
    else if (bFailed) { Goal = TEXT("A carga acabou. R para tentar novamente."); }
    else if (bDelivered) { Goal = TEXT("Saida energizada. Levem os dois robos ate a porta verde."); }
    else if (bCarrying) { Goal = TEXT("Leve a bateria de volta ao painel amarelo."); }
    else { Goal = TEXT("Amarelo: WASD e segure E junto ao painel. Azul: setas para buscar a bateria."); }

    GEngine->AddOnScreenDebugMessage(1001, .2f, FColor::White, Goal);
    if (bReady)
    {
        GEngine->AddOnScreenDebugMessage(1002, .2f, Energy < 25.f ? FColor::Red : FColor::Cyan,
            FString::Printf(TEXT("Energia compartilhada: %d%%  |  R: reiniciar"), FMath::CeilToInt(Energy)));
    }
}

void ACargaGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    ShowStatus();
    auto* Controller = GetWorld()->GetFirstPlayerController();
    if (!Controller || !bReady) { return; }
    if (Controller->GetViewTarget() != Camera.Get()) { Controller->SetViewTarget(Camera.Get()); }
    if (Controller->WasInputKeyJustPressed(EKeys::R)) { ResetPuzzle(); }
    if (bWon || bFailed) { return; }

    if (!bCarrying && !bDelivered)
    {
        const float Time = GetWorld()->GetTimeSeconds();
        Battery->SetActorLocation(BatteryStart + FVector(0, 0, 15.f + 8.f * FMath::Sin(Time * 3.f)));
        Battery->SetActorRotation(FRotator(0, Time * 45.f, 0));
    }

    const float StepTime = FMath::Min(DeltaSeconds, .05f);
    const bool bHolding = !bDelivered && Controller->IsInputKeyDown(EKeys::E) &&
        FVector::Dist2D(Maintenance->GetActorLocation(), Panel) < 120.f;
    if (!bHolding)
    {
        Move(Maintenance, Movement(*Controller, EKeys::W, EKeys::S, EKeys::A, EKeys::D), StepTime);
    }
    Move(Explorer, Movement(*Controller, EKeys::Up, EKeys::Down, EKeys::Left, EKeys::Right), StepTime);

    const FVector ExplorerPosition = Explorer->GetActorLocation();
    if (!bCarrying && !bDelivered && FVector::Dist2D(ExplorerPosition, BatteryStart) < 65.f)
    {
        bCarrying = true;
        Battery->SetActorHiddenInGame(true);
    }
    if (bCarrying && ExplorerPosition.X < -60.f && FVector::Dist2D(ExplorerPosition, Panel) < 110.f)
    {
        bCarrying = false;
        bDelivered = true;
        Energy = 100.f;
    }
    if (bHolding && !bDelivered)
    {
        Energy = FMath::Max(0.f, Energy - 9.f * StepTime);
        bFailed = Energy <= 0.f;
    }

    float TargetHeight = (bHolding || bDelivered) && !bFailed ? GateTravel : 0.f;
    const auto InsideGate = [this](const FVector& Position)
    {
        return FMath::Abs(Position.X - GateStart.X) < 56.f &&
               FMath::Abs(Position.Y - GateStart.Y) < 165.f;
    };
    if (TargetHeight == 0.f && !bFailed && GateHeight >= 155.f &&
        (InsideGate(ExplorerPosition) || InsideGate(Maintenance->GetActorLocation())))
    {
        TargetHeight = 155.f;
    }
    GateHeight = FMath::FInterpConstantTo(GateHeight, TargetHeight, StepTime, 300.f);
    Gate->SetActorLocation(GateStart + FVector(0, 0, GateHeight));
    bWon = bDelivered && FVector::Dist2D(ExplorerPosition, Exit) < 95.f &&
        FVector::Dist2D(Maintenance->GetActorLocation(), Exit) < 95.f;
}
