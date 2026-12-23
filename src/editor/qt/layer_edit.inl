    // A layer changes the binding of the graph to a new native element.
    // Reopen both directions of the edit through the structural journal.
    QString changeLogLayer(QString id,bool add,bool enableCurves=false){
        pause();
        if(movie || openRequested || shown!=s.frame)return tr("Wait for the current frame to finish loading.");
        auto curve=curveFor(id);
        auto motion=motions.constFind(id);
        if(!curve && (motion==motions.constEnd() || !motion->animated))
            return tr("Select a recorded scalar, position or orientation track.");
        if(curve?curve->generated:motion->generated)
            return tr("Save and reopen the session before changing layers on this track.");
        if(enableCurves && (curve?curve->b.writeCurve!=nullptr:motion->curved))return tr("Key interpolation is already enabled.");

        QByteArray after;
        QMap<int,int> copies;
        int count=0;
        QString error=renderBase(after,nullptr,copies);
        if(!error.isEmpty())return error;
        QByteArray before=after;
        error=SessionFile::encodeOverrides(before,count,copies);
        if(!error.isEmpty())return error;
        QMap<QString,QString> mapped;
        try{
            dmx::Document src(dmx::Bytes(after.begin(),after.end()));
            const int top=Transfer::find(src,id);
            const auto &layer=src[top];
            const int kind=curve?17:motion->rotation?27:24;
            const char *logType=curve?"DmeFloatLog":motion->rotation?"DmeQuaternionLog":"DmeVector3Log";
            const QByteArray layerType=QByteArray(logType)+"Layer";
            if(layer.type!=layerType.constData())return tr("The selected track has changed type.");

            // eraseElements removes every reference from arrays. Verify the
            // one edge we intend to remove before asking it to renumber IDs.
            int owner=-1;
            for(int i=0;i<int(src.nodes.size());++i){
                for(auto &a:src[i].attrs)for(int ref:a.refs)if(ref==top){
                    if(owner>=0 || src[i].type!=logType || a.name!="layers" || a.kind!=15)
                        return tr("This layer is shared or referenced by another element.");
                    owner=i;
                }
            }
            if(owner<0)return tr("The selected layer is no longer attached to a log.");
            const auto &log=src[owner];
            const auto &layers=log.refs("layers");
            if(layers.empty() || layers.back()!=top)return tr("Select the top layer of the track.");
            if(!add && !enableCurves && layers.size()==1)return tr("The base layer cannot be removed.");
            for(int ref:layers)
                if(ref<0 || src[ref].type!=layer.type)return tr("This log has missing or incompatible layers.");
            if(auto info=log.find("curveinfo")){
                const int ref=log.ref("curveinfo");
                const bool curved=curve?curve->b.writeCurve!=nullptr:motion->curved;
                if(info->kind!=1 || (ref>=0)!=curved || (enableCurves && ref>=0))
                    return tr("The track has inconsistent curve interpolation metadata.");
            }else if(curve?curve->b.writeCurve!=nullptr:motion->curved)
                return tr("The track has inconsistent curve interpolation metadata.");
            int channels=0;
            for(auto &node:src.nodes)
                if(node.type=="DmeChannel" && node.ref("log")==owner)++channels;
            if(channels!=1)return tr("This log must belong to exactly one channel.");

            SessionFile::DmxWriter out;
            out.import(src,after);
            if(enableCurves){
                // Curve metadata is log-wide. Every layer needs its own
                // matching word array, even when the new default is linear.
                using namespace SessionFile;
                float lo=curve?curve->sliderLow:0,hi=curve?curve->sliderHigh:1;
                int width=curve?1:motion->rotation?4:3;
                QByteArray first;
                QSet<int> owned;
                for(int ref:layers)owned.insert(ref);
                for(auto &node:src.nodes)for(auto &attr:node.attrs)for(int ref:attr.refs)
                    if(owned.contains(ref) && (&node!=&log || attr.name!="layers"))
                        return tr("Another element references a layer on this track.");
                if(owned.size()!=int(layers.size()))return tr("A layer appears twice in this log.");
                for(int ref:layers){
                    auto &item=src[ref];
                    auto t=item.find("times"),v=item.find("values"),w=item.find("curvetypes");
                    auto packed=item.find("compressed");
                    bool encoded=!curve && packed && packed->kind==6 && !src.binary(*packed).empty();
                    if(!t || !t->count || t->kind!=21 || (w && (w->kind!=16 || w->count)) ||
                       (!encoded && (!v || v->kind!=kind || t->count!=v->count)))
                        return tr("Every layer needs at least one recorded key.");
                    if(ref==layers.front()){
                        if(!encoded)first=after.mid(int(v->data),width*4);
                        else if(ref==top && !motion->keys.isEmpty())
                            first=QByteArray(reinterpret_cast<const char*>(motion->keys.first().v),width*4);
                        else{
                            // A packed lower layer can be read via the native
                            // evaluator before any finite overlay starts.
                            float value[4]={};
                            if(!motion->log.below || !motion->log.below(motion->log,INT_MIN+1,value))
                                return tr("Unable to read the initial pose on the base layer.");
                            first=QByteArray(reinterpret_cast<const char*>(value),width*4);
                        }
                    }
                    if(curve)for(size_t j=0;j<v->count;++j){
                        float value=float(src.number(*v,j));
                        if(!qIsFinite(value))return tr("A layer contains an invalid value.");
                        lo=qMin(lo,value);hi=qMax(hi,value);
                    }
                    out.replaceField(src,ref,"curvetypes",16,word(int(t->count))+QByteArray(int(t->count)*4,0));
                }
                const char *infoType=curve?"DmeFloatCurveInfo":motion->rotation?"DmeQuaternionCurveInfo":"DmeVector3CurveInfo";
                int info=out.add(infoType,"curveinfo");
                out.replaceField(src,owner,"curveinfo",1,word(info));
                out.set(info,"defaultCurveType",2,word(0x0606));
                out.set(info,"minvalue",3,real(lo));
                out.set(info,"maxvalue",3,real(hi));
                // A plain layer holds its first sample before the first key.
                // Supply that value to the virtual left edge. The implicit
                // quaternion zero from movieobjects is not a valid rotation.
                QByteArray zero(4*width,0);
                if(width==4)zero.replace(12,4,real(1));
                bool explicitEdge=width==4 || first!=zero;
                out.set(info,"useEdgeInfo",4,flag(explicitEdge));
                out.set(info,"leftEdgeActive",4,flag(explicitEdge));
                out.set(info,"leftEdgeValue",kind-14,first);
                out.set(info,"leftEdgeCurveType",2,word(0x0606));
                out.set(info,"defaultEdgeZeroValue",kind-14,zero);
                out.set(info,"rightEdgeTime",7,word(0));
            }else if(add){
                // An empty ordinary layer falls through to the lower layers
                // at every tick until its first key is created.
                auto guid=QUuid::createUuid().toRfc4122();
                int next=out.add(layerType,QByteArray(layer.name.data(),int(layer.name.size())),guid);
                mapped[id]=clipGuid(guid.constData());
                const auto empty=SessionFile::word(0);
                out.set(next,"times",21,empty);
                out.set(next,"curvetypes",16,empty);
                out.set(next,"values",kind,empty);
                out.set(next,"compressed",6,empty);
                out.appendRefs(src,owner,"layers",QVector<int>()<<next);
            }else{
                mapped[id]=Transfer::guid(src,layers[layers.size()-2]);
                out.eraseElements(src,QSet<int>()<<top);
            }
            after=out.encode();
        }catch(const std::exception &ex){return QString::fromLocal8Bit(ex.what());}
        error=SessionFile::encodeOverrides(after,count,copies);
        if(!error.isEmpty())return error;
        ClipHistory::Change step;
        step.label=enableCurves?tr("Enable Key Interpolation"):add?tr("Add Animation Layer"):tr("Remove Animation Layer");
        restoreLayerSelection(step,mapped);
        return finishStructure(step,before,after,s.frame);
    }

    void restoreLayerSelection(ClipHistory::Change &step,const QMap<QString,QString> &mapped){
        step.from.frame=s.frame;
        step.from.selection=step.to.selection=s.uid(s.shotId);
        // Ctrl-click can leave currentItem pointing at a deselected row.
        // Do not turn keyboard focus into another selected control on reload.
        const auto selected=rememberedControls();
        auto current=sets->currentItem();
        if(!selected.contains(current))current=selected.isEmpty()?nullptr:selected.last();
        step.from.object=step.to.object=objectId(current);
        auto remap=[&](QString row){
            if(row.startsWith("2/") && mapped.contains(row.mid(2)))return "2/"+mapped.value(row.mid(2));
            return row;
        };
        for(auto item:selected){
            auto row=rowIdentity(item);if(row.isEmpty())continue;
            step.from.selectedControls<<row;
            step.to.selectedControls<<remap(row);
        }
        captureGraphFilter(step,mapped);
        step.from.currentControl=rowIdentity(current);
        step.to.currentControl=remap(step.from.currentControl);
        if(cleanProject())step.from.generation=ClipHistory::journal.generation;
    }

    QString flattenGraphTracks(const QStringList &ids,float threshold,int baseLayer,bool automatic=false){
        pause();
        if(movie || openRequested || shown!=s.frame)return tr("Wait for the current frame to finish loading.");
        QVector<ScriptFlatten> requests;
        for(const auto &id:ids)requests.append(ScriptFlatten{id,threshold,0,baseLayer});
        QByteArray after;
        QMap<int,int> copies;
        int count=0,failed=0;
        auto error=renderBase(after,nullptr,copies);
        if(!error.isEmpty())return error;
        QByteArray before=after;
        error=SessionFile::encodeOverrides(before,count,copies);
        if(!error.isEmpty())return error;
        QMap<QString,QString> mapped;
        error=writeFlattenBatch(after,s.film,requests,false,mapped,automatic?&failed:nullptr);
        if(!error.isEmpty())return error;
        if(!mapped.isEmpty()){
            error=SessionFile::encodeOverrides(after,count,copies);
            if(!error.isEmpty())return error;
            ClipHistory::Change step;
            step.label=tr("Flatten Animation Layers");
            restoreLayerSelection(step,mapped);
            error=finishStructure(step,before,after,s.frame);
            if(!error.isEmpty())return error;
        }
        return failed?tr("Skipped %1 tracks that could not be flattened safely.").arg(failed):QString();
    }

    QString flattenActiveGraphLayers(){
        if(timeline->mode!=2 || movie || openRequested || shown!=s.frame)return {};
        QSet<QString> ids;
        for(const auto &id:selectedScalars){
            auto c=curveFor(id);
            if(c && c->shot==s.shotId && !c->generated && c->b.layerCount>1)ids.insert(id);
        }
        for(auto i=selectedParts.constBegin();i!=selectedParts.constEnd();++i){
            auto pose=transforms.constFind(i.key());
            if(pose==transforms.constEnd() || pose->shot!=s.shotId)continue;
            for(int r=0;r<2;++r){
                if(!(i.value()&(r?0x70:0x0e)))continue;
                auto m=pose->part(r);
                if(m && m->animated && !m->generated && m->log.layerCount>1)ids.insert(m->id);
            }
        }
        if(ids.isEmpty())return {};
        return flattenGraphTracks(ids.values(),0.0001f,0,true);
    }
    bool autoFlattenQueued=false;
    void queueGraphFlatten(){
        if(!timeline->automaticGraphFlatten || !timeline->automaticGraphFlatten->isChecked() || autoFlattenQueued || syncing || timeline->mode!=2)return;
        autoFlattenQueued=true;
        QTimer::singleShot(0,this,[this](){
            autoFlattenQueued=false;
            if(!timeline->automaticGraphFlatten->isChecked() || syncing || timeline->mode!=2 || openRequested || scriptRunning || movie)return;
            auto error=flattenActiveGraphLayers();
            if(!error.isEmpty())statusBar()->showMessage(error,8000);
        });
    }
