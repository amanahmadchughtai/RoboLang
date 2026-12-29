// How the main window looks: tables, tabs, menus and buttons.
#include "MainWindow.h"
#include "Theme.h"

#include <QAction>
#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMenu>
#include <QMenuBar>
#include <QSplitter>
#include <QToolBar>
#include <QVBoxLayout>

static QTableWidget* makeTable(const QStringList& headers) {
    auto* table = new QTableWidget(0, static_cast<int>(headers.size()));
    table->setHorizontalHeaderLabels(headers);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    table->horizontalHeader()->setHighlightSections(false);
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(28);
    table->setShowGrid(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);  // the user cannot type here
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setAlternatingRowColors(true);
    return table;
}

// Step 1: make all parts of the window.
void MainWindow::createWidgets() {
    editor_ = new CodeEditor;
    simulator_ = new SimulatorPanel;
    symbols_ = makeTable({"Name", "Type", "Scope", "Line", "Known value", "Used"});
    diagnostics_ = makeTable({"Kind", "Code", "Line", "Column", "Message"});
    tokens_ = makeTable({"Line", "Column", "Type", "Category", "Lexeme"});
    tokens_->setColumnWidth(0, 70);
    tokens_->setColumnWidth(1, 80);
    tokens_->setColumnWidth(2, 150);
    tokens_->setColumnWidth(3, 130);

    tree_ = new QTreeWidget;
    tree_->setHeaderLabels({"Syntax tree", "Line"});
    tree_->setColumnWidth(0, 380);
    tree_->setIndentation(18);

    tabs_ = new QTabWidget;
    tabs_->addTab(tokens_, "1. Tokens");
    tabs_->addTab(tree_, "2. Syntax Tree");
    tabs_->addTab(symbols_, "3. Symbol Table");
    tabs_->addTab(simulator_, "Simulator");

    lexicalStatus_ = new QLabel;
    syntaxStatus_ = new QLabel;
    semanticStatus_ = new QLabel;
    summary_ = new QLabel;
}

// Step 2: put the parts in their places.
void MainWindow::createLayout() {
    // Left: a title above the editor.
    auto* title = new QLabel("SOURCE PROGRAM");
    title->setObjectName("caption");
    auto* left = new QWidget;
    auto* leftLayout = new QVBoxLayout(left);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->addWidget(title);
    leftLayout->addWidget(editor_, 1);

    // Top: the editor next to the tabs. The user can move the line between them.
    auto* top = new QSplitter(Qt::Horizontal);
    top->setHandleWidth(10);
    top->setChildrenCollapsible(false);
    top->addWidget(left);
    top->addWidget(tabs_);
    top->setSizes({560, 680});

    // Bottom: the three phases above the table of errors.
    auto* phases = new QHBoxLayout;
    phases->addWidget(lexicalStatus_);
    phases->addWidget(syntaxStatus_);
    phases->addWidget(semanticStatus_);
    phases->addSpacing(12);
    phases->addWidget(summary_, 1);
    auto* bottom = new QWidget;
    auto* bottomLayout = new QVBoxLayout(bottom);
    bottomLayout->setContentsMargins(0, 4, 0, 0);
    bottomLayout->setSpacing(8);
    bottomLayout->addLayout(phases);
    bottomLayout->addWidget(diagnostics_);

    // The whole window: top above bottom.
    auto* all = new QSplitter(Qt::Vertical);
    all->setHandleWidth(8);
    all->setChildrenCollapsible(false);
    all->addWidget(top);
    all->addWidget(bottom);
    all->setSizes({580, 200});
    auto* centre = new QWidget;
    auto* centreLayout = new QVBoxLayout(centre);
    centreLayout->setContentsMargins(14, 12, 14, 14);
    centreLayout->addWidget(all);
    setCentralWidget(centre);
}

// Step 3: say what happens on a click or a change.
// connect(part, what happened, this, what to do)
void MainWindow::connectWidgets() {
    // A click on an error, a token or a tree node moves the cursor in the editor.
    connect(diagnostics_, &QTableWidget::cellClicked, this,
            [this](int row, int) { goToRow(diagnostics_, row, 2, 3); });
    connect(tokens_, &QTableWidget::cellClicked, this,
            [this](int row, int) { goToRow(tokens_, row, 0, 1); });
    connect(tree_, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem* item, int) {
        editor_->goTo(item->data(0, Qt::UserRole).toInt(),
                      item->data(0, Qt::UserRole + 1).toInt());
    });

    // The editor marks the line that the robot is doing now.
    simulator_->onLineChanged = [this](int line) { editor_->showExecutingLine(line); };

    // Old results are removed when the text changes.
    connect(editor_, &QPlainTextEdit::textChanged, this, [this] {
        if (hasResults_ && editor_->toPlainText() != compiledText_) {
            clearResults("The source has changed. Compile again.");
        }
    });
    connect(editor_->document(), &QTextDocument::modificationChanged, this,
            [this](bool modified) { setWindowModified(modified); });
}

// Adds one line to a menu. `work` runs when the user clicks it.
QAction* MainWindow::addCommand(QMenu* menu, const QString& text, const QKeySequence& key,
                                function<void()> work) {
    auto* action = new QAction(text, this);
    action->setShortcut(key);
    menu->addAction(action);
    connect(action, &QAction::triggered, this, [work] { work(); });
    return action;
}

// Step 4: the menus and the buttons at the top.
void MainWindow::createMenus() {
    QMenu* file = menuBar()->addMenu("&File");
    auto* newAction = addCommand(file, "New", QKeySequence::New, [this] { newFile(); });
    auto* openAction = addCommand(file, "Open...", QKeySequence::Open, [this] { openFile(); });
    auto* saveAction = addCommand(file, "Save", QKeySequence::Save, [this] { save(); });
    addCommand(file, "Save As...", QKeySequence("Ctrl+Shift+S"), [this] { saveAs(); });
    file->addSeparator();
    addCommand(file, "Exit", QKeySequence("Ctrl+Q"), [this] { close(); });

    QMenu* build = menuBar()->addMenu("&Build");
    auto* compileAction = addCommand(build, "Compile", QKeySequence("F5"),
                                     [this] { compileSource(); });
    auto* runAction = addCommand(build, "Compile and Simulate", QKeySequence("F6"), [this] {
        compileSource();
        simulator_->run();  // does nothing when the program has errors
    });

    // One menu line for every program in the samples folder.
    QMenu* examples = menuBar()->addMenu("&Examples");
    QDir folder(samplesFolder());
    for (const QFileInfo& info : folder.entryInfoList({"*.robo"}, QDir::Files, QDir::Name)) {
        QString path = info.absoluteFilePath();
        addCommand(examples, info.completeBaseName(), QKeySequence(),
                   [this, path] { openExample(path); });
    }
    examples->setEnabled(!examples->isEmpty());

    QMenu* help = menuBar()->addMenu("&Help");
    addCommand(help, "About RoboLang", QKeySequence(), [this] { showAbout(); });

    newAction->setIcon(theme::icon(theme::Icon::New, "#f4f5f8"));
    openAction->setIcon(theme::icon(theme::Icon::Open, "#f4f5f8"));
    saveAction->setIcon(theme::icon(theme::Icon::Save, "#f4f5f8"));
    compileAction->setIcon(theme::icon(theme::Icon::Compile, "#17181b"));
    runAction->setIcon(theme::icon(theme::Icon::Run, "#ffffff"));
    compileAction->setToolTip("Check the program (F5)");
    runAction->setToolTip("Check the program and run the robot (F6)");

    auto* logo = new QLabel;
    logo->setPixmap(theme::picture("logo.png").scaled(
        46, 46, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    auto* brand = new QLabel("RoboLang");
    brand->setObjectName("brand");

    QToolBar* bar = addToolBar("Main");
    bar->setMovable(false);
    bar->setContextMenuPolicy(Qt::PreventContextMenu);
    bar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    bar->setIconSize(QSize(18, 18));
    bar->addWidget(logo);
    bar->addWidget(brand);
    bar->addSeparator();
    bar->addActions({newAction, openAction, saveAction});
    bar->addSeparator();

    // Three easy programs for the presentation.
    const QStringList demos[] = {{"Demo 1", "demo1_walk"}, {"Demo 2", "demo2_stairs"}, {"Demo 3", "demo3_battery"}};
    for (const QStringList& demo : demos) {
        QAction* action = bar->addAction(demo[0]);
        action->setToolTip("Open " + demo[1] + ".robo");
        connect(action, &QAction::triggered, this,
                [this, demo] { openExample(samplesFolder() + "/" + demo[1] + ".robo"); });
    }
    bar->addSeparator();
    bar->addActions({compileAction, runAction});
    for (QAction* action : bar->actions()) action->setIconVisibleInMenu(false);

    // Theme.cpp gives these two buttons their colours.
    bar->widgetForAction(compileAction)->setObjectName("compileButton");
    bar->widgetForAction(runAction)->setObjectName("simulateButton");
}
