#include "MarkdownEditor.h"
#include "SyntaxHighlighter.h"
#include "LineNumberArea.h"
#include "app/AppConfig.h"
#include <QFile>
#include <QTextStream>
#include <QFileInfo>
#include <QPainter>
#include <QTextBlock>
#include <QTimer>
#include <QKeyEvent>
#include <QScrollBar>
#include <QRegularExpression>

namespace mdread {

MarkdownEditor::MarkdownEditor(QWidget *parent) : QPlainTextEdit(parent) { setupEditor(); setupConnections(); }
MarkdownEditor::~MarkdownEditor() = default;

void MarkdownEditor::setupEditor()
{
    m_lineNumberArea = new LineNumberArea(this);
    m_highlighter = new SyntaxHighlighter(document());
    m_contentChangeTimer = new QTimer(this);
    m_contentChangeTimer->setSingleShot(true);
    m_contentChangeTimer->setInterval(150);
    auto &c = AppConfig::instance();
    setFont(c.editorFont());
    setTabStopDistance(fontMetrics().horizontalAdvance(' ') * c.tabWidth());
    setWordWrapMode(c.wordWrap() ? QTextOption::WrapAtWordBoundaryOrAnywhere : QTextOption::NoWrap);
    setLineWrapMode(c.wordWrap() ? WidgetWidth : NoWrap);
    setFrameStyle(QFrame::NoFrame);
    setCursorWidth(2);
    setAcceptDrops(true);
    updateLineNumberAreaWidth(0);
    highlightCurrentLine();
}

void MarkdownEditor::setupConnections()
{
    connect(this, &QPlainTextEdit::blockCountChanged, this, &MarkdownEditor::updateLineNumberAreaWidth);
    connect(this, &QPlainTextEdit::updateRequest, this, &MarkdownEditor::updateLineNumberArea);
    connect(this, &QPlainTextEdit::cursorPositionChanged, this, &MarkdownEditor::highlightCurrentLine);
    connect(this, &QPlainTextEdit::cursorPositionChanged, this, &MarkdownEditor::onCursorPositionChanged);
    connect(this, &QPlainTextEdit::textChanged, this, &MarkdownEditor::onTextChanged);
    connect(m_contentChangeTimer, &QTimer::timeout, this, [this](){
        emit contentChanged(toPlainText());
        emit wordCountChanged(countWords(), toPlainText().length());
    });
}

bool MarkdownEditor::openFile(const QString &path)
{
    QFile f(path); if (!f.open(QIODevice::ReadOnly|QIODevice::Text)) return false;
    QTextStream in(&f); in.setEncoding(QStringConverter::Utf8);
    setPlainText(in.readAll()); f.close();
    m_filePath = path; document()->setModified(false); emit filePathChanged(m_filePath); return true;
}

bool MarkdownEditor::saveFile(const QString &path)
{
    QString sp = path.isEmpty() ? m_filePath : path; if (sp.isEmpty()) return false;
    QFile f(sp); if (!f.open(QIODevice::WriteOnly|QIODevice::Text)) return false;
    QTextStream o(&f); o.setEncoding(QStringConverter::Utf8); o << toPlainText(); f.close();
    m_filePath = sp; document()->setModified(false); emit filePathChanged(m_filePath); return true;
}

bool MarkdownEditor::saveFileAs(const QString &p) { return saveFile(p); }
bool MarkdownEditor::isFileModified() const { return document()->isModified(); }
QString MarkdownEditor::fileName() const { return m_filePath.isEmpty() ? tr("Untitled") : QFileInfo(m_filePath).fileName(); }

void MarkdownEditor::insertFormatting(const QString &pre, const QString &suf)
{
    auto c=textCursor();
    if(c.hasSelection()) c.insertText(pre+c.selectedText()+suf);
    else { int p=c.position(); c.insertText(pre+suf); c.setPosition(p+pre.length()); setTextCursor(c); }
}

void MarkdownEditor::toggleBold() { insertFormatting("**","**"); }
void MarkdownEditor::toggleItalic() { insertFormatting("*","*"); }
void MarkdownEditor::toggleStrikethrough() { insertFormatting("~~","~~"); }
void MarkdownEditor::toggleInlineCode() { insertFormatting("`","`"); }

void MarkdownEditor::insertHeading(int lv)
{
    auto c=textCursor(); c.movePosition(QTextCursor::StartOfBlock);
    c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
    QString ln=c.selectedText(); ln.remove(QRegularExpression("^#{1,6}\\s*"));
    c.insertText(QString("#").repeated(lv)+" "+ln);
}

void MarkdownEditor::insertLink(const QString &url, const QString &text)
{
    auto c=textCursor();
    QString lt=text.isEmpty()?(c.hasSelection()?c.selectedText():tr("link text")):text;
    c.insertText(QString("[%1](%2)").arg(lt, url.isEmpty()?"https://":url));
}

void MarkdownEditor::insertImage(const QString &path, const QString &alt)
{
    textCursor().insertText(QString("![%1](%2)").arg(alt.isEmpty()?tr("image"):alt, path.isEmpty()?"image.png":path));
}

void MarkdownEditor::insertTable(int rows, int cols)
{
    auto c=textCursor(); c.beginEditBlock();
    QString h="|",s="|";
    for(int i=0;i<cols;++i){ h+=QString(" %1 |").arg(tr("Header %1").arg(i+1)); s+=" --- |"; }
    c.insertText(h+"\n"+s+"\n");
    for(int r=0;r<rows;++r){ QString rw="|"; for(int i=0;i<cols;++i) rw+="  |"; c.insertText(rw+"\n"); }
    c.endEditBlock();
}

void MarkdownEditor::insertCodeBlock(const QString &lang)
{ auto c=textCursor(); c.insertText(QString("```%1\n\n```").arg(lang)); c.movePosition(QTextCursor::Up); setTextCursor(c); }

void MarkdownEditor::insertMathBlock()
{ auto c=textCursor(); c.insertText("$$\n\n$$"); c.movePosition(QTextCursor::Up); setTextCursor(c); }

void MarkdownEditor::insertHorizontalRule()
{ auto c=textCursor(); c.movePosition(QTextCursor::EndOfBlock); c.insertText("\n\n---\n\n"); }

void MarkdownEditor::toggleBlockquote()
{
    auto c=textCursor(); c.movePosition(QTextCursor::StartOfBlock);
    c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
    QString ln=c.selectedText(); c.insertText(ln.startsWith("> ")?ln.mid(2):"> "+ln);
}

void MarkdownEditor::toggleBulletList()
{
    auto c=textCursor(); c.movePosition(QTextCursor::StartOfBlock);
    c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
    QString ln=c.selectedText(); QRegularExpression re("^(\\s*)[\\*\\-\\+]\\s");
    if(re.match(ln).hasMatch()) c.insertText(ln.remove(re));
    else { ln.remove(QRegularExpression("^\\s*\\d+\\.\\s")); c.insertText("- "+ln.trimmed()); }
}

void MarkdownEditor::toggleNumberedList()
{
    auto c=textCursor(); c.movePosition(QTextCursor::StartOfBlock);
    c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
    QString ln=c.selectedText(); QRegularExpression re("^(\\s*)\\d+\\.\\s");
    if(re.match(ln).hasMatch()) c.insertText(ln.remove(re));
    else { ln.remove(QRegularExpression("^\\s*[\\*\\-\\+]\\s")); c.insertText("1. "+ln.trimmed()); }
}

void MarkdownEditor::toggleTaskList()
{
    auto c=textCursor(); c.movePosition(QTextCursor::StartOfBlock);
    c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
    QString ln=c.selectedText(); QRegularExpression re("^(\\s*)[\\*\\-]\\s+\\[([xX ])\\]\\s");
    auto m=re.match(ln);
    if(m.hasMatch()){ ln.replace(m.capturedStart(2),1,m.captured(2)==" "?"x":" "); c.insertText(ln); }
    else { ln.remove(QRegularExpression("^\\s*[\\*\\-\\+]\\s")); ln.remove(QRegularExpression("^\\s*\\d+\\.\\s")); c.insertText("- [ ] "+ln.trimmed()); }
}

int MarkdownEditor::lineNumberAreaWidth() const
{
    if(!m_showLineNumbers) return 0;
    int d=1,mx=qMax(1,blockCount()); while(mx>=10){mx/=10;++d;}
    return 8+fontMetrics().horizontalAdvance(QLatin1Char('9'))*qMax(d,3)+8;
}

void MarkdownEditor::lineNumberAreaPaintEvent(QPaintEvent *event)
{
    QPainter p(m_lineNumberArea); p.fillRect(event->rect(), QColor("#f5f5f5"));
    QTextBlock b=firstVisibleBlock(); int bn=b.blockNumber();
    int top=qRound(blockBoundingGeometry(b).translated(contentOffset()).top());
    int bot=top+qRound(blockBoundingRect(b).height()); int cur=textCursor().blockNumber();
    while(b.isValid()&&top<=event->rect().bottom()){
        if(b.isVisible()&&bot>=event->rect().top()){
            p.setPen(bn==cur?QColor("#2b579a"):QColor("#999"));
            p.setFont(bn==cur?QFont(font().family(),font().pointSize(),QFont::Bold):font());
            p.drawText(0,top,m_lineNumberArea->width()-6,fontMetrics().height(),Qt::AlignRight,QString::number(bn+1));
        }
        b=b.next(); top=bot; bot=top+qRound(blockBoundingRect(b).height()); ++bn;
    }
}

void MarkdownEditor::setShowLineNumbers(bool s) { m_showLineNumbers=s; m_lineNumberArea->setVisible(s); updateLineNumberAreaWidth(0); }
void MarkdownEditor::setEditorFont(const QFont &f) { setFont(f); setTabStopDistance(fontMetrics().horizontalAdvance(' ')*AppConfig::instance().tabWidth()); updateLineNumberAreaWidth(0); }
void MarkdownEditor::setDarkMode(bool d) { m_highlighter->setDarkMode(d); }

void MarkdownEditor::resizeEvent(QResizeEvent *e)
{ QPlainTextEdit::resizeEvent(e); QRect cr=contentsRect(); m_lineNumberArea->setGeometry(cr.left(),cr.top(),lineNumberAreaWidth(),cr.height()); }

void MarkdownEditor::keyPressEvent(QKeyEvent *e)
{
    if(e->key()==Qt::Key_Tab){handleTabKey();return;}
    if(e->key()==Qt::Key_Return||e->key()==Qt::Key_Enter){handleReturnKey();return;}
    QPlainTextEdit::keyPressEvent(e);
}

void MarkdownEditor::handleTabKey() { textCursor().insertText("    "); }

void MarkdownEditor::handleReturnKey()
{
    auto c=textCursor(); c.movePosition(QTextCursor::StartOfBlock,QTextCursor::KeepAnchor);
    QString cl=c.selectedText(); c.movePosition(QTextCursor::EndOfBlock); setTextCursor(c);
    QRegularExpression bRe("^(\\s*)[\\*\\-\\+]\\s"),nRe("^(\\s*)(\\d+)\\.\\s"),tRe("^(\\s*)[\\*\\-]\\s+\\[[ xX]\\]\\s");
    auto tm=tRe.match(cl),bm=bRe.match(cl),nm=nRe.match(cl);
    if(tm.hasMatch()){
        if(cl.mid(tm.capturedEnd()).trimmed().isEmpty()){c.movePosition(QTextCursor::StartOfBlock,QTextCursor::KeepAnchor);c.removeSelectedText();}
        else c.insertText("\n"+tm.captured(1)+"- [ ] ");
    } else if(bm.hasMatch()){
        if(cl.mid(bm.capturedEnd()).trimmed().isEmpty()){c.movePosition(QTextCursor::StartOfBlock,QTextCursor::KeepAnchor);c.removeSelectedText();}
        else c.insertText("\n"+bm.captured(1)+"- ");
    } else if(nm.hasMatch()){
        if(cl.mid(nm.capturedEnd()).trimmed().isEmpty()){c.movePosition(QTextCursor::StartOfBlock,QTextCursor::KeepAnchor);c.removeSelectedText();}
        else c.insertText(QString("\n%1%2. ").arg(nm.captured(1)).arg(nm.captured(2).toInt()+1));
    } else { auto im=QRegularExpression("^(\\s+)").match(cl); c.insertText(im.hasMatch()?"\n"+im.captured(1):"\n"); }
}

void MarkdownEditor::updateLineNumberAreaWidth(int) { setViewportMargins(lineNumberAreaWidth(),0,0,0); }
void MarkdownEditor::updateLineNumberArea(const QRect &r, int dy)
{ if(dy) m_lineNumberArea->scroll(0,dy); else m_lineNumberArea->update(0,r.y(),m_lineNumberArea->width(),r.height()); if(r.contains(viewport()->rect())) updateLineNumberAreaWidth(0); }

void MarkdownEditor::highlightCurrentLine()
{
    QList<QTextEdit::ExtraSelection> sl;
    if(!isReadOnly()){ QTextEdit::ExtraSelection s; s.format.setBackground(QColor("#f0f4ff")); s.format.setProperty(QTextFormat::FullWidthSelection,true); s.cursor=textCursor(); s.cursor.clearSelection(); sl.append(s); }
    setExtraSelections(sl);
}

void MarkdownEditor::onTextChanged() { m_contentChangeTimer->start(); }
void MarkdownEditor::onCursorPositionChanged() { auto c=textCursor(); emit cursorPositionInfo(c.blockNumber()+1,c.columnNumber()+1); }

int MarkdownEditor::countWords() const
{ QString t=toPlainText().trimmed(); if(t.isEmpty()) return 0; int n=0; bool w=false; for(const QChar &ch:t){if(ch.isLetterOrNumber()){if(!w){++n;w=true;}}else w=false;} return n; }

// Search helpers
QRegularExpression MarkdownEditor::buildSearchRegex(const QString &kw, const FindOptions &o) const
{
    QString pat=o.useRegex?kw:QRegularExpression::escape(kw);
    if(o.wholeWord) pat="\\b"+pat+"\\b";
    QRegularExpression::PatternOptions ro=QRegularExpression::NoPatternOption;
    if(!o.caseSensitive) ro|=QRegularExpression::CaseInsensitiveOption;
    return QRegularExpression(pat,ro);
}

QTextDocument::FindFlags MarkdownEditor::buildSearchFlags(const FindOptions &o, bool bk) const
{
    QTextDocument::FindFlags f;
    if(o.caseSensitive) f|=QTextDocument::FindCaseSensitively;
    if(o.wholeWord) f|=QTextDocument::FindWholeWords;
    if(bk) f|=QTextDocument::FindBackward;
    return f;
}

int MarkdownEditor::findAndHighlight(const QString &kw, const FindOptions &opts)
{
    clearSearchHighlights();
    m_lastSearchKeyword=kw;
    if(kw.isEmpty()){emit searchMatchesChanged(-1,0);return 0;}
    QRegularExpression rx=buildSearchRegex(kw,opts);
    if(!rx.isValid()){emit searchMatchesChanged(-1,0);return 0;}
    QString text=toPlainText();
    auto it=rx.globalMatch(text);
    while(it.hasNext()){auto m=it.next();m_searchPositions.append(m.capturedStart());m_searchLengths.append(m.capturedLength());}
    QList<QTextEdit::ExtraSelection> sels;
    if(!isReadOnly()){
        QTextEdit::ExtraSelection ls;ls.format.setBackground(QColor("#f0f4ff"));
        ls.format.setProperty(QTextFormat::FullWidthSelection,true);
        ls.cursor=textCursor();ls.cursor.clearSelection();sels.append(ls);
    }
    int cp=textCursor().position();m_currentMatchIndex=-1;int cd=INT_MAX;
    for(int i=0;i<m_searchPositions.size();++i){
        QTextEdit::ExtraSelection s;s.format.setBackground(QColor("#fff3a8"));s.format.setForeground(QColor("#333"));
        QTextCursor tc(document());tc.setPosition(m_searchPositions[i]);
        tc.setPosition(m_searchPositions[i]+m_searchLengths[i],QTextCursor::KeepAnchor);
        s.cursor=tc;sels.append(s);
        int d=qAbs(m_searchPositions[i]-cp);if(d<cd){cd=d;m_currentMatchIndex=i;}
    }
    if(m_currentMatchIndex>=0){int si=m_currentMatchIndex+1;if(si<sels.size()){sels[si].format.setBackground(QColor("#ff9632"));sels[si].format.setForeground(QColor("#fff"));}}
    setExtraSelections(sels);
    emit searchMatchesChanged(m_currentMatchIndex,m_searchPositions.size());
    return m_searchPositions.size();
}

bool MarkdownEditor::findNext(const QString &kw, const FindOptions &opts)
{
    if(kw.isEmpty()) return false;
    if(kw!=m_lastSearchKeyword||m_searchPositions.isEmpty()) findAndHighlight(kw,opts);
    if(m_searchPositions.isEmpty()) return false;
    m_currentMatchIndex=(m_currentMatchIndex+1)%m_searchPositions.size();
    QTextCursor c(document());c.setPosition(m_searchPositions[m_currentMatchIndex]);
    c.setPosition(m_searchPositions[m_currentMatchIndex]+m_searchLengths[m_currentMatchIndex],QTextCursor::KeepAnchor);
    setTextCursor(c);centerCursor();
    findAndHighlight(kw,opts);
    return true;
}

bool MarkdownEditor::findPrev(const QString &kw, const FindOptions &opts)
{
    if(kw.isEmpty()) return false;
    if(kw!=m_lastSearchKeyword||m_searchPositions.isEmpty()) findAndHighlight(kw,opts);
    if(m_searchPositions.isEmpty()) return false;
    m_currentMatchIndex--;if(m_currentMatchIndex<0) m_currentMatchIndex=m_searchPositions.size()-1;
    QTextCursor c(document());c.setPosition(m_searchPositions[m_currentMatchIndex]);
    c.setPosition(m_searchPositions[m_currentMatchIndex]+m_searchLengths[m_currentMatchIndex],QTextCursor::KeepAnchor);
    setTextCursor(c);centerCursor();
    findAndHighlight(kw,opts);
    return true;
}

bool MarkdownEditor::replaceCurrent(const QString &kw, const QString &repl, const FindOptions &opts)
{
    if(kw.isEmpty()||m_searchPositions.isEmpty()||m_currentMatchIndex<0) return false;
    auto c=textCursor();if(!c.hasSelection()) return false;
    QRegularExpression rx=buildSearchRegex(kw,opts);
    auto m=rx.match(c.selectedText());if(!m.hasMatch()||m.capturedStart()!=0) return false;
    c.beginEditBlock();
    if(opts.useRegex) c.insertText(c.selectedText().replace(rx,repl)); else c.insertText(repl);
    c.endEditBlock();
    findAndHighlight(kw,opts);
    if(!m_searchPositions.isEmpty()) findNext(kw,opts);
    return true;
}

int MarkdownEditor::replaceAll(const QString &kw, const QString &repl, const FindOptions &opts)
{
    if(kw.isEmpty()) return 0;
    QRegularExpression rx=buildSearchRegex(kw,opts);if(!rx.isValid()) return 0;
    QString t=toPlainText();int cnt=0;
    auto it=rx.globalMatch(t);while(it.hasNext()){it.next();++cnt;}
    if(cnt==0) return 0;
    QString nt=t.replace(rx,repl);
    QTextCursor c(document());c.beginEditBlock();c.select(QTextCursor::Document);c.insertText(nt);c.endEditBlock();
    clearSearchHighlights();
    return cnt;
}

void MarkdownEditor::clearSearchHighlights()
{
    m_searchPositions.clear();m_searchLengths.clear();
    m_currentMatchIndex=-1;m_lastSearchKeyword.clear();
    highlightCurrentLine();
    emit searchMatchesChanged(-1,0);
}

} // namespace mdread
