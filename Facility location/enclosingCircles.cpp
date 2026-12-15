
#include <algorithm>
#include <limits>

#include "points.cpp"

using namespace std;

struct Circle {
	Point center;
	double radius;
};

// Snapshot of the algorithm state after processing one point.
struct CircleStep {
	Circle circle;
	std::size_t processedCount;
	bool circleGrew;
};

bool isPointOutsideCircle(const Point& point, const Circle& circle) {
    const double distance = hypot(point.x - circle.center.x, point.y - circle.center.y);
    // Small tolerance avoids treating boundary points as outside due to rounding.
    return distance > circle.radius + 1e-12 * max(1.0, circle.radius);
}


// Finds the smallest circle that contains all `points` and has both
// `knownPoint1` and `knownPoint2` on its boundary.
//
// Any such circle has its center on the perpendicular bisector of the segment
// joining the two known points:
//
//     center(t) = midpoint + t * normal,   radius(t) = sqrt(halfLength^2 + t^2)
//
// where `normal` is a unit vector perpendicular to the segment. For a point
// written as q = midpoint + along * direction + across * normal, the condition
// |q - center(t)|^2 <= radius(t)^2 simplifies to:
//
//     along^2 + across^2 - halfLength^2 <= 2 * across * t
//
// This gives a lower bound on t when across > 0 and an upper bound on t when
// across < 0 (points with across == 0 do not constrain t). 
// The smallest radius corresponds to the feasible t with the smallest absolute value.
void twoKnownPointsAlgorithm(const vector<Point>& points, Circle& circle, const Point& knownPoint1, const Point& knownPoint2) {
    // Midpoint of the two known boundary points.
    const double midX = (knownPoint1.x + knownPoint2.x) / 2.0;
    const double midY = (knownPoint1.y + knownPoint2.y) / 2.0;

    // Vector and length of the segment between the known points.
    const double dx = knownPoint2.x - knownPoint1.x;
    const double dy = knownPoint2.y - knownPoint1.y;
    const double length = hypot(dx, dy);

    // Shouldn't happen: both known points coincide, so the circle has zero radius.
    if (length == 0.0) {
        circle.center = knownPoint1;
        circle.radius = 0.0;
        return;
    }

    // Unit vector along the segment and unit vector perpendicular to it.
    const double ux = dx / length, uy = dy / length; // Unit vector along the segment.
    const double nx = -uy, ny = ux; // unit vector along the bisector (perpendicular to the segment).
    const double halfLength = length / 2.0;

    // Feasible values of t form an interval [lowerBound, upperBound].
    double lowerBound = -numeric_limits<double>::infinity();
    double upperBound = numeric_limits<double>::infinity();

    for (const Point& point : points) {
        // Express the point relative to the midpoint in the (direction, normal)
        // coordinate system.
        const double relX = point.x - midX;
        const double relY = point.y - midY;
        const double along = relX * ux + relY * uy;
        const double across = relX * nx + relY * ny;

        const double scale = max(length, hypot(relX, relY));
        if (abs(across) <= 1e-12 * scale) { // zero within tolerance
            continue; // collinear points do not constrain the circle.
        }

        // Solve the containment inequality for t.
        const double bound =
            (along * along + across * across - halfLength * halfLength) /
            (2.0 * across);

        // Positive side imposes a lower bound; negative side an upper bound.
        if (across > 0.0) {
            lowerBound = max(lowerBound, bound);
        } else {
            upperBound = min(upperBound, bound);
        }
    }

    // The feasible interval should not be empty, since the known points are on the boundary.
    double offset = 0.0;
    if (lowerBound > 0.0) {
        offset = lowerBound;
    } else if (upperBound < 0.0) {
        offset = upperBound;
    }

    // Center and radius of the resulting circle.
    circle.center.x = midX + offset * nx;
    circle.center.y = midY + offset * ny;
    circle.radius = hypot(halfLength, offset);
}

// Finds the smallest circle that contains all `points` and has `knownPoint` on its boundary.
void oneKnownPointAlgorithm(const vector<Point>& points, Circle& circle, const Point& knownPoint) {
	if (points.empty()) {
		return;
	}

	// Start with the circle having knownPoint and the first point as a diameter.
	const Point& point = points[0];
	circle.center.x = (knownPoint.x + point.x) / 2.0;
	circle.center.y = (knownPoint.y + point.y) / 2.0;
	circle.radius = hypot(point.x - knownPoint.x, point.y - knownPoint.y) / 2.0;

    // Only points processed so far may constrain the next two-point circle.
    vector<Point> processedPoints = {point};
    for (size_t i = 1; i < points.size(); ++i) {
        const Point& p = points[i];
        if (isPointOutsideCircle(p, circle)) {
            // p must be on the boundary of the new circle; use the two known
            // points algorithm restricted to the prefix processed so far.
            twoKnownPointsAlgorithm(processedPoints, circle, knownPoint, p);
        }
        // Else, the point is inside the circle, and we can continue checking the next point.
        processedPoints.push_back(p);
    }
}

// Finds the smallest circle that contains all `inputPoints`.
// Processing the points in random order gives expected linear running time.
// If provided, `processingOrder` receives the shuffled order and `steps`
// receives one snapshot after each processed point (for animation).
void smallestEnclosingCircle(const vector<Point>& inputPoints, Circle& circle,
                             vector<Point>* processingOrder = nullptr,
                             vector<CircleStep>* steps = nullptr) {
    if (inputPoints.empty()) {
        return;
    }

    vector<Point> points = inputPoints;
    random_device randomDevice;
    mt19937 generator(randomDevice());
    shuffle(points.begin(), points.end(), generator);
    // Save the order of the shuffled points
    if (processingOrder != nullptr) {
        *processingOrder = points;
    }

    // Start with a zero-radius circle at the first point and grow it as needed.
    circle.center = points[0];
    circle.radius = 0.0;
    if (steps != nullptr) {
        steps->push_back(CircleStep{circle, 1, true});
    }

    vector<Point> processedPoints = {points[0]};
    for (size_t i = 1; i < points.size(); ++i) {
        const Point& p = points[i];
        bool circleGrew = false;
        if (isPointOutsideCircle(p, circle)) {
            // If the point is outside the current circle, it must be on the
            // boundary of the new circle for the processed prefix.
            oneKnownPointAlgorithm(processedPoints, circle, p);
            circleGrew = true;
        }
        // Else, the point is inside the circle, and we can continue checking the next point.
        processedPoints.push_back(p);
        if (steps != nullptr) {
            steps->push_back(CircleStep{circle, i + 1, circleGrew});
        }
    }
}
