#pragma once
#include <QtWidgets/QtWidgets>

// Search the active script, or the read-only output when it has focus.
// QTextDocument positions stay valid for Unicode and for block separators.
class ScriptSearch final : public QWidget {
    QPointer<QPlainTextEdit> target;
    QLineEdit *query=new QLineEdit,*value=new QLineEdit;
    QToolButton *exact=new QToolButton,*words=new QToolButton;
    QLabel *status=new QLabel;
    QWidget *replaceRow=new QWidget;
    QTextDocument::FindFlags flags()const{
        QTextDocument::FindFlags f;
        if(exact->isChecked())f|=QTextDocument::FindCaseSensitively;
        if(words->isChecked())f|=QTextDocument::FindWholeWords;
        return f;
    }
    void replace(bool all){
        if(!target || target->isReadOnly() || query->text().isEmpty())return;
        auto doc=target->document();auto c=target->textCursor();
        if(!all){
            auto match=doc->find(query->text(),c.selectionStart(),flags());
            if(!match.isNull() && match.selectionStart()==c.selectionStart() && match.selectionEnd()==c.selectionEnd()){
                c.insertText(value->text());target->setTextCursor(c);
            }
            next(false);return;
        }
        // Collect matches before editing so replacements cannot match themselves.
        QList<QPair<int,int>> matches;
        int start=0;
        for(;;){
            auto hit=doc->find(query->text(),start,flags());
            if(hit.isNull())break;
            matches.append({hit.selectionStart(),hit.selectionEnd()});
            start=hit.selectionEnd();
        }
        c.beginEditBlock();
        for(auto i=matches.crbegin();i!=matches.crend();++i){
            c.setPosition(i->first);c.setPosition(i->second,QTextCursor::KeepAnchor);
            c.insertText(value->text());
        }
        c.endEditBlock();
        if(!matches.isEmpty())target->setTextCursor(c);
        status->setText(tr("%1 replaced").arg(matches.size()));
    }
public:
    ScriptSearch(){
        setObjectName("ScriptSearch");
        auto rows=new QVBoxLayout(this);rows->setContentsMargins(2,0,2,0);rows->setSpacing(2);
        auto line=new QHBoxLayout;line->setSpacing(3);rows->addLayout(line);
        query->setObjectName("ScriptFind");query->setClearButtonEnabled(true);
        value->setObjectName("ScriptReplace");value->setPlaceholderText(tr("Replace with"));
        line->addWidget(query,1);
        auto tool=[&](QToolButton *b,QString label,QString hint){
            b->setText(label);b->setToolTip(hint);b->setAccessibleName(hint);
            b->setAutoRaise(true);line->addWidget(b);return b;
        };
        tool(exact,"Aa",tr("Match case"))->setCheckable(true);
        tool(words,"[ ]",tr("Whole words"))->setCheckable(true);
        auto prev=tool(new QToolButton,"↑",tr("Previous match (Shift+F3)"));
        auto forward=tool(new QToolButton,"↓",tr("Next match (Enter)"));
        line->addWidget(status);
        auto closeButton=tool(new QToolButton,"×",tr("Close search (Esc)"));
        rows->addWidget(replaceRow);
        auto repl=new QHBoxLayout(replaceRow);repl->setContentsMargins(0,0,0,0);repl->setSpacing(3);
        repl->addWidget(value,1);
        auto one=new QPushButton(tr("Replace")),all=new QPushButton(tr("Replace All"));
        repl->addWidget(one);repl->addWidget(all);
        connect(one,&QPushButton::clicked,this,[this]{replace(false);});
        connect(all,&QPushButton::clicked,this,[this]{replace(true);});
        connect(value,&QLineEdit::returnPressed,this,[this]{replace(false);});
        connect(query,&QLineEdit::returnPressed,this,[this]{next(QApplication::keyboardModifiers().testFlag(Qt::ShiftModifier));});
        connect(query,&QLineEdit::textChanged,status,&QLabel::clear);
        connect(prev,&QToolButton::clicked,this,[this]{next(true);});
        connect(forward,&QToolButton::clicked,this,[this]{next(false);});
        connect(closeButton,&QToolButton::clicked,this,[this]{dismiss();});
        hide();
    }
    void dismiss(){hide();if(target)target->setFocus();}
    void openFor(QPlainTextEdit *editor,bool replacing){
        if(!editor)return;
        target=editor;status->clear();
        query->setPlaceholderText(editor->isReadOnly()?tr("Find in output"):tr("Find in script"));
        QString selected=editor->textCursor().selectedText();
        if(!selected.isEmpty() && !selected.contains(QChar::ParagraphSeparator))query->setText(selected);
        replaceRow->setVisible(replacing && !editor->isReadOnly());
        show();query->setFocus();query->selectAll();
    }
    void next(bool backwards){
        if(!target || query->text().isEmpty())return;
        auto doc=target->document();auto c=target->textCursor();
        auto f=flags();if(backwards)f|=QTextDocument::FindBackward;
        auto hit=doc->find(query->text(),backwards?c.selectionStart():c.selectionEnd(),f);
        bool wrap=hit.isNull();
        if(wrap)hit=doc->find(query->text(),backwards?doc->characterCount()-1:0,f);
        status->setText(hit.isNull()?tr("No match"):wrap?tr("Wrapped"):QString());
        if(!hit.isNull()){target->setTextCursor(hit);target->ensureCursorVisible();}
    }
    void repeat(QPlainTextEdit *editor,bool backwards){
        if(!isVisible()){
            openFor(editor,false);
            if(target)target->setFocus();
        }
        next(backwards);
    }
};
