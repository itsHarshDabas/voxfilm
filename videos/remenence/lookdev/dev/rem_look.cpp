// REMENENCE looks: per-sequence cel + GI + fog + bloom + grade, palette lights.
#include "rem_int.h"
namespace rem {
static V3 lin(uint32_t c,float k=1){return hex(c)*k;}
static V3 srgbv(uint32_t c){return V3(((c>>16)&255)/255.f,((c>>8)&255)/255.f,(c&255)/255.f);} // post grade works in display space
void look(Scene&S,Look l){Cel&c=S.cel;Env&e=S.env;Post&p=S.post;
  c.on=true;c.gi=.55f;c.bands=2;c.key=.95f;c.sat=1.15f;c.highlight=.7f;c.detail=.03f;c.line=3.4f;c.crease=.8f;c.lineNear=4;c.ink=V3(.012f,.008f,.014f);
  p.grain=0;p.vignette=.38f;p.bloom=.12f;p.exposure=1;p.lift=V3(0);p.gain=V3(1);p.sat=1;p.contrast=1.05f;p.chroma=0;
  e.stars=0;e.moonCol=V3(0);e.fogNoise=.55f;e.wind=V3(.12f,.02f,.05f);e.fogBase=0;
  switch(l){
  case L_UNDERWORLD: // candle orange vs deep maroon / black
    c.bands=3;c.shadow=V3(.060f,.014f,.030f);c.ink=V3(.010f,.003f,.006f);c.gi=.65f;
    e.zenith=lin(0x0B0710,.15f);e.horizon=lin(0x2A0F1E,.12f);e.fog=.055f;e.fogHeight=5;e.fogAlbedo=V3(1.f,.62f,.42f);e.fogAniso=.45f;e.fogAmbient=V3(.0030f,.0006f,.0014f);
    p.bloom=.18f;p.vignette=.55f;p.lift=V3(.020f,.000f,.008f);p.gain=V3(1.04f,.96f,.92f);p.contrast=1.12f;p.sat=1.08f;break;
  case L_CARNIVAL_DUSK: // magenta-orange dusk sky, warm bulbs, teal accents
    c.shadow=V3(.17f,.10f,.25f);c.gi=.5f;c.sat=1.2f;
    e.zenith=lin(0x2B2D6E,.55f);e.horizon=lerp(lin(0xE0457B),lin(0xFF9F45),.45f)*.55f;e.fog=.012f;e.fogHeight=14;e.fogAlbedo=V3(1.f,.72f,.80f);e.fogAniso=.3f;e.fogAmbient=V3(.030f,.014f,.034f);e.stars=.25f;
    p.bloom=.20f;p.vignette=.32f;p.sat=1.10f;p.lift=V3(.025f,.008f,.035f);p.gain=V3(1.02f,.98f,.96f);break;
  case L_STREET_SODIUM: // desaturated green-grey, amber sodium lamp
    c.shadow=V3(.075f,.095f,.090f);c.sat=.95f;
    e.zenith=lin(0x10161A,.25f);e.horizon=lin(0x3E4A47,.30f);e.fog=.035f;e.fogHeight=7;e.fogAlbedo=V3(.95f,.85f,.68f);e.fogAniso=.4f;e.fogAmbient=V3(.0035f,.0048f,.0045f);
    p.bloom=.14f;p.vignette=.45f;p.sat=.78f;p.lift=V3(.020f,.032f,.030f);p.gain=V3(1.0f,.99f,.90f);p.contrast=1.08f;break;
  case L_WOODS_NIGHT: // blue moonlight, fog shafts
    c.shadow=V3(.050f,.080f,.140f);c.gi=.5f;
    e.zenith=lin(0x0E1A24,.35f);e.horizon=lin(0x1F3B4D,.40f);e.stars=.7f;e.moonCol=lin(0xA9C6D9,2.6f);e.moonSize=.05f;
    e.fog=.05f;e.fogHeight=5;e.fogAlbedo=V3(.62f,.74f,.86f);e.fogAniso=.55f;e.fogAmbient=V3(.0045f,.0080f,.0130f);e.fogNoise=.65f;
    p.bloom=.15f;p.vignette=.48f;p.lift=V3(.000f,.010f,.022f);p.gain=V3(.93f,1.0f,1.07f);p.sat=.95f;p.contrast=1.08f;break;
  case L_HOME_NIGHT: // warm lamp vs cool blue night
    c.bands=3;c.shadow=V3(.060f,.072f,.130f);
    e.zenith=lin(0x1B2233,.25f);e.horizon=lin(0x1B2233,.4f);e.fog=.014f;e.fogHeight=4;e.fogAlbedo=V3(1.f,.86f,.72f);e.fogAniso=.35f;e.fogAmbient=V3(.0025f,.0030f,.0055f);
    p.bloom=.13f;p.vignette=.46f;p.lift=V3(.000f,.006f,.020f);p.gain=V3(1.03f,1.0f,.96f);break;
  case L_POLICE_NIGHT: // red / blue sirens through fog
    c.shadow=V3(.045f,.055f,.115f);
    e.zenith=lin(0x0B1020,.3f);e.horizon=lin(0x1B2233,.4f);e.fog=.045f;e.fogHeight=6;e.fogAlbedo=V3(.82f,.82f,.88f);e.fogAniso=.45f;e.fogAmbient=V3(.0030f,.0035f,.0070f);
    p.bloom=.22f;p.vignette=.48f;p.contrast=1.12f;p.lift=V3(.0f,.004f,.018f);break;
  case L_PREMONITION: // red duotone: albedo grey (cel sat 0) + display-space gain/lift
    c.sat=0;c.shadow=V3(.07f);c.bands=2;c.line=4.4f;c.crease=1;c.gi=.35f;c.ink=V3(.004f,0,0);
    e.zenith=V3(.004f);e.horizon=V3(.008f);e.fog=.04f;e.fogHeight=6;e.fogAlbedo=V3(.85f);e.fogAmbient=V3(.003f);
    p.gain=srgbv(0xFF2A3D);p.lift=srgbv(0x0A0000);p.sat=1.25f;p.contrast=1.28f;p.bloom=.22f;p.vignette=.58f;p.chroma=.6f;break; }
}
float glowBoost(Look l){switch(l){case L_CARNIVAL_DUSK:return 1.3f;case L_WOODS_NIGHT:return 1.2f;case L_POLICE_NIGHT:return 1.2f;case L_PREMONITION:return 1.5f;default:return 1.f;}}
int addLamp(Scene&S,LightKind k,V3 pos,float pw,V3 dir){Light l;l.pos=pos;l.dir=normalize(dir);
  switch(k){
  case K_CANDLE: l.radius=.025f;l.power=lin(0xFF8A3D)*2.2f;l.volume=1.6f;break;
  case K_MOON: l.type=L_SUN;l.radius=.012f;l.power=lin(0xA9C6D9)*1.5f;l.volume=1.f;break;
  case K_SODIUM: l.radius=.12f;l.power=lin(0xE8A33D)*30.f;l.volume=1.2f;break;
  case K_BULB: l.radius=.05f;l.power=lin(0xFFD166)*2.5f;l.volume=.4f;l.shadowMap=false;break;
  case K_LAMP: l.radius=.10f;l.power=lin(0xF2B880)*9.f;l.volume=.8f;break;
  case K_SIREN_RED: l.type=L_SPOT;l.radius=.08f;l.power=lin(0xFF2B3D)*24.f;l.cosIn=.97f;l.cosOut=.86f;l.volume=.8f;break;
  case K_SIREN_BLUE: l.type=L_SPOT;l.radius=.08f;l.power=lin(0x2B6BFF)*30.f;l.cosIn=.97f;l.cosOut=.86f;l.volume=.8f;break;
  case K_FLASHLIGHT: l.type=L_SPOT;l.radius=.025f;l.power=V3(1.f,.93f,.80f)*14.f;l.cosIn=std::cos(.16f);l.cosOut=std::cos(.30f);l.volume=1.2f;break;
  case K_FILL_COOL: l.radius=.6f;l.power=V3(.30f,.45f,.85f)*2.f;l.volume=0;l.shadowMap=false;break;
  case K_RIM_WARM: l.radius=.25f;l.power=V3(1.f,.62f,.32f)*7.f;l.volume=0;break;
  case K_RIM_COOL: l.radius=.25f;l.power=V3(.45f,.62f,1.f)*7.f;l.volume=0;break;
  case K_EMBER: l.radius=.05f;l.power=lin(0xFF4D2E)*3.f;l.volume=.3f;l.shadowMap=false;break;
  case K_SPOT_WARM: l.type=L_SPOT;l.radius=.06f;l.power=V3(1.f,.75f,.45f)*40.f;l.cosIn=.95f;l.cosOut=.85f;l.volume=1.2f;break;
  case K_SPOT_COOL: l.type=L_SPOT;l.radius=.06f;l.power=V3(.5f,.68f,1.f)*40.f;l.cosIn=.95f;l.cosOut=.85f;l.volume=1.2f;break; }
  l.power=l.power*pw;return S.addLight(l);}
void sirens(Scene&S,int r,int b,V3 c,float t,float pw){for(int k=0;k<2;k++){int id=k?b:r;if(id<0)continue;Light&l=S.lights[id];float a=t*7.5f+k*PI;l.pos=c+V3(k?-.25f:.25f,0,0);l.dir=normalize(V3(std::cos(a),-.18f,std::sin(a)));
    float pulse=.55f+.45f*std::max(0.f,std::sin(t*9.f+k*PI));l.power=(k?lin(0x2B6BFF)*30.f:lin(0xFF2B3D)*24.f)*(pw*pulse);}}
}
