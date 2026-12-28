// What the buttons of the main window do.
#include "MainWindow.h"
#include "Theme.h"

#include <QCloseEvent>
#include <QCoreApplication>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QSaveFile>

using namespace robolang;

static const char* kFileTypes = "RoboLang programs (*.robo);;All files (*)";
static const char* kFirstProgram =
    "START\n"
    "INT steps = 5;\n"
    "MOVE FORWARD steps;\n"
    "TURN RIGHT;\n"
    "WAIT 2;\n"
    "PRINT \"Robot instructions accepted\";\n"
    "STOP\n";

MainWindow::MainWindow() {
    createWidgets();
    createLayout();
    connectWidgets();
    createMenus();
    resize(1240, 800);
    editor_->setPlainText(kFirstProgram);
    setFile("");
    clearResults("Press Compile (F5) to check the program.");
}

// ---------- Compiling ----------

// Runs when the user presses Compile. The window and the compiler meet here.
void MainWindow::compileSource() {
    compiledText_ = editor_->toPlainText();
    hasResults_ = true;
    CompileResult result = compile(compiledText_.toStdString());

    showTokens(result);
    showTree(result);
    showSymbols(result);
    showDiagnostics(result);
    diagnostics_->resizeColumnToContents(0);
    showPhase(lexicalStatus_, "Lexical", result.lexical);
    showPhase(syntaxStatus_, "Syntax", result.syntax);
    showPhase(semanticStatus_, "Semantic", result.semantic);

    int errors = result.diagnostics.errorCount();
    int warnings = result.diagnostics.warningCount();
    QString counts = QString(" (%1 %2, %3 %4)")
                         .arg(errors).arg(errors == 1 ? "error" : "errors")
                         .arg(warnings).arg(warnings == 1 ? "warning" : "warnings");
    if (result.valid()) {
        summary_->setText("<b>Valid program</b>" + counts);
        simulator_->load(simulate(result));
        tabs_->setCurrentWidget(simulator_);
    } else {
        summary_->setText("<b>Compilation errors</b>" + counts);
        simulator_->unload("The simulator does not run while the program has errors.");
    }
}

// Removes all results from the window.
void MainWindow::clearResults(const QString& message) {
    hasResults_ = false;
    CompileResult empty;
    showTokens(empty);
    showTree(empty);
    showSymbols(empty);
    showDiagnostics(empty);
    showPhase(lexicalStatus_, "Lexical", empty.lexical);
    showPhase(syntaxStatus_, "Syntax", empty.syntax);
    showPhase(semanticStatus_, "Semantic", empty.semantic);
    simulator_->unload("Compile a valid program to use the simulator.");
    summary_->setText(message);
}

// ---------- Showing the results ----------

static void addRow(QTableWidget* table, const QStringList& cells) {
    int row = table->rowCount();
    table->insertRow(row);
    for (int i = 0; i < cells.size(); i++) {
        auto* item = new QTableWidgetItem(cells[i]);
        item->setToolTip(cells[i].toHtmlEscaped());  // shows long text on the mouse
        table->setItem(row, i, item);
    }
}

// Adds a node and then all nodes below it.
static void addNode(QTreeWidgetItem* parent, const TreeNode& node) {
    auto* item = new QTreeWidgetItem(parent);
    item->setText(0, QString::fromStdString(node.label));
    item->setText(1, QString::number(node.line));
    item->setData(0, Qt::UserRole, node.line);  // used when the user clicks the node
    item->setData(0, Qt::UserRole + 1, node.column);
    for (const TreeNode& child : node.children) addNode(item, child);
}

void MainWindow::showTokens(const CompileResult& result) {
    tokens_->setRowCount(0);
    for (const Token& t : result.tokens) {
        addRow(tokens_, {QString::number(t.line), QString::number(t.column), tokenName(t.type),
                         tokenCategory(t.type), QString::fromStdString(t.lexeme)});
    }
}

void MainWindow::showTree(const CompileResult& result) {
    tree_->clear();
    if (result.syntax != PhaseStatus::Passed) return;
    addNode(tree_->invisibleRootItem(), buildTree(result.program));
    tree_->expandAll();
}

void MainWindow::showSymbols(const CompileResult& result) {
    symbols_->setRowCount(0);
    for (const Symbol& s : result.symbols.symbols()) {
        QString scope = "Program";
        if (s.scope > 0) scope = "IF level " + QString::number(s.scope);
        QString value = "unknown";
        if (s.value.known) value = QString::number(s.value.value);
        addRow(symbols_, {QString::fromStdString(s.name), QString::fromStdString(s.type), scope,
                          QString::number(s.line), value, s.used ? "yes" : "no"});
    }
}

void MainWindow::showDiagnostics(const CompileResult& result) {
    diagnostics_->setRowCount(0);
    for (const Diagnostic& d : result.diagnostics.items()) {
        QString kind = QString(toString(d.phase)) + " " + toString(d.severity);
        addRow(diagnostics_, {kind, QString::fromStdString(d.code), QString::number(d.line),
                              QString::number(d.column), QString::fromStdString(d.message)});
        bool isError = (d.severity == Severity::Error);
        QColor colour(isError ? theme::kError : theme::kWarning);
        diagnostics_->item(diagnostics_->rowCount() - 1, 0)->setForeground(colour);
    }
    editor_->showDiagnostics(result.diagnostics.items());
}

// Green for passed, red for failed, grey for not run.
void MainWindow::showPhase(QLabel* label, const QString& name, PhaseStatus status) {
    QString text = theme::kMuted;
    QString back = "#e2e8f0";
    if (status == PhaseStatus::Passed) {
        text = theme::kSuccess;
        back = "#dcf5e4";
    }
    if (status == PhaseStatus::Failed) {
        text = theme::kError;
        back = "#fde4e4";
    }
    label->setText(name + ": " + toString(status));
    label->setStyleSheet("color: " + text + "; background: " + back +
                         "; font-weight: bold; border-radius: 13px; padding: 5px 14px;");
}

// Moves the cursor to the line and column written in a table row.
void MainWindow::goToRow(QTableWidget* table, int row, int lineCell, int columnCell) {
    editor_->goTo(table->item(row, lineCell)->text().toInt(),
                  table->item(row, columnCell)->text().toInt());
}

void MainWindow::showAbout() {
    QMessageBox::about(this, "About RoboLang",
                       "<h3>RoboLang Compiler 1.0</h3>"
                       "<p>Robotic Instruction Language Compiler<br>"
                       "Compiler Construction Project (C++)</p>"
                       "<p>Alishba Abrar (B-29811)<br>Aman Ahmad (B-29859)</p>"
                       "<p>University of South Asia</p>");
}

// ---------- Files ----------

QString MainWindow::samplesFolder() {
    return QCoreApplication::applicationDirPath() + "/samples";
}

// Remembers the file and shows its name in the title.
void MainWindow::setFile(const QString& path) {
    path_ = path;
    QString name = path.isEmpty() ? "untitled.robo" : QFileInfo(path).fileName();
    setWindowTitle(name + "[*] - RoboLang Compiler");  // [*] becomes * after a change
    editor_->document()->setModified(false);
    setWindowModified(false);
}

void MainWindow::newFile() {
    if (!mayDiscardChanges()) return;
    editor_->setPlainText("START\n\nSTOP\n");
    setFile("");
    clearResults("New program.");
}

void MainWindow::openFile() {
    if (!mayDiscardChanges()) return;
    QString folder = path_.isEmpty() ? samplesFolder() : QFileInfo(path_).absolutePath();
    QString path = QFileDialog::getOpenFileName(this, "Open program", folder, kFileTypes);
    if (!path.isEmpty()) loadFile(path);
}

void MainWindow::loadFile(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Open program", "Cannot open the file:\n" + file.errorString());
        return;
    }
    editor_->setPlainText(QString::fromUtf8(file.readAll()));
    setFile(path);
    clearResults("Press Compile (F5) to check the program.");
}

// Returns true when the file was saved.
bool MainWindow::save() {
    if (path_.isEmpty()) return saveAs();
    return writeFile(path_);
}

bool MainWindow::saveAs() {
    QString start = path_.isEmpty() ? "program.robo" : path_;
    QString path = QFileDialog::getSaveFileName(this, "Save program", start, kFileTypes);
    if (path.isEmpty()) return false;  // the user pressed Cancel

    if (QFileInfo(path).suffix().isEmpty()) {
        path += ".robo";
        // The name is different now, so ask again before replacing a file.
        if (QFileInfo::exists(path)) {
            QString question = QFileInfo(path).fileName() +
                               " already exists. Do you want to replace it?";
            auto answer = QMessageBox::question(this, "Save program", question);
            if (answer != QMessageBox::Yes) return false;
        }
    }
    return writeFile(path);
}

// QSaveFile keeps the old file safe until commit() has worked.
bool MainWindow::writeFile(const QString& path) {
    QSaveFile file(path);
    QByteArray text = editor_->toPlainText().toUtf8();
    bool saved = file.open(QIODevice::WriteOnly | QIODevice::Text) &&
                 file.write(text) == text.size() && file.commit();
    if (saved) setFile(path);
    else QMessageBox::warning(this, "Save program", "Cannot save the file:\n" + file.errorString());
    return saved;
}

// Returns true when it is fine to close or replace the program.
bool MainWindow::mayDiscardChanges() {
    if (!editor_->document()->isModified()) return true;
    auto answer = QMessageBox::question(
        this, "Unsaved changes", "Do you want to save the changes to this program?",
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
    if (answer == QMessageBox::Save) return save();
    return answer == QMessageBox::Discard;
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (mayDiscardChanges()) event->accept();
    else event->ignore();
}
