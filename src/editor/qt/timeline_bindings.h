#pragma once
struct TimelineBindings {
    QList<QAction*> actions;
    void append(QWidget *owner,const char *context,const char *id,const char *label,const char *binding){
        auto action=new QAction(QCoreApplication::translate(context,label),owner);
        action->setObjectName(QString::fromLatin1(id));
        action->setShortcutContext(Qt::WidgetShortcut);
        action->setShortcut(QKeySequence::fromString(QString::fromLatin1(binding),QKeySequence::PortableText));
        actions.append(action);
    }
    QString caption(int cmd,QString text={})const{
        auto action=actions.at(cmd);
        if(text.isEmpty())text=action->text();
        auto key=action->shortcut();
        if(!key.isEmpty())text+="\t"+key.toString(QKeySequence::NativeText);
        return text;
    }
    // Only a focused timeline routes these commands. Installing them on
    // the window would collide with film and script shortcuts.
    QList<QKeyCombination> prefix;
    QElapsedTimer clock;
    void reset(){prefix.clear();}
    bool route(QKeyEvent *event){
        bool press=event->type()==QEvent::KeyPress;
        if(!press && event->type()!=QEvent::ShortcutOverride)return false;
        int key=event->key();
        if(key==Qt::Key_Control || key==Qt::Key_Alt || key==Qt::Key_Shift ||
           key==Qt::Key_Meta || key==Qt::Key_unknown)return false;
        if(!prefix.isEmpty() && clock.elapsed()>QApplication::keyboardInputInterval())reset();
        auto stroke=event->keyCombination();
        auto find=[&](QKeyCombination last,QAction *&match){
            bool partial=false;
            for(auto action:actions){
                auto seq=action->shortcut();
                if(!action->isEnabled() || seq.count()<=prefix.size() || seq[prefix.size()]!=last)continue;
                int i=0;
                while(i<prefix.size() && seq[i]==prefix[i])++i;
                if(i!=prefix.size())continue;
                if(seq.count()==i+1){match=action;return true;}
                partial=true;
            }
            return partial;
        };
        QAction *match=nullptr;
        bool claimed=find(stroke,match);
        if(!claimed && (key==Qt::Key_Return || key==Qt::Key_Enter)){
            auto mods=event->modifiers() & ~Qt::KeypadModifier;
            stroke=QKeyCombination(mods,Qt::Key_Enter);
            claimed=find(stroke,match);
        }
        if(!claimed){
            if(prefix.isEmpty())return false;
            // Give a mismatched continuation a fresh chance as the
            // start of another shortcut, including the window's Undo.
            reset();
            return route(event);
        }else if(press && !event->isAutoRepeat()){
            if(match){reset();match->trigger();}
            else{prefix.append(stroke);clock.start();}
        }
        event->accept();return true;
    }
};
