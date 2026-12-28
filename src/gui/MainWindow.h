// The main window: editor, tables, errors and simulator.
//   MainWindowLayout.cpp  how the window looks
//   MainWindow.cpp        what the buttons do
#pragma once
#include "CodeEditor.h"
#include "SimulatorPanel.h"
#include "../core/Compiler.h"

#include <QKeySequence>
#include <QLabel>
#include <QMainWindow>
#include <QTableWidget>
#include <QTabWidget>
#include <QTreeWidget>

#include <functional>

class MainWindow : public QMainWindow {
public:
    MainWindow();

protected:
    void closeEvent(QCloseEvent* event) override;  // the user closes the window

private:
    // How the window looks
    void createWidgets();   // makes the parts
    void createLayout();    // puts them in their places
    void connectWidgets();  // says what happens on a click
    void createMenus();
    QAction* addCommand(QMenu* menu, const QString& text, const QKeySequence& key,
                        std::function<void()> work);

    // Files
    void newFile();
    void openFile();
    void loadFile(const QString& path);
    bool save();
    bool saveAs();
    bool writeFile(const QString& path);
    bool mayDiscardChanges();  // asks about work that is not saved
    void setFile(const QString& path);
    static QString samplesFolder();

    // Compiling
    void compileSource();
    void clearResults(const QString& message);
    void showTokens(const robolang::CompileResult& result);
    void showTree(const robolang::CompileResult& result);
    void showSymbols(const robolang::CompileResult& result);
    void showDiagnostics(const robolang::CompileResult& result);
    void showPhase(QLabel* label, const QString& name, robolang::PhaseStatus status);
    void goToRow(QTableWidget* table, int row, int lineCell, int columnCell);
    void showAbout();

    QString path_;             // the open file, empty for a new program
    QString compiledText_;     // the text that was compiled last
    bool hasResults_ = false;

    CodeEditor* editor_;
    QTabWidget* tabs_;
    QTableWidget* tokens_;
    QTreeWidget* tree_;
    QTableWidget* symbols_;
    QTableWidget* diagnostics_;
    SimulatorPanel* simulator_;
    QLabel* lexicalStatus_;
    QLabel* syntaxStatus_;
    QLabel* semanticStatus_;
    QLabel* summary_;
};
