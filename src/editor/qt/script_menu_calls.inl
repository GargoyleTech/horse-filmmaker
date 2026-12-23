        // Static message and input dialogs pass the caller's parent handle.
        // The QObject value is for scriptCall only; Python sees a string.
        if(op=="dialogHost"){
            auto w=qobject_cast<QWidget*>(object);
            if(!w || !w->isVisible())return {};
            ScriptResult host;host.scalar=QVariant::fromValue(static_cast<QObject*>(w));
            return host;
        }
        // QMenu.exec_/popup for script context menus at a global point.
        if(op=="popup"){
            auto menu=qobject_cast<QMenu*>(object);
            if(!menu || !get(id))return fail("Only script menus can be shown as popups");
            if(menu->isVisible() || failed)return fail("This menu is already open");
            if(args.size()!=5)return fail("Invalid popup arguments");
            QPoint at=args[2].toBool()?QPoint(args[0].toInt(),args[1].toInt()):QCursor::pos();
            QAction *start=nullptr;
            if(int n=args[3].toInt()){
                start=qobject_cast<QAction*>(resolve(n));
                if(!start || !menu->actions().contains(start))return fail("Invalid popup action");
            }
            if(!args[4].toBool()){menu->popup(at,start);return {};}
            return reference(menu->exec(at,start));
        }
        if(auto action=qobject_cast<QAction*>(object)){
            if(op=="text")return action->text();
            if(op=="toolTip")return action->toolTip();
            if(op=="statusTip")return action->statusTip();
            if(op=="shortcut")return action->shortcut().toString();
            if(op=="isVisible")return action->isVisible();
            if(op=="isEnabled")return action->isEnabled();
            if(op=="isSeparator")return action->isSeparator();
            if(op=="isCheckable")return action->isCheckable();
            if(op=="isChecked")return action->isChecked();
            if(op=="menu")return reference(action->menu());
            if(!action->property("sfmScriptAction").toBool())return fail("Built-in editor actions are read only");
            bool on=args.value(0).toBool();
            if(op=="setText")action->setText(arg(0));
            else if(op=="setToolTip")action->setToolTip(arg(0));
            else if(op=="setStatusTip")action->setStatusTip(arg(0));
            else if(op=="setShortcut")action->setShortcut(QKeySequence(arg(0)));
            else if(op=="setEnabled")action->setEnabled(on);
            else if(op=="setVisible")action->setVisible(on);
            else if(op=="setCheckable")action->setCheckable(on);
            else if(op=="setChecked")action->setChecked(on);
            else if(op=="setSeparator")action->setSeparator(on);
            else if(op=="trigger")action->trigger();
            else if(op=="toggle")action->toggle();
            else if(op=="hover")action->hover();
            else return fail("Unsupported action operation");
            return {};
        }
        if(auto menu=qobject_cast<QMenu*>(object)){
            if(op=="title")return menu->title();
            if(op=="isEmpty")return menu->isEmpty();
            if(op=="menuAction")return reference(menu->menuAction());
            if(op=="actions"){
                auto list=ScriptResult::array();
                for(auto a:menu->actions())list<<reference(a);
                return list;
            }
            if(menu==window->scriptMenu || get(id)){
                if(op=="addAction" || op=="addMenu" || op=="removeAction"){
                    auto item=resolve(args.value(0).toInt());
                    auto sub=qobject_cast<QMenu*>(item);
                    auto a=sub?sub->menuAction():qobject_cast<QAction*>(item);
                    if(!a || !a->property("sfmScriptAction").toBool())return fail("Expected a script action");
                    if(op=="removeAction"){menu->removeAction(a);return {};}
                    if(a->menu() && reachesMenu(a->menu(),menu))return fail("Cyclic submenu");
                    auto before=qobject_cast<QAction*>(resolve(args.value(1).toInt()));
                    if(before && !menu->actions().contains(before))return fail("Invalid insertion point");
                    menu->insertAction(before,a);return {};
                }
                if(op=="clear"){
                    for(auto a:menu->actions())if(a->property("sfmScriptAction").toBool())menu->removeAction(a);
                    return {};
                }
                if(op=="setTitle" && get(id)){menu->setTitle(arg(0));return {};}
            }
        }
        if(borrowed.contains(id)){
            if(auto w=qobject_cast<QWidget*>(object)){
                if(op=="windowTitle")return w==window?editorFrame->windowTitle():w->windowTitle();
                if(op=="toolTip")return w->toolTip();
                if(op=="width")return w->width();
                if(op=="height")return w->height();
                if(op=="isVisible")return w->isVisible();
                if(op=="isHidden")return w->isHidden();
                if(op=="isEnabled")return w->isEnabled();
                if(w==window && (op=="raise" || op=="activateWindow")){
                    editorFrame->raise();editorFrame->activateWindow();return {};
                }
            }
            return fail("Unsupported operation on an editor-owned object");
        }
