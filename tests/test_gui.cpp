// Automatic check of the Qt interface: real clicks and key presses on the main window.
// Run: robolang_gui_tests        (needs the samples folder next to the program)
#include "../src/gui/MainWindow.h"
#include "../src/gui/Theme.h"

#include <QAction>
#include <QApplication>
#include <QMessageBox>
#include <QTest>
#include <QTimer>

#include <cstdio>

namespace {

int failures = 0;

void check(bool ok, const char* name) {
    std::printf("%s  %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok) ++failures;
}

QAction* action(QWidget& window, const QString& text) {
    for (QAction* a : window.findChildren<QAction*>())
        if (a->text() == text) return a;
    std::printf("FAIL  action not found: %s\n", qPrintable(text));
    std::exit(1);
}

QPushButton* button(QWidget& window, const QString& text) {
    for (QPushButton* b : window.findChildren<QPushButton*>())
        if (b->text() == text) return b;
    return nullptr;
}

QString labels(QWidget& window) {
    QString all;
    for (QLabel* l : window.findChildren<QLabel*>()) all += l->text() + "|";
    return all;
}

QTableWidget* table(QWidget& window, const QString& firstHeader) {
    for (QTableWidget* t : window.findChildren<QTableWidget*>())
        if (t->horizontalHeaderItem(0)->text() == firstHeader) return t;
    return nullptr;
}

void clickCell(QTableWidget* t, int row, int column) {
    t->scrollToItem(t->item(row, column));
    QTest::mouseClick(t->viewport(), Qt::LeftButton, Qt::NoModifier,
                      t->visualItemRect(t->item(row, column)).center());
}

// Presses a button of the next message box, which blocks until it is answered.
void answerNextBox(QMessageBox::StandardButton answer, bool& shown) {
    QTimer::singleShot(300, [answer, &shown] {
        auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        if (!box) return;
        shown = true;
        box->button(answer)->click();
    });
}

} // namespace

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    theme::apply(app);
    MainWindow window;
    window.show();
    QTest::qWait(300);

    QPlainTextEdit* editor = nullptr;
    QPlainTextEdit* log = nullptr;
    for (QPlainTextEdit* e : window.findChildren<QPlainTextEdit*>()) (e->isReadOnly() ? log : editor) = e;
    auto* speed = window.findChild<QSlider*>();
    auto* tree = window.findChild<QTreeWidget*>();
    QTableWidget* errors = table(window, "Kind");
    QTableWidget* tokens = table(window, "Line");
    QAction* compile = action(window, "Compile");

    // Valid program.
    compile->trigger();
    check(labels(window).count("PASSED") == 3, "start program: three phases PASSED");
    check(tokens->rowCount() > 0 && tree->topLevelItemCount() == 1, "tokens and tree are shown");

    // Simulator controls.
    QTest::mouseClick(button(window, "Step"), Qt::LeftButton);
    check(log->toPlainText().contains("Line 3"), "Step runs one instruction");
    QTest::mouseClick(button(window, "Reset"), Qt::LeftButton);
    check(!log->toPlainText().contains("Line 3"), "Reset returns to the start");
    QTest::mouseClick(button(window, "Run"), Qt::LeftButton);
    check(button(window, "Pause") != nullptr, "Run changes the button to Pause");
    QTest::qWait(200);
    QTest::mouseClick(button(window, "Pause"), Qt::LeftButton);
    const QString paused = log->toPlainText();
    QTest::qWait(400);
    check(button(window, "Run") && log->toPlainText() == paused, "Pause stops the robot");
    speed->setValue(speed->maximum());
    QTest::mouseClick(button(window, "Run"), Qt::LeftButton);
    check(QTest::qWaitFor([&] { return log->toPlainText().contains("Finished."); }, 8000),
          "Run at full speed finishes the program");

    // Error samples: the right phase fails, and a click jumps to the error.
    const struct { const char* sample; const char* failed; } cases[] = {
        {"04_lexical_errors", "Lexical: FAILED"},
        {"05_syntax_errors", "Syntax: FAILED"},
        {"06_semantic_errors", "Semantic: FAILED"}};
    for (const auto& c : cases) {
        action(window, c.sample)->trigger();
        compile->trigger();
        check(labels(window).contains(c.failed) && errors->rowCount() > 0, c.failed);
        const int row = errors->rowCount() - 1;
        clickCell(errors, row, 4);
        check(editor->textCursor().blockNumber() + 1 == errors->item(row, 2)->text().toInt(),
              "click on the error moves the cursor to its line");
        check(!button(window, "Run")->isEnabled(), "simulator is disabled");
    }

    // Editing removes old results.
    QTest::keyClicks(editor, " ");
    check(errors->rowCount() == 0 && labels(window).count("NOT RUN") == 3, "editing clears old results");
    check(window.isWindowModified(), "window is marked as modified");

    // Unsaved changes: Cancel keeps the text, Discard continues.
    const QString text = editor->toPlainText();
    bool shown = false;
    answerNextBox(QMessageBox::Cancel, shown);
    window.close();
    check(shown && window.isVisible() && editor->toPlainText() == text, "close with changes: Cancel keeps the program");
    shown = false;
    answerNextBox(QMessageBox::Discard, shown);
    action(window, "New")->trigger();
    check(shown && editor->toPlainText() == "START\n\nSTOP\n", "New with changes: Discard opens a new program");

    // Runtime error.
    action(window, "07_runtime_error")->trigger();
    compile->trigger();
    check(labels(window).count("PASSED") == 3, "runtime sample compiles");
    QTest::mouseClick(button(window, "Run"), Qt::LeftButton);
    check(QTest::qWaitFor([&] { return log->toPlainText().contains("Runtime Error"); }, 8000),
          "runtime error is shown in the simulator log");

    std::printf("\n%s: %d failed\n", failures ? "GUI CHECK FAILED" : "GUI CHECK PASSED", failures);
    return failures ? 1 : 0;
}
