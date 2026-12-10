
#include "enclosingCircles.cpp"


int main() {
	constexpr int minCoordinate = -10;
	constexpr int maxCoordinate = 10;
	const std::list<Point> points =
		generateRandomPoints(20, minCoordinate, maxCoordinate);

	displayPointsOnPlane(points, minCoordinate, maxCoordinate);
	return 0;
}
