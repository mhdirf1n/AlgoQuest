#include "raylib.h"
#include "graphics/ui.h"
#include "graphics/stack_visualizer.h"
#include "graphics/queue_visualizer.h"
#include "graphics/linked_list_visualizer.h"
#include "graphics/doubly_linked_list_visualizer.h"
#include "graphics/circular_linked_list_visualizer.h"
#include "graphics/binary_tree_visualizer.h"
#include "graphics/avl_visualizer.h"
#include "graphics/heap_visualizer.h"
#include "graphics/graph_visualizer.h"
#include "graphics/sorting_visualizer.h"
#include "graphics/challenge_visualizer.h"
#include "graphics/fx.h"

#include <math.h>
#include <stdio.h>

#define SCREEN_WIDTH 1200
#define SCREEN_HEIGHT 750
#define SIDEBAR_WIDTH 250

typedef struct
{
    const char *name;
    const char *desc;
    const char *tag;
    int accent; /* 0 cyan, 1 hot pink, 2 sunset amber */
    void (*init)(void);
    void (*draw)(void);
} Module;

static const Module modules[] = {
    {"Sorting Visualizer", "Bubble, Selection, Insertion,\nMerge and Quick sort animated", "O(n log n)", 0, SortingVisualizerInit, SortingVisualizerDraw},
    {"Stack Visualizer", "LIFO with push, pop and peek\nplus overflow detection", "O(1) ops", 1, StackVisualizerInit, StackVisualizerDraw},
    {"Queue Visualizer", "Linear vs circular queues with\nFRONT and REAR pointers", "O(1) ops", 0, QueueVisualizerInit, QueueVisualizerDraw},
    {"Linked List", "Nodes, pointers and a live\nmemory layout view", "O(n) search", 1, LinkedListVisualizerInit, LinkedListVisualizerDraw},
    {"Doubly Linked List", "Prev / next links with\nbidirectional arrows", "O(n) search", 0, DLLVisualizerInit, DLLVisualizerDraw},
    {"Circular Linked List", "Tail links back to head,\nreverse and insert anywhere", "O(n) search", 1, CLLVisualizerInit, CLLVisualizerDraw},
    {"Binary Search Tree", "Animated search paths and\nthree traversal orders", "O(h) ops", 0, BSTVisualizerInit, BSTVisualizerDraw},
    {"AVL Tree", "Self-balancing tree with\nlive balance factors", "O(log n)", 1, AVLVisualizerInit, AVLVisualizerDraw},
    {"Heap & Priority Queue", "Min / max heap, tree and\narray views side by side", "O(log n)", 0, HeapVisualizerInit, HeapVisualizerDraw},
    {"Graph Algorithms", "Drag vertices, run BFS and\nDFS step by step", "O(V + E)", 1, GraphVisualizerInit, GraphVisualizerDraw},
    {"AlgoQuest Challenge", "Timed quiz: test what you\nhave learned so far", "10 questions", 2, ChallengeVisualizerInit, ChallengeVisualizerDraw}};

#define MODULE_COUNT ((int)(sizeof(modules) / sizeof(modules[0])))

static int selected = 0; /* 0 = hub (dashboard), 1..MODULE_COUNT = modules */
static float fade = 1.0f;
static float dashT = 0.0f;
static float sideHover[MODULE_COUNT + 1];
static int visited[MODULE_COUNT + 1];
static int visitedCount = 1;
static float bannerT = 99.0f;   /* seconds since the last module switch */
static int bannerNew = 0;
static float introT = 0.0f;
#define INTRO_LENGTH 3.4f

static Color Accent(int id)
{
    switch (id)
    {
    case 0: return C_CYAN;
    case 1: return C_PURPLE;
    default: return C_AMBER;
    }
}

static int HeatStars(void)
{
    /* 1..6 stars: how much of the city (modules) has been explored */
    return 1 + (visitedCount - 1) * 5 / MODULE_COUNT;
}

static void Select(int index)
{
    if (index == selected)
        return;

    selected = index;
    fade = 1.0f;
    bannerT = 0.0f;
    bannerNew = 0;
    FXImpact(0.5f);
    UITriggerShake(1.4f);

    if (index == 0)
        dashT = 0.0f;
    else if (!visited[index])
    {
        visited[index] = 1;
        visitedCount++;
        bannerNew = 1;
    }
}

static void DrawWantedStars(int x, int y, int stars)
{
    float pulse = 0.5f + 0.5f * sinf(UITime() * 6.0f);

    for (int i = 0; i < 6; i++)
    {
        int active = i < stars;
        Color c = active ? UILerpColor(C_AMBER, C_WHITE, pulse * 0.45f) : Fade(C_MUTED, 0.25f);
        Vector2 p = {(float)(x + i * 24), (float)y};

        if (active)
            DrawCircleV(p, 10.0f, Fade(C_AMBER, 0.20f));

        DrawPoly(p, 5, 7.5f, -90.0f, c);
    }
}

/* GTA-style circular radar: sweep line, rings and one blip per explored module */
static void DrawRadar(Vector2 c, float r)
{
    float t = UITime();

    DrawCircleV((Vector2){c.x + 2, c.y + 4}, r, Fade(BLACK, 0.5f));
    DrawCircleV(c, r, (Color){8, 5, 20, 235});
    DrawRing(c, r * 0.66f, r * 0.67f, 0, 360, 40, Fade(C_CYAN, 0.25f));
    DrawRing(c, r * 0.33f, r * 0.34f, 0, 360, 32, Fade(C_CYAN, 0.25f));
    DrawLineEx((Vector2){c.x - r, c.y}, (Vector2){c.x + r, c.y}, 1.0f, Fade(C_CYAN, 0.22f));
    DrawLineEx((Vector2){c.x, c.y - r}, (Vector2){c.x, c.y + r}, 1.0f, Fade(C_CYAN, 0.22f));

    float sweep = fmodf(t * 110.0f, 360.0f);

    for (int k = 0; k < 8; k++)
        DrawCircleSector(c, r - 1.0f, sweep - (k + 1) * 6.0f, sweep - k * 6.0f, 6, Fade(C_GREEN, 0.20f * (1.0f - k / 8.0f)));

    for (int i = 1; i <= MODULE_COUNT; i++)
    {
        if (!visited[i])
            continue;

        float ang = (float)i * 2.399f;
        float rad = r * (0.25f + 0.60f * (float)((i * 7) % 10) / 10.0f);
        Vector2 p = {c.x + cosf(ang) * rad, c.y + sinf(ang) * rad};
        float deg = fmodf(ang * 57.2958f + 360.0f, 360.0f);
        float since = fmodf(sweep - deg + 720.0f, 360.0f);
        float a = UIClampf(1.0f - since / 260.0f, 0.25f, 1.0f);

        DrawCircleV(p, 3.2f, Fade(i == selected ? C_AMBER : C_PURPLE, a));
    }

    DrawCircleV(c, 2.5f, C_WHITE);
    DrawRing(c, r - 1.5f, r, 0, 360, 48, Fade(C_CYAN, 0.9f));
}

static void DrawSidebar(void)
{
    DrawRectangleGradientV(0, 0, SIDEBAR_WIDTH, SCREEN_HEIGHT, (Color){18, 8, 36, 255}, (Color){10, 5, 22, 255});
    DrawLineEx((Vector2){SIDEBAR_WIDTH - 1, 0}, (Vector2){SIDEBAR_WIDTH - 1, SCREEN_HEIGHT}, 2.0f, Fade(C_PURPLE, 0.75f));

    float pulse = 0.5f + 0.5f * sinf(UITime() * 2.5f);
    DrawCircleV((Vector2){46, 36}, 28.0f + 4.0f * pulse, Fade(C_PURPLE, 0.16f));
    DrawCircleV((Vector2){96, 36}, 24.0f + 3.0f * pulse, Fade(C_CYAN, 0.12f));

    DrawText("ALGO", 28, 17, 29, C_CYAN);
    DrawText("QUEST", 107, 17, 29, C_PURPLE);
    DrawText("VI", 206, 14, 18, C_AMBER);
    DrawText("VICE EDITION  //  CINEMATIC FX", 28, 50, 10, C_MUTED);

    Vector2 mouse = GetMousePosition();

    for (int i = 0; i <= MODULE_COUNT; i++)
    {
        const char *name = i == 0 ? "Vice Hub (Dashboard)" : modules[i - 1].name;
        Color accent = i == 0 ? C_AMBER : Accent(modules[i - 1].accent);
        Rectangle b = {16, 76.0f + i * 39.0f, 218, 33};
        int hover = CheckCollisionPointRec(mouse, b);
        int on = selected == i;

        sideHover[i] = UIApproach(sideHover[i], (hover || on) ? 1.0f : 0.0f, 16.0f);

        float slide = sideHover[i] * 7.0f;
        Rectangle r = {b.x + slide, b.y, b.width - slide, b.height};

        if (on || hover)
            DrawRectangleRounded((Rectangle){r.x - 2, r.y - 2, r.width + 4, r.height + 4},
                                 0.28f, 8, Fade(accent, on ? 0.25f : 0.14f * sideHover[i]));

        DrawRectangleRounded(r, 0.25f, 8, on ? Fade(accent, 0.95f) : Fade(C_PANEL2, 0.80f * sideHover[i]));

        if (!on)
            DrawRectangleRounded((Rectangle){b.x, b.y + 6, 4, 21}, 0.5f, 4, Fade(accent, 0.9f * sideHover[i]));

        DrawText(name, (int)r.x + 12, (int)r.y + 10, 13, on ? UITextOn(accent) : (hover ? C_WHITE : C_MUTED));

        if (i > 0 && visited[i] && !on)
            DrawCircleV((Vector2){b.x + b.width - 12, b.y + 16}, 3.0f, Fade(C_GREEN, 0.85f));

        if (hover)
            SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);

        if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            Select(i);
    }

    DrawLine(20, 560, 230, 560, Fade(C_PURPLE, 0.55f));

    DrawText("HEAT LEVEL", 28, 570, 10, C_AMBER);
    DrawWantedStars(36, 594, HeatStars());
    DrawText(TextFormat("MAP %d%%", visitedCount * 100 / (MODULE_COUNT + 1)), 28, 610, 10, C_GREEN);
    DrawText("ESC : Vice Hub", 28, 628, 11, C_MUTED);
    DrawRadar((Vector2){194, 600}, 34.0f);

    DrawText(TextFormat("F1 GFX: %s", FXQualityName()), 28, 654, 11, C_CYAN);
    DrawText(UIReducedMotion() ? "F2 MOTION: REDUCED" : "F2 MOTION: FULL", 28, 670, 11, C_CYAN);

    DrawText("ALGOQUEST VI", 28, 696, 14, C_PURPLE);
    DrawText("LEONIDA ENGINE // RAYLIB", 28, 714, 10, C_MUTED);
    DrawFPS(180, 722);
}

static void DrawDashboard(void)
{
    UIBackground();

    dashT += GetFrameTime();

    /* extruded neon hero title */
    for (int i = 6; i >= 1; i--)
        DrawText("WELCOME TO LEONIDA", 40 + i, 19 + i, 36, Fade((Color){70, 10, 80, 255}, 0.55f));

    DrawText("WELCOME TO LEONIDA", 42, 20, 36, Fade(C_PURPLE, 0.75f));
    DrawText("WELCOME TO LEONIDA", 38, 18, 36, Fade(C_CYAN, 0.75f));
    DrawText("WELCOME TO LEONIDA", 40, 19, 36, C_WHITE);

    DrawText("High-Octane Data Structures & Algorithms Visualizer   |   Cinematic Graphics", 40, 62, 15, C_AMBER);
    DrawRectangleGradientH(40, 86, 520, 3, C_CYAN, Fade(C_PURPLE, 0.0f));

    for (int i = 0; i < MODULE_COUNT; i++)
    {
        const Module *m = &modules[i];
        Color accent = Accent(m->accent);

        float e = UIClampf((dashT - i * 0.045f) * 4.2f, 0.0f, 1.0f);
        e = 1.0f - (1.0f - e) * (1.0f - e);

        int col = i % 3;
        int row = i / 3;
        Rectangle card = {30.0f + col * 300.0f, 108.0f + row * 148.0f + (1.0f - e) * 24.0f, 290, 134};
        int hover = e > 0.99f && CheckCollisionPointRec(GetMousePosition(), card);

        if (hover)
        {
            card.y -= 5;
            SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
            DrawRectangleRounded((Rectangle){card.x - 7, card.y - 7, card.width + 14, card.height + 14}, 0.14f, 8, Fade(accent, 0.16f));
            DrawRectangleRounded((Rectangle){card.x - 3, card.y - 3, card.width + 6, card.height + 6}, 0.12f, 8, Fade(accent, 0.26f));
        }

        DrawRectangleRounded((Rectangle){card.x + 4, card.y + 7, card.width, card.height}, 0.1f, 8, Fade(BLACK, 0.52f * e));
        DrawRectangleRounded(card, 0.1f, 8, Fade(hover ? C_PANEL2 : C_PANEL, 0.80f * e));
        DrawRectangleGradientV((int)card.x + 2, (int)card.y + 2, (int)card.width - 4, 22, Fade(WHITE, 0.07f * e), Fade(WHITE, 0.0f));
        DrawRectangleRoundedLinesEx(card, 0.1f, 8, hover ? 1.8f : 1.1f, Fade(hover ? accent : C_BORDER, e));
        DrawRectangleRounded((Rectangle){card.x + 14, card.y, 70, 4}, 0.5f, 4, Fade(accent, e));

        DrawText(TextFormat("%02d", i + 1), (int)card.x + 234, (int)card.y + 12, 24, Fade(accent, 0.42f * e));
        DrawText(m->name, (int)card.x + 16, (int)card.y + 18, 18, Fade(accent, e));
        DrawText(m->desc, (int)card.x + 16, (int)card.y + 50, 13, Fade(C_WHITE, e));

        Rectangle chip = {card.x + 16, card.y + 100, (float)MeasureText(m->tag, 12) + 18, 22};
        DrawRectangleRounded(chip, 0.5f, 6, Fade(accent, 0.22f * e));
        DrawText(m->tag, (int)chip.x + 9, (int)chip.y + 5, 12, Fade(accent, e));
        DrawText(visited[i + 1] ? "VISITED" : "LAUNCH >", (int)card.x + 210, (int)card.y + 104, 12,
                 Fade(visited[i + 1] ? C_GREEN : (hover ? C_WHITE : C_MUTED), e));

        if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            UISpawnBurst(GetMousePosition(), accent, 24);
            Select(i + 1);
        }
    }

    DrawText("Select any module to launch   |   F1 graphics quality   |   F2 reduced motion", 40, 722, 13, C_MUTED);
}

/* Cinematic letterbox + location title when entering a module */
static void DrawBanner(void)
{
    if (UIReducedMotion() || selected == 0 || bannerT > 2.6f)
        return;

    float in = UIClampf(bannerT * 5.0f, 0.0f, 1.0f);
    float out = UIClampf((2.6f - bannerT) * 4.0f, 0.0f, 1.0f);
    float k = in * out;
    float bar = 36.0f * k;

    DrawRectangle(0, 0, CW, (int)bar, BLACK);
    DrawRectangle(0, CH - (int)bar, CW, (int)bar + 1, BLACK);

    if (k > 0.9f)
    {
        const char *name = modules[selected - 1].name;
        const char *tag = bannerNew ? "NEW DISTRICT DISCOVERED" : "RETURNING TO";
        DrawText(tag, 30, CH - 31, 10, C_AMBER);
        DrawText(name, 30 + MeasureText(tag, 10) + 14, CH - 32, 16, C_WHITE);
    }
}

static void DrawIntro(float t)
{
    float fadeIn = UIClampf(t / 0.6f, 0.0f, 1.0f);
    float fadeOut = UIClampf((INTRO_LENGTH - t) / 0.7f, 0.0f, 1.0f);
    float a = fadeIn * fadeOut;
    float cx = SCREEN_WIDTH * 0.5f;

    DrawRectangleGradientV(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){10, 4, 24, 255}, (Color){58, 16, 74, 255});

    /* setting sun with blinds */
    Vector2 sun = {cx, 360.0f};
    for (int r = 14; r >= 1; r--)
        DrawCircleV(sun, 120.0f + r * 16.0f, Fade(UILerpColor(C_PURPLE, C_AMBER, (float)(14 - r) / 14.0f), 0.022f * a));

    DrawCircleV(sun, 128.0f, Fade(C_AMBER, 0.90f * a));
    DrawCircleSector(sun, 128.0f, 180.0f, 360.0f, 48, Fade((Color){255, 70, 120, 255}, 0.55f * a));

    for (int s = 0; s < 9; s++)
        DrawRectangle((int)(cx - 140), (int)(380 + s * 12), 280, 2 + s, Fade((Color){26, 8, 44, 255}, a));

    DrawRectangle(0, 470, SCREEN_WIDTH, SCREEN_HEIGHT - 470, Fade((Color){14, 5, 28, 255}, a));
    DrawLineEx((Vector2){0, 470}, (Vector2){SCREEN_WIDTH, 470}, 2.0f, Fade(C_PURPLE, 0.8f * a));

    float slide = (1.0f - UIClampf(t / 1.0f, 0.0f, 1.0f));
    slide = slide * slide * 80.0f;

    const char *title = "ALGOQUEST";
    int tw = MeasureText(title, 84);
    int tx = (int)(cx - tw / 2.0f - 30);

    for (int i = 8; i >= 1; i--)
        DrawText(title, tx + i, (int)(150 + slide) + i, 84, Fade((Color){80, 10, 90, 255}, 0.6f * a));

    DrawText(title, tx + 3, (int)(150 + slide) + 2, 84, Fade(C_PURPLE, a));
    DrawText(title, tx - 3, (int)(150 + slide) - 1, 84, Fade(C_CYAN, 0.8f * a));
    DrawText(title, tx, (int)(150 + slide), 84, Fade(C_WHITE, a));
    DrawText("VI", tx + tw + 14, (int)(150 + slide), 84, Fade(C_AMBER, a));

    const char *sub = "VICE EDITION  -  DATA STRUCTURES & ALGORITHMS";
    DrawText(sub, (int)(cx - MeasureText(sub, 18) / 2.0f), 262, 18, Fade(C_WHITE, 0.85f * a));

    /* loading bar */
    float prog = UIClampf(t / (INTRO_LENGTH - 0.5f), 0.0f, 1.0f);
    Rectangle bar = {cx - 220, 600, 440, 8};
    DrawRectangleRounded(bar, 0.5f, 6, Fade((Color){255, 255, 255, 255}, 0.10f * a));
    DrawRectangleRounded((Rectangle){bar.x, bar.y, bar.width * prog, bar.height}, 0.5f, 6, Fade(C_CYAN, a));
    DrawCircleV((Vector2){bar.x + bar.width * prog, bar.y + 4}, 10.0f, Fade(C_CYAN, 0.25f * a));

    static const char *tips[] = {"Tip: press F1 to change graphics quality",
                                 "Tip: press ESC to return to the Vice Hub",
                                 "Tip: right-click two graph vertices to connect them",
                                 "Tip: every module you visit raises your Heat Level"};
    const char *tip = tips[(int)(t * 1.3f) % 4];
    DrawText(tip, (int)(cx - MeasureText(tip, 14) / 2.0f), 622, 14, Fade(C_MUTED, a));
    DrawText("Press any key to skip", (int)(cx - MeasureText("Press any key to skip", 12) / 2.0f), 700, 12, Fade(C_MUTED, 0.6f * a));

    /* animated letterbox */
    float bars = 70.0f * UIClampf((INTRO_LENGTH - t) / 0.5f, 0.0f, 1.0f);
    DrawRectangle(0, 0, SCREEN_WIDTH, (int)bars, BLACK);
    DrawRectangle(0, SCREEN_HEIGHT - (int)bars, SCREEN_WIDTH, (int)bars + 1, BLACK);
}

int main(void)
{
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "AlgoQuest VI - Vice City Edition (Data Structures & Algorithms)");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);

    FXInit(SCREEN_WIDTH, SCREEN_HEIGHT);
    visited[0] = 1;

    for (int i = 0; i < MODULE_COUNT; i++)
        modules[i].init();

    while (!WindowShouldClose())
    {
        UIFrame();
        FXUpdate();

        if (introT < INTRO_LENGTH)
        {
            introT += GetFrameTime();

            if (GetKeyPressed() != 0 || IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                introT = INTRO_LENGTH;
        }
        else
        {
            if (IsKeyPressed(KEY_ESCAPE) && selected != 0)
                Select(0);

            if (IsKeyPressed(KEY_F1))
                FXCycleQuality();

            if (IsKeyPressed(KEY_F2))
            {
                UISetReducedMotion(!UIReducedMotion());
                FXToast(UIReducedMotion() ? "MOTION: REDUCED (no shake / flashes)" : "MOTION: FULL");
            }
        }

        fade = UIApproach(fade, 0.0f, 9.0f);
        bannerT += GetFrameTime();
        Vector2 shake = UIGetShakeOffset();

        BeginDrawing();
        FXBeginScene();

        float sc = FXScale();
        int direct = FXGetQuality() == FX_LOW;

        if (introT < INTRO_LENGTH)
        {
            Camera2D ic = {0};
            ic.zoom = sc;
            BeginMode2D(ic);
            DrawIntro(introT);
            EndMode2D();
        }
        else
        {
            /* content is drawn in a local 950x750 space to the right of the sidebar */
            SetMouseOffset(-SIDEBAR_WIDTH, 0);

            if (direct)
                BeginScissorMode(SIDEBAR_WIDTH, 0, CW, SCREEN_HEIGHT);

            Camera2D cam = {0};
            cam.offset = (Vector2){((float)SIDEBAR_WIDTH + shake.x) * sc, shake.y * sc};
            cam.zoom = sc;
            BeginMode2D(cam);

            if (selected == 0)
                DrawDashboard();
            else
                modules[selected - 1].draw();

            if (direct)
                UIPostProcessOverlay();

            DrawBanner();

            if (fade > 0.01f)
                DrawRectangle(0, 0, CW, CH, Fade(C_BG, fade));

            EndMode2D();

            if (direct)
                EndScissorMode();

            SetMouseOffset(0, 0);

            Camera2D sideCam = {0};
            sideCam.zoom = sc;
            BeginMode2D(sideCam);
            DrawSidebar();
            EndMode2D();
        }

        FXEndScene();
        FXPresent();
        FXDrawToast();
        EndDrawing();
    }

    FXShutdown();
    CloseWindow();
    return 0;
}
