// Included inside ExistingSet. The picker owns the transform and set reference.
static void light(ChannelWriter &writer,const dmx::Document &src,int id){
    const auto &node=src[id];
    if(node.type!="DmeProjectedLight")throw std::runtime_error("Expected a projected light.");
    // Preserve every existing driver, including channels in other clips and
    // pass-through connections from expression or color operators. A second
    // writer targeting the same field would overwrite the sampled value.
    QSet<QByteArray> driven;
    for(const auto &e:src.nodes)if(e.type=="DmeChannel" && e.ref("toElement")==id){
        auto name=e.str("toAttribute");
        driven.insert(QByteArray(name.data(),int(name.size())).toLower());
    }
    auto &doc=writer.d;
    writer.character=true;
    auto pass=[&](int source,const char *from,const QByteArray &field,const QByteArray &name){
        int ch=doc.add("DmeChannel",name);writer.channels<<ch;
        doc.set(ch,"fromElement",1,word(source));doc.set(ch,"fromAttribute",5,doc.text(from));
        doc.set(ch,"toElement",1,word(id));doc.set(ch,"toAttribute",5,doc.text(field));
        doc.set(ch,"fromIndex",2,word(0));doc.set(ch,"toIndex",2,word(0));doc.set(ch,"mode",2,word(1));
    };
    int pack=-1;
    quint32 rgba=0xffffffffu;
    // Shared lightParams keeps the three legacy log indices first. The
    // animation set lists ambient intensity immediately after intensity.
    for(int order=0;order<LightParamCount;++order){
        int i=lightParamAt(order);
        auto p=lightParams[i];
        QByteArray field=p.component?"color":p.name;
        if(driven.contains(field.toLower()))continue;
        auto a=node.find(field.constData());
        if(!a)for(const auto &candidate:node.attrs){
            QByteArray key(candidate.name.data(),int(candidate.name.size()));
            if(key.toLower()==field.toLower()){a=&candidate;field=key;break;}
        }
        int target=id;
        QByteArray attr=field;
        // A loaded light always has its constructed attributes (0/0/1500
        // attenuation), so a missing field takes that value, not the neutral.
        float value=p.component?p.neutral:lightConstructed(i);
        if(p.component){
            if(pack<0){
                if(a && a->kind!=8)throw std::runtime_error("Invalid light color.");
                if(a)rgba=quint32(qint32(src.number(*a)));
                else doc.set(id,"color",8,word(-1));
                pack=doc.add("DmePackColorOperator","color_pack");writer.operators<<pack;
                doc.set(pack,"color",8,word(int(rgba)));
                pass(pack,"color",field,writer.label+"_color_channel");
            }
            target=pack;attr=p.component;
            int shift=attr=="red"?0:attr=="green"?8:attr=="blue"?16:24;
            value=float((rgba>>shift)&255u)/255.f;
            doc.set(pack,attr,3,real(value));
        }else{
            if(a && a->kind!=3)throw std::runtime_error("Invalid light slider attribute.");
            if(a)value=float(src.number(*a));
            else doc.set(id,field,3,real(value));
            if(!qIsFinite(value))throw std::runtime_error("Nonfinite light slider value.");
            // Retail expands the slider interval to include authored values.
            if(value<p.low)p.low=value;
            if(value>p.high)p.high=value;
            if(p.scaled()){
                target=doc.add("DmeExpressionOperator",field+"_rescale");writer.operators<<target;
                attr="value";
                doc.set(target,"expr",5,doc.text("lerp(value, lo, hi)"));
                doc.set(target,"lo",3,real(p.low));doc.set(target,"hi",3,real(p.high));
                doc.set(target,"value",3,real(p.normalized(value)));doc.set(target,"result",3,real(value));
                pass(target,"result",field,"scaled_"+field+"_channel");
            }
        }
        writer.scalar(target,attr,p.name,p.normalized(p.neutral),p.normalized(value));
        // CreateAnimationSet(CDmeProjectedLight*) adds every control to the
        // one group CreateEmptyAnimationSet made: a flat list, no folders,
        // no group color. The transform (no folder entry) sorts last.
        writer.folders[writer.controls.last()]={QString(),0,order};
    }
}
