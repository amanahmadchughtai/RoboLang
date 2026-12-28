// The Simulator tab: Run, Step, Reset and the speed.
#include "SimulatorPanel.h"
#include "Theme.h"

#include <QHBoxLayout>
#include <QSplitter>
#include <QVBoxLayout>

#include <algorithm>

using namespace robolang;

static const int kFrame = 16;  // draw again every 16 milliseconds

SimulatorPanel::SimulatorPanel() {
    grid_ = new GridView;
    log_ = new QPlainTextEdit;
    log_->setReadOnly(true);
    log_->setMaximumBlockCount(5000);

    runButton_ = new QPushButton("Run");
    runButton_->setObjectName("runButton");  // Theme.cpp makes it blue
    stepButton_ = new QPushButton(theme::icon(theme::Icon::Step, theme::kMuted), "Step");
    stepButton_->setToolTip("Run one instruction");
    resetButton_ = new QPushButton(theme::icon(theme::Icon::Reset, theme::kMuted), "Reset");
    resetButton_->setToolTip("Return to the start");

    speed_ = new QSlider(Qt::Horizontal);
    speed_->setRange(1, 10);
    speed_->setMinimumHeight(24);
    speed_->setToolTip("Simulation speed");
    speedText_ = new QLabel;
    speedText_->setMinimumWidth(42);

    // The buttons are in one row. The grid and the log are below them.
    auto* buttons = new QHBoxLayout;
    buttons->addWidget(runButton_);
    buttons->addWidget(stepButton_);
    buttons->addWidget(resetButton_);
    buttons->addSpacing(16);
    buttons->addWidget(new QLabel("Speed"));
    buttons->addWidget(speed_, 1);
    buttons->addWidget(speedText_);
    auto* splitter = new QSplitter(Qt::Vertical);
    splitter->addWidget(grid_);
    splitter->addWidget(log_);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 1);
    auto* layout = new QVBoxLayout(this);
    layout->addLayout(buttons);
    layout->addWidget(splitter, 1);

    connect(runButton_, &QPushButton::clicked, this, [this] {
        if (running_) pause();
        else run();
    });
    connect(stepButton_, &QPushButton::clicked, this, [this] { singleStep(); });
    connect(resetButton_, &QPushButton::clicked, this, [this] { rewind(); });
    connect(&timer_, &QTimer::timeout, this, [this] { tick(); });
    connect(speed_, &QSlider::valueChanged, this, [this](int value) {
        speedText_->setText(QString::number(value / 4.0, 'f', 2) + "x");
    });
    speed_->setValue(4);  // 4 is normal speed: 1.00x
    unload("Compile a valid program to use the simulator.");
}

void SimulatorPanel::load(const Simulation& simulation) {
    simulation_ = simulation;
    loaded_ = true;
    grid_->setSteps(simulation_.steps);
    rewind();
}

void SimulatorPanel::unload(const QString& reason) {
    simulation_ = Simulation();
    loaded_ = false;
    grid_->setSteps({});
    rewind();
    log_->setPlainText(reason);
}

// ---------- Buttons ----------

void SimulatorPanel::rewind() {
    timer_.stop();
    running_ = false;
    index_ = 0;
    elapsed_ = 0;
    grid_->setProgress(0, 0);
    log_->clear();
    if (loaded_) log_->appendPlainText("Ready. The robot starts at (0, 0) facing North.");
    updateView();
}

void SimulatorPanel::run() {
    if (!loaded_) return;
    if (index_ >= simulation_.steps.size()) rewind();
    if (simulation_.steps.empty()) {
        finishStep();
        return;
    }
    running_ = true;
    timer_.start(kFrame);
    updateView();
}

void SimulatorPanel::pause() {
    timer_.stop();
    running_ = false;
    updateView();
}

void SimulatorPanel::singleStep() {
    if (!loaded_) return;
    pause();
    if (index_ >= simulation_.steps.size()) rewind();
    finishStep();
}

// ---------- Animation ----------

double SimulatorPanel::stepDuration() const {
    const Step& step = simulation_.steps[index_];
    switch (step.kind) {
        case StepKind::Move:  return std::min(6000.0, 400.0 * step.amount);
        case StepKind::Turn:  return 700;
        case StepKind::Wait:  return std::min(6000.0, 1000.0 * step.amount);
        case StepKind::Print: return 400;
    }
    return 0;
}

// Moves the robot a little bit.
void SimulatorPanel::tick() {
    elapsed_ += kFrame * speed_->value() / 4.0;
    if (elapsed_ >= stepDuration()) finishStep();
    else grid_->setProgress(index_, elapsed_ / stepDuration());
}

// Ends this step, writes it in the log and goes to the next one.
void SimulatorPanel::finishStep() {
    elapsed_ = 0;
    if (index_ < simulation_.steps.size()) {
        const Step& step = simulation_.steps[index_];
        QString text = "Line " + QString::number(step.line) + ": ";
        if (step.kind == StepKind::Print) text += "Output: ";
        log_->appendPlainText(text + QString::fromStdString(step.text));
        index_++;
    }
    grid_->setProgress(index_, 0);

    // Was this the last step?
    if (index_ >= simulation_.steps.size()) {
        timer_.stop();
        running_ = false;
        for (const Diagnostic& d : simulation_.diagnostics.items()) {
            QString message = QString::fromStdString(format(d)).toHtmlEscaped();
            log_->appendHtml(QString("<span style=\"color:") + theme::kError + "\">" + message +
                             "</span>");
        }
        if (simulation_.completed) {
            log_->appendPlainText(QString("Finished. Distance: %1 cells, waiting: %2 s.")
                                      .arg(simulation_.distance)
                                      .arg(simulation_.waited));
        }
    }
    updateView();
}

// Updates the buttons and tells the editor which line is running.
void SimulatorPanel::updateView() {
    runButton_->setText(running_ ? "Pause" : "Run");
    runButton_->setIcon(theme::icon(running_ ? theme::Icon::Pause : theme::Icon::Run, "#ffffff"));
    runButton_->setEnabled(loaded_);
    stepButton_->setEnabled(loaded_);
    resetButton_->setEnabled(loaded_);

    bool started = running_ || index_ > 0 || elapsed_ > 0;
    bool finished = index_ >= simulation_.steps.size();
    int line = 0;
    if (started && !finished) line = simulation_.steps[index_].line;
    if (onLineChanged) onLineChanged(line);
}
