// FloatControlParams from the shipped SFM CreateAnimationSet(CDmeProjectedLight*):
// s_LightControls, ifm.dll 0x10eff740 (animsetutils2.cpp:276-302). The older
// SDK g_lightControlParams (buildgroupmappings.cpp:2216) differs in eight rows;
// lightParamsLegacy keeps them for lights stored before round 305.
// The first three indices also identify the legacy direct light logs.
struct LightParam {
    const char *name;
    float low,high,neutral;
    const char *component;
    bool scaled()const{return !component && (low!=0 || high!=1);}
    float normalized(float x)const{return (x-low)/(high-low);}
};
static const LightParam lightParams[]={
    {"intensity",0,1000,500},{"horizontalFOV",10,120,45},{"verticalFOV",10,120,45},
    {"ambientIntensity",0,1,.25f},{"radius",0,50,0},{"shadowFilterSize",0,24,3},{"shadowAtten",0,1,1},
    {"minDistance",1,300,10},{"maxDistance",60,3000,600},
    {"constantAttenuation",0,1000,0},{"linearAttenuation",0,1000,0},{"quadraticAttenuation",0,3000,1500},
    {"shadowDepthBias",0,.001f,.00008f},{"shadowSlopeScaleDepthBias",0,10,2},{"farZAtten",0,3000,750},
    {"nearEdge",0,5,2},{"farEdge",0,200,100},{"cutOn",0,200,10},{"cutOff",0,1200,650},
    {"volumetricIntensity",0,10,1},{"noiseStrength",0,1,.8f},
    {"width",0,10,.3f},{"edgeWidth",0,10,.05f},{"height",0,10,.3f},{"edgeHeight",0,10,.05f},
    {"color_red",0,1,1,"red"},{"color_green",0,1,1,"green"},{"color_blue",0,1,1,"blue"},{"color_alpha",0,1,1,"alpha"}
};
enum {LightParamCount=sizeof(lightParams)/sizeof(lightParams[0])};
// The pre-305 table (old SDK g_lightControlParams), indexed like lightParams.
static const LightParam lightParamsLegacy[]={
    {"intensity",0,10,1},{"horizontalFOV",10,120,45},{"verticalFOV",10,120,45},
    {"ambientIntensity",0,1,.25f},{"radius",0,10,0},{"shadowFilterSize",0,10,3},{"shadowAtten",0,1,1},
    {"minDistance",0,300,10},{"maxDistance",60,1200,600},
    {"constantAttenuation",0,1000,1},{"linearAttenuation",0,1000,0},{"quadraticAttenuation",0,1000,0},
    {"shadowDepthBias",0,.001f,.00008f},{"shadowSlopeScaleDepthBias",0,10,2},{"farZAtten",0,1200,750},
    {"nearEdge",0,5,2},{"farEdge",0,200,100},{"cutOn",0,200,10},{"cutOff",0,1200,650},
    {"volumetricIntensity",0,10,1},{"noiseStrength",0,1,.8f},
    {"width",0,10,.3f},{"edgeWidth",0,10,.05f},{"height",0,10,.3f},{"edgeHeight",0,10,.05f},
    {"color_red",0,1,1,"red"},{"color_green",0,1,1,"green"},{"color_blue",0,1,1,"blue"},{"color_alpha",0,1,1,"alpha"}
};
static_assert(sizeof(lightParamsLegacy)==sizeof(lightParams),"light tables must match");
// g_lightControlParams (buildgroupmappings.cpp:2214) lists ambientIntensity
// second. lightParams keeps the three legacy log indices first, so map the
// retail control order to a lightParams index.
static int lightParamAt(int order){
    static const int first[]={0,3,1,2};
    return order>=0 && order<4?first[order]:order;
}
// Table generation of an added light restored from a Lights record:
// LightTableCurrent: the shipped table (round 305 on).
// LightTablePre305: old SDK ranges with constructed 0/0/1500 attenuation
//   (rounds 297-304); quadratic 1500 widens the old 0..1000 range.
// LightTablePre297: old SDK ranges with 1/0/0 attenuation.
// Older generations keep their table so keyed normalized layers keep their
// physical values.
enum {LightTableCurrent=0,LightTablePre305=1,LightTablePre297=2};
static int lightTableAge(bool legacyAttenuation,bool legacyRanges){
    return legacyAttenuation?LightTablePre297:legacyRanges?LightTablePre305:LightTableCurrent;
}
// Value of a light attribute on a freshly constructed SFM DmeProjectedLight.
// The shipped CDmeLight::OnConstruction sets intensity 500 (ifm.dll
// 0x105c1471) and CDmePointLight::OnConstruction (0x105c16a0) sets constant
// 0, linear 0 and quadratic 1500 attenuation; these are the shipped table
// defaults. Every other projected-light attribute starts at its table default.
static float lightConstructed(int i,int age=LightTableCurrent){
    if(age==LightTableCurrent)return lightParams[i].neutral;
    if(age==LightTablePre305 && i==9)return 0.f;
    if(age==LightTablePre305 && i==11)return 1500.f;
    return lightParamsLegacy[i].neutral;
}
static LightParam lightParam(const LightState &state,int i,float &value,int age=LightTableCurrent){
    auto p=age==LightTableCurrent?lightParams[i]:lightParamsLegacy[i];value=lightConstructed(i,age);
    switch(i){
        case 0:value=state.intensity;break;
        case 1:value=state.fov;break;
        case 2:value=state.vertical;break;
        case 7:value=state.nearZ;break;
        case 8:value=state.distance;break;
        case 25:value=state.red/255.f;break;
        case 26:value=state.green/255.f;break;
        case 27:value=state.blue/255.f;break;
    }
    if(value<p.low)p.low=value;
    if(value>p.high)p.high=value;
    return p;
}
