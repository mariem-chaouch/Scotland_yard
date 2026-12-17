#include  "PathFinder.h"
#include "state/Board.h"

#include <unordered_map>
#include <vector>
#include <algorithm>
#include <stdexcept>

#include <boost/graph/breadth_first_search.hpp>
#include <boost/graph/visitors.hpp>
#include <boost/property_map/property_map.hpp>
namespace ai
{
    PathFinder::PathFinder(const state::Board& board):board(board)
    {
        precomputeDistances();
    }
    int PathFinder::getDistance(int from, int to) const
    {
        const state::TransportMap& graph = board.getTransportMap();

        const state::Vertex source = board.getVertex(from);

        state::Vertex destination;

        try
        {
            destination = board.getVertex(to);
        }
        catch (const std::out_of_range&)
        {
            return -1;
        }

        auto indexMap = boost::get(boost::vertex_index, graph);

        const auto sourceIndex = boost::get(indexMap, source);

        const auto destinationIndex =
            boost::get(indexMap, destination);

        return distanceCache[sourceIndex][destinationIndex];
    }
    std::unordered_map<int, int>  PathFinder::getDistances (int from) const
    {
        const state::TransportMap& graph = board.getTransportMap();

        const state::Vertex source = board.getVertex(from);

        auto indexMap = boost::get(boost::vertex_index, graph);

        const auto sourceIndex = boost::get(indexMap, source);

        const auto& distances = distanceCache[sourceIndex];

        std::unordered_map<int, int> result;

        result.reserve(boost::num_vertices(graph));

        auto vertices = boost::vertices(graph);

        for (auto it = vertices.first; it != vertices.second; ++it)
        {
            const auto index = boost::get(indexMap, *it);

            const int distance = distances[index];

            if (distance != -1)
            {
                result[graph[*it].getId()] = distance;
            }
        }

        return result;

    }
    std::vector<int> PathFinder::getShortestPath(int from, int to) const
    {
        // Validate the starting station
        board.getStation(from);

        const state::TransportMap& graph = board.getTransportMap();
        const state::Vertex source = board.getVertex(from);

        // Initialize predecessors
        const state::Vertex invalidVertex =
            boost::graph_traits<state::TransportMap>::null_vertex();

        std::vector<state::Vertex> predecessors(
            boost::num_vertices(graph),
            invalidVertex
        );

        // Create the predecessor property map
        auto indexMap = boost::get(boost::vertex_index, graph);

        auto predecessorMap = boost::make_iterator_property_map(
            predecessors.begin(),
            indexMap
        );

        // Initialize source predecessor
        boost::put(predecessorMap, source, source);

        // Execute Boost BFS
        boost::breadth_first_search(
            graph,
            source,
            boost::visitor(
                boost::make_bfs_visitor(
                    boost::record_predecessors(
                        predecessorMap,
                        boost::on_tree_edge()
                    )
                )
            )
        );

        // Find the destination vertex
        state::Vertex destination;

        try
        {
            destination = board.getVertex(to);
        }
        catch (const std::out_of_range&)
        {
            return {};
        }

        // No path found
        if (boost::get(predecessorMap, destination) == invalidVertex)
        {
            return {};
        }

        // Reconstruct the shortest path
        std::vector<int> path;

        state::Vertex current = destination;

        while (current != source)
        {
            path.push_back(graph[current].getId());

            current = boost::get(predecessorMap, current);
        }

        path.push_back(from);

        std::reverse(path.begin(), path.end());

        return path;
    }
    void PathFinder::precomputeDistances()
    {
        const state::TransportMap& graph = board.getTransportMap();

        const auto vertexCount = boost::num_vertices(graph);

        // Initialize the distance matrix
        distanceCache.assign(
            vertexCount,
            std::vector<int>(vertexCount, -1)
        );

        auto indexMap = boost::get(boost::vertex_index, graph);

        auto vertices = boost::vertices(graph);

        // Execute BFS from every vertex
        for (auto it = vertices.first; it != vertices.second; ++it)
        {
            const state::Vertex source = *it;

            const auto sourceIndex = boost::get(indexMap, source);

            auto& distances = distanceCache[sourceIndex];

            auto distanceMap = boost::make_iterator_property_map(
                distances.begin(),
                indexMap
            );

            // Distance from the source to itself
            boost::put(distanceMap, source, 0);

            // Compute all distances from the source
            boost::breadth_first_search(
                graph,
                source,
                boost::visitor(
                    boost::make_bfs_visitor(
                        boost::record_distances(
                            distanceMap,
                            boost::on_tree_edge()
                        )
                    )
                )
            );
        }
    }
}
