#pragma once

#include <QtGui/QKeyEvent>
#include <QtGui/QTextBlock>
#include <QtGui/QTextCursor>
#include <QtWidgets/QPlainTextEdit>

namespace ScriptIndent {

inline bool whitespace(QChar c) { return c == QLatin1Char(' ') || c == QLatin1Char('\t'); }

// The last selected block is excluded when the selection ends at its start.
inline QTextBlock lastBlock(const QTextCursor &cursor) {
    int end = cursor.selectionEnd();
    if (cursor.hasSelection() && end > cursor.selectionStart()) --end;
    return cursor.document()->findBlock(end);
}

inline void changeLines(QPlainTextEdit *edit, bool unindent, bool comment) {
    QTextCursor original = edit->textCursor();
    const bool selected = original.hasSelection();
    const bool backwards = original.position() < original.anchor();
    QTextBlock first = edit->document()->findBlock(original.selectionStart());
    QTextBlock last = lastBlock(original);
    bool removeComment = comment;
    bool anyText = false;
    if (comment) {
        for (QTextBlock b = first; b.isValid(); b = b.next()) {
            QString s = b.text(); int i = 0;
            while (i < s.size() && whitespace(s.at(i))) ++i;
            if (i < s.size()) {
                anyText = true;
                if (s.at(i) != QLatin1Char('#')) removeComment = false;
            }
            if (b == last) break;
        }
        if (!anyText) return;
    }
    QTextCursor work(edit->document());
    work.beginEditBlock();
    // Work backwards so that the remaining block positions stay unchanged.
    for (QTextBlock b = last; b.isValid(); b = b.previous()) {
        QString s = b.text(); int count = 0, offset = 0;
        QString insert;
        if (comment) {
            while (offset < s.size() && whitespace(s.at(offset))) ++offset;
            if (offset < s.size()) {
                if (removeComment) {
                    count = 1;
                    if (offset + 1 < s.size() && s.at(offset + 1) == QLatin1Char(' ')) ++count;
                } else insert = QStringLiteral("# ");
            }
        } else if (unindent) {
            if (!s.isEmpty() && s.at(0) == QLatin1Char('\t')) count = 1;
            else while (count < s.size() && count < 4 && s.at(count) == QLatin1Char(' ')) ++count;
        } else insert = QStringLiteral("    ");
        work.setPosition(b.position() + offset);
        if (count) { work.setPosition(work.position() + count, QTextCursor::KeepAnchor); work.removeSelectedText(); }
        if (!insert.isEmpty()) work.insertText(insert);
        if (b == first) break;
    }
    work.endEditBlock();
    if (selected) {
        // Keep all affected lines selected, including the final line's text.
        int start = first.position(), end = last.position() + last.length() - 1;
        original.setPosition(backwards ? end : start);
        original.setPosition(backwards ? start : end, QTextCursor::KeepAnchor);
    }
    edit->setTextCursor(original);
}

// Scan from the start so a colon inside a multiline string is not treated as code.
inline bool endsWithCodeColon(const QString &text) {
    QChar quote; bool triple = false, escaped = false, comment = false;
    QChar last;
    for (int i = 0; i < text.size(); ++i) {
        QChar c = text.at(i);
        if (c == QLatin1Char('\n') || c == QChar::ParagraphSeparator) {
            comment = false; last = QChar();
            if (!triple) { quote = QChar(); escaped = false; }
            continue;
        }
        if (comment) continue;
        if (!quote.isNull()) {
            if (escaped) { escaped = false; continue; }
            if (c == QLatin1Char('\\')) { escaped = true; continue; }
            if (c == quote) {
                if (!triple) quote = QChar();
                else if (i + 2 < text.size() && text.at(i + 1) == quote && text.at(i + 2) == quote) {
                    i += 2; quote = QChar(); triple = false;
                }
            }
            continue;
        }
        if (c == QLatin1Char('#')) { comment = true; continue; }
        if (c == QLatin1Char('\'') || c == QLatin1Char('"')) {
            quote = c; last = c;
            triple = i + 2 < text.size() && text.at(i + 1) == c && text.at(i + 2) == c;
            if (triple) i += 2;
        } else if (!c.isSpace()) last = c;
    }
    return quote.isNull() && last == QLatin1Char(':');
}

inline bool key(QPlainTextEdit *edit, QKeyEvent *event) {
    if (!edit || edit->isReadOnly()) return false;
    const Qt::KeyboardModifiers mods = event->modifiers();
    if (mods & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)) return false;
    int k = event->key();
    if (k == Qt::Key_Backtab || (k == Qt::Key_Tab && (mods & Qt::ShiftModifier))) {
        changeLines(edit, true, false); event->accept(); return true;
    }
    if (k == Qt::Key_Tab && mods == Qt::NoModifier) {
        QTextCursor cursor = edit->textCursor();
        if (cursor.hasSelection()) changeLines(edit, false, false);
        else {
            QString before = cursor.block().text().left(cursor.positionInBlock());
            int column = 0;
            for (QChar c : before) column += c == QLatin1Char('\t') ? 4 - column % 4 : 1;
            cursor.insertText(QString(4 - column % 4, QLatin1Char(' ')));
            edit->setTextCursor(cursor);
        }
        event->accept(); return true;
    }
    // Shift+Return would otherwise insert U+2028 inside the line, which skips
    // auto-indent and line numbering. Keypad Enter never reaches here: the
    // editor submits on it, as retail does.
    if ((k == Qt::Key_Return || k == Qt::Key_Enter) && (mods & ~Qt::ShiftModifier) == Qt::NoModifier) {
        QTextCursor cursor = edit->textCursor();
        int pos = cursor.selectionStart();
        QTextBlock block = edit->document()->findBlock(pos);
        QString line = block.text(); int n = 0;
        while (n < line.size() && n < pos - block.position() && whitespace(line.at(n))) ++n;
        QString indent = line.left(n);
        QTextCursor prefix(edit->document());
        prefix.setPosition(pos); prefix.setPosition(0, QTextCursor::KeepAnchor);
        if (endsWithCodeColon(prefix.selectedText())) indent += QStringLiteral("    ");
        cursor.beginEditBlock(); cursor.insertText(QStringLiteral("\n") + indent); cursor.endEditBlock();
        edit->setTextCursor(cursor); event->accept(); return true;
    }
    return false;
}

inline void toggleComment(QPlainTextEdit *edit) {
    if (edit && !edit->isReadOnly()) changeLines(edit, false, true);
}

} // namespace ScriptIndent
