    // Explicit accessors keep the bridge limited to the supported controls.
    // No arbitrary QObject properties or methods are invoked from Python.
    auto controlInt=[&](int i=0){return args.value(i).toInt();};
    auto controlBool=[&]{return args.value(0).toBool();};
    auto alignControl=[&](auto *w)->ScriptResult{
        if(op=="alignment")return int(w->alignment());
        w->setAlignment(Qt::Alignment::fromInt(controlInt()));return {};
    };
    auto numericControl=[&](auto *w)->ScriptResult{
        using Number=decltype(w->value());
        if(op=="value")return w->value();
        if(op=="minimum")return w->minimum();
        if(op=="maximum")return w->maximum();
        if(op=="singleStep")return w->singleStep();
        auto number=[&](int i){return args.value(i).value<Number>();};
        Number n=number(0);
        if(!std::isfinite(double(n)))return fail("Expected a finite number");
        if(op=="setValue")w->setValue(n);
        else if(op=="setMinimum")w->setMinimum(n);
        else if(op=="setMaximum")w->setMaximum(n);
        else if(op=="setSingleStep")w->setSingleStep(n);
        else if(op=="setRange"){
            if(args.size()!=2 || !std::isfinite(double(number(1))))return fail("Expected minimum and maximum");
            w->setRange(n,number(1));
        }else return fail("Unknown numeric control method");
        return {};
    };
    auto spinControl=[&](auto *w)->ScriptResult{
        if(op=="prefix")return w->prefix();
        if(op=="suffix")return w->suffix();
        if(op=="cleanText")return w->cleanText();
        if(op=="setPrefix")w->setPrefix(arg(0));
        else if(op=="setSuffix")w->setSuffix(arg(0));
        else return numericControl(w);
        return {};
    };
    auto checkedControl=[&](auto *w)->ScriptResult{
        if(op=="isChecked")return w->isChecked();
        if(op=="isCheckable")return w->isCheckable();
        if(op=="setChecked")w->setChecked(controlBool());
        else if(op=="setCheckable")w->setCheckable(controlBool());
        else return fail("Unknown checkable control method");
        return {};
    };
    auto editControl=[&](auto *w)->ScriptResult{
        if(op=="isReadOnly")return w->isReadOnly();
        if(op=="placeholderText")return w->placeholderText();
        if(op=="setReadOnly")w->setReadOnly(controlBool());
        else if(op=="setPlaceholderText")w->setPlaceholderText(arg(0));
        else if(op=="clear")w->clear();
        else if(op=="selectAll")w->selectAll();
        else if(op=="undo")w->undo();
        else if(op=="redo")w->redo();
        else if(op=="cut")w->cut();
        else if(op=="copy")w->copy();
        else if(op=="paste")w->paste();
        else return fail("Unknown text edit method");
        return {};
    };
    if(auto *w=qobject_cast<QLineEdit*>(object)){
        if(op=="text")return w->text();
        if(op=="displayText")return w->displayText();
        if(op=="echoMode")return int(w->echoMode());
        if(op=="maxLength")return w->maxLength();
        if(op=="cursorPosition")return w->cursorPosition();
        if(op=="selectionStart")return w->selectionStart();
        if(op=="selectedText")return w->selectedText();
        if(op=="hasSelectedText")return w->hasSelectedText();
        if(op=="alignment" || op=="setAlignment")return alignControl(w);
        if(op=="setText")w->setText(arg(0));
        else if(op=="insert")w->insert(arg(0));
        else if(op=="setEchoMode"){
            if(controlInt()<0 || controlInt()>3)return fail("Invalid echo mode");
            w->setEchoMode(QLineEdit::EchoMode(controlInt()));
        }else if(op=="setMaxLength"){
            // Qt 4 treated a negative limit as unlimited; 0 would erase the text.
            w->setMaxLength(controlInt()<0?32767:controlInt());
        }
        else if(op=="setCursorPosition")w->setCursorPosition(controlInt());
        else if(op=="setSelection")w->setSelection(controlInt(),controlInt(1));
        else if(op=="deselect")w->deselect();
        else return editControl(w);
        return {};
    }
    if(auto *w=qobject_cast<QPlainTextEdit*>(object)){
        if(op=="toPlainText")return w->toPlainText();
        if(op=="blockCount")return w->blockCount();
        if(op=="setPlainText")w->setPlainText(arg(0));
        else if(op=="insertPlainText")w->insertPlainText(arg(0));
        else if(op=="appendPlainText")w->appendPlainText(arg(0));
        else return editControl(w);
        return {};
    }
    if(auto *w=qobject_cast<QLabel*>(object)){
        if(op=="text")return w->text();
        if(op=="wordWrap")return w->wordWrap();
        if(op=="textFormat")return int(w->textFormat());
        if(op=="alignment" || op=="setAlignment")return alignControl(w);
        if(op=="setText")w->setText(arg(0));
        else if(op=="setWordWrap")w->setWordWrap(controlBool());
        else if(op=="clear")w->clear();
        else if(op=="setTextFormat"){
            // 3 is Qt 4's LogText (PySide 1), which QLabel rendered as plain
            // text. In Qt 6 it would mean MarkdownText.
            if(controlInt()<0 || controlInt()>3)return fail("Invalid text format");
            w->setTextFormat(controlInt()==3?Qt::PlainText:Qt::TextFormat(controlInt()));
        }else return fail("Unknown label method");
        return {};
    }
    if(auto *w=qobject_cast<QGroupBox*>(object)){
        if(op=="title")return w->title();
        if(op=="isFlat")return w->isFlat();
        if(op=="alignment" || op=="setAlignment")return alignControl(w);
        if(op=="setTitle")w->setTitle(arg(0));
        else if(op=="setFlat")w->setFlat(controlBool());
        else return checkedControl(w);
        return {};
    }
    if(auto *w=qobject_cast<QAbstractButton*>(object)){
        if(op=="text")return w->text();
        if(op=="autoExclusive")return w->autoExclusive();
        if(op=="setText")w->setText(arg(0));
        else if(op=="click")w->click();
        else if(op=="toggle")w->toggle();
        else if(op=="setAutoExclusive")w->setAutoExclusive(controlBool());
        else if(auto *p=qobject_cast<QPushButton*>(w)){
            if(op=="isDefault")return p->isDefault();
            if(op=="autoDefault")return p->autoDefault();
            if(op=="setDefault")p->setDefault(controlBool());
            else if(op=="setAutoDefault")p->setAutoDefault(controlBool());
            else return checkedControl(w);
        }else if(auto *p=qobject_cast<QCheckBox*>(w)){
            if(op=="isTristate")return p->isTristate();
            if(op=="checkState")return int(p->checkState());
            if(op=="setTristate")p->setTristate(controlBool());
            else if(op=="setCheckState"){
                if(controlInt()<0 || controlInt()>2)return fail("Invalid check state");
                p->setCheckState(Qt::CheckState(controlInt()));
            }else return checkedControl(w);
        }else if(auto *p=qobject_cast<QToolButton*>(w)){
            if(op=="autoRaise")return p->autoRaise();
            if(op=="toolButtonStyle")return int(p->toolButtonStyle());
            if(op=="popupMode")return int(p->popupMode());
            if(op=="arrowType")return int(p->arrowType());
            if(op=="menu")return idFor(p->menu());
            if(op=="setAutoRaise")p->setAutoRaise(controlBool());
            else if(op=="setToolButtonStyle"){
                if(controlInt()<0 || controlInt()>4)return fail("Invalid tool button style");
                p->setToolButtonStyle(Qt::ToolButtonStyle(controlInt()));
            }else if(op=="setPopupMode"){
                if(controlInt()<0 || controlInt()>2)return fail("Invalid popup mode");
                p->setPopupMode(QToolButton::ToolButtonPopupMode(controlInt()));
            }else if(op=="setArrowType"){
                if(controlInt()<0 || controlInt()>4)return fail("Invalid arrow type");
                p->setArrowType(Qt::ArrowType(controlInt()));
            }else if(op=="setMenu"){
                auto menu=qobject_cast<QMenu*>(get(controlInt()));
                if(controlInt() && !menu)return fail("Expected a script menu");
                p->setMenu(menu);
            }else if(op=="setDefaultAction"){
                auto action=qobject_cast<QAction*>(get(controlInt()));
                if(!action)return fail("Expected a script action");
                p->setDefaultAction(action);
            }else if(op=="showMenu")p->showMenu();
            else return checkedControl(w);
        }else return checkedControl(w);
        return {};
    }
    if(auto *w=qobject_cast<QTextEdit*>(object)){
        if(op=="toPlainText")return w->toPlainText();
        if(op=="toHtml")return w->toHtml();
        if(op=="acceptRichText")return w->acceptRichText();
        if(op=="lineWrapMode")return int(w->lineWrapMode());
        if(op=="setPlainText")w->setPlainText(arg(0));
        else if(op=="setHtml")w->setHtml(arg(0));
        else if(op=="setText")w->setText(arg(0));
        else if(op=="append")w->append(arg(0));
        else if(op=="insertPlainText")w->insertPlainText(arg(0));
        else if(op=="insertHtml")w->insertHtml(arg(0));
        else if(op=="setAcceptRichText")w->setAcceptRichText(controlBool());
        else if(op=="setLineWrapMode"){
            if(controlInt()<0 || controlInt()>1)return fail("Expected NoWrap or WidgetWidth");
            w->setLineWrapMode(QTextEdit::LineWrapMode(controlInt()));
        }else return editControl(w);
        return {};
    }
    // QProgressBar and QProgressDialog share the value/range methods.
    auto progressControl=[&](auto *w)->ScriptResult{
        if(op=="value")return w->value();
        if(op=="minimum")return w->minimum();
        if(op=="maximum")return w->maximum();
        if(op=="reset")w->reset();
        else if(op=="setValue")w->setValue(controlInt());
        else if(op=="setMinimum")w->setMinimum(controlInt());
        else if(op=="setMaximum")w->setMaximum(controlInt());
        else if(op=="setRange")w->setRange(controlInt(),controlInt(1));
        else return fail("Unknown progress method");
        return {};
    };
    if(auto *w=qobject_cast<QProgressBar*>(object)){
        if(op=="text")return w->text();
        if(op=="format")return w->format();
        if(op=="isTextVisible")return w->isTextVisible();
        if(op=="orientation")return int(w->orientation());
        if(op=="invertedAppearance")return w->invertedAppearance();
        if(op=="alignment" || op=="setAlignment")return alignControl(w);
        if(op=="setFormat")w->setFormat(arg(0));
        else if(op=="resetFormat")w->resetFormat();
        else if(op=="setTextVisible")w->setTextVisible(controlBool());
        else if(op=="setInvertedAppearance")w->setInvertedAppearance(controlBool());
        else if(op=="setOrientation"){
            if(controlInt()!=1 && controlInt()!=2)return fail("Invalid orientation");
            w->setOrientation(Qt::Orientation(controlInt()));
        }else return progressControl(w);
        return {};
    }
    if(auto *w=qobject_cast<QProgressDialog*>(object)){
        if(op=="wasCanceled")return w->wasCanceled();
        if(op=="labelText")return w->labelText();
        if(op=="minimumDuration")return w->minimumDuration();
        if(op=="autoClose")return w->autoClose();
        if(op=="autoReset")return w->autoReset();
        if(op=="setLabelText")w->setLabelText(arg(0));
        else if(op=="setCancelButtonText")w->setCancelButtonText(arg(0));
        else if(op=="removeCancelButton")w->setCancelButton(nullptr);
        else if(op=="setMinimumDuration")w->setMinimumDuration(std::max(0,controlInt()));
        else if(op=="setAutoClose")w->setAutoClose(controlBool());
        else if(op=="setAutoReset")w->setAutoReset(controlBool());
        else if(op=="cancel")w->cancel();
        else return progressControl(w);
        return {};
    }
    if(auto *w=qobject_cast<QComboBox*>(object)){
        if(op=="count")return w->count();
        if(op=="currentIndex")return w->currentIndex();
        if(op=="currentText")return w->currentText();
        if(op=="isEditable")return w->isEditable();
        if(op=="itemText")return w->itemText(controlInt());
        if(op=="itemData")return w->itemData(controlInt()).toInt();
        if(op=="findText")return args.size()>1?w->findText(arg(0),Qt::MatchFlags::fromInt(controlInt(1))):w->findText(arg(0));
        if(op=="setCurrentIndex")w->setCurrentIndex(controlInt());
        else if(op=="setCurrentText")w->setCurrentText(arg(0));
        else if(op=="setEditText")w->setEditText(arg(0));
        else if(op=="clearEditText")w->clearEditText();
        else if(op=="setEditable")w->setEditable(controlBool());
        else if(op=="addItem")w->addItem(arg(0),controlInt(1));
        else if(op=="insertItem")w->insertItem(controlInt(),arg(1),controlInt(2));
        else if(op=="insertItems"){
            QStringList names;for(int i=1;i<args.size();++i)names<<arg(i);
            w->insertItems(controlInt(),names);
        }else if(op=="setItemText")w->setItemText(controlInt(),arg(1));
        else if(op=="setItemData")w->setItemData(controlInt(),controlInt(1));
        else if(op=="removeItem")w->removeItem(controlInt());
        else if(op=="clear")w->clear();
        else return fail("Unknown combo box method");
        return {};
    }
    if(auto *w=qobject_cast<QAbstractSpinBox*>(object)){
        if(op=="text")return w->text();
        if(op=="isReadOnly")return w->isReadOnly();
        if(op=="wrapping")return w->wrapping();
        if(op=="specialValueText")return w->specialValueText();
        if(op=="alignment" || op=="setAlignment")return alignControl(w);
        if(op=="setReadOnly")w->setReadOnly(controlBool());
        else if(op=="setWrapping")w->setWrapping(controlBool());
        else if(op=="setSpecialValueText")w->setSpecialValueText(arg(0));
        else if(op=="selectAll")w->selectAll();
        else if(op=="stepUp")w->stepUp();
        else if(op=="stepDown")w->stepDown();
        else if(auto *p=qobject_cast<QSpinBox*>(w))return spinControl(p);
        else if(auto *p=qobject_cast<QDoubleSpinBox*>(w)){
            if(op=="decimals")return p->decimals();
            if(op=="setDecimals")p->setDecimals(controlInt());
            else return spinControl(p);
        }else return fail("Unknown spin box method");
        return {};
    }
    if(auto *w=qobject_cast<QSlider*>(object)){
        if(op=="pageStep")return w->pageStep();
        if(op=="sliderPosition")return w->sliderPosition();
        if(op=="orientation")return int(w->orientation());
        if(op=="tickInterval")return w->tickInterval();
        if(op=="tickPosition")return int(w->tickPosition());
        if(op=="hasTracking")return w->hasTracking();
        if(op=="setPageStep")w->setPageStep(controlInt());
        else if(op=="setSliderPosition")w->setSliderPosition(controlInt());
        else if(op=="setTickInterval")w->setTickInterval(controlInt());
        else if(op=="setTracking")w->setTracking(controlBool());
        else if(op=="setOrientation"){
            if(controlInt()!=1 && controlInt()!=2)return fail("Invalid orientation");
            w->setOrientation(Qt::Orientation(controlInt()));
        }else if(op=="setTickPosition"){
            if(controlInt()<0 || controlInt()>3)return fail("Invalid tick position");
            w->setTickPosition(QSlider::TickPosition(controlInt()));
        }else return numericControl(w);
        return {};
    }
