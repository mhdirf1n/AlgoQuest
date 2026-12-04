#ifndef ALGOQUEST_UI_H
#define ALGOQUEST_UI_H

#include "raylib.h"

/* Every visualizer draws in a local 950x750 "content" space.
   main.c shifts it right of the sidebar with a Camera2D + mouse offset. */
#define CW 950
#define CH 750

/* VICE CITY / LEONIDA SUNSET & NEON PALETTE (GTA VI INSPIRED) */
#define C_BG     ((Color){14, 8, 28, 255})      /* Deep twilight indigo */
#define C_BG2    ((Color){38, 14, 54, 255})     /* Miami dusk violet */
#define C_PANEL  ((Color){24, 14, 44, 255})     /* Translucent smoked glass */
#define C_PANEL2 ((Color){42, 22, 72, 255})     /* Highlighted glass */
#define C_BORDER ((Color){115, 48, 155, 255})   /* Neon magenta-violet rim */

#define C_CYAN   ((Color){0, 245, 255, 255})    /* Electric Ocean Cyan */
#define C_PURPLE ((Color){255, 42, 133, 255})   /* Vice Neon Hot Pink */
#define C_GREEN  ((Color){0, 255, 163, 255})    /* Tropical Mint / Cash Green */
#define C_RED    ((Color){255, 56, 85, 255})    /* Siren / Wanted Crimson */
#define C_AMBER  ((Color){255, 174, 0, 255})    /* Leonida Golden Sunset */
#define C_BLUE   ((Color){72, 130, 255, 255})   /* Coastal Twilight Blue */
#define C_WHITE  ((Color){255, 248, 252, 255})  /* Crisp Neon White */
#define C_MUTED  ((Color){176, 148, 204, 255})  /* Pastel Sunset Lavender */

typedef struct
{
    char text[200];
    Color color;
    float age;
} UIStatus;

void UIFrame(void);
float UITime(void);
float UIApproach(float current, float target, float speed);
float UIClampf(float v, float lo, float hi);
Color UILerpColor(Color a, Color b, float t);
Color UITextOn(Color background);

void UIBackground(void);
void UIHeader(const char *title, const char *subtitle, Color accent);
void UICard(Rectangle r, const char *title, Color accent);

/* Immediate-mode widgets: call them from the Draw function. */
int UIButton(Rectangle r, const char *label, Color color);
int UIInput(Rectangle r, char *buf, int cap, int *active,
            const char *placeholder, int lettersOnly);
int UIParseInt(const char *buf, int *out);

void UISetStatus(UIStatus *s, const char *text, Color color);
void UIStatusBar(UIStatus *s, Rectangle r);

/* Advanced GTA VI / Vice City Visual FX */
void UISpawnBurst(Vector2 pos, Color color, int count);
void UITriggerShake(float amount);
Vector2 UIGetShakeOffset(void);
void UIPostProcessOverlay(void);
void UISetReducedMotion(int on);
int UIReducedMotion(void);

void UINode(Vector2 c, float radius, const char *label,
            Color fill, Color border, float glow);
void UIArrow(Vector2 a, Vector2 b, Color color, float thick);
void UICell(Rectangle r, const char *label, Color fill, Color border, int fontSize);

#endif
