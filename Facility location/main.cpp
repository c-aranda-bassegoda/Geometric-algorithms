
#include "enclosingCircles.cpp"


int main() {
	constexpr int minCoordinate = -10;
	constexpr int maxCoordinate = 10;
	// Three tight clusters of five points each, plus three scattered outliers.
	const std::list<Point> points =
		generateClusteredPoints(3, 5, 1.5, 3, -7.0, 7.0);

	displayPointsOnPlane(points, minCoordinate, maxCoordinate);

	Circle circle = {{0.0, 0.0}, 0.0};
	smallestEnclosingCircle(std::vector<Point>(points.begin(), points.end()), circle);
	displayCircleOnPlane(circle.center, circle.radius, minCoordinate, maxCoordinate);

	return 0;
}
