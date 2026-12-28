// Draws the grid, the path and the robot.
#include "SimulatorPanel.h"
#include "Theme.h"

#include <QPainter>

#include <algorithm>
#include <cmath>

using namespace robolang;

GridView::GridView() {
    setMinimumSize(260, 220);
}

void GridView::setSteps(const std::vector<Step>& steps) {
    steps_ = steps;
    setProgress(0, 0);
}

void GridView::setProgress(std::size_t finished, double progress) {
    finished_ = finished;
    progress_ = progress;
    update();  // asks Qt to draw again
}

void GridView::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);  // smooth lines
    painter.fillRect(rect(), QColor("#f8fafd"));

    findScale();
    drawGrid(painter);
    if (finished_ > 0 || progress_ > 0) {
        drawPath(painter, QPen(QColor("#dbe8ff"), 9, Qt::SolidLine, Qt::RoundCap));
        drawPath(painter, QPen(QColor(theme::kAccent), 3, Qt::SolidLine, Qt::RoundCap));
    }

    // The start is a small green circle.
    painter.setPen(QPen(QColor(theme::kSuccess), 2));
    painter.setBrush(QColor("#ffffff"));
    painter.drawEllipse(toScreen(0, 0), 6, 6);

    drawRobot(painter);
    drawPosition(painter);
}

// ---------- Where is the robot? ----------

GridView::Pose GridView::poseAfter(std::size_t count) const {
    Pose pose;
    if (count > 0) {
        const Step& step = steps_[count - 1];
        pose.x = static_cast<double>(step.x);
        pose.y = static_cast<double>(step.y);
        pose.angle = 90 * static_cast<int>(step.heading);
    }
    return pose;
}

// The robot is somewhere between the last step and the next step.
GridView::Pose GridView::currentPose() const {
    Pose pose = poseAfter(finished_);
    if (finished_ >= steps_.size()) return pose;

    Pose next = poseAfter(finished_ + 1);
    double turn = next.angle - pose.angle;
    if (turn > 180) turn -= 360;  // always turn the short way
    if (turn < -180) turn += 360;
    pose.x += (next.x - pose.x) * progress_;
    pose.y += (next.y - pose.y) * progress_;
    pose.angle += turn * progress_;
    return pose;
}

// ---------- Drawing ----------

// Chooses the size of a cell, so that the whole path can be seen.
void GridView::findScale() {
    double minX = -3, maxX = 3, minY = -3, maxY = 3;
    for (const Step& step : steps_) {
        minX = std::min(minX, static_cast<double>(step.x));
        maxX = std::max(maxX, static_cast<double>(step.x));
        minY = std::min(minY, static_cast<double>(step.y));
        maxY = std::max(maxY, static_cast<double>(step.y));
    }
    double fitWidth = width() / (maxX - minX + 4);
    double fitHeight = height() / (maxY - minY + 4);
    cell_ = std::min(48.0, std::min(fitWidth, fitHeight));
    centreX_ = (minX + maxX) / 2;
    centreY_ = (minY + maxY) / 2;
}

// On the screen y grows down, but on our grid it grows up (north).
QPointF GridView::toScreen(double x, double y) const {
    return QPointF(width() / 2.0 + (x - centreX_) * cell_,
                   height() / 2.0 - (y - centreY_) * cell_);
}

void GridView::drawGrid(QPainter& painter) {
    double spacing = 1;
    while (spacing * cell_ < 12) spacing *= 10;  // fewer lines for a very long path

    painter.setPen(QPen(QColor("#e3e9f2"), 1));
    double halfX = width() / 2.0 / cell_;
    double halfY = height() / 2.0 / cell_;
    double firstX = std::ceil((centreX_ - halfX) / spacing) * spacing;
    double firstY = std::ceil((centreY_ - halfY) / spacing) * spacing;
    for (double x = firstX; x <= centreX_ + halfX; x += spacing) {
        double pixel = toScreen(x, 0).x();
        painter.drawLine(QPointF(pixel, 0), QPointF(pixel, height()));
    }
    for (double y = firstY; y <= centreY_ + halfY; y += spacing) {
        double pixel = toScreen(0, y).y();
        painter.drawLine(QPointF(0, pixel), QPointF(width(), pixel));
    }
}

// Draws a line through all finished steps and on to the robot.
void GridView::drawPath(QPainter& painter, const QPen& pen) {
    painter.setPen(pen);
    QPointF from = toScreen(0, 0);
    for (std::size_t i = 0; i < finished_; i++) {
        Pose pose = poseAfter(i + 1);
        QPointF to = toScreen(pose.x, pose.y);
        if (steps_[i].kind == StepKind::Move) painter.drawLine(from, to);
        from = to;
    }
    Pose robot = currentPose();
    painter.drawLine(from, toScreen(robot.x, robot.y));
}

// The robot is a body with two wheels and a yellow arrow.
void GridView::drawRobot(QPainter& painter) {
    Pose pose = currentPose();
    double r = std::max(14.0, std::min(20.0, cell_ * 0.45));  // size of the robot

    painter.save();
    painter.translate(toScreen(pose.x, pose.y));
    painter.rotate(pose.angle);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#475569"));
    painter.drawRoundedRect(QRectF(-r * 1.2, -r * 0.6, r * 0.5, r * 1.2), 2, 2);
    painter.drawRoundedRect(QRectF(r * 0.7, -r * 0.6, r * 0.5, r * 1.2), 2, 2);

    painter.setPen(QPen(QColor("#ffffff"), 1.5));
    painter.setBrush(QColor(theme::kNavy));
    painter.drawRoundedRect(QRectF(-r * 0.9, -r, r * 1.8, r * 2), r * 0.5, r * 0.5);

    QPolygonF arrow;
    arrow << QPointF(0, -r * 0.7) << QPointF(r * 0.5, r * 0.4) << QPointF(-r * 0.5, r * 0.4);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#ffd166"));
    painter.drawPolygon(arrow);
    painter.restore();
}

// The white box with "Position (x, y)    Facing North".
void GridView::drawPosition(QPainter& painter) {
    long long x = 0;
    long long y = 0;
    Heading heading = Heading::North;
    if (finished_ > 0) {
        const Step& last = steps_[finished_ - 1];
        x = last.x;
        y = last.y;
        heading = last.heading;
    }
    QString text = QString("Position (%1, %2)    Facing %3").arg(x).arg(y).arg(toString(heading));

    QRectF box(10, 10, painter.fontMetrics().horizontalAdvance(text) + 24,
               painter.fontMetrics().height() + 10);
    painter.setPen(QPen(QColor(theme::kBorder), 1));
    painter.setBrush(QColor("#ffffff"));
    painter.drawRoundedRect(box, 6, 6);
    painter.setPen(QColor(theme::kText));
    painter.drawText(box, Qt::AlignCenter, text);
}
