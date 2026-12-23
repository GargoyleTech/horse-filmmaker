// Camera animation sets may pass normalized keys through a rescale
// operator. A raw zero can represent a perfectly valid minimum FOV.
bool QtLensActive(const QtLog&,int frame);
static bool lensScaleFor(const Curve &c,float &base,float &scale){
    base=0;scale=1;
    if(c.lensOperator==-1)return true;
    if(c.lensRevision!=fieldRevision){
        auto attr=[&](QByteArray name,int type){
            FieldKey key={{},name};FieldChange field;
            if(!fieldRead(c.lensOperator,key,field) || field.type!=type)return QString();
            return fieldText(field);
        };
        c.lensScale=0;
        if(attr("expr",5).remove(' ')=="lerp(value,lo,hi)"){
            bool low=false,high=false;
            float lo=attr("lo",3).toFloat(&low),hi=attr("hi",3).toFloat(&high);
            if(low && high && qIsFinite(lo) && qIsFinite(hi-lo)){
                c.lensBase=lo;c.lensScale=hi-lo;
            }
        }
        c.lensRevision=fieldRevision;
    }
    base=c.lensBase;scale=c.lensScale;
    return scale!=0;
}
static bool validLensSample(const Curve *c,const QString &field,float key){
    if(!qIsFinite(key))return false;
    bool tone=field=="tonemapscale";
    if(!tone && field!="fieldofview" && field!="horizontalfov" && field!="verticalfov")return true;
    float base=0,scale=1;
    if(c && !lensScaleFor(*c,base,scale))return false;
    float value=base+scale*key;
    return qIsFinite(value) && (tone?value>=0:value>0 && value<180);
}
