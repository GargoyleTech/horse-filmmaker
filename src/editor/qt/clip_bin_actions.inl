// CQChooseDropClipActionDialog and CQDropClipDialog (0xe6670).
static int binDag(const dmx::Document &doc,int set){
    if(set>=0)for(auto key:{"camera","light","gameModel","particleSystem"}){
        int dag=doc[set].ref(key);
        if(dag>=0 && SetDelete::target(doc[dag]))return dag;
    }
    return -1;
}
static QMap<QString,int> namedSets(const dmx::Document &doc,int shot){
    QMap<QString,int> result;
    for(int set:doc[shot].refs("animationSets"))if(set>=0){
        auto name=ClipPaste::name(doc[set]);
        if(result.contains(name))throw std::runtime_error("Resolve duplicate animation set names before replacing.");
        result[name]=set;
    }
    return result;
}
// Transform-control channels target DmeTransform elements; lock flags live on
// the scene DAG that owns that transform, not on the control itself.
static bool binLocked(const dmx::Document &doc,int set,const QMap<int,int> &dags){
    QVector<int> groups;groups<<doc[set].ref("rootControlGroup");
    QSet<int> seen;
    while(!groups.isEmpty()){
        int group=groups.takeLast();
        if(group<0 || seen.contains(group))continue;
        seen.insert(group);
        for(int child:doc[group].refs("children"))groups<<child;
        for(int control:doc[group].refs("controls"))if(control>=0 && doc[control].type=="DmeTransformControl"){
            for(auto field:{"positionChannel","orientationChannel"}){
                int channel=doc[control].ref(field);
                if(channel<0)continue;
                int dag=dags.value(doc[channel].ref("toElement"),-1);
                if(dag>=0 && doc[dag].ref("overrideParent")>=0 &&
                   (doc.num(dag,"overridePos") || doc.num(dag,"overrideRot")))return true;
            }
        }
    }
    return false;
}
bool chooseBinSets(const dmx::Document &doc,QVector<ClipBin::Match> &matches,QWidget *parent){
    // 0xe6670: title, close button only; an unfocusable tree with three
    // empty header labels, so the header bar stays visible for resizing.
    QDialog dialog(parent,Qt::Dialog|Qt::WindowTitleHint|Qt::CustomizeWindowHint|Qt::WindowCloseButtonHint);
    dialog.setWindowTitle(tr("Replace in Timeline"));dialog.setObjectName("DropClipDialog");
    QVBoxLayout layout(&dialog);
    QTreeWidget tree;tree.setColumnCount(3);tree.setHeaderLabels({QString(),QString(),QString()});
    tree.setFocusPolicy(Qt::NoFocus);tree.setAlternatingRowColors(true);
    tree.header()->setStretchLastSection(false);tree.header()->setSectionResizeMode(0,QHeaderView::Stretch);
    for(int col:{1,2})tree.header()->setSectionResizeMode(col,QHeaderView::ResizeToContents);
    layout.addWidget(&tree);
    auto group=[](QTreeWidgetItem *row,QString text){
        row->setText(0,text);row->setFlags(Qt::ItemIsEnabled|Qt::ItemIsAutoTristate|Qt::ItemIsUserCheckable);
        row->setCheckState(0,Qt::Checked);return row;
    };
    QMap<int,int> transformDags;
    for(int i=0;i<int(doc.nodes.size());++i){
        int transform=doc[i].ref("transform");
        if(transform>=0)transformDags[transform]=i;
    }
    int total=0;
    for(auto &m:matches){
        int shot=Transfer::find(doc,m.source),target=Transfer::find(doc,m.target);
        auto old=namedSets(doc,target);
        auto root=group(new QTreeWidgetItem(&tree),tr("Clip: %1").arg(m.name));
        QMap<QString,QTreeWidgetItem*> groups;
        QSet<int> rigged;
        for(int rig:doc[shot].refs("rigs"))if(rig>=0)
            for(int r:doc[rig].refs("animSetList"))if(r>=0)rigged.insert(doc[r].ref("animationSet"));
        for(int set:doc[shot].refs("animationSets")){
            int dag=binDag(doc,set);if(dag<0)continue;
            auto type=doc[dag].type;
            QString kind=type=="DmeCamera"?tr("Cameras"):type=="DmeProjectedLight"?tr("Lights"):
                         type=="DmeGameModel"?tr("Models"):tr("Particles");
            if(!groups.contains(kind))groups[kind]=group(new QTreeWidgetItem(),kind);
            auto row=new QTreeWidgetItem(groups[kind]);
            auto name=ClipPaste::name(doc[set]);
            row->setText(0,name+(dag==doc[shot].ref("camera")?tr(" (Active)"):QString()));
            row->setText(2,old.contains(name)?tr("Replace"):tr("Add"));
            bool locked=binLocked(doc,set,transformDags);
            if(locked || rigged.contains(set)){
                row->setText(1,locked?(rigged.contains(set)?tr("Locked, with Rig"):tr("Locked")):tr("with Rig"));
                for(int col=0;col<2;++col)row->setForeground(col,Qt::red);
            }
            row->setFlags(Qt::ItemIsEnabled|Qt::ItemIsUserCheckable);row->setCheckState(0,Qt::Checked);
            row->setData(0,Qt::UserRole,Transfer::guid(doc,dag));++total;
        }
        for(const auto &kind:{tr("Cameras"),tr("Lights"),tr("Models"),tr("Particles")})
            if(groups.contains(kind))root->addChild(groups[kind]);
        if(groups.isEmpty())root->setDisabled(true);
    }
    tree.expandAll();
    QLabel note(total?tr("Animation sets in <span style=\"color:#ff0000;\">red</span> have locked controls or rigs, which may cause problems with copying."):
                      tr("The dragged clips have no transferable animation sets."));
    note.setWordWrap(true);layout.addWidget(&note);
    QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
    layout.addWidget(&buttons);buttons.button(QDialogButtonBox::Ok)->setEnabled(total>0);
    connect(&buttons,&QDialogButtonBox::accepted,&dialog,&QDialog::accept);
    connect(&buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    tree.setMinimumSize(700,400);
    tree.header()->setSectionResizeMode(0,QHeaderView::Interactive);
    for(int col:{1,2})tree.header()->setSectionResizeMode(col,QHeaderView::Interactive);
    tree.setColumnWidth(0,500);tree.setColumnWidth(1,100);tree.setColumnWidth(2,100);
    if(dialog.exec()!=QDialog::Accepted)return false;
    for(int i=0;i<matches.size();++i){
        auto root=tree.topLevelItem(i);
        for(int j=0;j<root->childCount();++j){
            auto category=root->child(j);
            for(int k=0;k<category->childCount();++k){
                auto row=category->child(k);
                if(row->checkState(0)==Qt::Checked)matches[i].objects<<row->data(0,Qt::UserRole).toString();
            }
        }
    }
    matches.erase(std::remove_if(matches.begin(),matches.end(),[](const ClipBin::Match &m){return m.objects.isEmpty();}),matches.end());
    return !matches.isEmpty();
}
int chooseBinAction(const dmx::Document &doc,QVector<ClipBin::Match> &matches,bool &keep,bool &move,bool fromViewer){
    QWidget *parent=fromViewer?static_cast<QWidget*>(this):binDialog;
    // SlotOp4 0x1711e0 opens Choose Action without a close button. Escape
    // still cancels here; retail's reject() aliased its Replace result.
    QDialog dialog(parent,Qt::Dialog|Qt::WindowTitleHint|Qt::CustomizeWindowHint);
    dialog.setWindowTitle(fromViewer?tr("Replace in Timeline"):tr("Choose Action"));
    QVBoxLayout layout(&dialog);
    auto button=[&](QString label,int result){
        auto b=new QPushButton(label);layout.addWidget(b);
        connect(b,&QPushButton::clicked,&dialog,[&dialog,result]{dialog.done(result);});
    };
    if(fromViewer){
        QStringList names;for(const auto &m:matches)names<<m.name;
        auto label=new QLabel(names.join(", "));label->setTextFormat(Qt::PlainText);
        label->setWordWrap(true);label->setMaximumWidth(480);layout.insertWidget(0,label);
    }
    button(fromViewer?tr("Replace existing clips with selected clips"):tr("Replace existing clips with dragged clips"),1);
    // Retail spelling, string 0x10ab7a38.
    button(tr("Choose Animations Sets without changing existing timeframe..."),2);
    button(tr("Cancel"),0);
    int result=dialog.exec();
    if(result==2)return chooseBinSets(doc,matches,parent)?2:0;
    if(result!=1)return 0;
    if(std::all_of(matches.begin(),matches.end(),[](const ClipBin::Match &m){return m.timing;}))return 1;
    QDialog options(parent,Qt::Dialog|Qt::WindowTitleHint|Qt::CustomizeWindowHint|Qt::WindowCloseButtonHint);
    options.setWindowTitle(tr("Drop Clip Options"));
    QVBoxLayout box(&options);box.addWidget(new QLabel(tr("Timeframes do not match!")));
    QCheckBox existing(tr("Use existing timeframe(s)")),associated(tr("Move associated clips"));
    box.addWidget(&existing);box.addWidget(&associated);
    connect(&existing,&QCheckBox::toggled,&associated,&QWidget::setDisabled);
    QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);box.addWidget(&buttons);
    connect(&buttons,&QDialogButtonBox::accepted,&options,&QDialog::accept);
    connect(&buttons,&QDialogButtonBox::rejected,&options,&QDialog::reject);
    if(options.exec()!=QDialog::Accepted)return 0;
    keep=existing.isChecked();move=!keep && associated.isChecked();return 1;
}
// 0x1855a0 replaces sets by name, retaining the destination shot clock.
// Stage the new graph first so the last camera always has a successor.
QString mergeBinSets(QByteArray &data,const Transfer::Source &payload,const QVector<ClipBin::Match> &matches){
    dmx::Document src(dmx::Bytes(payload.data.begin(),payload.data.end()));
    for(const auto &m:matches){
        int shot=Transfer::find(src,m.source),active=src[shot].ref("camera");
        QSet<QString> replacing;
        QStringList remove;
        {
            dmx::Document dst(dmx::Bytes(data.begin(),data.end()));
            auto old=namedSets(dst,Transfer::find(dst,m.target));
            auto incoming=namedSets(src,shot);
            for(auto it=incoming.cbegin();it!=incoming.cend();++it){
                int dag=binDag(src,it.value());
                if(dag<0 || !m.objects.contains(Transfer::guid(src,dag)) || !old.contains(it.key()))continue;
                int prior=binDag(dst,old.value(it.key()));
                if(prior<0)return tr("A matching animation set has an unsupported scene target.");
                replacing.insert(it.key());remove<<Transfer::guid(dst,prior);
            }
        }
        QMap<int,int> remap;
        auto error=SetPaste::paste(data,m.target,payload.data,m.source,m.objects,0,remap,replacing);
        if(!error.isEmpty())return error;
        dmx::Document result(dmx::Bytes(data.begin(),data.end()));
        int target=Transfer::find(result,m.target);
        auto prefix=m.target+"/";
        if(active>=0 && remap.contains(active) && m.objects.contains(Transfer::guid(src,active))){
            int old=result[target].ref("camera");
            if(old>=0)for(auto key:{"fov","tone"})if(s.edits.contains(prefix+key)){
                auto value=s.edits.take(prefix+key);
                s.edits[prefix+Transfer::guid(result,old)+"/"+key]=value;
            }
            SessionFile::DmxWriter out;out.import(result,data);
            out.replaceField(result,target,"camera",1,SessionFile::word(remap[active]));data=out.encode();
        }
        for(auto id:m.objects){
            int dag=Transfer::find(src,id);
            if(!remap.contains(dag))return tr("A selected animation set could not be copied.");
            QString from=m.source+"/"+id+"/",to=prefix+Transfer::guid(result,remap[dag])+"/";
            for(auto it=payload.settings.lowerBound(from);it!=payload.settings.cend() && it.key().startsWith(from);++it)
                s.edits[to+it.key().mid(from.size())]=it.value();
            if(dag==active)for(auto key:{"fov","tone"})if(payload.settings.contains(m.source+"/"+key))
                s.edits[prefix+key]=payload.settings.value(m.source+"/"+key);
        }
        for(auto id:remove){
            bool removedActive=false;
            error=SetDelete::removeGraph(data,m.target,id,removedActive);
            if(!error.isEmpty())return error;
            if(removedActive){s.edits.remove(prefix+"fov");s.edits.remove(prefix+"tone");}
            auto owner=prefix+id+"/";
            auto it=s.edits.lowerBound(owner);
            while(it!=s.edits.end() && it.key().startsWith(owner))it=s.edits.erase(it);
        }
    }
    return {};
}
