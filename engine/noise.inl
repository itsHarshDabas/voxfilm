// Bodies of noise3 / fbm3, compiled for the CPU by noise.cpp and for the GPU through vf.h
VF_NOISE float noise3(V3 p,uint32_t s){int x=(int)std::floor(p.x),y=(int)std::floor(p.y),z=(int)std::floor(p.z);float u=p.x-x,v=p.y-y,w=p.z-z;u=u*u*(3-2*u);v=v*v*(3-2*v);w=w*w*(3-2*w);
 auto h=[&](int i,int j,int k){return h01(hash3(x+i,y+j,z+k,s));};
 return lerp(lerp(lerp(h(0,0,0),h(1,0,0),u),lerp(h(0,1,0),h(1,1,0),u),v),lerp(lerp(h(0,0,1),h(1,0,1),u),lerp(h(0,1,1),h(1,1,1),u),v),w);}
VF_NOISE float fbm3(V3 p,int o,uint32_t s){float a=.5f,r=0,n=0;for(int i=0;i<o;i++){r+=a*noise3(p,s+i*101);n+=a;a*=.5f;p=p*2.03f+V3(17.1f,3.7f,9.2f);}return r/n;}
