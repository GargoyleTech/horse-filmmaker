    void loadMapDialog(){
        if(movie || openRequested)return;
        QString level=s.map;
        if(!chooseMap(level))return;
        const bool changed=level.compare(s.map,Qt::CaseInsensitive)!=0;
        // A shot's level is showing: loading the session level replaces it.
        const bool shotLevel=!SessionMaps::autoLevel.isEmpty();
        SessionMaps::explicitLoad();
        // Retail Slot302 then always calls LoadLevel(NULL), also for the map
        // already loaded. The x64 host (movie.cpp) reloads only a changed or
        // unloaded map, so a same-map pick queues an unload first; the host
        // takes the unload, then the reload of the session map next frame.
        if(changed)SessionMaps::Change::select(level);
        else if(SessionMaps::levelLoaded && !shotLevel){
            if(take || inGame)return;
            pause();
            SessionMaps::unloadRequested=true;
        }
        SessionMaps::reloadRequested=true;
        statusBar()->showMessage(tr("Loading map %1...").arg(level),5000);
    }
