// Stock camera and light files are normalized. A session may instead have
// direct physical logs, especially on cameras created in the x64 editor.
static bool scenePresetValue(const Curve &c,float value,float &key){
    if(!qIsFinite(value) || value<0 || value>1)return false;
    key=value;
    if(!c.camera.isEmpty()){
        if(c.lensOperator==-1){
            struct Range {const char *name;float lo,hi;};
            static const Range ranges[]={
                {"fieldofview",10,120},{"focaldistance",1,200},{"aperture",0,10},
                {"tonemapscale",.001f,10},{"bloomscale",0,10},{"ssaobias",0,.01f},
                {"ssaostrength",0,25},{"ssaoradius",0,25}
            };
            bool known=false;
            for(auto &r:ranges)if(c.attribute==r.name){key=r.lo+value*(r.hi-r.lo);known=true;break;}
            if(!known)return false;
        }
    }else if(!c.lightOwner.isEmpty() || lights.contains(c.setOwner)){
        if(c.attribute!="value"){
            bool known=false;
            for(const auto &p:lightParams)if(!c.attribute.compare(p.name,Qt::CaseInsensitive) ||
                (p.component && !c.attribute.compare(p.component,Qt::CaseInsensitive))){
                key=p.low+value*(p.high-p.low);known=true;break;
            }
            if(!known)return false;
        }
    }else return false;
    return validLensSample(&c,c.attribute,key);
}
static QString scenePresetOverride(const Curve &c){
    if(c.camera.isEmpty() || c.camera!=cameraGroups.value(s.uid(s.shotId)).selected)return {};
    if(c.attribute=="fieldofview")return lensKey("fov");
    if(c.attribute=="tonemapscale")return lensKey("tone");
    return {};
}
static float sceneCaptureValue(const Curve &c){
    float v=c.sample(c.time(s.frame));
    auto key=scenePresetOverride(c);
    if(key.isEmpty() || !s.edits.contains(key))return v;
    float lo,scale;
    if(!lensScaleFor(c,lo,scale))return qQNaN();
    return (s.edits.value(key)-lo)/scale;
}
static bool normalizedScenePreset(const Curve &c,float &value){
    float lo,hi;
    if(!qIsFinite(value) || !scenePresetValue(c,0,lo) || !scenePresetValue(c,1,hi) || hi<=lo)return false;
    float normalized=(value-lo)/(hi-lo);
    if(!qIsFinite(normalized) || normalized<-.000001f || normalized>1.000001f)return false;
    value=qBound(0.f,normalized,1.f);return true;
}
static QString presetChannelName(const Curve &c){
    if(!c.coneField.isEmpty())return c.coneField=="horizontalfov"?"horizontalFOV":"verticalFOV";
    if(c.model==-1 && !c.camera.isEmpty()){
        for(auto field:lensFields)if(!c.attribute.compare(field,Qt::CaseInsensitive))return QString::fromLatin1(field);
        if(c.name.compare(c.attribute,Qt::CaseInsensitive))return c.attribute;
    }
    return c.name;
}
