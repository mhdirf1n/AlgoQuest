#include "sorting_visualizer.h"
#include "ui.h"
#include "../structures/sorting.h"

#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define INPUT_CAPACITY 180

static int original[SORT_MAX_ITEMS];
static int itemCount = 25;
static char inputText[INPUT_CAPACITY] = "";
static int inputActive = 0;

static SortAlgorithm algo = SORT_BUBBLE;
static SortOrder order = SORT_ASCENDING;
static const SortFrame *frames = NULL;
static int frameCount = 0;
static int cur = 0;
static float timer = 0.0f;
static float speed = 0.55f;
static int playing = 0;
static float sweep = 0.0f;
static int dragSpeed = 0;
static int dragScrub = 0;
static int benchmarkMode = 0;
static int benchmarkReady = 0;
static SortBenchmarkResult benchmarkResults[SORT_ALGORITHM_COUNT];
static UIStatus st;

static const char *names[] = {
    "Bubble Sort", "Selection Sort", "Insertion Sort", "Merge Sort", "Quick Sort"
};
static const char *bestCase[] = {
    "O(n)", "O(n^2)", "O(n)", "O(n log n)", "O(n log n)"
};
static const char *avgCase[] = {
    "O(n^2)", "O(n^2)", "O(n^2)", "O(n log n)", "O(n log n)"
};
static const char *worstCase[] = {
    "O(n^2)", "O(n^2)", "O(n^2)", "O(n log n)", "O(n^2)"
};
static const char *spaceCase[] = {
    "O(1)", "O(1)", "O(1)", "O(n)", "O(log n)"
};
static const char *stableCase[] = {"STABLE", "UNSTABLE", "STABLE", "STABLE", "UNSTABLE"};
static const char *stabilityWhy[] = {
    "Adjacent swaps keep equal items in order.",
    "Selecting a distant minimum can reorder equals.",
    "Only strictly larger items move past the key.",
    "Equal items are taken from the left half first.",
    "Partition swaps can change equal-item order."
};

static void FormatInput(void)
{
    inputText[0] = '\0';

    for (int i = 0; i < itemCount; i++) {
        char part[16];
        snprintf(part, sizeof(part), "%s%d", i == 0 ? "" : ", ", original[i]);

        if (strlen(inputText) + strlen(part) + 1 >= sizeof(inputText))
            break;

        strcat(inputText, part);
    }
}

static void Build(void)
{
    SortGenerate(algo, original, itemCount, order);
    frames = SortGetFrames();
    frameCount = SortGetFrameCount();
    cur = 0;
    timer = 0.0f;
    playing = 0;
    sweep = 0.0f;
}

static void NewArray(void)
{
    itemCount = 25;

    for (int i = 0; i < itemCount; i++)
        original[i] = GetRandomValue(5, 100);

    FormatInput();
    Build();
    UISetStatus(&st, "New random array generated. Press PLAY.", C_CYAN);
}

/* Accepts comma-separated or whitespace-separated positive integers. */
static int ParseCustomArray(const char *text, int output[], int *countOut)
{
    const char *p = text;
    int count = 0;

    while (*p) {
        char *end = NULL;
        long value;

        while (isspace((unsigned char)*p))
            p++;

        if (*p == '\0')
            break;

        if (*p == ',')
            return 0;

        value = strtol(p, &end, 10);
        if (end == p || value < 1 || value > 999 || count >= SORT_MAX_ITEMS)
            return 0;

        output[count++] = (int)value;
        p = end;

        while (isspace((unsigned char)*p))
            p++;

        if (*p == ',') {
            p++;
            while (isspace((unsigned char)*p))
                p++;
            if (*p == '\0' || *p == ',')
                return 0;
        } else if (*p != '\0' && !isdigit((unsigned char)*p)) {
            return 0;
        }
    }

    if (count < 2)
        return 0;

    *countOut = count;
    return 1;
}

static void HandleInput(void)
{
    if (!inputActive)
        return;

    int key = GetCharPressed();

    while (key > 0) {
        if (strlen(inputText) < sizeof(inputText) - 1 &&
            ((key >= '0' && key <= '9') || key == ',' || key == ' ' || key == '\t')) {
            size_t len = strlen(inputText);
            inputText[len] = (char)key;
            inputText[len + 1] = '\0';
        }
        key = GetCharPressed();
    }

    if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && inputText[0]) {
        inputText[strlen(inputText) - 1] = '\0';
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        int values[SORT_MAX_ITEMS];
        int count = 0;

        if (ParseCustomArray(inputText, values, &count)) {
            memcpy(original, values, sizeof(int) * count);
            itemCount = count;
            Build();
            UISetStatus(&st, "Custom array applied successfully.", C_GREEN);
        } else {
            UISetStatus(&st, "Enter 2-30 values (1 to 999), separated by commas or spaces.", C_RED);
        }
        inputActive = 0;
    }
}

static int HasDuplicates(void)
{
    for (int i = 0; i < itemCount; i++)
        for (int j = i + 1; j < itemCount; j++)
            if (original[i] == original[j])
                return 1;
    return 0;
}

static int FinalRunPreservedEqualOrder(void)
{
    if (!frames || frameCount < 1)
        return 0;

    const SortFrame *last = &frames[frameCount - 1];

    for (int i = 1; i < last->itemCount; i++) {
        if (last->values[i] == last->values[i - 1] &&
            last->originalIndex[i] < last->originalIndex[i - 1])
            return 0;
    }

    return 1;
}

static void RunBenchmark(void)
{
    SortBenchmarkAll(original, itemCount, order, benchmarkResults);
    benchmarkReady = 1;
    UISetStatus(&st, "All five algorithms benchmarked on the same input.", C_GREEN);
}

static int GetBestOperationsIndex(void)
{
    int best = 0;
    double bestOperations = benchmarkResults[0].comparisons + benchmarkResults[0].writes;

    for (int i = 1; i < SORT_ALGORITHM_COUNT; i++) {
        double operations = benchmarkResults[i].comparisons + benchmarkResults[i].writes;
        if (operations < bestOperations) {
            bestOperations = operations;
            best = i;
        }
    }
    return best;
}

static void DrawBenchmarkScreen(void)
{
    if (UIButton((Rectangle){750, 96, 170, 38}, "BACK TO VISUALIZER", C_BLUE)) {
        benchmarkMode = 0;
        return;
    }

    UICard((Rectangle){30, 145, 890, 82}, "BENCHMARK CONFIGURATION", C_CYAN);
    DrawText(TextFormat("Input: %d values", itemCount), 52, 174, 16, C_WHITE);
    DrawText(order == SORT_ASCENDING ? "Order: ASCENDING" : "Order: DESCENDING",
             220, 174, 15, C_CYAN);
    DrawText(TextFormat("Runs: %d", SORT_BENCHMARK_RUNS), 410, 174, 14, C_MUTED);
    if (UIButton((Rectangle){675, 165, 225, 42}, "RUN BENCHMARK AGAIN", C_GREEN))
        RunBenchmark();

    if (!benchmarkReady) {
        DrawText("Press RUN BENCHMARK to compare the algorithms.",
                 52, 270, 20, C_WHITE);
        return;
    }

    UICard((Rectangle){30, 240, 890, 300}, "MEASURED PERFORMANCE RESULTS", C_PURPLE);
    DrawText("ALGORITHM", 48, 272, 11, C_MUTED);
    DrawText("COMPARISONS", 205, 272, 11, C_MUTED);
    DrawText("WRITES", 365, 272, 11, C_MUTED);
    DrawText("TIME (us)", 495, 272, 11, C_MUTED);
    DrawText("STABILITY", 610, 272, 11, C_MUTED);
    DrawText("CHECK", 770, 272, 11, C_MUTED);

    int bestIndex = GetBestOperationsIndex();
    for (int i = 0; i < SORT_ALGORITHM_COUNT; i++) {
        int y = 306 + i * 43;
        Color rowColor = i == bestIndex ? C_GREEN : C_WHITE;
        DrawText(names[i], 48, y, 13, rowColor);
        DrawText(TextFormat("%.1f", benchmarkResults[i].comparisons), 220, y, 13, C_WHITE);
        DrawText(TextFormat("%.1f", benchmarkResults[i].writes), 380, y, 13, C_WHITE);
        DrawText(TextFormat("%.3f", benchmarkResults[i].timeMicroseconds), 500, y, 13, C_WHITE);
        DrawText(stableCase[i], 610, y, 12,
                 stableCase[i][0] == 'S' ? C_GREEN : C_AMBER);
        DrawText(benchmarkResults[i].sortedCorrectly ? "PASS" : "FAIL",
                 770, y, 12, benchmarkResults[i].sortedCorrectly ? C_GREEN : C_RED);
        if (i == bestIndex)
            DrawText("BEST OPS", 835, y, 9, C_GREEN);
    }

    UICard((Rectangle){30, 555, 430, 165}, "OPERATION COUNT COMPARISON", C_CYAN);
    double maxOperations = 1.0;
    for (int i = 0; i < SORT_ALGORITHM_COUNT; i++) {
        double total = benchmarkResults[i].comparisons + benchmarkResults[i].writes;
        if (total > maxOperations)
            maxOperations = total;
    }

    for (int i = 0; i < SORT_ALGORITHM_COUNT; i++) {
        int y = 590 + i * 23;
        double total = benchmarkResults[i].comparisons + benchmarkResults[i].writes;
        float width = (float)(total / maxOperations) * 310.0f;
        DrawText(names[i], 45, y, 10, C_WHITE);
        DrawRectangleRounded((Rectangle){150, (float)y + 1, 220, 12}, 0.3f, 5, C_BG);
        DrawRectangleRounded((Rectangle){150, (float)y + 1, width * (220.0f / 310.0f), 12}, 0.3f, 5,
                             i == bestIndex ? C_GREEN : C_CYAN);
        DrawText(TextFormat("%.0f", total), 380, y, 10, C_MUTED);
    }

    UICard((Rectangle){475, 555, 445, 165}, "HOW TO READ THE RESULTS", C_PURPLE);
    DrawText("Bubble / Selection / Insertion: average O(n^2)",
             493, 588, 11, C_WHITE);
    DrawText("Merge: O(n log n) average, O(n) extra space", 
             493, 609, 11, C_WHITE);
    DrawText("Quick: O(n log n) average, O(n^2) worst case", 
             493, 630, 11, C_WHITE);
    DrawText("Stable algorithms: Bubble, Insertion and Merge", 
             493, 651, 11, C_WHITE);
    DrawText(TextFormat("Best operation count: %s", names[bestIndex]),
             493, 682, 12, C_GREEN);
}

void SortingVisualizerInit(void)
{
    algo = SORT_BUBBLE;
    order = SORT_ASCENDING;
    speed = 0.55f;
    inputActive = 0;
    benchmarkMode = 0;
    benchmarkReady = 0;
    NewArray();
}

static float Delay(void)
{
    return 0.40f - speed * 0.385f;
}

void SortingVisualizerDraw(void)
{
    UIBackground();

    if (benchmarkMode) {
        UIHeader("SORTING PERFORMANCE LAB",
                 "Compare all five algorithms using identical input data", C_PURPLE);
        DrawBenchmarkScreen();
        return;
    }

    UIHeader("SORTING ALGORITHMS",
             "Custom arrays, two sorting directions and stability analysis",
             C_CYAN);

    /* Algorithm selector */
    for (int i = 0; i < 5; i++) {
        if (UIButton((Rectangle){30.0f + i * 148.0f, 96, 140, 38},
                     names[i], (int)algo == i ? C_CYAN : C_PANEL2)) {
            algo = (SortAlgorithm)i;
            Build();
            UISetStatus(&st, TextFormat("%s selected. Press PLAY.", names[i]), C_CYAN);
        }
    }

    if (UIButton((Rectangle){780, 96, 140, 38}, "COMPARE ALL", C_PURPLE)) {
        benchmarkMode = 1;
        RunBenchmark();
    }

    /* Custom array input */
    UICard((Rectangle){30, 143, 890, 83}, "CUSTOM ARRAY INPUT", C_CYAN);
    DrawText("values 1-999  |  2 to 30 items  |  commas or spaces", 230, 157, 12, C_MUTED);

    Rectangle inputRect = {42, 181, 485, 34};
    int clickedInput = CheckCollisionPointRec(GetMousePosition(), inputRect) &&
                       IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        inputActive = clickedInput;
    HandleInput();

    DrawRectangleRounded(inputRect, 0.18f, 8, C_BG);
    DrawRectangleRoundedLinesEx(inputRect, 0.18f, 8, inputActive ? 2.0f : 1.0f,
                                inputActive ? C_CYAN : C_BORDER);
    char visibleInput[INPUT_CAPACITY];
    const char *shown = inputText;
    int inputWidth = (int)inputRect.width - 24;

    if (MeasureText(inputText, 17) > inputWidth) {
        size_t start = strlen(inputText);
        while (start > 0 && MeasureText(inputText + start, 17) < inputWidth - 28)
            start--;
        snprintf(visibleInput, sizeof(visibleInput), "...%s", inputText + start + 1);
        shown = visibleInput;
    }

    if (inputText[0] == '\0')
        DrawText("e.g. 45, 12, 89, 23, 5", 54, 190, 15, C_MUTED);
    else
        DrawText(shown, 54, 190, 17, C_WHITE);

    if (inputActive && (UITime() - (int)UITime()) < 0.55f) {
        int cursorX = 54 + MeasureText(shown, inputText[0] ? 17 : 15);
        if (cursorX > inputRect.x + inputRect.width - 10)
            cursorX = (int)(inputRect.x + inputRect.width - 10);
        DrawRectangle(cursorX + 2, 188, 2, 20, C_CYAN);
    }

    if (UIButton((Rectangle){540, 181, 112, 34}, "APPLY ARRAY", C_GREEN)) {
        int values[SORT_MAX_ITEMS];
        int count = 0;

        if (ParseCustomArray(inputText, values, &count)) {
            memcpy(original, values, sizeof(int) * count);
            itemCount = count;
            Build();
            inputActive = 0;
            UISetStatus(&st, "Custom array applied successfully.", C_GREEN);
        } else {
            UISetStatus(&st, "Invalid input: use 2-30 values from 1 to 999.", C_RED);
        }
    }

    if (UIButton((Rectangle){662, 181, 112, 34}, "RANDOM", C_PURPLE)) {
        inputActive = 0;
        NewArray();
    }

    if (UIButton((Rectangle){784, 181, 112, 34}, "CLEAR INPUT", C_RED)) {
        inputText[0] = '\0';
        inputActive = 1;
        UISetStatus(&st, "Input cleared. Enter a new array.", C_AMBER);
    }

    /* Direction and playback controls */
    UICard((Rectangle){30, 235, 890, 58}, NULL, C_BLUE);

    if (UIButton((Rectangle){42, 252, 112, 32}, "ASCENDING", order == SORT_ASCENDING ? C_CYAN : C_PANEL2)) {
        order = SORT_ASCENDING;
        Build();
        UISetStatus(&st, "Ascending order selected.", C_CYAN);
    }

    if (UIButton((Rectangle){160, 252, 118, 32}, "DESCENDING", order == SORT_DESCENDING ? C_CYAN : C_PANEL2)) {
        order = SORT_DESCENDING;
        Build();
        UISetStatus(&st, "Descending order selected.", C_CYAN);
    }

    if (UIButton((Rectangle){296, 252, 105, 32}, playing ? "PAUSE" : "PLAY", C_GREEN)) {
        if (cur >= frameCount - 1) {
            cur = 0;
            sweep = 0.0f;
        }
        playing = !playing;
        UISetStatus(&st, playing ? "Playing animation." : "Paused.",
                    playing ? C_GREEN : C_AMBER);
    }

    if (UIButton((Rectangle){408, 252, 65, 32}, "< STEP", C_BLUE)) {
        if (cur > 0)
            cur--;
        playing = 0;
        sweep = 0.0f;
    }

    if (UIButton((Rectangle){480, 252, 65, 32}, "STEP >", C_BLUE)) {
        if (cur < frameCount - 1)
            cur++;
        playing = 0;
    }

    if (UIButton((Rectangle){552, 252, 78, 32}, "RESET", C_RED)) {
        cur = 0;
        playing = 0;
        timer = 0.0f;
        sweep = 0.0f;
        UISetStatus(&st, "Animation reset.", C_AMBER);
    }

    Rectangle speedTrack = {690, 264, 190, 7};
    Rectangle speedHit = {speedTrack.x - 10, speedTrack.y - 12,
                          speedTrack.width + 20, speedTrack.height + 24};
    DrawText("SPEED", 640, 258, 12, C_MUTED);

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
        CheckCollisionPointRec(GetMousePosition(), speedHit))
        dragSpeed = 1;
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        dragSpeed = 0;
    if (dragSpeed)
        speed = UIClampf((GetMousePosition().x - speedTrack.x) / speedTrack.width, 0.0f, 1.0f);

    DrawRectangleRounded(speedTrack, 0.5f, 6, C_BG);
    DrawRectangleRounded((Rectangle){speedTrack.x, speedTrack.y,
                                     speedTrack.width * speed, speedTrack.height},
                         0.5f, 6, C_CYAN);
    DrawCircleV((Vector2){speedTrack.x + speedTrack.width * speed,
                          speedTrack.y + 3.5f}, 6, C_WHITE);

    /* Playback progression */
    if (playing) {
        timer += GetFrameTime();

        while (timer >= Delay() && playing) {
            timer -= Delay();

            if (cur < frameCount - 1)
                cur++;
            else {
                playing = 0;
                UISpawnBurst((Vector2){475, 420}, C_GREEN, 45);
                UISpawnBurst((Vector2){320, 400}, C_CYAN, 30);
                UISpawnBurst((Vector2){630, 400}, C_PURPLE, 30);
                UITriggerShake(4.0f);
                UISetStatus(&st, "Sorting completed! Vice City celebration burst.", C_GREEN);
            }
        }
    }

    if (cur >= frameCount - 1)
        sweep += GetFrameTime() * 50.0f;

    if (!frames || frameCount < 1)
        return;

    const SortFrame *f = &frames[cur];

    /* Array bars */
    Rectangle area = {30, 302, 890, 263};
    UICard(area, "LIVE ARRAY VISUALIZATION", C_CYAN);
    DrawText("AMBER: active item", 520, 310, 11, C_AMBER);
    DrawText("PURPLE: compared item", 675, 310, 11, C_PURPLE);

    int maxValue = 1;
    for (int i = 0; i < itemCount; i++)
        if (original[i] > maxValue)
            maxValue = original[i];

    float gap = itemCount > 22 ? 3.0f : 6.0f;
    float barW = (area.width - 52.0f - (itemCount - 1) * gap) / itemCount;
    float baseY = 522.0f;
    float maxH = 166.0f;

    for (int i = 0; i < itemCount; i++) {
        float x = area.x + 26.0f + i * (barW + gap);
        float h = (float)f->values[i] / (float)maxValue * maxH;
        Color c = C_CYAN;

        if (cur >= frameCount - 1)
            c = (float)i < sweep ? C_GREEN : C_CYAN;
        else if (i == f->activeA)
            c = C_AMBER;
        else if (i == f->activeB)
            c = C_PURPLE;

        if (i == f->activeA || i == f->activeB)
        {
            DrawRectangleRounded((Rectangle){x - 5, baseY - h - 6, barW + 10, h + 12},
                                 0.25f, 6, Fade(c, 0.18f));
            DrawRectangleRounded((Rectangle){x - 2, baseY - h - 3, barW + 4, h + 6},
                                 0.2f, 6, Fade(c, 0.30f));
        }

        /* Neon floor reflection */
        DrawRectangleGradientV((int)x, (int)baseY + 2, (int)barW,
                               (int)(h * 0.22f), Fade(c, 0.22f), Fade(c, 0.0f));

        DrawRectangleGradientV((int)x, (int)(baseY - h), (int)barW,
                               (int)h, c, Fade(UILerpColor(c, C_PURPLE, 0.45f), 0.55f));
        DrawRectangleRoundedLinesEx((Rectangle){x, baseY - h, barW, h},
                                    0.15f, 4, 1.2f, Fade(WHITE, 0.32f));

        char valueLabel[16];
        snprintf(valueLabel, sizeof(valueLabel), "%d", f->values[i]);
        int font = itemCount > 22 ? 9 : 11;
        DrawText(valueLabel,
                 (int)(x + barW / 2 - MeasureText(valueLabel, font) / 2.0f),
                 (int)baseY + 5, font, C_WHITE);

        char originLabel[16];
        snprintf(originLabel, sizeof(originLabel), "#%d", f->originalIndex[i] + 1);
        DrawText(originLabel,
                 (int)(x + barW / 2 - MeasureText(originLabel, 9) / 2.0f),
                 (int)baseY + 19, 9, C_MUTED);
    }

    DrawLine((int)area.x + 15, (int)baseY, (int)(area.x + area.width - 15),
             (int)baseY, Fade(C_MUTED, 0.5f));
    DrawText("Small # labels show each value's original position (used for stability checking).",
             48, 553, 10, C_MUTED);

    /* Statistics and scrubber */
    UICard((Rectangle){30, 580, 440, 150}, "LIVE STATISTICS", C_CYAN);
    DrawText(TextFormat("Comparisons: %d", f->comparisons), 54, 610, 17, C_WHITE);
    DrawText(TextFormat("Writes / swaps: %d", f->writes), 54, 636, 17, C_WHITE);
    DrawText(TextFormat("Items: %d     Frame: %d / %d", itemCount, cur + 1, frameCount),
             54, 662, 15, C_CYAN);

    Rectangle scrub = {54, 702, 390, 9};
    Rectangle scrubHit = {scrub.x, scrub.y - 10, scrub.width, scrub.height + 20};
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
        CheckCollisionPointRec(GetMousePosition(), scrubHit))
        dragScrub = 1;
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        dragScrub = 0;
    if (dragScrub && frameCount > 1) {
        cur = (int)(UIClampf((GetMousePosition().x - scrub.x) / scrub.width,
                             0.0f, 1.0f) * (frameCount - 1) + 0.5f);
        playing = 0;
        sweep = 0.0f;
    }

    DrawRectangleRounded(scrub, 0.5f, 6, C_BG);
    if (frameCount > 1)
        DrawRectangleRounded((Rectangle){scrub.x, scrub.y,
                                         scrub.width * cur / (frameCount - 1),
                                         scrub.height}, 0.5f, 6, C_GREEN);

    /* Complexity and stability */
    UICard((Rectangle){480, 580, 440, 150}, "COMPLEXITY & STABILITY", C_PURPLE);
    DrawText(names[algo], 504, 606, 16, C_PURPLE);
    DrawText(TextFormat("Best %s | Avg %s | Worst %s",
                        bestCase[algo], avgCase[algo], worstCase[algo]),
             504, 632, 13, C_WHITE);
    DrawText(TextFormat("Space: %s", spaceCase[algo]), 504, 654, 13, C_WHITE);

    int duplicates = HasDuplicates();
    int preserved = FinalRunPreservedEqualOrder();
    DrawText(TextFormat("Algorithm: %s", stableCase[algo]), 650, 654, 13,
             algo == SORT_SELECTION || algo == SORT_QUICK ? C_AMBER : C_GREEN);

    if (duplicates) {
        DrawText(TextFormat("This run: equal-value order %s",
                            preserved ? "PRESERVED" : "CHANGED"),
                 504, 677, 12, preserved ? C_GREEN : C_AMBER);
    } else {
        DrawText("This run: no duplicates to verify.", 504, 677, 12, C_MUTED);
    }

    DrawText(stabilityWhy[algo], 504, 699, 11, C_MUTED);
    DrawText(st.text, 504, 715, 11, st.color);
}
