    void wireControls(int id,QObject *object){
        // Connect on the control, so disposing a dialog stops delivery.
        auto relay=[this,id,object](auto signal,const char *event,auto *sender){
            QObject::connect(sender,signal,object,[this,id,event](auto value){fire(id,event,{value});});
        };
        auto simple=[this,id,object](auto signal,const char *event,auto *sender){
            QObject::connect(sender,signal,object,[this,id,event]{fire(id,event,{});});
        };
        if(auto *w=qobject_cast<QTabWidget*>(object)){
            relay(&QTabWidget::currentChanged,"currentChanged",w);
            relay(&QTabWidget::tabCloseRequested,"tabCloseRequested",w);
            relay(&QTabWidget::tabBarClicked,"tabBarClicked",w);
            relay(&QTabWidget::tabBarDoubleClicked,"tabBarDoubleClicked",w);
        }else if(auto *w=qobject_cast<QStackedWidget*>(object)){
            relay(&QStackedWidget::currentChanged,"currentChanged",w);
            relay(&QStackedWidget::widgetRemoved,"widgetRemoved",w);
        }else if(auto *w=qobject_cast<QSplitter*>(object)){
            QObject::connect(w,&QSplitter::splitterMoved,object,[this,id](int pos,int index){fire(id,"splitterMoved",{pos,index});});
        }else if(auto *w=qobject_cast<QLineEdit*>(object)){
            relay(&QLineEdit::textChanged,"textChanged",w);
            relay(&QLineEdit::textEdited,"textEdited",w);
            simple(&QLineEdit::returnPressed,"returnPressed",w);
            simple(&QLineEdit::editingFinished,"editingFinished",w);
            simple(&QLineEdit::selectionChanged,"selectionChanged",w);
            QObject::connect(w,&QLineEdit::cursorPositionChanged,object,[this,id](int old,int pos){fire(id,"cursorPositionChanged",{old,pos});});
        }else if(auto *w=qobject_cast<QPlainTextEdit*>(object)){
            simple(&QPlainTextEdit::textChanged,"textChanged",w);
            simple(&QPlainTextEdit::cursorPositionChanged,"cursorPositionChanged",w);
            simple(&QPlainTextEdit::selectionChanged,"selectionChanged",w);
            relay(&QPlainTextEdit::modificationChanged,"modificationChanged",w);
        }else if(auto *w=qobject_cast<QLabel*>(object)){
            relay(&QLabel::linkActivated,"linkActivated",w);
            relay(&QLabel::linkHovered,"linkHovered",w);
        }else if(auto *w=qobject_cast<QAbstractButton*>(object)){
            simple(&QAbstractButton::pressed,"pressed",w);
            simple(&QAbstractButton::released,"released",w);
            relay(&QAbstractButton::clicked,"clicked",w);
            relay(&QAbstractButton::toggled,"toggled",w);
            if(auto *check=qobject_cast<QCheckBox*>(w))
                QObject::connect(check,&QCheckBox::checkStateChanged,object,[this,id](Qt::CheckState state){fire(id,"stateChanged",{int(state)});});
        }else if(auto *w=qobject_cast<QGroupBox*>(object)){
            relay(&QGroupBox::clicked,"clicked",w);
            relay(&QGroupBox::toggled,"toggled",w);
        }else if(auto *w=qobject_cast<QComboBox*>(object)){
            relay(&QComboBox::currentIndexChanged,"currentIndexChanged",w);
            relay(&QComboBox::currentTextChanged,"currentTextChanged",w);
            relay(&QComboBox::editTextChanged,"editTextChanged",w);
            relay(&QComboBox::activated,"activated",w);
            relay(&QComboBox::textActivated,"textActivated",w);
            relay(&QComboBox::highlighted,"highlighted",w);
            relay(&QComboBox::textHighlighted,"textHighlighted",w);
        }else if(auto *w=qobject_cast<QSpinBox*>(object)){
            relay(&QSpinBox::valueChanged,"valueChanged",w);
            relay(&QSpinBox::textChanged,"textChanged",w);
            simple(&QAbstractSpinBox::editingFinished,"editingFinished",w);
        }else if(auto *w=qobject_cast<QDoubleSpinBox*>(object)){
            relay(&QDoubleSpinBox::valueChanged,"valueChanged",w);
            relay(&QDoubleSpinBox::textChanged,"textChanged",w);
            simple(&QAbstractSpinBox::editingFinished,"editingFinished",w);
        }else if(auto *w=qobject_cast<QSlider*>(object)){
            relay(&QSlider::valueChanged,"valueChanged",w);
            relay(&QSlider::sliderMoved,"sliderMoved",w);
            relay(&QSlider::actionTriggered,"actionTriggered",w);
            simple(&QSlider::sliderPressed,"sliderPressed",w);
            simple(&QSlider::sliderReleased,"sliderReleased",w);
            QObject::connect(w,&QSlider::rangeChanged,object,[this,id](int a,int b){fire(id,"rangeChanged",{a,b});});
        }else if(auto *w=qobject_cast<QTextEdit*>(object)){
            simple(&QTextEdit::textChanged,"textChanged",w);
            simple(&QTextEdit::selectionChanged,"selectionChanged",w);
            simple(&QTextEdit::cursorPositionChanged,"cursorPositionChanged",w);
            relay(&QTextEdit::copyAvailable,"copyAvailable",w);
            relay(&QTextEdit::undoAvailable,"undoAvailable",w);
            relay(&QTextEdit::redoAvailable,"redoAvailable",w);
        }else if(auto *w=qobject_cast<QProgressBar*>(object)){
            relay(&QProgressBar::valueChanged,"valueChanged",w);
        }else if(auto *w=qobject_cast<QProgressDialog*>(object)){
            simple(&QProgressDialog::canceled,"canceled",w);
        }
    }
