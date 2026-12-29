#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "ShinoSkin.h"
#include "ArcGame.generated.h"

class UProceduralMeshComponent;
struct FArcVertex {
 FVector P,N;
 FLinearColor Tint;
 int32 Bone;
};
struct FArcTarget {
 FVector Position;
 float HP=320,Flash=0,Respawn=0;
 FVector Home{},Aim{},Velocity{};
 float Delay=0,Wind=0,Shock=0,Stun=0;
 bool Ranged=false;
 float Radius() const {return Ranged?146.f:116.f;}
 float Charge() const {return Ranged?1.18f:.87f;}
};
struct FArcWave { FVector Point,Dir; int32 Type,Mask=0; float Life=.85f; };
struct FArcHit { FVector Point; float Time; int32 Damage; };
UCLASS()
class AArcGame : public AGameModeBase {
 GENERATED_BODY()
public:
 AArcGame();
};
UCLASS()
class AArcPlayer : public APawn {
 GENERATED_BODY()
public:
 AArcPlayer();
 void BeginPlay() override;
 void Tick(float Dt) override;
 void CalcCamera(float Dt,FMinimalViewInfo& View) override;
 TArray<FArcTarget> Targets;
 TArray<FArcHit> Hits;
 float SkillCD=0,DashCD=0,ChainTTL=0,Age=0,ActionTime=0,Lock=0;
 int32 Action=0,Chain=0;
 float Health=300,Energy=50,WaveCD=0,GuardCD=0,Guard=0,Hurt=0,Immune=0,Reward=0,Burst=0;
 int32 Weapon=0,Kills=0,Skill=0,Notice=0;
 bool Ready=false,Engaged=false;
 bool bAnime=false;
private:
 FShinoSkin Avatar;
 TArray<int32> BladeIndices,BodyIndices;
 TArray<FArcWave> Waves;
 FVector Recoil{},Origin{};
 int32 NextWeapon=-1,Pulses=0,Buffered=0;
 float BufferTime=0,StepSize=0;
 void Deal(int32 Index,int32 Damage,float Push,bool Stagger=false);
 void Combat(float Dt);
 void Equip(int32 Id);
 UPROPERTY() TObjectPtr<UMaterialInterface> Silk;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> Model;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> WorldMesh;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> Effects;
 UPROPERTY() TObjectPtr<UMaterialInterface> Ink;
 TArray<FArcVertex> Source;
 TArray<int32> Indices;
 TArray<TArray<FTransform>> Clips;
 TArray<FTransform> Pose,Previous;
 struct FBladeSample { FVector Hilt,Tip; float Time; };
 TArray<FBladeSample> Ribbon;
 FVector Travel=FVector::ZeroVector, ViewAnchor=FVector::ZeroVector;
 FVector ClothOffset[3]{},ClothSpeed[3]{},ClothTarget[3]{};
 bool ClothReady=false;
 float SwingYaw=0, StrideYaw=0, BlendDuration=.12f, MotionClock=0, FovPush=0, PendingSkill=0, PendingCut=0;
 TArray<FVector> Verts,Normals;
 TArray<FLinearColor> Tints;
 TArray<FVector2D> UV;
 int32 Bones=0,Marked=0,TestFrame=0;
 float Yaw=0,Look=0,Pitch=-11,Zoom=395,Blend=0,Freeze=0,Kick=0;
 bool Follow=false,Queued=false,Testing=false;
 FVector Heading=FVector::ForwardVector,MoveInput=FVector::ZeroVector;
 int32 Focus=-1;
 int32 LastTake=-1, Locomotion=1;
 void ResetStage();
 void MakeWorld();
 bool LoadModel();
 void Animate(float Dt);
 void DrawFX();
 void StartMove(int32 Id);
 void Strike();
 int32 Nearest(float Range) const;
};
UCLASS()
class AArcHUD : public AHUD {
 GENERATED_BODY()
public:
 void DrawHUD() override;
private:
 UPROPERTY() TObjectPtr<UTexture2D> GlyphSheet;
 TMap<int32,FVector2D> Glyphs;
 void InitFont();
};
