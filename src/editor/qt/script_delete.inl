    // Commit deferred DmeTrack.RemoveClip calls as one non-ripple edit.
    // In particular, a zero-length clip has no frame to hit-test or select.
    QString removeScriptShots(const QStringList &ids){
        if(ids.isEmpty())return {};
        if(movie || openRequested)return tr("Finish the current operation before removing shots.");
        QSet<QString> requested;
        for(const auto &id:ids)requested.insert(id);
        QMap<QString,int> targets;
        for(int i=0;i<s.clips.size();++i){
            const Clip &c=s.clips[i];
            if(c.lane || !requested.contains(c.id))continue;
            if(targets.contains(c.id))return tr("A script shot appears more than once on the film track.");
            targets.insert(c.id,i);
        }
        if(targets.size()!=requested.size())return tr("A script shot is missing from the film track.");

        ClipHistory::Change step;
        step.label=tr("Execute Script");
        step.from.frame=s.frame;step.from.selection=ids.first();
        if(cleanProject())step.from.generation=ClipHistory::journal.generation;
        QByteArray before;
        int editorOnly=0;
        QString error=renderSession(before,editorOnly);
        if(!error.isEmpty())return error;
        QByteArray after=before;
        {
            // Each deletion re-encodes overrides from the live editor. Exclude
            // the whole batch so later passes never restore a removed shot's
            // keys. Leave the live session intact even on a partial failure.
            ClipDelete::OverrideScope saved;
            for(const auto &id:requested){
                const QString prefix=id+"/";
                auto it=s.edits.lowerBound(prefix);
                while(it!=s.edits.end() && it.key().startsWith(prefix))it=s.edits.erase(it);
            }
            for(int i:targets){
                error=deleteClipData(after,s.clips[i],false);
                if(!error.isEmpty())return error;
            }
        }
        return finishStructure(step,before,after,s.frame);
    }
#include "script_document_host.inl"
