        // One request per settled list selection. Keep the play/pause choice
        // independent of temporary stops while a document is being replaced.
        QTimer selectionTimer;
        QCache<QByteArray,ParticleDefs::Definition> previewCache{16*1024*1024};
        ParticleDefs::Definition previewDefinition(int id){
            auto result=ParticleDefs::extract(*working,data,id);
            // extract assigns new GUIDs to all nodes. Normalize only the GUID
            // slots in the private binary-5 headers for the cache comparison.
            // Reference indices, names, operator order and values stay intact.
            auto bytes=result.bytes;
            dmx::Document graph(dmx::Bytes(bytes.begin(),bytes.end()));
            int start=int(graph.tableEnd)+4;
            for(int i=0;i<int(graph.nodes.size());++i)
                memset(bytes.data()+start+24*i+8,0,16);
            auto key=QCryptographicHash::hash(bytes,QCryptographicHash::Sha256);
            if(auto cached=previewCache.object(key))return *cached;
            previewCache.insert(key,new ParticleDefs::Definition(result),int(result.bytes.size()));
            return result;
        }
        int previewTarget()const{
            if(lockPreview->isChecked() && !previewSystem.isEmpty()){
                for(int id:(*working)[0].refs(PetFile::listKey))
                    if(ParticleDefs::raw((*working)[id].guid)==previewSystem)return id;
                return -1;
            }
            return selected();
        }
        void clearPreview(){
            selectionTimer.stop();stop();previewSystem.clear();
            preview->resetEffect();controlRows();
        }
        void refreshPreview(bool documentChanged){
            int id=previewTarget();
            if(id<0 && lockPreview->isChecked()){
                QSignalBlocker block(lockPreview);lockPreview->setChecked(false);
                id=selected();
            }
            if(id<0){clearPreview();return;}
            auto guid=ParticleDefs::raw((*working)[id].guid);
            if(guid!=previewSystem){
                clearPreview();
                previewSystem=guid;
                selectionTimer.start();
                return;
            }
            if(!documentChanged)return;
            if(selectionTimer.isActive())return;
            try{
                auto next=previewDefinition(id);
                if(next.uid!=preview->effect.uid){
                    preview->effect=next;
                    preview->used=preview->numeric=0;preview->cpCount=1;
                    preview->probe();controlRows();updateHelper();
                    preview->sample(time->value());
                    if(preview->count<0)stop();
                }
            }catch(const std::exception &ex){
                clearPreview();preview->note=utf(ex.what());preview->update();
            }
        }
        void startPreview(bool resume=false){
            if(!working || previewTarget()<0)return;
            simulate();
            if((resume || editor->settings.value("ParticleEditor/PlayOnSelection",true).toBool()) && preview->count>=0 && !preview->effect.bytes.isEmpty()){
                play->setText(tr("Pause"));clock.start(50);
            }
        }
