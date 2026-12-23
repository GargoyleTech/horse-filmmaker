    // Retail 0x83130 changes an existing normalized control -> expression
    // channel. A direct float channel has no conversion to reparameterize.
    struct SliderBinding {
        QByteArray control,op;
        float initialValue=0,initialDefault=0;
        FieldKey low()const{return {op,"lo"};}
        FieldKey high()const{return {op,"hi"};}
        FieldKey neutral()const{return {control,"defaultValue"};}
        FieldKey input()const{return {control,"value"};}
        bool edited()const{
            return fieldEdits.contains(low()) || fieldEdits.contains(high()) ||
                   fieldEdits.contains(neutral()) || fieldEdits.contains(input());
        }
    };
    // Per Editor. A newly opened session (including a structural undo)
    // gets a fresh index over its own s.basis and original field values.
    QMap<QString,SliderBinding> sliderBindings;
    QMap<QString,QByteArray> transformDefaults;
    bool slidersIndexed=false;
    void indexSliderBindings(){
        if(slidersIndexed || s.basis.isEmpty())return;
        slidersIndexed=true;
        try{
            const auto &raw=s.basis;
            dmx::Document doc(dmx::Bytes(raw.begin(),raw.end()));
            QMap<int,int> inputs,users;
            for(auto &ch:doc.nodes)if(ch.type=="DmeChannel"){
                if(ch.str("toAttribute")=="value")++inputs[ch.ref("toElement")];
                if(ch.str("fromAttribute")=="value")++users[ch.ref("fromElement")];
            }
            for(int i=0;i<int(doc.nodes.size());++i){
                auto &ch=doc[i];if(ch.type!="DmeChannel")continue;
                int owner=ch.ref("fromElement"),target=ch.ref("toElement");
                if(owner>=0 && target>=0 && doc[owner].type=="DmeTransformControl" && doc[target].type=="DmeTransform"){
                    for(int r=0;r<2;++r){
                        if(doc[owner].ref(r?"orientationChannel":"positionChannel")!=i ||
                           ch.str("toAttribute")!=(r?"orientation":"position"))continue;
                        auto key=staticId(SceneTree::guid(doc,target),r);
                        if(transformDefaults.contains(key))transformDefaults[key].clear();
                        else transformDefaults[key]=QByteArray(doc[owner].guid.data(),16);
                    }
                }
                int op=ch.ref("toElement"),control=ch.ref("fromElement"),log=ch.ref("log");
                if(op<0 || control<0 || log<0 || doc[op].type!="DmeExpressionOperator" ||
                   ch.str("toAttribute")!="value" || ch.str("fromAttribute")!="value" ||
                   doc[control].ref("channel")!=i || inputs.value(op)!=1 || users.value(control)!=1 ||
                   doc[log].type!="DmeFloatLog" || doc[log].refs("layers").size()!=1)continue;
                int layer=doc[log].refs("layers").front();
                if(layer<0 || doc[layer].type!="DmeFloatLogLayer")continue;
                // A log with its own empty-layer fallback would require
                // a second editable value beyond the control and driver.
                if(doc.num(log,"usedefaultvalue")!=0){
                    auto samples=doc[layer].find("values");
                    if(!samples || !samples->count)continue;
                }
                auto scalar=[&](int node,const char *key){auto a=doc[node].find(key);return a && a->kind==3;};
                if(!scalar(op,"lo") || !scalar(op,"hi") || !scalar(op,"value") ||
                   !scalar(control,"defaultValue") || !scalar(control,"value"))continue;
                auto expr=doc[op].str("expr");
                if(QByteArray(expr.data(),int(expr.size())).replace(" ","")!="lerp(value,lo,hi)")continue;
                SliderBinding b;
                b.control=QByteArray(doc[control].guid.data(),16);b.op=QByteArray(doc[op].guid.data(),16);
                b.initialValue=float(doc.num(control,"value"));b.initialDefault=float(doc.num(control,"defaultValue"));
                if(!qIsFinite(b.initialValue) || !qIsFinite(b.initialDefault))continue;
                sliderBindings.insert(QString::fromLatin1(QByteArray(doc[layer].guid.data(),16).toHex()),b);
            }
        }catch(const std::exception &){sliderBindings.clear();transformDefaults.clear();}
    }
    static float sliderFloat(const FieldChange &field){
        float value;memcpy(&value,field.value.constData(),4);return value;
    }
    bool readSliderRange(Curve *c,SliderBinding &b,FieldMap &fields){
        if(!c || c->generated || c->shot!=s.shotId)return false;
        indexSliderBindings();
        if(!sliderBindings.contains(c->id))return false;
        b=sliderBindings.value(c->id);
        FieldKey expr={b.op,"expr"};FieldChange text;
        if(!fieldRead(-1,expr,text) || text.type!=5 || fieldText(text).remove(' ')!="lerp(value,lo,hi)")return false;
        for(auto key:{b.low(),b.high(),b.neutral(),b.input()}){
            FieldChange change;
            if(!fieldRead(-1,key,change) || change.type!=3 || !validField(key,change))return false;
            fields.insert(key,change);
        }
        float width=sliderFloat(fields.value(b.high()))-sliderFloat(fields.value(b.low()));
        return width>0 && qIsFinite(width);
    }
    bool canRemap(Curve *c){
        SliderBinding b;FieldMap fields;
        return readSliderRange(c,b,fields);
    }
    // The operator input is a driven field. Keep it out of Element Viewer
    // adjustments, but mirror the persistent control's input on native save.
    QString exportWithSliderRanges(QByteArray &output,const QString &omitBiped){
        if(fieldEdits.isEmpty())return exportAnimation(output,omitBiped);
        indexSliderBindings();
        struct Scope {
            QList<FieldKey> added;
            ~Scope(){for(auto &k:added)fieldEdits.remove(k);}
        } scope;
        for(const auto &b:sliderBindings)if(b.edited()){
            FieldKey key={b.op,"value"};
            if(fieldEdits.contains(key))continue;
            FieldChange f;f.type=3;
            f.value=fieldEdits.contains(b.input())?fieldEdits.value(b.input()).value:SessionFile::real(b.initialValue);
            scope.added.append(key);fieldEdits.insert(key,f);
        }
        return exportAnimation(output,omitBiped);
    }
    static bool applySliderDefault(Curve &c,const SliderBinding &b,bool refreshInput=true){
        if(c.base.isEmpty()){
            float input=fieldEdits.contains(b.input())?sliderFloat(fieldEdits.value(b.input())):b.initialValue;
            // No play key is available to refresh this driven input on
            // a seek. Update just the verified expression's live value.
            if(refreshInput && c.keys.isEmpty() && (b.edited() || (c.hasEmptyValue && input!=c.emptyValue))){
                FieldData result={};
                if(!fieldAccess || !fieldAccess(s.film,-1,b.op.constData(),"value",-1,result,3,&input))return false;
            }
            c.hasEmptyValue=true;
            c.emptyValue=input;
        }
        c.neutral=fieldEdits.contains(b.neutral())?sliderFloat(fieldEdits.value(b.neutral())):b.initialDefault;
        return true;
    }
    void initEmptySlider(Curve *c){
        if(!c || c->generated || !c->base.isEmpty())return;
        indexSliderBindings();
        auto binding=sliderBindings.constFind(c->id);
        if(binding!=sliderBindings.constEnd())applySliderDefault(*c,binding.value(),false);
    }
    bool syncRemapNeutrals(const QMap<QString,Keys> &logs){
        if(!fieldEdits.isEmpty())indexSliderBindings();
        for(auto it=sliderBindings.constBegin();it!=sliderBindings.constEnd();++it)
            if(auto c=curveFor(it.key()))if(!applySliderDefault(*c,it.value()))return false;
        for(auto i=logs.constBegin();i!=logs.constEnd();++i){
            auto c=curveFor(i.key());
            if(c && c->lensOperator!=-1)for(float value:i.value())
                if(!validLensSample(c,c->attribute,value))return false;
        }
        return true;
    }
    struct RemapCommand:QUndoCommand {
        Editor *editor;
        QString layer;
        SliderBinding binding;
        FieldMap before,after;
        Keys oldKeys,newKeys;
        bool initial=true;
        bool install(const FieldMap &next,const FieldMap &previous,const Keys &keys){
            auto c=curveFor(layer);if(!c)return false;
            for(auto i=next.constBegin();i!=next.constEnd();++i){
                if(i->value==previous.value(i.key()).value || applyField(i.key(),i.value()))continue;
                for(auto j=previous.constBegin();j!=previous.constEnd();++j)applyField(j.key(),j.value());
                return false;
            }
            if(!applySliderDefault(*c,binding)){
                for(auto j=previous.constBegin();j!=previous.constEnd();++j)applyField(j.key(),j.value());
                return false;
            }
            c->apply(keys);
            editor->selectControl();
            return true;
        }
        void undo()override{install(before,after,oldKeys);}
        void redo()override{if(!initial)install(after,before,newKeys);initial=false;}
    };
    void remapSlider(Curve *c){
        pause();
        SliderBinding b;FieldMap fields;
        if(movie || openRequested || !readSliderRange(c,b,fields))return;
        QString layer=c->id;
        float lo=sliderFloat(fields.value(b.low())),hi=sliderFloat(fields.value(b.high()));
        float span=hi-lo,def=lo+span*sliderFloat(fields.value(b.neutral()));
        // CQtMultiInputDialog 0xfe840: title-only frame, fixed-size form,
        // QDoubleValidator line edits and Ok/Cancel buttons. x64 shows nine
        // significant digits instead of retail's 'f',3 so small ranges
        // (e.g. 0.0005) survive an unedited Ok.
        QDialog dialog(this,Qt::Dialog|Qt::WindowTitleHint|Qt::CustomizeWindowHint);
        dialog.setWindowTitle(tr("Edit Min/Max/Default"));
        QFormLayout form(&dialog);
        form.setSizeConstraint(QLayout::SetFixedSize);
        auto input=[&](QString label,float value){
            auto line=new QLineEdit(QString::number(value,'g',9));
            // Match the C-locale toFloat below, whatever the user locale.
            auto check=new QDoubleValidator(line);check->setLocale(QLocale::c());
            line->setValidator(check);
            form.addRow(label,line);return line;
        };
        auto low=input(tr("Min:"),lo),high=input(tr("Max:"),hi),neutral=input(tr("Default:"),def);
        QDialogButtonBox buttons;
        buttons.addButton(tr("Ok"),QDialogButtonBox::AcceptRole);
        buttons.addButton(tr("Cancel"),QDialogButtonBox::RejectRole);
        form.addRow(&buttons);
        connect(&buttons,SIGNAL(accepted()),&dialog,SLOT(accept()));
        connect(&buttons,SIGNAL(rejected()),&dialog,SLOT(reject()));
        if(dialog.exec()!=QDialog::Accepted)return;
        bool okLo,okHi,okDefault;
        float a=low->text().toFloat(&okLo),z=high->text().toFloat(&okHi),d=neutral->text().toFloat(&okDefault);
        float width=z-a;
        if(!okLo || !okHi || !okDefault || !qIsFinite(width) || !(width>0 && d>=a && d<=z)){
            QMessageBox::warning(this,tr("Invalid Min/Max/Default"),tr("Min must be less than max (not equal), and default should be in the [min,max] range. (including min and max)"));
            return;
        }
        if(a==lo && z==hi && d==def)return;
        c=curveFor(layer);if(!c || c->shot!=s.shotId || openRequested)return;
        float scale=span/width,bias=(lo-a)/width;
        float current=(sliderFloat(fields.value(b.input()))*span+lo-a)/width;
        if(!qIsFinite(scale) || !qIsFinite(bias) || !qIsFinite(current)){
            QMessageBox::warning(this,dialog.windowTitle(),tr("The new range exceeds the precision of this control."));return;
        }
        Keys keys=c->keys;
        for(auto i=keys.begin();i!=keys.end();++i){
            // RemapFloatLogValues rescales every key of the top layer
            // without clamping, so a narrower range keeps the animation.
            i.value()=i.value()*scale+bias;
            if(!qIsFinite(i.value())){
                QMessageBox::warning(this,dialog.windowTitle(),tr("The new range cannot represent the animation."));return;
            }
        }
        auto command=new RemapCommand;
        command->setText(tr("Set Control Min/Max/Default"));
        command->editor=this;command->layer=layer;command->binding=b;
        command->oldKeys=c->keys;command->newKeys=keys;
        command->before=command->after=fields;
        command->after[b.low()].value=SessionFile::real(a);
        command->after[b.high()].value=SessionFile::real(z);
        command->after[b.neutral()].value=SessionFile::real(qBound(0.f,(d-a)/width,1.f));
        command->after[b.input()].value=SessionFile::real(qBound(0.f,current,1.f));
        if(!command->install(command->after,command->before,keys)){
            delete command;QMessageBox::warning(this,dialog.windowTitle(),tr("Unable to update the control fields."));return;
        }
        history.push(command);
    }
