// Bedroom, cave exterior, tea party.
#include "env_kit.h"
namespace vf {
using namespace envk;
static const V3 SICK(1.f,.42f,.10f), CANDLE(1.f,.46f,.13f), MOON(.42f,.64f,1.f);
// a lit candle standing on p. returns light index. Light sits in the flame; flame casts no shadow.
static int addCandle(Kit&k,Anchors&A,V3 p,const char*n,uint32_t seed,float power,float rad=.022f,bool dish=true,float flameScl=1){float hv=n[6]?9+int((k.get(n,seed),0)):0;(void)hv;int mi=k.get(n,seed);float h=0;for(auto&q:k.S.meshes[mi].P)h=std::max(h,-q.y);if(dish)k.put("dish",translate(p)*rotY(seed*1.3f),seed);V3 f=p+V3(0,h+(dish?.018f:0),0);k.put(n,translate(f)*rotY(seed*2.1f),seed);
  int g=k.put("flame",translate(f+V3(0,.012f,0))*scale(V3(flameScl)),seed);k.S.inst[g].shadow=false;k.S.inst[g].tint=V3(1);Light l;l.pos=f+V3(0,.07f*flameScl,0);l.radius=rad;l.power=CANDLE*power;l.volume=.35f;int li=k.S.addLight(l);A.lanternLights.push_back(li);A.lanternBase.push_back(l.power);A.lanternPhase.push_back(Hs(seed+77)*50);A.flames.push_back(g);return li;}
static Material flat(){return Material();}
// ============================================================ BEDROOM
// Interior x[-3,3] y[0,3.4] z[-3.5,3.5]. Bed centred x=-.8, head to -Z, mattress top y=.5625. Window opening in +X wall: y 1..3, z -2.5..-.5. Door opening in +Z wall: x 0..2, y 0..2.8
// Anchors: bed root (-.8,.70,-1.50) lying, head to -Z; pillow (-.8,.62,-3.11); window centre (3.5,2,-1.5); door (1,0,3.5); hinge (1.97,.02,3.58): leaf xf = translate(H)*rotY(-angle)*translate(-H)*doorClosed, angle 0..1.5
// lights: [candle] in lanternLights[0]; nightstand top (.36,.72,-3.14).
Anchors buildBedroom(Scene&S){Kit k(S);Anchors A;BlockMap w;const V3 off(0,0,.5f);(void)flat;
  for(int z=-5;z<9;z++)for(int x=-4;x<4;x++)w.set(x,-1,z,"floor",1);for(int z=-6;z<9;z++)for(int x=-5;x<5;x++)w.set(x,-2,z,"void",0);
  for(int y=0;y<4;y++){for(int x=-4;x<4;x++){bool post=x==-4||x==3||x==-2;w.set(x,y,-5,post?"beam":(y==0?"dplank":"plaster"),post||y==0?0:-1);bool dr=x>=0&&x<2&&y<3;if(!dr)w.set(x,y,3,(x==-4||x==3||x==-1||x==2)?"beam":(y==0?"dplank":"plaster"),(y==0||x==-1||x==2)?0:-1);}
    for(int z=-4;z<3;z++){bool post=z==-4||z==2||z==-0;w.set(-4,y,z,post?"beam":(y==0?"dplank":"plaster"),post?0:(y==0?1:-1));bool wn=(y==1||y==2)&&(z==-3||z==-2);bool p2=z==-4||z==2||z==-1;if(!wn)w.set(3,y,z,p2?"beam":(y==0?"dplank":"plaster"),p2?0:(y==0?1:-1));}}
  w.emit(k,off);
  for(int z=-4;z<3;z++)for(int x=-3;x<3;x++)k.block("dplank",x,3,z,1,off+V3(0,.40f,0)); // ceiling, underside y=3.4
  for(int i=0;i<4;i++){float z=-2.7f+i*1.75f;for(int x=0;x<6;x++)k.put("joist",translate(V3(-2.5f+x,3.13f,z)),x+i*7);} // joists, underside y=3.13
  for(int i=0;i<7;i++){k.put("joist",translate(V3(-2.93f,3.1f,-3+i))*rotY(PI/2),i+50);k.put("joist",translate(V3(2.93f,3.1f,-3+i))*rotY(PI/2),i+60);} 
  // skirting of the window: frame, sill
  k.put("bigwindow",translate(V3(3.55f,2,-1.5f))*rotY(PI/2),1);k.put("sill",translate(V3(3.42f,1.04f,-1.5f))*rotY(PI/2),1);
  // door: lintel, posts, leaf (hinge on the +X side, opens into the room towards -Z)
  for(int i=0;i<2;i++)k.put("joist",translate(V3(.5f+i,2.79f,3.66f)),i+70);
  A.doorHinge=V3(1.97f,.02f,3.58f);A.doorClosed=translate(A.doorHinge)*rotY(PI);A.doorLeaf=k.put("bigdoor",A.doorClosed,1);A.door=V3(1.f,0,3.5f);
  // corridor behind the door
  for(int z=4;z<8;z++){for(int y=0;y<4;y++){k.block("dplank",-2,y,z,1,off);k.block("dplank",3,y,z,1,off);}for(int x=-1;x<3;x++)k.block("dplank",x,3,z,1,off+V3(0,.4f,0));}for(int x=-2;x<4;x++)for(int y=0;y<4;y++){k.block(y?"plaster":"dplank",x,y,8,0,off);k.block("void",x,y,9,0,off);}
  // bed
  Xf b=translate(V3(-.8f,0,-3.4375f));A.props.push_back(k.put("bedframe",b,1));A.props.push_back(k.put("mattress",b,1));A.props.push_back(k.put("pillow",b,1));A.quilt=k.put("quilt",b,1);A.props.push_back(A.quilt);
  A.bed=translate(V3(-.8f,.70f,-1.50f))*rotX(-PI/2);A.pillow=V3(-.8f,.62f,-3.11f);
  // furniture
  A.props.push_back(k.put("nightstand",translate(V3(.36f,0,-3.14f)),1));addCandle(k,A,V3(.30f,.72f,-3.08f),"candlefat",2,.55f,.02f);k.put("cup",translate(V3(.55f,.72f,-3.0f))*rotY(2.2f),2);
  k.put("rug",translate(V3(1.05f,.005f,-1.0f))*rotY(.07f),1,V3(.8f));A.props.push_back(k.put("chair",translate(V3(-2.45f,0,2.7f))*rotY(2.5f),2));k.put("robe",translate(V3(-.42f,2.45f,3.46f))*rotY(PI),1);k.put("shoe",translate(V3(.14f,.0f,-1.72f))*rotY(.3f),1);k.put("shoe",translate(V3(.30f,.0f,-1.80f))*rotY(-.1f),1);
  k.put("tally",translate(V3(-2.985f,1.05f,-1.25f))*rotY(PI/2),0);k.put("tally",translate(V3(-2.985f,1.02f,1.9f))*rotY(PI/2),1);
  k.put("shelf",translate(V3(2.98f,1.45f,1.55f))*rotY(-PI/2),1);k.put("books",translate(V3(2.80f,1.83f,1.30f))*rotY(-PI/2),1);k.put("books",translate(V3(2.81f,1.83f,1.86f))*rotY(-PI/2),3);k.put("toybear",translate(V3(2.79f,1.83f,2.12f))*rotY(-PI/2-.3f),1,V3(.8f));k.put("crate",translate(V3(2.45f,0,2.65f))*rotY(-.2f),3);k.put("bucket",translate(V3(2.55f,0,-3.0f))*rotY(1.f),1);k.put("books",translate(V3(-2.75f,0,.35f))*rotY(PI/2),2);
  for(int i=0;i<2;i++){k.put("cobweb",translate(V3(-2.97f,3.1f,-3.44f))*rotY(i*-.8f)*scale(V3(1.5f)),i);k.put("cobweb",translate(V3(2.97f,3.1f,-3.44f))*rotY(PI+.7f*i)*scale(V3(1.3f)),i);}k.put("litter",translate(V3(2.1f,.01f,-1.2f)),2);
  // outside the window: yard, fence, bare tree; ground y=0
  for(int x=4;x<13;x++)for(int z=-9;z<6;z++){k.block((hash3(x,0,z,3)%4)?"grass":"path",x,-1,z);k.put("deadblades",translate(V3(x+.5f,0,z+.5f))*rotY((hash3(x,1,z,3)&3)*PI/2),x*31+z);}for(int z=-8;z<5;z++)k.put("fence",translate(V3(7.6f,0,z+.5f))*rotY(PI/2),z+20);k.put("deadtree",translate(V3(10.3f,0,1.8f))*rotY(2),1);k.put("deadtree",translate(V3(11.5f,0,-6.4f))*rotY(4)*scale(V3(1.2f)),2);
  A.window=V3(3.5f,2,-1.5f);A.wall=V3(-3,1.6f,-1.25f);
  Light m;m.type=L_SUN;m.dir=normalize(V3(-.87f,-.352f,-.25f));m.radius=.016f;m.power=MOON*3.8f;m.volume=.45f;S.addLight(m);
  Light f;f.pos=V3(5.3f,2.55f,-1.0f);f.radius=.8f;f.power=V3(.42f,.64f,1.f)*34.f;f.volume=.03f;S.addLight(f); // skylight through the window: soft cold fill on bed and -X wall
  f.pos=V3(6.3f,2.9f,-6.3f);f.radius=.8f;f.power=V3(.42f,.64f,1.f)*240.f;f.volume=.02f;S.addLight(f); // and slanting in onto the door wall
  f.pos=V3(.6f,2.75f,.9f);f.radius=.45f;f.power=V3(.42f,.62f,1.f)*4.0f;f.volume=0;S.addLight(f); // bounce helper so that no corner is pure black
  Light c;c.type=L_SPOT;c.pos=V3(1.7f,3.25f,7.9f);c.dir=normalize(V3(-.32f,-.40f,-1.f));c.radius=.10f;c.cosIn=.93f;c.cosOut=.70f;c.power=V3(.42f,.62f,1.f)*36.f;c.volume=.05f;S.addLight(c); // seen only once the door opens
  c=Light();c.pos=V3(1.2f,3.2f,6.1f);c.radius=.14f;c.power=V3(.40f,.62f,1.f)*5.f;c.volume=.05f;S.addLight(c); // corridor: rim from above/behind and a dim end wall to stand out against
  Env&e=S.env;e.zenith=V3(.006f,.011f,.024f);e.horizon=V3(.016f,.028f,.054f);e.stars=1;e.moonDir=-m.dir;e.moonSize=.028f;e.moonCol=V3(1.f,1.05f,1.1f)*6;e.fog=.026f;e.fogHeight=30;e.fogAlbedo=V3(.8f,.87f,1);e.fogAniso=.5f;e.fogAmbient=V3(.0010f,.0014f,.0024f);e.fogNoise=.7f;e.wind=V3(.03f,.01f,.02f);
  S.post.exposure=2.1f;return A;}
// ============================================================ CAVE MOUTH (exterior)
// Mouth: x[-2,2], y[0,3.5] in the plane z=0, facing +Z; tunnel runs back to z=-9 and ends in absolute black.
Anchors buildCave(Scene&S){Kit k(S);Anchors A;BlockMap w;
  auto top=[&](int x,int z){float ax=std::fabs(x+.5f),n=fbm3(V3(x*.30f,0,z*.30f),3,15);float front=-.6f+ax*ax*.030f+2.2f*(fbm3(V3(x*.45f,3,0),2,16)-.5f)*smooth(2.2f,4,ax);float d=front-z;if(d<0)return -1;float h=4.6f+std::min(4.2f,d*.8f)+3.2f*(n-.5f)-smooth(4.f,9.f,ax)*2.2f;if(ax<2)h=std::max(h,5.f);return int(h);};
  for(int z=-12;z<4;z++)for(int x=-11;x<11;x++){int t=top(x,z);if(t<0)continue;float ax=std::fabs(x+.5f);for(int y=0;y<=t;y++){int lim=ax<1?4:ax<2?3:0;if(z>=-9&&y<lim)continue;float n=noise3(V3(x,y,z)*.6f,19);w.set(x,y,z,y==t?(n<.55f||(z>-5&&ax<8)?"rockmoss":"grass"):(n<.30f?"rockmoss":n<.38f?"mossy":"rock"),y==t?-1:-2);}}
  for(int z=-12;z<0;z++)for(int x=-3;x<3;x++){w.set(x,-1,z,z<-8?"void":"rock",-2);w.set(x,-2,z,"void",0);}for(int x=-3;x<3;x++)for(int y=0;y<5;y++){w.set(x,y,-10,"void",0);w.set(x,y,-11,"void",0);}
  std::map<std::pair<int,int>,float> gy;auto gt=[&](int x,int z){float p=std::fabs(x+.5f-1.2f*std::sin(z*.35f));float n=fbm3(V3(x*.4f,0,z*.4f),2,31);return p<1.3f+n?1:0;};
  for(int z=-3;z<15;z++)for(int x=-11;x<11;x++){if(z<0&&std::abs(x+.5f)<2)continue;int p=gt(x,z);w.set(x,-1,z,p?"path":"grass");gy[{x,z}]=(H(x,2,z,4)-.5f)*.05f-(p?.05f:0);}
  w.emit(k,V3(0),nullptr,[&](int x,int y,int z){if(y==-1)return V3(0,gy.count({x,z})?gy[{x,z}]:-.04f,0);float ax=std::fabs(x+.5f);if(z>-2&&y<5&&ax<6)return V3(0,0,H(x,y,z,2)*.30f);return V3(0,(H(x,y,z,2)-.5f)*.06f,0);},[&](int,int y,int){return y==-1?V3(.8f):V3(1);});
  for(int z=0;z<14;z++)for(int x=-10;x<10;x++){uint32_t h=hash3(x,5,z,6);V3 c(x+.5f,gy[{x,z}],z+.5f);if(!gt(x,z)){k.put("deadblades",translate(c)*rotY((h&3)*PI/2)*scale(V3(1,.8f+.6f*Hs(h),1)),h,instTint(h,.25f));if(h01(h)<.55f)k.put("deadtuft",translate(c+V3(.4f*(Hs(h)-.5f),0,.4f*(Hs(h+1)-.5f))),h);}else{k.put("pebbles",translate(c+V3(0,-.01f,0)),h);if(h01(h)<.4f)k.put("pebbles",translate(c+V3(0,-.01f,0))*rotY(1),h+1);if(h01(h)<.3f)k.put("deadtuft",translate(c+V3(.6f*(Hs(h)-.5f),-.02f,.6f*(Hs(h+1)-.5f)))*scale(V3(.6f)),h);}if(h01(hashu(h))<.35f)k.put("litter",translate(c+V3(0,.012f,0)),h);}
  // broken lip of the mouth: half-size boulders along the arch and jambs
  for(int i=0;i<30;i++){float a=PI*i/29.f;float px=2.12f*std::cos(a),py=.05f+3.62f*std::pow(std::sin(a),.75f);uint32_t h=hash3(i,8,8,3);float s=.38f+.48f*Hs(h);k.put(h%4==0?"rockmoss":"rock",translate(V3(px+(px>0?.16f:-.16f)*Hs(h+1),py+.1f*Hs(h+4),-.15f+.42f*(Hs(h+2)-.5f)))*rotY((Hs(h+3)-.5f)*.7f)*rotZ((Hs(h+5)-.5f)*.7f)*scale(V3(s)),h);}
  for(int i=0;i<13;i++){uint32_t h=hash3(i,9,8,3);k.put("spike",translate(V3(-1.6f+3.2f*Hs(h),3.75f-.35f*std::fabs(-1.6f+3.2f*Hs(h))*.6f,-.3f-3.2f*Hs(h+1)))*rotY(Hs(h)*6)*scale(V3(.32f+.4f*Hs(h+2))),h);}for(int i=0;i<8;i++){uint32_t h=hash3(i,10,8,3);float sd=(i&1)?1:-1;k.put("spike",translate(V3(sd*(1.75f+.4f*Hs(h)),-.05f,.35f-2.2f*Hs(h+1)))*rotX(PI)*scale(V3(.35f+.45f*Hs(h+2))),h);}
  for(int i=0;i<22;i++){uint32_t h=hash3(i,11,8,3);float sd=(i&1)?1:-1;float s=.18f+.4f*Hs(h+3);k.put("rock",translate(V3(sd*(2.3f+4.f*Hs(h)),s*.35f,.6f+2.6f*Hs(h+1)))*rotY(Hs(h+2)*6)*rotX(Hs(h+5))*scale(V3(s)),h);}
  for(int i=0;i<9;i++){uint32_t h=hash3(i,12,8,3);float x=-4.2f+i*1.05f;if(std::fabs(x)<1)x+=.2f;k.put("ivy",translate(V3(x,3.9f+.8f*Hs(h),.52f+.03f*x*x))*rotY((Hs(h)-.5f)*.5f),h,V3(.8f,.7f,.5f));}
  // trees
  auto tr=[&](V3 p,float a,float s,uint32_t v){A.props.push_back(k.put("deadtree",translate(p)*rotY(a)*scale(V3(s)),v));};tr({-4.1f,0,2.6f},.6f,1.05f,1);tr({4.7f,0,3.6f},2.7f,1.1f,2);tr({-6.8f,0,6.2f},4.f,1.2f,3);tr({7.2f,0,1.4f},1.2f,1.1f,4);tr({2.9f,5.9f,-2.6f},3,.7f,5);tr({-3.5f,5.6f,-3.4f},5,.75f,6);
  // shoes and toys
  for(int i=0;i<17;i++){uint32_t h=hash3(i,13,8,3);float z=7.5f-i*.52f;k.put("shoe",translate(V3(1.2f*std::sin(z*.35f)+(Hs(h)-.5f)*2.3f,z<0?.0f:-.02f,z))*rotY(Hs(h+1)*6.3f)*rotZ(Hs(h+2)<.3f?1.4f:0),h);}
  A.props.push_back(k.put("toybear",translate(V3(-1.25f,-.02f,2.05f))*rotY(.35f),1));A.props.push_back(k.put("ball",translate(V3(1.15f,-.02f,3.3f)),1));A.props.push_back(k.put("toyhorse",translate(V3(1.55f,.10f,1.35f))*rotZ(1.45f)*rotY(.6f),1));k.put("bucket",translate(V3(-2.2f,.12f,3.7f))*rotZ(1.5f)*rotY(.5f),2);for(int i=0;i<4;i++)k.put("toyblock",translate(V3(-.75f+.62f*i*(i&1?1:.55f),-.03f,2.3f+.75f*Hs(i+3)))*rotY(i*1.3f)*rotZ(i==2?PI/2:0),i,V3(.6f));
  addLantern(k,A,V3(2.35f,.27f,2.45f),1.5f,SICK,.95f,.5f,3);
  {Light f;f.type=L_SUN;f.dir=normalize(V3(-.35f,-.70f,-.62f));f.radius=.5f;f.power=V3(.42f,.62f,1.f)*.55f;f.volume=0;S.addLight(f);} // soft sky fill
  A.caveMouth=V3(0,1.75f,0);A.wall=V3(2.0f,1.9f,.35f);
  Light m;m.type=L_SUN;m.dir=normalize(V3(.80f,-.50f,-.26f));m.radius=.022f;m.power=MOON*6.f;m.volume=.10f;S.addLight(m);
  Env&e=S.env;e.zenith=V3(.011f,.019f,.040f);e.horizon=V3(.024f,.040f,.075f);e.stars=1;e.moonDir=-m.dir;e.moonCol=V3(1.f,1.05f,1.1f)*6;e.fog=.035f;e.fogHeight=3.5f;e.fogAlbedo=V3(.75f,.85f,1);e.fogAniso=.4f;e.fogAmbient=V3(.0006f,.0011f,.0024f);e.fogNoise=.8f;
  S.post.exposure=2.9f;return A;}
// ============================================================ TEA PARTY (inside the cave)
// x[-4.5,4.5] z[-4,6], ceiling ~y=4.2. Table centred at the origin, 1.63 x 1.25, top y=.8125. Shadow wall is the plane z~-3.9.
// lanternLights: 0 key candle (-.12,1.19,.40), 1 fat candle, 2 candle by the left wall, 3 spot that belongs to the key flame and paints the wall: switch 0 and 3 together (and flames[0]).
Anchors buildTea(Scene&S){Kit k(S);Anchors A;BlockMap w;
  for(int z=-5;z<7;z++)for(int x=-6;x<6;x++){w.set(x,-2,z,"void",0);w.set(x,-1,z,(H(x,1,z,2)<.4f)?"path":"rock",-1);w.set(x,4,z,"rock",-2);w.set(x,5,z,"void",0);}
  for(int y=0;y<5;y++){for(int x=-6;x<6;x++)w.set(x,y,-5,y==0&&H(x,y,0,3)<.4f?"rockmoss":"rock",-2);for(int z=-5;z<7;z++){w.set(-6,y,z,"rock",-2);w.set(5,y,z,"rock",-2);}}
  w.emit(k,V3(0),nullptr,[&](int x,int y,int z){if(y==-1)return V3(0,(H(x,3,z,2)-.5f)*.07f-.02f,0);if(y==4)return V3(0,.18f+(H(x,3,z,5)-.5f)*.35f,0);if(z==-5)return V3(0,0,.03f+(H(x,y,7,5)-.5f)*.14f);return V3(x<0?.35f*H(x,y,z,5):-.35f*H(x,y,z,5),0,0);},[&](int,int y,int z){return z==-5?V3(3.8f,3.5f,3.2f):(y==-1?V3(1.1f):V3(1));});
  for(int i=0;i<44;i++){uint32_t h=hash3(i,20,8,3);float x=-4.6f+9.2f*Hs(h),z=-3.2f+8.5f*Hs(h+1);float s=.35f+.7f*Hs(h+2);if(std::fabs(x)<2.2f&&z<1.f)s*=.5f;k.put("spike",translate(V3(x,4.28f,z))*rotY(Hs(h+3)*6)*scale(V3(s)),h);}
  for(int i=0;i<34;i++){uint32_t h=hash3(i,21,8,3);float e=Hs(h),sd=(i&1)?1:-1;V3 p(sd*(3.6f+.9f*Hs(h+1)),-.05f,-3.4f+7.5f*e);k.put("spike",translate(p)*rotX(PI)*scale(V3(.4f+.9f*Hs(h+2)*Hs(h+3))),h);float s=.2f+.5f*Hs(h+4);k.put(h%3?"rock":"rockmoss",translate(V3(sd*(3.3f+1.3f*Hs(h+5)),s*.3f,-3.5f+7.5f*Hs(h+6)))*rotY(Hs(h+7)*6)*scale(V3(s)),h);}
  for(int i=0;i<40;i++){uint32_t h=hash3(i,22,8,3);k.put("pebbles",translate(V3(-4+8*Hs(h),-.03f,-3.5f+7*Hs(h+1)))*rotY(Hs(h)*6),h);}for(int i=0;i<4;i++){V3 c(-3+2.1f*i+(i==3)*.5f,-.045f,2.5f-(i%2)*4.6f);k.put("puddle",translate(c)*scale(V3(1.3f,1,1.1f)),i);}
  k.put("rug",translate(V3(0,.015f,.05f))*rotY(PI/2+.06f)*scale(V3(1.5f,1,1.45f)),1,V3(.9f));
  A.props.push_back(k.put("table",translate(V3(0)),0));A.tableTop=V3(0,.8125f,0);
  auto ch=[&](float x,float z,float yaw,uint32_t s){Xf b=translate(V3(x,.02f,z))*rotY(yaw);A.props.push_back(k.put("chair",b,s));A.chairs.push_back(b*translate(V3(0,.4375f+.125f-.675f,-.06f)));}; // PersonPose.root for a sitter: hip on the seat, faces the table
  ch(-1.18f,.05f,PI/2-.08f,0);ch(1.20f,-.02f,-PI/2+.10f,1);ch(-.05f,-1.02f,.06f,2);ch(.72f,1.10f,PI+.38f,3);
  float T=.8125f;for(int i=0;i<4;i++){V3 p[4]={{-.55f,T,.05f},{.56f,T,-.05f},{-.02f,T,-.42f},{.42f,T,.44f}};k.put("plate",translate(p[i])*rotY(i),i);k.put("cup",translate(p[i]+V3(i==0?.02f:(i==1?-.02f:.02f),.014f,0))*rotY(i*1.7f+.5f)*rotX(i==3?0:0),i);}
  k.put("teapot",translate(V3(.16f,T,.02f))*rotY(.5f)*scale(V3(.9f)),1);k.put("apple",translate(V3(-.22f,T+.082f,-.18f)),1);k.put("toybear",translate(V3(-.33f,T,-.40f))*rotY(.35f)*scale(V3(.62f)),1);
  addCandle(k,A,V3(-.12f,T,.40f),"candle",1,3.0f,.024f,true,1.15f); // KEY: front of the table, throws everything behind it on the wall
  addCandle(k,A,V3(.30f,T,-.38f),"candlefat",3,.40f);addCandle(k,A,V3(-3.55f,.42f,-1.9f),"candlefat",5,.9f,.02f,false);k.put("rock",translate(V3(-3.55f,.12f,-1.9f))*scale(V3(.6f)),4);
  A.props.push_back(k.put("toyhorse",translate(V3(1.75f,0,1.5f))*rotY(-2.2f)*scale(V3(1.3f)),1));A.props.push_back(k.put("ball",translate(V3(-1.35f,.0f,1.45f)),1));for(int i=0;i<7;i++)k.put("toyblock",translate(V3(-2.0f+.24f*(i%3)+.05f*i,.0f+(i>4?.167f:0),1.0f+.22f*(i%2)))*rotY(i*.8f),i);k.put("toybear",translate(V3(2.35f,-.02f,.3f))*rotY(-1.9f),2);for(int i=0;i<9;i++){uint32_t h=hash3(i,23,8,3);k.put("shoe",translate(V3((i&1?1:-1)*(2.f+1.4f*Hs(h)),-.02f,-2.8f+5*Hs(h+1)))*rotY(Hs(h+2)*6),h);}
  // bunting: a sagging rope with rags, above the table and clear of the shadow wall's centre
  {V3 a(-4.7f,3.5f,.8f),b(4.7f,3.6f,-.2f),p=a;for(int i=1;i<=18;i++){float t=i/18.f;V3 q=lerp(a,b,t)-V3(0,.55f*4*t*(1-t),0);V3 d=q-p;float L=length(d);d=d/L;V3 x=normalize(cross(d,V3(0,0,1)));Xf m;m.X=x;m.Y=d*(L*1.01f);m.Z=cross(x,d);m.T=p;k.put("rope",m,i);if(i%2==0&&std::abs(i-9)>3)k.put("laundry",translate(q)*scale(V3(.42f,.42f,.7f)),i);p=q;}}
  A.wall=V3(0,2.1f,-3.9f);A.caveMouth=V3(0,1.7f,7);
  Light q;q.type=L_SPOT;q.pos=V3(-.12f,1.19f,.40f);q.radius=.026f;q.dir=normalize(V3(.03f,.20f,-1.f));q.cosIn=.80f;q.cosOut=.50f;q.power=CANDLE*15.f;q.volume=.10f; // same flame as the KEY candle, but only its backwards/upwards half: paints the shadow wall
  A.lanternLights.push_back(S.addLight(q));A.lanternBase.push_back(q.power);A.lanternPhase.push_back(A.lanternPhase[0]);
  Light c;c.type=L_SPOT;c.pos=V3(3.6f,3.6f,6.5f);c.dir=normalize(V3(-.55f,-.42f,-1.f));c.radius=.35f;c.cosIn=.9f;c.cosOut=.55f;c.power=V3(.42f,.62f,1.f)*20.f;c.volume=.12f;S.addLight(c); // thin moonlight from the way out: cold rim, no visible shadow
  Env&e=S.env;e.zenith=V3(.0004f,.0006f,.0012f);e.horizon=V3(.0006f,.0009f,.0018f);e.stars=0;e.moonCol=V3(0);e.fog=.030f;e.fogHeight=30;e.fogAlbedo=V3(.9f,.88f,.85f);e.fogAniso=.35f;e.fogAmbient=V3(.0006f,.0007f,.0010f);e.fogNoise=.7f;e.wind=V3(.04f,.02f,0);
  S.post.exposure=2.0f;return A;}
}
