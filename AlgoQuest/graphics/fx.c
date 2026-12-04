#include "fx.h"
#include "ui.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static const char *postShaderSource =
    "#version 330\n"
    "in vec2 fragTexCoord;\n"
    "in vec4 fragColor;\n"
    "uniform sampler2D texture0;\n"
    "uniform vec2 resolution;\n"
    "uniform float time;\n"
    "uniform float bloomStrength;\n"
    "uniform float aberration;\n"
    "uniform float grainAmt;\n"
    "uniform float vignetteAmt;\n"
    "uniform float desat;\n"
    "uniform int taps;\n"
    "out vec4 finalColor;\n"
    "\n"
    "float hash(vec2 p)\n"
    "{\n"
    "    p = fract(p * vec2(443.897, 441.423));\n"
    "    p += dot(p, p.yx + 19.19);\n"
    "    return fract((p.x + p.y) * p.x);\n"
    "}\n"
    "\n"
    "vec3 tex(vec2 uv) { return texture(texture0, clamp(uv, 0.0, 1.0)).rgb; }\n"
    "\n"
    "void main()\n"
    "{\n"
    "    vec2 uv = fragTexCoord;\n"
    "    vec2 c = uv - 0.5;\n"
    "    float r2 = dot(c, c);\n"
    "    float aspect = resolution.x / resolution.y;\n"
    "\n"
    "    /* radial chromatic aberration */\n"
    "    vec2 dir = c * (aberration * (0.30 + 3.2 * r2));\n"
    "    vec3 col;\n"
    "    col.r = tex(uv + dir).r;\n"
    "    col.g = tex(uv).g;\n"
    "    col.b = tex(uv - dir).b;\n"
    "\n"
    "    /* tight bloom + wide halo (golden-spiral sampling) */\n"
    "    vec3 glow = vec3(0.0);\n"
    "    vec3 halo = vec3(0.0);\n"
    "    int t2 = max(taps / 2, 1);\n"
    "    for (int i = 0; i < taps; i++)\n"
    "    {\n"
    "        float fi = float(i) + 0.5;\n"
    "        float r = sqrt(fi / float(taps)) * 0.016;\n"
    "        float a = fi * 2.39996323;\n"
    "        vec3 s = tex(uv + vec2(cos(a) / aspect, sin(a)) * r);\n"
    "        float l = max(max(s.r, s.g), s.b);\n"
    "        glow += s * smoothstep(0.62, 1.0, l);\n"
    "    }\n"
    "    for (int i = 0; i < t2; i++)\n"
    "    {\n"
    "        float fi = float(i) + 0.5;\n"
    "        float r = sqrt(fi / float(t2)) * 0.05;\n"
    "        float a = fi * 2.39996323 + 1.7;\n"
    "        vec3 s = tex(uv + vec2(cos(a) / aspect, sin(a)) * r);\n"
    "        float l = max(max(s.r, s.g), s.b);\n"
    "        halo += s * smoothstep(0.70, 1.0, l);\n"
    "    }\n"
    "    glow /= float(taps);\n"
    "    halo /= float(t2);\n"
    "    /* glow lands mostly on dark pixels so bright fills are not blown out */\n"
    "    float self = max(max(col.r, col.g), col.b);\n"
    "    float room = 1.0 - 0.88 * smoothstep(0.55, 1.0, self);\n"
    "    col += (glow * 1.6 + halo * 1.0) * bloomStrength * room;\n"
    "\n"
    "    /* colour grade: violet shadows, warm highlights, soft S-curve */\n"
    "    float luma = dot(col, vec3(0.299, 0.587, 0.114));\n"
    "    col = mix(col, col * vec3(0.90, 0.84, 1.14), (1.0 - smoothstep(0.0, 0.55, luma)) * 0.55);\n"
    "    col = mix(col, col * vec3(1.08, 1.02, 0.92), smoothstep(0.55, 1.0, luma) * 0.35);\n"
    "    col = mix(col, smoothstep(0.0, 1.0, col), 0.30);\n"
    "    float sat = dot(col, vec3(0.299, 0.587, 0.114));\n"
    "    col = mix(vec3(sat), col, 1.12);\n"
    "\n"
    "    /* WASTED-style desaturation */\n"
    "    float g = dot(col, vec3(0.30, 0.59, 0.11));\n"
    "    col = mix(col, vec3(g * 1.05, g * 0.80, g * 0.80), desat);\n"
    "    col *= 1.0 - 0.25 * desat;\n"
    "\n"
    "    /* vignette, fine scanlines, film grain */\n"
    "    float v = smoothstep(0.28, 0.98, length(c * vec2(aspect * 0.72, 1.0)));\n"
    "    col *= 1.0 - vignetteAmt * v;\n"
    "    col *= 0.975 + 0.025 * sin(uv.y * resolution.y * 3.14159);\n"
    "    col += (hash(uv * resolution + fract(time) * 97.0) - 0.5) * grainAmt;\n"
    "\n"
    "    finalColor = vec4(col, 1.0);\n"
    "}\n";

static int sceneW = 1200, sceneH = 750;
static FXQuality quality = FX_ULTRA;
static RenderTexture2D target;
static int targetValid = 0;
static float targetScale = 1.0f;
static Shader post;
static int shaderValid = 0;
static int locRes, locTime, locBloom, locAberr, locGrain, locVig, locDesat, locTaps;

static float desatRequest = 0.0f;
static float desatCurrent = 0.0f;
static float impact = 0.0f;

static char toastText[96] = "";
static float toastAge = 99.0f;

static float fpsAccum = 0.0f;
static int fpsFrames = 0;
static float stableTime = 0.0f;

static void RebuildTarget(void)
{
    if (targetValid)
        UnloadRenderTexture(target);

    targetScale = quality == FX_ULTRA ? 2.0f : 1.0f;
    target = LoadRenderTexture((int)(sceneW * targetScale), (int)(sceneH * targetScale));
    targetValid = IsRenderTextureValid(target);

    if (targetValid)
        SetTextureFilter(target.texture, TEXTURE_FILTER_BILINEAR);
}

void FXInit(int width, int height)
{
    sceneW = width;
    sceneH = height;

    post = LoadShaderFromMemory(NULL, postShaderSource);
    shaderValid = IsShaderValid(post);

    if (shaderValid)
    {
        locRes = GetShaderLocation(post, "resolution");
        locTime = GetShaderLocation(post, "time");
        locBloom = GetShaderLocation(post, "bloomStrength");
        locAberr = GetShaderLocation(post, "aberration");
        locGrain = GetShaderLocation(post, "grainAmt");
        locVig = GetShaderLocation(post, "vignetteAmt");
        locDesat = GetShaderLocation(post, "desat");
        locTaps = GetShaderLocation(post, "taps");
    }
    else
        quality = FX_LOW;

    if (quality != FX_LOW)
        RebuildTarget();

    if (!targetValid)
        quality = FX_LOW;

    SetTextureFilter(GetFontDefault().texture, TEXTURE_FILTER_BILINEAR);
}

void FXShutdown(void)
{
    if (targetValid)
        UnloadRenderTexture(target);
    if (shaderValid)
        UnloadShader(post);
    targetValid = shaderValid = 0;
}

float FXScale(void) { return quality == FX_LOW ? 1.0f : targetScale; }
FXQuality FXGetQuality(void) { return quality; }

const char *FXQualityName(void)
{
    return quality == FX_ULTRA ? "ULTRA" : (quality == FX_HIGH ? "HIGH" : "LOW");
}

void FXSetQuality(FXQuality q)
{
    if (!shaderValid && q != FX_LOW)
        q = FX_LOW;

    if (q == quality)
        return;

    quality = q;
    stableTime = 0.0f;

    if (quality != FX_LOW)
        RebuildTarget();
}

void FXCycleQuality(void)
{
    FXQuality next = quality == FX_LOW ? FX_HIGH : (quality == FX_HIGH ? FX_ULTRA : FX_LOW);
    FXSetQuality(next);
    FXToast(TextFormat("GRAPHICS: %s", FXQualityName()));
}

void FXBeginScene(void)
{
    if (quality != FX_LOW && targetValid)
    {
        BeginTextureMode(target);
        ClearBackground(C_BG);
    }
    else
        ClearBackground(C_BG);
}

void FXEndScene(void)
{
    if (quality != FX_LOW && targetValid)
        EndTextureMode();
}

void FXSetDesaturation(float amount) { desatRequest = UIClampf(amount, 0.0f, 1.0f); }
void FXImpact(float amount) { if (amount > impact) impact = amount; }

void FXPresent(void)
{
    if (quality == FX_LOW || !targetValid)
        return;

    float res[2] = {(float)sceneW, (float)sceneH};
    float t = (float)GetTime();
    float bloom = quality == FX_ULTRA ? 0.30f : 0.20f;
    float aberr = (quality == FX_ULTRA ? 0.0022f : 0.0014f) + impact * 0.010f;
    float grain = quality == FX_ULTRA ? 0.020f : 0.014f;
    float vig = quality == FX_ULTRA ? 0.46f : 0.36f;
    int taps = quality == FX_ULTRA ? 28 : 12;

    desatCurrent = UIApproach(desatCurrent, desatRequest, 5.0f);
    impact = UIApproach(impact, 0.0f, 9.0f);
    desatRequest = 0.0f;

    SetShaderValue(post, locRes, res, SHADER_UNIFORM_VEC2);
    SetShaderValue(post, locTime, &t, SHADER_UNIFORM_FLOAT);
    SetShaderValue(post, locBloom, &bloom, SHADER_UNIFORM_FLOAT);
    SetShaderValue(post, locAberr, &aberr, SHADER_UNIFORM_FLOAT);
    SetShaderValue(post, locGrain, &grain, SHADER_UNIFORM_FLOAT);
    SetShaderValue(post, locVig, &vig, SHADER_UNIFORM_FLOAT);
    SetShaderValue(post, locDesat, &desatCurrent, SHADER_UNIFORM_FLOAT);
    SetShaderValue(post, locTaps, &taps, SHADER_UNIFORM_INT);

    BeginShaderMode(post);
    DrawTexturePro(target.texture,
                   (Rectangle){0, 0, (float)target.texture.width, -(float)target.texture.height},
                   (Rectangle){0, 0, (float)sceneW, (float)sceneH},
                   (Vector2){0, 0}, 0.0f, WHITE);
    EndShaderMode();
}

void FXUpdate(void)
{
    float dt = GetFrameTime();

    toastAge += dt;

    /* Adaptive quality: if the machine cannot keep ~40 FPS for a few
       seconds, step the quality down automatically. */
    stableTime += dt;
    if (stableTime < 4.0f || quality == FX_LOW)
        return;

    fpsAccum += dt;
    fpsFrames++;

    if (fpsAccum >= 3.0f)
    {
        float avg = (float)fpsFrames / fpsAccum;
        fpsAccum = 0.0f;
        fpsFrames = 0;

        if (avg < 38.0f)
        {
            FXSetQuality(quality == FX_ULTRA ? FX_HIGH : FX_LOW);
            FXToast(TextFormat("AUTO-TUNED TO %s  (F1 to change)", FXQualityName()));
        }
    }
}

void FXToast(const char *text)
{
    snprintf(toastText, sizeof(toastText), "%s", text);
    toastAge = 0.0f;
}

void FXDrawToast(void)
{
    if (toastAge > 2.6f)
        return;

    float a = UIClampf(toastAge * 6.0f, 0.0f, 1.0f) * UIClampf((2.6f - toastAge) * 3.0f, 0.0f, 1.0f);
    int w = MeasureText(toastText, 16) + 36;
    Rectangle r = {(float)(sceneW - w - 24), 58.0f - (1.0f - a) * 24.0f, (float)w, 34};

    DrawRectangleRounded(r, 0.4f, 8, Fade((Color){10, 5, 22, 255}, 0.88f * a));
    DrawRectangleRoundedLinesEx(r, 0.4f, 8, 1.5f, Fade(C_CYAN, a));
    DrawText(toastText, (int)r.x + 18, (int)r.y + 9, 16, Fade(C_WHITE, a));
}
