#include <QApplication>
#include <QColor>
#include <QFont>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QTimer>
#include <QWheelEvent>
#include <QWidget>

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <utility>
#include <vector>

// Interactive, animated 2D view of the points and the enclosing circle.
// (Point, Circle and CircleStep are expected to be defined by the including file.)

class PlaneWidget : public QWidget {
public:
    PlaneWidget(std::vector<Point> pointsInProcessingOrder,
                std::vector<CircleStep> steps, const Circle& finalCircle,
                std::function<std::vector<Point>()> pointGenerator = nullptr,
                QWidget* parent = nullptr)
        : QWidget(parent),
          points_(std::move(pointsInProcessingOrder)),
          steps_(std::move(steps)),
          finalCircle_(finalCircle),
          pointGenerator_(std::move(pointGenerator)) {
        setWindowTitle("Smallest enclosing circle");
        setMinimumSize(400, 400);
        setFocusPolicy(Qt::StrongFocus);
        setCursor(Qt::OpenHandCursor);

        timer_ = new QTimer(this);
        timer_->setInterval(animationIntervalMs);
        connect(timer_, &QTimer::timeout, this, [this] { advanceFrame(); });
        timer_->start();
    }

protected:
    void resizeEvent(QResizeEvent* event) override {
        QWidget::resizeEvent(event);
        if (!fitted_ && width() > 0 && height() > 0) {
            resetView();
            fitted_ = true;
        }
    }

    void wheelEvent(QWheelEvent* event) override {
        const double factor = std::pow(1.0015, event->angleDelta().y());
        zoomAt(event->position(), factor);
        event->accept();
    }

    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton) {
            dragging_ = true;
            lastMousePos_ = event->position();
            setCursor(Qt::ClosedHandCursor);
            event->accept();
        }
    }

    void mouseMoveEvent(QMouseEvent* event) override {
        if (!dragging_) return;
        const QPointF delta = event->position() - lastMousePos_;
        lastMousePos_ = event->position();
        centerX_ -= delta.x() / scale_;
        centerY_ += delta.y() / scale_;  // screen y grows downward
        update();
    }

    void mouseReleaseEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton) {
            dragging_ = false;
            setCursor(Qt::OpenHandCursor);
        }
    }

    void mouseDoubleClickEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton) resetView();
    }

    void keyPressEvent(QKeyEvent* event) override {
        switch (event->key()) {
            case Qt::Key_Space:
                togglePlayback();
                break;
            case Qt::Key_Left:
                stepFrame(-1);
                break;
            case Qt::Key_Right:
                stepFrame(1);
                break;
            case Qt::Key_R:
                restartAnimation();
                break;
            case Qt::Key_N:
                regeneratePoints();
                break;
            case Qt::Key_Home:
                resetView();
                break;
            default:
                QWidget::keyPressEvent(event);
                break;
        }
    }

    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.fillRect(rect(), QColor(250, 250, 252));

        const CircleStep* step =
            steps_.empty() ? nullptr : &steps_[static_cast<std::size_t>(currentFrame_)];
        const Circle circle = step != nullptr ? step->circle : finalCircle_;
        const std::size_t processedCount =
            step != nullptr ? step->processedCount : points_.size();

        drawGrid(painter);
        drawCircle(painter, circle);
        drawPoints(painter, processedCount);
        drawLegend(painter, step);
    }

private:
    static constexpr int animationIntervalMs = 400;

    void advanceFrame() {
        if (currentFrame_ + 1 < static_cast<int>(steps_.size())) {
            ++currentFrame_;
            update();
        } else {
            timer_->stop();
        }
    }

    void togglePlayback() {
        if (steps_.size() < 2) return;
        if (timer_->isActive()) {
            timer_->stop();
        } else {
            // Restart from the beginning if the animation had finished.
            if (currentFrame_ + 1 >= static_cast<int>(steps_.size())) {
                currentFrame_ = 0;
            }
            timer_->start();
        }
        update();
    }

    void stepFrame(int delta) {
        if (steps_.empty()) return;
        timer_->stop();
        const int last = static_cast<int>(steps_.size()) - 1;
        currentFrame_ = std::clamp(currentFrame_ + delta, 0, last);
        update();
    }

    void restartAnimation() {
        currentFrame_ = 0;
        if (steps_.size() > 1) timer_->start();
        update();
    }

    void regeneratePoints() {
        if (!pointGenerator_) return;
        const std::vector<Point> newPoints = pointGenerator_();
        if (newPoints.empty()) return;

        steps_.clear();
        finalCircle_ = {{0.0, 0.0}, 0.0};
        smallestEnclosingCircle(newPoints, finalCircle_, &points_, &steps_);

        currentFrame_ = 0;
        resetView();
        if (steps_.size() > 1) {
            timer_->start();
        } else {
            timer_->stop();
        }
        update();
    }

    double toScreenX(double x) const {
        return width() / 2.0 + (x - centerX_) * scale_;
    }
    double toScreenY(double y) const {
        return height() / 2.0 - (y - centerY_) * scale_;
    }
    double toWorldX(double sx) const {
        return centerX_ + (sx - width() / 2.0) / scale_;
    }
    double toWorldY(double sy) const {
        return centerY_ - (sy - height() / 2.0) / scale_;
    }

    void zoomAt(const QPointF& pos, double factor) {
        const double worldX = toWorldX(pos.x());
        const double worldY = toWorldY(pos.y());
        const double newScale = std::clamp(scale_ * factor, 1e-6, 1e9);
        if (newScale == scale_) return;
        scale_ = newScale;
        // Keep the world point under the cursor fixed.
        centerX_ = worldX - (pos.x() - width() / 2.0) / scale_;
        centerY_ = worldY + (pos.y() - height() / 2.0) / scale_;
        update();
    }

    void resetView() {
        double minX = std::numeric_limits<double>::infinity();
        double maxX = -std::numeric_limits<double>::infinity();
        double minY = std::numeric_limits<double>::infinity();
        double maxY = -std::numeric_limits<double>::infinity();
        for (const Point& p : points_) {
            minX = std::min(minX, p.x);
            maxX = std::max(maxX, p.x);
            minY = std::min(minY, p.y);
            maxY = std::max(maxY, p.y);
        }
        minX = std::min(minX, finalCircle_.center.x - finalCircle_.radius);
        maxX = std::max(maxX, finalCircle_.center.x + finalCircle_.radius);
        minY = std::min(minY, finalCircle_.center.y - finalCircle_.radius);
        maxY = std::max(maxY, finalCircle_.center.y + finalCircle_.radius);
        if (!std::isfinite(minX)) {
            minX = minY = -10.0;
            maxX = maxY = 10.0;
        }
        // Give a single point / zero-size bounding box some extent.
        if (maxX - minX < 1e-6) { minX -= 1.0; maxX += 1.0; }
        if (maxY - minY < 1e-6) { minY -= 1.0; maxY += 1.0; }

        centerX_ = (minX + maxX) / 2.0;
        centerY_ = (minY + maxY) / 2.0;
        const double margin = 1.2;  // 10% breathing room on every side
        const double scaleX = width() / ((maxX - minX) * margin);
        const double scaleY = height() / ((maxY - minY) * margin);
        scale_ = std::max(1e-6, std::min(scaleX, scaleY));
        update();
    }

    static double niceStep(double target) {
        const double base = std::pow(10.0, std::floor(std::log10(target)));
        const double fraction = target / base;
        const double nice = fraction <= 1.0 ? 1.0
                          : fraction <= 2.0 ? 2.0
                          : fraction <= 5.0 ? 5.0
                                            : 10.0;
        return nice * base;
    }

    void drawGrid(QPainter& painter) {
        // Aim for grid lines ~70 px apart.
        const double step = niceStep(70.0 / scale_);
        const double worldLeft = toWorldX(0.0);
        const double worldRight = toWorldX(width());
        const double worldTop = toWorldY(0.0);
        const double worldBottom = toWorldY(height());

        const QPen gridPen(QColor(228, 231, 238), 1.0);
        const QPen axisPen(QColor(125, 130, 145), 1.6);

        const long long firstX = static_cast<long long>(std::floor(worldLeft / step));
        const long long lastX = static_cast<long long>(std::ceil(worldRight / step));
        for (long long i = firstX; i <= lastX; ++i) {
            const double x = i * step;
            if (std::abs(x) < step * 1e-9) continue;
            const double sx = toScreenX(x);
            painter.setPen(gridPen);
            painter.drawLine(QPointF(sx, 0.0), QPointF(sx, height()));
        }

        const long long firstY = static_cast<long long>(std::floor(worldBottom / step));
        const long long lastY = static_cast<long long>(std::ceil(worldTop / step));
        for (long long i = firstY; i <= lastY; ++i) {
            const double y = i * step;
            if (std::abs(y) < step * 1e-9) continue;
            const double sy = toScreenY(y);
            painter.setPen(gridPen);
            painter.drawLine(QPointF(0.0, sy), QPointF(width(), sy));
        }

        const bool xAxisVisible = worldBottom <= 0.0 && worldTop >= 0.0;
        const bool yAxisVisible = worldLeft <= 0.0 && worldRight >= 0.0;

        painter.setPen(axisPen);
        if (xAxisVisible) {
            const double sy = toScreenY(0.0);
            painter.drawLine(QPointF(0.0, sy), QPointF(width(), sy));
        }
        if (yAxisVisible) {
            const double sx = toScreenX(0.0);
            painter.drawLine(QPointF(sx, 0.0), QPointF(sx, height()));
        }

        // Tick labels along the axes when the axes are on screen.
        QFont font = painter.font();
        font.setPointSizeF(9.0);
        painter.setFont(font);
        painter.setPen(QColor(95, 100, 115));
        if (xAxisVisible) {
            const double sy = toScreenY(0.0);
            for (long long i = firstX; i <= lastX; ++i) {
                if (i == 0) continue;
                const double x = i * step;
                const double sx = toScreenX(x);
                if (sx < 0.0 || sx > width() - 30.0) continue;
                painter.drawText(QPointF(sx + 4.0, std::min(sy + 15.0, height() - 4.0)),
                                 QString::number(x, 'g', 4));
            }
        }
        if (yAxisVisible) {
            const double sx = toScreenX(0.0);
            for (long long i = firstY; i <= lastY; ++i) {
                if (i == 0) continue;
                const double y = i * step;
                const double sy = toScreenY(y);
                if (sy < 12.0 || sy > height()) continue;
                painter.drawText(QPointF(std::min(sx + 6.0, width() - 36.0), sy - 4.0),
                                 QString::number(y, 'g', 4));
            }
        }
    }

    void drawCircle(QPainter& painter, const Circle& circle) {
        const QPointF center(toScreenX(circle.center.x), toScreenY(circle.center.y));
        const double radius = circle.radius * scale_;

        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(QColor(37, 99, 235), 2.2));
        painter.drawEllipse(center, radius, radius);

        // Mark the circle center.
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(37, 99, 235));
        painter.drawEllipse(center, 3.5, 3.5);
    }

    void drawPoints(QPainter& painter, std::size_t processedCount) {
        // Pending points (not yet processed by the algorithm).
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(195, 199, 210));
        for (std::size_t i = processedCount; i < points_.size(); ++i) {
            painter.drawEllipse(
                QPointF(toScreenX(points_[i].x), toScreenY(points_[i].y)), 3.5, 3.5);
        }

        // Processed points.
        painter.setPen(QPen(QColor(255, 255, 255), 1.2));
        painter.setBrush(QColor(220, 38, 38));
        for (std::size_t i = 0; i < processedCount && i < points_.size(); ++i) {
            painter.drawEllipse(
                QPointF(toScreenX(points_[i].x), toScreenY(points_[i].y)), 4.5, 4.5);
        }

        // Highlight the point currently being handled.
        if (processedCount > 0 && processedCount <= points_.size()) {
            const Point& p = points_[processedCount - 1];
            const QPointF center(toScreenX(p.x), toScreenY(p.y));
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(QColor(245, 158, 11), 2.2));
            painter.drawEllipse(center, 9.0, 9.0);
        }
    }

    void drawLegend(QPainter& painter, const CircleStep* step) {
        QFont font = painter.font();
        font.setPointSizeF(9.5);
        painter.setFont(font);

        const double x0 = 12.0;
        double y = 22.0;

        // Symbol legend along the top-left.
        double x = x0;
        auto label = [&](const QString& text) {
            painter.setPen(QColor(70, 75, 90));
            painter.drawText(QPointF(x, y), text);
            x += painter.fontMetrics().horizontalAdvance(text) + 16.0;
        };

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(220, 38, 38));
        painter.drawEllipse(QPointF(x + 4.0, y - 3.5), 4.0, 4.0);
        x += 14.0;
        label("processed");

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(195, 199, 210));
        painter.drawEllipse(QPointF(x + 4.0, y - 3.5), 3.5, 3.5);
        x += 14.0;
        label("pending");

        painter.setPen(QPen(QColor(245, 158, 11), 2.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(QPointF(x + 4.0, y - 3.5), 5.0, 5.0);
        x += 14.0;
        label("current");

        painter.setPen(QPen(QColor(37, 99, 235), 2.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(QPointF(x + 4.0, y - 3.5), 5.0, 5.0);
        x += 14.0;
        label("circle");

        // Algorithm status line.
        y += 21.0;
        QString status;
        if (step == nullptr) {
            status = "no points";
        } else if (currentFrame_ == 0) {
            status = QString("Step 1 / %1 — initial circle at first point")
                         .arg(static_cast<int>(steps_.size()));
        } else {
            status = QString("Step %1 / %2 — %3")
                         .arg(currentFrame_ + 1)
                         .arg(static_cast<int>(steps_.size()))
                         .arg(step->circleGrew ? "point outside, circle updated"
                                               : "point inside, circle unchanged");
        }
        painter.setPen(QColor(70, 75, 90));
        painter.drawText(QPointF(x0, y), status);

        // Controls along the bottom-left.
        painter.setPen(QColor(130, 135, 150));
        painter.drawText(QPointF(x0, height() - 30.0),
                         "Space: play/pause  ·  ←/→: step  ·  R: restart  ·  N: new points");
        painter.drawText(QPointF(x0, height() - 12.0),
                         "drag: pan  ·  scroll: zoom  ·  Home / double-click: reset view");
    }

    std::vector<Point> points_;
    std::vector<CircleStep> steps_;
    Circle finalCircle_;
    std::function<std::vector<Point>()> pointGenerator_;
    double centerX_ = 0.0;
    double centerY_ = 0.0;
    double scale_ = 1.0;
    bool fitted_ = false;
    bool dragging_ = false;
    QPointF lastMousePos_;
    QTimer* timer_ = nullptr;
    int currentFrame_ = 0;
};
