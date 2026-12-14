#include <algorithm>
#include <cmath>
#include <iostream>
#include <list>
#include <random>
#include <vector>

struct Point {
	double x;
	double y;
};

std::list<Point> generateRandomPoints(std::size_t count, double minCoordinate,
									 double maxCoordinate) {
	std::random_device randomDevice;
	std::mt19937 generator(randomDevice());
	std::uniform_real_distribution<double> distribution(minCoordinate, maxCoordinate);

	std::list<Point> points;
	for (std::size_t i = 0; i < count; ++i) {
		points.push_back(Point{distribution(generator), distribution(generator)});
	}
	return points;
}

// Generates clusters of points around random centers plus a few uniform
// outliers scattered across the whole plane.
std::list<Point> generateClusteredPoints(std::size_t clusterCount,
										 std::size_t pointsPerCluster,
										 double clusterSpread,
										 std::size_t outlierCount,
										 double minCoordinate,
										 double maxCoordinate) {
	const double spread = std::max(clusterSpread, 1e-6);
	const double range = maxCoordinate - minCoordinate;
	// Keep cluster centers away from the border so most points stay in range.
	const double margin = std::min(2.0 * spread, range / 4.0);

	std::random_device randomDevice;
	std::mt19937 generator(randomDevice());
	std::uniform_real_distribution<double> centerDistribution(
		minCoordinate + margin, maxCoordinate - margin);
	std::uniform_real_distribution<double> outlierDistribution(minCoordinate,
															   maxCoordinate);
	std::normal_distribution<double> clusterDistribution(0.0, spread);

	std::list<Point> points;
	for (std::size_t cluster = 0; cluster < clusterCount; ++cluster) {
		const double centerX = centerDistribution(generator);
		const double centerY = centerDistribution(generator);

		for (std::size_t i = 0; i < pointsPerCluster; ++i) {
			Point point;
			do {
				point.x = centerX + clusterDistribution(generator);
				point.y = centerY + clusterDistribution(generator);
			} while (point.x < minCoordinate || point.x > maxCoordinate ||
					 point.y < minCoordinate || point.y > maxCoordinate);
			points.push_back(point);
		}
	}

	for (std::size_t i = 0; i < outlierCount; ++i) {
		points.push_back(Point{outlierDistribution(generator),
							   outlierDistribution(generator)});
	}

	return points;
}

void displayPointsOnPlane(const std::list<Point>& points, int minCoordinate,
						  int maxCoordinate) {
	const int size = maxCoordinate - minCoordinate + 1;
	std::vector<std::vector<char>> plane(size, std::vector<char>(size, ' '));

	// Draw the coordinate axes when they fall within the displayed range.
	if (minCoordinate <= 0 && maxCoordinate >= 0) {
		const int axis = maxCoordinate;
		for (int i = 0; i < size; ++i) {
			plane[axis][i] = '-';
            
			plane[i][0 - minCoordinate] = '|';
		}
		plane[axis][0 - minCoordinate] = '+';
	}

	for (const Point& point : points) {
		if (point.x < minCoordinate || point.x > maxCoordinate ||
			point.y < minCoordinate || point.y > maxCoordinate) {
			continue;
		}
		const int column = point.x - minCoordinate;
		const int row = maxCoordinate - point.y;
		plane[row][column] = '*';
	}

	std::cout << "Points on the coordinate plane (* = point):\n";
	for (const auto& row : plane) {
		std::cout << '|';
		for (char cell : row) {
			std::cout << cell;
		}
		std::cout << '|' << '\n';
	}
}

void displayCircleOnPlane(const Point& center, double radius, int minCoordinate,
                          int maxCoordinate) {
	const int size = maxCoordinate - minCoordinate + 1;
	std::vector<std::vector<char>> plane(size, std::vector<char>(size, ' '));

	// Draw the coordinate axes when they fall within the displayed range.
	if (minCoordinate <= 0 && maxCoordinate >= 0) {
		const int axis = maxCoordinate;
		for (int i = 0; i < size; ++i) {
			plane[axis][i] = '-';
			plane[i][0 - minCoordinate] = '|';
		}
		plane[axis][0 - minCoordinate] = '+';
	}

	// A cell belongs to the circle's outline when its grid point is within
	// half a unit of the circle's radius.
	constexpr double tolerance = 0.5;
	for (int row = 0; row < size; ++row) {
		const double y = maxCoordinate - row;
		for (int column = 0; column < size; ++column) {
			const double x = minCoordinate + column;
			const double distance =
				std::hypot(x - center.x, y - center.y);
			if (std::abs(distance - radius) <= tolerance) {
				plane[row][column] = 'o';
			}
		}
	}

	std::cout << "Circle on the coordinate plane (o = circle):\n";
	for (const auto& row : plane) {
		std::cout << '|';
		for (char cell : row) {
			std::cout << cell;
		}
		std::cout << '|' << '\n';
	}
}