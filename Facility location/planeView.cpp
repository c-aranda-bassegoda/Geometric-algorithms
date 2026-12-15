#include <QApplication>
#include <QColor>
#include <QFont>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QWheelEvent>
#include <QWidget>

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

// Interactive 2D view of the points and the enclosing circle.
// (Point and Circle are expected to be defined by the including file.)

class PlaneWidget : public QWidget {
public:
    PlaneWidget(const std::vector<Point>& points, const Circle& circle,
                QWidget* parent = nullptr)
        : QWidget(parent), points_(points), circle_(circle) {
        setWindowTitle("Smallest enclosing circle");
        setMinimumSize(400, 400);
        setFocusPolicy(Qt::StrongFocus);
        setCursor(Qt::OpenHandCursor);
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
        if (event->key() == Qt::Key_R || event->key() == Qt::Key_Home) {
            resetView();
        } else {
            QWidget::keyPressEvent(event);
        }
    }

    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.fillRect(rect(), QColor(250, 250, 252));

        drawGrid(painter);
        drawCircle(painter);
        drawPoints(painter);
        drawLegend(painter);
    }

private:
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
        minX = std::min(minX, circle_.center.x - circle_.radius);
        maxX = std::max(maxX, circle_.center.x + circle_.radius);
        minY = std::min(minY, circle_.center.y - circle_.radius);
        maxY = std::max(maxY, circle_.center.y + circle_.radius);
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

    void drawCircle(QPainter& painter) {
        const QPointF center(toScreenX(circle_.center.x), toScreenY(circle_.center.y));
        const double radius = circle_.radius * scale_;

        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(QColor(37, 99, 235), 2.2));
        painter.drawEllipse(center, radius, radius);

        // Mark the circle center.
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(37, 99, 235));
        painter.drawEllipse(center, 3.5, 3.5);
    }

    void drawPoints(QPainter& painter) {
        painter.setPen(QPen(QColor(255, 255, 255), 1.2));
        painter.setBrush(QColor(220, 38, 38));
        for (const Point& p : points_) {
            painter.drawEllipse(QPointF(toScreenX(p.x), toScreenY(p.y)), 4.5, 4.5);
        }
    }

    void drawLegend(QPainter& painter) {
        QFont font = painter.font();
        font.setPointSizeF(9.5);
        painter.setFont(font);

        const double x = 12.0;
        double y = 22.0;

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(220, 38, 38));
        painter.drawEllipse(QPointF(x + 4.0, y - 3.5), 4.0, 4.0);
        painter.setPen(QColor(70, 75, 90));
        painter.drawText(QPointF(x + 14.0, y), "points");

        y += 19.0;
        painter.setPen(QPen(QColor(37, 99, 235), 2.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(QPointF(x + 4.0, y - 3.5), 5.0, 5.0);
        painter.setPen(QColor(70, 75, 90));
        painter.drawText(QPointF(x + 14.0, y), "smallest enclosing circle");

        y += 19.0;
        painter.setPen(QColor(130, 135, 150));
        painter.drawText(QPointF(x, y), "drag: pan  ·  scroll: zoom  ·  R / double-click: reset");
    }

    std::vector<Point> points_;
    Circle circle_;
    double centerX_ = 0.0;
    double centerY_ = 0.0;
    double scale_ = 1.0;
    bool fitted_ = false;
    bool dragging_ = false;
    QPointF lastMousePos_;
};
