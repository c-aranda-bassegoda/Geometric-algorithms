
#include "points.cpp"

using namespace std;

struct Circle {
	Point center;
	double radius;
};


void twoKnownPointsAlgorithm(const vector<Point>& points, Circle& circle, const Point& knownPoint1, const Point& knownPoint2) {
    // Find the bisector of the line segment connecting the two known points
    double midX = (knownPoint1.x + knownPoint2.x) / 2.0;
    double midY = (knownPoint1.y + knownPoint2.y) / 2.0;
    double dx = knownPoint2.x - knownPoint1.x;
    double dy = knownPoint2.y - knownPoint1.y;
    double length = hypot(dx, dy);
    
    // Find the leftmost point below and above the bisector to determine the circle's center
    // Use the perpendicular direction (-dy, dx) as the bisector's positive
    // direction; the leftmost center is the one with the smallest projection.
    const double ux = dx / length, uy = dy / length; // Unit vector along the line segment
    const double nx = -uy, ny = ux; // Unit vector perpendicular to the line segment
    const double halfLength = length / 2.0;

    const Point* pntL = nullptr; // Below the bisector, on knownPoint2's side.
    const Point* pntR = nullptr; // Above the bisector, on knownPoint1's side.
    double leftmostBelow = numeric_limits<double>::infinity();
    double leftmostAbove = numeric_limits<double>::infinity();

    for (const Point& point : points) {
        // relative coordinates of the point with respect to the midpoint of the known points
        const double relX = point.x - midX; 
        const double relY = point.y - midY;
        // Project the relative coordinates onto the bisector and its perpendicular direction
        const double along = relX * ux + relY * uy;
        const double across = relX * nx + relY * ny;
        if (across == 0.0) {
            continue; // Colinear points cannot define a unique center with the pair.
        }

        const double centerOffset =
            (along * along + across * across - halfLength * halfLength) /
            (2.0 * across);

        if (along > 0.0 && centerOffset < leftmostBelow) {
            leftmostBelow = centerOffset;
            pntL = &point;
        } else if (along < 0.0 && centerOffset < leftmostAbove) {
            leftmostAbove = centerOffset;
            pntR = &point;
        }
    }

    //TODO: decide which circle is the smallest enclosing circle C(kp1, kp2, pntL) or C(kp1, kp2, pntR) or C(kp1, kp2) 
}

void oneKnownPointAlgorithm(const vector<Point>& points, Circle& circle, const Point& knownPoint) {
	if (points.empty()) {
		return;
	}

	const Point& point = points[0];
	circle.center.x = (knownPoint.x + point.x) / 2.0;
	circle.center.y = (knownPoint.y + point.y) / 2.0;
	circle.radius = hypot(point.x - knownPoint.x, point.y - knownPoint.y) / 2.0;

    vector<Point> subsetpoints = {knownPoint, point};
    for (const Point& p : points) {
        if (isPointOutsideCircle(p, circle)) {
            // If the point is outside the circle,p must be on the boundary of the new circle. 
            // Use the two known points algorithm to find the new circle.
            twoKnownPointsAlgorithm(points, circle, knownPoint, p);
        }
        // Else, the point is inside the circle, and we can continue checking the next point.
        subsetpoints.push_back(p);
    }
}

void smallestEnclosingCircle(const vector<Point>& points, Circle& circle) {
    if (points.empty()) {
        return;
    }

    // Start with the first points as the known points.
    Point knownPoint = points[0], knownPoint2 = points[1];
    circle.center.x = (knownPoint.x + knownPoint2.x) / 2.0;
    circle.center.y = (knownPoint.y + knownPoint2.y) / 2.0;
    circle.radius = hypot(knownPoint.x - knownPoint2.x, knownPoint.y - knownPoint2.y) / 2.0;  

    vector<Point> subsetpoints = {knownPoint, knownPoint2};
    for (const Point& p : points) {
        if (isPointOutsideCircle(p, circle)) {
            // If the point is outside the current circle, we need to find a new circle.
            oneKnownPointAlgorithm(subsetpoints, circle, p);
        }
        // Else, the point is inside the circle, and we can continue checking the next point.
        subsetpoints.push_back(p);
    }
}

bool isPointOutsideCircle(const Point& point, const Circle& circle) {
    double distance = hypot(point.x - circle.center.x, point.y - circle.center.y);
    return distance > circle.radius;
}
