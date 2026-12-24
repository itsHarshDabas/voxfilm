// Block library: 16x16x16-texel blocks, 1-texel margin so moss / shingles / chips may stand proud of the cube.
#include "env_kit.h"
namespace vf::envk {
static Grid blk(){return Grid(18,18,18,TX,V3(-.5f-TX));}
static int dep(int x,int y,int z){int a=std::min({x-1,y-1,z-1,16-x,16-y,16-z});return a;} // 0 = outermost layer of the cube
// one wood texel: streaky grain along the board, knots, recessed grain lines
Vx woodVx(int al,int row,int lay,uint32_t s,V3 base,uint8_t mt){
  float st=noise3(V3(al*.16f,row*1.f+.5f,lay*.35f),s),st2=noise3(V3(al*.45f,row*1.7f,lay*.8f+9),s+3);float t=st*.65f+st2*.35f;int q=int(clampf((t-.22f)/.56f,0,.999f)*5);
  static const float m[5]={.50f,.74f,.95f,1.13f,1.34f};static const float hh[5]={-.34f,-.12f,0,.06f,.14f};V3 c=base*m[q];if(q==0)c=c*V3(.95f,.9f,.85f);return vx(mt,c,hh[q],q==0?.7f:1);}
static Mesh planks(uint32_t s,const int*mat,V3 base,int bh){Grid g=blk();
  g.box(1,1,1,17,17,17,[&](int x,int y,int z){int d=dep(x,y,z);if(d>1)return vx(M_WOODX,base,0);bool top=(y==1||y==16)&&!(z==1||z==16);bool side=(x==1||x==16)&&!top&&!(z==1||z==16);
    int al=side?z:x,row=top?z-1:y-1;int b=row/bh,r=row%bh;uint32_t bs=hash3(b,top?7:3,side?1:0,s);Vx q=woodVx(al+int(bs&63),r+b*13,d,bs,base*(.78f+.44f*h01(bs)),side?M_WOODZ:M_WOODX);
    float bow=(h01(hashu(bs+5))-.5f)*.34f;q.h+=bow;q.g=1+bs%250;int joint=int(bs>>9)%28+3; bool gap=r==0,jt=(al==joint);
    if(gap||jt){q.g=0;q.c=q.c*.30f;q.h=-.75f;q.k=.45f;if(H(x,y,z,s+4)<.18f&&d==0&&gap)q.m=0;}
    else if((std::abs(al-joint)==2)&&(r==1||r==bh-1)&&d==0){q=vx(M_IRON,V3(.16f,.15f,.15f),.18f,1);} // nail heads either side of the butt joint
    return q;});
  // splinter chips off the long arrises
  for(int i=0;i<10;i++){int x=1+hash3(i,1,0,s)%16,y=hash3(i,2,0,s)%2?1:16,z=hash3(i,3,0,s)%2?1:16;g.at(x,y,z).m=0;}
  return voxMesh(g,mat,{.2f,.12f,1,1,s});}
static const V3 OAK(.255f,.158f,.078f),DOAK(.088f,.052f,.027f);
static Reg r1("plank",5,[](uint32_t s,const int*m){return planks(s,m,OAK*.82f,4);}),r2("dplank",5,[](uint32_t s,const int*m){return planks(s,m,DOAK,4);}),r2b("floor",6,[](uint32_t s,const int*m){return planks(s,m,V3(.17f,.095f,.045f),8);});
// 3-D Voronoi stones: consistent round the block's edges. style 0 = wall cobble, 1 = street setts (big, polished domes), 2 = mossy
static Mesh cobble(uint32_t s,const int*mat,int style){Grid g=blk();float cell=style==1?7.2f:6.0f;V3 dark(.060f,.062f,.068f);
  static const V3 pc[6]={{.115f,.118f,.128f},{.165f,.165f,.172f},{.215f,.212f,.212f},{.140f,.130f,.118f},{.185f,.170f,.150f},{.100f,.108f,.124f}};
  auto near=[&](V3 p,float&d1,float&d2,uint32_t&id){d1=d2=1e9;int cx=int(std::floor(p.x/cell)),cy=int(std::floor(p.y/cell)),cz=int(std::floor(p.z/cell));for(int k=-1;k<=1;k++)for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){uint32_t h=hash3(cx+i,cy+j,cz+k,s);V3 c((cx+i+.15f+.7f*h01(h))*cell,(cy+j+.15f+.7f*h01(hashu(h+1)))*cell,(cz+k+.15f+.7f*h01(hashu(h+2)))*cell);float d=length((p-c)*V3(1,1.12f,1));if(d<d1){d2=d1;d1=d;id=h;}else if(d<d2)d2=d;}};
  g.box(1,1,1,17,17,17,[&](int x,int y,int z){int d=dep(x,y,z);if(d>2)return vx(M_STONE,dark,0);float d1,d2;uint32_t id=0;near(V3(x,y,z)+V3(.5f),d1,d2,id);float e=d2-d1;
    if(e<1.05f){if(d==0)return Vx();return vx(M_DIRT,dark*(.6f+.6f*H(x,y,z,s+1)),-.1f-.3f*H(x,y,z,s+2),.42f);}
    V3 c=pal(pc,6,h01(hashu(id+3)))*(style==1?.52f:.85f);float t=noise3(V3(x,y,z)*.55f,s+5)*.6f+H(x,y,z,s+6)*.4f;int q=int(clampf(t*1.2f-.1f,0,.99f)*4);static const float mm[4]={.78f,.93f,1.06f,1.22f};c=c*mm[q];float dome=std::min(1.f,(e-1.05f)/4.6f);
    float h=-.62f+1.05f*std::sqrt(dome)+(h01(hashu(id+4))-.5f)*.35f+(q-1.5f)*.04f;Vx r=vx(M_STONE,c,h,.55f+.45f*dome);r.g=1+id%250;return r;});
  if(style==2||(style==1&&s%3==0))for(int z=0;z<18;z++)for(int y=0;y<18;y++)for(int x=0;x<18;x++){bool shell=dep(x,y,z)==-1||(dep(x,y,z)==0&&!g.solid(x,y,z));if(!shell)continue;float n=fbm3(V3(x,y,z)*.19f,2,s+50);bool nb=false;for(int a=0;a<3;a++)for(int e=-1;e<2;e+=2){int p[3]={x,y,z};p[a]+=e;const Vx*q=g.get(p[0],p[1],p[2]);nb|=q&&q->m!=M_LEAF;}if(!nb)continue;
      bool inner=dep(x,y,z)==0;float th=style==2?(inner?.50f:.60f):(inner?.56f:9);if(n+.10f*H(x,y,z,s+51)>th)g.at(x,y,z)=vx(M_LEAF,lerp(V3(.028f,.042f,.010f),V3(.085f,.105f,.022f),H(x,y,z,s+52)),-.35f+.5f*H(x,y,z,s+53),inner?.7f:1);}
  return voxMesh(g,mat,{.24f,.15f,1,1.2f,s});}
// street setts: a fine (1/32) height field of worn, domed, individually tilted stones; colour still quantised per 1/16 texel
// A continuous 6x6-block tile (stones run across block borders), delivered as 36 one-block meshes: use Kit::tile("pave",x,z). Shallow basins hold standing water.
static Mesh setts(uint32_t sd,const int*mat){const int n=32,D=16,PT=6*n;const float T2=1.f/32;const int idx=(sd-101)/7919,ox=idx%6*n,oz=idx/6*n;const uint32_t s=4711;Grid g(n,D,n,T2,V3(-.5f,.5f-(D-4)*T2,-.5f));const float cell=12.f;const int NC=PT/12;auto wr=[](int a,int m){return ((a%m)+m)%m;};
  static const V3 pc[6]={{.040f,.042f,.048f},{.060f,.060f,.064f},{.078f,.076f,.076f},{.052f,.047f,.042f},{.068f,.061f,.053f},{.034f,.038f,.046f}};struct Q{float t;V3 c;uint8_t m,g;float k;};std::vector<Q> f((n+2)*(n+2));
  for(int zz=-1;zz<=n;zz++)for(int xx=-1;xx<=n;xx++){int x=xx+ox,z=zz+oz;float px=2*PI*x/PT,pz=2*PI*z/PT;V3 p(x+.5f,0,z+.5f);p.x+=1.1f*std::sin(px*13+pz*7)+.8f*std::sin(pz*23+1);p.z+=1.1f*std::sin(pz*11-px*9+2)+.8f*std::sin(px*19+3);float d1=1e9,d2=1e9;uint32_t id=0;V3 c1;int cx=int(std::floor(p.x/cell)),cz=int(std::floor(p.z/cell));
    for(int k=-1;k<=1;k++)for(int i=-1;i<=1;i++){uint32_t h=hash3(wr(cx+i,NC),0,wr(cz+k,NC),s);float row=((cz+k)&1)?.5f:0;V3 c((cx+i+.16f+.55f*h01(h)+row*.3f)*cell,0,(cz+k+.2f+.6f*h01(hashu(h+1)))*cell);float d=length((p-c)*V3(1,1,1.15f));if(d<d1){d2=d1;d1=d;id=h;c1=c;}else if(d<d2)d2=d;}
    float e=d2-d1;Q q;int X=wr(x,PT)/2,Z=wr(z,PT)/2;float t=noise3(V3(X*.6f,0,Z*.6f),s+5)*.6f+H(X,3,Z,s+6)*.4f;int lv=int(clampf(t*1.2f-.1f,0,.99f)*4);static const float mm[4]={.76f,.93f,1.08f,1.26f};
    float bas=std::sin(2*px+pz+1)+std::sin(px-3*pz+2.1f)+std::sin(3*px+2*pz+4)+.5f*std::sin(9*px+5*pz)+.4f*std::sin(7*px-11*pz+1);float sink=3.0f*smooth(.85f,1.75f,bas);
    if(e<1.9f){q.t=D-4-2.1f+1.1f*H(wr(x,PT),1,wr(z,PT),s)-(1.9f-e)*.3f;q.c=V3(.022f,.019f,.016f)*(.6f+.8f*H(x,2,z,s));q.m=M_DIRT;q.g=0;q.k=.45f;if(sink<.5f&&std::sin(4*px-2*pz)+std::sin(3*pz+5*px+2)+.8f*std::sin(13*px+3*pz)>.95f){q.m=M_LEAF;q.c=lerp(V3(.016f,.026f,.008f),V3(.045f,.058f,.016f),H(x,4,z,s));q.t+=1.3f*H(wr(x,PT),5,wr(z,PT),s)+.4f;q.k=.8f;}}
    else{float dome=std::min(1.f,(e-1.9f)/9.f);V3 r=p-c1;q.t=D-4-1.7f+2.45f*std::sqrt(dome)+(Hs(id+4)-.5f)*1.3f+(r.x*(Hs(id+5)-.5f)+r.z*(Hs(id+6)-.5f))*.14f+(noise3(V3(wr(x,PT)*.33f,2,wr(z,PT)*.33f),s+8)-.5f)*.55f;float w=std::fabs(noise3(V3(x*.16f,5,z*.16f),s+9)-.5f);if(w<.012f&&Hs(id+7)<.45f)q.t-=.9f;q.c=pal(pc,6,Hs(id+3))*mm[lv]*1.12f;q.m=M_STONE;q.g=1+id%250;q.k=.55f+.45f*dome;}
    q.t-=sink;f[(zz+1)*(n+2)+xx+1]=q;}
  for(int z=0;z<n;z++)for(int x=0;x<n;x++){Q&q=f[(z+1)*(n+2)+x+1];int y=int(std::floor(q.t));for(int j=0;j<=std::min(y,D-1);j++){Vx v=vx(q.m,q.c,j==y?q.t-y-.5f:0,j==y?q.k:.5f);v.g=q.g;g.at(x,j,z)=v;}}
  return voxMesh(g,mat,{.24f,.16f,1,.5f,s+idx,.10f});}
static Reg r3("cobble",6,[](uint32_t s,const int*m){return cobble(s,m,0);}),r4("pave",36,[](uint32_t s,const int*m){return setts(s,m);}),r5("mossy",5,[](uint32_t s,const int*m){return cobble(s+77,m,2);});
// weathered stone / cave rock: stacked strata, chipped steps, cracks
static Mesh rock(uint32_t s,const int*mat,bool cave,bool moss=false){Grid g=blk();V3 a=cave?V3(.058f,.060f,.070f):V3(.150f,.152f,.160f);
  auto carve=[&](int x,int y,int z){float n=fbm3(V3(x*.16f,y*(cave?.34f:.22f),z*.16f),3,s);float w=std::fabs(noise3(V3(x,y*1.4f,z)*.21f,s+8)-.5f);int d=0;if(n<.43f)d=1;if(n<.35f&&cave)d=2;if(w<.028f)d+=1;return d;};
  g.box(1,1,1,17,17,17,[&](int x,int y,int z){int d=dep(x,y,z),c=carve(x,y,z);if(d<c)return Vx();if(d>4)return vx(M_ROCK,a,0);float t=noise3(V3(x*.35f,y*.9f,z*.35f),s+2)*.6f+H(x,y,z,s+3)*.4f;int q=int(clampf(t*1.25f-.12f,0,.99f)*5);static const float mm[5]={.55f,.78f,.98f,1.18f,1.5f};
    // facets: anisotropic Voronoi plates share one tilted plane, so the rock reads as split slabs and not as a grid
    float d1=1e9;uint32_t id=0;V3 dir;V3 cs(4.6f,3.1f,4.6f),pp((x+.5f)/cs.x,(y+.5f+1.2f*noise3(V3(x*.3f,0,z*.3f),s+6))/cs.y,(z+.5f)/cs.z);int cx=int(std::floor(pp.x)),cy=int(std::floor(pp.y)),cz=int(std::floor(pp.z));for(int k=-1;k<=1;k++)for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){uint32_t h=hash3(cx+i,cy+j,cz+k,s+40);V3 q2(cx+i+h01(h),cy+j+h01(hashu(h+1)),cz+k+h01(hashu(h+2)));float dd=length(pp-q2);if(dd<d1){d1=dd;id=h;dir=pp-q2;}}
    float tl=dot(dir,V3(Hs(id)-.5f,Hs(id+1)-.5f,Hs(id+2)-.5f))*1.5f;Vx r=vx(cave?M_ROCK:M_STONE,a*(mm[q]*.55f+.45f)*(.72f+.56f*Hs(id+5))*(1-.16f*c),clampf(tl+(Hs(id+3)-.5f)*.8f,-.7f,.7f)+(H(x,y,z,s+4)-.5f)*.07f,1-.12f*c);r.g=1+id%250;return r;});
  if(moss)for(int z=0;z<18;z++)for(int y=0;y<18;y++)for(int x=0;x<18;x++)if(!g.solid(x,y,z)&&g.solid(x,y-1,z)&&g.at(x,y-1,z).m!=M_LEAF&&fbm3(V3(x,y,z)*.17f,2,s+60)+.12f*H(x,y,z,s+61)>.48f)g.at(x,y,z)=vx(M_LEAF,lerp(V3(.024f,.034f,.010f),V3(.07f,.082f,.022f),H(x,y,z,s+62)),-.4f+.5f*H(x,y,z,s+63));
  return voxMesh(g,mat,{.24f,.15f,1,1.15f,s});}
static Reg r6("stone",5,[](uint32_t s,const int*m){return rock(s,m,false);}),r7("rock",7,[](uint32_t s,const int*m){return rock(s+9,m,true);}),r7b("rockmoss",5,[](uint32_t s,const int*m){return rock(s+19,m,true,true);});
static Mesh sbrick(uint32_t s,const int*mat){Grid g=blk();g.box(1,1,1,17,17,17,[&](int x,int y,int z){int d=dep(x,y,z);if(d>2)return vx(M_STONE,V3(.1f),0);bool sx=(x==1||x==16);int u=(sx?z:x)-1,v=((y==1||y==16)?z:y)-1;int row=v/8,r=v%8;int uu=u+(row?8:0);int b=uu/16,c=uu%16;bool m=r==0||c==0;
    if(m)return d==0?Vx():vx(M_DIRT,V3(.045f),-.2f,.4f);uint32_t bs=hash3(b,row,sx,s);float t=noise3(V3(x,y,z)*.5f,s+2)*.5f+H(x,y,z,s+3)*.5f;int q=int(t*3.99f);float e=std::min({r-1,7-r,c-1,15-c})/2.f;Vx r9=vx(M_STONE,V3(.150f,.150f,.155f)*(.75f+.4f*h01(bs))*(.72f+.2f*q),-.35f+.45f*std::min(1.f,e)+(q-1.5f)*.07f);r9.g=1+bs%250;return r9;});
  return voxMesh(g,mat,{.24f,.14f,1,1,s});}
static Reg r8("sbrick",4,sbrick);
// packed dirt + gravel path; also grass-topped soil
static Mesh dirt(uint32_t s,const int*mat,int kind){Grid g=blk();static const V3 dc[5]={{.040f,.026f,.016f},{.062f,.040f,.025f},{.080f,.054f,.034f},{.098f,.068f,.044f},{.12f,.088f,.060f}};
  g.box(1,1,1,17,17,17,[&](int x,int y,int z){int d=dep(x,y,z);float t=noise3(V3(x,y,z)*.42f,s)*.5f+H(x,y,z,s+1)*.5f;int q=int(t*4.99f);float n=fbm3(V3(x,y,z)*.2f,2,s+7);if(d==0&&y==16&&n<.42f)return Vx();Vx r=vx(M_DIRT,dc[q],(q-2)*.10f+(noise3(V3(x,y,z)*.7f,s+2)-.5f)*.9f,d==1?.75f:1);r.g=1+int(hash3(x/3,y/2,z/3,s)%200);return r;});
  if(kind==1)for(int i=0;i<18;i++){int x=1+hash3(i,1,3,s)%16,z=1+hash3(i,2,3,s)%16,y=16;if(!g.solid(x,y,z))y=15;float c=.035f+.075f*H(i,3,3,s);g.at(x,y+1,z)=vx(M_STONE,V3(c,c*.98f,c*.95f),-.62f+.35f*H(i,4,3,s));if(H(i,5,3,s)<.45f&&x<16)g.at(x+1,y+1,z)=vx(M_STONE,V3(c)*.9f,-.66f);}
  if(kind==2)for(int z=1;z<17;z++)for(int x=1;x<17;x++){int dr=1+int(3.4f*noise3(V3(x*.5f,0,z*.5f),s+5));for(int y=16;y>16-dr;y--)if(g.solid(x,y,z)){float t=H(x,y,z,s+9);g.at(x,y,z)=vx(M_LEAF,lerp(V3(.024f,.036f,.012f),V3(.062f,.084f,.026f),int(t*4)/3.f),-.2f+.5f*t);}if(H(x,40,z,s)<.35f&&g.solid(x,16,z))g.at(x,17,z)=vx(M_LEAF,V3(.05f,.072f,.022f),-.4f+.3f*H(x,41,z,s));}
  return voxMesh(g,mat,{.24f,.14f,1,1.2f,s});}
static Reg r9("dirt",4,[](uint32_t s,const int*m){return dirt(s,m,0);}),r10("path",5,[](uint32_t s,const int*m){return dirt(s+3,m,1);}),r11("grass",5,[](uint32_t s,const int*m){return dirt(s+5,m,2);});
// logs: deep broken bark ridges, square ring pattern on the ends. beam*: squared, adzed timber
static Mesh logm(uint32_t s,const int*mat,int kind,int axis){Grid g=blk();
  g.box(1,1,1,17,17,17,[&](int X,int Y,int Z){int p[3]={X,Y,Z};int y=p[axis],x=p[(axis+1)%3],z=p[(axis+2)%3];uint8_t wm=axis==0?M_WOODX:axis==1?M_WOODY:M_WOODZ;int rd=std::min({x-1,z-1,16-x,16-z});bool end=(y==1||y==16);
    if(rd>2&&!end)return vx(wm,DOAK,0);int ang=(x==1+rd||x==16-rd)?z+20*(x<8):x+40+20*(z<8);
    if(end&&rd>=1){int r=rd;float n=H(x,y+9,z,s);bool lt=(r%2)==0;V3 c=lt?V3(.27f,.175f,.09f):V3(.155f,.092f,.044f);if(r>=7)c=c*.55f;bool crack=std::abs(x-z)<1&&x>8&&rd>1&&(s&1);if(crack)c=c*.3f;return vx(wm,c*(.8f+.35f*n),crack?-.7f:(lt?.1f:-.14f)+(n-.5f)*.12f,crack?.4f:1);}
    if(kind==0){float n=noise3(V3(ang*.75f,y*.22f,3),s),n2=H(ang,y/3,1,s);if(rd==0&&(n<.36f))return Vx();float t=clampf((n-.36f)*1.9f+.25f*n2,0,.99f);static const V3 bc[4]={{.034f,.023f,.015f},{.056f,.039f,.026f},{.082f,.059f,.041f},{.112f,.084f,.060f}};return vx(M_BARK,bc[rd==0?int(t*4):0],rd==0?-.2f+.55f*t:-.2f,rd==0?1:.45f);}
    Vx q=woodVx(y+int(s&31),ang,rd,s,DOAK*1.05f,wm);if(H(ang/3,y/4,5,s)<.16f&&rd==0){q.h-=.35f;q.c=q.c*1.25f;}if(rd==0&&(x==1||x==16)&&(z==1||z==16)&&H(x,y/2,z,s+8)<.35f)return Vx();return q;});
  return voxMesh(g,mat,{.2f,.13f,1,1,s});}
static Reg r12("log",4,[](uint32_t s,const int*m){return logm(s,m,0,1);}),r13("beam",4,[](uint32_t s,const int*m){return logm(s+1,m,1,1);}),r14("beamx",4,[](uint32_t s,const int*m){return logm(s+2,m,1,0);}),r15("beamz",4,[](uint32_t s,const int*m){return logm(s+3,m,1,2);}),r15b("logz",3,[](uint32_t s,const int*m){return logm(s+4,m,0,2);});
// lime plaster over wattle: trowel undulation, cracks, missing patches showing woven sticks
static Mesh plaster(uint32_t s,const int*mat){Grid g=blk();V3 b(.30f,.265f,.21f);float bare=(s%3==0)?.36f:(s%3==1?.28f:.12f);
  g.box(1,1,1,17,17,17,[&](int x,int y,int z){int d=dep(x,y,z);if(d>2)return vx(M_PLASTER,b,0);float n=fbm3(V3(x,y,z)*.17f,3,s),w=std::fabs(noise3(V3(x,y,z)*.24f,s+4)-.5f);
    if(n<bare){if(d==0)return Vx();bool sx=(x<=2||x>=15);int u=sx?z:x;bool rod=(u%4)==0;bool over=((y/2+u/4)&1);return vx(sx?M_WOODZ:M_WOODX,V3(.13f,.085f,.042f)*(rod?.7f:(y&1?1.f:.65f)),(y&1)?.1f+(over?.25f:-.2f):-.3f,.6f);}
    int q=int(clampf(noise3(V3(x,y,z)*.5f,s+2)*.6f+H(x,y,z,s+3)*.4f,0,.99f)*4);bool edge=n<bare+.035f;bool cr=w<.016f;V3 c=b*(.80f+.10f*q)*(1-.30f*smooth(.5f,.72f,fbm3(V3(x*.2f,y*.08f,z*.2f),2,s+9)));Vx r=vx(M_PLASTER,cr?c*.42f:(edge?c*1.15f:c),cr?-.45f:(q-1.5f)*.035f+(n-.5f)*.9f,cr?.5f:1);r.g=cr?0:1;return r;});
  return voxMesh(g,mat,{.2f,.11f,1,1,s});}
static Reg r16("plaster",6,plaster);
// roof: a stair of split-timber shingles, two courses per step, ragged butts overhanging. Rises towards -Z... front (low) at +Z
static Mesh shingle(uint32_t s,const int*mat,int kind){Grid g(18,20,20,TX,V3(-.5f-TX,-.5f-3*TX,-.5f-TX));static const V3 sc[5]={{.030f,.027f,.030f},{.044f,.038f,.040f},{.060f,.050f,.048f},{.078f,.060f,.052f},{.052f,.052f,.062f}};
  // 4 courses, each 4 texels of rise and run: course k top at y=4(k+1)
  for(int k=0;k<4;k++)for(int x=1;x<17;x++){int u=x-1+(k&1?2:0)+(k&2?1:0);int id=u/4,c=u%4;uint32_t h=hash3(id,k,(s&1),s);int drop=1+int(h01(h)*2.6f);V3 col=sc[(h>>5)%5]*(.75f+.5f*h01(hashu(h)));int zf=17-k*4; // front plane of course
      int top=3+4*(k+1);float lift=(h01(hashu(h+2))-.5f)*.5f;
      for(int z=1;z<=zf;z++)for(int y=3;y<top;y++){bool sh=(y>=top-2)&&z>zf-6;if(sh)continue;if(z>zf-1)continue;Vx q=vx(M_WOODX,DOAK*.5f,-.2f,.6f);if(!g.solid(x,y,z))g.set(x,y,z,q);}
      if(h01(hashu(h+9))<.05f)continue; // missing shingle
      for(int z=std::max(1,zf-6);z<=zf;z++)for(int y=top-2;y<top;y++){if(c==0&&z>zf-5){g.set(x,y,z,Vx());continue;}Vx q=woodVx(z+int(h&31),x*3+k,y,h,col,M_WOODZ);q.h+=lift*.5f;g.set(x,y,z,q);}
      for(int y=top-2-drop;y<top-2;y++)if(c!=0){Vx q=woodVx(y+int(h&31),x*3+k,2,h,col*.9f,M_WOODY);q.g=1+h%250;g.set(x,y,zf,q);}}
  if(kind)for(int z=0;z<20;z++)for(int y=1;y<20;y++)for(int x=1;x<17;x++)if(!g.solid(x,y,z)&&g.solid(x,y-1,z)&&g.at(x,y-1,z).m!=M_LEAF&&fbm3(V3(x,y,z)*.16f,2,s+60)+.1f*H(x,y,z,s)>.50f)g.at(x,y,z)=vx(M_LEAF,lerp(V3(.030f,.040f,.012f),V3(.080f,.095f,.025f),H(x,y,z,s+62)),-.35f+.5f*H(x,y,z,s+63));
  return voxMesh(g,mat,{.2f,.13f,1.4f,1.6f,s});}
static Reg r17("roof",5,[](uint32_t s,const int*m){return shingle(s,m,0);}),r18("roofmoss",4,[](uint32_t s,const int*m){return shingle(s+7,m,1);});
static Reg r19("ridge",3,[](uint32_t s,const int*mat){Grid g(18,9,14,TX,V3(-.5f-TX,-.5f,-7*TX));for(int x=1;x<17;x++)for(int z=0;z<14;z++){int a=std::abs(2*z-13)/2;int top=7-a/2;for(int y=std::max(0,top-2);y<top;y++){if((x-1)%8==0&&y==top-1)continue;uint32_t h=hash3((x-1)/8,0,z<7,s);g.set(x,y,z,woodVx(x,z,y,h,V3(.05f,.042f,.042f)*(.8f+.5f*h01(h)),M_WOODX));}}return voxMesh(g,mat,{.2f,.13f,1,1.5f,s});});
// foliage: hollow shell of loose leaf chips with real holes
static Mesh leaves(uint32_t s,const int*mat,V3 a,V3 b,float dens){Grid g(20,20,20,TX,V3(-.5f-2*TX));for(int z=0;z<20;z++)for(int y=0;y<20;y++)for(int x=0;x<20;x++){int d=std::min({x,y,z,19-x,19-y,19-z});if(d>6)continue;float n=noise3(V3(x,y,z)*.42f,s);float th=d<2?.80f-.05f*d:.60f;if(n*.6f+H(x,y,z,s+1)*.4f<th-dens)continue;if(d<2&&n<.52f)continue;float t=int(H(x,y,z,s+2)*4)/3.f;g.at(x,y,z)=vx(M_LEAF,lerp(a,b,t)*(d>3?.6f:1),-.25f+.5f*H(x,y,z,s+3));}
  return voxMesh(g,mat,{.24f,.12f,1,1.3f,s});}
static Reg r20("leaves",5,[](uint32_t s,const int*m){return leaves(s,m,{.018f,.030f,.010f},{.062f,.084f,.024f},.12f);}),r21("deadleaves",3,[](uint32_t s,const int*m){return leaves(s,m,{.050f,.026f,.012f},{.13f,.066f,.024f},.02f);});
static Reg r22("ivy",4,[](uint32_t s,const int*mat){Grid g(16,20,4,TX,V3(-.5f,-.5f-4*TX,0));for(int x=0;x<16;x++){int len=int(20*noise3(V3(x*.3f,0,0),s+1)*1.25f);for(int y=19;y>19-len&&y>=0;y--)for(int z=0;z<3;z++){float n=H(x,y,z,s);if(n<(z==0?.62f:z==1?.36f:.12f))g.set(x,y,z,vx(M_LEAF,lerp(V3(.018f,.032f,.012f),V3(.060f,.088f,.026f),int(H(x,y,z,s+2)*4)/3.f),-.2f+.5f*H(x,y,z,s+3)));}}return voxMesh(g,mat,{.24f,.12f,1,1.3f,s});});
static Reg r23("void",1,[](uint32_t s,const int*mat){Grid g(4,4,4,.25f,V3(-.5f));g.box(0,0,0,4,4,4,[&](int,int,int){return vx(M_VOID,V3(0));});return voxMesh(g,mat,{.2f,.0f,0,0,s});});
// grass: real curved, tapered, folded blades
static void blade(Mesh&m,int mt,V3 r,float h,float w,float yaw,float lean,V3 c0,V3 c1){int seg=5;V3 d(std::cos(yaw),0,std::sin(yaw)),sd(-d.z,0,d.x);uint32_t o=m.P.size();for(int i=0;i<=seg;i++){float t=i/(float)seg;V3 p=r+V3(0,h*(t-.22f*t*t*lean*1.5f),0)+d*(lean*h*t*t);float ww=w*(1-t*.92f)*(.75f+.5f*t*(1-t)*2);V3 tn=normalize(V3(0,1-.44f*t*lean*1.5f,0)+d*(2*lean*t));V3 n=normalize(cross(sd,tn));for(int k=-1;k<=1;k++){m.P.push_back(p+sd*(ww*k)-n*(k==0?ww*.5f:0));m.N.push_back(normalize(n+sd*(.45f*k)));m.C.push_back(lerp(c0,c1,t));m.K.push_back(t);}}
  for(int i=0;i<seg;i++)for(int k=0;k<2;k++){uint32_t a=o+i*3+k;for(uint32_t q:{a,a+1,a+4,a,a+4,a+3})m.I.push_back(q);m.M.push_back(mt);m.M.push_back(mt);}}
static Mesh grassPatch(uint32_t s,const int*mat,int n,float hm,float rad,bool dead){Mesh m;for(int i=0;i<n;i++){uint32_t h=hash3(i,1,0,s);float a=Hs(h)*2*PI;V3 p;if(rad>0){float r=rad*std::sqrt(Hs(h+1));p=V3(r*std::cos(a),0,r*std::sin(a));}else p=V3(Hs(h+1)-.5f,0,Hs(h+2)-.5f);float cl=noise3(p*5.f+V3(9),s);if(rad<=0&&cl<.3f)continue;float ht=hm*(.45f+.9f*cl)*(.6f+.6f*Hs(h+3));float yaw=rad>0?a+Hs(h+4)-.5f:Hs(h+4)*2*PI;V3 c=dead?lerp(V3(.10f,.075f,.038f),V3(.20f,.155f,.085f),Hs(h+5)):lerp(V3(.030f,.050f,.014f),V3(.085f,.115f,.036f),Hs(h+5));if(!dead&&Hs(h+8)<.12f)c=V3(.15f,.125f,.05f);blade(m,mat[M_GRASS],p,ht,.0075f+.007f*Hs(h+6),yaw,.25f+.75f*Hs(h+7),c*.7f,c*1.25f);}return m;}
static Reg r24("blades",5,[](uint32_t s,const int*m){return grassPatch(s,m,620,.17f,0,false);}),r25("tuft",5,[](uint32_t s,const int*m){return grassPatch(s,m,110,.34f,.10f,false);}),r26("deadblades",4,[](uint32_t s,const int*m){return grassPatch(s,m,480,.21f,0,true);}),r27("deadtuft",4,[](uint32_t s,const int*m){return grassPatch(s,m,90,.46f,.09f,true);});
static Reg r28("pebbles",5,[](uint32_t s,const int*mat){Mesh m;for(int i=0;i<11;i++){float c=.03f+.07f*H(i,1,1,s);int a=1+hash3(i,2,1,s)%3,b=1,d=1+hash3(i,4,1,s)%3;Grid g(a,b,d,TX*.62f,V3(-a*TX*.31f,-TX*.30f,-d*TX*.31f));g.box(0,0,0,a,b,d,[&](int x,int y,int z){return vx(M_STONE,V3(c,c*.98f,c*.96f)*(.8f+.4f*H(x,y,z,s+i)),.1f*H(x,y,z,i));});append(m,voxMesh(g,mat,{.26f,.2f,1,1.5f,s+i}),translate(V3(H(i,5,1,s)-.5f,0,H(i,6,1,s)-.5f))*rotY(6.28f*H(i,7,1,s)));}return m;});
static Reg r29("litter",5,[](uint32_t s,const int*mat){Mesh m;for(int i=0;i<8;i++){V3 c=lerp(V3(.030f,.016f,.008f),V3(.068f,.038f,.016f),H(i,1,2,s));Grid g(3,1,4,TX*.44f,V3(-TX*.66f,-TX*.1f,-TX));for(int x=0;x<3;x++)for(int z=0;z<4;z++)if((x==1)||(z>0&&z<3))g.set(x,0,z,vx(M_LEAF,c*(x==1?.75f:1.1f),(x!=1)*.8f));append(m,voxMesh(g,mat,{.24f,.3f,1,1,s+i}),translate(V3(H(i,5,2,s)-.5f,.012f,H(i,6,2,s)-.5f))*rotY(6.28f*H(i,7,2,s))*rotX(.5f*(H(i,8,2,s)-.5f))*rotZ(.6f*(H(i,9,2,s)-.5f))*scale(V3(1,.22f,1)));}return m;});
static Reg r30("puddle",1,[](uint32_t s,const int*mat){Mesh m;for(int j=0;j<=8;j++)for(int i=0;i<=8;i++){m.P.push_back(V3(i/8.f-.5f,0,j/8.f-.5f));m.N.push_back(V3(0,1,0));}for(int j=0;j<8;j++)for(int i=0;i<8;i++){uint32_t a=j*9+i;for(uint32_t q:{a,a+10,a+1,a,a+9,a+10})m.I.push_back(q);m.M.push_back(mat[M_WATER]);m.M.push_back(mat[M_WATER]);}(void)s;return m;});
}
