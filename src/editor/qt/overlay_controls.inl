    void filmOverlay(QString id,bool remove){
        if(movie || openRequested || take || inGame || scriptRunning)return;
        auto effect=s.attachedOverlays.value(id);
        if(!remove && !effect.isEmpty())editMaterialOverlay(effect);
        else if(!remove || !effect.isEmpty())insertTimelineClip(0,s.frame,id,remove);
    }
    void editMaterialOverlay(QString id){
        if(movie || openRequested || take || inGame || scriptRunning || !fieldAccess)return;
        pause();
        const auto guid=QByteArray::fromHex(id.toLatin1());
        if(guid.size()!=16)return;
        OverlaySettings values;
        FieldMap initial,changes;
        auto fields=[&](bool read){
            auto field=[&](const char *name,int kind,QByteArray &bytes){
                FieldKey key{guid,name};
                if(read){
                    FieldData data{};
                    if(!fieldAccess(s.film,-1,guid.constData(),name,-1,data,kind,nullptr) ||
                       !data.value || data.type!=kind)return false;
                    bytes=kind==5?QByteArray(static_cast<const char*>(data.value)):
                        QByteArray(static_cast<const char*>(data.value),fieldWidth(kind));
                    initial[key]={kind,bytes,bytes};
                }else if(bytes!=initial.value(key).value){
                    FieldChange before;before.type=kind;
                    if(!fieldRead(-1,key,before) || before.value!=initial.value(key).value)return false;
                    initial[key]=before;
                    before.value=bytes;
                    if(!validField(key,before))return false;
                    changes[key]=before;
                }
                return true;
            };
            QByteArray material=values.material.toUtf8();
            auto color=values.color;
            QByteArray rgba;
            for(int component:{color.red(),color.green(),color.blue(),color.alpha()})rgba.append(char(component));
            if(!field("material",5,material) || !field("overlaycolor",8,rgba))return false;
            if(read){
                values.material=QString::fromUtf8(material);
                auto v=reinterpret_cast<const unsigned char*>(rgba.constData());
                values.color=QColor(v[0],v[1],v[2],v[3]);
            }
            auto scalar=[&](const char *name,int kind,auto &value){
                QByteArray bytes(reinterpret_cast<const char*>(&value),sizeof(value));
                if(!field(name,kind,bytes) || bytes.size()!=sizeof(value))return false;
                if(read)memcpy(&value,bytes.constData(),sizeof(value));
                return true;
            };
            return scalar("fullscreen",4,values.fullscreen) && scalar("useSubRect",4,values.useSubRect) &&
                scalar("left",2,values.left) && scalar("top",2,values.top) &&
                scalar("width",2,values.width) && scalar("height",2,values.height) &&
                scalar("subRectLeft",2,values.subRectLeft) && scalar("subRectTop",2,values.subRectTop) &&
                scalar("subRectWidth",2,values.subRectWidth) && scalar("subRectHeight",2,values.subRectHeight) &&
                scalar("movementAngle",3,values.movementAngle) && scalar("movementSpeed",3,values.movementSpeed);
        };
        auto title=tr("Overlay Properties");
        if(!fields(true)){QMessageBox::warning(this,title,tr("The overlay has missing or unsupported fields."));return;}
        if(!editOverlayDialog(this,values) || movie || openRequested || take || inGame)return;
        if(!fields(false)){QMessageBox::warning(this,title,tr("A changed property is animated, read-only or has changed since opening."));return;}
        if(changes.isEmpty())return;
        QList<FieldKey> applied;
        for(auto it=changes.cbegin();it!=changes.cend();++it){
            if(!applyField(it.key(),it.value())){
                while(!applied.isEmpty()){auto key=applied.takeLast();applyField(key,initial.value(key));}
                QMessageBox::warning(this,title,tr("Could not apply the overlay properties."));return;
            }
            applied.append(it.key());
        }
        history.beginMacro(title);
        for(auto key:applied)history.push(new FieldCommand(key,initial.value(key),changes.value(key)));
        history.endMacro();
    }
