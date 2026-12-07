#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
#include <random>
#include <cmath>
#include <ctime>
#include <raylib.h>

using namespace std;

const int ROWS = 31;
const int COLS = 41;
const int CELL_SIZE = 20;

const int SCREEN_WIDTH = COLS * CELL_SIZE;
const int SCREEN_HEIGHT = ROWS * CELL_SIZE + 60;

const float SEARCH_SPEED = 0.015f;

struct Node
{
    int x, y;
    float gCost;
    float hCost;
    float fCost;
    Node* parent;

    Node(int x, int y)
        : x(x), y(y),
        gCost(INFINITY),
        hCost(0),
        fCost(INFINITY),
        parent(nullptr)
    {
    }
};

struct Cell
{
    int x, y;
};

vector<vector<int>> grid;

vector<vector<bool>> visited;
vector<vector<bool>> finalPath;

vector<Cell> exploredNodes;
vector<Cell> solutionPath;

int exploredIndex = 0;
int pathIndex = 0;

float animationTimer = 0;

bool searchFinished = false;
bool showPath = false;
bool noSolution = false;

mt19937 rng(random_device{}());

const int directions[4][2] =
{
    { 0, 1 },
    { 1, 0 },
    { 0, -1 },
    { -1, 0 }
};

float heuristic(int x1, int y1, int x2, int y2)
{
    return abs(x1 - x2) + abs(y1 - y2);
}

void generateMaze()
{
    // Initially make every cell a wall.
    grid.assign(ROWS, vector<int>(COLS, 1));

    vector<vector<bool>> mazeVisited(
        ROWS, vector<bool>(COLS, false)
    );

    vector<Cell> stack;

    // DFS starts at the first logical maze cell.
    Cell start = { 1, 1 };

    grid[1][1] = 0;
    mazeVisited[1][1] = true;

    stack.push_back(start);

    while (!stack.empty())
    {
        Cell current = stack.back();

        vector<Cell> neighbors;

        // Look two cells away to preserve walls
        // between maze passages.
        for (auto& dir : directions)
        {
            int nx = current.x + dir[0] * 2;
            int ny = current.y + dir[1] * 2;

            if (nx > 0 && ny > 0 &&
                nx < ROWS - 1 &&
                ny < COLS - 1 &&
                !mazeVisited[nx][ny])
            {
                neighbors.push_back({ nx, ny });
            }
        }

        if (neighbors.empty())
        {
            stack.pop_back();
            continue;
        }

        // Choose a random unvisited neighbor.
        shuffle(neighbors.begin(), neighbors.end(), rng);

        Cell next = neighbors[0];

        // Carve the wall between current and next.
        int wallX = (current.x + next.x) / 2;
        int wallY = (current.y + next.y) / 2;

        grid[wallX][wallY] = 0;
        grid[next.x][next.y] = 0;

        mazeVisited[next.x][next.y] = true;

        stack.push_back(next);
    }

    // Connect top-left corner to the maze.
    grid[0][0] = 0;
    grid[0][1] = 0;
    grid[1][0] = 0;

    // Connect maze to bottom-right corner.
    grid[ROWS - 2][COLS - 1] = 0;
    grid[ROWS - 1][COLS - 1] = 0;
    grid[ROWS - 1][COLS - 2] = 0;

    // Reset search visualization.
    visited.assign(ROWS, vector<bool>(COLS, false));
    finalPath.assign(ROWS, vector<bool>(COLS, false));

    exploredNodes.clear();
    solutionPath.clear();

    exploredIndex = 0;
    pathIndex = 0;

    animationTimer = 0;

    searchFinished = false;
    showPath = false;
    noSolution = false;
}

struct QueueNode
{
    int x, y;
    float fCost;

    bool operator>(const QueueNode& other) const
    {
        return fCost > other.fCost;
    }
};

void aStar()
{
    const int startX = 0;
    const int startY = 0;

    const int goalX = ROWS - 1;
    const int goalY = COLS - 1;

    vector<vector<float>> gCost(
        ROWS, vector<float>(COLS, INFINITY)
    );

    vector<vector<Cell>> parent(
        ROWS, vector<Cell>(COLS, { -1, -1 })
    );

    vector<vector<bool>> closed(
        ROWS, vector<bool>(COLS, false)
    );

    priority_queue<
        QueueNode,
        vector<QueueNode>,
        greater<QueueNode>
    > openList;

    gCost[startX][startY] = 0;

    openList.push({
        startX,
        startY,
        heuristic(startX, startY, goalX, goalY)
        });

    while (!openList.empty())
    {
        QueueNode current = openList.top();
        openList.pop();

        int x = current.x;
        int y = current.y;

        // Ignore outdated queue entries.
        if (closed[x][y])
            continue;

        closed[x][y] = true;

        // Record every node actually explored.
        exploredNodes.push_back({ x, y });

        // Check whether we reached the goal.
        if (x == goalX && y == goalY)
        {
            break;
        }

        // Check neighboring cells.
        for (auto& dir : directions)
        {
            int nx = x + dir[0];
            int ny = y + dir[1];

            // Check boundaries.
            if (nx < 0 || ny < 0 ||
                nx >= ROWS || ny >= COLS)
            {
                continue;
            }

            // Ignore walls and already explored nodes.
            if (grid[nx][ny] == 1 || closed[nx][ny])
                continue;

            float tentativeG = gCost[x][y] + 1;

            // Found a better route.
            if (tentativeG < gCost[nx][ny])
            {
                gCost[nx][ny] = tentativeG;

                parent[nx][ny] = { x, y };

                float h = heuristic(
                    nx, ny, goalX, goalY
                );

                float f = tentativeG + h;

                openList.push({ nx, ny, f });
            }
        }
    }

    // Check whether the goal was reached.
    if (!closed[goalX][goalY])
    {
        noSolution = true;
        searchFinished = true;
        return;
    }

    int x = goalX;
    int y = goalY;

    while (!(x == startX && y == startY))
    {
        solutionPath.push_back({ x, y });

        Cell previous = parent[x][y];

        x = previous.x;
        y = previous.y;
    }

    solutionPath.push_back({ startX, startY });

    reverse(solutionPath.begin(), solutionPath.end());

    // Mark the solution path.
    for (Cell cell : solutionPath)
    {
        finalPath[cell.x][cell.y] = true;
    }

    searchFinished = true;
}

void updateAnimation(float deltaTime)
{
    if (!searchFinished)
        return;

    if (showPath)
        return;

    animationTimer += deltaTime;

    if (animationTimer >= SEARCH_SPEED)
    {
        animationTimer = 0;

        // Display explored nodes one by one.
        if (exploredIndex < (int)exploredNodes.size())
        {
            Cell cell = exploredNodes[exploredIndex];

            visited[cell.x][cell.y] = true;

            exploredIndex++;
        }
        else
        {
            // Once exploration is displayed,
            // start displaying the final path.
            showPath = true;
        }
    }

    if (showPath && pathIndex < (int)solutionPath.size())
    {
        pathIndex++;
    }
}

void drawMaze()
{
    for (int x = 0; x < ROWS; x++)
    {
        for (int y = 0; y < COLS; y++)
        {
            Rectangle cellRect =
            {
                (float)(y * CELL_SIZE),
                (float)(x * CELL_SIZE),
                (float)CELL_SIZE,
                (float)CELL_SIZE
            };

            Color cellColor = WHITE;

            // Walls.
            if (grid[x][y] == 1)
            {
                cellColor = DARKGRAY;
            }

            // Explored nodes.
            else if (visited[x][y])
            {
                cellColor = SKYBLUE;
            }

            // Final solution path.
            if (showPath && finalPath[x][y])
            {
                cellColor = YELLOW;
            }

            // Start.
            if (x == 0 && y == 0)
            {
                cellColor = GREEN;
            }

            // Goal.
            if (x == ROWS - 1 && y == COLS - 1)
            {
                cellColor = RED;
            }

            DrawRectangleRec(cellRect, cellColor);

            DrawRectangleLinesEx(
                cellRect,
                0.5f,
                BLACK
            );
        }
    }
}

void drawUI()
{
    int uiY = ROWS * CELL_SIZE;

    DrawRectangle(
        0,
        uiY,
        SCREEN_WIDTH,
        60,
        Color{ 35, 35, 35, 255 }
    );

    DrawText(
        "R: New Maze",
        10, uiY + 10,
        16, WHITE
    );

    DrawText(
        "SPACE: Skip Animation",
        150, uiY + 10,
        16, WHITE
    );

    DrawText(
        TextFormat(
            "Explored: %i",
            exploredIndex
        ),
        400, uiY + 10,
        16, SKYBLUE
    );

    DrawText(
        TextFormat(
            "Path Length: %i",
            (int)solutionPath.size()
        ),
        560, uiY + 10,
        16, YELLOW
    );

    DrawText(
        "GREEN: Start   RED: Goal",
        10, uiY + 35,
        14, LIGHTGRAY
    );

    DrawText(
        "BLUE: Explored   YELLOW: Path",
        250, uiY + 35,
        14, LIGHTGRAY
    );
}

int main()
{
    InitWindow(
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        "A* Random Maze Solver"
    );

    SetTargetFPS(60);

    generateMaze();

    aStar();

    while (!WindowShouldClose())
    {
        float deltaTime = GetFrameTime();

        // Generate a new maze.
        if (IsKeyPressed(KEY_R))
        {
            generateMaze();
            aStar();
        }

        // Skip the animation.
        if (IsKeyPressed(KEY_SPACE))
        {
            exploredIndex = (int)exploredNodes.size();

            visited.assign(
                ROWS,
                vector<bool>(COLS, true)
            );

            if (noSolution)
            {
                showPath = true;
            }
            else
            {
                showPath = true;
                pathIndex = (int)solutionPath.size();
            }
        }

        updateAnimation(deltaTime);

        BeginDrawing();

        ClearBackground(BLACK);

        drawMaze();

        drawUI();

        EndDrawing();
    }

    CloseWindow();

    return 0;
}