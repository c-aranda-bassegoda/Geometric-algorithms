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