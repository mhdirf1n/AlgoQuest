#include "ui.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct
{
    int key;
    float hover;
    float press;
} WidgetState;

#define MAX_WIDGETS 192
static WidgetState widgets[MAX_WIDGETS];
static int widgetCount = 0;
static float gTime = 0.0f;

/* Ambient bokeh & floating embers */
typedef struct
{
    float x, y, speed, radius, phase;
    int colorType;
} Particle;

#define PARTICLES 85
static Particle particles[PARTICLES];
static int particlesReady = 0;

/* Interactive burst sparks */
typedef struct
{
    float x, y, vx, vy, life, maxLife, radius;
    Color color;
} Spark;

#define MAX_SPARKS 220
static Spark sparks[MAX_SPARKS];

/* Screen shake & chromatic aberration pulse */
static int reducedMotion = 0;
static float shakeMag = 0.0f;
static float flashAlpha = 0.0f;
static Color flashColor = {255, 42, 133, 255};

void UITriggerShake(float amount)
{
    if (reducedMotion)
        return;

    if (amount > shakeMag)
        shakeMag = amount;
}

Vector2 UIGetShakeOffset(void)
{
    if (shakeMag <= 0.05f)
        return (Vector2){0.0f, 0.0f};
    float angle = (float)GetRandomValue(0, 628) / 100.0f;
    return (Vector2){cosf(angle) * shakeMag, sinf(angle) * shakeMag};
}

void UISpawnBurst(Vector2 pos, Color color, int count)
{
    int spawned = 0;
    for (int i = 0; i < MAX_SPARKS && spawned < count; i++)
    {
        if (sparks[i].life <= 0.0f)
        {
            float ang = (float)GetRandomValue(0, 6283) / 1000.0f;
            float spd = (float)GetRandomValue(45, 240);
            sparks[i].x = pos.x;
            sparks[i].y = pos.y;
            sparks[i].vx = cosf(ang) * spd;
            sparks[i].vy = sinf(ang) * spd - 35.0f;
            sparks[i].maxLife = (float)GetRandomValue(35, 85) / 100.0f;
            sparks[i].life = sparks[i].maxLife;
            sparks[i].radius = (float)GetRandomValue(18, 42) / 10.0f;
            sparks[i].color = color;
            spawned++;
        }
    }
}

void UIFrame(void)
{
    float dt = GetFrameTime();
    if (dt > 0.05f) dt = 0.05f;
    gTime += dt;
    shakeMag = UIApproach(shakeMag, 0.0f, 18.0f);
    flashAlpha = UIApproach(flashAlpha, 0.0f, 4.5f);
    SetMouseCursor(MOUSE_CURSOR_DEFAULT);

    for (int i = 0; i < MAX_SPARKS; i++)
    {
        if (sparks[i].life > 0.0f)
        {
            sparks[i].x += sparks[i].vx * dt;
            sparks[i].y += sparks[i].vy * dt;
            sparks[i].vy += 220.0f * dt; /* subtle gravity */
            sparks[i].vx *= (1.0f - 2.2f * dt);
            sparks[i].life -= dt;
        }
    }
}

float UITime(void) { return gTime; }

float UIApproach(float current, float target, float speed)
{
    float k = 1.0f - expf(-speed * GetFrameTime());
    return current + (target - current) * k;
}

float UIClampf(float v, float lo, float hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

Color UILerpColor(Color a, Color b, float t)
{
    t = UIClampf(t, 0.0f, 1.0f);
    return (Color){(unsigned char)(a.r + (b.r - a.r) * t),
                   (unsigned char)(a.g + (b.g - a.g) * t),
                   (unsigned char)(a.b + (b.b - a.b) * t),
                   (unsigned char)(a.a + (b.a - a.a) * t)};
}

Color UITextOn(Color c)
{
    float l = 0.299f * c.r + 0.587f * c.g + 0.114f * c.b;
    return l > 145.0f ? (Color){14, 8, 28, 255} : C_WHITE;
}

static WidgetState *GetWidget(Rectangle r)
{
    int key = (int)r.x * 100003 + (int)r.y * 31 + (int)r.width;

    for (int i = 0; i < widgetCount; i++)
        if (widgets[i].key == key)
            return &widgets[i];

    if (widgetCount < MAX_WIDGETS)
    {
        widgets[widgetCount].key = key;
        widgets[widgetCount].hover = 0.0f;
        widgets[widgetCount].press = 0.0f;
        return &widgets[widgetCount++];
    }

    return &widgets[0];
}

static void DrawPalmSilhouette(float bx, float by, float scale, float sway)
{
    Color sil = (Color){10, 5, 22, 195};
    /* Curved trunk */
    Vector2 p0 = {bx, by};
    Vector2 p1 = {bx + 12.0f * scale + sway * 4.0f, by - 55.0f * scale};
    Vector2 p2 = {bx + 28.0f * scale + sway * 9.0f, by - 115.0f * scale};
    DrawLineEx(p0, p1, 7.0f * scale, sil);
    DrawLineEx(p1, p2, 4.5f * scale, sil);

    /* Fronds */
    float angles[6] = {-2.6f, -2.0f, -1.2f, -0.4f, 0.2f, 0.7f};
    float lengths[6] = {46.0f, 54.0f, 42.0f, 52.0f, 48.0f, 38.0f};
    for (int f = 0; f < 6; f++)
    {
        float a = angles[f] + sway * 0.08f;
        float len = lengths[f] * scale;
        Vector2 mid = {p2.x + cosf(a) * len * 0.55f, p2.y + sinf(a) * len * 0.55f - 6.0f * scale};
        Vector2 tip = {p2.x + cosf(a) * len, p2.y + sinf(a) * len + 12.0f * scale};
        DrawLineEx(p2, mid, 3.2f * scale, sil);
        DrawLineEx(mid, tip, 2.0f * scale, sil);
    }
}


/* ------------------------------------------------------------------ */
/*  Cinematic city backdrop: skyline, stars, clouds, traffic, lights   */
/* ------------------------------------------------------------------ */

#define BLDGS 62

typedef struct
{
    float x, w, h;
    int layer;
    unsigned seed;
} Bldg;

static Bldg bld[BLDGS];
static int bldReady = 0;

void UISetReducedMotion(int on)
{
    reducedMotion = on ? 1 : 0;
    if (reducedMotion)
    {
        shakeMag = 0.0f;
        flashAlpha = 0.0f;
    }
}

int UIReducedMotion(void) { return reducedMotion; }

static unsigned HashU(unsigned x)
{
    x ^= x >> 16;
    x *= 0x7feb352dU;
    x ^= x >> 15;
    x *= 0x846ca68bU;
    x ^= x >> 16;
    return x;
}

static float Rand01(unsigned s) { return (float)(HashU(s) & 0xFFFFFFu) / 16777215.0f; }

static void BuildCity(void)
{
    static const int counts[3] = {26, 22, 14};
    static const float minH[3] = {40.0f, 60.0f, 90.0f};
    static const float maxH[3] = {110.0f, 170.0f, 235.0f};
    int n = 0;

    for (int layer = 0; layer < 3; layer++)
        for (int i = 0; i < counts[layer] && n < BLDGS; i++)
        {
            unsigned sd = (unsigned)(layer * 1000 + i * 7 + 11);
            bld[n].layer = layer;
            bld[n].seed = sd;
            bld[n].w = 22.0f + Rand01(sd * 3u) * (26.0f + layer * 14.0f);
            bld[n].h = minH[layer] + Rand01(sd * 5u) * (maxH[layer] - minH[layer]);
            bld[n].x = (float)i * ((float)CW / (float)counts[layer]) + Rand01(sd * 9u) * 18.0f - 10.0f;
            n++;
        }

    bldReady = 1;
}

/* DrawTriangle culls clockwise triangles, so order the corners first. */
static void DrawTri(Vector2 a, Vector2 b, Vector2 c, Color col)
{
    float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);

    if (cross > 0.0f)
        DrawTriangle(a, c, b, col);
    else
        DrawTriangle(a, b, c, col);
}

static void DrawStarsAndClouds(void)
{
    for (int i = 0; i < 70; i++)
    {
        unsigned sd = (unsigned)(i * 53 + 7);
        float x = Rand01(sd) * CW;
        float y = Rand01(sd * 3u) * 250.0f;
        float tw = 0.35f + 0.65f * (0.5f + 0.5f * sinf(gTime * (0.8f + Rand01(sd * 5u) * 2.0f) + (float)i));
        DrawCircleV((Vector2){x, y}, 0.7f + Rand01(sd * 7u) * 0.9f, Fade(C_WHITE, 0.55f * tw));
    }

    for (int k = 0; k < 5; k++)
    {
        float speed = 5.0f + k * 3.0f;
        float cx = fmodf(gTime * speed + k * 230.0f, CW + 400.0f) - 200.0f;
        float cy = 130.0f + k * 34.0f;

        for (int b = 0; b < 3; b++)
        {
            float ox = (b - 1) * 90.0f;
            DrawEllipse((int)(cx + ox), (int)cy, 120.0f - b * 10.0f, 13.0f + b * 3.0f, Fade(C_PURPLE, 0.055f));
            DrawEllipse((int)(cx + ox), (int)(cy + 8), 100.0f, 6.0f, Fade(C_AMBER, 0.045f));
        }
    }
}

static void DrawSearchlight(float hy)
{
    float a = -1.5708f + sinf(gTime * 0.45f) * 0.55f;
    Vector2 base = {CW * 0.14f, hy};

    BeginBlendMode(BLEND_ADDITIVE);

    for (int k = 0; k < 4; k++)
    {
        float spread = 0.020f + k * 0.018f;
        float len = 560.0f;
        Vector2 p1 = {base.x + cosf(a - spread) * len, base.y + sinf(a - spread) * len};
        Vector2 p2 = {base.x + cosf(a + spread) * len, base.y + sinf(a + spread) * len};
        DrawTri(base, p1, p2, Fade(C_WHITE, 0.030f));
    }

    EndBlendMode();
}

static void DrawCityscape(float hy)
{
    static const Color body[3] = {{44, 17, 70, 255}, {32, 12, 55, 255}, {20, 8, 38, 255}};
    float t = gTime;

    if (!bldReady)
        BuildCity();

    for (int layer = 0; layer < 3; layer++)
    {
        if (layer == 2)
        {
            /* atmospheric haze between the far and near rows */
            DrawRectangleGradientV(0, (int)hy - 90, CW, 90, Fade(C_PURPLE, 0.0f), Fade(C_PURPLE, 0.20f));
        }

        for (int i = 0; i < BLDGS; i++)
        {
            const Bldg *b = &bld[i];

            if (b->layer != layer)
                continue;

            float top = hy - b->h;
            DrawRectangle((int)b->x, (int)top, (int)b->w, (int)b->h + 1, body[layer]);
            DrawRectangle((int)b->x, (int)top, 2, (int)b->h, Fade(C_PURPLE, 0.30f - layer * 0.07f));
            DrawRectangle((int)b->x, (int)top, (int)b->w, 1, Fade(C_CYAN, 0.18f - layer * 0.04f));

            int cols = (int)((b->w - 6.0f) / 7.0f);
            int rows = (int)((b->h - 10.0f) / 9.0f);

            for (int r = 0; r < rows; r++)
                for (int c = 0; c < cols; c++)
                {
                    unsigned hs = HashU(b->seed * 131u + (unsigned)(r * 17 + c));
                    float on = (float)(hs & 0xFFFF) / 65535.0f;
                    int slot = (int)(t * 0.22f + (float)((hs >> 16) & 0xFF) / 25.0f);
                    float flick = (float)(HashU(hs + (unsigned)slot) & 0xFF) / 255.0f;

                    if (on > 0.34f && !(on > 0.30f && flick > 0.9f))
                        continue;

                    float pick = (float)((hs >> 8) & 0xFF) / 255.0f;
                    Color wc = pick < 0.58f ? C_AMBER : (pick < 0.84f ? C_CYAN : C_PURPLE);

                    DrawRectangle((int)(b->x + 4 + c * 7), (int)(top + 6 + r * 9), 3, 4,
                                  Fade(wc, 0.40f + 0.20f * (float)layer));
                }

            if (b->h > 150.0f && b->seed % 3u == 0u)
            {
                float blink = sinf(t * 3.0f + (float)b->seed);

                if (blink > 0.1f)
                {
                    BeginBlendMode(BLEND_ADDITIVE);
                    DrawCircleV((Vector2){b->x + b->w * 0.5f, top - 3.0f}, 7.0f, Fade(C_RED, 0.22f * blink));
                    EndBlendMode();
                    DrawCircleV((Vector2){b->x + b->w * 0.5f, top - 3.0f}, 2.0f, Fade(C_RED, 0.95f));
                }
            }
        }
    }
}

static void DrawTrafficAndGlow(float hy, Vector2 sunPos)
{
    float t = gTime;

    BeginBlendMode(BLEND_ADDITIVE);

    /* wet-asphalt reflection of the sun */
    for (int i = 0; i < 15; i++)
    {
        float k = (float)i / 15.0f;
        float w = 120.0f * (1.0f - k) * (0.65f + 0.35f * sinf(t * 2.2f + (float)i));
        DrawRectangle((int)(sunPos.x - w * 0.5f), (int)(hy + 5.0f + (float)i * (float)i * 0.9f), (int)w,
                      2 + i / 4, Fade(C_AMBER, 0.20f * (1.0f - k)));
    }

    /* cars on the avenue: white headlights one way, red tail-lights the other */
    for (int k = 0; k < 9; k++)
    {
        float lane = hy + 14.0f + (float)(k * k) * 1.5f;
        float speed = 36.0f + (float)k * 20.0f;
        float dir = (k % 2) ? 1.0f : -1.0f;
        float x = fmodf(t * speed + (float)k * 151.0f, CW + 160.0f);
        float size = 1.6f + (float)k * 0.6f;
        Color c = dir > 0.0f ? (Color){255, 238, 200, 255} : C_RED;

        if (dir < 0.0f)
            x = CW + 80.0f - x;
        else
            x -= 80.0f;

        DrawLineEx((Vector2){x - dir * size * 16.0f, lane}, (Vector2){x, lane}, size * 0.7f, Fade(c, 0.30f));
        DrawCircleV((Vector2){x, lane}, size * 5.5f, Fade(c, 0.09f));
        DrawCircleV((Vector2){x, lane}, size * 1.6f, Fade(c, 0.85f));
    }

    /* sun lens flare + anamorphic streak */
    DrawRectangleGradientH((int)sunPos.x - 280, (int)sunPos.y - 1, 280, 3, Fade(C_AMBER, 0.0f), Fade(C_AMBER, 0.20f));
    DrawRectangleGradientH((int)sunPos.x, (int)sunPos.y - 1, 280, 3, Fade(C_AMBER, 0.20f), Fade(C_AMBER, 0.0f));

    Vector2 center = {CW * 0.5f, CH * 0.5f};
    static const float ghost[4] = {0.38f, 0.62f, 0.92f, 1.35f};
    static const float ghostR[4] = {16.0f, 28.0f, 11.0f, 36.0f};

    for (int i = 0; i < 4; i++)
    {
        Vector2 g = {sunPos.x + (center.x - sunPos.x) * ghost[i], sunPos.y + (center.y - sunPos.y) * ghost[i]};
        Color gc = i % 2 ? C_CYAN : C_PURPLE;
        DrawCircleV(g, ghostR[i], Fade(gc, 0.035f));
        DrawRing(g, ghostR[i] * 0.86f, ghostR[i], 0.0f, 360.0f, 36, Fade(gc, 0.07f));
    }

    EndBlendMode();
}

void UIBackground(void)
{
    if (!particlesReady)
    {
        for (int i = 0; i < PARTICLES; i++)
        {
            particles[i].x = (float)GetRandomValue(0, CW);
            particles[i].y = (float)GetRandomValue(0, CH);
            particles[i].speed = 10.0f + (float)GetRandomValue(0, 28);
            particles[i].radius = 1.2f + (float)GetRandomValue(0, 26) / 10.0f;
            particles[i].phase = (float)GetRandomValue(0, 628) / 100.0f;
            particles[i].colorType = i % 3;
        }
        particlesReady = 1;
    }

    /* 1. Multi-stop Leonida / Vice City Dusk Sky Gradient */
    DrawRectangleGradientV(0, 0, CW, CH / 2, (Color){12, 6, 26, 255}, (Color){44, 14, 62, 255});
    DrawRectangleGradientV(0, CH / 2, CW, CH / 2, (Color){44, 14, 62, 255}, (Color){22, 10, 38, 255});

    DrawStarsAndClouds();

    /* 2. Outrun / Vice Sunset Sun Orb on Horizon */
    Vector2 sunPos = {CW - 170.0f, 220.0f};
    for (int r = 12; r >= 1; r--)
    {
        Color glowC = UILerpColor(C_PURPLE, C_AMBER, (float)(12 - r) / 12.0f);
        DrawCircleV(sunPos, 65.0f + r * 14.0f, Fade(glowC, 0.018f));
    }
    /* radial gradient built from layered circles: DrawCircleGradient() changed
       its signature between raylib versions, so it is avoided on purpose */
    for (int g = 0; g < 14; g++)
    {
        float k = (float)g / 13.0f;
        DrawCircleV(sunPos, 72.0f * (1.0f - k * 0.92f),
                    UILerpColor(Fade(C_PURPLE, 0.06f), Fade(C_AMBER, 0.22f), k * k));
    }

    /* Horizontal sunset scan-stripes across the sun */
    for (int s = 0; s < 7; s++)
    {
        float sy = sunPos.y + 8.0f + s * 9.0f;
        DrawRectangle((int)(sunPos.x - 75.0f), (int)sy, 150, 2 + s / 2, Fade((Color){26, 10, 44, 255}, 0.55f));
    }

    DrawSearchlight(470.0f);
    DrawCityscape(470.0f);

    /* 3. Subtle Perspective Neon Horizon Grid */
    float horizonY = 470.0f;
    DrawLineEx((Vector2){0, horizonY}, (Vector2){CW, horizonY}, 1.5f, Fade(C_PURPLE, 0.25f));
    float scrollGrid = fmodf(gTime * 28.0f, 40.0f);
    for (int i = 0; i < 8; i++)
    {
        float t = ((float)i * 40.0f + scrollGrid) / 320.0f;
        float gy = horizonY + t * t * (CH - horizonY);
        DrawLine(0, (int)gy, CW, (int)gy, Fade(C_CYAN, 0.08f * t));
    }
    for (int gx = -CW; gx <= CW * 2; gx += 95)
    {
        DrawLineEx((Vector2){CW * 0.5f + (gx - CW * 0.5f) * 0.25f, horizonY},
                   (Vector2){(float)gx, (float)CH}, 1.0f, Fade(C_PURPLE, 0.09f));
    }

    DrawTrafficAndGlow(470.0f, sunPos);

    /* 4. Tropical Palm Silhouettes */
    float sway = sinf(gTime * 1.1f);
    DrawPalmSilhouette(CW - 95.0f, (float)CH, 1.35f, sway);
    DrawPalmSilhouette(CW - 42.0f, (float)CH, 0.95f, sway * 1.2f);
    DrawPalmSilhouette(24.0f, (float)CH, 0.85f, -sway * 0.8f);

    /* 5. Atmospheric Bokeh & Neon Embers */
    float dt = GetFrameTime();
    for (int i = 0; i < PARTICLES; i++)
    {
        Particle *p = &particles[i];
        p->y -= p->speed * dt;
        if (p->y < -10.0f)
        {
            p->y = CH + 10.0f;
            p->x = (float)GetRandomValue(0, CW);
        }

        float a = 0.30f + 0.25f * sinf(gTime * 2.1f + p->phase);
        Color pc = p->colorType == 0 ? C_CYAN : (p->colorType == 1 ? C_PURPLE : C_AMBER);
        Vector2 pos = {p->x + sinf(gTime * 0.8f + p->phase) * 14.0f, p->y};

        DrawCircleV(pos, p->radius * 2.4f, Fade(pc, a * 0.14f));
        DrawCircleV(pos, p->radius, Fade(pc, a * 0.75f));
    }

    /* 6. Interactive Burst Sparks */
    for (int i = 0; i < MAX_SPARKS; i++)
    {
        if (sparks[i].life > 0.0f)
        {
            float alpha = UIClampf(sparks[i].life / sparks[i].maxLife, 0.0f, 1.0f);
            Vector2 sp = {sparks[i].x, sparks[i].y};
            DrawCircleV(sp, sparks[i].radius * 2.2f, Fade(sparks[i].color, alpha * 0.25f));
            DrawCircleV(sp, sparks[i].radius * alpha, Fade(C_WHITE, alpha));
        }
    }
}

void UIPostProcessOverlay(void)
{
    /* Subtle CRT / Ray-traced Scanline & Cinematic Vignette */
    for (int y = 0; y < CH; y += 4)
        DrawRectangle(0, y, CW, 1, Fade(BLACK, 0.07f));

    /* Top and bottom cinematic light bleed */
    DrawRectangleGradientV(0, 0, CW, 18, Fade(C_PURPLE, 0.14f), Fade(C_PURPLE, 0.0f));
    DrawRectangleGradientV(0, CH - 22, CW, 22, Fade(C_CYAN, 0.0f), Fade(C_CYAN, 0.12f));

    if (flashAlpha > 0.01f)
        DrawRectangle(0, 0, CW, CH, Fade(flashColor, flashAlpha));
}

void UIHeader(const char *title, const char *subtitle, Color accent)
{
    float pulse = 0.5f + 0.5f * sinf(gTime * 3.0f);

    /* Neon tube glow bar */
    DrawRectangleRounded((Rectangle){25, 19, 12, 54}, 0.5f, 4, Fade(accent, 0.25f + 0.15f * pulse));
    DrawRectangleRounded((Rectangle){28, 22, 6, 48}, 0.5f, 4, accent);

    /* Chromatic aberration double-shadow title (GTA VI Neon Style) */
    DrawText(title, 50, 21, 30, Fade(C_PURPLE, 0.65f));
    DrawText(title, 46, 19, 30, Fade(C_CYAN, 0.65f));
    DrawText(title, 48, 20, 30, C_WHITE);

    DrawText(subtitle, 48, 58, 15, C_MUTED);
    DrawRectangleGradientH(48, 80, 440, 3, accent, Fade(C_PURPLE, 0.0f));

    /* Wanted-style ESC badge */
    const char *hint = "[ESC] VICE HUB";
    int hw = MeasureText(hint, 12) + 20;
    Rectangle badge = {(float)(CW - hw - 28), 24, (float)hw, 24};
    DrawRectangleRounded(badge, 0.4f, 6, Fade(C_PANEL2, 0.85f));
    DrawRectangleRoundedLinesEx(badge, 0.4f, 6, 1.0f, Fade(accent, 0.6f + 0.3f * pulse));
    DrawText(hint, (int)badge.x + 10, (int)badge.y + 6, 12, Fade(C_WHITE, 0.75f + 0.25f * pulse));
}

void UICard(Rectangle r, const char *title, Color accent)
{
    /* Deep ambient drop shadow */
    DrawRectangleRounded((Rectangle){r.x + 4, r.y + 7, r.width, r.height}, 0.05f, 8, Fade(BLACK, 0.52f));

    /* Smoked Vice-City Glass Body */
    DrawRectangleRounded(r, 0.05f, 8, Fade(C_PANEL, 0.88f));

    /* Top specular glass reflection highlight */
    DrawRectangleGradientV((int)r.x + 2, (int)r.y + 2, (int)r.width - 4, 24,
                           Fade(WHITE, 0.06f), Fade(WHITE, 0.0f));

    /* Neon rim border */
    DrawRectangleRoundedLinesEx(r, 0.05f, 8, 1.2f, Fade(UILerpColor(C_BORDER, accent, 0.35f), 0.92f));

    if (title != NULL && title[0] != '\0')
    {
        DrawRectangleRounded((Rectangle){r.x + 14, r.y + 13, 4, 14}, 0.5f, 4, accent);
        DrawText(title, (int)r.x + 25, (int)r.y + 13, 13, accent);
    }
}

int UIButton(Rectangle r, const char *label, Color color)
{
    WidgetState *s = GetWidget(r);
    int hover = CheckCollisionPointRec(GetMousePosition(), r);
    int down = hover && IsMouseButtonDown(MOUSE_BUTTON_LEFT);

    s->hover = UIApproach(s->hover, hover ? 1.0f : 0.0f, 18.0f);
    s->press = UIApproach(s->press, down ? 1.0f : 0.0f, 32.0f);

    if (hover)
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);

    Rectangle d = r;
    d.y += -s->hover * 2.5f + s->press * 3.0f;

    /* Multi-layered neon bloom on hover */
    if (s->hover > 0.02f)
    {
        DrawRectangleRounded((Rectangle){d.x - 6, d.y - 6, d.width + 12, d.height + 12},
                             0.32f, 8, Fade(color, 0.16f * s->hover));
        DrawRectangleRounded((Rectangle){d.x - 3, d.y - 3, d.width + 6, d.height + 6},
                             0.28f, 8, Fade(color, 0.28f * s->hover));
    }

    DrawRectangleRounded((Rectangle){d.x + 2, d.y + 4, d.width, d.height}, 0.25f, 8, Fade(BLACK, 0.48f));
    DrawRectangleRounded(d, 0.25f, 8, ColorBrightness(color, s->hover * 0.16f - s->press * 0.14f));
    DrawRectangleRoundedLinesEx(d, 0.25f, 8, 1.2f, Fade(WHITE, 0.22f + 0.35f * s->hover));

    /* Glossy top bevel */
    DrawRectangleRounded((Rectangle){d.x + 2, d.y + 2, d.width - 4, d.height * 0.42f},
                         0.5f, 8, Fade(WHITE, 0.14f));

    int fs = 16;
    while (fs > 10 && MeasureText(label, fs) > (int)d.width - 12)
        fs--;

    DrawText(label,
             (int)(d.x + (d.width - MeasureText(label, fs)) / 2),
             (int)(d.y + (d.height - fs) / 2), fs, UITextOn(color));

    int clicked = hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    if (clicked)
    {
        UISpawnBurst((Vector2){d.x + d.width * 0.5f, d.y + d.height * 0.5f}, color, 14);
        UITriggerShake(0.8f);
    }

    return clicked;
}

int UIInput(Rectangle r, char *buf, int cap, int *active,
            const char *placeholder, int lettersOnly)
{
    WidgetState *s = GetWidget(r);
    int entered = 0;
    int hover = CheckCollisionPointRec(GetMousePosition(), r);

    if (hover)
        SetMouseCursor(MOUSE_CURSOR_IBEAM);

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        *active = hover;

    int len = (int)strlen(buf);

    if (*active)
    {
        int k = GetCharPressed();

        while (k > 0)
        {
            if (len < cap - 1 && k < 128)
            {
                if (lettersOnly)
                {
                    if (isalpha(k))
                    {
                        buf[len++] = (char)toupper(k);
                        buf[len] = '\0';
                    }
                }
                else if ((k >= '0' && k <= '9') || (k == '-' && len == 0))
                {
                    buf[len++] = (char)k;
                    buf[len] = '\0';
                }
            }
            k = GetCharPressed();
        }

        if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && len > 0)
            buf[--len] = '\0';

        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER))
            entered = 1;
    }

    s->press = UIApproach(s->press, *active ? 1.0f : 0.0f, 14.0f);

    if (s->press > 0.02f)
        DrawRectangleRounded((Rectangle){r.x - 5, r.y - 5, r.width + 10, r.height + 10},
                             0.3f, 8, Fade(C_CYAN, 0.20f * s->press));

    DrawRectangleRounded(r, 0.2f, 8, (Color){10, 5, 22, 245});
    DrawRectangleRoundedLinesEx(r, 0.2f, 8, 1.2f + s->press,
                                UILerpColor(C_BORDER, C_CYAN, s->press));

    int ty = (int)(r.y + (r.height - 20) / 2);

    if (len > 0)
        DrawText(buf, (int)r.x + 14, ty, 20, C_WHITE);
    else
        DrawText(placeholder, (int)r.x + 14, ty + 2, 16, Fade(C_MUTED, 0.75f));

    if (*active && fmodf(gTime, 1.0f) < 0.55f)
        DrawRectangle((int)r.x + 16 + (len > 0 ? MeasureText(buf, 20) : 0),
                      (int)(r.y + r.height * 0.22f), 2, (int)(r.height * 0.56f), C_PURPLE);

    return entered;
}

int UIParseInt(const char *buf, int *out)
{
    if (buf[0] == '\0' || (buf[0] == '-' && buf[1] == '\0'))
        return 0;

    *out = atoi(buf);
    return 1;
}

void UISetStatus(UIStatus *s, const char *text, Color color)
{
    snprintf(s->text, sizeof(s->text), "%s", text);
    s->color = color;
    s->age = 0.0f;

    /* Trigger subtle screen flash & shake on errors or major completions */
    if (reducedMotion)
        return;

    if (color.r == C_RED.r && color.g == C_RED.g)
    {
        UITriggerShake(3.0f);
        flashColor = C_RED;
        flashAlpha = 0.12f;
    }
    else if (color.r == C_GREEN.r && color.g == C_GREEN.g)
    {
        flashColor = C_GREEN;
        flashAlpha = 0.05f;
    }
}

void UIStatusBar(UIStatus *s, Rectangle r)
{
    s->age += GetFrameTime();

    float a = UIClampf(s->age * 5.0f, 0.0f, 1.0f);
    float flash = UIClampf(1.0f - s->age * 2.0f, 0.0f, 1.0f);

    UICard(r, "TELEMETRY LOG", s->color);

    if (flash > 0.0f)
        DrawRectangleRounded(r, 0.05f, 8, Fade(s->color, 0.18f * flash));

    char line[200];
    snprintf(line, sizeof(line), "%s", s->text);

    int maxW = (int)r.width - 56;
    int len = (int)strlen(line);

    while (len > 4 && MeasureText(line, 18) > maxW)
    {
        len--;
        line[len] = '\0';
        line[len - 1] = '.';
        line[len - 2] = '.';
        line[len - 3] = '.';
    }

    DrawText(line, (int)(r.x + 26 + (1.0f - a) * 14.0f), (int)r.y + 38, 18, Fade(s->color, a));
}

void UINode(Vector2 c, float radius, const char *label,
            Color fill, Color border, float glow)
{
    float pulse = 0.5f + 0.5f * sinf(gTime * 4.0f);
    float totalGlow = UIClampf(glow + 0.22f, 0.0f, 1.4f);

    /* Volumetric neon halo */
    for (int i = 5; i >= 1; i--)
        DrawCircleV(c, radius + i * 4.2f, Fade(border, 0.055f * totalGlow * (0.85f + 0.15f * pulse)));

    DrawCircleV((Vector2){c.x + 3, c.y + 5}, radius, Fade(BLACK, 0.48f));
    DrawCircleV(c, radius, fill);
    /* Specular 3D sphere highlight */
    DrawCircleV((Vector2){c.x - radius * 0.28f, c.y - radius * 0.30f}, radius * 0.48f, Fade(WHITE, 0.14f));
    DrawRing(c, radius - 2.5f, radius, 0.0f, 360.0f, 44, border);

    int fs = (int)(radius * 0.8f);
    if (fs > 20)
        fs = 20;
    while (fs > 8 && MeasureText(label, fs) > (int)(radius * 1.7f))
        fs--;

    DrawText(label, (int)(c.x - MeasureText(label, fs) / 2.0f), (int)(c.y - fs / 2.0f),
             fs, UITextOn(fill));
}

void UIArrow(Vector2 a, Vector2 b, Color c, float thick)
{
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    float len = sqrtf(dx * dx + dy * dy);

    if (len < 1.0f)
        return;

    dx /= len;
    dy /= len;

    float head = 10.0f + thick * 1.6f;
    if (head > len)
        head = len;

    Vector2 base = {b.x - dx * head, b.y - dy * head};
    Vector2 p1 = {base.x - dy * head * 0.52f, base.y + dx * head * 0.52f};
    Vector2 p2 = {base.x + dy * head * 0.52f, base.y - dx * head * 0.52f};

    /* Neon outer line bloom */
    DrawLineEx(a, base, thick + 3.5f, Fade(c, 0.24f));
    DrawLineEx(a, base, thick, c);

    float cross = (p1.x - b.x) * (p2.y - b.y) - (p1.y - b.y) * (p2.x - b.x);

    if (cross > 0.0f)
        DrawTriangle(b, p2, p1, c);
    else
        DrawTriangle(b, p1, p2, c);
}

void UICell(Rectangle r, const char *label, Color fill, Color border, int fontSize)
{
    DrawRectangleRounded((Rectangle){r.x + 2, r.y + 4, r.width, r.height}, 0.16f, 8, Fade(BLACK, 0.42f));
    DrawRectangleRounded(r, 0.16f, 8, fill);
    DrawRectangleRounded((Rectangle){r.x + 2, r.y + 2, r.width - 4, r.height * 0.4f}, 0.2f, 6, Fade(WHITE, 0.08f));
    DrawRectangleRoundedLinesEx(r, 0.16f, 8, 1.6f, border);

    DrawText(label,
             (int)(r.x + (r.width - MeasureText(label, fontSize)) / 2),
             (int)(r.y + (r.height - fontSize) / 2), fontSize, UITextOn(fill));
}
