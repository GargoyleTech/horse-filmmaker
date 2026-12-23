        struct SystemRelatives {
            QString name;
            QVector<int> parents,children;
        };
        QMap<int,SystemRelatives> relatives;

        void mapRelatives(){
            relatives.clear();
            const auto &src=*working;
            // Index the entire file so filtering never drops a navigation target.
            const auto list=src[0].refs(PetFile::listKey);
            for(int id:list)
                relatives[id].name=PetFile::name(src[id]);
            // CParticleSnapshotGrid::MapSystemRelatives walks the systems in
            // registration order and each parent's children in function order,
            // adding one unsorted entry per child function (repeats included).
            for(int id:list){
                auto parent=relatives.find(id);
                if(parent==relatives.end() || !parent->children.isEmpty())continue;
                for(int wrapper:src[id].refs("children")){
                    if(wrapper<0)continue;
                    auto target=relatives.find(src[wrapper].ref("child"));
                    if(target==relatives.end())continue;
                    parent->children<<target.key();
                    target->parents<<id;
                }
            }
            for(int row=0;row<systems->count();++row){
                auto item=systems->item(row);
                auto &links=relatives[item->data(Qt::UserRole).toInt()];
                auto describe=[&](QString label,const QVector<int> &ids){
                    QStringList names;
                    for(int id:ids){
                        if(names.size()==5){names<<tr("...");break;}
                        names<<relatives.constFind(id)->name;
                    }
                    return label.arg(ids.size())+(names.isEmpty()?QString():"  "+names.join(", "));
                };
                QStringList tip{links.name,describe(tr("Parents (%1)"),links.parents),
                                describe(tr("Children (%1)"),links.children)};
                if(!links.parents.isEmpty() || !links.children.isEmpty())
                    tip<<tr("Right-click to jump to a related system.");
                item->setToolTip(tip.join('\n').toHtmlEscaped().replace("\n","<br>"));
            }
        }

        void setupRelatives(){
            systems->setContextMenuPolicy(Qt::CustomContextMenu);
            connect(systems,&QListWidget::customContextMenuRequested,this,[this](const QPoint &pos){
                auto item=systems->itemAt(pos);
                if(!item)return;
                auto links=relatives.constFind(item->data(Qt::UserRole).toInt());
                if(links==relatives.cend())return;
                QMenu menu(this);
                auto addGroup=[&](QString label,const QVector<int> &ids){
                    auto group=menu.addMenu(label.arg(ids.size()));
                    group->setEnabled(!ids.isEmpty());
                    for(int id:ids){
                        QString name=relatives.constFind(id)->name;
                        group->addAction(name.replace("&","&&"))->setData(id);
                    }
                };
                addGroup(tr("Parents (%1)"),links->parents);
                addGroup(tr("Children (%1)"),links->children);
                auto action=menu.exec(systems->viewport()->mapToGlobal(pos));
                if(action && action->data().isValid())revealSystem(action->data().toInt());
            });
        }
