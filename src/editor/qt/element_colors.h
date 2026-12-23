#pragma once
#include <QtWidgets/QtWidgets>

namespace ElementColors {
inline QColor decode(const QByteArray &raw){
    if(raw.size()!=4)return {};
    auto p=reinterpret_cast<const unsigned char*>(raw.constData());
    return QColor(p[0],p[1],p[2],p[3]);
}
inline QString bytes(QColor c){
    return QString("%1 %2 %3 %4").arg(c.red()).arg(c.green()).arg(c.blue()).arg(c.alpha());
}
inline QString encode(QColor c){
    return "RGBA\t"+QString::number(c.redF(),'f',7)+"\t"+QString::number(c.greenF(),'f',7)+
           "\t"+QString::number(c.blueF(),'f',7)+"\t"+QString::number(c.alphaF(),'f',3);
}
// CQColorSwatch::ColorSetToString (0x6ada20). HDR text carries
// brightness in the last field. Never use this value for alpha.
inline QString encodeHdr(QColor c,double multiplier){
    return "RGBHDR\t"+QString::number(c.redF(),'f',7)+"\t"+QString::number(c.greenF(),'f',7)+
        "\t"+QString::number(c.blueF(),'f',7)+"\t"+QString::number(multiplier,'f',33);
}
inline QColor parse(const QString &line,double *exposure=nullptr){
    if(exposure)*exposure=-1;
    auto parts=line.simplified().split(' ');
    if(parts.size()==4 && !parts[0].endsWith("HDR")){
        int v[4];
        for(int i=0;i<4;++i){
            bool ok=false;v[i]=parts[i].toInt(&ok);
            if(!ok || v[i]<0 || v[i]>255)return {};
        }
        return QColor(v[0],v[1],v[2],v[3]);
    }
    if(parts.isEmpty())return {};
    auto tag=parts.takeFirst();
    bool hdr=tag=="HSLHDR" || tag=="RGBHDR" || tag=="HSVHDR";
    if(hdr)tag=tag.left(3)+"A";
    if(hdr?(parts.size()!=3 && parts.size()!=4):parts.size()!=4)return {};
    if(!hdr && tag!="RGBA" && tag!="HSVA" && tag!="HSLA")return {};
    float c[4]={0,0,0,1};
    for(int i=0;i<parts.size();++i){
        bool ok=false;float v=parts[i].toFloat(&ok);
        if(!ok || !qIsFinite(v))return {};
        if(hdr && i==3){
            if(exposure)*exposure=v;
            continue;
        }
        if((v<0 && !(i==0 && tag!="RGBA" && v==-1)) || v>1)return {};
        c[i]=v;
    }
    if(tag=="RGBA")return QColor::fromRgbF(c[0],c[1],c[2],c[3]);
    if(tag=="HSVA")return QColor::fromHsvF(c[0],c[1],c[2],c[3]).toRgb();
    return QColor::fromHslF(c[0],c[1],c[2],c[3]).toRgb();
}
inline QVector<QColor> readSet(const QMimeData *data){
    if(!data)return {};
    if(data->hasColor()){
        auto c=data->colorData().value<QColor>();
        if(c.isValid())return {c.toRgb()};
    }
    if(!data->hasText())return {};
    auto text=data->text().trimmed();
    if(text.isEmpty() || text.size()>1048576)return {};
    QVector<QColor> colors;
    for(auto &line:text.split('\n',Qt::SkipEmptyParts)){
        auto c=parse(line);if(!c.isValid())return {};
        colors.append(c);
    }
    return colors;
}
inline QString encodeSet(const QVector<QColor> &colors){
    QStringList lines;
    for(const auto &c:colors)lines.append(encode(c));
    return lines.join('\n');
}
inline QColor average(const QVector<QColor> &colors){
    if(colors.isEmpty())return {};
    double r=0,g=0,b=0,a=0;
    for(const auto &c:colors){r+=c.redF();g+=c.greenF();b+=c.blueF();a+=c.alphaF();}
    int n=colors.size();
    return QColor::fromRgbF(r/n,g/n,b/n,a/n);
}
inline QColor read(const QMimeData *data,int *count=nullptr){
    auto colors=readSet(data);
    if(count)*count=colors.size();
    return average(colors);
}
inline QPixmap sample(QColor color,int w=36,int h=14){
    QPixmap pm(w,h);pm.fill(Qt::transparent);
    QPainter p(&pm);p.setRenderHint(QPainter::Antialiasing);
    QPainterPath clip;clip.addRoundedRect(QRectF(0,0,w,h),3,3);p.setClipPath(clip);
    for(int y=0;y<h;y+=4)for(int x=0;x<w;x+=4)
        p.fillRect(x,y,4,4,((x+y)/4)%2?QColor(115,115,115):QColor(218,218,218));
    p.fillRect(pm.rect(),color);
    color.setAlpha(255);p.fillRect(0,0,w/2,h,color);
    p.setPen(QColor(0,0,0,140));p.drawRoundedRect(QRectF(.5,.5,w-1,h-1),3,3);
    return pm;
}
inline QColor mix(QColor a,QColor b,int amount){
    auto part=[amount](int x,int y){return (x*(100-amount)+y*amount+50)/100;};
    return QColor(part(a.red(),b.red()),part(a.green(),b.green()),part(a.blue(),b.blue()),part(a.alpha(),b.alpha()));
}
inline QVector<QColor> blendSets(const QVector<QColor> &from,const QVector<QColor> &to,int percent){
    if(from.isEmpty() || to.isEmpty())return {};
    QVector<QColor> out;out.reserve(from.size());
    if(from.size()==1){out.append(mix(from[0],average(to),percent));return out;}
    for(int i=0;i<from.size();++i){
        float frac=float(i)/float(from.size());
        out.append(mix(from[i],to[int(to.size()*frac)],percent));
    }
    return out;
}
inline QColor special(QWidget *owner,QColor from,QColor to,int *amount=nullptr){
    QDialog dlg(owner);dlg.setWindowTitle(QObject::tr("Paste Special"));
    QVBoxLayout layout(&dlg);auto bar=new QHBoxLayout;layout.addLayout(bar);
    QSlider slider(Qt::Horizontal);slider.setRange(0,100);slider.setMinimumWidth(205);
    auto endpoint=[&](QColor c,int amount){
        auto button=new QToolButton;button->setIcon(sample(c,32,32));button->setIconSize(QSize(32,32));
        button->setToolTip(bytes(c));bar->addWidget(button);
        QObject::connect(button,&QToolButton::clicked,&slider,[&slider,amount]{slider.setValue(amount);});
    };
    endpoint(from,0);bar->addWidget(&slider,1);endpoint(to,100);
    auto preview=new QHBoxLayout;layout.addLayout(preview);
    QLabel chip,number;preview->addWidget(&chip);preview->addWidget(&number,1);
    QDoubleSpinBox factor;factor.setRange(0,1);factor.setDecimals(2);factor.setSingleStep(.01);preview->addWidget(&factor);
    QColor result;
    QObject::connect(&slider,&QSlider::valueChanged,&dlg,[&](int v){
        result=mix(from,to,v);chip.setPixmap(sample(result,58,20));number.setText(bytes(result));
        QSignalBlocker lock(&factor);factor.setValue(v*.01);
    });
    QObject::connect(&factor,&QDoubleSpinBox::valueChanged,&dlg,[&](double v){slider.setValue(qRound(v*100));});
    slider.setValue(50);
    QDialogButtonBox buttons(QDialogButtonBox::Ok|QDialogButtonBox::Cancel);
    layout.addWidget(&buttons);
    QObject::connect(&buttons,&QDialogButtonBox::accepted,&dlg,&QDialog::accept);
    QObject::connect(&buttons,&QDialogButtonBox::rejected,&dlg,&QDialog::reject);
    if(dlg.exec()!=QDialog::Accepted)return {};
    if(amount)*amount=slider.value();
    return result;
}
}
