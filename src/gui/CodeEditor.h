// The editor: line numbers, coloured words and underlined errors.
#pragma once
#include <QPlainTextEdit>
#include <QSyntaxHighlighter>

#include "../core/Compiler.h"

// Gives keywords, numbers, texts and comments their colours.
class RoboLangHighlighter : public QSyntaxHighlighter {
public:
    explicit RoboLangHighlighter(QTextDocument* document) : QSyntaxHighlighter(document) {}

protected:
    void highlightBlock(const QString& text) override;
};

class CodeEditor : public QPlainTextEdit {
public:
    CodeEditor();

    void showDiagnostics(const vector<Diagnostic>& diagnostics);
    void showExecutingLine(int line);  // 0 removes the mark
    void goTo(int line, int column);
    void paintLineNumbers(QPaintEvent* event);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    int lineNumberWidth() const;
    int documentPosition(int line, int column) const;
    void updateMarks();

    QWidget* lineNumbers_;
    QList<QTextEdit::ExtraSelection> diagnosticMarks_;
    int executingLine_ = 0;  // the line the robot is doing now
};
