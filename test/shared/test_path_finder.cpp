#include <boost/test/unit_test.hpp>

#include "ai/PathFinder.h"
#include "state/Board.h"

#include <stdexcept>
#include <vector>

using namespace ai;
using namespace state;


// Test 1: Constructor
BOOST_AUTO_TEST_CASE(TestPathFinderConstruction)
{
    Board board;

    BOOST_CHECK_NO_THROW(PathFinder pathFinder(board));
}


// Test 2: Distance from a station to itself
BOOST_AUTO_TEST_CASE(TestDistanceSameStation)
{
    Board board;
    PathFinder pathFinder(board);

    BOOST_CHECK_EQUAL(pathFinder.getDistance(77, 77), 0);
}


// Test 3: Distance between adjacent stations
BOOST_AUTO_TEST_CASE(TestDistanceAdjacentStations)
{
    Board board;
    PathFinder pathFinder(board);

    BOOST_CHECK_EQUAL(pathFinder.getDistance(77, 78), 1);
}


// Test 4: Distance between non-adjacent stations
BOOST_AUTO_TEST_CASE(TestDistanceNonAdjacentStations)
{
    Board board;
    PathFinder pathFinder(board);

    BOOST_CHECK_EQUAL(pathFinder.getDistance(1, 100), 4);
    BOOST_CHECK_EQUAL(pathFinder.getDistance(77, 100), 3);
    BOOST_CHECK_EQUAL(pathFinder.getDistance(77, 199), 5);
}


// Test 5: Distance symmetry
BOOST_AUTO_TEST_CASE(TestDistanceSymmetry)
{
    Board board;
    PathFinder pathFinder(board);

    BOOST_CHECK_EQUAL(
        pathFinder.getDistance(1, 100),
        pathFinder.getDistance(100, 1)
    );

    BOOST_CHECK_EQUAL(
        pathFinder.getDistance(77, 199),
        pathFinder.getDistance(199, 77)
    );
}


// Test 6: Invalid destination
BOOST_AUTO_TEST_CASE(TestInvalidDestination)
{
    Board board;
    PathFinder pathFinder(board);

    BOOST_CHECK_EQUAL(pathFinder.getDistance(77, -1), -1);
    BOOST_CHECK_EQUAL(pathFinder.getDistance(77, 999), -1);
}


// Test 7: Invalid source
BOOST_AUTO_TEST_CASE(TestInvalidSource)
{
    Board board;
    PathFinder pathFinder(board);

    BOOST_CHECK_THROW(
        pathFinder.getDistance(-1, 77),
        std::out_of_range
    );

    BOOST_CHECK_THROW(
        pathFinder.getDistances(999),
        std::out_of_range
    );
}


// Test 8: Distances to all stations
BOOST_AUTO_TEST_CASE(TestAllDistances)
{
    Board board;
    PathFinder pathFinder(board);

    auto distances = pathFinder.getDistances(77);

    BOOST_CHECK_EQUAL(distances.size(), 199u);

    BOOST_REQUIRE(distances.count(77) == 1);

    BOOST_CHECK_EQUAL(distances.at(77), 0);
    BOOST_CHECK_EQUAL(distances.at(100), 3);
    BOOST_CHECK_EQUAL(distances.at(199), 5);

    for (const auto& entry : distances)
    {
        BOOST_CHECK_GE(entry.second, 0);
    }
}


// Test 9: Distance to neighboring stations
BOOST_AUTO_TEST_CASE(TestNeighborDistances)
{
    Board board;
    PathFinder pathFinder(board);

    auto neighbors = board.getNeighbors(77);
    auto distances = pathFinder.getDistances(77);

    BOOST_REQUIRE(!neighbors.empty());

    for (int neighbor : neighbors)
    {
        BOOST_REQUIRE(distances.count(neighbor) == 1);
        BOOST_CHECK_EQUAL(distances.at(neighbor), 1);
    }
}


// Test 10: Shortest path reconstruction
BOOST_AUTO_TEST_CASE(TestShortestPath)
{
    Board board;
    PathFinder pathFinder(board);

    auto path = pathFinder.getShortestPath(1, 100);

    BOOST_REQUIRE(!path.empty());

    BOOST_CHECK_EQUAL(path.front(), 1);
    BOOST_CHECK_EQUAL(path.back(), 100);

    BOOST_CHECK_EQUAL(path.size(), 5u);
}


// Test 11: Shortest path to the same station
BOOST_AUTO_TEST_CASE(TestShortestPathSameStation)
{
    Board board;
    PathFinder pathFinder(board);

    auto path = pathFinder.getShortestPath(77, 77);

    BOOST_REQUIRE_EQUAL(path.size(), 1u);
    BOOST_CHECK_EQUAL(path.front(), 77);
}


// Test 12: Shortest path to an invalid destination
BOOST_AUTO_TEST_CASE(TestShortestPathInvalidDestination)
{
    Board board;
    PathFinder pathFinder(board);

    BOOST_CHECK(
        pathFinder.getShortestPath(77, -1).empty()
    );

    BOOST_CHECK(
        pathFinder.getShortestPath(77, 999).empty()
    );
}


// Test 13: Shortest path from an invalid source
BOOST_AUTO_TEST_CASE(TestShortestPathInvalidSource)
{
    Board board;
    PathFinder pathFinder(board);

    BOOST_CHECK_THROW(
        pathFinder.getShortestPath(-1, 77),
        std::invalid_argument
    );
}


// Test 14: Check every connection in the shortest path
BOOST_AUTO_TEST_CASE(TestShortestPathConnections)
{
    Board board;
    PathFinder pathFinder(board);

    auto path = pathFinder.getShortestPath(1, 100);

    BOOST_REQUIRE_GE(path.size(), 2u);

    for (std::size_t i = 0; i + 1 < path.size(); ++i)
    {
        BOOST_CHECK(
            board.areConnected(path[i], path[i + 1])
        );
    }
}


// Test 15: Consistency between distance and shortest path
BOOST_AUTO_TEST_CASE(TestShortestPathConsistency)
{
    Board board;
    PathFinder pathFinder(board);

    std::vector<int> destinations = {
        1, 30, 78, 100, 150, 199
    };

    for (int destination : destinations)
    {
        auto path = pathFinder.getShortestPath(
            77, destination
        );

        int distance = pathFinder.getDistance(
            77, destination
        );

        BOOST_REQUIRE(!path.empty());

        BOOST_CHECK_EQUAL(path.front(), 77);
        BOOST_CHECK_EQUAL(path.back(), destination);

        BOOST_CHECK_EQUAL(
            static_cast<int>(path.size()) - 1,
            distance
        );
    }
}


// Test 16: Repeated calls
BOOST_AUTO_TEST_CASE(TestRepeatedCalls)
{
    Board board;
    PathFinder pathFinder(board);

    auto distances1 = pathFinder.getDistances(77);
    auto distances2 = pathFinder.getDistances(77);

    BOOST_CHECK(distances1 == distances2);

    auto path1 = pathFinder.getShortestPath(1, 100);
    auto path2 = pathFinder.getShortestPath(1, 100);

    BOOST_CHECK(path1 == path2);

    BOOST_CHECK_EQUAL(pathFinder.getDistance(77, 100), 3);
}