    // PET uses its own keys in the shared layout file. The film's pane and
    // window state are never changed by restoring this tool.
    void restorePetLayout(QMenu *view){
        auto &prefs=editor->settings;
        const QString base="ParticleEditor/";
        const QRect saved=prefs.value(base+"normalRect").toRect();
        bool onScreen=false;
        if(saved.isValid())for(auto screen:QGuiApplication::screens()){
            const QRect visible=saved.intersected(screen->availableGeometry());
            if(visible.width()>=100 && visible.height()>=32){onScreen=true;break;}
        }
        if(onScreen)restoreGeometry(prefs.value(base+"geometry").toByteArray());
        else{
            auto screen=editorFrame->screen();
            if(!screen)screen=QGuiApplication::primaryScreen();
            if(screen){
                const QRect available=screen->availableGeometry();
                resize(qMin(width(),available.width()),qMin(height(),available.height()));
                move(available.center()-rect().center());
            }
        }
        // Panes are keyed by their retail View item names; the View menu
        // order follows CPetViewMenuButton rather than the screen layout.
        // Migrate the old pane0..pane3 keys (browser, properties, viewport, particlepreview).
        {
            const char *legacy[]={"browser","properties","viewport","particlepreview"};
            for(int i=0;i<4;++i){
                const QString old=base+QString("pane%1").arg(i);
                if(!prefs.contains(old))continue;
                if(!prefs.contains(base+"pane_"+legacy[i]))prefs.setValue(base+"pane_"+legacy[i],prefs.value(old));
                prefs.remove(old);
            }
        }
        for(auto action:view->actions())if(action->isCheckable() && !action->objectName().isEmpty())
            action->setChecked(prefs.value(base+"pane_"+action->objectName(),true).toBool());
        // A corrupt or missing splitter record keeps the default sizes.
        auto restore=[&](QSplitter *split,const char *name){
            auto value=prefs.value(base+name).toByteArray();
            return value.isEmpty() || split->restoreState(value);
        };
        if(!restore(columns,"columns") || !restore(left,"left") || !restore(right,"right") || !restore(previewSplit,"preview") || !restore(propertySplit,"properties"))defaults();
    }
    void savePetLayout(QMenu *view){
        auto &prefs=editor->settings;
        const QString base="ParticleEditor/";
        prefs.setValue(base+"geometry",saveGeometry());
        prefs.setValue(base+"normalRect",normalGeometry().isValid()?normalGeometry():geometry());
        prefs.setValue(base+"columns",columns->saveState());
        prefs.setValue(base+"left",left->saveState());
        prefs.setValue(base+"right",right->saveState());
        prefs.setValue(base+"preview",previewSplit->saveState());
        prefs.setValue(base+"properties",propertySplit->saveState());
        for(auto action:view->actions())if(action->isCheckable() && !action->objectName().isEmpty())
            prefs.setValue(base+"pane_"+action->objectName(),action->isChecked());
        prefs.sync();
    }
