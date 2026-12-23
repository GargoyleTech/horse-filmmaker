    if(QLayout *layout=qobject_cast<QLayout *>(object)){
        QBoxLayout *box=qobject_cast<QBoxLayout *>(layout);
        QGridLayout *grid=qobject_cast<QGridLayout *>(layout);
        QFormLayout *form=qobject_cast<QFormLayout *>(layout);
        if(op=="setContentsMargins"){
            if(args.size()!=4)return fail("Expected four margins");
            layout->setContentsMargins(arg(0).toInt(),arg(1).toInt(),arg(2).toInt(),arg(3).toInt());
            return ScriptResult();
        }
        if(op=="setSpacing"){
            if(args.size()!=1)return fail("Expected spacing");
            layout->setSpacing(arg(0).toInt());return ScriptResult();
        }
        if(op=="spacing")return layout->spacing();
        if(op=="count")return layout->count();
        if(op=="itemWidget" || op=="itemLayout"){
            if(args.size()!=1)return fail("Expected item index");
            QLayoutItem *item=layout->itemAt(arg(0).toInt());
            QObject *child=item?(op=="itemWidget"?static_cast<QObject *>(item->widget()):static_cast<QObject *>(item->layout())):nullptr;
            return child?idFor(child):0;
        }
        if(op=="addWidget" || op=="addLayout" || op=="addRow"){
            bool row=op=="addRow";
            if(row && !form)return fail("addRow requires a form layout");
            if(!row && !box && !grid && !(form && op=="addWidget"))return fail("Unsupported layout operation");
            int minimum=row?3:1;
            if(args.size()<minimum)return fail("Missing layout item");
            int mode=row?arg(0).toInt():0;
            if(row && (mode<0 || mode>2))return fail("Invalid form row");
            QObject *child=get(arg(row?2:0).toInt());
            QWidget *widget=qobject_cast<QWidget *>(child);
            QLayout *nested=qobject_cast<QLayout *>(child);
            if((!row && op=="addWidget" && !widget) || (!row && op=="addLayout" && !nested) || (row && !widget && !nested))
                return fail("Invalid layout item");
            QWidget *label=nullptr;
            if(row && mode==2){
                label=qobject_cast<QWidget *>(get(arg(1).toInt()));
                if(!label || label==widget)return fail("Invalid form label");
            }
            auto checkWidget=[&](QWidget *w)->bool {
                if(!w)return true;
                QWidget *host=layout->parentWidget();
                if(w==host || (host && w->isAncestorOf(host)))return false;
                if(w->property("scriptTab").toBool() || containerOwner(w) || widgetInLayout(w))return false;
                // Embedding a dialog whose exec() loop is still running strips
                // its window flags and leaves the modal loop with no window.
                if(auto d=qobject_cast<QDialog*>(w);d && stack.contains(d))return false;
                return true;
            };
            if(!checkWidget(widget) || !checkWidget(label))return fail("Widget is already in a layout or would create a cycle");
            if(nested){
                if(nested==layout || nested->parent())return fail("Layout already has a parent or would create a cycle");
                for(QObject *p=layout;p;p=p->parent())if(p==nested)return fail("Layout would create a cycle");
                if(QWidget *host=layout->parentWidget()){
                    for(QWidget *w=host;w;w=w->parentWidget()){
                        if(nested->indexOf(w)>=0)return fail("Layout would create a widget cycle");
                        const auto children=nested->findChildren<QLayout *>();
                        for(QLayout *other:children)if(other->indexOf(w)>=0)return fail("Layout would create a widget cycle");
                    }
                }
            }
            if(row){
                if(mode==0){if(widget)form->addRow(widget);else form->addRow(nested);}
                else if(mode==1){if(widget)form->addRow(arg(1),widget);else form->addRow(arg(1),nested);}
                else {if(widget)form->addRow(label,widget);else form->addRow(label,nested);}
            }else if(box){
                int stretch=args.size()>1?arg(1).toInt():0;
                if(widget)box->addWidget(widget,stretch,Qt::Alignment(args.size()>2?arg(2).toInt():0));
                else box->addLayout(nested,stretch);
            }else if(grid){
                if(args.size()<3)return fail("Expected grid row and column");
                int r=arg(1).toInt(),c=arg(2).toInt();
                int rs=args.size()>3?arg(3).toInt():1,cs=args.size()>4?arg(4).toInt():1;
                if(r<0 || c<0 || (rs<1 && rs!=-1) || (cs<1 && cs!=-1))return fail("Invalid grid position or span");
                Qt::Alignment alignment(args.size()>5?arg(5).toInt():0);
                if(widget)grid->addWidget(widget,r,c,rs,cs,alignment);
                else grid->addLayout(nested,r,c,rs,cs,alignment);
            }else form->addWidget(widget);
            return ScriptResult();
        }
        if(box && (op=="addStretch" || op=="addSpacing" || op=="setStretch")){
            if(args.size()<(op=="setStretch"?2:1))return fail("Missing box layout argument");
            if(op=="addStretch")box->addStretch(arg(0).toInt());
            else if(op=="addSpacing")box->addSpacing(arg(0).toInt());
            else box->setStretch(arg(0).toInt(),arg(1).toInt());
            return ScriptResult();
        }
        if(grid && (op=="setRowStretch" || op=="setColumnStretch" || op=="setHorizontalSpacing" || op=="setVerticalSpacing")){
            bool stretch=op=="setRowStretch" || op=="setColumnStretch";
            if(args.size()<(stretch?2:1))return fail("Missing grid layout argument");
            if(op=="setRowStretch")grid->setRowStretch(arg(0).toInt(),arg(1).toInt());
            else if(op=="setColumnStretch")grid->setColumnStretch(arg(0).toInt(),arg(1).toInt());
            else if(op=="setHorizontalSpacing")grid->setHorizontalSpacing(arg(0).toInt());
            else grid->setVerticalSpacing(arg(0).toInt());
            return ScriptResult();
        }
    }


