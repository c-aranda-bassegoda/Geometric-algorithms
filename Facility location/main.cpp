#include <cstring>

#include "enclosingCircles.cpp"
#include "planeView.cpp"


int main(int argc, char** argv) {
	constexpr int minCoordinate = -10;
	constexpr int maxCoordinate = 10;

	const auto generatePoints = [minCoordinate, maxCoordinate] {
		// Clusters of points plus scattered outliers.
		const std::list<Point> generated =
			generateClusteredPoints(3, 5, 1.5, 5, minCoordinate, maxCoordinate);
		return std::vector<Point>(generated.begin(), generated.end());
	};
	const std::vector<Point> points = generatePoints();

	std::vector<Point> processingOrder;
	std::vector<CircleStep> steps;
	Circle circle = {{0.0, 0.0}, 0.0};
	smallestEnclosingCircle(points, circle, &processingOrder, &steps);

	QApplication app(argc, argv);
	PlaneWidget widget(processingOrder, steps, circle, generatePoints);
	widget.resize(800, 800);
	widget.show();
	return app.exec();
}
