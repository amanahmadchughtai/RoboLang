#include "CodeEditor.h"

#include "../core/Token.h"

#include <QFontDatabase>
#include <QPaintEvent>
#include <QPainter>
#include <QTextBlock>

#include <algorithm>

// ---------- Colours of the words ----------

static bool isDigit(QChar c) { return c >= QChar('0') && c <= QChar('9'); }
static bool isLetter(QChar c) {
    return (c >= QChar('a') && c <= QChar('z')) || (c >= QChar('A') && c <= QChar('Z')) ||
           c == QChar('_');
}

// Qt calls this for every line of the text.
void RoboLangHighlighter::highlightBlock(const QString& text) {
    int length = static_cast<int>(text.length());
    int i = 0;
    while (i < length) {
        int start = i;
        if (text.mid(i, 2) == "//") {  // a comment: the rest of the line is grey
            setFormat(i, length - i, QColor("#6a737d"));
            return;
        }
        if (text[i] == QChar('"')) {  // text: green
            i++;
            while (i < length && text[i] != QChar('"')) {
                if (text[i] == QChar('\\')) i++;  // skip the letter after a backslash
                i++;
            }
            i = std::min(i + 1, length);
            setFormat(start, i - start, QColor("#15803d"));
        } else if (isLetter(text[i])) {  // a keyword: blue and bold
            while (i < length && (isLetter(text[i]) || isDigit(text[i]))) i++;
            robolang::TokenType type;
            if (robolang::lookupKeyword(text.mid(start, i - start).toStdString(), type)) {
                QTextCharFormat keyword;
                keyword.setForeground(QColor("#1d4ed8"));
                keyword.setFontWeight(QFont::Bold);
                setFormat(start, i - start, keyword);
            }
        } else if (isDigit(text[i])) {  // a number: orange
            while (i < length && isDigit(text[i])) i++;
            setFormat(start, i - start, QColor("#b35900"));
        } else {
            i++;
        }
    }
}

// ---------- Line numbers ----------

// The small area on the left side. The editor draws the numbers in it.
class LineNumberArea : public QWidget {
public:
    explicit LineNumberArea(CodeEditor* editor) : QWidget(editor), editor_(editor) {}

protected:
    void paintEvent(QPaintEvent* event) override { editor_->paintLineNumbers(event); }

private:
    CodeEditor* editor_;
};

CodeEditor::CodeEditor() {
    QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    if (QFontDatabase::families().contains("Consolas")) font.setFamily("Consolas");
    font.setPointSize(12);
    setFont(font);
    setLineWrapMode(QPlainTextEdit::NoWrap);
    setTabStopDistance(4 * fontMetrics().horizontalAdvance(QChar(' ')));

    lineNumbers_ = new LineNumberArea(this);
    new RoboLangHighlighter(document());

    // Keep free space for the numbers, and move them when the text moves.
    setViewportMargins(lineNumberWidth(), 0, 0, 0);
    connect(this, &QPlainTextEdit::blockCountChanged, this,
            [this](int) { setViewportMargins(lineNumberWidth(), 0, 0, 0); });
    connect(this, &QPlainTextEdit::updateRequest, this, [this] { lineNumbers_->update(); });
}

int CodeEditor::lineNumberWidth() const {
    int digits = static_cast<int>(QString::number(blockCount()).length());
    return 20 + std::max(2, digits) * fontMetrics().horizontalAdvance(QChar('9'));
}

void CodeEditor::resizeEvent(QResizeEvent* event) {
    QPlainTextEdit::resizeEvent(event);
    QRect area = contentsRect();
    lineNumbers_->setGeometry(area.left(), area.top(), lineNumberWidth(), area.height());
}

void CodeEditor::paintLineNumbers(QPaintEvent* event) {
    QPainter painter(lineNumbers_);
    painter.fillRect(event->rect(), QColor("#f4f7fb"));
    painter.setFont(font());
    painter.setPen(QColor("#8794a8"));

    // Go from the first line we can see to the last one. A block is one line.
    QTextBlock block = firstVisibleBlock();
    double top = blockBoundingGeometry(block).translated(contentOffset()).top();
    while (block.isValid() && top <= event->rect().bottom()) {
        QRectF place(0, top, lineNumbers_->width() - 8, fontMetrics().height());
        painter.drawText(place, Qt::AlignRight | Qt::AlignVCenter,
                         QString::number(block.blockNumber() + 1));
        top += blockBoundingRect(block).height();
        block = block.next();
    }
}

// ---------- Marks in the text ----------

// Line and column -> position in the whole text.
int CodeEditor::documentPosition(int line, int column) const {
    QTextBlock block = document()->findBlockByNumber(line - 1);
    if (!block.isValid()) return std::max(0, document()->characterCount() - 1);

    QString text = block.text();
    int length = static_cast<int>(text.length());
    int offset = 0;
    for (int i = 1; i < column && offset < length; i++) {
        offset += text[offset].isHighSurrogate() ? 2 : 1;  // an emoji counts as two in Qt
    }
    return block.position() + std::min(offset, length);
}

// Underlines every error in red and every warning in orange.
void CodeEditor::showDiagnostics(const std::vector<robolang::Diagnostic>& diagnostics) {
    diagnosticMarks_.clear();
    for (const robolang::Diagnostic& d : diagnostics) {
        int from = documentPosition(d.line, d.column);
        int to = documentPosition(d.line, d.column + std::max(1, d.length));
        if (from == to && from > 0) from--;  // at the end of a line mark the last letter

        bool isError = (d.severity == robolang::Severity::Error);
        QTextEdit::ExtraSelection mark;
        mark.cursor = QTextCursor(document());
        mark.cursor.setPosition(from);
        mark.cursor.setPosition(to, QTextCursor::KeepAnchor);  // selects from -> to
        mark.format.setUnderlineStyle(QTextCharFormat::WaveUnderline);
        mark.format.setUnderlineColor(QColor(isError ? "#c62828" : "#b26a00"));
        mark.format.setBackground(QColor(isError ? "#fde7e7" : "#fff4dc"));
        diagnosticMarks_.append(mark);
    }
    updateMarks();
}

void CodeEditor::showExecutingLine(int line) {
    executingLine_ = line;
    updateMarks();
}

// Shows the blue line of the robot and the marks of the errors.
void CodeEditor::updateMarks() {
    QList<QTextEdit::ExtraSelection> marks;
    if (executingLine_ > 0) {
        QTextEdit::ExtraSelection mark;
        mark.cursor = QTextCursor(document());
        mark.cursor.setPosition(documentPosition(executingLine_, 1));
        mark.format.setBackground(QColor("#dbe7fb"));
        mark.format.setProperty(QTextFormat::FullWidthSelection, true);
        marks.append(mark);
    }
    marks.append(diagnosticMarks_);
    setExtraSelections(marks);
}

// Moves the cursor to a line and column.
void CodeEditor::goTo(int line, int column) {
    QTextCursor cursor(document());
    cursor.setPosition(documentPosition(line, column));
    setTextCursor(cursor);
    centerCursor();
    setFocus();
}
