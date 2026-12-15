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

