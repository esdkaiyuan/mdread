#include "MarkdownEditor.h"
#include "SyntaxHighlighter.h"
#include "LineNumberArea.h"
#include "MiniMap.h"
#include "AutoCompleter.h"
#include "app/AppConfig.h"
#include "core/theme/ThemeManager.h"
#include "core/io/EncodingDetector.h"
#include <QFile>
#include <QTextStream>
#include <QFileInfo>
#include <QDir>
#include <QPainter>
#include <QTextBlock>
#include <QTimer>
#include <QKeyEvent>
#include <QScrollBar>
#include <QAbstractItemView>
#include <QRegularExpression>
#include <QStringDecoder>
#include <QStringConverter>
#include <climits>

namespace mdread {

namespace {
QString decodeBytes(const QByteArray &data, QString &encName, bool forced = false)
{
    if (!forced)
        encName = EncodingDetector::detect(data);
    if (encName == QLatin1String("UTF-16LE")) {
        QStringDecoder dec(QStringConverter::Utf16LE);
        QString s = dec.decode(data);
        s.remove(0, s.startsWith(QChar(0xFEFF)) ? 1 : 0);
        return s;
    }
    if (encName == QLatin1String("UTF-16BE")) {
        QStringDecoder dec(QStringConverter::Utf16BE);
        return dec.decode(data);
    }
    if (encName == QLatin1String("GBK")) {
        QStringDecoder dec("GBK");
        if (dec.isValid())
            return dec.decode(data);
        return QString::fromLocal8Bit(data); // system codepage (GBK on zh-CN Windows)
    }
    // UTF-8
    QString s = QString::fromUtf8(data);
    if (s.startsWith(QChar(0xFEFF)))
        s.remove(0, 1);
    return s;
}

/// Encode the buffer the way the file was read. Saving everything as UTF-8
/// silently re-encoded GBK and UTF-16 documents on the first Ctrl+S.
QByteArray encodeText(const QString &text, const QString &encoding)
{
    if (encoding == QLatin1String("UTF-16LE")) {
        QStringEncoder enc(QStringConverter::Utf16LE);
        return QByteArray("\xFF\xFE", 2) + enc.encode(text);
    }
    if (encoding == QLatin1String("UTF-16BE")) {
        QStringEncoder enc(QStringConverter::Utf16BE);
        return QByteArray("\xFE\xFF", 2) + enc.encode(text);
    }
    if (encoding == QLatin1String("GBK")) {
        QStringEncoder enc("GBK");
        if (enc.isValid())
            return enc.encode(text);
        // Some Qt builds ship without the GBK converter; decodeBytes() falls
        // back to the system code page for the same reason, so write the same
        // way instead of silently emitting UTF-8 under a GBK label.
        return text.toLocal8Bit();
    }
    return text.toUtf8();
}
} // namespace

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
    // An empty buffer is a white void otherwise; the hint vanishes on the
    // first keystroke and is never written to the document.
    setPlaceholderText(tr("Start writing Markdown - # for a heading, **bold**, - for a list."));

    // Minimap sidebar (architecture plan: ui/editor/MiniMap)
    m_showMiniMap = c.showMiniMap();
    m_miniMap = new MiniMap(this, this);
    m_miniMap->setVisible(m_showMiniMap);
    connect(verticalScrollBar(), &QScrollBar::valueChanged,
            m_miniMap, &MiniMap::syncViewport);

    // Markdown auto completion (architecture plan: ui/editor/AutoCompleter)
    m_completer = new AutoCompleter(this);
    m_completer->setWidget(this);

    // Theme-aware colors (current line, search highlights)
    applyThemeColors();
    connect(&ThemeManager::instance(), &ThemeManager::colorSchemeChanged,
            this, [this](const ThemeManager::ColorScheme &) { applyThemeColors(); });

    // Follow the theme instead of waiting to be told: the editor used to open
    // with light-theme highlighting in a dark window whenever a buffer was
    // created through a path that forgot to forward setDarkMode().
    m_highlighter->setDarkMode(ThemeManager::instance().isDark());
    connect(&ThemeManager::instance(), &ThemeManager::themeChanged, this,
            [this](ThemeManager::Theme) {
                m_highlighter->setDarkMode(ThemeManager::instance().isDark());
            });

    updateLineNumberAreaWidth(0);
    highlightCurrentLine();
}

int MarkdownEditor::updateViewportWidth() const
{
    return lineNumberAreaWidth() + (m_showMiniMap && m_miniMap ? m_miniMap->width() : 0);
}

void MarkdownEditor::applyThemeColors()
{
    const auto &scheme = ThemeManager::instance().colorScheme();
    const int luma = (scheme.editorBg.red() * 299 + scheme.editorBg.green() * 587
                      + scheme.editorBg.blue() * 114) / 1000;
    const bool dark = luma < 128;

    m_currentLineBg = scheme.editorLineHighlight;
    m_searchBg = scheme.searchHighlight;
    m_searchCurrentBg = scheme.searchCurrent;

    // Canvas colours are painted manually, so they must follow the theme too.
    m_lineNumberBg = dark ? QColor("#202020") : QColor("#F5F6F7");
    m_lineNumberFg = dark ? QColor("#7E7E7E") : QColor("#8A8A8A");
    m_lineNumberActiveFg = scheme.accentColor;
    m_searchFg = dark ? QColor("#F0F0F0") : QColor("#242424");

    if (m_lineNumberArea)
        m_lineNumberArea->update();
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
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return false;
    QByteArray data = f.readAll();
    f.close();
    const QString text = decodeBytes(data, m_encoding);
    m_utf8Bom = data.startsWith(QByteArray("\xEF\xBB\xBF", 3));
    m_lineEnding = text.contains(QLatin1String("\r\n")) ? QStringLiteral("\r\n")
                                                        : QStringLiteral("\n");
    setPlainText(text);
    m_filePath = path;
    m_displayName.clear();
    document()->setModified(false);
    emit filePathChanged(m_filePath);
    return true;
}

bool MarkdownEditor::reloadWithEncoding(const QString &encoding, QString *error)
{
    if (m_filePath.isEmpty()) {
        if (error) *error = tr("Save the document before changing its encoding.");
        return false;
    }
    if (document()->isModified()) {
        if (error) *error = tr("Save your changes before changing the encoding.");
        return false;
    }
    QFile f(m_filePath);
    if (!f.open(QIODevice::ReadOnly)) {
        if (error) *error = tr("Cannot read %1").arg(m_filePath);
        return false;
    }
    const QByteArray data = f.readAll();
    f.close();

    QString forced = encoding;
    const QString text = decodeBytes(data, forced, true);
    m_encoding = forced;
    m_utf8Bom = data.startsWith(QByteArray("\xEF\xBB\xBF", 3));
    m_lineEnding = text.contains(QLatin1String("\r\n")) ? QStringLiteral("\r\n")
                                                        : QStringLiteral("\n");
    setPlainText(text);
    document()->setModified(false);
    return true;
}

bool MarkdownEditor::saveFile(const QString &path)
{
    const QString sp = path.isEmpty() ? m_filePath : path;
    if (sp.isEmpty()) return false;

    const QString encoding = m_encoding.isEmpty() ? QStringLiteral("UTF-8") : m_encoding;
    QString text = toPlainText();
    // QPlainTextEdit normalises to '\n'; restore the ending the file was read
    // with so a save does not rewrite every line of a CRLF document. The
    // pre-normalisation keeps a stray '\r' from becoming "\r\r\n".
    text.replace(QLatin1String("\r\n"), QLatin1String("\n"));
    text.replace(QLatin1Char('\r'), QLatin1Char('\n'));
    if (m_lineEnding != QLatin1String("\n"))
        text.replace(QLatin1String("\n"), m_lineEnding);

    QByteArray bytes = encodeText(text, encoding);
    if (encoding == QLatin1String("UTF-8") && m_utf8Bom
        && !bytes.startsWith(QByteArray("\xEF\xBB\xBF", 3)))
        bytes.prepend(QByteArray("\xEF\xBB\xBF", 3));

    // Binary write: QIODevice::Text would translate newlines a second time.
    QFile f(sp);
    if (!f.open(QIODevice::WriteOnly)) return false;
    const bool ok = f.write(bytes) == bytes.size();
    f.close();
    if (!ok) return false;

    m_filePath = sp;
    document()->setModified(false);
    emit filePathChanged(m_filePath);
    return true;
}

bool MarkdownEditor::saveFileAs(const QString &p) { return saveFile(p); }
bool MarkdownEditor::isFileModified() const { return document()->isModified(); }
QString MarkdownEditor::fileName() const
{
    if (!m_filePath.isEmpty())
        return QFileInfo(m_filePath).fileName();
    return m_displayName.isEmpty() ? tr("Untitled") : m_displayName;
}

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
    const bool hadSelection=c.hasSelection();
    const QString label=text.isEmpty()?(hadSelection?c.selectedText():tr("link text")):text;
    const QString target=url.isEmpty()?QStringLiteral("https://"):url;
    const int start=c.selectionStart();
    c.insertText(QString("[%1](%2)").arg(label,target));
    if(text.isEmpty()&&!hadSelection){
        // Select the placeholder label so typing replaces it, instead of
        // leaving the caret stranded after the closing parenthesis.
        QTextCursor sel=c;
        sel.setPosition(start+1);
        sel.setPosition(start+1+label.length(),QTextCursor::KeepAnchor);
        setTextCursor(sel);
    }
}

void MarkdownEditor::insertImage(const QString &path, const QString &alt)
{
    QString target = path;
    if (target.isEmpty()) {
        target = QStringLiteral("image.png");
    } else if (!m_filePath.isEmpty()) {
        // An absolute Windows path in a Markdown body renders as a broken
        // image: the preview resolves sources against the document folder.
        const QString baseDir = QFileInfo(m_filePath).absolutePath();
        const QString rel = QDir(baseDir).relativeFilePath(target);
        target = rel.isEmpty() ? QDir::fromNativeSeparators(target) : rel;
    }
    target.replace('\\', '/');

    const QString altText = alt.isEmpty() ? tr("image") : alt;
    // Spaces (and parentheses) need the angle-bracket destination form.
    const QString dest = target.contains(' ') || target.contains('(')
                             ? QString("<%1>").arg(target)
                             : target;
    textCursor().insertText(QString("![%1](%2)").arg(altText, dest));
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
    QPainter p(m_lineNumberArea); p.fillRect(event->rect(), m_lineNumberBg);
    QTextBlock b=firstVisibleBlock(); int bn=b.blockNumber();
    int top=qRound(blockBoundingGeometry(b).translated(contentOffset()).top());
    int bot=top+qRound(blockBoundingRect(b).height()); int cur=textCursor().blockNumber();
    while(b.isValid()&&top<=event->rect().bottom()){
        if(b.isVisible()&&bot>=event->rect().top()){
            p.setPen(bn==cur?m_lineNumberActiveFg:m_lineNumberFg);
            p.setFont(bn==cur?QFont(font().family(),font().pointSize(),QFont::Bold):font());
            p.drawText(0,top,m_lineNumberArea->width()-6,fontMetrics().height(),Qt::AlignRight,QString::number(bn+1));
        }
        b=b.next(); top=bot; bot=top+qRound(blockBoundingRect(b).height()); ++bn;
    }
}

void MarkdownEditor::setShowLineNumbers(bool s) { m_showLineNumbers=s; m_lineNumberArea->setVisible(s); updateLineNumberAreaWidth(0); }
void MarkdownEditor::setShowMiniMap(bool s)
{
    m_showMiniMap = s;
    if (m_miniMap) {
        m_miniMap->setVisible(s);
        if (s) m_miniMap->raise();
    }
    updateLineNumberAreaWidth(0);
}
QString MarkdownEditor::detectedEncoding() const { return m_encoding.isEmpty() ? QStringLiteral("UTF-8") : m_encoding; }

void MarkdownEditor::refreshStatusInfo()
{
    const QTextCursor c=textCursor();
    emit cursorPositionInfo(c.blockNumber()+1,c.columnNumber()+1);
    emit wordCountChanged(countWords(),toPlainText().length());
}
void MarkdownEditor::setEditorFont(const QFont &f) { setFont(f); setTabStopDistance(fontMetrics().horizontalAdvance(' ')*AppConfig::instance().tabWidth()); updateLineNumberAreaWidth(0); }
void MarkdownEditor::setDarkMode(bool d) { m_highlighter->setDarkMode(d); }

void MarkdownEditor::setWordWrapModeEnabled(bool wrap)
{
    setWordWrapMode(wrap ? QTextOption::WrapAtWordBoundaryOrAnywhere : QTextOption::NoWrap);
    setLineWrapMode(wrap ? WidgetWidth : NoWrap);
}

void MarkdownEditor::resizeEvent(QResizeEvent *e)
{
    QPlainTextEdit::resizeEvent(e);
    QRect cr=contentsRect();
    m_lineNumberArea->setGeometry(cr.left(),cr.top(),lineNumberAreaWidth(),cr.height());
    if (m_miniMap && m_showMiniMap)
        m_miniMap->setGeometry(cr.right() - m_miniMap->width() + 1, cr.top(), m_miniMap->width(), cr.height());
}

void MarkdownEditor::keyPressEvent(QKeyEvent *e)
{
    // Auto-completer popup navigation
    if (m_completer && m_completer->popup() && m_completer->popup()->isVisible()) {
        switch (e->key()) {
        case Qt::Key_Return:
        case Qt::Key_Enter:
        case Qt::Key_Tab:
            if (m_completer->popup()->currentIndex().isValid()) {
                insertCompletion(m_completer->currentCompletion());
                e->accept();
                return;
            }
            break;
        case Qt::Key_Escape:
            m_completer->popup()->hide();
            e->accept();
            return;
        default:
            break;
        }
    }
    if(e->key()==Qt::Key_Tab){handleTabKey();return;}
    if(e->key()==Qt::Key_Return||e->key()==Qt::Key_Enter){handleReturnKey();return;}
    QPlainTextEdit::keyPressEvent(e);
    maybeShowCompleter();
}

void MarkdownEditor::maybeShowCompleter()
{
    if (!m_completer) return;
    auto c = textCursor();
    QString blockText = c.block().text().left(c.positionInBlock());
    auto m = QRegularExpression("(\\S+)$").match(blockText);
    if (!m.hasMatch() || m.captured(1).length() < 2) {
        m_completer->popup()->hide();
        return;
    }
    m_completer->setCompletionPrefix(m.captured(1));
    if (m_completer->completionCount() == 0) {
        m_completer->popup()->hide();
        return;
    }
    QRect cr = cursorRect();
    cr.setWidth(m_completer->popup()->sizeHintForColumn(0) + 30);
    cr.setHeight(m_completer->popup()->sizeHintForRow(0) * 2);
    m_completer->complete(cr);
}

void MarkdownEditor::insertCompletion(const QString &completion)
{
    auto c = textCursor();
    QString blockText = c.block().text().left(c.positionInBlock());
    auto m = QRegularExpression("(\\S+)$").match(blockText);
    int prefixLen = m.hasMatch() ? m.captured(1).length() : 0;
    for (int i = 0; i < prefixLen; ++i) c.deletePreviousChar();
    c.insertText(completion);
    m_completer->popup()->hide();
}

void MarkdownEditor::handleTabKey()
{
    // Hard-coded four spaces ignored the configured tab width and produced a
    // ragged indent in documents written with two.
    const int width = qMax(1, AppConfig::instance().tabWidth());
    textCursor().insertText(QString(width, QLatin1Char(' ')));
}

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

void MarkdownEditor::updateLineNumberAreaWidth(int) { setViewportMargins(lineNumberAreaWidth(),0,updateViewportWidth()-lineNumberAreaWidth(),0); }
void MarkdownEditor::updateLineNumberArea(const QRect &r, int dy)
{ if(dy) m_lineNumberArea->scroll(0,dy); else m_lineNumberArea->update(0,r.y(),m_lineNumberArea->width(),r.height()); if(r.contains(viewport()->rect())) updateLineNumberAreaWidth(0); }

void MarkdownEditor::highlightCurrentLine()
{
    QList<QTextEdit::ExtraSelection> sl;
    if(!isReadOnly()){
        QTextEdit::ExtraSelection s;
        s.format.setBackground(m_currentLineBg);
        s.format.setProperty(QTextFormat::FullWidthSelection,true);
        s.cursor=textCursor(); s.cursor.clearSelection(); sl.append(s);
    }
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
        QTextEdit::ExtraSelection ls;ls.format.setBackground(m_currentLineBg);
        ls.format.setProperty(QTextFormat::FullWidthSelection,true);
        ls.cursor=textCursor();ls.cursor.clearSelection();sels.append(ls);
    }
    int cp=textCursor().position();m_currentMatchIndex=-1;int cd=INT_MAX;
    for(int i=0;i<m_searchPositions.size();++i){
        QTextEdit::ExtraSelection s;s.format.setBackground(m_searchBg);s.format.setForeground(m_searchFg);
        QTextCursor tc(document());tc.setPosition(m_searchPositions[i]);
        tc.setPosition(m_searchPositions[i]+m_searchLengths[i],QTextCursor::KeepAnchor);
        s.cursor=tc;sels.append(s);
        int d=qAbs(m_searchPositions[i]-cp);if(d<cd){cd=d;m_currentMatchIndex=i;}
    }
    if(m_currentMatchIndex>=0){int si=m_currentMatchIndex+1;if(si<sels.size()){sels[si].format.setBackground(m_searchCurrentBg);sels[si].format.setForeground(QColor("#fff"));}}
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
