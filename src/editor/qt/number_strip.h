#pragma once
#include <functional>
#include "property_numbers.h"

// Keep the whole group alive as focus moves among its fields. The commit
// may rebuild the control bank, so retire the overlay before calling it.
class NumberStrip final:public QWidget {
    QVector<QLineEdit*> fields;
    QVector<float> initial;
    std::function<void(const QVector<float>&)> commit;
    bool finished=false;
    bool readFields(QVector<float> &values,QLineEdit *all,bool explicitCommit){
        for(int i=0;i<fields.size();++i){
            auto field=fields[i];
            auto source=all?all:field;
            if(!field->isEnabled() || (!all && field->text()==QString::number(initial[i],'g',9))){
                values<<initial[i];continue;
            }
            float operand=0;
            int op=PropertyNumbers::parseExpression(source->text(),operand);
            float value=op==2?initial[i]+operand:op==3?initial[i]*operand:operand;
            if(!op || !qIsFinite(value) || qAbs(value)>1000000.f){
                if(explicitCommit || source->hasFocus()){
                    source->setFocus();source->selectAll();
                    QToolTip::showText(source->mapToGlobal(QPoint(0,height())),
                        tr("Enter a number or use +=, -=, *= or /=. The result must be between -1000000 and 1000000."),source);
                    return false;
                }
                return false;
            }
            values<<value;
        }
        return true;
    }
    // CQSpinBoxPluralOLD::CopyValueSetToClipboard and SoftApplyPastedSet_6f4a20.
    // Keep disabled axes in the ordering, but never write them on paste.
    void copyRow(){
        QVector<float> values;
        if(!readFields(values,nullptr,true))return;
        QStringList text;
        for(float v:values)text.append(QString::number(v,'f',20));
        QApplication::clipboard()->setText(text.join('\n'));
    }
    void pasteRow(QLineEdit *source){
        auto text=QApplication::clipboard()->text().trimmed();
        auto lines=text.split('\n');
        QVector<float> values;
        for(const auto &line:lines){
            bool ok=false;
            auto v=line.trimmed().toFloat(&ok);
            if(!ok || !qIsFinite(v) || qAbs(v)>1000000.f){
                QToolTip::showText(source->mapToGlobal(QPoint(0,height())),
                    tr("Paste one finite number per line, between -1000000 and 1000000."),source);
                return;
            }
            values<<v;
        }
        if(values.isEmpty())return;
        for(int i=0;i<fields.size();++i)if(fields[i]->isEnabled()){
            fields[i]->setText(QString::number(values.size()==fields.size()?values[i]:values.first(),'g',9));
        }
        source->setFocus();source->selectAll();
    }
    void closeEntry(bool accept,QLineEdit *all=nullptr,bool explicitCommit=false){
        if(finished)return;
        QVector<float> values;
        if(accept && !readFields(values,all,explicitCommit)){
            if(explicitCommit)return;
            accept=false;
        }
        const bool changed=values!=initial;
        finished=true;
        auto apply=commit;
        hide();deleteLater();
        if(accept && changed)apply(values);
    }
protected:
    bool eventFilter(QObject *field,QEvent *e)override{
        if(finished)return false;
        if(field==parentWidget()){
            if(e->type()==QEvent::Resize)setGeometry(parentWidget()->rect());
            if(e->type()==QEvent::Hide)closeEntry(false);
            return false;
        }
        if(e->type()==QEvent::FocusOut){
            auto next=qobject_cast<QLineEdit*>(QApplication::focusWidget());
            if(next && fields.contains(next)){next->selectAll();return true;}
            if(static_cast<QFocusEvent*>(e)->reason()!=Qt::PopupFocusReason)closeEntry(true);
        }
        if(e->type()==QEvent::KeyPress || e->type()==QEvent::ShortcutOverride){
            int key=static_cast<QKeyEvent*>(e)->key();
            if((key==Qt::Key_C || key==Qt::Key_V) &&
               static_cast<QKeyEvent*>(e)->modifiers()==(Qt::ControlModifier|Qt::ShiftModifier)){
                e->accept();
                if(e->type()==QEvent::KeyPress){
                    if(key==Qt::Key_C)copyRow();else pasteRow(static_cast<QLineEdit*>(field));
                }
                return true;
            }
            if(key==Qt::Key_Escape || key==Qt::Key_Return || key==Qt::Key_Enter){
                e->accept();
                if(e->type()==QEvent::KeyPress){
                    bool all=static_cast<QKeyEvent*>(e)->modifiers()&Qt::ControlModifier;
                    closeEntry(key!=Qt::Key_Escape,all?qobject_cast<QLineEdit*>(field):nullptr,true);
                }
                return true;
            }
        }
        return false;
    }
public:
    NumberStrip(QWidget *row,const QVector<float> &values,const QStringList &hints,
                std::function<void(const QVector<float>&)> action,int enabledMask=-1):
        QWidget(row),initial(values),commit(action){
        setGeometry(row->rect());row->installEventFilter(this);
        auto line=new QHBoxLayout(this);line->setContentsMargins(0,0,0,0);line->setSpacing(1);
        for(int i=0;i<values.size();++i){
            auto field=new QLineEdit(QString::number(values[i],'g',9),this);
            field->setEnabled(enabledMask==-1 || (i<32 && (unsigned(enabledMask)&(1u<<i))));
            field->setFrame(false);
            PropertyNumbers::expressionMenu(field,[this,field](QMenu *menu){
                menu->addSeparator();
                menu->addAction(tr("Copy Row\tCtrl+Shift+C"),this,[this]{copyRow();});
                menu->addAction(tr("Paste Row\tCtrl+Shift+V"),this,[this,field]{pasteRow(field);});
            });
            QString help=hints.value(i)+tr("\nUse +=, -=, *= or /= for relative edits. Right-click for Math.");
            if(values.size()>1)help+=tr("\nCtrl+Enter applies this expression to all enabled fields in this row.");
            field->setToolTip(help);
            field->setMinimumSize(0,0);
            field->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
            field->setStyleSheet("QLineEdit {padding:0; margin:0; border:0; background:#191919;color:#eeeeee;} QLineEdit:disabled {background:#303030;color:#909090;}");
            field->installEventFilter(this);fields<<field;line->addWidget(field,1);
        }
        show();raise();
        for(auto field:fields)if(field->isEnabled()){field->setFocus(Qt::MouseFocusReason);field->selectAll();break;}
    }
};
