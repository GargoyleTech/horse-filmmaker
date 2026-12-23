    // Present only the visible keys, even for a long captured performance.
    struct PresetSampleModel : QAbstractTableModel {
        Samples keys;
        int part=0;
        QString scalar;
        int dimensions()const{return UserPresets::sampleWidth(part);}
        int rowCount(const QModelIndex &p={})const override{return p.isValid()?0:int(keys.size());}
        int columnCount(const QModelIndex &p={})const override{return p.isValid()?0:3+dimensions()+int(!scalar.isEmpty());}
        QVariant headerData(int i,Qt::Orientation dir,int role)const override{
            if(role!=Qt::DisplayRole)return {};
            if(dir==Qt::Vertical)return i+1;
            if(i==0)return tr("Offset ticks");
            if(i==1)return tr("Offset (s)");
            if(i==2)return tr("Shot time (s)");
            if(!part)return i==3?tr("Value"):tr("Resolved");
            return QString("XYZW").mid(i-3,1);
        }
        QVariant data(const QModelIndex &index,int role)const override{
            if(!index.isValid() || index.row()>=keys.size())return {};
            if(role==Qt::TextAlignmentRole)return int(Qt::AlignRight|Qt::AlignVCenter);
            if(role!=Qt::DisplayRole)return {};
            const auto &k=keys.at(index.row());int i=index.column();
            if(!i)return k.tick;
            if(i==1 || i==2)return QString::number((qint64(k.tick)+(i==2?s.shotTicks:0))/10000.,'f',4);
            if(i-3<dimensions())return QString::number(k.v[i-3],'g',9);
            auto c=curveFor(scalar);float value;
            if(!c || !scenePresetValue(*c,k.v[0],value))return tr("Unavailable");
            return QString::number(value,'g',9);
        }
        void load(int channel,const Samples &values,QString id){
            beginResetModel();part=channel;keys=values;scalar=id;endResetModel();
        }
    };
    struct PresetPlot : QWidget {
        PresetSampleModel *model;
        QTableView *table;
        QColor colors[4]={QColor(248,122,111),QColor(141,210,100),QColor(100,175,249),QColor(220,185,250)};
        explicit PresetPlot(PresetSampleModel *m,QTableView *t):model(m),table(t){
            setMinimumSize(230,105);setCursor(Qt::CrossCursor);
            setToolTip(tr("Click to inspect the nearest sample. Gold marks the selected key. The dotted line marks the playhead."));
        }
        double xAt(int tick)const{
            const auto &keys=model->keys;
            double span=double(keys.last().tick)-keys.first().tick;
            return span?10.+(width()-20.)*(double(tick)-keys.first().tick)/span:width()*.5;
        }
        void mousePressEvent(QMouseEvent *e)override{
            const auto &keys=model->keys;
            if(e->button()!=Qt::LeftButton || keys.isEmpty())return;
            auto x=e->position().x();
            auto it=std::lower_bound(keys.cbegin(),keys.cend(),x,[&](const PoseKey &k,double v){return xAt(k.tick)<v;});
            if(it!=keys.cbegin() && (it==keys.cend() || x-xAt((it-1)->tick)<xAt(it->tick)-x))--it;
            table->selectRow(int(it-keys.cbegin()));table->scrollTo(table->currentIndex(),QAbstractItemView::PositionAtCenter);
        }
        // Cache the lines separately so changing the inspected key is cheap.
        QPixmap base;
        void paintEvent(QPaintEvent*)override{
            const auto &keys=model->keys;if(keys.isEmpty())return;
            if(base.size()!=size()){
                base=QPixmap(size());base.fill(QColor(32,32,32));QPainter p(&base);
                double lo=keys.first().v[0],hi=lo;
                for(auto &key:keys)for(int i=0;i<model->dimensions();++i){
                    lo=qMin(lo,double(key.v[i]));hi=qMax(hi,double(key.v[i]));
                }
                auto yAt=[&](float v){return lo==hi?height()*.5:22.+(hi-v)/(hi-lo)*(height()-35.);};
                p.setPen(QColor(60,60,60));
                for(int i=0;i<=4;++i)p.drawLine(0,22+i*(height()-35)/4,width(),22+i*(height()-35)/4);
                if(keys.first().tick<=0 && keys.last().tick>=0){
                    p.setPen(QPen(QColor(195,195,195),1,Qt::DotLine));p.drawLine(QPointF(xAt(0),18),QPointF(xAt(0),height()));
                }
                for(int i=0;i<model->dimensions();++i){
                    auto color=model->part?colors[i]:QColor(167,215,146);
                    p.setPen(color);p.drawText(9+i*25,14,model->part?QString("XYZW").mid(i,1):tr("Value"));
                    QPolygonF path;
                    // Retain vertical extremes when multiple keys land in one pixel.
                    for(int j=0;j<keys.size();){
                        auto x=xAt(keys[j].tick);
                        int start=j,low=j,high=j;
                        while(++j<keys.size() && int(xAt(keys[j].tick))==int(x)){
                            if(keys[j].v[i]<keys[low].v[i])low=j;
                            if(keys[j].v[i]>keys[high].v[i])high=j;
                        }
                        if(low>high)std::swap(low,high);
                        for(int k:{start,low,high,j-1}){
                            QPointF pt(xAt(keys[k].tick),yAt(keys[k].v[i]));
                            if(path.isEmpty() || path.last()!=pt)path<<pt;
                        }
                    }
                    p.setRenderHint(QPainter::Antialiasing);p.setPen(QPen(color,1.5));p.drawPolyline(path);
                    if(keys.size()<80)for(auto &pt:path)p.drawEllipse(pt,2.,2.);
                }
            }
            QPainter p(this);p.drawPixmap(0,0,base);
            int row=table->currentIndex().row();
            if(row>=0 && row<keys.size()){
                int x=qRound(xAt(keys[row].tick));p.setPen(QColor(255,193,84));p.drawLine(x,18,x,height());
            }
        }
    };
