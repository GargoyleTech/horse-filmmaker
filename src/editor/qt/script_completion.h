#pragma once
#include <QtCore/QHash>
#include <QtCore/QRegularExpression>
#include <QtCore/QStringListModel>
#include <QtCore/QTimer>
#include <QtGui/QAction>
#include <QtGui/QKeyEvent>
#include <QtGui/QTextBlock>
#include <QtWidgets/QAbstractItemView>
#include <QtWidgets/QCompleter>
#include <QtWidgets/QPlainTextEdit>
#include <QtWidgets/QScrollBar>

// Static vocabulary from script_api.py and the fragments included by build.py.
// Never import, evaluate, or introspect user scripts while editing a buffer.
class ScriptCompletion final : public QObject {
    QPlainTextEdit *edit;
    QCompleter *popup;
    QStringListModel *model;
    int start=-1,end=-1,caret=-1,revision=-1;
    using Catalog=QHash<QString,QStringList>;
    static const Catalog &catalog(){
        static const Catalog entries=[]{
            Catalog c;
            auto add=[&](const char *key,const char *words){
                auto list=QString::fromLatin1(words).split(' ',Qt::SkipEmptyParts);
                list.sort(Qt::CaseInsensitive);
                c.insert(QString::fromLatin1(key),list);
            };
            add("",
                "False None PySide shiboken True abs all and any as assert basestring bool break chr class cmp continue def "
                "del dict dir elif else enumerate except exec filter finally float for from getattr global hasattr "
                "if import in int is isinstance iter lambda len list long map max min next not object open or pass "
                "print raise range repr return reversed round set setattr sfm sfmApp sfmClipEditor sfmConsole "
                "sfmUtils sorted str sum try tuple type unicode vs while with xrange yield zip");
            add("Element",
                "AddChild AddControl AddOutput CollectDagNodes ComputeAttachmentPosition CreateBookmarkSet "
                "CreateControlGroup FLATTEN_NODISCONTINUITY_FIXUP FLATTEN_SPEW FindAnimationSet FindAttachment "
                "FindChildByName FindChildByName_R FindCommonAncestor FindControl FindControlByName "
                "FindControlGroup FindControlGroupForDag FindNamedClip FindParent FindRootControlGroup FindTrack "
                "FindTrackGroup FindTransformControl FindWeightChannel FindWeightControl FlattenLayers "
                "GetAbsPosition GetActiveBookmarkSet GetActiveBookmarkSetIndex GetAllChildren GetAnimationSets "
                "GetBookmarkSets GetChild GetChildCount GetChildren GetConstraint GetControls GetControlsInGroup "
                "GetDag GetDuration GetEndTime GetFileId GetFilmTrack GetFromArrayIndex GetFromElement GetLayer "
                "GetLog GetName GetNumLayers GetOperators GetParent GetPresetGroups GetRootControlGroup GetScene "
                "GetStartTime GetTimeFrame GetToArrayIndex GetToElement GetTopmostLayer GetTransform GetTypeString "
                "GetWeight HasChildGroup HideControlGroup IsAncestorOfGroup IsEmpty IsSelectable IsSnappable "
                "IsVisible MoveChildToBottom MoveChildToTop RemoveClip SetAbsPosition SetActiveBookmarkSetIndex "
                "SetControlColor SetGroupColor SetName SetPivotOffset SetSelectable SetSnappable SetValue "
                "SetVisible SortChildrenByName name");
            add("PySide",
                "QtCore QtGui");
            add("PySide.QtCore","QObject QTimer Qt Signal Slot QEvent QCoreApplication");
            add("PySide.QtCore.QEvent","KeyPress KeyRelease ShortcutOverride");
            add("PySide.QtCore.QCoreApplication","instance postEvent sendEvent");
            add("PySide.QtGui.QApplication","instance postEvent sendEvent focusWidget activeWindow activeModalWidget activePopupWidget topLevelWidgets keyboardModifiers");
            add("PySide.QtGui.QKeyEvent","key modifiers type text count isAutoRepeat isAccepted");
            add("PySide.QtCore.QTimer","singleShot timeout setInterval interval setSingleShot isSingleShot start stop isActive remainingTime");
            add("PySide.QtCore.Qt","Key_Space Key_Left Key_Right Key_Up Key_Down Key_Return Key_Escape Key_Tab NoModifier ShiftModifier ControlModifier AltModifier MetaModifier Horizontal Vertical UserRole Checked Unchecked PartiallyChecked AlignCenter PlainText RichText AutoText black white gray red green blue yellow cyan magenta transparent");
            add("PySide.QtGui",
                "QApplication QKeyEvent qApp QAction QMenu QMainWindow QTabWidget QStackedWidget QSplitter QScrollArea QWidget QDialogButtonBox QComboBox QSlider QPlainTextEdit QLabel QPushButton QCheckBox QRadioButton "
                "QSpinBox QDoubleSpinBox QGroupBox QFormLayout QGridLayout QHBoxLayout QVBoxLayout "
                "QColor QColorDialog QDialog QFileDialog QInputDialog QLineEdit QMessageBox qRgb qRgba qRed qGreen qBlue qAlpha");
            add("shiboken","getCppPointer isValid wrapInstance");
            add("PySide.QtGui.QAction","text setText trigger triggered toggled changed toggle setCheckable isCheckable setChecked isChecked setEnabled isEnabled setShortcut shortcut setToolTip toolTip isSeparator menu data setData");
            add("PySide.QtGui.QMenu","addAction addMenu actions removeAction insertAction addSeparator menuAction clear title setTitle isEmpty triggered hovered aboutToShow aboutToHide");
            add("PySide.QtGui.QMainWindow","objectName windowTitle width height isVisible raise_ activateWindow isAncestorOf isActiveWindow hasFocus children property inherits metaObject");
            add("PySide.QtGui.QTabWidget","North South West East addTab insertTab removeTab clear count widget indexOf currentIndex currentWidget setCurrentIndex setCurrentWidget tabText setTabText tabToolTip setTabToolTip isTabEnabled setTabEnabled tabPosition setTabPosition tabsClosable setTabsClosable isMovable setMovable documentMode setDocumentMode currentChanged tabCloseRequested tabBarClicked tabBarDoubleClicked");
            add("PySide.QtGui.QStackedWidget","addWidget insertWidget removeWidget count widget indexOf currentIndex currentWidget setCurrentIndex setCurrentWidget currentChanged widgetRemoved");
            add("PySide.QtGui.QSplitter","addWidget insertWidget count widget indexOf sizes setSizes orientation setOrientation setStretchFactor setCollapsible isCollapsible setChildrenCollapsible childrenCollapsible setHandleWidth handleWidth splitterMoved");
            add("PySide.QtGui.QScrollArea","setWidget widget takeWidget setWidgetResizable widgetResizable setAlignment alignment");
            add("PySide.QtGui.QInputDialog","getText getMultiLineText getInt getDouble getItem");
            add("PySide.QtGui.QLineEdit","Normal NoEcho Password PasswordEchoOnEdit");
            add("PySide.QtGui.QDialog","Accepted Rejected exec_ accept reject done result setModal accepted rejected finished");
            add("PySide.QtGui.QDialogButtonBox","Ok Cancel Save Close Apply Yes No accepted rejected helpRequested setStandardButtons");
            add("PySide.QtGui.QLabel","text setText setWordWrap setAlignment clear");
            add("PySide.QtGui.QPlainTextEdit","toPlainText setPlainText appendPlainText textChanged setReadOnly");
            add("PySide.QtGui.QComboBox","addItem addItems clear count setCurrentIndex currentData currentText currentIndex currentIndexChanged currentTextChanged itemData");
            add("PySide.QtGui.QGroupBox","title setTitle isChecked setChecked setCheckable toggled");
            for(auto type:{"QSpinBox","QDoubleSpinBox","QSlider"})
                add(qPrintable("PySide.QtGui."+QString(type)),"value setValue setMinimum setMaximum setRange setSingleStep valueChanged");
            for(auto type:{"QPushButton","QCheckBox","QRadioButton"})
                add(qPrintable("PySide.QtGui."+QString(type)),"clicked toggled setChecked isChecked text setText");
            for(auto type:{"QVBoxLayout","QHBoxLayout","QGridLayout","QFormLayout"})
                add(qPrintable("PySide.QtGui."+QString(type)),"addWidget setContentsMargins setSpacing count itemAt");
            c["PySide.QtGui.QFormLayout"]<<"addRow";
            for(auto type:{"QVBoxLayout","QHBoxLayout","QGridLayout"})c["PySide.QtGui."+QString(type)]<<"addLayout";
            c["PySide.QtGui.QLineEdit"]<<"text"<<"textChanged"<<"setText"<<"setPlaceholderText"<<"setEchoMode"<<"returnPressed";
            for(auto type:{"QTabWidget","QStackedWidget","QSplitter","QScrollArea","QWidget","QDialog","QDialogButtonBox","QComboBox","QLabel","QLineEdit","QPlainTextEdit","QPushButton",
                           "QCheckBox","QRadioButton","QSpinBox","QDoubleSpinBox","QSlider","QGroupBox"}){
                auto &members=c["PySide.QtGui."+QString(type)];
                members<<"setLayout"<<"layout"<<"setWindowTitle"<<"setObjectName"<<"setToolTip"<<"resize"<<"setEnabled"<<"setVisible"<<"blockSignals"<<"setFocus"<<"show"<<"hide"<<"close"<<"raise_"<<"activateWindow";
            }
            add("PySide.QtGui.QColorDialog","getColor ShowAlphaChannel NoButtons DontUseNativeDialog");
            add("PySide.QtGui.QColor",
                "name isValid setNamedColor red green blue alpha getRgb getRgbF getHsv getHsvF getHsl getHslF "
                "fromRgb fromRgbF fromRgba fromHsl fromHslF fromHsv fromHsvF rgb rgba setRgb setRgba setAlpha "
                "setRed setGreen setBlue lighter darker toRgb toHsv toHsl");
            add("PySide.QtGui.QFileDialog",
                "getOpenFileName getOpenFileNames getSaveFileName getExistingDirectory ShowDirsOnly DontResolveSymlinks "
                "DontConfirmOverwrite DontUseNativeDialog ReadOnly HideNameFilterDetails DontUseCustomDirectoryIcons");
            add("PySide.QtGui.QMessageBox",
                "information warning critical question about Ok Yes No Save Open Abort Retry Cancel Close Discard Ignore "
                "NoButton YesToAll NoToAll Apply Reset Help RestoreDefaults SaveAll NoIcon Information Warning Critical Question "
                "addButton button clickedButton buttons setText setIcon setWindowTitle setStandardButtons setDefaultButton "
                "setEscapeButton setInformativeText setDetailedText setTextFormat exec_ result AcceptRole RejectRole ActionRole");
            add("sfm",
                "AimConstraint BeginRig ClearSelection CreateAnimationSet CreateAttachmentHandle CreateDag "
                "CreateRigHandle EndRig FindDag FirstSelectedDag GenerateSamples GetCurrentAnimationSet "
                "GetCurrentFrame GetCurrentRig GetCurrentShot GetPosition GetRotation IKConstraint Move "
                "NextSelectedDag OrientConstraint Parent ParentConstraint PointConstraint PopSelection "
                "PushSelection RemoveConstraints Rotate Select SelectAll SelectDag SetCurrentFrame SetDefault "
                "SetOperationMode SetReferencePose UsingAnimationSet console");
            add("sfmApp",
                "GetClipsOfTrack GetDocumentRoot GetFramesPerSecond GetHeadTimeInFrames GetHeadTimeInSeconds "
                "GetMovie GetNameForTimelineMode GetParentClip GetParentTrack GetParentTrackGroup "
                "GetShotAtCurrentTime GetShots GetTimelineMode GetTrackGroupsOfClip GetTracksOfTrackGroup "
                "GetMainWindow GetScriptsMenu HasDocument RegisterTabWindow ShowTabWindow RescanScriptMenus SetHeadTimeInFrames SetHeadTimeInSeconds SetTimelineMode "
                "CloseDocument ExecuteGameCommand GetElementForHandle GetScriptController LoadMap NewDocument OpenDocument "
                "ProcessEvents SaveDocument Version");
            add("sfmClipEditor",
                "GetSelectedClips GetSelectedShots");
            add("sfmConsole",
                "ClearScriptOutput SetEchoScriptOutput StderrMsg StdoutMsg");
            add("sfmUtils",
                "AddAttributeToElement AddDagControlsToGroup BuildArmLeg CreateAttachmentHandleInGroup "
                "CreateConnection CreateConstrainedHandle CreateControlAndChannel CreateControlledValue "
                "CreateExpression CreateHandleAt CreateHandleRelativeTo CreateOffsetHandle "
                "CreatePointOrientConstraint CreateRotationConstraint CreateWeightedConstraint "
                "FindChildControlGroup FindFirstDag GetChannelsClipForAnimSet GetDagFromNameOrObject Match "
                "MoveControlGroup Parent ParentMaintainWorld SelectChildren SelectDagList SetControlGroupColor "
                "SetControlGroupColorByName");
            add("vs",
                "AT_FLOAT CDmeLog Color CreateElement DMELOG_DEFAULT_THRESHHOLD DmeFramerate_t DmeTime_t "
                "REPARENT_LOGS_MAINTAIN_WORLD REPARENT_LOGS_NONE REPARENT_LOGS_OFFSET_LOCAL REPARENT_LOGS_OVERWRITE "
                "ROUND_DOWN ROUND_NEAREST ROUND_UP ROUND_ZERO Vector mathlib");
            add("vs.CDmeLog",
                "FLATTEN_NODISCONTINUITY_FIXUP FLATTEN_SPEW");
            add("vs.Color",
                "a b g r");
            add("vs.DmeFramerate_t",
                "GetFramesPerSecond GetSecondsPerFrame");
            add("vs.DmeTime_t",
                "CurrentFrame GetSeconds GetTenthsOfMS GetValue");
            add("vs.Vector",
                "NormalizeInPlace x y z");
            add("vs.mathlib",
                "VectorScale VectorSubtract");
            return c;
        }();
        return entries;
    }
    static bool identifier(QChar c){return c=='_' || c.isLetterOrNumber();}
    // Replace strings and comments by spaces, preserving cursor offsets.
    // Track triple quotes across the nearby blocks inspected for assignments.
    static QString code(QString text,QChar &triple,bool *inLiteral=nullptr){
        QChar quote=triple;
        for(int i=0;i<text.size();++i){
            auto c=text.at(i);
            if(quote.isNull() && c=='#'){
                text.truncate(i);
                if(inLiteral)*inLiteral=true;
                return text;
            }
            if(quote.isNull() && c.unicode()!=39 && c.unicode()!=34)continue;
            text[i]=' ';
            if(!quote.isNull() && c=='\\'){
                if(i+1<text.size())text[++i]=' ';
                continue;
            }
            if(!quote.isNull() && c!=quote)continue;
            bool multi=i+2<text.size() && text.at(i+1)==c && text.at(i+2)==c;
            if(quote.isNull()){
                quote=c;
                if(multi)triple=c;
            }else if(!triple.isNull()){
                if(!multi)continue;
                quote=triple=QChar();
            }else{
                quote=QChar();continue;
            }
            if(multi){text[i+1]=' ';text[i+2]=' ';i+=2;}
        }
        if(inLiteral)*inLiteral=!quote.isNull();
        return text;
    }
    using Aliases=QHash<QString,QString>;
    static QString resolve(QString expr,const Aliases &aliases){
        QString first=expr.section('.',0,0);
        if(aliases.contains(first)){
            if(aliases.value(first).isEmpty())return {};
            expr=aliases.value(first)+expr.mid(first.size());
        }
        return expr;
    }
    static QString returned(const QString &call){
        if(call=="sfmApp.GetMainWindow")return "PySide.QtGui.QMainWindow";
        if(call=="sfmApp.GetScriptsMenu")return "PySide.QtGui.QMenu";
        if((call.startsWith("PySide.QtGui.Q") || call=="PySide.QtCore.QTimer") && catalog().contains(call))return call;
        if(call=="PySide.QtGui.QColorDialog.getColor" || call.startsWith("PySide.QtGui.QColor.from"))return "PySide.QtGui.QColor";
        if(call=="vs.Vector" || call=="vs.Color" || call=="vs.DmeTime_t" || call=="vs.DmeFramerate_t")return call;
        if(call=="Element.GetDuration" || call=="Element.GetStartTime" || call=="Element.GetEndTime")return "vs.DmeTime_t";
        static const auto elements=QStringLiteral(
            "sfm.GetCurrentShot sfm.GetCurrentAnimationSet sfm.FindDag sfm.CreateDag sfm.CreateAnimationSet "
            "sfm.FirstSelectedDag sfm.NextSelectedDag sfmApp.GetMovie sfmApp.GetDocumentRoot sfmApp.GetShotAtCurrentTime "
            "sfmApp.GetParentClip sfmApp.GetParentTrack sfmApp.GetParentTrackGroup sfmUtils.FindFirstDag "
            "sfmUtils.GetDagFromNameOrObject sfmUtils.GetChannelsClipForAnimSet vs.CreateElement "
            "Element.GetTransform Element.GetDag Element.GetScene Element.GetParent Element.GetLog Element.GetLayer "
            "Element.GetChild Element.GetRootControlGroup Element.FindAnimationSet Element.FindControl "
            "Element.FindControlGroup Element.GetTimeFrame Element.GetFilmTrack Element.FindTrack Element.FindTrackGroup "
            "Element.GetFromElement Element.GetToElement Element.FindNamedClip").split(' ');
        return elements.contains(call)?QStringLiteral("Element"):QString();
    }
    static void collect(const QString &line,Aliases &aliases){
        static const QRegularExpression imported(R"(^\s*(?:from\s+([\w.]+)\s+)?import\s+(.+)$)");
        static const QRegularExpression alias(R"(^\s*([\w.]+)(?:\s+as\s+(\w+))?\s*$)");
        static const QRegularExpression assigned(R"(^\s*(\w+)\s*=\s*(?!=)([\w.]*)(\()?)");
        static const QRegularExpression declared(R"(^\s*(?:class|def)\s+(\w+))");
        auto m=imported.match(line);
        if(m.hasMatch()){
            for(const auto &term:m.captured(2).split(',')){
                auto a=alias.match(term);if(!a.hasMatch())continue;
                QString path=a.captured(1),key=a.captured(2);
                if(!m.captured(1).isEmpty())path=m.captured(1)+"."+path;
                if(key.isEmpty()){
                    key=a.captured(1).section('.',0,0);
                    if(m.captured(1).isEmpty())path=key;
                }
                aliases.insert(key,path);
            }
            return;
        }
        m=assigned.match(line);
        if(m.hasMatch()){
            auto rhs=resolve(m.captured(2),aliases);
            aliases.insert(m.captured(1),m.captured(3).isEmpty()?rhs:returned(rhs));
            return;
        }
        m=declared.match(line);
        if(m.hasMatch())aliases.insert(m.captured(1),QString());
    }
    void dismiss(){
        start=-1;
        if(popup->popup()->isVisible())popup->popup()->hide();
    }
    void insert(const QString &name){
        auto c=edit->textCursor();
        if(start<0 || name.isEmpty() || c.hasSelection() || edit->isReadOnly() ||
           c.position()!=caret || edit->document()->revision()!=revision){dismiss();return;}
        int pos=start;dismiss();
        c.setPosition(pos);c.setPosition(end,QTextCursor::KeepAnchor);c.insertText(name);edit->setTextCursor(c);
    }
    void refresh(bool explicitRequest){
        auto c=edit->textCursor();
        if(!edit->hasFocus() || edit->isReadOnly() || c.hasSelection()){dismiss();return;}
        auto current=c.block(),first=current;
        int budget=32768;
        for(int n=0;n<160 && first.previous().isValid() && budget>0;++n){
            first=first.previous();budget-=first.length();
        }
        Aliases aliases;QChar triple;
        for(auto b=first;b!=current;b=b.next())collect(code(b.text(),triple),aliases);
        bool quoted=false;
        QString block=current.text();
        QString line=code(block.left(c.positionInBlock()),triple,&quoted);
        if(quoted){dismiss();return;}
        int left=int(line.size()),right=left;
        while(left && identifier(line.at(left-1)))--left;
        while(right<block.size() && identifier(block.at(right)))++right;
        auto prefix=line.mid(left);
        QStringList candidates;
        if(left && line.at(left-1)=='.'){
            static const QRegularExpression owner(R"((?:^|[^\w.])([A-Za-z_]\w*(?:\.\w+)*)(\([^()]*\))?$)");
            auto m=owner.match(line.left(left-1));
            if(!m.hasMatch()){dismiss();return;}
            QString object=resolve(m.captured(1),aliases);
            if(!m.captured(2).isEmpty())object=returned(object);
            if(!object.isEmpty())candidates=catalog().value(object);
        }else if(explicitRequest || start>=0){
            candidates=catalog().value(QString());
            candidates.append(aliases.keys());candidates.removeDuplicates();candidates.sort(Qt::CaseInsensitive);
        }
        if(candidates.isEmpty()){dismiss();return;}
        if(model->stringList()!=candidates)model->setStringList(candidates);
        popup->setCompletionPrefix(prefix);
        if(!popup->completionCount()){dismiss();return;}
        caret=c.position();revision=edit->document()->revision();
        start=current.position()+left;end=current.position()+right;
        auto list=popup->popup();
        list->setCurrentIndex(popup->completionModel()->index(0,0));
        auto rect=edit->cursorRect();rect.setWidth(qMax(190,list->sizeHintForColumn(0)+list->verticalScrollBar()->sizeHint().width()+12));
        popup->complete(rect);
    }
    bool eventFilter(QObject *target,QEvent *ev)override{
        if(ev->type()==QEvent::Hide && target!=edit){
            // QCompleter may close its pop-up before emitting mouse activation.
            QTimer::singleShot(0,this,[this]{if(!popup->popup()->isVisible())start=-1;});
            return false;
        }
        if(ev->type()!=QEvent::KeyPress)return false;
        auto key=static_cast<QKeyEvent*>(ev);
        if(popup->popup()->isVisible()){
            // Retail runs the script on keypad Enter with any modifier
            // (CQPythonTextEdit::keyPressEvent 0x100b85f0); the pop-up owns the
            // keyboard, so close it and run the script.
            if(key->key()==Qt::Key_Enter){
                dismiss();
                if(!key->isAutoRepeat() && edit->metaObject()->indexOfSignal("submitRequested()")>=0)
                    QMetaObject::invokeMethod(edit,"submitRequested",Qt::QueuedConnection);
                return true;
            }
            // Ctrl+Return (CreateScriptEdit 0x100b9450) is a rebindable Script
            // Editor command: close the pop-up and trigger whichever action is
            // bound to this exact stroke, since shortcuts don't reach the editor.
            if(key->key()==Qt::Key_Return && (key->modifiers() & Qt::ControlModifier)){
                dismiss();
                if(!key->isAutoRepeat()){
                    const QKeySequence stroke(key->keyCombination());
                    for(QWidget *w=edit;w;w=w->parentWidget()){
                        bool found=false;
                        for(auto action:w->actions())
                            if(action->isEnabled() && action->shortcuts().contains(stroke)){
                                QMetaObject::invokeMethod(action,"trigger",Qt::QueuedConnection);found=true;break;
                            }
                        if(found || w->isWindow())break;
                    }
                }
                return true;
            }
            switch(key->key()){
                case Qt::Key_Escape:dismiss();return true;
                case Qt::Key_Return:case Qt::Key_Enter:case Qt::Key_Tab:
                    insert(popup->popup()->currentIndex().data().toString());return true;
                case Qt::Key_Left:case Qt::Key_Right:case Qt::Key_Home:case Qt::Key_End:
                    dismiss();return false;
            }
        }
        if(target!=edit || (key->modifiers() & (Qt::ControlModifier|Qt::AltModifier|Qt::MetaModifier)))return false;
        const auto text=key->text();
        bool dot=text==".";
        if(dot || (start>=0 && (key->key()==Qt::Key_Backspace || (!text.isEmpty() && identifier(text.front()))))){
            QTimer::singleShot(0,this,[this,dot]{if(dot || start>=0)refresh(false);});
        }else if(!text.isEmpty())dismiss();
        return false;
    }
public:
    explicit ScriptCompletion(QPlainTextEdit *editor):QObject(editor),edit(editor),popup(new QCompleter(this)),
        model(new QStringListModel(this)){
        popup->setWidget(editor);popup->setModel(model);
        popup->setCompletionMode(QCompleter::PopupCompletion);
        popup->setCaseSensitivity(Qt::CaseInsensitive);popup->setMaxVisibleItems(10);
        popup->popup()->setFont(edit->font());
        connect(popup,qOverload<const QString &>(&QCompleter::activated),this,[this](const QString &s){insert(s);});
        popup->popup()->installEventFilter(this);
        editor->installEventFilter(this);
    }
    void showSuggestions(){refresh(true);}
};
