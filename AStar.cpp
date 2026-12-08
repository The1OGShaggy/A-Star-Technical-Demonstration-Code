#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
#include <limits>
#include <cmath>

using namespace std;

int main()
{
    const int cols = 20;
    const int rows = 20;
    const int totalCells = cols * rows;

    // generate random walls
    vector<bool> blocked(totalCells, false);

    for (int i = 0; i < 50; i++)
    {
        int x = rand() % cols;
        int y = rand() % rows;

        int index = y * cols + x;

        if (index != 0 && index != totalCells - 1)
            blocked[index] = true;
    }

    // A* data
    vector<int> gScore(totalCells, INT_MAX);
    vector<int> cameFrom(totalCells, -1);
    vector<bool> closed(totalCells, false);

    // open set (priority queue)
    priority_queue<
        pair<int, int>,
        vector<pair<int, int>>,
        greater<pair<int, int>>
    > openSet;

    int start = 0;
    int goal = totalCells - 1;

    // Heuristic
    auto heuristic = [&](int a, int b)
        {
            int ax = a % cols;
            int ay = a / cols;

            int bx = b % cols;
            int by = b / cols;

            int dx = abs(ax - bx);
            int dy = abs(ay - by);

            return 14 * min(dx, dy) +
                10 * (max(dx, dy) - min(dx, dy));
        };

    // Neighbor directions
    int dx[] = { 1, -1, 0, 0, 1, 1, -1, -1 };
    int dy[] = { 0, 0, 1, -1, 1, -1, 1, -1 };

    // Initialize
    gScore[start] = 0;
    openSet.push({ heuristic(start, goal), start });

    // A* algorithm
    while (!openSet.empty())
    {
        int current = openSet.top().second;
        openSet.pop();

        if (closed[current])
            continue;

        closed[current] = true;

        // Goal reached
        if (current == goal)
            break;

        int x = current % cols;
        int y = current / cols;

        // Check neighbors
        for (int i = 0; i < 8; i++)
        {
            int nx = x + dx[i];
            int ny = y + dy[i];

            // Check boundaries
            if (nx < 0 || nx >= cols ||
                ny < 0 || ny >= rows)
                continue;

            int neighbor = ny * cols + nx;

            // Skip walls and visited cells
            if (blocked[neighbor] || closed[neighbor])
                continue;

            // Prevent diagonal corner cutting
            if (dx[i] != 0 && dy[i] != 0)
            {
                int side1 = y * cols + nx;
                int side2 = ny * cols + x;

                if (blocked[side1] || blocked[side2])
                    continue;
            }

            // Movement cost
            int moveCost = (dx[i] != 0 && dy[i] != 0)
                ? 14 : 10;

            int tentativeG = gScore[current] + moveCost;

            // Find a better path
            if (tentativeG < gScore[neighbor])
            {
                cameFrom[neighbor] = current;
                gScore[neighbor] = tentativeG;

                int fScore = tentativeG +
                    heuristic(neighbor, goal);

                openSet.push({ fScore, neighbor });
            }
        }
    }

    // Reconstruct path
    vector<int> path;

    if (closed[goal])
    {
        int node = goal;

        while (node != -1)
        {
            path.push_back(node);
            node = cameFrom[node];
        }

        reverse(path.begin(), path.end());

        cout << "Path found!\n";
        cout << "Path length: " << path.size() << "\n";

        for (int cell : path)
        {
            cout << "(" << cell % cols
                << ", " << cell / cols << ")\n";
        }
    }
    else
    {
        cout << "No path found!\n";
    }

    return 0;
}
