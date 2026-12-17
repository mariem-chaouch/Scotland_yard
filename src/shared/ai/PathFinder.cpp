#include <boost/graph/breadth_first_search.hpp>
#include <boost/graph/visitors.hpp>
#include <boost/property_map/property_map.hpp>
#include  "PathFinder.h"
#include "state/Board.h"
#include <unordered_map>
#include <algorithm>
namespace ai
{
    PathFinder::PathFinder(const state::Board& board): board(board){}

    int PathFinder::getDistance(int from, int to) const
    {
        std::unordered_map<int,int> distances = getDistances(from);

        auto it = distances.find(to);

        if (it == distances.end())
        {
            return -1;
        }

        return it->second;
    }
    std::unordered_map<int, int>  PathFinder::getDistances (int from) const
    {
        const state::TransportMap& graph = board.getTransportMap();
        const state::Vertex source = board.getVertex(from);

        // Initialize distances
        std::vector<int> distances(boost::num_vertices(graph), -1);

        // Create the distance property map
        auto indexMap = boost::get(boost::vertex_index, graph);

        auto distanceMap = boost::make_iterator_property_map(
            distances.begin(),
            indexMap
        );

        // Initialize source distance
        boost::put(distanceMap, source, 0);

        // Execute Boost BFS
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

        // Convert vertex distances into station distances
        std::unordered_map<int, int> result;

        auto vertices = boost::vertices(graph);

        for (auto it = vertices.first; it != vertices.second; ++it)
        {
            const int distance = boost::get(distanceMap, *it);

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
}
