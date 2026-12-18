#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Camera/CameraActor.h"
#include "ArenaMode.generated.h"

UCLASS()
class BBAEBIUS_API AArenaMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AArenaMode();
};

// Move the film gate with the shoulder boom. Body, aim and mouse yaw
// remain unchanged, including when an opponent crosses the camera axis.
UCLASS()
class BBAEBIUS_API AArenaView : public ACameraActor
{
    GENERATED_BODY()
public:
    FVector2D GateOffset=FVector2D::ZeroVector;
    virtual void CalcCamera(float DeltaTime,FMinimalViewInfo& Out) override;
};

struct FArenaRuntime;
UCLASS()
class BBAEBIUS_API AArenaHUD : public AHUD
{
    GENERATED_BODY()
public:
    AArenaHUD();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void DrawHUD() override;
private:
    void OpenPrologue();
    void ClosePrologue();
    bool TickPrologue(float DeltaSeconds);
    void TitleCursor(bool Visible);
    UFUNCTION() void PrologueEnded();
    UPROPERTY(Transient) TObjectPtr<class UMediaPlayer> StoryPlayer;
    UPROPERTY(Transient) TObjectPtr<class UMediaTexture> StoryTexture;
    UPROPERTY(Transient) TObjectPtr<class UMediaSoundComponent> StoryAudio;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> Pigments;
    UPROPERTY(Transient) TObjectPtr<class UFont> BookCanvasFont;
    FArenaRuntime* Runtime = nullptr;
    UPROPERTY() TObjectPtr<AArenaView> ViewCamera;
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Geometry;
    UPROPERTY() TObjectPtr<class USoundWaveProcedural> CrowdSound;
};
