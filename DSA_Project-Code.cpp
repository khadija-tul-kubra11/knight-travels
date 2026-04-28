#include <windows.h>
#include <vector>
#include <queue>
#include <algorithm>
#include <string>

using namespace std;

#define N 8
#define CELL 70
#define TIMER_ID 1

struct Pos {
    int x, y;
    bool operator==(const Pos& other) const {
        return x == other.x && y == other.y;
    }
};

vector<Pos> knightMoves = {
    {2,1},{1,2},{-1,2},{-2,1},
    {-2,-1},{-1,-2},{1,-2},{2,-1}
};

vector<Pos> path;
int stepIndex = 0;
Pos startPos = { 0,0 };
Pos endPos = { 7,7 };
bool isRunning = false;

// Check if cell is in current path
bool isInPath(int x, int y) {
    for (int i = 0; i <= stepIndex && i < (int)path.size(); i++) {
        if (path[i].x == x && path[i].y == y)
            return true;
    }
    return false;
}

// BFS for shortest path
vector<Pos> BFS(Pos start, Pos end) {
    // If start == end, return direct path
    if (start == end) {
        return { start };
    }

    bool visited[N][N] = {};
    Pos parent[N][N];

    // Initialize parent array
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            parent[i][j] = { -1, -1 };
        }
    }

    queue<Pos> q;
    q.push(start);
    visited[start.x][start.y] = true;

    bool found = false;

    while (!q.empty()) {
        Pos cur = q.front();
        q.pop();

        if (cur == end) {
            found = true;
            break;
        }

        for (auto m : knightMoves) {
            int nx = cur.x + m.x;
            int ny = cur.y + m.y;

            if (nx >= 0 && ny >= 0 && nx < N && ny < N && !visited[nx][ny]) {
                visited[nx][ny] = true;
                parent[nx][ny] = cur;
                q.push({ nx, ny });
            }
        }
    }

    vector<Pos> result;
    if (!found) {
        return result; // Empty path if not reachable
    }

    // Reconstruct path
    Pos cur = end;
    while (!(cur == start)) {
        result.push_back(cur);
        cur = parent[cur.x][cur.y];
    }
    result.push_back(start);
    reverse(result.begin(), result.end());

    return result;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static HBRUSH lightBlueBrush = CreateSolidBrush(RGB(173, 216, 230));
    static HBRUSH whiteBrush = (HBRUSH)GetStockObject(WHITE_BRUSH);
    static HBRUSH blackBrush = (HBRUSH)GetStockObject(BLACK_BRUSH);

    switch (msg) {

    case WM_LBUTTONDOWN: {
        int x = LOWORD(lParam) / CELL;
        int y = HIWORD(lParam) / CELL;

        if (x >= 0 && x < N && y >= 0 && y < N) {
            startPos = { x, y };
            path.clear();
            stepIndex = 0;
            isRunning = false;
            InvalidateRect(hwnd, NULL, TRUE);
        }
        break;
    }

    case WM_RBUTTONDOWN: {
        int x = LOWORD(lParam) / CELL;
        int y = HIWORD(lParam) / CELL;

        if (x >= 0 && x < N && y >= 0 && y < N) {
            endPos = { x, y };
            path = BFS(startPos, endPos);

            if (path.empty()) {
                MessageBox(hwnd, L"No path found!", L"Error", MB_OK | MB_ICONINFORMATION);
            }
            else {
                stepIndex = 0;
                isRunning = true;
                SetTimer(hwnd, TIMER_ID, 400, NULL);
                InvalidateRect(hwnd, NULL, TRUE);
            }
        }
        break;
    }

    case WM_TIMER:
        if (isRunning && stepIndex < (int)path.size() - 1) {
            stepIndex++;
            InvalidateRect(hwnd, NULL, TRUE);
        }
        else {
            KillTimer(hwnd, TIMER_ID);
            isRunning = false;
        }
        break;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        // Fill background
        RECT clientRect;
        GetClientRect(hwnd, &clientRect);
        FillRect(hdc, &clientRect, whiteBrush);

        // Draw chess board
        for (int i = 0; i < N; i++) {
            for (int j = 0; j < N; j++) {
                // Alternate colors for chessboard
                HBRUSH cellBrush = ((i + j) % 2 == 0) ? whiteBrush :
                    CreateSolidBrush(RGB(240, 217, 181));

                RECT cellRect = {
                    i * CELL,
                    j * CELL,
                    (i + 1) * CELL,
                    (j + 1) * CELL
                };

                FillRect(hdc, &cellRect, cellBrush);

                // Draw cell border
                FrameRect(hdc, &cellRect, blackBrush);

                if (cellBrush != whiteBrush) {
                    DeleteObject(cellBrush);
                }

                // Highlight path cells
                if (isInPath(i, j)) {
                    RECT pathRect = {
                        i * CELL + 2,
                        j * CELL + 2,
                        (i + 1) * CELL - 2,
                        (j + 1) * CELL - 2
                    };
                    FillRect(hdc, &pathRect, lightBlueBrush);
                }
            }
        }

        // Draw start (GREEN)
        HBRUSH greenBrush = CreateSolidBrush(RGB(0, 180, 0));
        RECT startRect = {
            startPos.x * CELL + 10,
            startPos.y * CELL + 10,
            (startPos.x + 1) * CELL - 10,
            (startPos.y + 1) * CELL - 10
        };
        FillRect(hdc, &startRect, greenBrush);
        DeleteObject(greenBrush);

        // Draw end (RED)
        HBRUSH redBrush = CreateSolidBrush(RGB(220, 0, 0));
        RECT endRect = {
            endPos.x * CELL + 10,
            endPos.y * CELL + 10,
            (endPos.x + 1) * CELL - 10,
            (endPos.y + 1) * CELL - 10
        };
        FillRect(hdc, &endRect, redBrush);
        DeleteObject(redBrush);

        // Draw knight
        if (!path.empty() && stepIndex < (int)path.size()) {
            Pos knightPos = path[stepIndex];

            // Knight circle
            HBRUSH knightBrush = CreateSolidBrush(RGB(0, 120, 215));
            SelectObject(hdc, knightBrush);
            Ellipse(hdc,
                knightPos.x * CELL + 15,
                knightPos.y * CELL + 15,
                (knightPos.x + 1) * CELL - 15,
                (knightPos.y + 1) * CELL - 15);
            DeleteObject(knightBrush);

            // Knight label
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(255, 255, 255));

            HFONT font = CreateFont(24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Arial");
            HFONT oldFont = (HFONT)SelectObject(hdc, font);

            wstring knightText = L"♘";
            TextOutW(hdc,
                knightPos.x * CELL + 25,
                knightPos.y * CELL + 20,
                knightText.c_str(),
                knightText.length());

            SelectObject(hdc, oldFont);
            DeleteObject(font);
        }

        // Display move count
        SetTextColor(hdc, RGB(0, 0, 0));
        HFONT infoFont = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Arial");
        HFONT oldInfoFont = (HFONT)SelectObject(hdc, infoFont);

        wstring infoText = L"Left Click: Start | Right Click: End";
        TextOutW(hdc, 10, N * CELL + 10, infoText.c_str(), infoText.length());

        if (!path.empty()) {
            wstring moveText = L"Moves: " + to_wstring(path.size() - 1);
            TextOutW(hdc, 300, N * CELL + 10, moveText.c_str(), moveText.length());
        }

        SelectObject(hdc, oldInfoFont);
        DeleteObject(infoFont);

        EndPaint(hwnd, &ps);
        break;
    }

    case WM_DESTROY:
        DeleteObject(lightBlueBrush);
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nCmdShow) {

    const wchar_t CLASS_NAME[] = L"KnightTravailsWindow";

    WNDCLASS wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClass(&wc);

    // Calculate window size
    int windowWidth = N * CELL + 20;
    int windowHeight = N * CELL + 80;

    HWND hwnd = CreateWindow(
        CLASS_NAME,
        L"♘ Knight's Travails - BFS Shortest Path",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT,
        windowWidth, windowHeight,
        NULL,
        NULL,
        hInst,
        NULL
    );

    if (!hwnd) {
        return 0;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}