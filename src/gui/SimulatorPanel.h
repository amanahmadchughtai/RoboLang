// The Simulator tab.
//   GridView.cpp        draws the grid, the path and the robot
//   SimulatorPanel.cpp  Run, Step, Reset and the speed
#pragma once
#include "../core/Simulator.h"

#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSlider>
#include <QTimer>
#include <QWidget>

#include <functional>

class GridView : public QWidget {
public:
    GridView();

    void setSteps(const std::vector<robolang::Step>& steps);

    // `finished` steps are done. `progress` (0 to 1) is how much of the next one is done.
    void setProgress(std::size_t finished, double progress);

protected:
    void paintEvent(QPaintEvent* event) override;  // Qt calls this to draw the widget

private:
    // Where the robot is and where it looks (0 = north, 90 = east).
    struct Pose {
        double x = 0;
        double y = 0;
        double angle = 0;
    };
    Pose poseAfter(std::size_t count) const;
    Pose currentPose() const;

    void findScale();
    QPointF toScreen(double x, double y) const;  // grid position -> pixels
    void drawGrid(QPainter& painter);
    void drawPath(QPainter& painter, const QPen& pen);
    void drawRobot(QPainter& painter);
    void drawPosition(QPainter& painter);

    std::vector<robolang::Step> steps_;
    std::size_t finished_ = 0;
    double progress_ = 0;

    double cell_ = 1;  // pixels for one cell
    double centreX_ = 0;
    double centreY_ = 0;
};

class SimulatorPanel : public QWidget {
public:
    SimulatorPanel();

    void load(const robolang::Simulation& simulation);  // ready to run
    void unload(const QString& reason);                 // nothing to run
    void run();

    // Called with the line the robot is doing, or 0 when it is not running.
    std::function<void(int)> onLineChanged;

private:
    void rewind();      // back to the start
    void pause();
    void singleStep();
    void tick();        // called many times per second while running
    void finishStep();
    void updateView();
    double stepDuration() const;  // milliseconds at normal speed

    robolang::Simulation simulation_;
    bool loaded_ = false;
    bool running_ = false;
    std::size_t index_ = 0;  // the step we are at
    double elapsed_ = 0;     // time spent on this step
    QTimer timer_;

    GridView* grid_;
    QPlainTextEdit* log_;
    QLabel* speedText_;
    QPushButton* runButton_;
    QPushButton* stepButton_;
    QPushButton* resetButton_;
    QSlider* speed_;
};
