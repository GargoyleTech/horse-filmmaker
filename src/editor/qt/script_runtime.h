#pragma once
#include <QtCore/QVariant>
#include <vector>
// Keep dynamic lists inside IFM. QtCore and the Source host have different
// heaps, so QtCore must never destroy heap nodes created by QList<QVariant>
// in the host when the enclosing QVariant goes out of scope.
struct ScriptResult {
    QVariant scalar;
    bool list=false;
    std::vector<ScriptResult> items;
    ScriptResult()=default;
    ScriptResult(int n):scalar(n){}
    ScriptResult(bool b):scalar(b){}
    ScriptResult(double d):scalar(d){}
    ScriptResult(const QString &s):scalar(s){}
    ScriptResult(const char *s):scalar(QString::fromUtf8(s)){}
    static ScriptResult array(){ScriptResult r;r.list=true;return r;}
    ScriptResult &operator<<(const ScriptResult &item){items.push_back(item);return *this;}
};
using ScriptCall=ScriptResult(*)(const QString&,const QVariantList&,QString&);
bool executePython(const QString &source,const QString &filename,int firstLine,ScriptCall callback);
// Only during synchronous execution while the UI thread holds the GIL.
bool scriptWidgetSignal(int id,const char *name,const QVariantList &args);
void shutdownPython();
