#include "ArcGame.h"
#include "Engine/Texture2D.h"
#include "Components/AudioComponent.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Engine.h"
#include "Engine/Canvas.h"
#include "Engine/GameViewportClient.h"
#include "Materials/MaterialInterface.h"
#include "Serialization/MemoryReader.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/ConstructorHelpers.h"
#include "UnrealClient.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"
#include "Camera/CameraTypes.h"

namespace Tide {
using V=FVector;
using C=FLinearColor;
const V Z(0,0,1);
const C Blue(.04f,.83f,1),Mint(.21f,1,.81f),Gold(1,.54f,.16f),Ruby(1,.096f,.15f),Pale(.81f,.96f,1);
constexpr float Tau=2.f*PI;
float Sat(float v){return FMath::Clamp(v,0.f,1.f);}
float Ease(float v){v=Sat(v);return v*v*(3-2*v);}
V Dir(float a){return V(cos(a),sin(a),0);}
V Facing(float a){return Dir(FMath::DegreesToRadians(a));}
struct Batch {
 TArray<V> P;
 TArray<int32> Tri;
 TArray<C> Col;
 TArray<FVector2D> Tex;
 void Pt(V p,C c){
  const float peak=FMath::Max(1.f,FMath::Max3(c.R,c.G,c.B));
  P.Add(p);Col.Add(C(c.R/peak,c.G/peak,c.B/peak));Tex.Add(FVector2D(peak,0));
 }
 void Quad(V a,V b,V c,V d,C tint,C top){
  int n=P.Num();Pt(a,tint);Pt(b,tint);Pt(c,top);Pt(d,top);
  Tri.Append({n,n+1,n+2,n,n+2,n+3});
 }
 void Rod(V a,V b,float r,float s,C c,C d,int count=6,float phase=0){
  V v=(b-a).GetSafeNormal();
  V x=FMath::Abs(v.Z)>.98f?V(1,0,0):(v^Z).GetSafeNormal(),y=v^x;
  auto cross=[&](int i){float h=phase+i*Tau/count;return x*cos(h)+y*sin(h);};
  for(int i=0;i<count;i++){
   V j=cross(i),k=cross(i+1);
   float f=.82f+.18f*cosf(phase+(i+.5f)*Tau/count);
   Quad(a+j*r,a+k*r,b+k*s,b+j*s,c*f,d*f);
  }
 }
 void Arc(V p,float r,float width,C c,float a=0,float b=Tau,int count=80,V x=V(1,0,0),V y=V(0,1,0)){
  auto point=[&](int i){float t=a+(b-a)*i/count;return x*cos(t)+y*sin(t);};
  for(int i=0;i<count;i++){
   V j=point(i),k=point(i+1);
   Quad(p+j*r,p+k*r,p+k*(r+width),p+j*(r+width),c,c);
  }
 }
 void Gem(V p,float r,float h,C c,float a=0){
  Rod(p-Z*h,p,0,r,c*.25f,c,5,a);Rod(p,p+Z*h,r,0,c,c*1.8f,5,a);
 }
 void Submit(UProceduralMeshComponent* mesh){
  mesh->CreateMeshSection_LinearColor(0,P,Tri,{},Tex,Col,{},false,false);
 }
};
void Tone(UObject* context,int id){
 // Shaped noise and descending transient, no sound files.
 auto* wave=NewObject<USoundWaveProcedural>();
 const int hz=24000;const float len=id==6?.52f:(id==7?.17f:.29f);
 wave->SetSampleRate(hz);wave->NumChannels=1;wave->Duration=len;
 TArray<int16> pcm;FRandomStream rng(id*17);
 float low=0;
 for(int i=0;i<int(len*hz);i++){
  float t=float(i)/hz,u=t/len;
  low=FMath::Lerp(low,rng.FRandRange(-1.f,1.f),.04f+.13f*sinf(PI*u));
  float env=id==7?expf(-6*u):sinf(PI*powf(u,.68f))*(1-u);
  float body=id==7?.45f*sinf(Tau*(158-60*u)*t):.08f*sinf(Tau*(120-65*u)*t);
  pcm.Add(int16(22000*env*(low+body)));
 }
 wave->QueueAudio(reinterpret_cast<uint8*>(pcm.GetData()),pcm.Num()*2);
 if(auto* player=UGameplayStatics::SpawnSound2D(context,wave,.75f))player->FadeOut(len+.03f,0);
}
// Duration, first damage time, active end, damage, step distance, reach, half-cone cosine.
struct Arm {float Rate,Power,Extra,Cone,Length,Speed,Width;int WaveDamage;};
const Arm Arms[]={{1.13f,1.f,0,0,104,1190,105,98},{.78f,1.56f,26,-.25f,131,860,146,124},{1.f,1.11f,78,.32f,166,1540,70,112}};
const C Edge[]={Blue,C(1,.24f,.047f),Mint};
struct Move {float Length,First,Last;int Damage;float Step,Reach,Dot;};
const Move Moves[]={{2.5f},{.56667f},{.43f,.425f,.57f,32,49,178,.08f},{.47f,.415f,.59f,46,54,188,-.12f},
 {.7f,.54f,.68f,74,64,204,-1.f},{.40f,0,0,0,260},{.8f,.405f,.59f,136,405,202,-.38f}};
}
using namespace Tide;
AArcGame::AArcGame(){DefaultPawnClass=AArcPlayer::StaticClass();HUDClass=AArcHUD::StaticClass();}
AArcPlayer::AArcPlayer(){
 PrimaryActorTick.bCanEverTick=true;
 SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Pivot")));
 Model=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Sora"));
 WorldMesh=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Terrace"));
 Effects=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Trails"));
 static ConstructorHelpers::FObjectFinder<UMaterialInterface> M(TEXT("/Game/Arc/M_Ink.M_Ink"));
 Ink=M.Object;
 static ConstructorHelpers::FObjectFinder<UMaterialInterface> Cloth(TEXT("/Game/Arc/M_Silk.M_Silk"));
 Silk=Cloth.Object;Model->SetMaterial(1,Silk);
 for(auto* m:{Model.Get(),WorldMesh.Get(),Effects.Get()}){
  m->SetupAttachment(RootComponent);m->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  m->SetCastShadow(false);m->SetMaterial(0,Ink);
  if(m!=Model)m->SetAbsolute(true,true,true);
 }
}
void AArcPlayer::MakeWorld(){
#include "Shrine.inl"
}
bool AArcPlayer::LoadModel(){
 TArray<uint8> data;
 if(!FFileHelper::LoadFileToArray(data,*(FPaths::ProjectContentDir()/TEXT("ArcData/Sora.arc"))))return false;
 FMemoryReader in(data);
 int32 magic=0,n=0,m=0,cnt=0;in<<magic<<n<<m<<Bones<<cnt;
 if(magic!=901||n<=0||n>100000||m<=0||m>600000||cnt!=18||Bones!=17)return false;
 Source.SetNum(n);Verts.SetNum(n);Normals.SetNum(n);UV.SetNum(n);Tints.SetNum(n);Pose.Init(FTransform::Identity,Bones);
 for(auto& v:Source){
  float f[10]={};in.Serialize(f,sizeof f);in<<v.Bone;
  if(!Pose.IsValidIndex(v.Bone))return false;
  v.P=V(f[0],f[1],f[2]);v.N=V(f[3],f[4],f[5]);v.Tint=C(f[6],f[7],f[8],f[9]);
 }
 Indices.SetNum(m);in.Serialize(Indices.GetData(),m*sizeof(int32));
 for(auto j:Indices)if(!Source.IsValidIndex(j))return false;
 for(int i=0;i<m;i+=3)(Source[Indices[i]].Bone==16?BladeIndices:BodyIndices).Append({Indices[i],Indices[i+1],Indices[i+2]});
 Clips.SetNum(cnt);
 for(auto& clip:Clips){
  int32 frames=0;in<<frames;if(frames<2||frames>900)return false;
  for(int j=0;j<frames*Bones;j++){
   float f[7]={};in.Serialize(f,sizeof f);
   clip.Emplace(FQuat(f[3],f[4],f[5],f[6]).GetNormalized(),V(f[0],f[1],f[2]));
  }
 }
 UE_LOG(LogTemp,Display,TEXT("Sora loaded: %d verts, %d bones, %d clips"),n,Bones,cnt);
 return !in.IsError()&&in.AtEnd();
}
void AArcPlayer::Animate(float dt){
 int take=Action==1?Locomotion:Action;
 if(!Skill&&Weapon&&Action>=2&&Action<=4)take=7+(Weapon-1)*3+Action-2;
 const bool ward=Guard>0&&Action==0;
 if(ward)take=13;
 if(LastTake!=take&&LastTake>=0&&(LastTake==13||take==13||((LastTake>=14||LastTake==1)&&(take>=14||take==1)))){
  if(Testing)UE_LOG(LogTemp,Display,TEXT("Arc gait %d to %d"),LastTake,take);
  Previous=Pose;if(bAnime)Avatar.Previous=Avatar.Current;
  BlendDuration=ward?.065f:take>=14?.105f:.13f;Blend=1;
 }
 LastTake=take;
 const float phase=ward?Sat(1-Guard*2):Sat(ActionTime/Moves[Action].Length);
 const auto& clip=Clips[take];int last=clip.Num()/Bones-1;
 float t=phase*last;int j=FMath::Min(int(t),last-1);
 // Rebuild child attachment points after interpolation. Directly interpolating
 // skin matrices makes a blade or an ankle detach when the rotation is large.
 static const V pivot[]={
  {0,0,94},{0,0,100},{-6,10,97},{0,9,91},{0,9,49},{0,9,9},{0,19,130},{0,20,102},
  {-6,-10,97},{0,-9,91},{0,-9,49},{0,-9,9},{0,-19,130},{0,-20,102},{0,0,142},{-10,0,137},{0,20,73}
 };
 static const int parent[]={-1,0,0,0,3,4,1,6,0,0,9,10,1,12,1,1,7};
 Blend=FMath::Max(0.f,Blend-dt/BlendDuration);
 const float outgoing=Ease(Blend);
 for(int i=0;i<Bones;i++){
  const auto& from=clip[j*Bones+i];const auto& to=clip[(j+1)*Bones+i];
  FQuat q=FQuat::Slerp(from.GetRotation(),to.GetRotation(),t-j);
  V anchor=i?Pose[parent[i]].TransformPosition(pivot[i]):FMath::Lerp(from.TransformPosition(pivot[i]),to.TransformPosition(pivot[i]),t-j);
  if(!bAnime&&Hurt>0&&(i==1||i==6||i==7||i>=12)){
   const auto& reaction=Clips[17];const int frames=reaction.Num()/Bones;
   const float at=Sat((.39f-Hurt)/.36f)*(frames-1);int k=FMath::Min(int(at),frames-2);
   const float force=Ease((.43f-Hurt)/.057f)*Ease(Hurt/.14f)*(Action<2?.92f:.33f);
   FQuat delta=FQuat::Slerp(reaction[k*Bones+i].GetRotation(),reaction[(k+1)*Bones+i].GetRotation(),at-k)*reaction[(frames-1)*Bones+i].GetRotation().Inverse();
   q=FQuat::Slerp(FQuat::Identity,delta,force)*q;
  }
  if(Action==1&&((i>=3&&i<=5)||(i>=9&&i<=11)))q=FQuat(Z,FMath::DegreesToRadians(StrideYaw))*q;
  if(outgoing>0){
   q=FQuat::Slerp(q,Previous[i].GetRotation(),outgoing);
   if(i==0)anchor=FMath::Lerp(anchor,Previous[i].TransformPosition(pivot[i]),outgoing);
  }
  Pose[i]=FTransform(q,anchor-q.RotateVector(pivot[i]));
 }
 MotionClock+=dt;
 const float progress=ActionTime/Moves[Action].Length;
 if(bAnime){
  Avatar.Evaluate(Model,take,phase,outgoing,StrideYaw,Age,Yaw,Hurt);
  Pose[16]=Avatar.Weapon();
 }
 if(Weapon){
  // Keep the long weapon clear of the ground when lowering the wrist.
  auto& blade=Pose[16];
  const V grip(0,20,73),at=blade.TransformPosition(grip);
  V front=blade.GetUnitAxis(EAxis::X);
  const float limit=FMath::Clamp(float((at.Z-(Weapon==1?17:8))/Arms[Weapon].Length),0.f,1.f);
  if(front.Z < -limit){
   V raised=front.GetSafeNormal2D()*sqrtf(1-limit*limit)-Z*limit;
   FQuat q=FQuat::FindBetweenNormals(front,raised)*blade.GetRotation();
   blade=FTransform(q,at-q.RotateVector(grip));
  }
 }
 const float endAt=Action==4?.69f:Action==6?.54f:.61f;
 if((Action==2||Action==3||Action==4||Action==6)&&progress>=(Action==6?.29f:.21f)&&progress<=endAt){
  const auto sword=Pose[16]*GetActorTransform();
  Ribbon.Add({sword.TransformPosition(V(22,20,74)),sword.TransformPosition(V(Arms[Weapon].Length,20,Weapon?73:79)),MotionClock});
 }
 const float lifetime=Action==4?.186f:.155f;
 Ribbon.RemoveAll([this,lifetime](const FBladeSample& s){return MotionClock-s.Time>lifetime;});
 // Spring follow-through at three cloth tips. Apply a continuous bend from the
 // attachment point, not a rigid lag on the entire garment.
 static const int clothBone[]={2,8,15};
 static const V restTip[]={{-21,22,35},{-21,-22,49},{-36,0,98}};
 const auto actor=GetActorTransform();
 for(int k=0;k<3;k++){
  V target=actor.TransformPosition(Pose[clothBone[k]].TransformPosition(restTip[k]));
  if(ClothReady){
   V delta=(ClothTarget[k]-target).GetClampedToMaxSize(18);
   ClothOffset[k]+=delta*(k==2?.58f:.39f);
   int steps=FMath::Max(1,FMath::CeilToInt(dt*120));
   float h=dt/steps;
   for(int s=0;s<steps;s++){
    ClothSpeed[k]+=(-ClothOffset[k]*235-ClothSpeed[k]*20)*h;
    ClothOffset[k]=(ClothOffset[k]+ClothSpeed[k]*h).GetClampedToMaxSize(k==2?21:16);
   }
  }else{ClothOffset[k]=V::ZeroVector;ClothSpeed[k]=V::ZeroVector;}
  ClothTarget[k]=target;
 }
 ClothReady=true;
 const V light=FRotator(0,-Yaw,0).RotateVector(V(-.52f,-.42f,.74f));
 for(int i=0;i<Source.Num();i++){
  const auto& v=Source[i];const auto& tr=Pose[v.Bone];
  V normal=tr.TransformVectorNoScale(v.N);Verts[i]=tr.TransformPosition(v.P);Normals[i]=normal;
  int k=v.Bone==2?0:v.Bone==8?1:v.Bone==15?2:-1;
  if(k>=0){
   float flex=Sat((pivot[v.Bone].Z-v.P.Z)/(pivot[v.Bone].Z-restTip[k].Z));
   float wave=sinf(MotionClock*6.5f-4.8f*flex+k*2+v.P.Y*.043f);
   V drift=actor.InverseTransformVectorNoScale(ClothOffset[k]);
   V breeze=tr.TransformVectorNoScale(V(-1.6f*wave,3.6f*wave,1.8f*wave));
   V push=drift+breeze;
   V out=(Verts[i]-tr.TransformPosition(pivot[v.Bone])).GetSafeNormal();
   V bend=(push-out*(out|push))*(flex*flex);
   Verts[i]+=bend-out*(bend.SizeSquared()/110.);
  }else if(v.Bone==14&&v.P.X< -3&&v.P.Z<156){
   // Only the locks behind the ears.
   float flex=Sat((156-v.P.Z)/19)*Sat((-v.P.X-3)/9);
   Verts[i]+=flex*flex*actor.InverseTransformVectorNoScale(ClothOffset[2])*.24;
  }
  float lum=normal|light;float shade=lum<-.22f?.46f:lum<.22f?.72f:.92f+.34f*lum;
  C tint=v.Tint*shade+C(.009f,.014f,.035f)*FMath::Max(0.f,-lum);
  Tints[i]=tint;UV[i]=FVector2D(v.Tint.A,0);
 }
 if(!Model->GetProcMeshSection(0)||Model->GetProcMeshSection(0)->ProcVertexBuffer.IsEmpty())Model->CreateMeshSection_LinearColor(0,Verts,bAnime?BladeIndices:(Weapon?BodyIndices:Indices),Normals,UV,Tints,{},false,false);
 else Model->UpdateMeshSection_LinearColor(0,Verts,Normals,UV,Tints,{},false);
 Model->SetMeshSectionVisible(0,!bAnime||!Weapon);
}

void AArcPlayer::BeginPlay(){
 Super::BeginPlay();
 Testing=FParse::Param(FCommandLine::Get(),TEXT("ArcTest"));
 Ready=LoadModel()&&Ink;
 bAnime=Silk&&Avatar.Load()&&!FParse::Param(FCommandLine::Get(),TEXT("Classic"));
 if(!Avatar.Loaded)UE_LOG(LogTemp,Warning,TEXT("Shino unavailable, using original rig"));
 if(!Ready){UE_LOG(LogTemp,Error,TEXT("Sora data or material missing"));return;}
 MakeWorld();ResetStage();Animate(0);DrawFX();
}
void AArcPlayer::ResetStage(){
 SetActorLocation(V(-240,0,0));SetActorRotation(FRotator::ZeroRotator);
 Targets={{V(-64,65,0)},{V(285,-205,0)},{V(275,269,0)}};
 for(int i=0;i<3;i++){
  auto& d=Targets[i];d.Home=d.Position;d.Delay=.94f+i*1.57f;d.Ranged=i==2;
 }
 Locomotion=1;LastTake=-1;Engaged=Testing;Health=300;Energy=50;Age=WaveCD=GuardCD=Guard=Hurt=Immune=Reward=Burst=BufferTime=0;
 Kills=Skill=Buffered=Pulses=Notice=0;NextWeapon=-1;Recoil=V::ZeroVector;Waves.Reset();
 Travel=V::ZeroVector;ViewAnchor=GetActorLocation();ClothReady=false;MotionClock=FovPush=PendingSkill=PendingCut=SwingYaw=StrideYaw=0;Ribbon.Reset();
 Action=0;ActionTime=0;Yaw=0;Look=0;Pitch=-11;Focus=-1;Follow=false;
 SkillCD=DashCD=Kick=Freeze=ChainTTL=Blend=0;Chain=0;Hits.Reset();Queued=false;
}
int32 AArcPlayer::Nearest(float range) const{
 int best=-1;
 for(int i=0;i<Targets.Num();i++){
  if(Targets[i].HP<=0)continue;
  V delta=Targets[i].Position-GetActorLocation();
  float score=delta.Size()*(1.f+.26f*(1-(Facing(Look)|delta.GetSafeNormal())));
  if(score<range){range=score;best=i;}
 }
 return best;
}
void AArcPlayer::StartMove(int32 id){
 Skill=0;
 BlendDuration=id==5?.073f:id<2?.14f:id==3?.085f:.105f;
 if(Action==2&&id==3)BlendDuration=Weapon==1?.111f:.081f;
 if(id==4)BlendDuration=Weapon==1?.135f:.099f;
 if(id>=2){Travel=V::ZeroVector;PendingCut=0;Ribbon.Reset();}
 if(id==6||id==5)PendingSkill=0;
 if(bAnime)Avatar.Previous=Avatar.Current;
 Previous=Pose;Blend=1;Action=id;ActionTime=0;Queued=false;Marked=0;
 if(id<2)return;
 StepSize=Moves[id].Step;
 if(id>=2&&id<=4){
  if(Weapon==2&&id!=3)StepSize+=id==2?21:57;
  int near=Follow?Focus:Nearest(340);
  if(Targets.IsValidIndex(near))StepSize=FMath::Min(StepSize,FMath::Max(0.f,float((Targets[near].Position-GetActorLocation()).Size())-(Weapon==2?153.f:101.f)));
 }
 if(id==5){
  Heading=MoveInput.IsNearlyZero()?-Facing(Look):MoveInput;DashCD=.78f;
 }else{
  int pick=Follow?Focus:Nearest(id==6?710:310+Arms[Weapon].Extra);
  Heading=Targets.IsValidIndex(pick)?(Targets[pick].Position-GetActorLocation()).GetSafeNormal():Facing(Look);
  if(Heading.IsNearlyZero())Heading=Facing(Look);
  if(id==6){
   SkillCD=3.8f;
   if(Targets.IsValidIndex(pick))StepSize=FMath::Clamp(float((Targets[pick].Position-GetActorLocation()).Size())-108.f,0.f,480.f);
  }
 }
 SwingYaw=(id==5&&(MoveInput.IsNearlyZero()||Follow))?Look:Heading.Rotation().Yaw;
 if(!Testing)Tone(this,id);
 UE_LOG(LogTemp,Display,TEXT("Arc move %d"),id);
}
void AArcPlayer::Equip(int32 id){
 NextWeapon=-1;
 if(Weapon==id)return;
 Weapon=id;Model->ClearMeshSection(0);Ribbon.Reset();
 UE_LOG(LogTemp,Display,TEXT("Arc weapon %d"),id+1);
}
void AArcPlayer::Deal(int32 i,int32 damage,float push,bool stagger){
 auto& d=Targets[i];
 if(d.HP<=0)return;
 d.HP=FMath::Max(0.f,d.HP-damage);d.Flash=.15f;
 d.Velocity+=(d.Position-GetActorLocation()).GetSafeNormal()*push;
 if(stagger){d.Wind=0;d.Stun=.68f;d.Delay=FMath::Max(d.Delay,.94f);}
 Hits.Add({d.Position+Z*125,Age,damage});ChainTTL=1.7f;Chain++;
 if(!Burst)Energy=FMath::Min(100.f,Energy+10);
 if(!d.HP){
  d.Respawn=4;d.Wind=d.Shock=0;Kills++;
  Health=FMath::Min(300.f,Health+18);
 }
 if(!Testing)Tone(this,7);
 UE_LOG(LogTemp,Display,TEXT("Arc hit %d damage %d hp %.0f chain %d kills %d"),i,damage,d.HP,Chain,Kills);
}
void AArcPlayer::Strike(){
 if(Skill){
  if(Marked)return;
  Marked=1;
  if(Skill==1){
   Waves.Add({GetActorLocation(),Heading,Weapon});
   UE_LOG(LogTemp,Display,TEXT("Arc projectile %d"),Weapon+1);
  }else{
   Origin=GetActorLocation();Burst=1.06f;Pulses=0;
   UE_LOG(LogTemp,Display,TEXT("Arc nova"));
  }
  return;
 }
 const auto& spec=Moves[Action];
 const auto& arm=Arms[Weapon];
 for(int i=0;i<Targets.Num();i++){
  auto& d=Targets[i];
  if(d.HP<=0||(Marked&(1<<i)))continue;
  V delta=d.Position-GetActorLocation();
  float cone=Action==4?-1.f:spec.Dot+arm.Cone;
  if(!Skill&&Action<=4&&Weapon==2)cone=Action==3?-.28f:.68f;
  if(!Skill&&Action==4&&Weapon==1)cone=.14f;
  if(delta.Size()>spec.Reach+arm.Extra||(delta.GetSafeNormal()|Heading)<cone)continue;
  Marked|=1<<i;
  Deal(i,FMath::RoundToInt(spec.Damage*arm.Power),Action==6?380:Action==4?250:97,Action==6||(Weapon==1&&Action==4));
  Kick=Action==6?1.f:.55f;Freeze=Action==6?.031f:Action==4?.024f:.010f;
 }
}
void AArcPlayer::Combat(float dt){
 const V hero=GetActorLocation();
 auto decay=[dt](float& n){n=FMath::Max(0.f,n-dt);};
 decay(WaveCD);decay(GuardCD);decay(Guard);decay(Hurt);decay(Immune);decay(Reward);
 if(Burst>0){
  decay(Burst);
  if(Pulses<3&&Burst<=1.06f-.32f*Pulses){
   Pulses++;Kick=1;
   for(int i=0;i<Targets.Num();i++)if((Targets[i].Position-Origin).Size()<455)
    Deal(i,Pulses==3?108:54,Pulses==3?530:40,true);
  }
 }
 for(auto& w:Waves){
  const auto& a=Arms[w.Type];
  V old=w.Point;w.Point+=w.Dir*a.Speed*dt;decay(w.Life);
  for(int i=0;i<Targets.Num();i++){
   if((w.Mask&(1<<i))||Targets[i].HP<=0)continue;
   if(FMath::PointDistToSegment(Targets[i].Position,old,w.Point)>a.Width)continue;
   w.Mask|=1<<i;Deal(i,a.WaveDamage,w.Type==1?490:210,w.Type==1);
  }
 }
 Waves.RemoveAll([](const FArcWave& w){return w.Life<=0;});
 for(int i=0;i<Targets.Num();i++){
  auto& d=Targets[i];
  decay(d.Flash);decay(d.Delay);decay(d.Shock);decay(d.Stun);
  if(d.HP<=0){
   decay(d.Respawn);
   if(!d.Respawn){
    d.Position=(hero-d.Home).Size()<225?-d.Home:d.Home;
    d.HP=320;d.Delay=1.6f;d.Velocity=V::ZeroVector;
    UE_LOG(LogTemp,Display,TEXT("Arc respawn %d"),i);
   }
   continue;
  }
  V dir=hero-d.Position;float dist=dir.Size();dir=dist>1?dir/dist:Dir(i);
  V desired=V::ZeroVector;
  if(d.Wind>0){
   decay(d.Wind);
   if(!d.Wind){
    d.Shock=.36f;d.Delay=d.Ranged?3.35f:2.42f;
    if((hero-d.Aim).Size()<=d.Radius()){
     if(Guard>0){
      Guard=0;Immune=.54f;Reward=1;Notice=1;Kick=.85f;
      Energy=FMath::Min(100.f,Energy+20);
      Health=FMath::Min(300.f,Health+32);
      Deal(i,145,640,true);
      UE_LOG(LogTemp,Display,TEXT("Arc riposte hp %.0f"),Health);
     }else if(Action==5&&ActionTime<=.30f){
      Energy=FMath::Min(100.f,Energy+20);Reward=.85f;Notice=2;
      UE_LOG(LogTemp,Display,TEXT("Arc evade"));
     }else if(!Immune){
      int damage=d.Ranged?42:33;
      Health=FMath::Max(0.f,Health-damage);Hurt=.43f;Immune=.85f;Kick=1;
      Recoil=dir*480;Chain=0;ChainTTL=0;
      Hits.Add({hero+Z*104,Age,-damage});
      if(!Testing)Tone(this,7);
      UE_LOG(LogTemp,Display,TEXT("Arc hurt by %d hp %.0f"),i,Health);
      if(!Health){UE_LOG(LogTemp,Display,TEXT("Arc KO"));return;}
     }
    }
   }
  }else if(!d.Stun&&!d.Shock){
   bool can=Engaged&&!d.Delay&&dist<(d.Ranged?810:198);
   for(auto& other:Targets)if(other.Wind>0&&other.Wind>.25f)can=false;
   if(can){
    d.Aim=hero;d.Wind=d.Charge();
    UE_LOG(LogTemp,Display,TEXT("Arc wind %d age %.2f"),i,Age);
   }else{
    float orbit=(i==1?-1:1)*((dist>320&&!d.Ranged)?26:66);
    desired=dir*FMath::Clamp((dist-(d.Ranged?435:150))*2.4f,-148.f,d.Ranged?135.f:185.f)+(Z^dir)*orbit;
    if(!Engaged){
     V waypoint=d.Home+Dir(Age*(i==1?-.93f:.8f)+i*2.f)*(i?111:53);
     desired=(waypoint-d.Position).GetClampedToMaxSize(74)*1.55f;
    }
    for(auto& other:Targets)if(&other!=&d&&other.HP>0){
     V gap=d.Position-other.Position;
     desired+=gap.GetSafeNormal()*FMath::Max(0.,166-gap.Size())*3;
    }
   }
  }
  d.Velocity=FMath::VInterpTo(d.Velocity,desired,dt,7);
  d.Position=(d.Position+d.Velocity*dt).GetClampedToMaxSize(915);
  if((d.Position-hero).Size()<94)d.Position=(hero-dir*94).GetClampedToMaxSize(950);
 }
}
void AArcPlayer::Tick(float dt){
 Super::Tick(dt);
 auto* pc=Cast<APlayerController>(GetController());
 if(!pc||!Ready)return;
 dt=Testing?1.f/60:FMath::Min(.05f,dt);
 auto down=[&](FKey k){return pc->IsInputKeyDown(k);};
 auto tap=[&](FKey k){return pc->WasInputKeyJustPressed(k);};
 float dx=0,dy=0;pc->GetInputMouseDelta(dx,dy);
 bool attack=tap(EKeys::LeftMouseButton)||down(EKeys::LeftMouseButton)||down(EKeys::J);
 bool dodge=tap(EKeys::LeftShift)||tap(EKeys::RightMouseButton);
 bool skill=tap(EKeys::E);
 if(tap(EKeys::R)){ResetStage();UE_LOG(LogTemp,Display,TEXT("Arc reset"));}
 if(Health>0&&tap(EKeys::V)&&Avatar.Loaded){
  bAnime=!bAnime;Model->ClearAllMeshSections();Blend=0;Ribbon.Reset();Freeze=0;
  UE_LOG(LogTemp,Display,TEXT("Active avatar %s"),bAnime?TEXT("Shino"):TEXT("Sora"));
 }
 if(tap(EKeys::Escape)&&GetWorld()->WorldType==EWorldType::Game)FPlatformMisc::RequestExit(false);
 if(tap(EKeys::Tab)){Follow=!Follow;Focus=Follow?Nearest(3000):-1;}
 if(tap(EKeys::MouseScrollUp))Zoom=FMath::Max(255.f,Zoom-25);
 if(tap(EKeys::MouseScrollDown))Zoom=FMath::Min(520.f,Zoom+25);
 if(Testing){
  ++TestFrame;
  if(TestFrame<120){dt=0;dx=dy=0;}
  auto key=[&](int start,int end,FKey k){
   if(TestFrame==start||TestFrame==end){
    bool press=TestFrame==start;
    pc->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),k,press?IE_Pressed:IE_Released,press?1.f:0.f,false,FPlatformTime::Cycles64()));
   }
  };
  bool stress=FParse::Param(FCommandLine::Get(),TEXT("ArcSurvival"));
  bool film=FParse::Param(FCommandLine::Get(),TEXT("ArcFilm"));
  bool showcase=FParse::Param(FCommandLine::Get(),TEXT("Garden"));
  const bool steps=FParse::Param(FCommandLine::Get(),TEXT("Footwork"));
  if(steps){
   key(133,135,EKeys::Tab);
   key(149,199,EKeys::D);key(240,283,EKeys::A);key(285,326,EKeys::S);
   key(334,374,EKeys::W);key(377,445,EKeys::J);key(470,473,EKeys::E);
   key(524,527,EKeys::Two);key(535,615,EKeys::J);
   key(644,646,EKeys::V);key(650,688,EKeys::D);key(689,710,EKeys::S);
   key(715,717,EKeys::V);
  }else if(showcase){
   key(145,150,EKeys::Tab);key(153,182,EKeys::D);key(212,214,EKeys::SpaceBar);
   key(243,313,EKeys::J);key(318,323,EKeys::Two);key(345,441,EKeys::J);
   key(496,500,EKeys::E);key(554,556,EKeys::Three);key(565,643,EKeys::J);
   key(675,678,EKeys::F);key(714,716,EKeys::Q);key(798,802,EKeys::LeftShift);
   key(837,886,EKeys::W);key(902,904,EKeys::V);
  }else if(!stress){
   key(237,302,EKeys::LeftMouseButton);key(310,312,EKeys::Two);
   key(330,332,EKeys::F);key(369,371,EKeys::Tab);
   key(398,400,EKeys::E);key(455,458,EKeys::Q);
   key(547,550,EKeys::Three);key(539,565,EKeys::W);key(570,633,EKeys::J);
   key(705,707,EKeys::LeftShift);key(740,742,EKeys::F);
   key(373,375,EKeys::SpaceBar);key(796,798,EKeys::E);
   key(850,852,EKeys::One);key(851,889,EKeys::J);
   key(901,902,EKeys::V);key(904,905,EKeys::Two);key(910,911,EKeys::V);
  }else{
   key(211,213,EKeys::SpaceBar);key(376,378,EKeys::LeftShift);
   key(1950,1952,EKeys::R);
  }
  if(steps&&film&&TestFrame>=120&&TestFrame<720)
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/FString::Printf(TEXT("Dev/Steps/%04d.png"),TestFrame)),false,false);
  else if(film&&!steps&&TestFrame>=120&&TestFrame<900&&(showcase||!(TestFrame%2)))
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/FString::Printf(TEXT("Dev/Film/%04d.png"),showcase?TestFrame:(TestFrame-120)/2+120)),false,false);
  else if(!film&&(TestFrame==150||TestFrame==215||TestFrame==244||TestFrame==326||TestFrame==353||TestFrame==491||TestFrame==562||TestFrame==910||TestFrame==1940))
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/FString::Printf(TEXT("Dev/Check%d.png"),TestFrame)),false,false);
  if(TestFrame==(steps?731:stress?1965:918)){
   UE_LOG(LogTemp,Display,TEXT("Arc end: move=%d target=%.0f hero=%.0f kills=%d energy=%.0f"),Action,Targets[0].HP,Health,Kills,Energy);
   FPlatformMisc::RequestExit(false);
  }
 }
 Age+=dt;ChainTTL=FMath::Max(0.f,ChainTTL-dt);if(ChainTTL==0)Chain=0;
 SkillCD=FMath::Max(0.f,SkillCD-dt);DashCD=FMath::Max(0.f,DashCD-dt);
 Kick=FMath::Max(0.f,Kick-dt*5);
 Hits.RemoveAll([&](auto& h){return Age-h.Time>.63f;});
 if(Health<=0){Kick=Hurt=0;return;}
 if(tap(EKeys::One))NextWeapon=0;
 if(tap(EKeys::Two))NextWeapon=1;
 if(tap(EKeys::Three))NextWeapon=2;
 if(NextWeapon>=0&&Action<2)Equip(NextWeapon);
 if(tap(EKeys::SpaceBar)&&!GuardCD){
  Guard=.5f;GuardCD=3.2f;
  UE_LOG(LogTemp,Display,TEXT("Arc guard"));
 }
 if(tap(EKeys::F)&&!WaveCD){Buffered=1;BufferTime=.55f;}
 if(tap(EKeys::Q)&&Energy>=100&&!Burst){Buffered=2;BufferTime=.55f;}
 BufferTime=FMath::Max(0.f,BufferTime-dt);
 if(Follow&&(!Targets.IsValidIndex(Focus)||Targets[Focus].HP<=0)){
  Focus=Nearest(3000);Follow=Focus!=-1;
 }
 if(Follow){
  float wanted=(Targets[Focus].Position-GetActorLocation()).Rotation().Yaw;
  Look+=FMath::Clamp(FMath::FindDeltaAngleDegrees(Look,wanted)*(1-FMath::Exp(-dt*7.4f)),-dt*278,dt*278);
 }else Look+=dx*.18f;
 Pitch=FMath::Clamp(Pitch+dy*.15f,-40.f,3.f);
 auto f=Facing(Look);MoveInput=(f*(int(down(EKeys::W))-int(down(EKeys::S)))+(Z^f)*(int(down(EKeys::D))-int(down(EKeys::A)))).GetSafeNormal();
 if(!Engaged&&(!MoveInput.IsNearlyZero()||attack||dodge||skill||BufferTime>0||Guard||Follow)){
  Engaged=true;
  for(int i=0;i<3;i++)Targets[i].Delay=.94f+i*1.57f;
 }
 PendingCut=(tap(EKeys::LeftMouseButton)||tap(EKeys::J))?.115f:FMath::Max(0.f,PendingCut-dt);
 PendingSkill=skill&&!SkillCD?.155f:FMath::Max(0.f,PendingSkill-dt);
 if(!Skill&&Action>=2&&Action<4&&(attack||PendingCut>0)&&ActionTime>.125f)Queued=true;
 float norm=ActionTime/Moves[Action].Length;
 if(dodge&&!DashCD){Freeze=0;StartMove(5);}
 else if(BufferTime>0&&(Action<2||norm>.61f)){
  StartMove(Buffered==1?3:4);Skill=Buffered;BufferTime=PendingSkill=0;
  if(Skill==1){
   WaveCD=3.6f;StepSize=13;
   int pick=Follow?Focus:Nearest(1080);
   if(Targets.IsValidIndex(pick)){
    Heading=(Targets[pick].Position-GetActorLocation()).GetSafeNormal();SwingYaw=Heading.Rotation().Yaw;
   }
  }else{Energy=0;Immune=1.44f;StepSize=0;}
 }else if(PendingSkill>0&&!SkillCD&&(Action<2||norm>.50f))StartMove(6);
 else if((attack||PendingCut>0)&&(Action<2||(Action==4&&norm>.84f)||(Action==5&&norm>.70f)||(Action==6&&norm>.79f)))StartMove(2);
 if(Freeze>0){
  const float held=FMath::Min(Freeze,dt);Freeze-=held;
  dt-=held*.86f; // short impact compression, no full-frame lock
 }
 V pos=GetActorLocation();
 const V moveFrom=pos;
 if(Action<=1){
  Travel=FMath::VInterpConstantTo(Travel,MoveInput*420,dt,MoveInput.IsNearlyZero()?3550.f:3050.f);
  int32 id=Travel.SizeSquared()<100?0:1;
  if(Action!=id)StartMove(id);
  if(id){
   float headingYaw=Travel.Rotation().Yaw;
   float target=Follow?Look:headingYaw;
   Yaw+=FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw,target)*(1-FMath::Exp(-dt*17)),-dt*675,dt*675);
   float relative=FMath::FindDeltaAngleDegrees(Yaw,headingYaw);
   const float angle=FMath::Abs(relative);
   int next=1;
   if(Follow){
    if(angle>(Locomotion==16?125:136))next=16;
    else if(angle>(Locomotion==14||Locomotion==15?34:43))next=relative<0?14:15;
   }
   float basis=next==16?180.f:next==14?-90.f:next==15?90.f:0.f;
   float correction=FMath::Clamp(FMath::FindDeltaAngleDegrees(basis,relative),-43.f,43.f);
   StrideYaw=next!=Locomotion?correction:FMath::FInterpTo(StrideYaw,correction,dt,17);
   Locomotion=next;
   pos+=Travel*dt;
  }else if(Follow)Yaw+=FMath::FindDeltaAngleDegrees(Yaw,Look)*(1-FMath::Exp(-dt*12));
  if(!id)ActionTime=FMath::Fmod(ActionTime+dt,Moves[0].Length);
 }else{
  auto& m=Moves[Action];float prev=ActionTime/m.Length;
  ActionTime+=dt*((Action==5||Skill)?1.f:Arms[Weapon].Rate);float t=ActionTime/m.Length;
  Yaw+=FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw,SwingYaw)*(1.f-FMath::Exp(-dt*23)),-dt*1080,dt*1080);
  auto phase=[&](float u){
   if(Action==5)return Ease((u-.065f)/.72f);
   if(Action==6)return Ease((u-.095f)/.38f);
   if(Weapon==1&&!Skill)return Action==4?Ease((u-.21f)/.35f):Ease((u-.20f)/.25f);
   if(Weapon==2&&!Skill)return Action==4?Ease((u-.29f)/.27f):Ease((u-.19f)/.23f);
   return Action==4?Ease((u-.16f)/.44f):Ease((u-.12f)/.32f);
  };
  pos+=Heading*StepSize*(phase(t)-phase(prev));
  if(Action!=5&&t>=m.First&&prev<=m.Last){SetActorLocation(pos.GetClampedToMaxSize(920));Strike();}
  if(NextWeapon>=0&&t>.74f){StartMove(0);Equip(NextWeapon);}
  else if(Queued&&Action<4&&t>=.724f)StartMove(Action+1);
  else if(t>=1)StartMove(0);
 }
 pos+=Recoil*dt;Recoil*=FMath::Exp(-dt*9);
 for(auto& d:Targets){
  V delta=pos-d.Position;
  if(d.HP>0&&delta.Size()<97){
   if(delta.IsNearlyZero())delta=-Heading;
   pos=d.Position+delta.GetSafeNormal()*97;
  }
 }
 SetActorLocation(pos.GetClampedToMaxSize(920));
 if(Action==1){
  float cycle=Locomotion==1?240.f:Locomotion==16?194.f:168.f;
  // Sample by actual ground distance. A blocked character must not keep sprinting.
  float distance=FMath::Min(float((GetActorLocation()-moveFrom).Size2D()),float(Travel.Size2D()*dt));
  ActionTime=FMath::Fmod(ActionTime+Moves[1].Length*distance/cycle,Moves[1].Length);
  if(distance<dt*13&&dt>0&&Travel.Size()>60){Travel=V::ZeroVector;StartMove(0);}
 }
 Combat(dt);
 const V center=GetActorLocation();
 ViewAnchor=center+(ViewAnchor-center).GetClampedToMaxSize(51)*FMath::Exp(-dt*14);
 float push=Action==5?5.f:Action==6?7.f:Action==1?2.f:0.f;
 if(Action>1)push*=sinf(PI*Sat(ActionTime/Moves[Action].Length));
 FovPush=FMath::FInterpTo(FovPush,push,dt,11);
 SetActorRotation(FRotator(0,Yaw,0));Animate(dt);DrawFX();
}
void AArcPlayer::CalcCamera(float dt,FMinimalViewInfo& view){
 FRotator angle(Pitch,Look,Kick*.46f*sinf(74*Age));
 view.Rotation=angle;view.FOV=69+Kick*1.7f+FovPush;
 view.Location=ViewAnchor+Z*(98+Kick*1.2f*sin(78*Age))-angle.Vector()*Zoom+(Z^Facing(Look))*49;
}
void AArcPlayer::DrawFX(){
 Batch b;V p=GetActorLocation();
 C shade(.025f,.043f,.075f);
 // Flatten the actual posed silhouette along the setting sun, including airborne poses.
 const V duskRay(-.74,.32,0);
 const auto model=GetActorTransform();
 auto shadow=[&](const TArray<V>& pts,const TArray<int32>& indices){
  int base=b.P.Num();
  for(auto& v:pts){
   V q=model.TransformPosition(v);float height=Sat(q.Z/210);
   q+=duskRay*q.Z;q.Z=1.67;
   b.P.Add(q);b.Tex.Add(FVector2D(1,0));b.Col.Add(C(.031f,.049f,.108f)+C(.012f,.012f,.02f)*height);
  }
  for(int k:indices)b.Tri.Add(base+k);
 };
 if(bAnime)shadow(Avatar.Out,Avatar.Tri);
 if(!bAnime||!Weapon)shadow(Verts,bAnime?BladeIndices:Weapon?BodyIndices:Indices);
 for(int foot:{5,11}){
  auto tr=(bAnime?Avatar.Boot(foot==5):Pose[foot])*GetActorTransform();
  V pos=tr.TransformPosition(V(5,foot==5?9:-9,1));
  float weight=Sat(1-pos.Z/23);
  if(weight<=0)continue;
  pos.Z=1.92;V axis=tr.GetUnitAxis(EAxis::X).GetSafeNormal2D();
  b.Arc(pos,0,9+weight*6,FMath::Lerp(C(.028f,.059f,.11f),C(.011f,.019f,.041f),weight),0,Tau,28,axis,(Z^axis)*.58f);
 }
 if(Weapon){
  const auto tr=Pose[16]*GetActorTransform();
  auto pt=[&](float along,float y=0,float z=0){return tr.TransformPosition(V(along,20+y,73+z));};
  auto cast=[&](V v){v+=duskRay*v.Z;v.Z=1.78;return v;};
  V hilt=cast(pt(Weapon==1?-18:-74)),end=cast(pt(Arms[Weapon].Length)),cross=(Z^(end-hilt)).GetSafeNormal();
  V broad=FMath::Lerp(hilt,end,.8);
  V half=cross*(Weapon==1?11:3);
  b.Quad(hilt-cross*2,hilt+cross*2,broad+half,broad-half,shade,shade);
  b.Quad(broad-half,broad+half,end,end,shade,shade);
  C steel(.14f,.18f,.27f),ivory(.72f,.86f,1),rim=Edge[Weapon];
  auto shaft=[&](float a,float e,float r,float s,C color){b.Rod(pt(a),pt(e),r,s,color*.64f,color,8);};
  shaft(-18,22,2.5f,2.8f,steel);
  for(int j=-14;j<20;j+=5)shaft(j,j+1,2.95f,2.95f,Gold);
  shaft(-19,-14,4,3,rim*2);
  if(Weapon==1){
   shaft(14,23,5,9,Gold);
   for(int sign:{-1,1}){
    b.Rod(pt(16),pt(27,0,22*sign),5,1,Gold,rim*2);
    for(int face:{-1,1}){
     V root=pt(20,4*face),mid=pt(105,3*face),tip=pt(131);
     V e=pt(32,0,sign*10),k=pt(102,0,sign*15);
     b.Quad(root,mid,k,e,steel,C(.26f,.16f,.18f));
     b.Quad(mid,tip,k,k,ivory,rim);
     b.Quad(e,k,pt(103,0,sign*18),pt(30,0,sign*12),rim,rim*3);
     b.Rod(pt(29,4*face),pt(119,2*face),1.6f,0,Gold*2,rim*3);
    }
   }
  }else{
   shaft(-62,122,1.85f,2.35f,steel);
   shaft(-74,-59,0,4,Gold);shaft(-60,-52,4,2,Mint*2);
   for(int j=25;j<105;j+=18)shaft(j,j+3,2.8f,2.8f,Gold);
   shaft(106,120,3,6,Gold);shaft(119,131,5,9,ivory);shaft(131,166,9,0,Mint*2);
   for(int sign:{-1,1}){
    b.Rod(pt(112),pt(124,0,13*sign),4,3,Gold,ivory);
    b.Rod(pt(124,0,13*sign),pt(145,0,10*sign),3,0,Mint,Mint*3);
   }
  }
 }
 for(const auto& w:Waves){
  C color=Edge[w.Type];V side=Z^w.Dir;
  auto curve=[&](float x){return w.Point+side*x*Arms[w.Type].Width-w.Dir*(x*x*61)+Z*(84+41*x);};
  for(int j=-18;j<18;j++){
   float u=j/18.f,v=(j+1)/18.f;V c=curve(u),e=curve(v);
   b.Quad(c,e,e-w.Dir*(1-v*v)*36,c-w.Dir*(1-u*u)*36,Pale*4,color*.5f);
   b.Rod(c,e,3,3,color*3,Pale*3,4);
  }
 }
 if(Weapon==1&&Action==4&&!Skill){
  float u=Sat((ActionTime/Moves[4].Length-.53f)/.42f);
  if(u>0&&u<1){
   V o=p+Heading*139+Z*2;
   b.Arc(o,145*sqrtf(u),6*(1-u),Gold*2);
   for(int k=0;k<23;k++){
    V dir=Dir(k*2.4f);
    V point=o+dir*sqrtf(u)*(40+k*5)+Z*(13+4*k)*sin(PI*u);
    b.Rod(point,point+dir*(12+u*12),5*(1-u),0,Edge[1],Gold*3,4);
   }
  }
 }
 if(Guard||Reward){
  float r=Guard?69:72+(1-Reward)*97;
  C color=Guard?Gold:Mint;
  for(int j=0;j<4;j++){
   float u=j*Tau/4+Age*4;
   b.Arc(p+Z*(65+sin(u)*25),r,3,color*2,u,u+1.25f,24);
   b.Gem(p+Dir(u)*r+Z*73,4,18,color*2);
  }
 }
 if(Burst){
  for(int j=0;j<Pulses;j++){
   float t=Sat((1.06f-Burst-.32f*j)/.42f);
   if(t>=1)continue;
   V o=Origin+Z*(5+30*t);
   float r=24+431*(1-(1-t)*(1-t));C glow=(j==2?Gold:Mint)*2;
   b.Arc(o,r,12*(1-t),glow);
   b.Arc(o-Z*3,r*.91f,2,Pale*2);
   for(int k=0;k<22;k++){
    float a=k*Tau/22+2*t;
    V x=o+Dir(a)*r;
    b.Rod(x,x+Dir(a+.8f)*75+Z*(1-t)*(86+59*sin(7*a)),6*(1-t),0,glow,Pale*4,4);
   }
  }
 }
 for(int i=0;i<Targets.Num();i++){
  auto& d=Targets[i];V h=d.Position;
  if(!d.HP)continue;
  C signal=d.Ranged?C(.84f,.14f,1):Ruby;
  b.Arc(h+Z*1.2f,0,33,shade);
  b.Arc(h+Z*1.5f,39,1.6f,signal);
  float a=Age*1.7f+i,wind=d.Wind?1-d.Wind/d.Charge():0;
  float smash=Sat(d.Shock/.36f);
  V forward=(p-h).GetSafeNormal(),axis=Z^forward;
  V c=h+Z*(91+6*sin(a*2)+wind*26+smash*(d.Ranged?12:-31)-Sat(d.Stun*3)*24);
  c+=forward*smash*(d.Ranged?0:47);
  C glow=d.Flash>0?Pale*4:signal*(2+3*wind);
  b.Gem(c,22,38,glow,a);
  b.Arc(c,34,3,Gold*1.7f,a,a+4.9f,46,axis,Z);
  b.Arc(c,37,1,glow,0,Tau,48,axis,Z);
  b.Gem(c+forward*22,8,13,shade);
  b.Gem(c+forward*29,3,8,Pale*3);
  for(int j:{-1,1}){
   V shoulder=c+axis*j*(38+18*wind)+Z*(8+6*sin(3*a));
   V claw=shoulder+axis*j*17+Z*(d.Ranged?41:-32)+forward*(12+smash*26);
   b.Rod(shoulder-Z*16,shoulder+Z*18,8,15,shade,C(.31f,.29f,.44f),5);
   b.Rod(shoulder+Z*18,shoulder+Z*37+axis*j*13,15,0,shade,Gold,5);
   b.Rod(shoulder,claw,13,6,C(.18f,.18f,.32f),signal,5);
   b.Rod(claw,claw+forward*29-Z*20,7,0,signal,Pale*3,5);
   b.Gem(shoulder+forward*13,4,10,glow);
  }
  if(d.Wind||d.Shock){
   V o=d.Aim+Z*(3+i*.4f);
   float r=d.Radius();
   if(d.Wind){
    b.Arc(o,0,r,C(.21f,.025f,.046f));
    b.Arc(o+Z*.4f,r-3,4,Ruby*2);
    b.Arc(o+Z*.6f,r*wind,3.8f,Gold*3);
    for(int k=0;k<12;k++)b.Arc(o+Z*.8f,r+5,5,Ruby*2,k*Tau/12,k*Tau/12+.26f,5);
    if(d.Ranged)b.Gem(o+Z*(172+83*(1-wind)),14,44,glow);
   }else{
    b.Arc(o,r*(1-smash*.6f),7*smash,signal*3);
    if(d.Ranged)b.Rod(o,o+Z*460,16*smash,4*smash,Pale*4,signal*2);
    for(int j=0;j<13;j++){
     V q=o+Dir(j*Tau/13)*r*.83f;b.Gem(q,9*smash,95*smash,signal*2);
    }
   }
  }
  if(Follow&&Focus==i)b.Gem(c+Z*69,6,11,Mint*3);
 }
 if(Action>=2){
  float t=Sat(ActionTime/Moves[Action].Length);
  V side=Z^Heading;
  // World-space blade ribbon. Interpolate the points in time, taper both
  // ends, and keep the highlight attached to the moving tip.
  if(Weapon==2&&!Skill&&(Action==2||Action==4)){
   float extension=Sat(1-FMath::Abs(t-Moves[Action].First)/.22f);
   auto lance=Pose[16]*GetActorTransform();
   V point=lance.TransformPosition(V(166,20,73));
   V shaft=lance.GetUnitAxis(EAxis::X),lateral=(Z^shaft).GetSafeNormal(),up=shaft^lateral;
   if(extension>.03f){
    for(int k=0;k<3;k++){
     float r=6+(1-extension)*21+k*5;
     b.Arc(point-shaft*(k*39),r,extension*2.6f,Mint*3,t*12+k,t*12+k+5,36,lateral,up);
    }
    b.Rod(point,point+shaft*extension*61,4*extension,0,Pale*5,Mint,7);
   }
  }else if(Action!=5&&Ribbon.Num()>1){
   C col=Skill==2?Gold:Edge[Weapon];
   const float fade=1-Ease((MotionClock-Ribbon.Last().Time)/.104f);
   const int count=Ribbon.Num()-1;
   auto point=[&](int seg,float u,bool tip){
    auto at=[&](int n){const auto& key=Ribbon[FMath::Clamp(n,0,count)];return tip?key.Tip:key.Hilt;};
    V a=at(seg),d=at(seg+1);
    return FMath::CubicInterp(a,(d-at(seg-1))*.5,d,(at(seg+2)-a)*.5,double(u));
   };
   V oldEdge=Ribbon[0].Tip,oldInner=oldEdge,oldRim=oldEdge,oldFine=oldEdge;
   for(int n=0;n<=count*5;n++){
    int j=FMath::Min(n/5,count-1);
    float u=float(n-j*5)/5;
    float v=float(n)/(count*5);
    V tip=point(j,u,true),hilt=point(j,u,false);
    V unit=(tip-hilt).GetSafeNormal();
    float life=Sat(1-(MotionClock-FMath::Lerp(Ribbon[j].Time,Ribbon[j+1].Time,u))/(Action==4?.186f:.155f));
    float width=fade*FMath::Sqrt(FMath::Max(0.f,sinf(PI*v)))*life;
    V edge=tip+unit*width*3,inner=tip-unit*width*(Action==4?52:37);
    V rim=tip+unit*width*8,fine=tip+unit*width*16;
    if(n){
     b.Quad(oldInner,inner,edge,oldEdge,col*(.25f+v*.33f),col*3);
     b.Quad(oldEdge,edge,rim,oldRim,Pale*4,col*3);
     b.Quad(oldFine,fine,fine+unit*width*1.4f,oldFine+unit*width*1.4f,col*2,Pale*2);
    }
    oldInner=inner;oldEdge=edge;oldRim=rim;oldFine=fine;
   }
  }
  if(Action>=5){
   float fade=sinf(t*PI)*Sat((.74f-t)*3.8f);
   for(int j=0;j<13;j++){
    V q=p+side*(j%2?1:-1)*(18+j*2)+Z*(8+9*j);
    if(fade>.01f)b.Rod(q,q-Heading*(fade*(88+(j*41)%165)),1.7f*fade,0,Mint*4,Blue,4);
   }
   b.Arc(p+Z*2,50+90*t,3*fade,Blue*2);
  }
 }
 for(auto& h:Hits){
  float t=Sat((Age-h.Time)/.32f);if(t>=1)continue;
  for(int i=0;i<24;i++){
   V ray=(Dir(i*2.4f)+Z*cos(i*1.7f)).GetSafeNormal();
   V q=h.Point+ray*(18+sqrt(t)*(37+(17*i)%93))-Z*(55*t*t);
   b.Rod(q,q+ray*(1-t)*33,2.7f*(1-t),0,Pale*6,(i%2?Gold:Mint)*3,4);
  }
 }
 const V eye=ViewAnchor+Z*98-FRotator(Pitch,Look,0).Vector()*Zoom+(Z^Facing(Look))*49;
 for(int j=0;j<255;j++){
  float t=FMath::Fmod(j*.173f+Age*.108f,1.f);
  V q=Dir(j*2.4f)*(150+(73*j)%1340)+V(-242,166,0)*t+Z*(1-t)*570+Dir(j+Age*2.7f)*19;
  V v=Dir(Age*3+j)*2.95f,u=((Z^v)*cos(Age*4+j)+Z*sin(Age*4+j)*2.8)*.63;
  float visibility=Ease(((q-eye).Size()-65)/164);
  if(visibility<.01f)continue;
  v*=visibility;u*=visibility;
  b.Quad(q-v,q+u,q+v,q-u,C(.9f,.3f,.48f),C(1.45f,.81f,.87f));
 }
 b.Submit(Effects);
}

void AArcHUD::InitFont(){
 TArray<uint8> bytes;
 if(!FFileHelper::LoadFileToArray(bytes,*(FPaths::ProjectContentDir()/TEXT("ArcData/Glyphs.arc"))))return;
 FMemoryReader data(bytes);int32 count=0;data<<count;
 if(count<=0||count>256||bytes.Num()!=4+8*count+1024*1024)return;
 for(int i=0;i<count;i++){
  int32 cp;float advance;data<<cp<<advance;Glyphs.Add(cp,FVector2D(i,advance));
 }
 TArray64<uint8> pixels;pixels.SetNumUninitialized(4*1024*1024);
 for(int i=0;i<1024*1024;i++){
  pixels[4*i]=pixels[4*i+1]=pixels[4*i+2]=255;
  pixels[4*i+3]=bytes[4+8*count+i];
 }
 GlyphSheet=UTexture2D::CreateTransient(1024,1024,PF_B8G8R8A8,NAME_None,pixels);
 if(GlyphSheet){GlyphSheet->Filter=TF_Bilinear;GlyphSheet->UpdateResource();}
}
void AArcHUD::DrawHUD(){
 Super::DrawHUD();auto* hero=Cast<AArcPlayer>(GetOwningPawn());
 if(!hero||!Canvas)return;
 float w=Canvas->SizeX,h=Canvas->SizeY,scale=FMath::Min(w/1440,h/810);

 if(!GlyphSheet)InitFont();
 C dark(.009f,.016f,.045f,.85f),light(.82f,.94f,1),muted(.49f,.68f,.85f);
 auto label=[&](FString text,float x,float y,float size,C ink,bool center=false){
  if(!GlyphSheet){DrawText(text,ink,x,y);return;}
  float step=size*scale/52.f;
  if(center)for(TCHAR ch:text)x-=Glyphs.FindRef(ch).Y*step*.5f;
  x-=6*step;
  for(TCHAR ch:text){
   auto* g=Glyphs.Find(ch);if(!g)continue;
   int id=int(g->X);
   if(ch!=' '){
    for(int j=1;j>=0;j--){
     DrawTexture(GlyphSheet,x+j*scale,y+j*scale,step*64,step*64,(id%16)/16.f,(id/16)/16.f,
      1.f/16,1.f/16,j?C(0,0,0,.48f):ink,BLEND_Translucent);
    }
   }
   x+=step*g->Y;
  }
 };
 auto box=[&](float x,float y,float a,float d,C c){DrawRect(c,x,y,a*scale,d*scale);};
 if(!hero->Ready){label(TEXT("Sora.arc / M_Ink missing"),40,40,27,Ruby);return;}
 float margin=34*scale;
 if(hero->Hurt>0){
  C flash(1,.035f,.025f,hero->Hurt*.44f);
  box(0,0,w/scale,h/scale,flash);
 }
 TArray<FVector2D> plates;
 for(auto& d:hero->Targets){
  if(!d.HP)continue;
  FVector2D q;if(!PlayerOwner->ProjectWorldLocationToScreen(d.Position+Z*182,q))continue;
  const float shift=q.Y<181*scale?36*scale:-36*scale;
  for(int attempt=0;attempt<plates.Num();attempt++){
   bool crowded=false;
   for(auto other:plates)if(FMath::Abs(other.X-q.X)<117*scale&&FMath::Abs(other.Y-q.Y)<36*scale){crowded=true;break;}
   if(!crowded)break;
   q.Y+=shift;
  }
  plates.Add(q);
  const TCHAR* state=d.Stun?TEXT("失衡"):d.Wind?TEXT("蓄力"):d.Ranged?TEXT("雷晶"):TEXT("刃晶");
  C col=d.Wind?Gold:d.Ranged?C(.9f,.36f,1):Ruby;
  box(q.X-57*scale,q.Y-25*scale,114,33,dark);
  box(q.X-53*scale,q.Y,106*d.HP/320,5,col);
  label(FString::Printf(TEXT("%s   %.0f"),state,d.HP),q.X,q.Y-23*scale,17,d.Wind?Gold:light,true);
 }
 for(auto& hit:hero->Hits){
  FVector2D q;if(!PlayerOwner->ProjectWorldLocationToScreen(hit.Point+Z*(hero->Age-hit.Time)*120,q))continue;
  label(FString::FromInt(hit.Damage),q.X+41*scale,q.Y,hit.Damage>=74?44:35,hit.Damage<0?Ruby:hit.Damage>=74?Gold:light,true);
 }
 box(margin,margin,238,61,dark);box(margin,margin,3,61,Mint);
 label(TEXT("AZURE   /   ARC"),margin+17*scale,margin+5*scale,26,light);
 label(FString::Printf(TEXT("潮汐台    /    击破   %02d"),hero->Kills),margin+18*scale,margin+35*scale,16,Mint);
 if(hero->Chain){
  label(FString::Printf(TEXT("%02d"),hero->Chain),margin,h*.38f,64,light);
  label(TEXT("连击"),margin+87*scale,h*.38f+26*scale,20,Gold);
  box(margin,h*.38f+68*scale,124*hero->ChainTTL/1.7f,3,Gold);
 }
 auto message=[&](const TCHAR* txt,C color){
  box(w*.5f-148*scale,margin,296,38,dark);
  label(txt,w*.5f,margin+7*scale,19,color,true);
 };
 if(!hero->Engaged)message(TEXT("移动或出招开始战斗"),light);
 else if(hero->Reward)message(hero->Notice==1?TEXT("格反成功"):TEXT("极限闪避"),Gold);
 else for(auto& d:hero->Targets)if(d.Wind>0&&(hero->GetActorLocation()-d.Aim).Size()<d.Radius()){
  message(TEXT("危险    /    闪避或格反"),Gold);break;
 }
 const TCHAR* arms[]={TEXT("苍蓝太刀"),TEXT("焰心重剑"),TEXT("翠羽长枪")};
 const TCHAR* forms[][3]={{TEXT("起刃"),TEXT("回锋"),TEXT("环斩")},{TEXT("裂山"),TEXT("挑月"),TEXT("坠星")},{TEXT("点星"),TEXT("扫叶"),TEXT("游龙")}};
 const TCHAR* names[]={TEXT("待机"),TEXT("疾跑"),TEXT("起刃   I"),TEXT("回锋   II"),TEXT("环斩   III"),TEXT("闪避"),TEXT("破浪斩")};
 float y=h-margin-102*scale;
 box(margin,y,405,102,dark);
 label(hero->bAnime?TEXT("SHINO"):TEXT("SORA"),margin+16*scale,y+6*scale,23,light);
 label(hero->Guard?TEXT("格挡"):hero->Burst?TEXT("星潮"):hero->Skill==1?TEXT("飞刃"):hero->Action>=2&&hero->Action<=4?forms[hero->Weapon][hero->Action-2]:names[hero->Action],margin+126*scale,y+8*scale,18,Mint);
 label(FString::Printf(TEXT("HP   %.0f / 300"),hero->Health),margin+261*scale,y+8*scale,18,light);
 box(margin+16*scale,y+39*scale,373,11,C(.13f,.18f,.24f));
 box(margin+16*scale,y+39*scale,373*hero->Health/300,11,hero->Health>90?Mint:Ruby);
 box(margin+16*scale,y+56*scale,373,5,C(.13f,.18f,.24f));
 box(margin+16*scale,y+56*scale,373*hero->Energy/100,5,Gold);
 label(TEXT("WASD 移动    TAB 锁定    V 换人    R 重置"),margin+16*scale,y+71*scale,17,muted);
 for(int j=0;j<3;j++){
  float x=w-margin-(3-j)*139*scale;
  C tint=j==hero->Weapon?Edge[j]:muted;
  box(x,margin,132,38,dark);
  if(j==hero->Weapon)box(x,margin+36*scale,132,3,tint);
  label(FString::Printf(TEXT("%d   %s"),j+1,arms[j]),x+66*scale,margin+8*scale,18,tint,true);
 }
 const TCHAR* keys[]={TEXT("左键"),TEXT("SHIFT"),TEXT("SPACE"),TEXT("E"),TEXT("F"),TEXT("Q")};
 const TCHAR* acts[]={hero->Weapon==1?TEXT("重斩"):hero->Weapon==2?TEXT("枪舞"):TEXT("连斩"),TEXT("闪避"),TEXT("格反"),TEXT("破浪斩"),TEXT("追风刃"),TEXT("星潮爆发")};
 float delays[]={0,hero->DashCD,hero->GuardCD,hero->SkillCD,hero->WaveCD,0},totals[]={1,.78f,3.2f,3.8f,3.6f,1};
 for(int j=0;j<6;j++){
  float x=w-margin-(6-j)*121*scale,cd=delays[j],fill=j==5?hero->Energy/100:1-cd/totals[j];
  C tint=j==5?Gold:j==0?Edge[hero->Weapon]:Mint;
  box(x,y+21*scale,113,81,dark);
  box(x,y+21*scale,113*fill,3,tint);
  label(keys[j],x+56*scale,y+29*scale,22,fill<1?muted:light,true);
  label(acts[j],x+56*scale,y+57*scale,16,tint,true);
  if(fill<1)label(j==5?FString::Printf(TEXT("%.0f / 100"),hero->Energy):FString::Printf(TEXT("%.1fs"),cd),x+56*scale,y+79*scale,15,light,true);
 }
 if(!hero->Health){
  box(0,0,w/scale,h/scale,C(.004f,.012f,.033f,.75f));
  label(TEXT("战斗结束"),w*.5f,h*.41f,46,light,true);
  label(FString::Printf(TEXT("击破  %d    /    按 R 重新挑战"),hero->Kills),w*.5f,h*.51f,24,Gold,true);
 }
}
