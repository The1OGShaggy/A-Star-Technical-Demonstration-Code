#include "raylib.h"
#include <cmath>
#include <vector>
#include <iostream>
#include <queue>
#include <algorithm>
#include <limits>

using namespace std;

int main()
{
    const int screenWidth = 800;
    const int screenHeight = 800;
    const int gridSize = 25;

    const int cols = screenWidth / gridSize;
    const int rows = screenHeight / gridSize;
    const int totalCells = cols * rows;

    InitWindow(screenWidth, screenHeight, "A* Random Maze");

    vector<Rectangle> walls;
    vector<bool> blocked(totalCells, false);

    // generate random wall positions
    for (int i = 0; i < 250; ++i)
    {
        int x = GetRandomValue(0, cols - 1);
        int y = GetRandomValue(0, rows - 1);

        // don't block start or finish
        if ((x == 0 && y == 0) ||
            (x == cols - 1 && y == rows - 1))
            continue;

        int index = y * cols + x;

        // don't generate duplicate walls
        if (blocked[index])
            continue;

        blocked[index] = true;

        Rectangle wall;

        wall.x = x * gridSize;
        wall.y = y * gridSize;
        wall.width = gridSize;
        wall.height = gridSize;

        walls.push_back(wall);
    }

    // A* variables
    vector<int> gScore(totalCells, numeric_limits<int>::max());
    vector<int> cameFrom(totalCells, -1);
    vector<bool> closed(totalCells, false);

    // explored cells
    vector<bool> explored(totalCells, false);

    // priority queue
    priority_queue<
        pair<int, int>,
        vector<pair<int, int>>,
        greater<pair<int, int>>
    > openSet;

    // start and finish
    int start = 0;
    int goal = totalCells - 1;

    // octile distance heuristic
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

    // initialize A*
    gScore[start] = 0;
    openSet.push({ heuristic(start, goal), start });

    // neighbor directions
    int dx[] = { 1, -1, 0, 0, 1, 1, -1, -1 };
    int dy[] = { 0, 0, 1, -1, 1, -1, 1, -1 };

    // animation variables
    bool searching = true;
    bool pathFound = false;

    float searchTimer = 0.0f;
    float searchSpeed = 0.02f;

    vector<int> path;

    int pathProgress = 0;

    float drawTimer = 0.0f;
    float drawSpeed = 0.05f;

    SetTargetFPS(60);

    // main loop
    while (!WindowShouldClose())
    {
        float deltaTime = GetFrameTime();

        if (searching)
        {
            searchTimer += deltaTime;

            if (searchTimer >= searchSpeed)
            {
                searchTimer = 0.0f;

                if (!openSet.empty())
                {
                    int current = openSet.top().second;
                    openSet.pop();

                    // skip already explored cells
                    if (!closed[current])
                    {
                        closed[current] = true;
                        explored[current] = true;

                        // goal reached
                        if (current == goal)
                        {
                            searching = false;
                            pathFound = true;

                            // reconstruct path
                            int node = goal;

                            while (node != -1)
                            {
                                path.push_back(node);
                                node = cameFrom[node];
                            }

                            reverse(path.begin(), path.end());

                            cout << "Path length: "
                                << path.size() << endl;
                        }
                        else
                        {
                            int x = current % cols;
                            int y = current / cols;

                            // check all 8 neighbors
                            for (int i = 0; i < 8; ++i)
                            {
                                int nx = x + dx[i];
                                int ny = y + dy[i];

                                // check boundaries
                                if (nx < 0 || nx >= cols ||
                                    ny < 0 || ny >= rows)
                                    continue;

                                // prevent diagonal corner cutting
                                if (dx[i] != 0 && dy[i] != 0)
                                {
                                    int side1 = y * cols + nx;
                                    int side2 = ny * cols + x;

                                    if (blocked[side1] ||
                                        blocked[side2])
                                        continue;
                                }

                                int neighbor = ny * cols + nx;

                                // skip walls and visited cells
                                if (blocked[neighbor] ||
                                    closed[neighbor])
                                    continue;

                                // movement cost
                                int moveCost =
                                    (dx[i] != 0 && dy[i] != 0)
                                    ? 14 : 10;

                                int tentativeG =
                                    gScore[current] + moveCost;

                                if (tentativeG < gScore[neighbor])
                                {
                                    cameFrom[neighbor] = current;
                                    gScore[neighbor] = tentativeG;

                                    int fScore = tentativeG +
                                        heuristic(neighbor, goal);

                                    openSet.push({
                                        fScore, neighbor
                                        });
                                }
                            }
                        }
                    }
                }
                else
                {
                    // no path exists
                    searching = false;

                    cout << "No path found!" << endl;
                }
            }
        }

        if (pathFound)
        {
            drawTimer += deltaTime;

            if (drawTimer >= drawSpeed)
            {
                if (pathProgress < path.size())
                {
                    pathProgress++;
                }

                drawTimer = 0.0f;
            }
        }

        BeginDrawing();

        ClearBackground(RAYWHITE);

        // draw explored cells
        for (int i = 0; i < totalCells; ++i)
        {
            if (explored[i])
            {
                int x = i % cols;
                int y = i / cols;

                Color lightOrange = { 255, 190, 120, 255 };

                DrawRectangle(
                    x * gridSize,
                    y * gridSize,
                    gridSize,
                    gridSize,
                    lightOrange
                );
            }
        }

        // draw animated final path (green)
        for (int i = 0; i < pathProgress; ++i)
        {
            int cell = path[i];

            int x = cell % cols;
            int y = cell / cols;

            DrawRectangle(
                x * gridSize,
                y * gridSize,
                gridSize,
                gridSize,
                GREEN
            );
        }

        // draw walls
        for (int i = 0; i < walls.size(); ++i)
        {
            DrawRectangleRec(walls[i], BLACK);
        }

        // draw start
        DrawRectangle(
            0, 0,
            gridSize, gridSize,
            BLUE
        );

        // ddraw finish
        DrawRectangle(
            (cols - 1) * gridSize,
            (rows - 1) * gridSize,
            gridSize, gridSize,
            RED
        );

        EndDrawing();
    }

    CloseWindow();

    return 0;
}
