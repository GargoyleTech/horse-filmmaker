#pragma once
// A section owns only the presentation of its rows. Collapsing one must
// never change the selected controls or what a preset will affect.
class BankHeading final:public QToolButton {
    QString title;
    void fit(){
        auto label=fontMetrics().elidedText(title,Qt::ElideMiddle,qMax(1,width()-27));
        setText(label.replace("&","&&"));
    }
    void resizeEvent(QResizeEvent *e)override{QToolButton::resizeEvent(e);fit();}
public:
    BankHeading(QString name,QWidget *body):title(name){
        setObjectName("AnimationSetHeading");
        setAccessibleName(title);setCheckable(true);setChecked(true);
        setIconSize(QSize(10,10));setArrowType(Qt::DownArrow);setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);setMinimumWidth(0);setFixedHeight(20);
        setStyleSheet("QToolButton#AnimationSetHeading {background:#383a3e;color:#e3e4e7;border:0;text-align:left;}"
                      "QToolButton#AnimationSetHeading:hover {background:#50545a;}"
                      "QToolButton#AnimationSetHeading:focus {border:1px solid #818792;}");
        setToolTip(title+tr("\nClick to fold controls. Folded controls remain selected."));
        connect(this,&QToolButton::toggled,body,[this,body](bool open){
            setArrowType(open?Qt::DownArrow:Qt::RightArrow);body->setVisible(open);
        });
    }
};

struct BankSections {
    struct Section {
        QString name;
        QStringList ids;
        QWidget *box;
        QVBoxLayout *stack;
    };
    QHash<QTreeWidgetItem*,int> index;
    QList<Section> sections;
    QVBoxLayout *append(QTreeWidgetItem *owner,const QString &id){
        if(!index.contains(owner)){
            auto box=new QWidget;
            auto stack=new QVBoxLayout(box);
            stack->setContentsMargins(0,0,0,0);stack->setSpacing(2);
            index.insert(owner,sections.size());
            sections.append(Section{owner->text(0),{},box,stack});
        }
        auto &section=sections[index.value(owner)];
        section.ids.append(id);return section.stack;
    }
    void finish(QVBoxLayout *layout,QStringList &order,QMap<QString,QString> &owners){
        QHash<QString,int> counts,ordinal;
        for(const auto &section:sections)++counts[section.name];
        for(const auto &section:sections){
            order.append(section.ids);
            if(sections.size()>1){
                QString title=section.name;
                if(counts.value(title)>1)title+=QString(" [%1]").arg(++ordinal[section.name]);
                for(const auto &id:section.ids)owners.insert(id,title);
                auto heading=new BankHeading(title,section.box);
                layout->addWidget(heading);
            }
            layout->addWidget(section.box);
        }
    }
};
