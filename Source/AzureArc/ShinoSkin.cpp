#include "ShinoSkin.h"
#include "ProceduralMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"

bool FShinoSkin::Load(){
 TArray<uint8> data;
 if(!FFileHelper::LoadFileToArray(data,*(FPaths::ProjectContentDir()/TEXT("ArcData/Shino.skin"))))return false;
 FMemoryReader rd(data);
 int32 magic=0,b=0,n=0,m=0;
 rd<<magic<<b<<n<<m<<Hips<<Head<<Sword<<RFoot<<LFoot;
 if(magic!=1205||b!=159||n<=0||n>120000||m<=0||m>600000||m%3)return false;
 auto vector=[&](){float a[3]={};rd.Serialize(a,sizeof a);return FVector(a[0],a[1],a[2]);};
 for(int i=0;i<b;i++){
  Joint item{};rd<<item.Parent<<item.Flags;item.Pivot=vector();
  if(item.Parent>=i||item.Parent< -1)return false;
  Bind.Add(item);
 }
 for(int j:{Hips,Head,Sword,RFoot,LFoot})if(!Bind.IsValidIndex(j))return false;
 int weighted=0;
 for(int i=0;i<n;i++){
  Point p{};p.P=vector();p.N=vector();p.Blink=vector();p.Focus=vector();
  float u=0,v=0;rd<<u<<v;UV.Add(FVector2D(u,v));
  FVector tint=vector();p.Tint=FLinearColor(tint.X,tint.Y,tint.Z);
  rd.Serialize(p.Weights,sizeof p.Weights);rd.Serialize(p.Id,sizeof p.Id);rd<<p.Slot;
  float sum=0;
  for(int j=0;j<4;j++){
   if(!Bind.IsValidIndex(p.Id[j])||p.Weights[j]<0)return false;
   sum+=p.Weights[j];
  }
  if(!FMath::IsNearlyEqual(sum,1.f,.001f))return false;
  if(p.Weights[1]>0)weighted++;
  Points.Add(p);
 }
 Tri.SetNum(m);rd.Serialize(Tri.GetData(),m*4);
 for(int j:Tri)if(!Points.IsValidIndex(j))return false;
 Takes.SetNum(18);
 for(auto& take:Takes){
  int32 len=0;rd<<len;if(len<2||len>900)return false;
  take.SetNum(len);
  for(auto& frame:take){
   frame.Offset=vector();rd<<frame.Blink<<frame.Focus;
   frame.Rotation.SetNum(b);
   for(auto& rot:frame.Rotation){
    float r[4]={};rd.Serialize(r,sizeof r);
    rot=FQuat(r[0],r[1],r[2],r[3]).GetNormalized();
   }
  }
 }
 if(rd.IsError()||!rd.AtEnd())return false;
 Current.Init(FTransform::Identity,b);Previous=Current;
 Colors.SetNum(n);Out.SetNum(n);Normals.SetNum(n);
 UE_LOG(LogTemp,Display,TEXT("SHINO: %d vertices, %d weighted, %d triangles, %d joints, 18 clips"),n,weighted,m/3,b);
 Loaded=true;return true;
}

void FShinoSkin::Evaluate(UProceduralMeshComponent* mesh,int32 id,float t,float mix,float stride,float time,float yaw,float hurt){
 const auto& take=Takes[id];
 float at=FMath::Clamp(t,0.f,1.f)*(take.Num()-1);
 int j=FMath::Min(int(at),take.Num()-2);float u=at-j;
 const Key& a=take[j];const Key& b=take[j+1];
 // Add the chest recoil in model space. Keep the running legs and weapon aim intact.
 const auto& impact=Takes[17];
 const float ht=FMath::Clamp((.39f-hurt)/.36f,0.f,1.f)*(impact.Num()-1);
 const int hi=FMath::Min(int(ht),impact.Num()-2);
 const float force=FMath::SmoothStep(0.f,.057f,.43f-hurt)*FMath::SmoothStep(0.f,.14f,hurt)*(id==0||id==1||id>=14?.92f:.33f);
 for(int i=0;i<Bind.Num();i++){
  auto& bone=Bind[i];
  FQuat q=FQuat::Slerp(a.Rotation[i],b.Rotation[i],u);
  if(force>0&&i>Hips&&!(bone.Flags&2)){
   FQuat recoil=FQuat::Slerp(impact[hi].Rotation[i],impact[hi+1].Rotation[i],ht-hi)*impact.Last().Rotation[i].Inverse();
   q=FQuat::Slerp(FQuat::Identity,recoil,force)*q;
  }
  if((id==1||(id>=14&&id<=16))&&(bone.Flags&2))q=FQuat(FVector::UpVector,FMath::DegreesToRadians(stride))*q;
  FVector anchor=bone.Parent<0?bone.Pivot:Current[bone.Parent].TransformPosition(bone.Pivot);
  if(i==Hips)anchor+=FMath::Lerp(a.Offset,b.Offset,u);
  if(mix>0){
   q=FQuat::Slerp(q,Previous[i].GetRotation(),mix);
   if(i==Hips)anchor=FMath::Lerp(anchor,Previous[i].TransformPosition(bone.Pivot),mix);
  }
  Current[i]=FTransform(q,anchor-q.RotateVector(bone.Pivot));
 }
 const float blink=FMath::Lerp(a.Blink,b.Blink,u),focus=FMath::Lerp(a.Focus,b.Focus,u);
 const FVector sun=FRotator(0,-yaw,0).RotateVector(FVector(-.48,-.5,.72));
 // Follow actual player motion as well as the keyed VRM strand rotations.
 const auto model=mesh->GetComponentTransform();
 const FVector tip=model.TransformPosition(Current[Head].TransformPosition(Bind[Head].Pivot+FVector(-13,0,-35)));
 float dt=time-LastTime;
 if(dt<0||dt>.15f||(tip-LastTip).Size()>150){
  HairSpeed=HairLag=FVector::ZeroVector;
 }else if(dt>0){
  HairLag+=(LastTip-tip)*.36;
  int steps=FMath::CeilToInt(dt*120);
  float h=dt/steps;
  for(int k=0;k<steps;k++){
   HairSpeed+=(-HairLag*138-HairSpeed*15)*h;
   HairLag=(HairLag+HairSpeed*h).GetClampedToMaxSize(12);
  }
 }
 LastTip=tip;LastTime=time;
 const auto headQ=model.GetRotation()*Current[Head].GetRotation();
 FVector bend=headQ.UnrotateVector(HairLag);
 bend.X=FMath::Min(bend.X,1.5);bend.Z=FMath::Clamp(bend.Z,-1.,4.);
 for(int i=0;i<Points.Num();i++){
  const Point& p=Points[i];
  FVector pos=p.P+p.Blink*blink+p.Focus*focus;
  FVector point=FVector::ZeroVector,normal=FVector::ZeroVector;
  for(int k=0;k<4&&p.Weights[k]>0;k++){
   auto& bone=Current[p.Id[k]];
   point+=bone.TransformPosition(pos)*p.Weights[k];
   normal+=bone.TransformVectorNoScale(p.N)*p.Weights[k];
  }
  normal.Normalize();
  if(p.Slot>=14&&p.P.X<0){
   float flex=FMath::Clamp(float((150-p.P.Z)/37),0.f,1.f);
   point+=Current[Head].TransformVectorNoScale((bend+FVector(0,2.9*sin(time*3.7+pos.Z*.104),0))*(flex*flex));
  }
  Out[i]=point;Normals[i]=normal;
  float d=float(sun|normal);
  float lit=FMath::SmoothStep(-.17f,.05f,d);
  FLinearColor tint=p.Tint;
  if(p.Slot==7||p.Slot==9)tint*=FLinearColor(.76f+.18f*lit,.64f+.23f*lit,.64f+.24f*lit);
  else if(p.Slot<9)tint*=FLinearColor(.92f+.08f*lit,.87f+.13f*lit,.95f+.05f*lit);
  else tint*=FLinearColor(.51f+.49f*lit,.57f+.43f*lit,.73f+.27f*lit);
  if(p.Slot==15){
   float highlight=FMath::Exp(-FMath::Square(float((p.P.Z-159.5-p.P.Y*.14)/2.8)));
   tint+=FLinearColor(.043f,.049f,.097f)*highlight;
  }
  tint.A=1;Colors[i]=tint;
 }
 if(!mesh->GetProcMeshSection(1))mesh->CreateMeshSection_LinearColor(1,Out,Tri,Normals,UV,Colors,{},false,false);
 else mesh->UpdateMeshSection_LinearColor(1,Out,Normals,UV,Colors,{},false);
}
FTransform FShinoSkin::Weapon() const{
 const auto& tr=Current[Sword];
 auto q=tr.GetRotation();
 return FTransform(q,tr.TransformPosition(Bind[Sword].Pivot)-q.RotateVector(FVector(0,20,73)));
}
FTransform FShinoSkin::Boot(bool right) const{
 int k=right?RFoot:LFoot;
 const auto& tr=Current[k];auto q=tr.GetRotation();
 return FTransform(q,tr.TransformPosition(Bind[k].Pivot)-q.RotateVector(FVector(0,right?9:-9,11)));
}
