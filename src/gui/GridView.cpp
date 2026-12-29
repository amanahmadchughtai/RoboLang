// Draws the 3D floor, the orange path and the robot.
#include "SimulatorPanel.h"
#include "Theme.h"

#include <QPainter>

#include <algorithm>
#include <cmath>

static const QColor BACK("#17181b");
static const QPolygonF TILE({{-0.46, -0.46}, {0.46, -0.46}, {0.46, 0.46}, {-0.46, 0.46}});
static const QPolygonF ARROW({{-0.2, -0.05}, {0, 0.15}, {0.2, -0.05}, {0.2, -0.17}, {0, 0.03}, {-0.2, -0.17}});

GridView::GridView() : robot_(theme::picture("robot.png")) {
    setMinimumSize(260, 220);
}

void GridView::setSteps(const vector<Step>& steps) {
    steps_ = steps;
    setProgress(0, 0);
}

void GridView::setProgress(size_t finished, double progress) {
    finished_ = finished;
    progress_ = progress;
    update();  // asks Qt to draw again
}

void GridView::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);  // smooth lines
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.fillRect(rect(), BACK);

    findScale();
    findPath();
    drawFloor(painter);
    if (tileSize_ > 1) drawLongPath(painter);
    drawRobot(painter);
    drawPosition(painter);
}

// ---------- Where is the robot? ----------

GridView::Pose GridView::poseAfter(size_t count) const {
    Pose pose;
    if (count > 0) {
        const Step& step = steps_[count - 1];
        pose.x = static_cast<double>(step.x);
        pose.y = static_cast<double>(step.y);
        pose.angle = 90 * step.heading;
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

// ---------- The 3D view ----------

// Chooses the size of a cell, so that the whole path can be seen.
void GridView::findScale() {
    double minX = -2, maxX = 2, minY = -2, maxY = 2;
    for (const Step& step : steps_) {
        minX = min(minX, static_cast<double>(step.x));
        maxX = max(maxX, static_cast<double>(step.x));
        minY = min(minY, static_cast<double>(step.y));
        maxY = max(maxY, static_cast<double>(step.y));
    }
    centreX_ = (minX + maxX) / 2;
    centreY_ = (minY + maxY) / 2;
    cell_ = min(width() * 0.32 / ((maxX - minX) / 2 + 1), height() * 0.41 / ((maxY - minY) / 2 + 1));
    tileSize_ = 1;
    while (tileSize_ * cell_ < 16) tileSize_ *= 10;  // bigger tiles for a very long path
}

double GridView::zoomAt(double y) const {
    return 1 / (1 + (y - centreY_) * cell_ / (height() * 1.2));
}

// North is far away: it is higher on the screen and smaller.
QPointF GridView::toScreen(double x, double y) const {
    double zoom = zoomAt(y) * cell_;
    return QPointF(width() / 2.0 + (x - centreX_) * zoom,
                   height() * 0.58 - (y - centreY_) * zoom * 0.6);
}

// Puts a flat shape on the floor. turn: 0 = north, 1 = east, 2 = south, 3 = west.
QPolygonF GridView::onFloor(double x, double y, int turn, const QPolygonF& shape) const {
    QPolygonF result;
    for (QPointF p : shape) {
        for (int i = 0; i < turn; i++) p = QPointF(p.y(), -p.x());  // a quarter turn to the right
        result << toScreen(x + p.x() * tileSize_, y + p.y() * tileSize_);
    }
    return result;
}

// ---------- Drawing ----------

// Finds every cell where the robot has been, and which way it went.
void GridView::findPath() {
    path_.clear();
    if (tileSize_ > 1) return;  // a very long path is drawn as a line
    Pose from;
    for (size_t i = 0; i < finished_ + 1; i++) {
        Pose to = i < finished_ ? poseAfter(i + 1) : currentPose();
        int x = static_cast<int>(round(from.x)), y = static_cast<int>(round(from.y));
        int endX = static_cast<int>(round(to.x)), endY = static_cast<int>(round(to.y));
        int way = endY > y ? 0 : endX > x ? 1 : endY < y ? 2 : 3;
        while (x != endX || y != endY) {
            path_[{x, y}] = way;
            x += (endX > x) - (endX < x);
            y += (endY > y) - (endY < y);
            path_[{x, y}] = way;
        }
        from = to;
    }
}

// Draws the tiles from far to near. Far tiles get darker.
void GridView::drawFloor(QPainter& painter) {
    static const QColor greys[] = {QColor("#33363c"), QColor("#2f3237"), QColor("#383b42")};
    double far = height() * 1.7, sideCells = width() * 1.2 / cell_;
    int firstX = static_cast<int>(floor((centreX_ - sideCells) / tileSize_));
    int lastX = static_cast<int>(ceil((centreX_ + sideCells) / tileSize_));
    int firstY = static_cast<int>(floor((centreY_ - height() * 0.5 / cell_) / tileSize_));
    int lastY = static_cast<int>(ceil((centreY_ + far / cell_) / tileSize_));

    painter.setPen(Qt::NoPen);
    for (int row = lastY; row >= firstY; row--) {
        double y = row * tileSize_;
        double light = 1 - (y - centreY_) * cell_ / far;  // 0 = far away, 1 = near
        for (int column = firstX; column <= lastX; column++) {
            double x = column * tileSize_;
            double middle = toScreen(x, y).x();
            double half = cell_ * tileSize_ * zoomAt(y);
            if (middle < -half || middle > width() + half) continue;  // not on the screen

            auto cell = path_.find({column, row});
            bool onPath = tileSize_ == 1 && cell != path_.end();
            QColor colour = onPath ? QColor("#dd5a22") : greys[abs(column * 7 + row * 13) % 3];
            painter.setOpacity(max(0.0, min(1.0, light)));

            // A darker side below the tile makes it look thick.
            QPolygonF top = onFloor(x, y, 0, TILE);
            painter.setBrush(colour.darker(170));
            painter.drawPolygon(top.translated(0, half * 0.09));
            painter.setBrush(colour);
            painter.drawPolygon(top);
            if (onPath && (column != 0 || row != 0)) {
                painter.setBrush(Qt::white);
                painter.drawPolygon(onFloor(x, y, cell->second, ARROW));
            }
        }
    }
    painter.setOpacity(1);

    // The start is a white ring.
    double size = max(6.0, cell_ * zoomAt(0) * 0.28);
    painter.setPen(QPen(Qt::white, max(2.0, size * 0.3)));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(toScreen(0, 0), size, size * 0.6);
}

void GridView::drawLongPath(QPainter& painter) {
    painter.setPen(QPen(QColor("#dd5a22"), 5, Qt::SolidLine, Qt::RoundCap));
    QPointF from = toScreen(0, 0);
    for (size_t i = 0; i < finished_ + 1; i++) {
        Pose pose = i < finished_ ? poseAfter(i + 1) : currentPose();
        QPointF to = toScreen(pose.x, pose.y);
        painter.drawLine(from, to);
        from = to;
    }
}

// robot.png has 24 pictures of the robot (6 in a row), each turned 15 degrees more.
void GridView::drawRobot(QPainter& painter) {
    Pose pose = currentPose();
    int number = (static_cast<int>(round(pose.angle / 15)) + 24) % 24;
    int size = robot_.width() / 6;
    QPointF feet = toScreen(pose.x, pose.y);
    double width = max(116.0, cell_ * zoomAt(pose.y) * 3.2);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 90));
    painter.drawEllipse(feet, width * 0.24, width * 0.15);  // shadow
    painter.drawPixmap(QRectF(feet.x() - width / 2, feet.y() - width * 0.759, width, width), robot_,
                       QRectF(number % 6 * size, number / 6 * size, size, size));
}

// The box with "Position (x, y)    Facing North".
void GridView::drawPosition(QPainter& painter) {
    long long x = 0, y = 0;
    int heading = 0;
    if (finished_ > 0) {
        const Step& last = steps_[finished_ - 1];
        x = last.x;
        y = last.y;
        heading = last.heading;
    }
    QString text = QString("Position (%1, %2)    Facing %3")
                       .arg(x).arg(y).arg(QString::fromStdString(headingName(heading)));
    QRectF box(10, 10, painter.fontMetrics().horizontalAdvance(text) + 24,
               painter.fontMetrics().height() + 10);
    painter.setPen(QPen(QColor(theme::kBorder), 1));
    painter.setBrush(QColor("#26282d"));
    painter.drawRoundedRect(box, 6, 6);
    painter.setPen(QColor(theme::kText));
    painter.drawText(box, Qt::AlignCenter, text);
}
