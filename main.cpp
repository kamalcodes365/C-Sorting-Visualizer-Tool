#include <raylib.h>
#include <vector>
#include <algorithm>
#include <random>
#include <chrono>
#include <iostream>
#include <string>
#include <thread>
#include <atomic>

// --- Constants ---
const int SCREEN_WIDTH = 1200;
const int SCREEN_HEIGHT = 800;
const int UI_WIDTH = 300;
const int CANVAS_WIDTH = SCREEN_WIDTH - UI_WIDTH;

// --- Data Structures ---
enum class Algorithm { BUBBLE, SELECTION, INSERTION, MERGE, QUICK };
enum class State { IDLE, RUNNING, PAUSED, FINISHED };

struct SortStats {
    std::atomic<int> comparisons{0};
    std::atomic<int> swaps{0};
    std::atomic<double> timeTaken{0};
};

// --- Global State ---
std::vector<int> data;
std::vector<int> accessColors; // 0: normal, 1: comparing, 2: swapping, 3: sorted, 4: pivot
Algorithm currentAlgo = Algorithm::BUBBLE;
std::atomic<State> currentState{State::IDLE};
std::atomic<int> arraySize{50};
std::atomic<int> speed{50}; 
SortStats stats;
std::thread sortThread;

// --- Helper Functions ---
void GenerateData(int size, std::string type) {
    data.clear();
    accessColors.assign(size, 0);
    for (int i = 0; i < size; i++) data.push_back(i + 1);

    if (type == "random") {
        std::shuffle(data.begin(), data.end(), std::default_random_engine(std::chrono::system_clock::now().time_since_epoch().count()));
    } else if (type == "reverse") {
        std::reverse(data.begin(), data.end());
    }
    stats.comparisons = 0;
    stats.swaps = 0;
    stats.timeTaken = 0;
}

void Wait() {
    while (currentState == State::PAUSED) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    int delay = 101 - speed;
    std::this_thread::sleep_for(std::chrono::milliseconds(delay));
}

// --- Sorting Algorithms ---
void BubbleSort() {
    auto start = std::chrono::high_resolution_clock::now();
    int n = data.size();
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (currentState == State::IDLE) return;
            accessColors[j] = 1; accessColors[j+1] = 1;
            stats.comparisons++;
            Wait();
            if (data[j] > data[j + 1]) {
                accessColors[j] = 2; accessColors[j+1] = 2;
                stats.swaps++;
                std::swap(data[j], data[j + 1]);
                Wait();
            }
            accessColors[j] = 0; accessColors[j+1] = 0;
        }
        accessColors[n - i - 1] = 3;
    }
    accessColors[0] = 3;
    auto end = std::chrono::high_resolution_clock::now();
    stats.timeTaken = std::chrono::duration<double, std::milli>(end - start).count();
    currentState = State::FINISHED;
}

void SelectionSort() {
    auto start = std::chrono::high_resolution_clock::now();
    int n = data.size();
    for (int i = 0; i < n - 1; i++) {
        int min_idx = i;
        for (int j = i + 1; j < n; j++) {
            if (currentState == State::IDLE) return;
            accessColors[j] = 1; accessColors[min_idx] = 1;
            stats.comparisons++;
            Wait();
            if (data[j] < data[min_idx]) {
                accessColors[min_idx] = 0;
                min_idx = j;
                accessColors[min_idx] = 1;
            } else {
                accessColors[j] = 0;
            }
        }
        stats.swaps++;
        std::swap(data[min_idx], data[i]);
        accessColors[min_idx] = 0;
        accessColors[i] = 3;
        Wait();
    }
    accessColors[n-1] = 3;
    auto end = std::chrono::high_resolution_clock::now();
    stats.timeTaken = std::chrono::duration<double, std::milli>(end - start).count();
    currentState = State::FINISHED;
}

void InsertionSort() {
    auto start = std::chrono::high_resolution_clock::now();
    int n = data.size();
    accessColors[0] = 3;
    for (int i = 1; i < n; i++) {
        int key = data[i];
        int j = i - 1;
        accessColors[i] = 2;
        while (j >= 0 && data[j] > key) {
            if (currentState == State::IDLE) return;
            stats.comparisons++;
            stats.swaps++;
            data[j + 1] = data[j];
            accessColors[j] = 1;
            Wait();
            accessColors[j] = 3;
            j = j - 1;
        }
        data[j + 1] = key;
        for(int k=0; k<=i; k++) accessColors[k] = 3;
        Wait();
    }
    auto end = std::chrono::high_resolution_clock::now();
    stats.timeTaken = std::chrono::duration<double, std::milli>(end - start).count();
    currentState = State::FINISHED;
}

// Simplified Merge/Quick for briefness but fully functional
void Merge(int l, int m, int r) {
    int n1 = m - l + 1;
    int n2 = r - m;
    std::vector<int> L(n1), R(n2);
    for (int i = 0; i < n1; i++) L[i] = data[l + i];
    for (int j = 0; j < n2; j++) R[j] = data[m + 1 + j];
    int i = 0, j = 0, k = l;
    while (i < n1 && j < n2) {
        if (currentState == State::IDLE) return;
        stats.comparisons++;
        accessColors[l+i] = 1; accessColors[m+1+j] = 1;
        Wait();
        if (L[i] <= R[j]) { data[k] = L[i]; i++; }
        else { data[k] = R[j]; j++; }
        accessColors[k] = 2; stats.swaps++;
        Wait();
        accessColors[k] = 0;
        k++;
    }
    while (i < n1) { data[k] = L[i]; i++; accessColors[k] = 2; stats.swaps++; Wait(); accessColors[k] = 0; k++; }
    while (j < n2) { data[k] = R[j]; j++; accessColors[k] = 2; stats.swaps++; Wait(); accessColors[k] = 0; k++; }
}

void MergeSort(int l, int r) {
    if (l < r) {
        int m = l + (r - l) / 2;
        MergeSort(l, m);
        MergeSort(m + 1, r);
        Merge(l, m, r);
        if (l == 0 && r == data.size()-1) {
            for(int i=0; i<data.size(); i++) accessColors[i] = 3;
            currentState = State::FINISHED;
        }
    }
}

int Partition(int low, int high) {
    int pivot = data[high];
    accessColors[high] = 4;
    int i = (low - 1);
    for (int j = low; j <= high - 1; j++) {
        if (currentState == State::IDLE) return -1;
        accessColors[j] = 1;
        stats.comparisons++;
        Wait();
        if (data[j] < pivot) {
            i++;
            std::swap(data[i], data[j]);
            stats.swaps++;
            accessColors[i] = 2;
            Wait();
            accessColors[i] = 0;
        }
        accessColors[j] = 0;
    }
    std::swap(data[i + 1], data[high]);
    stats.swaps++;
    accessColors[high] = 0;
    accessColors[i+1] = 3;
    return (i + 1);
}

void QuickSort(int low, int high) {
    if (low <= high) {
        int pi = Partition(low, high);
        if (pi == -1) return;
        QuickSort(low, pi - 1);
        QuickSort(pi + 1, high);
        if (low == 0 && high == data.size()-1) currentState = State::FINISHED;
    }
}

// --- Main UI & Loop ---
void DrawUI() {
    DrawRectangle(CANVAS_WIDTH, 0, UI_WIDTH, SCREEN_HEIGHT, Color{30, 30, 30, 255});
    DrawRectangleLines(CANVAS_WIDTH, 0, UI_WIDTH, SCREEN_HEIGHT, DARKGRAY);
    
    DrawText("SORTING STUDIO", CANVAS_WIDTH + 40, 40, 24, RAYWHITE);
    DrawLine(CANVAS_WIDTH + 40, 75, CANVAS_WIDTH + 260, 75, SKYBLUE);

    DrawText("STATISTICS", CANVAS_WIDTH + 40, 110, 18, SKYBLUE);
    DrawText(TextFormat("Comparisons: %d", (int)stats.comparisons), CANVAS_WIDTH + 40, 140, 18, LIGHTGRAY);
    DrawText(TextFormat("Swaps/Writes: %d", (int)stats.swaps), CANVAS_WIDTH + 40, 170, 18, LIGHTGRAY);
    DrawText(TextFormat("Time: %.2f ms", (double)stats.timeTaken), CANVAS_WIDTH + 40, 200, 18, LIGHTGRAY);

    DrawText("ALGORITHM", CANVAS_WIDTH + 40, 260, 18, SKYBLUE);
    const char* algos[] = {"Bubble Sort", "Selection Sort", "Insertion Sort", "Merge Sort", "Quick Sort"};
    for(int i=0; i<5; i++) {
        Color c = (int)currentAlgo == i ? GOLD : (currentState == State::RUNNING ? GRAY : LIGHTGRAY);
        DrawText(TextFormat("[%d] %s", i+1, algos[i]), CANVAS_WIDTH + 40, 290 + i*30, 18, c);
    }

    DrawText("SETTINGS", CANVAS_WIDTH + 40, 460, 18, SKYBLUE);
    DrawText(TextFormat("Size: %d [UP/DOWN]", (int)arraySize), CANVAS_WIDTH + 40, 490, 18, LIGHTGRAY);
    DrawText(TextFormat("Speed: %d%% [L/R]", (int)speed), CANVAS_WIDTH + 40, 520, 18, LIGHTGRAY);

    DrawText("CONTROLS", CANVAS_WIDTH + 40, 580, 18, SKYBLUE);
    DrawText("[SPACE] Start/Pause", CANVAS_WIDTH + 40, 610, 16, GRAY);
    DrawText("[R] Reset/Shuffle", CANVAS_WIDTH + 40, 640, 16, GRAY);
    
    if (currentState == State::RUNNING) DrawCircle(CANVAS_WIDTH + 20, 45, 8, GREEN);
    else if (currentState == State::PAUSED) DrawCircle(CANVAS_WIDTH + 20, 45, 8, YELLOW);
}

void DrawBars() {
    float barWidth = (float)CANVAS_WIDTH / data.size();
    float heightScale = (float)(SCREEN_HEIGHT - 100) / (float)*std::max_element(data.begin(), data.end());

    for (int i = 0; i < data.size(); i++) {
        Color color = RAYWHITE;
        if (accessColors[i] == 1) color = YELLOW;
        else if (accessColors[i] == 2) color = RED;
        else if (accessColors[i] == 3) color = GREEN;
        else if (accessColors[i] == 4) color = MAGENTA;

        DrawRectangle(i * barWidth, SCREEN_HEIGHT - (data[i] * heightScale), barWidth - 1, data[i] * heightScale, color);
    }
}

int main() {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Interactive Sorting Studio");
    SetTargetFPS(60);

    GenerateData(arraySize, "random");

    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_SPACE)) {
            if (currentState == State::IDLE || currentState == State::FINISHED) {
                currentState = State::RUNNING;
                if (sortThread.joinable()) sortThread.join();
                sortThread = std::thread([&]() {
                    auto start = std::chrono::high_resolution_clock::now();
                    if (currentAlgo == Algorithm::BUBBLE) BubbleSort();
                    else if (currentAlgo == Algorithm::SELECTION) SelectionSort();
                    else if (currentAlgo == Algorithm::INSERTION) InsertionSort();
                    else if (currentAlgo == Algorithm::MERGE) MergeSort(0, data.size()-1);
                    else if (currentAlgo == Algorithm::QUICK) QuickSort(0, data.size()-1);
                    auto end = std::chrono::high_resolution_clock::now();
                    if (currentState != State::IDLE) stats.timeTaken = std::chrono::duration<double, std::milli>(end - start).count();
                });
            } else if (currentState == State::RUNNING) currentState = State::PAUSED;
            else if (currentState == State::PAUSED) currentState = State::RUNNING;
        }

        if (IsKeyPressed(KEY_R)) {
            currentState = State::IDLE;
            if (sortThread.joinable()) sortThread.join();
            GenerateData(arraySize, "random");
        }

        if (currentState != State::RUNNING && currentState != State::PAUSED) {
            if (IsKeyPressed(KEY_ONE)) currentAlgo = Algorithm::BUBBLE;
            if (IsKeyPressed(KEY_TWO)) currentAlgo = Algorithm::SELECTION;
            if (IsKeyPressed(KEY_THREE)) currentAlgo = Algorithm::INSERTION;
            if (IsKeyPressed(KEY_FOUR)) currentAlgo = Algorithm::MERGE;
            if (IsKeyPressed(KEY_FIVE)) currentAlgo = Algorithm::QUICK;
            
            if (IsKeyPressed(KEY_UP) && arraySize < 500) { arraySize += 10; GenerateData(arraySize, "random"); }
            if (IsKeyPressed(KEY_DOWN) && arraySize > 10) { arraySize -= 10; GenerateData(arraySize, "random"); }
        }
        
        if (IsKeyPressed(KEY_RIGHT) && speed < 100) speed += 5;
        if (IsKeyPressed(KEY_LEFT) && speed > 5) speed -= 5;

        BeginDrawing();
        ClearBackground(Color{15, 15, 15, 255});
        DrawBars();
        DrawUI();
        EndDrawing();
    }

    currentState = State::IDLE;
    if (sortThread.joinable()) sortThread.join();
    CloseWindow();
    return 0;
}