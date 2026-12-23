    void attachExistingSets(){
        pause();
        // 0x8ce70 does nothing without a film clip (the plus menu disables it).
        if(movie || openRequested || shown!=s.frame || s.shotId==-1)return;
        auto shot=s.uid(s.shotId);
        QByteArray before,after;
        QMap<int,int> copies;
        int count=0;
        auto error=renderBase(after,nullptr,copies);
        QStringList chosen;
        if(error.isEmpty())try{
            dmx::Document src(dmx::Bytes(after.begin(),after.end()));
            int film=Transfer::find(src,shot);
            ExistingSet::Candidates available(src,film);
            chosen=ExistingSet::pick(this,src,available,settings,viewport,secondary);
            if(chosen.isEmpty())return;
            if(movie || openRequested || shown!=s.frame || shot!=s.uid(s.shotId))return;
            before=after;
            error=SessionFile::encodeOverrides(before,count,copies);
            if(error.isEmpty())ExistingSet::attach(after,src,film,available,chosen);
        }catch(const std::exception &ex){error=QString::fromLocal8Bit(ex.what());}
        if(error.isEmpty())error=SessionFile::encodeOverrides(after,count,copies);
        if(error.isEmpty()){
            ClipHistory::Change step;
            step.label=tr("Create Animation Set(s) for Existing Element(s)");
            step.from.frame=s.frame;step.from.object=step.to.object=chosen.first();
            step.from.selection=step.to.selection=shot;
            if(cleanProject())step.from.generation=ClipHistory::journal.generation;
            error=finishStructure(step,before,after,s.frame);
        }
        if(!error.isEmpty())QMessageBox::warning(this,tr("Create Animation Set"),error);
    }
