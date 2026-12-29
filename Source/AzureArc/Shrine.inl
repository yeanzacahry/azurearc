// The tidal shrine. Geometry and colour gradients are baked once into the terrace section.
Batch b;
FRandomStream rng(731);
auto rnd=[&](float lo,float hi){return rng.FRandRange(lo,hi);};
const V X(1,0,0),Y(0,1,0);
const C ink(.024f,.025f,.069f),roof(.047f,.085f,.16f),plum(.104f,.048f,.092f);
const C red(.56f,.072f,.063f),lacquer(.28f,.029f,.036f),sun(2.6f,1.34f,.45f),brass(.87f,.43f,.15f);
const C foam(.48f,.63f,.81f),haze(.86f,.43f,.44f),dusk(.22f,.205f,.45f);
auto box=[&](V p,V x,V y,V z,C tint){
 for(int j:{-1,1}){
  V a=p+x*j,d=p+y*j;
  b.Quad(a-y-z,a+y-z,a+y+z,a-y+z,tint*.54f,tint*.86f);
  b.Quad(d-x-z,d+x-z,d+x+z,d-x+z,tint*.69f,tint);
 }
 b.Quad(p-x-y+z,p+x-y+z,p+x+y+z,p-x+y+z,tint*1.18f,tint*1.18f);
 b.Quad(p-x-y-z,p+x-y-z,p+x+y-z,p-x+y-z,tint*.37f,tint*.37f);
};
auto beam=[&](V p,V q,float r,C c){b.Rod(p,q,r,r,c*.72f,c,7);};
// Clouds at different depths, a low sun, and four continuous ridgelines.
const V east=Dir(-.285f),across=Z^east;
b.Rod(-Z*3200,Z*220,18600,18600,dusk,haze,160);
b.Rod(Z*220,Z*1980,18600,18600,haze,C(.51f,.304f,.51f),160);
b.Rod(Z*1980,Z*5600,18600,18600,C(.51f,.304f,.51f),C(.101f,.184f,.395f),160);
b.Rod(Z*5600,Z*16000,18600,0,C(.101f,.184f,.395f),ink,160);
V disc=east*14800+Z*1310;
b.Arc(disc,0,807,C(3.5f,1.98f,1.1f),0,Tau,124,across,Z);
b.Arc(disc,885,8,sun,0,Tau,128,across,Z);
for(int j=0;j<138;j++){
 float a=rnd(0,Tau);V front=Dir(a),side=Z^front;
 V p=front*rnd(11400,13400)+Z*rnd(480,3230);
 float w=rnd(220,1430),h=rnd(12,104);
 C c=FMath::Lerp(C(1.17f,.62f,.47f),C(.48f,.36f,.61f),Sat(p.Z/3100));
 for(int k=0;k<3;k++){
  V q=p+Z*(k*h*.63f)+side*rnd(-.5f,.7f)*w;
  b.Quad(q-side*w,q+side*w,q+side*w*.41f+Z*h,q-side*w*.67f+Z*h,c,c*.91f);
  w*=.57f;
 }
}
for(int layer=0;layer<4;layer++){
 float radius=10100-1880*layer;
 C foot=FMath::Lerp(haze,C(.223f,.199f,.33f),layer/3.f);
 C top=FMath::Lerp(C(.39f,.246f,.383f),C(.071f,.081f,.196f),layer/3.f);
 auto ridge=[&](float a){
  float h=.09f+.038f*sin(9*a+layer*3)+.031f*sin(17*a+layer)+.014f*sin(33*a+layer*5)+.008f*cos(61*a)+.003f*sin(137*a);
  h*=1-.145f*layer;
  h*=1-.7f*powf(FMath::Max(0.f,float(Dir(a)|east)),24);
  return Dir(a)*radius+Z*(h*radius);
 };
 for(int k=0;k<510;k++){
  float a=Tau*k/510;V p=ridge(a),q=ridge(Tau*(k+1)/510);
  V lo=p-Z*(p.Z+190),end=q-Z*(q.Z+190);
  b.Quad(lo,end,q,p,foot,top);
  if(layer>1&&k%2){
   for(int j=0;j<3;j++){
    V base=FMath::Lerp(p,q,rnd(0,1))-Z*19;
    b.Rod(base,base+Z*rnd(26,87),23,0,top,top,4);
   }
  }
 }
}
for(int n=0;n<38;n++){
 float radius=945+n*110;
 b.Arc(-Z*96,radius,111,FMath::Lerp(C(.044f,.094f,.187f),C(.41f,.315f,.448f),n/38.f),0,Tau,150);
}
for(int j=0;j<1980;j++){
 float a=rnd(0,Tau),r=rnd(1080,4600);
 C glow=FMath::Lerp(foam*rnd(.45f,.9f),sun,powf(FMath::Max(0.f,float(Dir(a)|east)),86));
 b.Arc(-Z*94,r,rnd(1,7),glow,a,a+rnd(.004f,.078f),3);
}
// Layered sweeping roofs with separate ribs, upturned corners and fascia.
auto eave=[&](V o,V f,float size,C tile){
 for(int k=0;k<4;k++){
  V x=FRotator(0,k*90,0).RotateVector(f),y=Z^x;
  auto roofPt=[&](float u,float t){
   return o+(x+y*u)*size*(.24f+.76f*t)+Z*size*(.52f*(1-t)*(1-t)+.18f*t*powf(u,4));
  };
  for(int j=-10;j<10;j++){
   float u=.1f*j,v=u+.1f;
   V p=roofPt(u,1),q=roofPt(v,1);
   b.Quad(p-Z*size*.062,q-Z*size*.062,q,p,lacquer,brass);
   for(int n=0;n<4;n++){
    float a=.25f*n,t=a+.25f;
    V r=roofPt(u,a),s=roofPt(u,t);
    b.Quad(r,roofPt(v,a),roofPt(v,t),s,tile*1.13f,tile*.8f);
    if(j%2==0)beam(r,s,j==-10?size*.017f:size*.006f,j==-10?brass:tile*1.9f);
   }
  }
  b.Gem(roofPt(-1,1),size*.024f,size*.074f,sun);
 }
};
auto lantern=[&](V o,float s){
 b.Rod(o-Z*37*s,o-Z*16*s,12*s,22*s,red,sun,10);
 b.Rod(o-Z*16*s,o+Z*16*s,22*s,22*s,sun,C(3,.76f,.17f),10);
 b.Rod(o+Z*16*s,o+Z*36*s,22*s,12*s,C(3,.76f,.17f),red,10);
 for(float h:{-36.f,36.f})b.Rod(o+Z*(h-4)*s,o+Z*(h+4)*s,14*s,14*s,ink,brass,10);
 beam(o-Z*41*s,o-Z*68*s,2.2f*s,red);
};
auto hall=[&](V p,V f,int floors,float size){
 V side=Z^f;
 b.Rod(p-Z*200,p,size*1.33f,size*1.04f,ink,roof,9);
 for(int n=0;n<floors;n++){
  float h=size*.63f;
  box(p+Z*h*.48,f*size*.54f,side*size*.54f,Z*h*.48,plum);
  for(int k=0;k<4;k++){
   V x=FRotator(0,k*90,0).RotateVector(f),y=Z^x;
   V mid=p+x*size*.57f;
   for(int j=-4;j<=4;j++){
    V at=mid+y*size*j*.13f;
    if(j%2==0)box(at+Z*h*.48,x*size*.031f,y*size*.031f,Z*h*.49,red);
    else{
     box(at+Z*h*.47,x*size*.01f,y*size*.085f,Z*h*.282f,C(1.56f,.58f,.25f));
     beam(at+x*size*.02f+Z*h*.2,at+x*size*.02f+Z*h*.78,2.4f,plum);
    }
   }
   box(mid+Z*h*.47,x*size*.025f,y*size*.57f,Z*4,plum);
   box(mid+Z*h*.04,x*size*.17f,y*size*.74f,Z*11,lacquer);
   box(mid+x*size*.166f+Z*h*.22,x*5,y*size*.74f,Z*5,red);
   lantern(mid+x*size*.23f+y*size*.7f+Z*h*.65f,size/380);
  }
  p+=Z*h;eave(p,f,size,roof);
  p+=Z*size*.34f;size*=.84f;
 }
 beam(p,p+Z*size*.94f,6,brass);
 for(int j=0;j<6;j++)b.Gem(p+Z*size*(.37f+.076f*j),size*(.112f-.012f*j),size*.05f,brass);
};
int horizonStart=b.P.Num();
for(int k=0;k<5;k++){
 V f=Dir(k*Tau/5+.52f);hall(f*(k%2?3560:3290)-Z*20,f,k%2?2:4,234);
}
for(int k=horizonStart;k<b.P.Num();k++){
 b.Col[k]=FMath::Lerp(b.Col[k],C(.395f,.278f,.458f),.39f);
}
// Vermilion gates. Curved cap, hanging bells, braided shimenawa and folded paper.
for(int k=0;k<4;k++){
 V f=Dir(.108f+Tau*k/4),side=Z^f,base=f*1810;
 float s=k%2?.87f:1.f;
 auto at=[&](float u,float h,float d=0.f){return base+(side*u+Z*h+f*d)*s;};
 for(int j:{-1,1}){
  V toe=at(j*258,-142),top=at(j*232,482);
  b.Rod(toe,top,27,21,lacquer,red,16);
  b.Rod(toe,at(j*250,66),34,30,ink,roof,16);
  for(float h:{69.f,341.f,434.f})beam(at(j*(252-h*.04f),h),at(j*(252-h*.04f),h+8),28*s,brass);
  beam(at(j*313,452),at(j*313,342),2,brass);lantern(at(j*313,309),s);
  for(int z=0;z<4;z++)box(at(j*234,416+z*13),f*(34+z*4)*s,side*(31+z*9)*s,Z*7*s,z==2?brass:lacquer);
 }
 box(at(0,366),f*13*s,side*304*s,Z*16*s,red);
 box(at(0,412),f*18*s,side*22*s,Z*50*s,ink);
 box(at(0,412,-19),f*2*s,side*17*s,Z*36*s,brass);
 box(at(0,412,-22),f*2*s,side*14*s,Z*32*s,plum);
 b.Gem(at(0,412,-27),9,20,sun);
 auto cap=[&](float u){return at(392*u,466+49*powf(u,4));};
 auto braid=[&](float u){return at(u*240,296+49*u*u,-28);};
 for(int j=-24;j<24;j++){
  float u=j/24.f,v=(j+1)/24.f;
  V p=cap(u),q=cap(v);
  box((p+q)*.5,f*32*s,(q-p)*.55,Z*16*s,red);
  box((p+q)*.5+Z*24*s,f*46*s,(q-p)*.56,Z*12*s,roof);
  beam(p-f*46*s+Z*17*s,q-f*46*s+Z*17*s,3,brass);
  beam(braid(u),braid(v),5.5f*s,j%2?brass:Gold);
  if(j%6==3){
   V start=braid(u);
   for(int n=0;n<3;n++){
    V end=start-Z*14+side*(n%2?-8:8);
    b.Quad(start-side*6,start+side*6,end+side*6,end-side*6,Pale,foam);
    start=end;
   }
  }
 }
}
// Cherry trees with branches, flowering sprays and individual leaves.
auto tree=[&](V root,float scale,float angle){
 V side=Dir(angle);
 auto twig=[&](V p,V q,float w,float h){b.Rod(p,q,w*scale,h*scale,ink,plum,7);};
 V elbow=root+(Z*161+side*55)*scale,heart=elbow+(Z*92-side*62)*scale;
 twig(root,elbow,42,29);twig(elbow,heart,30,22);
 for(int n=0;n<9;n++){
  twig(root+Z*67,root+Dir(n*2.4f)*rnd(82,157),18,4);
  V v=Dir(n*2.4f);
  b.Rod(root+v*40,elbow+v*26,6,1,plum,red*.39f,5);
 }
 for(int j=0;j<8;j++){
  V vec=Dir(angle+2.4f*j);
  V p=j<3?elbow:heart,q=p+(vec*rnd(89,178)+Z*rnd(61,134))*scale;
  twig(p,q,19,10);
  twig(p,p+vec*117-Z*14,8,1);
  for(int n=0;n<4;n++){
   V axis=Dir(angle+2.4f*j+.68f*(n-1.5f)),end=q+(axis*rnd(69,161)+Z*rnd(5,115))*scale;
   twig(q,end,10,2);
   C low=FMath::Lerp(C(.27f,.074f,.18f),C(.74f,.18f,.335f),rnd(0,1)),hi=FMath::Lerp(C(.96f,.32f,.44f),C(1.32f,.69f,.69f),rnd(0,1));
   for(int u=0;u<6;u++){
    V cluster=end+(Dir(u*2.4f)*rnd(14,78)+Z*rnd(-29,36))*scale;
    float r=rnd(47,85)*scale;
    b.Rod(cluster-Z*r*.54,cluster,4,r,low*.72f,low,8,u);
    b.Rod(cluster,cluster+Z*r*.58,r,9,low,hi,8,u);
    for(int l=0;l<28;l++){
     V line=Dir(l*2.4f),perp=Z^line;
     float elevation=rnd(-.55f,.88f);
     V center=cluster+(line*(1-.6f*FMath::Abs(elevation))+Z*(.63f*elevation))*r;
     V span=perp*r*rnd(.064f,.26f),leaf=(Z+line*.55)*r*rnd(.08f,.22f);
     C color=FMath::Lerp(low,hi,Sat(.43f+elevation*.61f+rnd(-.23f,.35f)));
     b.Quad(center-span,center-leaf,center+span,center+leaf,color*.88f,color*1.17f);
     if(l%3==0){
      V bud=center+line*11;
      b.Quad(bud-span*.43,bud-leaf*.42,bud+span*.43,bud+leaf*.42,hi,hi*1.13f);
     }
    }
   }
  }
 }
};
for(int i=0;i<10;i++){
 float a=i*Tau/10-.665f;
 if(i==1||i==2||i==6)continue;
 V p=Dir(a)*rnd(1690,2040);
 b.Rod(p-Z*140,p+Z*22,350,183,ink,roof,11);
 tree(p,rnd(.97f,1.36f),a+1.32f);
}
// Piers, stone lamps and reflections.
for(int j=0;j<48;j++){
 float a=Tau*j/48;V x=Dir(a),y=Z^x,p=x*1480;
 V next=Dir(a+Tau/48)*1480;
 V local=Dir(a+Tau/96);
 box((p+next)*.5-Z*32,local*129,(next-p)*.506,Z*16,plum);
 box((p+next)*.5-Z*15,local*132,(next-p)*.506,Z*4,red);
 box((p+next)*.5-Z*54,local*125,(next-p)*.506,Z*7,roof);
 for(int m=0;m<5;m++){
  V o=FMath::Lerp(p,next,m*.2f);
  beam(o-Z*12,o+Z*46,4.7f,lacquer);
 }
 if(j%6==0){
  box(p-Z*103,x*109,y*59,Z*58,roof);
  box(p-Z*103+x*196,x*142,y*55,Z*58,ink);
 }
 if(j%4==0){
  V stoneBase=p-x*98;
  for(int r=0;r<9;r++){
   V stem=stoneBase+y*rnd(-68,68)+x*rnd(-21,16);
   float size=rnd(21,53);
   b.Rod(stem-Z*97,stem+Z*rnd(-4,28),size*1.3f,size*.74f,ink,roof*rnd(.85f,1.56f),7,r);
   for(int m=0;m<11;m++){
    V point=stem+Dir(m*2.4f)*rnd(18,42)+Z*rnd(21,64);
    V span=Dir(m*2.4f+1.4f)*rnd(3,9);
    b.Quad(stem-span,stem+span,point,point,C(.016f,.065f,.126f),C(.145f,.305f,.31f));
   }
  }
 }
 b.Rod(p-Z*130,p+Z*77,14,11,plum,red,8);
 b.Gem(p+Z*82,11,15,brass);
 for(float h:{6.f,49.f,70.f})beam(p+Z*h,next+Z*h,6,h>60?red:lacquer);
 if(j%3==0){
  V q=p+x*19;
  box(q+Z*22,x*34,y*34,Z*48,roof);
  box(q,x*49,y*49,Z*14,ink);
  box(q+Z*22,x*39,y*39,Z*5,plum);
  box(q+Z*29,x*36,y*36,Z*2,brass);
  b.Gem(q-x*36+Z*49,6,12,sun);
  box(q+Z*75,x*54,y*54,Z*7,ink);
  box(q+Z*108,x*25,y*25,Z*26,sun);
  for(int m:{-1,1})for(int n:{-1,1})beam(q+x*25*m+y*25*n+Z*81,q+x*25*m+y*25*n+Z*135,4,plum);
  b.Rod(q+Z*134,q+Z*169,75,13,ink,roof,4,a+PI/4);
  b.Gem(q+Z*176,11,15,brass);
  for(int k=0;k<17;k++)b.Arc(-Z*92,rnd(1060,1475),rnd(1,7),sun*rnd(.36f,.92f),a-rnd(.004f,.026f),a+rnd(.005f,.026f),3);
 }
}
// Stone floor with staggered joints, chamfered edges and a lacquered compass.
const C joint(.031f,.041f,.084f),stone(.083f,.121f,.192f),goldLine(.64f,.358f,.175f);
b.Rod(-Z*136,-Z*1,1055,1055,ink,roof,160);
b.Arc(-Z*.65f,0,1056,joint,0,Tau,192);
for(int j=-13;j<=13;j++)for(int k=-8;k<=8;k++){
 float px=j*78,py=k*151+(j%2)*75.5f;
 V c(px,py,0);
 if(c.Size()>1020)continue;
 C tint=stone*rnd(.88f,1.09f);
 float sunward=FMath::Max(0.f,float(c.GetSafeNormal()|east));
 tint=FMath::Lerp(tint,C(.311f,.232f,.289f),.55f*powf(sunward,7)*Sat(c.Size()/700));
 const V ax=X*38.3,ay=Y*74.65;
 b.Quad(c-ax-ay,c-ax+ay,c+ax+ay,c+ax-ay,tint*.91f,tint);
 b.Quad(c+ax-ay,c+ax+ay,c+ax+ay-X*.85+Z*.12,c+ax-ay-X*.85+Z*.12,tint*1.67f,tint);
 for(int m=0;m<12;m++){
  V pt=c+X*rnd(-37,37)+Y*rnd(-71,71)+Z*.13;
  V d=Y*rnd(1,9),e=X*rnd(.16f,.91f);
  b.Quad(pt-d,pt+e,pt+d,pt-e,tint*.74f,tint*.94f);
 }
}
b.Arc(Z*.29,916,160,roof,0,Tau,192);
for(float r:{201.f,218.f,441.f,739.f,908.f,924.f,980.f,1009.f,1050.f}){
 b.Arc(Z*.43,r,2.85f,goldLine,0,Tau,192);
 b.Arc(Z*.44,r+5,1.7f,brass*.78f,0,Tau,192);
}
for(int k=0;k<24;k++){
 float a=k*Tau/24;
 V x=Dir(a),y=Z^x;
 for(int n:{-1,1}){
  V u=x*220+Z*.56,v=Dir(a+n*.127f)*342+Z*.56,w=x*440+Z*.56;
  b.Quad(u,v,w,x*325+Z*.56,roof*.82f,stone*.93f);
  beam(u,v,1.02f,goldLine);beam(v,w,1.02f,goldLine);
 }
 for(int j:{-1,1}){
  V u=x*927+Z*.69,v=Dir(a+.127f*j)*978+Z*.69;
  beam(u,v,2,goldLine);
 }
 b.Quad(x*938+Z,x*951+y*6+Z,x*972+Z,x*951-y*6+Z,brass,sun);
}
for(int j=0;j<12;j++){
 V x=Dir(j*Tau/12),y=Z^x;
 for(int n:{-1,1}){
  V a=x*29+Z,c=x*193+Z,e=x*99+y*n*22+Z;
  b.Quad(a,e,c,x*91+Z,j%2?ink:roof,j%2?goldLine:foam);
 }
}
for(int k=0;k<1020;k++){
 float a=rnd(0,Tau),r=rnd(145,1030);
 if(r<632&&k%4)continue;
 V o=Dir(a)*r+Z*1.23,v=Dir(rnd(0,Tau))*rnd(1.3f,4.2f),u=(Z^v)*.64f;
 b.Quad(o-v,o+u,o+v,o-u,C(.59f,.19f,.29f),C(1.1f,.62f,.71f));
}
b.Submit(WorldMesh);
