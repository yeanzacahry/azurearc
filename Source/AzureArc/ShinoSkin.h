#pragma once
#include "CoreMinimal.h"

class UProceduralMeshComponent;
// VRM mesh and weighted skin. The bind hierarchy is baked from Art/Shino.blend.
struct FShinoSkin {
 struct Joint { int32 Parent,Flags; FVector Pivot; };
 struct Point {
  FVector P,N,Blink,Focus;
  FLinearColor Tint;
  float Weights[4];
  int32 Id[4],Slot;
 };
 struct Key { FVector Offset; float Blink,Focus; TArray<FQuat> Rotation; };
 TArray<Joint> Bind;
 TArray<Point> Points;
 TArray<int32> Tri;
 TArray<FVector2D> UV;
 TArray<TArray<Key>> Takes;
 TArray<FTransform> Current,Previous;
 TArray<FVector> Out,Normals;
 TArray<FLinearColor> Colors;
 FVector HairLag=FVector::ZeroVector,HairSpeed=FVector::ZeroVector,LastTip=FVector::ZeroVector;
 float LastTime=-1;
 int32 Hips=0,Head=0,Sword=0,RFoot=0,LFoot=0;
 bool Loaded=false;
 bool Load();
 void Evaluate(UProceduralMeshComponent* Mesh,int32 Id,float T,float Mix,float Stride,float Time,float Yaw,float Hurt);
 FTransform Weapon() const;
 FTransform Boot(bool Right) const;
};
