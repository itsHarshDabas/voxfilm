// Smooth mesh helpers (rem_geo.h) + colour helper.
#include "rem.h"
#include "rem_geo.h"
namespace rem {
V3 hex(uint32_t c){auto f=[](float v){v/=255.f;return v<=.04045f?v/12.92f:std::pow((v+.055f)/1.055f,2.4f);};return V3(f((c>>16)&255),f((c>>8)&255),f(c&255));}
void append(Mesh&a,const Mesh&b,const Xf&x){uint32_t o=a.P.size();Xf iv=inverse(x);for(auto p:b.P)a.P.push_back(x.p(p));
  for(auto n:b.N)a.N.push_back(normalize(V3(dot(iv.X,n),dot(iv.Y,n),dot(iv.Z,n))));
  bool hc=!a.C.empty()||!b.C.empty(),hk=!a.K.empty()||!b.K.empty();
  if(hc){a.C.resize(o,V3(1));if(b.C.empty())a.C.resize(o+b.P.size(),V3(1));else a.C.insert(a.C.end(),b.C.begin(),b.C.end());}
  if(hk){a.K.resize(o,1.f);if(b.K.empty())a.K.resize(o+b.P.size(),1.f);else a.K.insert(a.K.end(),b.K.begin(),b.K.end());}
  for(auto i:b.I)a.I.push_back(i+o);a.M.insert(a.M.end(),b.M.begin(),b.M.end());}
Mesh lathe(const std::vector<V3>&p,int mat,int n){Mesh m;int k=p.size();for(int i=0;i<k;i++){V3 d=p[std::min(i+1,k-1)]-p[std::max(i-1,0)],nr=normalize(V3(d.y,-d.x,0));
  for(int j=0;j<=n;j++){float a=2*PI*j/n;m.P.push_back({p[i].x*std::cos(a),p[i].y,-p[i].x*std::sin(a)});m.N.push_back({nr.x*std::cos(a),nr.y,-nr.x*std::sin(a)});}}
  for(int i=0;i+1<k;i++)for(int j=0;j<n;j++){uint32_t a=i*(n+1)+j,b=a+n+1;for(uint32_t q:{a,a+1,b+1,a,b+1,b})m.I.push_back(q);m.M.insert(m.M.end(),2,uint16_t(mat));}return m;}
Mesh sphere(float r,int mat,int n){std::vector<V3>p;for(int i=0;i<=n;i++)p.push_back({r*std::sin(PI*i/n)+1e-5f,-r*std::cos(PI*i/n),0});return lathe(p,mat,n);}
Mesh cylinder(float r,float h,int mat,int n){return lathe({{1e-4f,0,0},{r,0,0},{r,0,0},{r,h,0},{r,h,0},{1e-4f,h,0}},mat,n);}
Mesh torus(float R,float r,int mat,int n){std::vector<V3>p;for(int i=0;i<=32;i++)p.push_back({R+r*std::cos(2*PI*i/32),r*std::sin(2*PI*i/32),0});return lathe(p,mat,n);}
Mesh box(V3 h,int mat){Mesh m;for(int ax=0;ax<3;ax++)for(int sd=0;sd<2;sd++){int u=(ax+1)%3,v=(ax+2)%3;uint32_t b=m.P.size();V3 n(0);n[ax]=sd?1:-1;
  for(int k=0;k<4;k++){V3 p;p[ax]=sd?h[ax]:-h[ax];p[u]=(k==1||k==2)?h[u]:-h[u];p[v]=k>=2?h[v]:-h[v];m.P.push_back(p);m.N.push_back(n);}
  uint32_t o[6]={0,1,2,0,2,3},in[6]={0,2,1,0,3,2};for(uint32_t i:sd?o:in)m.I.push_back(b+i);m.M.insert(m.M.end(),2,uint16_t(mat));}return m;}
void smoothNormals(Mesh&m){std::vector<V3> n(m.P.size(),V3(0,0,0));for(size_t t=0;t+2<m.I.size();t+=3){uint32_t a=m.I[t],b=m.I[t+1],c=m.I[t+2];V3 f=cross(m.P[b]-m.P[a],m.P[c]-m.P[a]);n[a]+=f;n[b]+=f;n[c]+=f;}
  m.N.resize(m.P.size());for(size_t i=0;i<n.size();i++)m.N[i]=length(n[i])>1e-12f?normalize(n[i]):V3(0,1,0);}
// grid with rows of n vertices that wrap around, closed by poles. rows[i][j]
Mesh gridWrap(const std::vector<std::vector<V3>>&rows,V3 pBot,V3 pTop,int mat){Mesh m;int R=rows.size(),n=rows[0].size();
  m.P.push_back(pBot);for(auto&r:rows)for(auto&p:r)m.P.push_back(p);m.P.push_back(pTop);uint32_t top=m.P.size()-1;
  auto id=[&](int i,int j){return uint32_t(1+i*n+((j%n)+n)%n);};
  for(int j=0;j<n;j++){m.I.push_back(0);m.I.push_back(id(0,j+1));m.I.push_back(id(0,j));m.M.push_back(mat);}
  for(int i=0;i+1<R;i++)for(int j=0;j<n;j++){uint32_t a=id(i,j),b=id(i,j+1),c=id(i+1,j+1),d=id(i+1,j);for(uint32_t q:{a,b,c,a,c,d})m.I.push_back(q);m.M.insert(m.M.end(),2,uint16_t(mat));}
  for(int j=0;j<n;j++){m.I.push_back(top);m.I.push_back(id(R-1,j));m.I.push_back(id(R-1,j+1));m.M.push_back(mat);}
  smoothNormals(m);return m;}
static float spow(float x,float e){return (x<0?-1.f:1.f)*std::pow(std::fabs(x),e);}
Mesh loft(const std::vector<Ring>&rg,int mat,int n,float e){std::vector<std::vector<V3>> rows;for(auto&r:rg){std::vector<V3> row;for(int j=0;j<n;j++){float a=2*PI*j/n;
    // winding: angle grows from +X towards -Z so that (bottom->top) x (angle) faces outwards
    row.push_back(V3(r.cx+r.rx*spow(std::cos(a),2/e),r.y,r.cz-r.rz*spow(std::sin(a),2/e)));}rows.push_back(row);}
  return gridWrap(rows,V3(rg[0].cx,rg[0].y,rg[0].cz),V3(rg.back().cx,rg.back().y,rg.back().cz),mat);}
Mesh ellipsoid(V3 r,int mat,int n){std::vector<Ring> rg;int k=n/2;for(int i=1;i<k;i++){float a=PI*i/k;rg.push_back({-r.y*std::cos(a),r.x*std::sin(a),r.z*std::sin(a)});}
  Mesh m=loft(rg,mat,n);m.P[0]=V3(0,-r.y,0);m.P.back()=V3(0,r.y,0);smoothNormals(m);return m;}
Mesh rbox(V3 h,float rd,int mat,int n){ // superellipsoid with exponent from roundness
  float e=2+8*(1-clampf(rd,0,1));std::vector<Ring> rg;int k=n*4;for(int i=1;i<k;i++){float a=PI*i/k;float c=-std::cos(a),s=std::sin(a);float y=h.y*spow(c,2/e),w=std::pow(std::fabs(s),2/e);rg.push_back({y,h.x*w,h.z*w});}
  Mesh m=loft(rg,mat,n*4,e);m.P[0]=V3(0,-h.y,0);m.P.back()=V3(0,h.y,0);smoothNormals(m);return m;}
Xf frameYZ(V3 yd,V3 zd,V3 T){Xf r;r.Y=normalize(yd);V3 z=zd-r.Y*dot(zd,r.Y);if(length(z)<1e-4f){z=std::fabs(r.Y.x)<.9f?V3(1,0,0):V3(0,0,1);z=z-r.Y*dot(z,r.Y);}r.Z=normalize(z);r.X=cross(r.Y,r.Z);r.T=T;return r;}
Xf eul(V3 r){return rotY(r.y)*rotX(r.x)*rotZ(r.z);}
V3 bez(V3 a,V3 b,V3 c,V3 d,float t){float u=1-t;return a*(u*u*u)+b*(3*u*u*t)+c*(3*u*t*t)+d*(t*t*t);}
std::vector<V3> bezPts(V3 a,V3 b,V3 c,V3 d,int k){std::vector<V3> p;for(int i=0;i<=k;i++)p.push_back(bez(a,b,c,d,i/(float)k));return p;}
Mesh sweep(const std::vector<V3>&P,const std::vector<float>&R,int mat,int n,float flat,V3 up){int k=P.size();std::vector<std::vector<V3>> rows;V3 Nprev=up;
  for(int i=0;i<k;i++){V3 T=normalize(P[std::min(i+1,k-1)]-P[std::max(i-1,0)]);V3 N=Nprev-T*dot(Nprev,T);if(length(N)<1e-5f){N=std::fabs(T.y)<.9f?V3(0,1,0):V3(1,0,0);N=N-T*dot(N,T);}N=normalize(N);Nprev=N;V3 B=cross(T,N);
    std::vector<V3> row;float r=std::max(R[i],1e-5f);for(int j=0;j<n;j++){float a=2*PI*j/n;row.push_back(P[i]+N*(std::cos(a)*r*flat)+B*(std::sin(a)*r));}rows.push_back(row);}
  V3 t0=normalize(P[1]-P[0]),t1=normalize(P[k-1]-P[k-2]);
  return gridWrap(rows,P[0]-t0*R[0]*.6f,P[k-1]+t1*R[k-1]*.6f,mat);}
Mesh capsule(float r0,float r1,float L,int mat,int n){int h=6;std::vector<Ring> all;
  for(int i=1;i<=h;i++){float a=PI*.5f*i/h;all.push_back({-L-r1*std::cos(a),r1*std::sin(a),r1*std::sin(a)});}
  for(int i=1;i<4;i++){float t=i/4.f;float r=lerp(r1,r0,t);all.push_back({-L*(1-t),r,r});}
  for(int i=0;i<h;i++){float a=PI*.5f*i/h;all.push_back({r0*std::sin(a),r0*std::cos(a),r0*std::cos(a)});}
  Mesh m=loft(all,mat,n);m.P[0]=V3(0,-L-r1,0);m.P.back()=V3(0,r0,0);smoothNormals(m);return m;}
}
