    void loadMapDialog(){
        if(movie || openRequested)return;
        QString level=s.map;
        if(!chooseMap(level))return;
        const bool changed=level.compare(s.map,Qt::CaseInsensitive)!=0;
        // A shot's level is showing: loading the session level replaces it.
        const bool shotLevel=!SessionMaps::autoLevel.isEmpty();
        SessionMaps::explicitLoad();
        // Host only reloads on change or unload, so queue an unload to force a same-map reload.
        if(changed)SessionMaps::Change::select(level);
        else if(SessionMaps::levelLoaded && !shotLevel){
            if(take || inGame)return;
            pause();
            SessionMaps::unloadRequested=true;
        }
        SessionMaps::reloadRequested=true;
        statusBar()->showMessage(tr("Loading map %1...").arg(level),5000);
    }
