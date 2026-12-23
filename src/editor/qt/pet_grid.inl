        // Qt's uniform-size hint can come from an unloaded item. Reserve a
        // full cell even while the last thumbnail is still pending.
        struct SnapshotDelegate final:QStyledItemDelegate {
            using QStyledItemDelegate::QStyledItemDelegate;
            QSize sizeHint(const QStyleOptionViewItem &o,const QModelIndex &i)const override{
                return QSize(138,114);
            }
            void paint(QPainter *p,const QStyleOptionViewItem &o,const QModelIndex &i)const override{
                p->save();
                const bool active=o.state&QStyle::State_Selected;
                auto r=o.rect.adjusted(2,2,-2,-2);
                p->fillRect(r,o.palette.color(active?QPalette::Highlight:QPalette::AlternateBase));
                auto image=QRect(r.center().x()-59,r.top()+2,120,88);
                // CParticleSnapshotPanel::SetParticleSystem: a system that
                // fails to load gets a (64,0,0) tile and an "ERROR: " caption.
                const bool failed=i.data(Qt::UserRole+1).toBool();
                p->fillRect(image,failed?QColor(64,0,0):QColor(32,32,32));
                auto icon=qvariant_cast<QIcon>(i.data(Qt::DecorationRole));
                if(!icon.isNull())icon.paint(p,image);
                p->setPen(o.palette.color(active?QPalette::HighlightedText:QPalette::Text));
                auto label=r.adjusted(3,90,-3,0);
                auto caption=failed?QStringLiteral("ERROR: ")+i.data().toString():i.data().toString();
                p->drawText(label,Qt::AlignCenter,o.fontMetrics.elidedText(caption,Qt::ElideMiddle,label.width()));
                if(o.state&QStyle::State_HasFocus){p->setPen(o.palette.color(QPalette::HighlightedText));p->drawRect(r.adjusted(0,0,-1,-1));}
                p->restore();
            }
        };
        QCheckBox *showSnapshots;
        QTimer snapshotTimer;
        int hoverId=-1,hoverMs=0;
        void revealSystem(int id){
            if(!relatives.contains(id))return;
            if(!relatives[id].name.contains(filter->text(),Qt::CaseInsensitive)){
                QSignalBlocker block(filter);filter->clear();showData(data,id);
            }
            for(int i=0;i<systems->count();++i){
                auto item=systems->item(i);
                if(item->data(Qt::UserRole).toInt()!=id)continue;
                systems->setCurrentItem(item,QItemSelectionModel::ClearAndSelect);
                systems->scrollToItem(item);systems->setFocus();break;
            }
        }
        void snapshotTick(){
            if(!working || !systems->isVisible() || !systems->count() || QApplication::activeModalWidget()!=this && QApplication::activeModalWidget())return;
            auto port=systems->viewport();
            auto hover=port->underMouse()?systems->itemAt(port->mapFromGlobal(QCursor::pos())):nullptr;
            QListWidgetItem *next=nullptr;
            // Lay out uniform static cells. Only one native readback per tick,
            // even when a filter exposes hundreds of previously unseen systems.
            for(int i=0;i<systems->count();++i){
                auto item=systems->item(i);
                if(!item->icon().isNull())continue;
                auto r=systems->visualItemRect(item);
                if(r.top()>=port->height())break;
                if(r.intersects(port->rect())){next=item;break;}
            }
            if(!next && !hover){hoverId=-1;return;}
            if(!next)next=hover;
            int id=next->data(Qt::UserRole).toInt(),ms=750;
            if(next==hover){
                if(hoverId!=id){hoverId=id;hoverMs=0;}
                hoverMs=(hoverMs+100)%5000;ms=hoverMs;
            }
            QImage image;int result=-1;bool thrown=false;
            try{image=PetPreview::snapshot(previewDefinition(id),ms,&result);}
            catch(const std::exception &){thrown=true;}
            // Only a bad definition (exception, or config read -2, lookup -3,
            // creation -4) is an error; -1 also means no particle manager or
            // bad camera, and -5/-6/-7 are missing export/target/sync context.
            const bool failed=image.isNull() && (thrown || (result<=-2 && result>=-4));
            if(image.isNull()){
                image=QImage(120,88,QImage::Format_RGB32);image.fill(failed?QColor(64,0,0):QColor(32,32,32));
                if(!failed){QPainter p(&image);p.setPen(Qt::lightGray);p.drawText(image.rect(),Qt::AlignCenter,tr("No preview"));}
            }
            next->setData(Qt::UserRole+1,failed);
            next->setIcon(QIcon(QPixmap::fromImage(image)));
        }
        void setupGrid(QVBoxLayout *browser){
            showSnapshots=new QCheckBox(tr("Show Previews"));
            showSnapshots->setToolTip(tr("Hover to animate. Right-click for parents and children."));
            browser->addWidget(showSnapshots);
            setupRelatives();
            connect(&snapshotTimer,&QTimer::timeout,this,[this]{snapshotTick();});
            auto standard=systems->itemDelegate();
            auto cards=new SnapshotDelegate(systems);
            auto toggle=[this,standard,cards](bool on){
                systems->setItemDelegate(on?cards:standard);
                snapshotTimer.stop();
                systems->setViewMode(on?QListView::IconMode:QListView::ListMode);
                systems->setMovement(QListView::Static);
                systems->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
                systems->setResizeMode(QListView::Adjust);
                systems->setUniformItemSizes(true);
                systems->setAlternatingRowColors(!on);
                systems->setGridSize(on?QSize(138,114):QSize());
                systems->setIconSize(on?QSize(120,88):QSize());
                systems->setTextElideMode(Qt::ElideMiddle);
                if(on)snapshotTimer.start(100);
                else for(int i=0;i<systems->count();++i)systems->item(i)->setIcon({});
                if(auto item=systems->currentItem())systems->scrollToItem(item);
            };
            toggle(editor->settings.value("ParticleEditor/Snapshots",true).toBool());
            showSnapshots->setChecked(snapshotTimer.isActive());
            // CParticleSnapshotGrid shows "<No Systems>" over an empty grid.
            auto none=new QLabel(tr("<No Systems>"),systems->viewport());
            none->setTextFormat(Qt::PlainText);none->setAttribute(Qt::WA_TransparentForMouseEvents);
            none->move(8,8);none->adjustSize();none->setVisible(!systems->count());
            auto model=systems->model();
            auto empty=[this,none]{none->setVisible(!systems->count());};
            connect(model,&QAbstractItemModel::rowsInserted,none,empty);
            connect(model,&QAbstractItemModel::rowsRemoved,none,empty);
            connect(model,&QAbstractItemModel::modelReset,none,empty);
            connect(showSnapshots,&QCheckBox::toggled,this,[this,toggle](bool on){
                editor->settings.setValue("ParticleEditor/Snapshots",on);toggle(on);
            });
        }
