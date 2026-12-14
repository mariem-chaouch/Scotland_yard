#include  "PathFinder.h"
#include "state/Board.h"
#include <queue>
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
        std::unordered_map<int, int>  distances;
        std::queue<int>  queue;

        distances[from] = 0;
        queue.push(from);
        while (!queue.empty())
        {
            int current = queue.front();
            queue.pop();

            for (int neighbor : board.getNeighbors(current))
            {
                if (distances.find(neighbor) == distances.end())
                {
                    distances[neighbor] = distances[current] + 1;
                    queue.push(neighbor);
                }
            }
        }

        return distances;

    }
    std::vector<int> PathFinder::getShortestPath(int from, int to) const
    {
        std::unordered_map<int, int> parents;
        std::queue<int> pending;

        // Validate the starting station
        board.getStation(from);

        parents[from] = from;
        pending.push(from);

        while (!pending.empty())
        {
            int current = pending.front();
            pending.pop();

            if (current == to)
            {
                break;
            }

            for (int neighbor : board.getNeighbors(current))
            {
                if (parents.find(neighbor) == parents.end())
                {
                    parents[neighbor] = current;
                    pending.push(neighbor);
                }
            }
        }

        // No path found
        if (parents.find(to) == parents.end())
        {
            return {};
        }

        // Reconstruct the path
        std::vector<int> path;

        int current = to;

        while (current != from)
        {
            path.push_back(current);
            current = parents.at(current);
        }

        path.push_back(from);

        // Reverse the path
        std::reverse(path.begin(), path.end());

        return path;
    }
}
