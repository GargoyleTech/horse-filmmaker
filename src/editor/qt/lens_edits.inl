    // Spin boxes display degrees and physical tone scale even when the
    // editor curve stores normalized inputs to a camera expression.
    void syncLensSpins(bool rebuild){
        auto sync=[&](QDoubleSpinBox *box,const QString &name,float sampled){
            bool animate=timeline->mode!=0;
            QString key=lensKey(name);
            bool overrideActive=s.edits.contains(key);
            box->setEnabled(s.fov>0);
            box->setToolTip(!animate?tr("Override the shot camera for the whole shot."):
                overrideActive?tr("Key the current frame and clear the Clip Editor override."):
                tr("Key the shot camera at the current frame. Requires an animated channel."));
            if(box->hasFocus() && !rebuild && box->property("lensKey").toString()==key &&
               box->property("lensMode").toInt()==timeline->mode && box->property("lensFrame").toInt()==s.frame)return;
            box->setValue(s.get(key,sampled));
            // Keep the displayed (rounded) value. Focus changes alone should
            // never author a key, even when a loaded value exceeds the UI range.
            box->setProperty("lensShown",box->value());
            box->setProperty("lensKey",key);
            box->setProperty("lensMode",timeline->mode);
            box->setProperty("lensFrame",s.frame);
        };
        sync(fov,"fov",s.fov);sync(tone,"tone",s.tone);
    }
    void editLensSpin(QObject *source){
        if(source!=fov && source!=tone)return;
        auto box=source==fov?fov:tone;
        QString key=lensKey(source==fov?"fov":"tone");
        auto shown=box->property("lensShown");
        if(!shown.isValid() || box->value()==shown.toDouble())return;
        auto reject=[&](const QString &why){
            statusBar()->showMessage(why,5500);syncLensSpins(true);
        };
        if(box->property("lensKey").toString()!=key || box->property("lensFrame").toInt()!=s.frame ||
           box->property("lensMode").toInt()!=timeline->mode || this->shown!=s.frame){
            reject(tr("The camera, editor mode or playhead changed. Edit the displayed frame again."));return;
        }
        pause();
        float value=float(box->value());
        if(!timeline->mode){
            push(key,value);box->setProperty("lensShown",box->value());return;
        }
        auto lens=lensControl(source==fov?"fieldOfView":"toneMapScale");
        auto c=lens.valid && !lens.layer.isEmpty()?curveFor(lens.layer):nullptr;
        if(!c || !QtLensActive(c->b,s.frame)){
            reject(tr("No single editable camera channel at this frame. Use the Clip Editor for a shot-wide override."));return;
        }
        float raw=(value-lens.base)/lens.scale;
        if(!validLensSample(c,c->attribute,raw)){
            reject(tr("This value is outside the camera channel's valid range."));return;
        }
        int tick=c->time(s.frame);
        auto next=c->keys;next[tick]=raw;
        auto mask=generatedTicks.value(c->id);mask.remove(tick);
        history.beginMacro(source==fov?tr("Key field of view"):tr("Key tone map scale"));
        if(s.edits.contains(key))history.push(new Change(key,-1));
        history.push(new KeyEdit(c,next,0,&mask));
        history.endMacro();
        box->setProperty("lensShown",box->value());timeline->update();
    }
