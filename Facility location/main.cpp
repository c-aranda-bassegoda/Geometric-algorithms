#include <cstring>

#include "enclosingCircles.cpp"
#include "planeView.cpp"


int main(int argc, char** argv) {
	constexpr int minCoordinate = -10;
	constexpr int maxCoordinate = 10;
	// Three tight clusters of five points each, plus three scattered outliers.
	const std::list<Point> points =
		generateClusteredPoints(3, 5, 1.5, 3, -10.0, 10.0);

	Circle circle = {{0.0, 0.0}, 0.0};
	smallestEnclosingCircle(std::vector<Point>(points.begin(), points.end()), circle);

	const bool useAscii = false;
	if (useAscii) {
		displayPointsOnPlane(points, minCoordinate, maxCoordinate);
		displayCircleOnPlane(circle.center, circle.radius, minCoordinate, maxCoordinate);
		return 0;
	}

	QApplication app(argc, argv);
	PlaneWidget widget(std::vector<Point>(points.begin(), points.end()), circle);
	widget.resize(800, 800);
	widget.show();
	return app.exec();
}
