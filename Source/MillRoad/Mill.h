#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Animation/AnimInstance.h"
#include "Mill.generated.h"

UCLASS(Transient)
class UMillMotion : public UAnimInstance {
 GENERATED_BODY()
public:
 FAnimInstanceProxy* CreateAnimInstanceProxy() override;
 void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
 void ApplyPose(TArray<FTransform>&& Bones);
};
struct FRoadGame;
class ACameraActor;
UCLASS()
class AMillWalker : public ACharacter {
 GENERATED_BODY()
public:
 AMillWalker();
};
UCLASS()
class AMillMode : public AGameModeBase {
 GENERATED_BODY()
public:
 AMillMode();
 void BeginPlay() override;
 void Tick(float Delta) override;
 void EndPlay(const EEndPlayReason::Type Reason) override;
 void RaiseValley();
 TSharedPtr<struct FMeadow> MeadowLayer;
 void GrowMeadow(const FVector& Feet);
 void TuneWorld(int Range,int Grass,int Sea,int Mist,int Shadow);
 UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> WavePaint;
 // The entire valley shares one instance per painted surface, including
 // streamed foliage and skinned outfits. Never allocate one per actor.
 UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> CopperSurfaces;
 float CopperLevel=0;
 void SetCopperLight(float Amount);
 UPROPERTY() TArray<TObjectPtr<UPrimitiveComponent>> LandscapeParts;
 TArray<int32> LandscapeGroups;
 UPROPERTY() TObjectPtr<USceneComponent> Sails;
 UPROPERTY() TObjectPtr<USceneComponent> Wheel;
 UPROPERTY() TObjectPtr<class UTextureRenderTarget2D> Mirror;
 UPROPERTY() TObjectPtr<class USceneCaptureComponent2D> MirrorCamera;
 UPROPERTY() TObjectPtr<class UTexture2D> WorldMap;
 UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Reflection;
 UPROPERTY() TObjectPtr<class UExponentialHeightFogComponent> MistLayer;
 UPROPERTY() TObjectPtr<class UDirectionalLightComponent> Daylight;
 UPROPERTY() TObjectPtr<USceneComponent> Horizon;
 UPROPERTY() TObjectPtr<USceneComponent> Tide;
 UPROPERTY() TObjectPtr<class UTexture2D> FrameArt;
 UPROPERTY() TArray<TObjectPtr<USceneComponent>> Glints;
 UPROPERTY() TObjectPtr<ACameraActor> Eye;
 UPROPERTY() TMap<int32,TObjectPtr<UStaticMesh>> Parts;
 UPROPERTY() TObjectPtr<class UTexture2D> Art;
 UPROPERTY() TObjectPtr<UTexture2D> ArmorArt;
 UPROPERTY() TObjectPtr<UTexture2D> LookArt;
 UPROPERTY() TObjectPtr<UTexture2D> TradeArt;
 UPROPERTY() TObjectPtr<UTexture2D> BranchArtbook;
 UPROPERTY() TArray<TObjectPtr<UTexture2D>> SkillBooks;
 UPROPERTY() TObjectPtr<UTexture2D> StaffIcon;
 UPROPERTY() TObjectPtr<UTexture2D> AshIcon;
 FString Error;
 TSharedPtr<FRoadGame> Run;
};
UCLASS()
class AMillHUD : public AHUD {
 GENERATED_BODY()
public:
 void DrawHUD() override;
 void DrawVesselLight(const FRoadGame& Game,float Scale,float Center,float Height,float Offset);
 UPROPERTY(Transient) TObjectPtr<UTexture2D> VesselAtlas;
 float LastVesselTime=-1,LastHealth=-1,LastMana=-1;
 UCanvas* Surface() const {return Canvas.Get();}
};
UCLASS()
class AMillController : public APlayerController {
 GENERATED_BODY()
public:
 bool InputKey(const FInputKeyEventArgs& Params) override;
 void FlushPressedKeys() override;
};
