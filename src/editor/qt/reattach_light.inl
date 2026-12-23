// Projected lights use one pass-through plus four independent float logs.
// Preserve attached channels, including their layer IDs and sample clocks.
namespace ExistingSet {
static bool repairLightColor(QByteArray &bytes,const QString &shotId,const QString &lightId){
    dmx::Document src(dmx::Bytes(bytes.begin(),bytes.end()));
    int film=Transfer::find(src,shotId),light=Transfer::find(src,lightId);
    if(film<0 || light<0 || src[light].type!="DmeProjectedLight")
        throw std::runtime_error("Select a projected light in the current shot.");
    auto unique=[](int &slot,int id){
        if(id<0)return;
        if(slot>=0 && slot!=id)throw std::runtime_error("Multiple color bindings or channel clips would conflict.");
        slot=id;
    };
    auto text=[](dmx::View v){return QByteArray(v.data(),int(v.size())).toLower();};
    int set=-1;
    for(int id:src[film].refs("animationSets"))if(id>=0 && src[id].ref("light")==light)unique(set,id);
    if(set<0)throw std::runtime_error("Create an animation set for this light first.");
    int root=src[set].ref("rootControlGroup");
    if(root<0)throw std::runtime_error("The light has no root control group.");
    QSet<int> groups,members,local,others;
    int folder=-1;
    QVector<int> pending{root};
    while(!pending.isEmpty()){
        int g=pending.takeFirst();
        if(g<0 || groups.contains(g))continue;
        groups.insert(g);
        if(text(src[g].name)=="color" && folder<0)folder=g;
        for(int c:src[g].refs("controls"))if(c>=0)members.insert(c);
        for(int sub:src[g].refs("children"))pending<<sub;
    }
    if(folder<0)folder=src[root].ref("children");
    if(folder<0)folder=root;
    for(int g:src[film].refs("trackGroups"))if(g>=0)
        for(int t:src[g].refs("tracks"))if(t>=0)
            for(int c:src[t].refs("children"))if(c>=0 && src[c].type=="DmeChannelsClip")local.insert(c);

    const QByteArray names[]={"red","green","blue","alpha"};
    int controls[4]={-1,-1,-1,-1},channels[4]={-1,-1,-1,-1};
    int pack=-1,pass=-1,clip=-1;
    QSet<int> listed,operators,clips;
    QMap<int,int> owner;
    QVector<int> all;
    for(int i=0;i<int(src.nodes.size());++i){
        auto &e=src[i];
        if(e.type=="DmeAnimationSet" && i!=set){
            if(e.ref("light")==light)throw std::runtime_error("This light belongs to more than one animation set.");
            for(auto key:{"controls","operators"})for(int id:e.refs(key))if(id>=0)others.insert(id);
        }
        if(e.type=="DmeChannelsClip")for(int ch:e.refs("channels"))if(ch>=0)
            owner[ch]=owner.contains(ch)?-2:i;
        if(e.type!="DmeChannel")continue;
        all<<i;
        if(e.ref("toElement")==light && text(e.str("toAttribute"))=="color"){
            unique(pass,i);
            if(src.num(i,"mode")!=1 || text(e.str("fromAttribute"))!="color")
                throw std::runtime_error("A different channel already drives light color.");
            unique(pack,e.ref("fromElement"));
        }
    }
    for(int op:src[set].refs("operators"))if(op>=0){
        operators.insert(op);
        if(src[op].type=="DmePackColorOperator")unique(pack,op);
    }
    for(int c:src[set].refs("controls"))if(c>=0){
        listed.insert(c);
        for(auto key:{"positionChannel","orientationChannel","channel"}){
            int slot=owner.value(src[c].ref(key),-1);
            if(local.contains(slot))clips.insert(slot);
        }
    }
    for(int c:listed|members)for(int k=0;k<4;++k)
        if(text(src[c].name)=="color_"+names[k]){
            unique(controls[k],c);
            unique(channels[k],src[c].ref("channel"));
            for(int ch:all)if(src[ch].ref("fromElement")==c && text(src[ch].str("fromAttribute"))=="value")
                unique(channels[k],ch);
            if(channels[k]>=0)unique(pack,src[channels[k]].ref("toElement"));
        }
    if(pack>=0){
        if(src[pack].type!="DmePackColorOperator" || others.contains(pack))
            throw std::runtime_error("The color operator is shared or has an unsupported type.");
        for(int ch:all){
            const auto &e=src[ch];
            if(e.ref("fromElement")==pack && text(e.str("fromAttribute"))=="color"){
                if(text(e.str("toAttribute"))!="color" || (e.ref("toElement")>=0 && e.ref("toElement")!=light))
                    throw std::runtime_error("The operator drives a different color target.");
                unique(pass,ch);
            }
            if(e.ref("toElement")==pack)for(int k=0;k<4;++k)
                if(text(e.str("toAttribute"))==names[k])unique(channels[k],ch);
        }
    }
    auto membership=[&](int ch){
        if(ch<0 || !owner.contains(ch))return;
        if(!local.contains(owner.value(ch)))throw std::runtime_error("A color channel is shared or belongs to another shot.");
        unique(clip,owner.value(ch));
    };
    membership(pass);
    if(pass>=0 && src.num(pass,"mode")!=1)throw std::runtime_error("Expected a color pass-through.");
    for(int k=0;k<4;++k){
        int ch=channels[k];membership(ch);
        if(ch>=0){
            const auto &e=src[ch];int log=e.ref("log");
            if(e.type!="DmeChannel" || src.num(ch,"mode")!=3 || log<0 || src[log].type!="DmeFloatLog" ||
               text(e.str("toAttribute"))!=names[k] || text(e.str("fromAttribute"))!="value")
                throw std::runtime_error("A color component uses a custom driver.");
            unique(controls[k],e.ref("fromElement"));
        }
        int c=controls[k];
        if(c>=0 && (others.contains(c) || text(src[c].name)!="color_"+names[k] ||
           (src[c].ref("channel")>=0 && src[c].ref("channel")!=ch)))
            throw std::runtime_error("A color control belongs to a different binding.");
    }
    if(clip<0 && clips.size()==1)clip=*clips.cbegin();
    if(clip<0)throw std::runtime_error("The light needs one identifiable animation channel clip.");
    auto checkKind=[&](int node,const char *key,int expected){
        if(node<0)return;
        auto field=src[node].find(key);
        if(field && field->kind!=expected)throw std::runtime_error("Unsupported color binding data type.");
    };
    checkKind(pack,"color",8);
    for(int k=0;k<4;++k){
        checkKind(pack,names[k].constData(),3);
        checkKind(controls[k],"value",3);
    }
    auto color=src[light].find("color");
    if(color && color->kind!=8)throw std::runtime_error("Invalid light color.");
    quint32 rgba=color?quint32(qint32(src.number(*color))):0xffffffffu;
    DmxWriter doc;doc.import(src,bytes);
    ChannelWriter writer(doc,"color");
    bool changed=false;
    auto link=[&](int node,const char *key,int target){
        doc.replaceField(src,node,key,1,word(target));changed=true;
    };
    if(!color){doc.set(light,"color",8,word(int(rgba)));changed=true;}
    const bool newPack=pack<0;
    if(newPack){
        pack=doc.add("DmePackColorOperator","color_pack");
        doc.set(pack,"color",8,word(int(rgba)));
    }
    if(!operators.contains(pack))writer.operators<<pack;
    if(pass<0){
        pass=doc.add("DmeChannel","color_channel");
        doc.set(pass,"fromElement",1,word(pack));doc.set(pass,"toElement",1,word(light));
        for(auto key:{"fromAttribute","toAttribute"})doc.set(pass,key,5,doc.text("color"));
        for(auto key:{"fromIndex","toIndex"})doc.set(pass,key,2,word(0));
        doc.set(pass,"mode",2,word(1));
    }else{
        if(src[pass].ref("fromElement")<0)link(pass,"fromElement",pack);
        if(src[pass].ref("toElement")<0)link(pass,"toElement",light);
    }
    if(!owner.contains(pass))writer.channels<<pass;
    QVector<int> groupAdds;
    for(int k=0;k<4;++k){
        const auto attr=names[k],name="color_"+attr;
        float value=float((rgba>>(8*k))&255u)/255.f;
        if(newPack || !src[pack].find(attr.constData())){
            doc.set(pack,attr,3,real(value));changed=true;
        }else value=float(src.num(pack,attr.constData(),value));
        if(!qIsFinite(value))throw std::runtime_error("Invalid color component.");
        int c=controls[k],ch=channels[k];
        if(c<0){
            c=doc.add("DmElement",name);doc.set(c,"defaultValue",3,real(1));
            doc.set(c,"value",3,real(value));
        }
        if(ch<0){
            if(controls[k]>=0){
                value=float(src.num(c,"value",value));
                if(!qIsFinite(value))throw std::runtime_error("Invalid slider value.");
                if(!src[c].find("value"))doc.set(c,"value",3,real(value));
            }
            ch=writer.floatChannel(c,"value",pack,attr,name,"_channel",value);
        }else{
            if(src[ch].ref("fromElement")<0)link(ch,"fromElement",c);
            if(src[ch].ref("toElement")<0)link(ch,"toElement",pack);
            if(!owner.contains(ch))writer.channels<<ch;
        }
        if(controls[k]<0)doc.set(c,"channel",1,word(ch));
        else if(src[c].ref("channel")<0)link(c,"channel",ch);
        if(!listed.contains(c))writer.controls<<c;
        if(!members.contains(c))groupAdds<<c;
    }
    auto add=[&](int node,const char *key,const QVector<int> &ids){
        if(!ids.isEmpty()){doc.appendRefs(src,node,key,ids);changed=true;}
    };
    add(clip,"channels",writer.channels);add(set,"operators",writer.operators);
    add(set,"controls",writer.controls);add(folder,"controls",groupAdds);
    if(changed)bytes=doc.encode();
    return changed;
}
}
