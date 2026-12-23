    void addFalloffMenu(QMenu *menu){
        auto root=menu->addMenu(tr("Time Selection Falloff"));
        // Show the common choices first. Both sides use the same native
        // factor measured from the outer handle towards the hold region.
        for(int side:{2,0,1}){
            auto choices=root->addMenu(side==2?tr("Both Sides"):side?tr("Right"):tr("Left"));
            choices->menuAction()->setData(side);
            for(int type:{6,2,3,4,15,0,1,11,12,13,5,10,7,8,9,14}){
                if(type==0 || type==7)choices->addSeparator();
                auto action=choices->addAction(motionFalloffName(type),this,SLOT(triggerFalloff()));
                action->setCheckable(true);
                action->setData(side*16+type);
            }
        }
        connect(root,SIGNAL(aboutToShow()),this,SLOT(refreshFalloff()));
    }
    void showFalloffMenu(){
        auto root=qobject_cast<QMenu*>(sender());
        if(!root)return;
        // Read the current session on every open, including after undo,
        // adjustment restore, and reopening a saved document.
        for(auto branch:root->actions()){
            auto choices=branch->menu();
            if(!choices)continue;
            int side=branch->data().toInt();
            int left=motionDefaults.falloff[0],right=motionDefaults.falloff[1];
            int type=side==2?(left==right?left:-1):side?right:left;
            branch->setText((side==2?tr("Both Sides (%1)"):side?tr("Right (%1)"):tr("Left (%1)")).arg(motionFalloffName(type)));
            branch->setEnabled(!movie && !openRequested);
            for(auto action:choices->actions())if(action->isCheckable())
                action->setChecked(type>=0 && action->data().toInt()==side*16+type);
        }
    }
    bool restoreMotionFalloff(int left,int right){
        if(left<0 || left>15 || right<0 || right>15)return false;
        motionDefaults.falloff[0]=left;
        motionDefaults.falloff[1]=right;
        timeline->update();
        return true;
    }
    void chooseMotionFalloff(){
        auto action=qobject_cast<QAction*>(sender());
        if(!action || movie || openRequested)return;
        bool ok=false;
        int code=action->data().toInt(&ok);
        if(!ok || code<0 || code>=48)return;
        const int side=code/16;
        applyMotionFalloff(side,code%16,side==2?tr("Change Time Selection Falloff"):
            side?tr("Change Right Falloff"):tr("Change Left Falloff"));
    }
    // The 1-4 shortcuts and the Falloff Interpolation context menu run
    // CQMotionEditorController::ChangeFalloffInterpolationType (0x11a2d0),
    // whose undo entry is named for every side alike.
    void applyMotionFalloff(int side,int type){
        applyMotionFalloff(side,type,tr("Change falloff interpolation type"));
    }
    void applyMotionFalloff(int side,int type,const QString &title){
        if(movie || openRequested || side<0 || side>2 || type<0 || type>15)return;
        int left=motionDefaults.falloff[0],right=motionDefaults.falloff[1];
        int newLeft=side==1?left:type,newRight=side==0?right:type;
        if(left==newLeft && right==newRight)return;
        struct FalloffEdit : QUndoCommand {
            Editor *editor;
            int oldLeft,oldRight,newLeft,newRight;
            FalloffEdit(Editor *e,int a,int b,int x,int y):editor(e),oldLeft(a),oldRight(b),newLeft(x),newRight(y){}
            void undo()override{editor->restoreMotionFalloff(oldLeft,oldRight);}
            void redo()override{editor->restoreMotionFalloff(newLeft,newRight);}
        };
        pause();
        auto edit=new FalloffEdit(this,left,right,newLeft,newRight);
        edit->setText(title);
        Floating::change(history,edit);
    }
