#pragma once

#include <QtCore/QRegularExpression>
#include <QtCore/QSet>
#include <QtCore/QString>
#include <QtGui/QColor>
#include <QtGui/QFont>
#include <QtGui/QSyntaxHighlighter>
#include <QtGui/QTextCharFormat>
#include <QtGui/QTextDocument>

// Python 2.7 lexical highlighting. Scan from left to right so comments and
// strings mask keywords, numbers and API names inside them.
class ScriptHighlighter : public QSyntaxHighlighter {
    QTextCharFormat keywordFormat, apiFormat, numberFormat, stringFormat, commentFormat;

    static bool identifierStart(QChar c){return c.isLetter() || c==QLatin1Char('_');}
    static bool identifierPart(QChar c){return c.isLetterOrNumber() || c==QLatin1Char('_');}
    static bool stringPrefix(const QString &s){
        const QString p=s.toLower();
        return p==QStringLiteral("r") || p==QStringLiteral("u") || p==QStringLiteral("b") ||
               p==QStringLiteral("ur") || p==QStringLiteral("br");
    }
    // Returns the first character after the closing delimiter, or the end of
    // the block. Backslashes also escape quotes in raw Python literals.
    static int stringEnd(const QString &text,int pos,QChar quote,bool triple,bool &closed){
        const int n=int(text.size());
        closed=false;
        while(pos<n){
            if(text.at(pos)==QLatin1Char('\\')){pos+=2;continue;}
            if(text.at(pos)==quote){
                if(!triple){closed=true;return pos+1;}
                if(pos+2<n && text.at(pos+1)==quote && text.at(pos+2)==quote){closed=true;return pos+3;}
            }
            ++pos;
        }
        return n;
    }
    static bool escapedNewline(const QString &text){
        int i=int(text.size())-1,count=0;
        while(i>=0 && text.at(i)==QLatin1Char('\\')){--i;++count;}
        return (count%2)!=0;
    }
protected:
    void highlightBlock(const QString &text) override {
        static const QSet<QString> keywords={
            QStringLiteral("and"),QStringLiteral("as"),QStringLiteral("assert"),QStringLiteral("break"),
            QStringLiteral("class"),QStringLiteral("continue"),QStringLiteral("def"),QStringLiteral("del"),
            QStringLiteral("elif"),QStringLiteral("else"),QStringLiteral("except"),QStringLiteral("exec"),
            QStringLiteral("finally"),QStringLiteral("for"),QStringLiteral("from"),QStringLiteral("global"),
            QStringLiteral("if"),QStringLiteral("import"),QStringLiteral("in"),QStringLiteral("is"),
            QStringLiteral("lambda"),QStringLiteral("not"),QStringLiteral("or"),QStringLiteral("pass"),
            QStringLiteral("print"),QStringLiteral("raise"),QStringLiteral("return"),QStringLiteral("try"),
            QStringLiteral("while"),QStringLiteral("with"),QStringLiteral("yield"),
            QStringLiteral("True"),QStringLiteral("False"),QStringLiteral("None")
        };
        static const QSet<QString> apiNames={
            QStringLiteral("sfm"),QStringLiteral("sfmApp"),QStringLiteral("sfmClipEditor"),
            QStringLiteral("sfmUtils"),QStringLiteral("vs"),QStringLiteral("vsControls"),
            QStringLiteral("datamodel"),QStringLiteral("dme")
        };
        static const QRegularExpression number(QStringLiteral(
            "(?:0[xX][0-9a-fA-F]+[lL]?|0[bB][01]+[lL]?|0[oO][0-7]+[lL]?|"
            "(?:(?:[0-9]+\\.[0-9]*|\\.[0-9]+)(?:[eE][+-]?[0-9]+)?|"
            "[0-9]+[eE][+-]?[0-9]+)[jJ]?|[0-9]+[jJ]|[0-9]+[lL]?)"));
        const int n=int(text.size());
        int pos=0;
        int state=previousBlockState();
        setCurrentBlockState(0);
        if(state>=1 && state<=4){
            const bool triple=state<=2;
            const QChar quote=(state==1 || state==3)?QLatin1Char('\''):QLatin1Char('"');
            bool closed=false;
            pos=stringEnd(text,0,quote,triple,closed);
            setFormat(0,pos,stringFormat);
            if(!closed){
                if(triple || escapedNewline(text))setCurrentBlockState(state);
                return;
            }
        }
        while(pos<n){
            const QChar c=text.at(pos);
            if(c==QLatin1Char('#')){setFormat(pos,n-pos,commentFormat);break;}
            int start=pos,quotePos=pos;
            if(identifierStart(c)){
                ++pos;
                while(pos<n && identifierPart(text.at(pos)))++pos;
                const QString word=text.mid(start,pos-start);
                if(pos<n && (text.at(pos)==QLatin1Char('\'') || text.at(pos)==QLatin1Char('"')) && stringPrefix(word))
                    quotePos=pos;
                else{
                    if(keywords.contains(word))setFormat(start,pos-start,keywordFormat);
                    else if(apiNames.contains(word))setFormat(start,pos-start,apiFormat);
                    continue;
                }
            }
            if(text.at(quotePos)==QLatin1Char('\'') || text.at(quotePos)==QLatin1Char('"')){
                const QChar quote=text.at(quotePos);
                const bool triple=quotePos+2<n && text.at(quotePos+1)==quote && text.at(quotePos+2)==quote;
                bool closed=false;
                pos=stringEnd(text,quotePos+(triple?3:1),quote,triple,closed);
                setFormat(start,pos-start,stringFormat);
                if(!closed && (triple || escapedNewline(text)))
                    setCurrentBlockState((triple?1:3)+(quote==QLatin1Char('"')?1:0));
                continue;
            }
            if(c.isDigit() || (c==QLatin1Char('.') && pos+1<n && text.at(pos+1).isDigit())){
                const QRegularExpressionMatch match=number.match(text,pos,QRegularExpression::NormalMatch,QRegularExpression::AnchoredMatchOption);
                if(match.hasMatch()){
                    const int length=int(match.capturedLength());
                    setFormat(pos,length,numberFormat);pos+=length;continue;
                }
            }
            ++pos;
        }
    }
public:
    explicit ScriptHighlighter(QTextDocument *document):QSyntaxHighlighter(document){
        keywordFormat.setForeground(QColor(198,120,221));keywordFormat.setFontWeight(QFont::Bold);
        apiFormat.setForeground(QColor(97,175,239));
        numberFormat.setForeground(QColor(209,154,102));
        stringFormat.setForeground(QColor(152,195,121));
        commentFormat.setForeground(QColor(125,145,125));commentFormat.setFontItalic(true);
    }
};
