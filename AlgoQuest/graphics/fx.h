#ifndef ALGOQUEST_FX_H
#define ALGOQUEST_FX_H

#include "raylib.h"

/* Cinematic renderer: the whole frame is drawn into an off-screen target,
   then presented through a post-processing shader (bloom, chromatic
   aberration, colour grading, vignette, film grain). */

typedef enum
{
    FX_LOW = 0,   /* direct drawing, hardware MSAA, CPU scanline overlay    */
    FX_HIGH = 1,  /* off-screen 1x + bloom / grading / vignette / grain     */
    FX_ULTRA = 2  /* 2x supersampling + full bloom + halo + aberration      */
} FXQuality;

void FXInit(int width, int height);
void FXShutdown(void);

float FXScale(void);                 /* drawing scale of the scene target */
FXQuality FXGetQuality(void);
void FXSetQuality(FXQuality q);
void FXCycleQuality(void);

void FXBeginScene(void);             /* call right after BeginDrawing()   */
void FXEndScene(void);
void FXPresent(void);                /* draws the scene to the window     */

void FXUpdate(void);                 /* adaptive quality + toast timers   */
void FXSetDesaturation(float amount);/* 0..1, reset to 0 every frame      */
void FXImpact(float amount);         /* short chromatic-aberration kick   */

void FXToast(const char *text);
void FXDrawToast(void);              /* draw after FXPresent()            */
const char *FXQualityName(void);

#endif
