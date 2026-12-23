    // Duplicate only the graph owned by the chosen clip. Keep every original
    // disk index stable. Fix internal references after allocating all copies
    // so operator cycles and shared inputs survive the cut.
    QMap<int,int> copyClip(const dmx::Document &src,int clip,int parent,const QByteArray &name,const QSet<int> &ownedSounds={}){
        QMap<int,int> remap;
        QList<int> pending;pending.append(clip);
        while(!pending.isEmpty()){
            int i=pending.takeLast();
            if(i<0 || remap.contains(i))continue;
            const auto &e=src[i];
            if(i==0 || i==parent || (i!=clip && (e.type=="DmeFilmClip" || (e.type=="DmeSoundClip" && !ownedSounds.contains(i)))))
                throw std::runtime_error("This clip has links to other clips or the session. Cannot split safely.");
            int index=nodes.size();
            Node duplicate=nodes[i];nodes.append(duplicate);remap.insert(i,index);
            auto header=headers.mid(24*i,8);
            if(i==clip)header.replace(4,4,text(name));
            headers+=header+QUuid::createUuid().toRfc4122();
            for(auto &a:e.attrs)for(int r:a.refs)if(r>=0)pending.append(r);
        }
        for(auto it=remap.constBegin();it!=remap.constEnd();++it){
            const auto &e=src[it.key()];auto &attr=nodes[it.value()].attributes;
            for(auto &a:e.attrs)if(!a.refs.empty()){
                int p=int(a.data-e.begin)-4,n=0;
                for(int r:a.refs){
                    if(r>=0)attr.replace(p,4,word(remap.value(r,-1)));
                    if(r==-2)p+=int(a.strings.at(n++).size())+1;
                    p+=4;
                }
            }
        }
        return remap;
    }
    void setTick(const dmx::Document &src,int original,int index,const char *key,int tick){
        auto &e=src[original];auto a=e.find(key);
        if(!a || a->kind!=7)throw std::runtime_error("Unsupported clip timing.");
        nodes[index].attributes.replace(int(a->data-e.begin)-4,4,word(tick));
    }
    void insertAfter(const dmx::Document &src,int track,int before,int item){
        const auto &e=src[track];auto a=e.find("children");
        if(!a || a->kind!=15 || !a->strings.empty())throw std::runtime_error("Unsupported track references.");
        QVector<int> clips;
        for(int r:a->refs){clips.append(r);if(r==before)clips.append(item);}
        if(clips.size()!=int(a->count)+1)throw std::runtime_error("Clip must occur exactly once on its track.");
        QByteArray data=word(clips.size());for(int i:clips)data+=word(i);
        nodes[track].attributes.replace(int(a->data-e.begin)-8,4+4*int(a->count),data);
    }
