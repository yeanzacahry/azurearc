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
 for(auto* m:{Model.Get(),WorldMesh.Get(),Effects.Get()}){
  m->SetupAttachment(RootComponent);m->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  m->SetCastShadow(false);m->SetMaterial(0,Ink);
  if(m!=Model)m->SetAbsolute(true,true,true);
 }
}
void AArcPlayer::MakeWorld(){
 Batch b;
 C deep(.024f,.038f,.098f),sea(.041f,.086f,.16f),tile(.036f,.073f,.14f),glint(.16f,.31f,.39f);
 FRandomStream rng(191);
 auto rnd=[&](float a,float d){return rng.FRandRange(a,d);};
 // Horizon, sky, islands, and a broken lunar halo.
 b.Rod(-Z*5000,Z*30,18000,18000,sea,C(.92f,.52f,.42f),96);
 b.Rod(Z*30,Z*2600,18000,18000,C(.92f,.52f,.42f),C(.16f,.37f,.61f),96);
 b.Rod(Z*2600,Z*9700,18000,18000,C(.16f,.37f,.61f),deep,96);
 b.Rod(Z*9700,Z*14500,18000,0,deep,deep,96);
 V moonDir=Dir(-.415f),side=Z^moonDir,moon=moonDir*13500+Z*1510;
 b.Arc(moon,0,932,C(2,1.6f,1.21f),0,Tau,100,side,Z);
 b.Arc(moon,1110,14,Gold*2,0,Tau,104,side,Z);
 b.Arc(moon,1290,32,Pale,.3f,2.3f,40,side,Z);
 for(int i=0;i<420;i++){
  V p=Dir(rnd(0,Tau))*12000+Z*rnd(1150,8600);
  b.Gem(p,rnd(2,12),rnd(5,20),Pale*2);
 }
 for(int i=0;i<140;i++){
  float a=rnd(0,Tau),r=rnd(3400,9800);
  V p=Dir(a)*r;
  C c=FMath::Lerp(C(.057f,.12f,.213f),C(.39f,.37f,.46f),r/11000);
  b.Rod(p-Z*1600,p+Z*rnd(-300,910)+Dir(a+1.5f)*400,rnd(350,1450),rnd(5,111),c*.52f,c,5,a);
 }
 for(int i=0;i<41;i++){
  float a=i*Tau/41;V p=Dir(a)*rnd(1650,4200)+Z*rnd(-80,740);
  float r=rnd(14,92);b.Gem(p,r,2.2f*r,sea,a);b.Gem(p+Z*(2.6f*r),r*.22f,r*.38f,Gold*2,a);
 }
 for(int n=0;n<40;n++){
  float r=900+n*353;C water=FMath::Lerp(sea,C(.39f,.38f,.49f),sqrtf(n/40.f));
  b.Arc(-Z*270,r,354,water);
 }
 for(int j=0;j<680;j++){
  float a=rnd(0,Tau),r=rnd(1250,8700);
  b.Arc(-Z*269,r,rnd(4,24),j%4?C(.3f,.42f,.53f):C(1.1f,.83f,.56f),a,a+rnd(.008f,.116f),4);
 }
 b.Arc(-Z,0,1040,deep);
 for(int k=0;k<6;k++){
  int count=(k+1)*8;
  for(int j=0;j<count;j++){
   float a=(j+.5f*(k%2))*Tau/count;
   b.Arc(V::ZeroVector,k*170+1,168,tile*rnd(.88f,1.08f),a+.001f,a+Tau/count-.001f,8);
  }
 }
 for(float r:{169.f,509.f,849.f,1008.f}){
  b.Arc(Z,r-4,2,glint);b.Arc(Z,r+2,1,glint);
  for(int j=0;j<24;j++){
   float a=j*Tau/24;
   b.Arc(Z*1.15f,r+8,3,j%3?glint:Gold,a-.038f,a+.038f,6);
  }
 }
 b.Arc(Z,974,5,Blue*1.6f);b.Arc(Z,995,2,Gold);
 for(int j=0;j<120;j++){
  V x=Dir(j*Tau/120);float size=j%5?9:32;
  b.Rod(x*971+Z,x*(971-size)+Z,1.5f,1.5f,j%5?glint:Gold,j%5?glint:Gold,4);
 }
 for(int j=0;j<12;j++){
  float a=(j+.5f)*Tau/12;V p=Dir(a)*1070;
  float h=j%3?132:282;
  b.Rod(p-Z*120,p+Z*35,58,38,deep,sea,4,a);
  b.Rod(p+Z*35,p+Z*h,38,19,tile,deep,4,a);
  b.Rod(p+Z*h,p+Z*(h+6),22,22,Gold*2,Gold,4,a);
  b.Gem(p+Z*(h+50),17,34,Blue*2,a);
  b.Rod(p-Dir(a)*37+Z*36,p-Dir(a)*20+Z*h,2,1,Mint,Blue,4);
 }
 for(int j=0;j<8;j++){
  V x=Dir(j*Tau/8),y=Z^x;
  b.Quad(x*74+Z,x*134+y*12+Z,x*(j%2?210:257)+Z,x*134-y*12+Z,deep,glint);
  b.Quad(x*117+Z*1.2f,x*134+y*6+Z*1.2f,x*155+Z*1.2f,x*134-y*6+Z*1.2f,Gold,Gold);
 }
 b.Submit(WorldMesh);
}
bool AArcPlayer::LoadModel(){
 TArray<uint8> data;
 if(!FFileHelper::LoadFileToArray(data,*(FPaths::ProjectContentDir()/TEXT("ArcData/Sora.arc"))))return false;
 FMemoryReader in(data);
 int32 magic=0,n=0,m=0,cnt=0;in<<magic<<n<<m<<Bones<<cnt;
 if(magic!=901||n<=0||n>100000||m<=0||m>600000||cnt!=7||Bones!=17)return false;
 Source.SetNum(n);Verts.SetNum(n);Normals.SetNum(n);UV.SetNum(n);Tints.SetNum(n);Pose.Init(FTransform::Identity,Bones);
 for(auto& v:Source){
  float f[10]={};in.Serialize(f,sizeof f);in<<v.Bone;
  if(!Pose.IsValidIndex(v.Bone))return false;
  v.P=V(f[0],f[1],f[2]);v.N=V(f[3],f[4],f[5]);v.Tint=C(f[6],f[7],f[8],f[9]);
 }
 Indices.SetNum(m);in.Serialize(Indices.GetData(),m*sizeof(int32));
 for(auto j:Indices)if(!Source.IsValidIndex(j))return false;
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
 const auto& clip=Clips[Action];int last=clip.Num()/Bones-1;
 float t=Sat(ActionTime/Moves[Action].Length)*last;int j=FMath::Min(int(t),last-1);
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
  if(Action==1&&((i>=3&&i<=5)||(i>=9&&i<=11)))q=FQuat(Z,FMath::DegreesToRadians(StrideYaw))*q;
  if(outgoing>0){
   q=FQuat::Slerp(q,Previous[i].GetRotation(),outgoing);
   if(i==0)anchor=FMath::Lerp(anchor,Previous[i].TransformPosition(pivot[i]),outgoing);
  }
  Pose[i]=FTransform(q,anchor-q.RotateVector(pivot[i]));
 }
 MotionClock+=dt;
 const float progress=ActionTime/Moves[Action].Length;
 const float endAt=Action==4?.69f:Action==6?.54f:.61f;
 if((Action==2||Action==3||Action==4||Action==6)&&progress>=(Action==6?.29f:.21f)&&progress<=endAt){
  const auto sword=Pose[16]*GetActorTransform();
  Ribbon.Add({sword.TransformPosition(V(22,20,74)),sword.TransformPosition(V(104,20,79)),MotionClock});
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
 if(!Model->GetProcMeshSection(0))Model->CreateMeshSection_LinearColor(0,Verts,Indices,Normals,UV,Tints,{},false,false);
 else Model->UpdateMeshSection_LinearColor(0,Verts,Normals,UV,Tints,{},false);
}

void AArcPlayer::BeginPlay(){
 Super::BeginPlay();
 Testing=FParse::Param(FCommandLine::Get(),TEXT("ArcTest"));
 Ready=LoadModel()&&Ink;
 if(!Ready){UE_LOG(LogTemp,Error,TEXT("Sora data or material missing"));return;}
 MakeWorld();ResetStage();Animate(0);DrawFX();
}
void AArcPlayer::ResetStage(){
 SetActorLocation(V(-240,0,0));SetActorRotation(FRotator::ZeroRotator);
 Targets={{V(-64,65,0)},{V(285,-205,0)},{V(275,269,0)}};
 Travel=V::ZeroVector;ViewAnchor=GetActorLocation();ClothReady=false;MotionClock=FovPush=PendingSkill=PendingCut=SwingYaw=StrideYaw=0;Ribbon.Reset();
 Action=0;ActionTime=0;Yaw=0;Look=0;Pitch=-14;Focus=-1;Follow=false;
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
 BlendDuration=id==5?.073f:id<2?.14f:id==3?.085f:.105f;
 if(Action==2&&id==3)BlendDuration=.071f;
 if(id>=2){Travel=V::ZeroVector;PendingCut=0;Ribbon.Reset();}
 if(id==6||id==5)PendingSkill=0;
 Previous=Pose;Blend=1;Action=id;ActionTime=0;Queued=false;Marked=0;
 if(id<2)return;
 if(id==5){
  Heading=MoveInput.IsNearlyZero()?-Facing(Look):MoveInput;DashCD=.78f;
 }else{
  int pick=Follow?Focus:Nearest(id==6?640:260);
  Heading=Targets.IsValidIndex(pick)?(Targets[pick].Position-GetActorLocation()).GetSafeNormal():Facing(Look);
  if(Heading.IsNearlyZero())Heading=Facing(Look);
  if(id==6)SkillCD=3.8f;
 }
 SwingYaw=(id==5&&(MoveInput.IsNearlyZero()||Follow))?Look:Heading.Rotation().Yaw;
 if(!Testing)Tone(this,id);
 UE_LOG(LogTemp,Display,TEXT("Arc move %d"),id);
}
void AArcPlayer::Strike(){
 auto& spec=Moves[Action];
 for(int i=0;i<Targets.Num();i++){
  auto& d=Targets[i];
  if(d.HP<=0||(Marked&(1<<i)))continue;
  V delta=d.Position-GetActorLocation();
  if(delta.Size()>spec.Reach||(delta.GetSafeNormal()|Heading)<spec.Dot)continue;
  Marked|=1<<i;d.HP=FMath::Max(0.f,d.HP-spec.Damage);d.Flash=.19f;
  Hits.Add({d.Position+Z*118,Age,spec.Damage});ChainTTL=1.7f;Chain++;
  Kick=Action==6?1.f:.55f;Freeze=Action==6?.031f:Action==4?.024f:.010f;
  if(!Testing)Tone(this,7);
  if(!d.HP)d.Respawn=2.75f;
  UE_LOG(LogTemp,Display,TEXT("Arc hit %d damage %d hp %.0f chain %d"),i,spec.Damage,d.HP,Chain);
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
 if(tap(EKeys::R))ResetStage();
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
  key(149,220,EKeys::LeftMouseButton);key(249,251,EKeys::LeftShift);
  key(281,284,EKeys::E);key(313,317,EKeys::E);
  key(352,353,EKeys::Tab);key(353,372,EKeys::D);key(380,385,EKeys::J);
  key(403,405,EKeys::RightMouseButton);
  if(FParse::Param(FCommandLine::Get(),TEXT("ArcFilm"))&&TestFrame>=120&&TestFrame<450)
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/FString::Printf(TEXT("Dev/Film/%04d.png"),TestFrame)),false,false);
  else if(TestFrame==125||TestFrame==162||TestFrame==215||TestFrame==306||TestFrame==262)
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/FString::Printf(TEXT("Shots/Test%d.png"),TestFrame)),false,false);
  if(TestFrame==455){
   UE_LOG(LogTemp,Display,TEXT("Arc end: move=%d target=%.0f skillCD=%.2f"),Action,Targets[0].HP,SkillCD);
   FPlatformMisc::RequestExit(false);
  }
 }
 Age+=dt;ChainTTL=FMath::Max(0.f,ChainTTL-dt);if(ChainTTL==0)Chain=0;
 SkillCD=FMath::Max(0.f,SkillCD-dt);DashCD=FMath::Max(0.f,DashCD-dt);
 Kick=FMath::Max(0.f,Kick-dt*5);
 Hits.RemoveAll([&](auto& h){return Age-h.Time>.63f;});
 for(auto& d:Targets){
  d.Flash=FMath::Max(0.f,d.Flash-dt);
  if(d.HP<=0&&(d.Respawn-=dt)<=0)d.HP=320;
 }
 if(Follow&&(!Targets.IsValidIndex(Focus)||Targets[Focus].HP<=0)){
  Focus=Nearest(3000);Follow=Focus!=-1;
 }
 if(Follow){
  float wanted=(Targets[Focus].Position-GetActorLocation()).Rotation().Yaw;
  Look+=FMath::FindDeltaAngleDegrees(Look,wanted)*FMath::Min(1.f,dt*8);
 }else Look+=dx*.18f;
 Pitch=FMath::Clamp(Pitch+dy*.15f,-40.f,3.f);
 auto f=Facing(Look);MoveInput=(f*(int(down(EKeys::W))-int(down(EKeys::S)))+(Z^f)*(int(down(EKeys::D))-int(down(EKeys::A)))).GetSafeNormal();
 PendingCut=(tap(EKeys::LeftMouseButton)||tap(EKeys::J))?.115f:FMath::Max(0.f,PendingCut-dt);
 PendingSkill=skill&&!SkillCD?.155f:FMath::Max(0.f,PendingSkill-dt);
 if(Action>=2&&Action<4&&(attack||PendingCut>0)&&ActionTime>.125f)Queued=true;
 float norm=ActionTime/Moves[Action].Length;
 if(dodge&&!DashCD){Freeze=0;StartMove(5);}
 else if(PendingSkill>0&&!SkillCD&&(Action<2||norm>.50f))StartMove(6);
 else if((attack||PendingCut>0)&&(Action<2||(Action==4&&norm>.84f)||(Action==5&&norm>.70f)||(Action==6&&norm>.79f)))StartMove(2);
 if(Freeze>0){
  const float held=FMath::Min(Freeze,dt);Freeze-=held;
  dt-=held*.86f; // short impact compression, no full-frame lock
 }
 V pos=GetActorLocation();
 if(Action<=1){
  Travel=FMath::VInterpConstantTo(Travel,MoveInput*420,dt,MoveInput.IsNearlyZero()?3550.f:3050.f);
  int32 id=Travel.SizeSquared()<100?0:1;
  if(Action!=id)StartMove(id);
  if(id){
   float headingYaw=Travel.Rotation().Yaw;
   float target=Follow?Look:headingYaw;
   Yaw+=FMath::FindDeltaAngleDegrees(Yaw,target)*FMath::Min(1.f,dt*17);
   float relative=FMath::FindDeltaAngleDegrees(Yaw,headingYaw);
   if(relative>95)relative-=180;else if(relative< -95)relative+=180;
   StrideYaw=FMath::FInterpTo(StrideYaw,relative,dt,16);
   pos+=Travel*dt;
  }else if(Follow)Yaw=Look;
  float rate=id?float(Travel.Size()/420):1.f;
  if(id&&Follow&&(Travel|Facing(Look))<0)rate=-rate;
  ActionTime=FMath::Fmod(ActionTime+dt*rate+Moves[id].Length,Moves[id].Length);
 }else{
  auto& m=Moves[Action];float prev=ActionTime/m.Length;
  ActionTime+=dt;float t=ActionTime/m.Length;
  Yaw+=FMath::FindDeltaAngleDegrees(Yaw,SwingYaw)*(1.f-FMath::Exp(-dt*26));
  auto phase=[&](float u){
   if(Action==5)return Ease((u-.065f)/.72f);
   if(Action==6)return Ease((u-.095f)/.38f);
   return Action==4?Ease((u-.16f)/.44f):Ease((u-.12f)/.32f);
  };
  pos+=Heading*m.Step*(phase(t)-phase(prev));
  if(Action!=5&&t>=m.First&&prev<=m.Last){SetActorLocation(pos.GetClampedToMaxSize(920));Strike();}
  if(Queued&&Action<4&&t>=.724f)StartMove(Action+1);
  else if(t>=1)StartMove(0);
 }
 for(auto& d:Targets){
  V delta=pos-d.Position;
  if(d.HP>0&&delta.Size()<97){
   if(delta.IsNearlyZero())delta=-Heading;
   pos=d.Position+delta.GetSafeNormal()*97;
  }
 }
 SetActorLocation(pos.GetClampedToMaxSize(920));
 const V center=GetActorLocation();
 ViewAnchor=center+(ViewAnchor-center).GetClampedToMaxSize(51)*FMath::Exp(-dt*14);
 float push=Action==5?5.f:Action==6?7.f:Action==1?2.f:0.f;
 if(Action>1)push*=sinf(PI*Sat(ActionTime/Moves[Action].Length));
 FovPush=FMath::FInterpTo(FovPush,push,dt,11);
 SetActorRotation(FRotator(0,Yaw,0));Animate(dt);DrawFX();
}
void AArcPlayer::CalcCamera(float dt,FMinimalViewInfo& view){
 FRotator angle(Pitch,Look,Kick*.46f*sinf(74*Age));
 view.Rotation=angle;view.FOV=65+Kick*1.7f+FovPush;
 view.Location=ViewAnchor+Z*(91+Kick*1.2f*sin(78*Age))-angle.Vector()*Zoom+(Z^Facing(Look))*49;
}
void AArcPlayer::DrawFX(){
 Batch b;V p=GetActorLocation();
 C shade(.025f,.043f,.075f);
 // Project the pelvis and each boot separately so a planted foot stays grounded.
 V pelvis=GetActorTransform().TransformPosition(Pose[0].TransformPosition(V(0,0,94)));
 float air=Sat((pelvis.Z-91)/25);
 pelvis.Z=1.45;
 b.Arc(pelvis,0,32+air*5,FMath::Lerp(C(.024f,.051f,.097f),C(.034f,.067f,.12f),air),0,Tau,40,V(1,0,0),V(0,.81f,0));
 for(int foot:{5,11}){
  auto tr=Pose[foot]*GetActorTransform();
  V pos=tr.TransformPosition(V(5,foot==5?9:-9,1));
  float weight=Sat(1-pos.Z/23);
  if(weight<=0)continue;
  pos.Z=1.92;V axis=tr.GetUnitAxis(EAxis::X).GetSafeNormal2D();
  b.Arc(pos,0,9+weight*6,FMath::Lerp(C(.028f,.059f,.11f),C(.011f,.019f,.041f),weight),0,Tau,28,axis,(Z^axis)*.58f);
 }
 for(int i=0;i<Targets.Num();i++){
  auto& d=Targets[i];V h=d.Position;
  b.Arc(h+Z*1.2f,0,32,shade);
  b.Arc(h+Z*1.5f,39,1.6f,d.HP>0?Ruby:Mint);
  if(!d.HP)continue;
  float a=Age*1.7f+i;
  V c=h+Z*(91+6*sin(a*2));C glow=d.Flash>0?Pale*4:Ruby*2;
  b.Gem(c,23,42,glow,a);
  V axis=Z^Facing(Look);
  b.Arc(c,38,3,Gold*1.9f,a,a+4.9f,46,axis,Z);
  b.Arc(c,41,1,glow,0,Tau,48,axis,Z);
  for(int j=0;j<3;j++){
   float turn=a+j*Tau/3;V v=Dir(turn);
   b.Gem(c+v*36-Z*23,12,38,C(.12f,.13f,.25f),turn);
   b.Gem(c+v*36+Z*24,6,9,Gold*1.7f,turn);
  }
  if(Follow&&Focus==i)b.Gem(c+Z*83,6,11,Mint*3);
 }
 if(Action>=2){
  float t=Sat(ActionTime/Moves[Action].Length);
  V side=Z^Heading;
  // World-space blade ribbon. Interpolate the points in time, taper both
  // ends, and keep the highlight attached to the moving tip.
  if(Action!=5&&Ribbon.Num()>1){
   C col=Action==4?Gold:Action==6?Mint:Blue;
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
 for(int j=0;j<88;j++){
  float a=j*2.4f+Age*.036f,t=FMath::Fmod(j*.173f+Age*.11f,1.f);
  V q=Dir(a)*(280+(73*j)%790)+Z*t*198;
  b.Gem(q,.83f,2.3f,(j%2?Gold:Mint)*(2.2f*sinf(PI*t)));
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
 for(auto& d:hero->Targets){
  if(!d.HP)continue;
  FVector2D q;if(!PlayerOwner->ProjectWorldLocationToScreen(d.Position+Z*161,q))continue;
  box(q.X-49*scale,q.Y,98,6,dark);
  box(q.X-48*scale,q.Y+scale,96*d.HP/320,4,Ruby);
  label(FString::Printf(TEXT("%.0f"),d.HP),q.X,q.Y-19*scale,16,light,true);
 }
 for(auto& hit:hero->Hits){
  FVector2D q;if(!PlayerOwner->ProjectWorldLocationToScreen(hit.Point+Z*(hero->Age-hit.Time)*120,q))continue;
  label(FString::FromInt(hit.Damage),q.X+41*scale,q.Y,hit.Damage>=74?44:35,hit.Damage>=74?Gold:light,true);
 }
 float margin=38*scale;
 box(margin,margin,225,61,dark);box(margin,margin,3,61,Mint);
 label(TEXT("AZURE   /   ARC"),margin+17*scale,margin+5*scale,26,light);
 label(TEXT("01    潮汐台    /    训练场"),margin+18*scale,margin+36*scale,14,Mint);
 if(hero->Chain){
  label(FString::Printf(TEXT("%02d"),hero->Chain),margin,h*.38f,64,light);
  label(TEXT("连击"),margin+87*scale,h*.38f+26*scale,20,Gold);
  box(margin,h*.38f+68*scale,124*hero->ChainTTL/1.7f,3,Gold);
 }
 const TCHAR* names[]={TEXT("待机"),TEXT("疾跑"),TEXT("起刃   I"),TEXT("回锋   II"),TEXT("环斩   III"),TEXT("闪避"),TEXT("破浪斩")};
 float y=h-margin-75*scale;
 box(margin,y,363,75,dark);
 label(TEXT("SORA"),margin+16*scale,y+9*scale,24,light);
 label(names[hero->Action],margin+149*scale,y+12*scale,18,Mint);
 label(TEXT("WASD   移动      TAB   锁定      R   重置"),margin+16*scale,y+43*scale,16,muted);
 for(int j=0;j<3;j++){
  float x=w-margin-(3-j)*143*scale;
  const TCHAR* keys[]={TEXT("左键"),TEXT("SHIFT"),TEXT("E")};
  const TCHAR* acts[]={TEXT("三段连斩"),TEXT("闪避"),TEXT("破浪斩")};
  float cd=j==2?hero->SkillCD:j==1?hero->DashCD:0;
  box(x,y,135,75,dark);C tint=j==2?Gold:Mint;
  box(x,y,135*(1-cd/(j==2?3.8f:.78f)),3,tint);
  label(cd>0?FString::Printf(TEXT("%.1fs"),cd):FString(keys[j]),x+67*scale,y+9*scale,24,cd>0?muted:light,true);
  label(acts[j],x+67*scale,y+43*scale,16,tint,true);
 }
}
