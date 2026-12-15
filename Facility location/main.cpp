#include <cstring>

#include "enclosingCircles.cpp"
#include "planeView.cpp"


int main(int argc, char** argv) {
	constexpr int minCoordinate = -10;
	constexpr int maxCoordinate = 10;
	// Three tight clusters of five points each, plus three scattered outliers.
	const std::list<Point> points =
		generateClusteredPoints(5, 8, 1.5, 10, -10.0, 10.0);

	std::vector<Point> processingOrder;
	std::vector<CircleStep> steps;
	Circle circle = {{0.0, 0.0}, 0.0};
	smallestEnclosingCircle(std::vector<Point>(points.begin(), points.end()), circle,
							&processingOrder, &steps);

	QApplication app(argc, argv);
	PlaneWidget widget(processingOrder, steps, circle);
	widget.resize(800, 800);
	widget.show();
	return app.exec();
}
