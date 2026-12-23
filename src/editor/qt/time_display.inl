// TimeFormat_t and FormatTime in tier1/timeutils.cpp. DMX time is 1/10000 s.
// Core formatting lives in sfm_editor_core (math/time_display.h).
#include "math/time_display.h"
namespace TimeDisplay {
enum Mode { Seconds = sfm_core::TimeDisplay::Seconds, Frames = sfm_core::TimeDisplay::Frames,
            HMS = sfm_core::TimeDisplay::HMS, Timecode = sfm_core::TimeDisplay::Timecode };
enum Flag { StripLeadingZeroes = sfm_core::TimeDisplay::StripLeadingZeroes,
            AlwaysShowFraction = sfm_core::TimeDisplay::AlwaysShowFraction };
static int globalMode=Timecode;
static int read(const QSettings &prefs,const QString &key,int fallback){
    bool ok=false;
    int mode=prefs.value("TimeDisplayMode/"+key).toInt(&ok);
    return ok && mode>=Seconds && mode<=Timecode?mode:fallback;
}
static QString format(qint64 ticks,double fps,int mode,bool fractional=false,int flags=0){
    const auto text=sfm_core::TimeDisplay::format(ticks,fps,mode,fractional,flags);
    return QString::fromUtf8(text.data(),int(text.size()));
}
static QString fromFrame(double frame,double fps,int mode,bool fractional=false){
    const auto text=sfm_core::TimeDisplay::fromFrame(frame,fps,mode,fractional);
    return QString::fromUtf8(text.data(),int(text.size()));
}
template<class Apply>
static void choices(QMenu *menu,int checked,Apply apply){
    auto group=new QActionGroup(menu);
    const QString labels[]={QObject::tr("Total Seconds"),QObject::tr("Total Frames"),
        QObject::tr("Timecode:Seconds"),QObject::tr("Timecode:Frames")};
    for(int i=0;i<4;++i){
        auto a=menu->addAction(labels[i]);
        group->addAction(a);a->setCheckable(true);a->setChecked(i==checked);
        QObject::connect(a,&QAction::triggered,menu,[apply,i]{apply(i);});
    }
}
}
