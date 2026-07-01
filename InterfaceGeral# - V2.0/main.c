/*********************************************************************************
 * SUÍTE DE SIMULAÇÕES CIENTÍFICAS E EDUCACIONAIS - RAYLIB MODERNA (C PURA)
 * 
 * 9 Simuladores Completos Integrados:
 *   [1] - Gases Ideais (Termodinâmica & Pressão Colisional)
 *   [2] - Pêndulo Duplo Caótico (Runge-Kutta 4)
 *   [3] - Buraco Negro & Lensing Cósmico (Lente Gravitacional de Einstein)
 *   [4] - Óptica Geométrica 3D (Refração 3D e Lei de Snell-Descartes)
 *   [5] - Jogo da Vida de Conway (Autômatos Celulares e Emergência)
 *   [6] - Tabuleiro de Galton (Teorema do Limite Central e Curva de Gauss)
 *   [7] - Equilíbrio Ecológico Lotka-Volterra (Predador-Presa)
 *   [8] - Explorador Fractal de Mandelbrot (Aceleração de Textura CPU)
 *   [9] - Estimação Estocástica de Pi por Monte Carlo
 *********************************************************************************/

#include "raylib.h"
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include <stdbool.h>

#define SCREEN_WIDTH 1024
#define SCREEN_HEIGHT 720

// Cores do Tema Aurelius (Slate Dark e Gold Nobre)
#define COLOR_SLATE_BG       (Color){ 11, 11, 14, 255 }
#define COLOR_SLATE_PANEL    (Color){ 18, 18, 22, 255 }
#define COLOR_SLATE_BORDER   (Color){ 40, 40, 48, 255 }
#define COLOR_GOLD_TEXT      (Color){ 197, 160, 89, 255 }

typedef enum {
    SIM_GASES = 0, SIM_PENDULO, SIM_BURACO_NEGRO, SIM_OPTICA,
    SIM_CONWAY, SIM_GALTON, SIM_LOTKA, SIM_MANDELBROT, SIM_MONTE_CARLO
} SimState;

static SimState activeSim = SIM_GASES;

// --- INLINE MATH HELPERS ---
static inline float Vec2Len(Vector2 v) { return sqrtf(v.x*v.x + v.y*v.y); }
static inline float Vec2Dist(Vector2 a, Vector2 b) { return sqrtf((a.x-b.x)*(a.x-b.x) + (a.y-b.y)*(a.y-b.y)); }
static inline Vector2 Vec2Sub(Vector2 a, Vector2 b) { return (Vector2){ a.x - b.x, a.y - b.y }; }
static inline Vector2 Vec2Add(Vector2 a, Vector2 b) { return (Vector2){ a.x + b.x, a.y + b.y }; }
static inline Vector2 Vec2Scale(Vector2 v, float s) { return (Vector2){ v.x * s, v.y * s }; }
static inline Vector2 Vec2Norm(Vector2 v) {
    float len = sqrtf(v.x*v.x + v.y*v.y);
    return (len > 0.0001f) ? (Vector2){ v.x / len, v.y / len } : (Vector2){ 0, 0 };
}

// --- IMMEDIATE MODE GUI BUTTON ---
bool DrawButton(Rectangle r, const char *t, Color bg, Color hover, Color text) {
    Vector2 m = GetMousePosition();
    bool h = CheckCollisionPointRec(m, r);
    DrawRectangleRec(r, h ? hover : bg);
    DrawRectangleLinesEx(r, 1, COLOR_SLATE_BORDER);
    int tw = MeasureText(t, 11);
    DrawText(t, r.x + (r.width - tw)/2, r.y + (r.height - 11)/2, 11, text);
    return h && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// ===============================================================================
// 1. GASES IDEAIS
// ===============================================================================
#define GAS_MAX_PARTICLES 180
typedef struct { Vector2 pos; Vector2 vel; float radius; float mass; Color color; } GasParticle;
static GasParticle gasParticles[GAS_MAX_PARTICLES];
static int gasCount = 100;
static float gasTemp = 1.0f;
static Rectangle gasBox = { 60.0f, 180.0f, 520.0f, 440.0f };
static float gasPressAccum = 0.0f, gasPressSmooth = 0.0f, gasPressHist[180] = {0};
static int gasHistIdx = 0;
static float gasTimer = 0.0f;

void InitGases(void) {
    gasTemp = 1.0f; gasPressAccum = 0.0f; gasPressSmooth = 0.0f; gasHistIdx = 0; gasTimer = 0.0f;
    for (int i=0; i<180; i++) gasPressHist[i] = 0;
    for (int i=0; i<GAS_MAX_PARTICLES; i++) {
        gasParticles[i].radius = (float)GetRandomValue(5, 10);
        gasParticles[i].mass = gasParticles[i].radius * gasParticles[i].radius * 0.1f;
        gasParticles[i].pos = (Vector2){ gasBox.x + 20 + GetRandomValue(0, 450), gasBox.y + 20 + GetRandomValue(0, 380) };
        float a = (float)GetRandomValue(0, 360) * DEG2RAD;
        float s = (float)GetRandomValue(70, 160) * 0.01f;
        gasParticles[i].vel = (Vector2){ cosf(a)*s, sinf(a)*s };
        gasParticles[i].color = (gasParticles[i].mass > 5.0f) ? (Color){ 220, 80, 80, 240 } : ((gasParticles[i].mass < 3.5f) ? (Color){ 80, 160, 240, 240 } : (Color){ 230, 200, 100, 240 });
    }
}

void UpdateGases(void) {
    if (IsKeyDown(KEY_UP)) gasTemp = fminf(4.0f, gasTemp + 0.04f);
    if (IsKeyDown(KEY_DOWN)) gasTemp = fmaxf(0.1f, gasTemp - 0.04f);
    if (IsKeyDown(KEY_RIGHT)) gasBox.width = fminf(580.0f, gasBox.width + 2.0f);
    if (IsKeyDown(KEY_LEFT)) gasBox.width = fmaxf(200.0f, gasBox.width - 2.0f);

    float dt = GetFrameTime(); if (dt > 0.05f) dt = 0.05f;

    for (int i=0; i<gasCount; i++) {
        float cx = gasParticles[i].vel.x * gasTemp * 90.0f;
        float cy = gasParticles[i].vel.y * gasTemp * 90.0f;
        gasParticles[i].pos.x += cx * dt; gasParticles[i].pos.y += cy * dt;

        if (gasParticles[i].pos.x - gasParticles[i].radius <= gasBox.x) {
            gasParticles[i].pos.x = gasBox.x + gasParticles[i].radius;
            gasParticles[i].vel.x = fabsf(gasParticles[i].vel.x);
            gasPressAccum += 2.0f * gasParticles[i].mass * fabsf(cx);
        }
        if (gasParticles[i].pos.x + gasParticles[i].radius >= gasBox.x + gasBox.width) {
            gasParticles[i].pos.x = gasBox.x + gasBox.width - gasParticles[i].radius;
            gasParticles[i].vel.x = -fabsf(gasParticles[i].vel.x);
            gasPressAccum += 2.0f * gasParticles[i].mass * fabsf(cx);
        }
        if (gasParticles[i].pos.y - gasParticles[i].radius <= gasBox.y) {
            gasParticles[i].pos.y = gasBox.y + gasParticles[i].radius;
            gasParticles[i].vel.y = fabsf(gasParticles[i].vel.y);
            gasPressAccum += 2.0f * gasParticles[i].mass * fabsf(cy);
        }
        if (gasParticles[i].pos.y + gasParticles[i].radius >= gasBox.y + gasBox.height) {
            gasParticles[i].pos.y = gasBox.y + gasBox.height - gasParticles[i].radius;
            gasParticles[i].vel.y = -fabsf(gasParticles[i].vel.y);
            gasPressAccum += 2.0f * gasParticles[i].mass * fabsf(cy);
        }
    }

    for (int i=0; i<gasCount; i++) {
        for (int j=i+1; j<gasCount; j++) {
            float dx = gasParticles[j].pos.x - gasParticles[i].pos.x;
            float dy = gasParticles[j].pos.y - gasParticles[i].pos.y;
            float dist = sqrtf(dx*dx + dy*dy);
            float minDist = gasParticles[i].radius + gasParticles[j].radius;
            if (dist < minDist) {
                float overlap = minDist - dist;
                Vector2 norm = (dist > 0.001f) ? (Vector2){ dx/dist, dy/dist } : (Vector2){ 1, 0 };
                gasParticles[i].pos = Vec2Sub(gasParticles[i].pos, Vec2Scale(norm, overlap * 0.5f));
                gasParticles[j].pos = Vec2Add(gasParticles[j].pos, Vec2Scale(norm, overlap * 0.5f));

                float rvx = gasParticles[j].vel.x - gasParticles[i].vel.x;
                float rvy = gasParticles[j].vel.y - gasParticles[i].vel.y;
                float vn = rvx*norm.x + rvy*norm.y;
                if (vn < 0) {
                    float imp = -(2.0f * vn) / (1.0f/gasParticles[i].mass + 1.0f/gasParticles[j].mass);
                    gasParticles[i].vel = Vec2Sub(gasParticles[i].vel, Vec2Scale(norm, imp/gasParticles[i].mass));
                    gasParticles[j].vel = Vec2Add(gasParticles[j].vel, Vec2Scale(norm, imp/gasParticles[j].mass));
                }
            }
        }
    }

    gasTimer += dt;
    if (gasTimer >= 0.1f) {
        float calculatedP = (gasPressAccum / 0.1f) / (2.0f * (gasBox.width + gasBox.height));
        gasPressSmooth = gasPressSmooth * 0.85f + calculatedP * 0.15f;
        gasPressAccum = 0.0f; gasTimer = 0.0f;
        gasPressHist[gasHistIdx] = gasPressSmooth;
        gasHistIdx = (gasHistIdx + 1) % 180;
    }

    if (IsKeyPressed(KEY_E) && gasCount < GAS_MAX_PARTICLES) gasCount += 10;
    if (IsKeyPressed(KEY_Q) && gasCount > 10) gasCount -= 10;
}

void DrawGases(void) {
    DrawText("GASES IDEAIS & PRESSÃO TERMODINÂMICA", 40, 70, 20, GOLD);
    DrawText("Monitore colisões moleculares, variações térmicas e formação de pressão.", 40, 100, 13, GRAY);

    DrawRectangleRec(gasBox, (Color){ 14, 14, 18, 255 });
    DrawRectangleLinesEx(gasBox, 2.0f, COLOR_SLATE_BORDER);

    for (int i=0; i<gasCount; i++) {
        DrawCircleV(gasParticles[i].pos, gasParticles[i].radius, gasParticles[i].color);
        DrawCircleV(gasParticles[i].pos, gasParticles[i].radius * 0.4f, (Color){ 255, 255, 255, 100 });
    }

    float vRatio = (gasBox.width * gasBox.height)/(520.0f * 440.0f);
    int pX = SCREEN_WIDTH - 360;
    DrawRectangle(pX, 180, 320, 440, COLOR_SLATE_PANEL);
    DrawRectangleLines(pX, 180, 320, 440, COLOR_SLATE_BORDER);

    DrawText("TELEMETRIA DE GASES", pX + 20, 200, 12, GOLD);
    DrawText(TextFormat("Moléculas Ativas:  %d", gasCount), pX + 20, 230, 12, WHITE);
    DrawText(TextFormat("Temperatura (T):   %.1f K", gasTemp * 300.0f), pX + 20, 255, 12, ORANGE);
    DrawText(TextFormat("Volume (V):        %.1f L", vRatio * 100.0f), pX + 20, 280, 12, SKYBLUE);
    DrawText(TextFormat("Pressao (P):       %.2f atm", gasPressSmooth * 0.005f), pX + 20, 305, 12, LIME);

    DrawText("Controles:", pX + 20, 345, 11, GOLD);
    DrawText("[W/S] ou [Up/Down]: Temperatura", pX + 20, 365, 10, LIGHTGRAY);
    DrawText("[A/D] ou [Left/Right]: Volume Caixa", pX + 20, 380, 10, LIGHTGRAY);
    DrawText("[Q/E]: Quantidade de Moléculas", pX + 20, 395, 10, LIGHTGRAY);

    int gx = pX + 20, gy = 590, gw = 280, gh = 120;
    DrawRectangle(gx, gy-gh, gw, gh, (Color){ 10, 10, 12, 255 });
    DrawRectangleLines(gx, gy-gh, gw, gh, COLOR_SLATE_BORDER);
    DrawText("GRAFICO DE PRESSÃO TEMPORAL", gx + 10, gy - gh - 15, 9, GRAY);

    Vector2 prevPt = { 0 };
    for (int i=0; i<180; i++) {
        int idx = (gasHistIdx + i) % 180;
        float px = (float)gx + ((float)i / 179.0f) * (float)gw;
        float py = (float)gy - (gasPressHist[idx] / 120.0f) * (float)gh;
        if (py < (float)gy - (float)gh) py = (float)gy - (float)gh;
        if (i > 0) DrawLineV(prevPt, (Vector2){ px, py }, LIME);
        prevPt = (Vector2){ px, py };
    }
}

// ===============================================================================
// 2. PÊNDULO DUPLO CAÓTICO
// ===============================================================================
#define P_TRAIL_MAX 320
typedef struct { float th1, th2, w1, w2, l1, l2, m1, m2; Vector2 trail[P_TRAIL_MAX]; int tSize, tIdx; } DDoublePend;
static DDoublePend ppend;
static bool ppendRunning = true;

void InitPendulo(void) {
    ppend.th1 = 115.0f * DEG2RAD; ppend.th2 = 115.0f * DEG2RAD; ppend.w1 = 0; ppend.w2 = 0;
    ppend.l1 = 140.0f; ppend.l2 = 125.0f; ppend.m1 = 10.0f; ppend.m2 = 8.5f;
    ppend.tSize = 0; ppend.tIdx = 0; ppendRunning = true;
}

void PPendDerivatives(float t1, float t2, float w1, float w2, float *a1, float *a2) {
    float g = 9.81f * 6.0f, m1 = ppend.m1, m2 = ppend.m2, l1 = ppend.l1, l2 = ppend.l2, d = t1 - t2;
    float den1 = l1 * (2.0f * m1 + m2 - m2 * cosf(2.0f*t1 - 2.0f*t2));
    float num1 = -g * (2.0f * m1 + m2) * sinf(t1) - m2 * g * sinf(t1 - 2.0f*t2) - 2.0f * sinf(d) * m2 * (w2*w2*l2 + w1*w1*l1*cosf(d));
    *a1 = num1 / den1;
    float den2 = l2 * (2.0f * m1 + m2 - m2 * cosf(2.0f*t1 - 2.0f*t2));
    float num2 = 2.0f * sinf(d) * (w1*w1*l1*(m1+m2) + g*(m1+m2)*cosf(t1) + w2*w2*l2*m2*cosf(d));
    *a2 = num2 / den2;
}

void UpdatePenduloRK4(float dt) {
    float t1 = ppend.th1, t2 = ppend.th2, w1 = ppend.w1, w2 = ppend.w2;
    float k1_t1 = w1, k1_t2 = w2, k1_w1, k1_w2; PPendDerivatives(t1, t2, w1, w2, &k1_w1, &k1_w2);
    float k2_t1 = w1 + 0.5f*dt*k1_w1, k2_t2 = w2 + 0.5f*dt*k1_w2, k2_w1, k2_w2; PPendDerivatives(t1 + 0.5f*dt*k1_t1, t2 + 0.5f*dt*k1_t2, k2_t1, k2_t2, &k2_w1, &k2_w2);
    float k3_t1 = w1 + 0.5f*dt*k2_w1, k3_t2 = w2 + 0.5f*dt*k2_w2, k3_w1, k3_w2; PPendDerivatives(t1 + 0.5f*dt*k2_t1, t2 + 0.5f*dt*k2_t2, k3_t1, k3_t2, &k3_w1, &k3_w2);
    float k4_t1 = w1 + dt*k3_w1, k4_t2 = w2 + dt*k3_w2, k4_w1, k4_w2; PPendDerivatives(t1 + dt*k3_t1, t2 + dt*k3_t2, k4_t1, k4_t2, &k4_w1, &k4_w2);
    ppend.th1 += (dt/6.0f) * (k1_t1 + 2.0f*k2_t1 + 2.0f*k3_t1 + k4_t1);
    ppend.th2 += (dt/6.0f) * (k1_t2 + 2.0f*k2_t2 + 2.0f*k3_t2 + k4_t2);
    ppend.w1 += (dt/6.0f) * (k1_w1 + 2.0f*k2_w1 + 2.0f*k3_w1 + k4_w1);
    ppend.w2 += (dt/6.0f) * (k1_w2 + 2.0f*k2_w2 + 2.0f*k3_w2 + k4_w2);
    ppend.w1 *= 0.9996f; ppend.w2 *= 0.9996f;
}

void UpdatePendulo(void) {
    if (IsKeyPressed(KEY_SPACE)) ppendRunning = !ppendRunning;
    if (IsKeyPressed(KEY_R)) InitPendulo();
    if (!ppendRunning) return;

    float dt = GetFrameTime(); if (dt > 0.05f) dt = 0.05f;
    for (int step=0; step<4; step++) UpdatePenduloRK4(dt/4.0f);

    Vector2 pivot = { SCREEN_WIDTH / 2.0f - 120.0f, SCREEN_HEIGHT / 2.0f - 20.0f };
    Vector2 p1 = { pivot.x + ppend.l1*sinf(ppend.th1), pivot.y + ppend.l1*cosf(ppend.th1) };
    Vector2 p2 = { p1.x + ppend.l2*sinf(ppend.th2), p1.y + ppend.l2*cosf(ppend.th2) };

    ppend.trail[ppend.tIdx] = p2;
    ppend.tIdx = (ppend.tIdx + 1) % P_TRAIL_MAX;
    if (ppend.tSize < P_TRAIL_MAX) ppend.tSize++;
}

void DrawPendulo(void) {
    DrawText("PÊNDULO DUPLO CAÓTICO (TEORIA DO CAOS)", 40, 70, 20, GOLD);
    DrawText("Simulação de Runge-Kutta 4 provando o movimento caótico determinístico.", 40, 100, 13, GRAY);

    Vector2 pivot = { SCREEN_WIDTH / 2.0f - 120.0f, SCREEN_HEIGHT / 2.0f - 20.0f };
    Vector2 p1 = { pivot.x + ppend.l1*sinf(ppend.th1), pivot.y + ppend.l1*cosf(ppend.th1) };
    Vector2 p2 = { p1.x + ppend.l2*sinf(ppend.th2), p1.y + ppend.l2*cosf(ppend.th2) };

    if (ppend.tSize >= 2) {
        for (int i=0; i<ppend.tSize-1; i++) {
            int idx1 = (ppend.tIdx - ppend.tSize + i + P_TRAIL_MAX) % P_TRAIL_MAX;
            int idx2 = (idx1 + 1) % P_TRAIL_MAX;
            if (Vec2Dist(ppend.trail[idx1], ppend.trail[idx2]) < 80.0f) {
                float f = (float)i / (float)ppend.tSize;
                Color col = (Color){ (unsigned char)(190 + f*65), (unsigned char)(150 + f*105), (unsigned char)(80 + f*175), (unsigned char)(f*240) };
                DrawLineEx(ppend.trail[idx1], ppend.trail[idx2], 1.0f + f*2.5f, col);
            }
        }
    }

    DrawLineEx(pivot, p1, 3.5f, LIGHTGRAY);
    DrawLineEx(p1, p2, 2.5f, GRAY);
    DrawCircleV(pivot, 6, GOLD);
    DrawCircleV(p1, ppend.m1, LIGHTGRAY);
    DrawCircleV(p2, ppend.m2, COLOR_GOLD_TEXT);
    DrawCircleV(p2, ppend.m2*0.4f, WHITE);

    int sX = SCREEN_WIDTH - 330;
    DrawRectangle(sX, 180, 300, 440, COLOR_SLATE_PANEL);
    DrawRectangleLines(sX, 180, 300, 440, COLOR_SLATE_BORDER);

    DrawText("MÉTRICAS DO SISTEMA", sX + 20, 200, 12, GOLD);
    DrawText(TextFormat("Ângulo Haste 1:    %.1f°", ppend.th1 * RAD2DEG), sX + 20, 235, 12, RAYWHITE);
    DrawText(TextFormat("Ângulo Haste 2:    %.1f°", ppend.th2 * RAD2DEG), sX + 20, 260, 12, RAYWHITE);
    DrawText(TextFormat("Velocidade Ang. 1:  %.2f rad/s", ppend.w1), sX + 20, 285, 11, LIGHTGRAY);
    DrawText(TextFormat("Velocidade Ang. 2:  %.2f rad/s", ppend.w2), sX + 20, 310, 11, LIGHTGRAY);

    // Energia Mecânica
    float v1 = ppend.l1 * ppend.w1;
    float v2 = v1*v1 + (ppend.l2*ppend.w2)*(ppend.l2*ppend.w2) + 2.0f*v1*(ppend.l2*ppend.w2)*cosf(ppend.th1-ppend.th2);
    float kinetic = 0.5f*ppend.m1*v1*v1 + 0.5f*ppend.m2*v2;
    float potential = (9.81f*6.0f) * (ppend.m1*(-ppend.l1*cosf(ppend.th1) + ppend.l1) + ppend.m2*(-ppend.l1*cosf(ppend.th1) - ppend.l2*cosf(ppend.th2) + ppend.l1 + ppend.l2));
    
    DrawText("MEDIDOR DE ENERGIA MECÂNICA (J):", sX + 20, 350, 10, GRAY);
    DrawText(TextFormat("E_total: %.1f J", kinetic+potential), sX + 20, 370, 13, COLOR_GOLD_TEXT);
    DrawRectangle(sX + 20, 395, 260, 16, (Color){ 40, 40, 45, 255 });
    float kRatio = kinetic / fmaxf(10.0f, kinetic+potential);
    DrawRectangle(sX + 20, 395, (int)(260 * kRatio), 16, RED);

    DrawText("Cinética (T)", sX + 20, 418, 10, RED);
    DrawText("Potencial (V)", sX + 180, 418, 10, GRAY);

    int px = sX + 20, py = 590, pw = 260, ph = 120;
    DrawRectangle(px, py-ph, pw, ph, (Color){ 10, 10, 12, 255 });
    DrawRectangleLines(px, py-ph, pw, ph, COLOR_SLATE_BORDER);
    DrawText("ESPAÇO DE FASES (Ângulo 1 vs 2)", px + 5, py - ph - 15, 9, GRAY);
    for (int i=0; i<ppend.tSize; i++) {
        int idx = (ppend.tIdx - ppend.tSize + i + P_TRAIL_MAX) % P_TRAIL_MAX;
        float ax = (float)px + (float)pw/2.0f + (ppend.trail[idx].x - pivot.x)*0.35f;
        float ay = (float)py - (float)ph/2.0f + (ppend.trail[idx].y - p1.y)*0.35f;
        if (ax >= px && ax <= px+pw && ay >= py-ph && ay <= py) DrawPixel(ax, ay, COLOR_GOLD_TEXT);
    }
}

// ===============================================================================
// 3. BURACO NEGRO & LENSING CÓSMICO
// ===============================================================================
#define BH_PARTICLES 450
#define BH_TRAIL_LEN 6
typedef struct { float r, th, y, speed; Color col; Vector3 hist[BH_TRAIL_LEN]; } BHPart;
static BHPart bhParts[BH_PARTICLES];
static float bhRs = 25.0f, bhRot = 0.6f, bhTilt = 0.35f, bhZoom = 2.4f;
static bool bhDrag = false; static Vector2 bhDragS = {0};

void InitBuracoNegro(void) {
    bhRot = 0.6f; bhTilt = 0.35f; bhZoom = 2.4f; bhDrag = false;
    for (int i=0; i<BH_PARTICLES; i++) {
        float rMin = bhRs * 1.5f, rMax = bhRs * 8.0f;
        float norm = (float)GetRandomValue(0, 10000) * 0.0001f;
        bhParts[i].r = rMin + (rMax - rMin) * powf(norm, 2.0f);
        bhParts[i].th = (float)GetRandomValue(0, 3600) * 0.1f * DEG2RAD;
        bhParts[i].y = (float)GetRandomValue(-120, 120) * 0.01f * (1.2f - bhParts[i].r/rMax);
        bhParts[i].speed = 1.3f / (sqrtf(bhParts[i].r * bhParts[i].r * bhParts[i].r) + 0.001f);
        float tempF = (bhParts[i].r - rMin) / (rMax - rMin);
        bhParts[i].col = (tempF < 0.15f) ? (Color){ 240, 245, 255, 255 } : ((tempF < 0.5f) ? (Color){ 255, 185, 60, 240 } : (Color){ 220, 95, 30, 200 });
        
        float px = bhParts[i].r * cosf(bhParts[i].th), pz = bhParts[i].r * sinf(bhParts[i].th);
        for (int h=0; h<BH_TRAIL_LEN; h++) bhParts[i].hist[h] = (Vector3){ px, bhParts[i].y, pz };
    }
}

bool ProjectBH(Vector3 p, float rs, float rot, float tilt, float zoom, float w, float h, float *ox, float *oy, float *odepth, float *orx, bool sec) {
    float rx = p.x * cosf(rot) - p.z * sinf(rot);
    float rz = p.x * sinf(rot) + p.z * cosf(rot);
    float ry = p.y;
    float px = rx, py = ry * cosf(tilt) - rz * sinf(tilt), pz = ry * sinf(tilt) + rz * cosf(tilt);
    float dProj = sqrtf(px*px + py*py); if (dProj < rs * 0.94f) return false;

    float ratio = rs / (dProj > 0.1f ? dProj : 0.1f);
    float def;
    if (sec) {
        def = 0.92f + 0.55f * powf(ratio, 2.2f) / (1.0f - 0.82f*ratio + 0.02f);
        py = -py * 0.9f;
    } else {
        def = (pz < 0) ? (1.0f + 1.25f * powf(ratio, 2.4f) / (1.0f - 0.72f*ratio + 0.02f)) : (1.0f + 0.12f * powf(ratio, 2.0f));
    }
    *ox = w/2.0f + px * def * 2.0f * zoom;
    *oy = h/2.0f + py * def * 2.0f * zoom;
    *odepth = pz; *orx = rx;
    return true;
}

void UpdateBuracoNegro(void) {
    float wh = GetMouseWheelMove(); if (wh != 0.0f) bhZoom = fmaxf(1.0f, fminf(5.0f, bhZoom + wh * 0.15f));
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && GetMousePosition().y > 40) { bhDrag = true; bhDragS = GetMousePosition(); }
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) bhDrag = false;
    if (bhDrag) {
        Vector2 m = GetMousePosition();
        bhRot -= (m.x - bhDragS.x) * 0.005f; bhTilt += (m.y - bhDragS.y) * 0.005f;
        bhDragS = m;
    }
    for (int i=0; i<BH_PARTICLES; i++) {
        bhParts[i].th += bhParts[i].speed * 180.0f * GetFrameTime();
        for (int h=BH_TRAIL_LEN-1; h>0; h--) bhParts[i].hist[h] = bhParts[i].hist[h-1];
        bhParts[i].hist[0] = (Vector3){ bhParts[i].r * cosf(bhParts[i].th), bhParts[i].y, bhParts[i].r * sinf(bhParts[i].th) };
    }
}

void DrawBuracoNegro(void) {
    DrawText("LENSING GRAVITACIONAL E RELATIVIDADE GERAL", 40, 70, 20, GOLD);
    DrawText("Arraste com o [Mouse Esquerdo] para rotacionar câmera • Use Scroll para Zoom", 40, 100, 13, GRAY);

    float w = (float)SCREEN_WIDTH, h = (float)SCREEN_HEIGHT;
    for (int sec=0; sec<2; sec++) {
        for (int i=0; i<BH_PARTICLES; i++) {
            float sx, sy, sD, sRx;
            if (ProjectBH(bhParts[i].hist[0], bhRs, bhRot, bhTilt, bhZoom, w, h, &sx, &sy, &sD, &sRx, sec == 1)) {
                float dop = 1.0f - 0.35f*(sRx/bhParts[i].r)*sinf(bhTilt);
                float sz = (1.5f + (bhParts[i].r / bhRs) * 0.08f) * dop;
                
                Color c = bhParts[i].col; c.a = (unsigned char)(dop * 180.0f);
                DrawCircle(sx, sy, sz, c);
                DrawCircle(sx, sy, sz*0.4f, WHITE);
            }
        }
    }
    DrawCircle(w/2, h/2, bhRs * 2.0f * bhZoom * 0.94f, BLACK);
    DrawCircleLines(w/2, h/2, bhRs * 2.0f * bhZoom * 0.94f + 1, (Color){ 255, 180, 50, 80 });

    int sX = 40, sY = SCREEN_HEIGHT - 120;
    DrawRectangle(sX, sY, 300, 85, COLOR_SLATE_PANEL);
    DrawRectangleLines(sX, sY, 300, 85, COLOR_SLATE_BORDER);
    DrawText("MÉTRICA DE SCHWARZSCHILD", sX+15, sY+10, 11, GOLD);
    DrawText(TextFormat("Massa Estelar: 10.0 M_Sol"), sX+15, sY+30, 11, RAYWHITE);
    DrawText(TextFormat("Horizonte Eventos: %.1f km", bhRs), sX+15, sY+48, 11, RAYWHITE);
    DrawText("Distorção relativística simulada na CPU", sX+15, sY+65, 10, LIME);
}

// ===============================================================================
// 4. ÓPTICA GEOMÉTRICA 3D
// ===============================================================================
static Vector3 optSrc = { -140.0f, 0.0f, -10.0f };
static float optN2 = 1.52f, optRot = 0.5f, optTilt = 0.4f, optZoom = 1.35f;
static bool optDrag = false; static Vector2 optDragS = {0};

void InitOptica(void) { optSrc = (Vector3){ -145.0f, 0.0f, -12.0f }; optN2 = 1.52f; optRot = 0.5f; optTilt = 0.4f; optZoom = 1.35f; optDrag = false; }

Vector2 ProjectOpt3D(Vector3 v, float rot, float tilt, float zoom, float w, float h, float *od) {
    float rx = v.x * cosf(rot) - v.z * sinf(rot);
    float rz = v.x * sinf(rot) + v.z * cosf(rot);
    float px = rx, py = v.y * cosf(tilt) - rz * sinf(tilt), pz = v.y * sinf(tilt) + rz * cosf(tilt);
    *od = pz;
    float scale = (380.0f / fmaxf(20.0f, 380.0f - pz)) * zoom * 1.5f;
    return (Vector2){ w/2.0f + px*scale, h/2.0f + py*scale };
}

bool IntersectOptBox(Vector3 rStart, Vector3 rDir, float bw, float bh, float bd, float *outT, Vector3 *outNormal) {
    float xMin = -bw/2, xMax = bw/2, yMin = -bh/2, yMax = bh/2, zMin = -bd/2, zMax = bd/2;
    float tMin = 0.001f, tMax = 99999.0f; Vector3 norm = {0};
    if (fabsf(rDir.x) > 0.0001f) {
        float t1 = (xMin - rStart.x)/rDir.x, t2 = (xMax - rStart.x)/rDir.x;
        float tn = fminf(t1, t2), tf = fmaxf(t1, t2);
        if (tn > tMin) { tMin = tn; norm = (rDir.x > 0.0f) ? (Vector3){-1,0,0} : (Vector3){1,0,0}; }
        tMax = fminf(tMax, tf);
    } else if (rStart.x < xMin || rStart.x > xMax) return false;
    if (fabsf(rDir.y) > 0.0001f) {
        float t1 = (yMin - rStart.y)/rDir.y, t2 = (yMax - rStart.y)/rDir.y;
        float tn = fminf(t1, t2), tf = fmaxf(t1, t2);
        if (tn > tMin) { tMin = tn; norm = (rDir.y > 0.0f) ? (Vector3){0,-1,0} : (Vector3){0,1,0}; }
        tMax = fminf(tMax, tf);
    } else if (rStart.y < yMin || rStart.y > yMax) return false;
    if (fabsf(rDir.z) > 0.0001f) {
        float t1 = (zMin - rStart.z)/rDir.z, t2 = (zMax - rStart.z)/rDir.z;
        float tn = fminf(t1, t2), tf = fmaxf(t1, t2);
        if (tn > tMin) { tMin = tn; norm = (rDir.z > 0.0f) ? (Vector3){0,0,-1} : (Vector3){0,0,1}; }
        tMax = fminf(tMax, tf);
    } else if (rStart.z < zMin || rStart.z > zMax) return false;
    if (tMin < tMax && tMin > 0.01f) { *outT = tMin; *outNormal = norm; return true; }
    return false;
}

Vector3 Refract(Vector3 inc, Vector3 norm, float n1, float n2, bool *tir) {
    *tir = false; float r = n1/n2;
    float lenI = sqrtf(inc.x*inc.x + inc.y*inc.y + inc.z*inc.z); inc = (Vector3){ inc.x/lenI, inc.y/lenI, inc.z/lenI };
    float lenN = sqrtf(norm.x*norm.x + norm.y*norm.y + norm.z*norm.z); norm = (Vector3){ norm.x/lenN, norm.y/lenN, norm.z/lenN };
    float dot = inc.x*norm.x + inc.y*norm.y + inc.z*norm.z;
    if (dot > 0.0f) { norm = (Vector3){ -norm.x, -norm.y, -norm.z }; dot = -dot; }
    float k = 1.0f - r*r*(1.0f - dot*dot);
    if (k < 0.0f) { *tir = true; return (Vector3){ inc.x - 2.0f*dot*norm.x, inc.y - 2.0f*dot*norm.y, inc.z - 2.0f*dot*norm.z }; }
    float term = r * -dot - sqrtf(k);
    return (Vector3){ r*inc.x + term*norm.x, r*inc.y + term*norm.y, r*inc.z + term*norm.z };
}

void UpdateOptica(void) {
    float wh = GetMouseWheelMove(); if (wh != 0.0f) optZoom = fmaxf(0.8f, fminf(4.0f, optZoom + wh*0.12f));
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && GetMousePosition().y > 40) { optDrag = true; optDragS = GetMousePosition(); }
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) optDrag = false;
    if (optDrag) {
        Vector2 m = GetMousePosition(); optRot -= (m.x-optDragS.x)*0.005f; optTilt += (m.y-optDragS.y)*0.005f; optDragS = m;
    }
    if (IsKeyDown(KEY_A)) optN2 = fmaxf(1.0f, optN2 - 0.008f);
    if (IsKeyDown(KEY_S)) optN2 = fminf(2.4f, optN2 + 0.008f);
    if (IsKeyDown(KEY_UP)) optSrc.y += 1.0f; if (IsKeyDown(KEY_DOWN)) optSrc.y -= 1.0f;
    if (IsKeyDown(KEY_RIGHT)) optSrc.z += 1.0f; if (IsKeyDown(KEY_LEFT)) optSrc.z -= 1.0f;
}

void DrawOptica(void) {
    DrawText("ÓPTICA GEOMÉTRICA 3D & LEI DE SNELL", 40, 70, 20, GOLD);
    DrawText("Arraste o [Mouse] para rotacionar 3D • Use [A]/[S] para mudar Índice de Refração (n)", 40, 100, 13, GRAY);

    float w = (float)SCREEN_WIDTH, h = (float)SCREEN_HEIGHT, d;
    float bw = 120.0f, bh = 80.0f, bd = 90.0f;
    Vector3 v[8] = {
        { -bw/2, -bh/2, -bd/2 }, { bw/2, -bh/2, -bd/2 }, { bw/2, bh/2, -bd/2 }, { -bw/2, bh/2, -bd/2 },
        { -bw/2, -bh/2,  bd/2 }, { bw/2, -bh/2,  bd/2 }, { bw/2, bh/2,  bd/2 }, { -bw/2, bh/2,  bd/2 }
    };
    Vector2 pV[8];
    for (int i=0; i<8; i++) pV[i] = ProjectOpt3D(v[i], optRot, optTilt, optZoom, w, h, &d);

    for (int i=0; i<4; i++) {
        DrawLineV(pV[i], pV[(i+1)%4], COLOR_SLATE_BORDER);
        DrawLineV(pV[i+4], pV[(i+1)%4+4], COLOR_SLATE_BORDER);
        DrawLineV(pV[i], pV[i+4], COLOR_SLATE_BORDER);
    }
    DrawTriangle(pV[0], pV[2], pV[1], (Color){ 80, 160, 240, 20 });
    DrawTriangle(pV[0], pV[3], pV[2], (Color){ 80, 160, 240, 20 });

    Vector2 pSrc = ProjectOpt3D(optSrc, optRot, optTilt, optZoom, w, h, &d);
    DrawCircleV(pSrc, 7.0f, YELLOW);

    for (int i=0; i<25; i++) {
        float rad = (-15.0f + i * 1.25f) * DEG2RAD;
        Vector3 rDir = { cosf(rad), sinf(rad)*0.15f, sinf(rad) };
        float tEnt; Vector3 nEnt;
        if (IntersectOptBox(optSrc, rDir, bw, bh, bd, &tEnt, &nEnt)) {
            Vector3 pEnt = { optSrc.x + rDir.x*tEnt, optSrc.y + rDir.y*tEnt, optSrc.z + rDir.z*tEnt };
            Vector2 pE = ProjectOpt3D(pEnt, optRot, optTilt, optZoom, w, h, &d);
            DrawLineV(pSrc, pE, YELLOW);

            bool tirEnt = false; Vector3 rRef = Refract(rDir, nEnt, 1.0f, optN2, &tirEnt);
            if (!tirEnt) {
                Vector3 iStart = { pEnt.x + rRef.x*0.1f, pEnt.y + rRef.y*0.1f, pEnt.z + rRef.z*0.1f };
                float tExt; Vector3 nExt;
                if (IntersectOptBox(iStart, rRef, bw, bh, bd, &tExt, &nExt)) {
                    Vector3 pExt = { iStart.x + rRef.x*tExt, iStart.y + rRef.y*tExt, iStart.z + rRef.z*tExt };
                    Vector2 pEx = ProjectOpt3D(pExt, optRot, optTilt, optZoom, w, h, &d);
                    DrawLineV(pE, pEx, SKYBLUE);

                    bool tirExt = false; Vector3 rExt = Refract(rRef, nExt, optN2, 1.0f, &tirExt);
                    Vector3 pEnd = { pExt.x + rExt.x*120.0f, pExt.y + rExt.y*120.0f, pExt.z + rExt.z*120.0f };
                    Vector2 pEndScr = ProjectOpt3D(pEnd, optRot, optTilt, optZoom, w, h, &d);
                    DrawLineV(pEx, pEndScr, tirExt ? ORANGE : LIME);
                }
            }
        }
    }

    int pX = SCREEN_WIDTH - 330;
    DrawRectangle(pX, SCREEN_HEIGHT - 170, 305, 140, COLOR_SLATE_PANEL);
    DrawRectangleLines(pX, SCREEN_HEIGHT - 170, 305, 140, COLOR_SLATE_BORDER);
    DrawText("ÓPTICA FÍSICA E LEI DE SNELL", pX+15, SCREEN_HEIGHT - 155, 11, GOLD);
    DrawText("Meio 1: Ar (n1 = 1.0)", pX+15, SCREEN_HEIGHT - 130, 11, GRAY);
    DrawText(TextFormat("Meio 2: Vidro (n2 = %.2f)", optN2), pX+15, SCREEN_HEIGHT - 112, 11, SKYBLUE);
    float crit = (optN2 > 1.0f) ? (asinf(1.0f/optN2)*RAD2DEG) : 90.0f;
    DrawText(TextFormat("Ângulo Crítico TIR:  %.1f°", crit), pX+15, SCREEN_HEIGHT - 86, 11, ORANGE);
    DrawText("n1·sen(θ1) = n2·sen(θ2)", pX+15, SCREEN_HEIGHT - 60, 10, LIME);
}

// ===============================================================================
// 5. JOGO DA VIDA DE CONWAY
// ===============================================================================
#define CONWAY_COLS 80
#define CONWAY_ROWS 45
static bool conwayGrid[CONWAY_COLS][CONWAY_ROWS] = {{0}};
static bool conwayTemp[CONWAY_COLS][CONWAY_ROWS] = {{0}};
static bool conwayRunning = false;
static float conwaySpeed = 10.0f, conwayTimer = 0.0f;
static int conwayDrawMode = 1;

void InitConway(void) {
    conwayRunning = false; conwaySpeed = 10.0f; conwayTimer = 0.0f; conwayDrawMode = 1;
    for (int x=0; x<CONWAY_COLS; x++) {
        for (int y=0; y<CONWAY_ROWS; y++) conwayGrid[x][y] = (GetRandomValue(0, 100) < 22);
    }
}

void ApplyConwayPreset(int pr) {
    for (int x=0; x<CONWAY_COLS; x++) {
        for (int y=0; y<CONWAY_ROWS; y++) conwayGrid[x][y] = false;
    }
    int cx = CONWAY_COLS/2, cy = CONWAY_ROWS/2;
    if (pr == 0) { // Glider
        conwayGrid[cx][cy-1] = true; conwayGrid[cx+1][cy] = true;
        conwayGrid[cx-1][cy+1] = true; conwayGrid[cx][cy+1] = true; conwayGrid[cx+1][cy+1] = true;
    } else if (pr == 1) { // Pulsar
        int off[] = { 2, 3, 4, 8, 9, 10 };
        for (int i=0; i<6; i++) {
            int d = off[i];
            conwayGrid[cx-d][cy-1] = true; conwayGrid[cx-d][cy-6] = true; conwayGrid[cx+d][cy-1] = true; conwayGrid[cx+d][cy-6] = true;
            conwayGrid[cx-d][cy+1] = true; conwayGrid[cx-d][cy+6] = true; conwayGrid[cx+d][cy+1] = true; conwayGrid[cx+d][cy+6] = true;
            conwayGrid[cx-1][cy-d] = true; conwayGrid[cx-6][cy-d] = true; conwayGrid[cx+1][cy-d] = true; conwayGrid[cx+6][cy-d] = true;
            conwayGrid[cx-1][cy+d] = true; conwayGrid[cx-6][cy+d] = true; conwayGrid[cx+1][cy+d] = true; conwayGrid[cx+6][cy+d] = true;
        }
    } else if (pr == 2) { // Gosper Gun
        int gx = 5, gy = 15;
        conwayGrid[gx+24][gy] = true; conwayGrid[gx+22][gy+1] = true; conwayGrid[gx+24][gy+1] = true;
        conwayGrid[gx+12][gy+2] = true; conwayGrid[gx+13][gy+2] = true; conwayGrid[gx+20][gy+2] = true; conwayGrid[gx+21][gy+2] = true; conwayGrid[gx+34][gy+2] = true; conwayGrid[gx+35][gy+2] = true;
        conwayGrid[gx+11][gy+3] = true; conwayGrid[gx+15][gy+3] = true; conwayGrid[gx+20][gy+3] = true; conwayGrid[gx+21][gy+3] = true; conwayGrid[gx+34][gy+3] = true; conwayGrid[gx+35][gy+3] = true;
        conwayGrid[gx][gy+4] = true; conwayGrid[gx+1][gy+4] = true; conwayGrid[gx+10][gy+4] = true; conwayGrid[gx+16][gy+4] = true; conwayGrid[gx+20][gy+4] = true; conwayGrid[gx+21][gy+4] = true;
        conwayGrid[gx][gy+5] = true; conwayGrid[gx+1][gy+5] = true; conwayGrid[gx+10][gy+5] = true; conwayGrid[gx+14][gy+5] = true; conwayGrid[gx+16][gy+5] = true; conwayGrid[gx+17][gy+5] = true; conwayGrid[gx+22][gy+5] = true; conwayGrid[gx+24][gy+5] = true;
        conwayGrid[gx+10][gy+6] = true; conwayGrid[gx+16][gy+6] = true; conwayGrid[gx+24][gy+6] = true;
        conwayGrid[gx+11][gy+7] = true; conwayGrid[gx+15][gy+7] = true; conwayGrid[gx+12][gy+8] = true; conwayGrid[gx+13][gy+8] = true;
    }
}

void UpdateConway(void) {
    if (IsKeyPressed(KEY_SPACE)) conwayRunning = !conwayRunning;
    if (IsKeyPressed(KEY_R)) InitConway();
    if (IsKeyPressed(KEY_UP)) conwaySpeed = fminf(60.0f, conwaySpeed + 2.0f);
    if (IsKeyPressed(KEY_DOWN)) conwaySpeed = fmaxf(1.0f, conwaySpeed - 2.0f);

    float cx = 40.0f, cy = 180.0f, cs = 9.0f;
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        Vector2 m = GetMousePosition();
        if (m.x >= cx && m.x < cx + CONWAY_COLS*cs && m.y >= cy && m.y < cy + CONWAY_ROWS*cs) {
            int gx = (int)((m.x - cx)/cs), gy = (int)((m.y - cy)/cs);
            if (gx >= 0 && gx < CONWAY_COLS && gy >= 0 && gy < CONWAY_ROWS) conwayGrid[gx][gy] = (conwayDrawMode == 1);
        }
    }
    if (!conwayRunning) return;
    conwayTimer += GetFrameTime();
    float step = 1.0f / conwaySpeed;
    while (conwayTimer >= step) {
        conwayTimer -= step;
        for (int x=0; x<CONWAY_COLS; x++) {
            for (int y=0; y<CONWAY_ROWS; y++) {
                int n = 0;
                for (int dx=-1; dx<=1; dx++) {
                    for (int dy=-1; dy<=1; dy++) {
                        if (dx == 0 && dy == 0) continue;
                        int nx = (x+dx+CONWAY_COLS)%CONWAY_COLS, ny = (y+dy+CONWAY_ROWS)%CONWAY_ROWS;
                        if (conwayGrid[nx][ny]) n++;
                    }
                }
                conwayTemp[x][y] = conwayGrid[x][y] ? (n == 2 || n == 3) : (n == 3);
            }
        }
        for (int x=0; x<CONWAY_COLS; x++) {
            for (int y=0; y<CONWAY_ROWS; y++) conwayGrid[x][y] = conwayTemp[x][y];
        }
    }
}

void DrawConway(void) {
    DrawText("JOGO DA VIDA DE CONWAY", 40, 70, 20, GOLD);
    DrawText("Clique e desenhe padrões • [Espaço] Iniciar/Pausar • [UP/DOWN] Altera Velocidade • [R] Reiniciar", 40, 100, 13, GRAY);

    float cx = 40.0f, cy = 180.0f, cs = 9.0f;
    DrawRectangle(cx, cy, CONWAY_COLS*cs, CONWAY_ROWS*cs, (Color){ 12, 12, 14, 255 });
    DrawRectangleLines(cx-1, cy-1, CONWAY_COLS*cs+2, CONWAY_ROWS*cs+2, COLOR_SLATE_BORDER);

    for (int x=0; x<CONWAY_COLS; x++) {
        for (int y=0; y<CONWAY_ROWS; y++) {
            if (conwayGrid[x][y]) DrawRectangle(cx + x*cs + 1, cy + y*cs + 1, cs - 1, cs - 1, LIME);
            else DrawRectangleLines(cx + x*cs, cy + y*cs, cs, cs, (Color){ 45, 45, 50, 45 });
        }
    }

    float pX = 780.0f, pY = 180.0f;
    DrawRectangle(pX, pY, 210, 405, COLOR_SLATE_PANEL);
    DrawRectangleLines(pX, pY, 210, 405, COLOR_SLATE_BORDER);

    DrawText("PARÂMETROS DA VIDA", pX + 15, pY + 15, 12, GOLD);
    DrawText(TextFormat("Estado: %s", conwayRunning ? "EXECUÇÃO" : "PAUSADO"), pX + 15, pY + 40, 11, conwayRunning ? LIME : ORANGE);
    DrawText(TextFormat("Velocidade: %.1f GPS", conwaySpeed), pX + 15, pY + 58, 11, SKYBLUE);

    if (DrawButton((Rectangle){ pX + 15, pY + 85, 180, 25 }, conwayRunning ? "PAUSAR" : "INICIAR", (Color){ 30, 30, 38, 255 }, (Color){ 50, 50, 60, 255 }, WHITE)) conwayRunning = !conwayRunning;
    if (DrawButton((Rectangle){ pX + 15, pY + 115, 180, 25 }, "LIMPAR GRADE", (Color){ 30, 30, 38, 255 }, (Color){ 50, 50, 60, 255 }, WHITE)) {
        for (int x=0; x<CONWAY_COLS; x++) {
            for (int y=0; y<CONWAY_ROWS; y++) conwayGrid[x][y] = false;
        }
        conwayRunning = false;
    }

    DrawText("Desenho:", pX + 15, pY + 155, 11, GRAY);
    if (DrawButton((Rectangle){ pX + 15, pY + 172, 85, 22 }, "VIVO", (conwayDrawMode == 1) ? LIME : (Color){ 30, 30, 38, 255 }, (Color){ 50, 50, 60, 255 }, WHITE)) conwayDrawMode = 1;
    if (DrawButton((Rectangle){ pX + 110, pY + 172, 85, 22 }, "BORRACHA", (conwayDrawMode == 0) ? RED : (Color){ 30, 30, 38, 255 }, (Color){ 50, 50, 60, 255 }, WHITE)) conwayDrawMode = 0;

    DrawText("Presets de Células:", pX + 15, pY + 215, 11, GOLD);
    if (DrawButton((Rectangle){ pX + 15, pY + 235, 180, 22 }, "Glider (Navegador)", (Color){ 30, 30, 38, 255 }, (Color){ 50, 50, 60, 255 }, WHITE)) ApplyConwayPreset(0);
    if (DrawButton((Rectangle){ pX + 15, pY + 262, 180, 22 }, "Pulsar (Oscilador)", (Color){ 30, 30, 38, 255 }, (Color){ 50, 50, 60, 255 }, WHITE)) ApplyConwayPreset(1);
    if (DrawButton((Rectangle){ pX + 15, pY + 289, 180, 22 }, "Gosper Glider Gun", (Color){ 30, 30, 38, 255 }, (Color){ 50, 50, 60, 255 }, WHITE)) ApplyConwayPreset(2);
    if (DrawButton((Rectangle){ pX + 15, pY + 316, 180, 22 }, "Semente Aleatória", (Color){ 30, 30, 38, 255 }, (Color){ 50, 50, 60, 255 }, WHITE)) InitConway();
}

// ===============================================================================
// 6. TABULEIRO DE GALTON
// ===============================================================================
#define GALTON_BEANS 160
#define GALTON_ROWS 10
#define GALTON_BINS 11
typedef struct { Vector2 pos; Vector2 vel; Color col; bool active; } GaltonBean;
static GaltonBean galtonBeans[GALTON_BEANS];
static int galtonBins[GALTON_BINS] = {0};
static Vector2 galtonPins[80];
static int galtonPinsCount = 0;
static float galtonReleaseTimer = 0.0f;
static int galtonTotal = 0;
static float galtonMean = 0.0f, galtonVariance = 0.0f, galtonStdDev = 0.0f;

void InitGalton(void) {
    galtonTotal = 0; galtonMean = 0; galtonVariance = 0; galtonStdDev = 0; galtonReleaseTimer = 0;
    for (int i=0; i<GALTON_BINS; i++) galtonBins[i] = 0;
    for (int i=0; i<GALTON_BEANS; i++) galtonBeans[i].active = false;

    galtonPinsCount = 0;
    float cx = 40.0f + 640.0f/2.0f, startY = 240.0f, spacing = 30.0f;
    for (int r=0; r<GALTON_ROWS; r++) {
        float rx = cx - (r * spacing)/2.0f, ry = startY + r * spacing * 0.866f;
        for (int p=0; p<=r; p++) {
            if (galtonPinsCount < 80) galtonPins[galtonPinsCount++] = (Vector2){ rx + p*spacing, ry };
        }
    }
}

void RecalcGaltonStats(void) {
    if (galtonTotal == 0) return;
    float sum = 0; for (int i=0; i<GALTON_BINS; i++) sum += galtonBins[i] * i;
    float mu = sum / (float)galtonTotal; galtonMean = mu - (GALTON_BINS-1)/2.0f;
    float sumSq = 0; for (int i=0; i<GALTON_BINS; i++) sumSq += galtonBins[i] * powf((float)i - mu, 2.0f);
    galtonVariance = sumSq / (float)galtonTotal; galtonStdDev = sqrtf(galtonVariance);
}

void SpawnGaltonBean(void) {
    for (int i=0; i<GALTON_BEANS; i++) {
        if (!galtonBeans[i].active) {
            float cx = 40.0f + 640.0f/2.0f;
            galtonBeans[i].pos = (Vector2){ cx + GetRandomValue(-150, 150)*0.01f, 180.0f + 15.0f };
            galtonBeans[i].vel = (Vector2){ GetRandomValue(-10, 10)*0.05f, 0.5f };
            Color palette[] = { RED, ORANGE, GOLD, GREEN, SKYBLUE, VIOLET };
            galtonBeans[i].col = palette[GetRandomValue(0, 5)];
            galtonBeans[i].active = true;
            break;
        }
    }
}

void UpdateGalton(void) {
    galtonReleaseTimer += GetFrameTime();
    if (galtonReleaseTimer >= 0.12f) { galtonReleaseTimer = 0.0f; SpawnGaltonBean(); }

    float dt = GetFrameTime(); if (dt > 0.05f) dt = 0.05f;
    float bY = 180.0f + 440.0f - 20.0f, startX = 40.0f + 640.0f/2.0f - ((GALTON_BINS-1)*30.0f)/2.0f;

    for (int i=0; i<GALTON_BEANS; i++) {
        if (!galtonBeans[i].active) continue;
        galtonBeans[i].vel.y += 320.0f * dt;
        if (galtonBeans[i].vel.y > 280.0f) galtonBeans[i].vel.y = 280.0f;
        galtonBeans[i].pos.x += galtonBeans[i].vel.x * dt;
        galtonBeans[i].pos.y += galtonBeans[i].vel.y * dt;

        for (int p=0; p<galtonPinsCount; p++) {
            float dist = Vec2Dist(galtonBeans[i].pos, galtonPins[p]);
            if (dist < 6.0f) {
                float ov = 6.0f - dist;
                Vector2 n = (dist > 0.001f) ? (Vector2){ (galtonBeans[i].pos.x - galtonPins[p].x)/dist, (galtonBeans[i].pos.y - galtonPins[p].y)/dist } : (Vector2){0, -1};
                galtonBeans[i].pos = Vec2Add(galtonBeans[i].pos, Vec2Scale(n, ov));
                float jit = GetRandomValue(-25, 25)*0.1f;
                galtonBeans[i].vel = Vec2Scale((Vector2){ n.x + jit, n.y }, Vec2Len(galtonBeans[i].vel)*0.32f);
                galtonBeans[i].vel.y += 12.0f;
                break;
            }
        }

        if (galtonBeans[i].pos.y >= bY - 4.0f) {
            int bIdx = (int)((galtonBeans[i].pos.x - (startX - 15.0f)) / 30.0f);
            if (bIdx >= 0 && bIdx < GALTON_BINS) { galtonBins[bIdx]++; galtonTotal++; RecalcGaltonStats(); }
            galtonBeans[i].active = false;
        }
    }
}

void DrawGalton(void) {
    DrawText("TABULEIRO DE GALTON", 40, 70, 20, GOLD);
    DrawText("Física estocástica demonstrando a formação da Distribuição Normal (Teorema Limite Central).", 40, 100, 13, GRAY);

    float cx = 40.0f, cy = 180.0f, cw = 640.0f, ch = 440.0f;
    DrawRectangle(cx, cy, cw, ch, (Color){ 12, 12, 14, 255 });
    DrawRectangleLines(cx-1, cy-1, cw+2, ch+2, COLOR_SLATE_BORDER);

    float bY = cy + ch - 20.0f, startX = cx + cw/2.0f - ((GALTON_BINS-1)*30.0f)/2.0f;
    float topY = cy + 50.0f + GALTON_ROWS * 30.0f * 0.866f + 25.0f;

    for (int i=0; i<=GALTON_BINS; i++) {
        float x = startX - 15.0f + i*30.0f;
        DrawLineV((Vector2){ x, topY }, (Vector2){ x, bY }, (Color){ 45, 45, 55, 120 });
    }
    for (int i=0; i<galtonPinsCount; i++) DrawCircleV(galtonPins[i], 2.5f, LIGHTGRAY);

    int maxCount = 1; for (int i=0; i<GALTON_BINS; i++) if (galtonBins[i] > maxCount) maxCount = galtonBins[i];
    float maxBarH = bY - topY - 15.0f;

    for (int i=0; i<GALTON_BINS; i++) {
        float x = startX + i*30.0f;
        if (galtonBins[i] > 0) {
            float bh = (galtonBins[i] * 5.0f); if (bh > maxBarH) bh = maxBarH;
            DrawRectangleGradientV(x - 13, bY - bh, 26, bh, Fade(SKYBLUE, 0.7f), Fade(DARKBLUE, 0.9f));
            DrawText(TextFormat("%d", galtonBins[i]), x - MeasureText(TextFormat("%d", galtonBins[i]), 8)/2, bY - bh - 10, 8, LIGHTGRAY);
        }
    }

    if (galtonTotal > 5 && galtonStdDev > 0.1f) {
        Vector2 prevPt = { 0 }; bool f = true;
        for (int i=0; i<GALTON_BINS; i++) {
            float x = startX + i*30.0f;
            float p = -powf((float)i - ((GALTON_BINS-1)/2.0f + galtonMean), 2.0f) / (2.0f * galtonVariance);
            float bh = expf(p) * maxCount * 5.0f; if (bh > maxBarH) bh = maxBarH;
            Vector2 curr = { x, bY - bh };
            if (f) { prevPt = curr; f = false; }
            else { DrawLineEx(prevPt, curr, 2.5f, COLOR_GOLD_TEXT); prevPt = curr; }
        }
    }

    for (int i=0; i<GALTON_BEANS; i++) {
        if (galtonBeans[i].active) DrawCircleV(galtonBeans[i].pos, 3.5f, galtonBeans[i].col);
    }

    float pX = 700.0f, pY = 180.0f;
    DrawRectangle(pX, pY, 290, 440, COLOR_SLATE_PANEL);
    DrawRectangleLines(pX, pY, 290, 440, COLOR_SLATE_BORDER);

    DrawText("TELEMETRIA ESTÁSTICA", pX + 15, pY + 15, 12, GOLD);
    DrawText(TextFormat("Grãos Lançados:  %d", galtonTotal), pX + 15, pY + 45, 12, LIGHTGRAY);
    DrawText(TextFormat("Média (mu):      %.3f", galtonMean), pX + 15, pY + 70, 12, COLOR_GOLD_TEXT);
    DrawText(TextFormat("Desv. Padrão:    %.3f", galtonStdDev), pX + 15, pY + 95, 12, COLOR_GOLD_TEXT);

    if (DrawButton((Rectangle){ pX + 15, pY + 280, 260, 25 }, "LANÇAR CASCATA (+50)", (Color){ 30, 30, 38, 255 }, (Color){ 50, 50, 60, 255 }, COLOR_GOLD_TEXT)) {
        for (int k=0; k<50; k++) SpawnGaltonBean();
    }
    if (DrawButton((Rectangle){ pX + 15, pY + 315, 260, 25 }, "LIMPAR TABULEIRO", (Color){ 30, 30, 38, 255 }, (Color){ 50, 50, 60, 255 }, RED)) InitGalton();
}

// ===============================================================================
// 7. ECOSSISTEMA LOTKA-VOLTERRA
// ===============================================================================
#define LOTKA_MAX_COELHOS 400
#define LOTKA_MAX_LOBOS 120
#define LOTKA_HIST_MAX 180
typedef struct { Vector2 pos, vel; bool active; float energy; } LotkaAgent;
static LotkaAgent lotkaPrey[LOTKA_MAX_COELHOS];
static LotkaAgent lotkaPred[LOTKA_MAX_LOBOS];
static int lotkaHistPrey[LOTKA_HIST_MAX], lotkaHistPred[LOTKA_HIST_MAX];
static int lotkaHistCount = 0, lotkaHistIdx = 0;
static float lotkaTimer = 0.0f; static bool lotkaRunning = true;

void InitLotka(void) {
    lotkaRunning = true; lotkaHistCount = 0; lotkaHistIdx = 0; lotkaTimer = 0.0f;
    for (int i=0; i<LOTKA_HIST_MAX; i++) { lotkaHistPrey[i] = 0; lotkaHistPred[i] = 0; }
    for (int i=0; i<LOTKA_MAX_COELHOS; i++) {
        lotkaPrey[i].pos = (Vector2){ GetRandomValue(45, 435), GetRandomValue(185, 575) };
        float a = (float)GetRandomValue(0, 360)*DEG2RAD; lotkaPrey[i].vel = (Vector2){ cosf(a)*45.0f, sinf(a)*45.0f };
        lotkaPrey[i].active = (i < 120);
    }
    for (int i=0; i<LOTKA_MAX_LOBOS; i++) {
        lotkaPred[i].pos = (Vector2){ GetRandomValue(45, 435), GetRandomValue(185, 575) };
        float a = (float)GetRandomValue(0, 360)*DEG2RAD; lotkaPred[i].vel = (Vector2){ cosf(a)*60.0f, sinf(a)*60.0f };
        lotkaPred[i].active = (i < 18); lotkaPred[i].energy = 50.0f;
    }
}

void UpdateLotka(void) {
    if (IsKeyPressed(KEY_SPACE)) lotkaRunning = !lotkaRunning;
    if (IsKeyPressed(KEY_R)) InitLotka();
    if (!lotkaRunning) return;

    float dt = GetFrameTime(); if (dt > 0.05f) dt = 0.05f;
    float ax = 40.0f, ay = 180.0f, aw = 440.0f, ah = 440.0f;
    int aPrey = 0, aPred = 0;

    for (int i=0; i<LOTKA_MAX_COELHOS; i++) {
        if (!lotkaPrey[i].active) continue;
        aPrey++;
        if (GetRandomValue(0, 100) < 5) {
            float a = (float)GetRandomValue(0, 360)*DEG2RAD; lotkaPrey[i].vel = (Vector2){ cosf(a)*45.0f, sinf(a)*45.0f };
        }
        lotkaPrey[i].pos.x += lotkaPrey[i].vel.x * dt; lotkaPrey[i].pos.y += lotkaPrey[i].vel.y * dt;
        if (lotkaPrey[i].pos.x < ax+5) { lotkaPrey[i].pos.x = ax+5; lotkaPrey[i].vel.x = fabsf(lotkaPrey[i].vel.x); }
        if (lotkaPrey[i].pos.x > ax+aw-5) { lotkaPrey[i].pos.x = ax+aw-5; lotkaPrey[i].vel.x = -fabsf(lotkaPrey[i].vel.x); }
        if (lotkaPrey[i].pos.y < ay+5) { lotkaPrey[i].pos.y = ay+5; lotkaPrey[i].vel.y = fabsf(lotkaPrey[i].vel.y); }
        if (lotkaPrey[i].pos.y > ay+ah-5) { lotkaPrey[i].pos.y = ay+ah-5; lotkaPrey[i].vel.y = -fabsf(lotkaPrey[i].vel.y); }

        if (GetRandomValue(0, 10000) < (int)(0.12f * 10000 * dt)) {
            for (int k=0; k<LOTKA_MAX_COELHOS; k++) {
                if (!lotkaPrey[k].active) {
                    lotkaPrey[k].pos = lotkaPrey[i].pos;
                    float a = (float)GetRandomValue(0,360)*DEG2RAD; lotkaPrey[k].vel = (Vector2){ cosf(a)*45.0f, sinf(a)*45.0f };
                    lotkaPrey[k].active = true; break;
                }
            }
        }
    }

    for (int i=0; i<LOTKA_MAX_LOBOS; i++) {
        if (!lotkaPred[i].active) continue;
        aPred++;
        lotkaPred[i].energy -= 18.0f * dt;
        if (lotkaPred[i].energy <= 0) { lotkaPred[i].active = false; continue; }

        float clsD = 9999.0f; int clsIdx = -1;
        for (int p=0; p<LOTKA_MAX_COELHOS; p++) {
            if (lotkaPrey[p].active) {
                float d = Vec2Dist(lotkaPred[i].pos, lotkaPrey[p].pos);
                if (d < clsD) { clsD = d; clsIdx = p; }
            }
        }
        if (clsIdx != -1 && clsD < 140.0f) {
            Vector2 dir = Vec2Norm(Vec2Sub(lotkaPrey[clsIdx].pos, lotkaPred[i].pos));
            lotkaPred[i].vel = Vec2Scale(dir, 70.0f);
        } else if (GetRandomValue(0, 100) < 5) {
            float a = (float)GetRandomValue(0, 360)*DEG2RAD; lotkaPred[i].vel = (Vector2){ cosf(a)*55.0f, sinf(a)*55.0f };
        }
        lotkaPred[i].pos.x += lotkaPred[i].vel.x * dt; lotkaPred[i].pos.y += lotkaPred[i].vel.y * dt;

        if (lotkaPred[i].pos.x < ax+5) { lotkaPred[i].pos.x = ax+5; lotkaPred[i].vel.x = fabsf(lotkaPred[i].vel.x); }
        if (lotkaPred[i].pos.x > ax+aw-5) { lotkaPred[i].pos.x = ax+aw-5; lotkaPred[i].vel.x = -fabsf(lotkaPred[i].vel.x); }
        if (lotkaPred[i].pos.y < ay+5) { lotkaPred[i].pos.y = ay+5; lotkaPred[i].vel.y = fabsf(lotkaPred[i].vel.y); }
        if (lotkaPred[i].pos.y > ay+ah-5) { lotkaPred[i].pos.y = ay+ah-5; lotkaPred[i].vel.y = -fabsf(lotkaPred[i].vel.y); }

        if (clsIdx != -1 && clsD < 8.0f) {
            lotkaPrey[clsIdx].active = false; lotkaPred[i].energy += 40.0f;
            if (lotkaPred[i].energy > 100.0f) lotkaPred[i].energy = 100.0f;
            if (GetRandomValue(0, 100) < 30) {
                for (int k=0; k<LOTKA_MAX_LOBOS; k++) {
                    if (!lotkaPred[k].active) {
                        lotkaPred[k].pos = lotkaPred[i].pos; lotkaPred[k].energy = 50.0f;
                        float a = (float)GetRandomValue(0, 360)*DEG2RAD; lotkaPred[k].vel = (Vector2){ cosf(a)*55.0f, sinf(a)*55.0f };
                        lotkaPred[k].active = true; break;
                    }
                }
            }
        }
    }

    lotkaTimer += dt;
    if (lotkaTimer >= 0.25f) {
        lotkaTimer = 0.0f;
        lotkaHistPrey[lotkaHistIdx] = aPrey; lotkaHistPred[lotkaHistIdx] = aPred;
        lotkaHistIdx = (lotkaHistIdx + 1) % LOTKA_HIST_MAX;
        if (lotkaHistCount < LOTKA_HIST_MAX) lotkaHistCount++;
    }
}

void DrawLotka(void) {
    DrawText("EQUILÍBRIO ECOLOGÓGICO (LOTKA-VOLTERRA)", 40, 70, 20, GOLD);
    DrawText("Simulação estocástica de presa-predador com dinâmica populacional cíclica em tempo real.", 40, 100, 13, GRAY);

    float ax = 40.0f, ay = 180.0f, aw = 440.0f, ah = 440.0f;
    DrawRectangle(ax, ay, aw, ah, (Color){ 12, 20, 12, 255 });
    DrawRectangleLines(ax-1, ay-1, aw+2, ah+2, (Color){ 40, 80, 40, 100 });

    int aPrey = 0, aPred = 0;
    for (int i=0; i<LOTKA_MAX_COELHOS; i++) {
        if (lotkaPrey[i].active) { DrawCircleV(lotkaPrey[i].pos, 2.5f, WHITE); aPrey++; }
    }
    for (int i=0; i<LOTKA_MAX_LOBOS; i++) {
        if (lotkaPred[i].active) { DrawCircleV(lotkaPred[i].pos, 4.0f, RED); aPred++; }
    }

    float pX = 510.0f, pY = 180.0f, pW = 474.0f, pH = 440.0f;
    DrawRectangle(pX, pY, pW, pH, COLOR_SLATE_PANEL);
    DrawRectangleLines(pX, pY, pW, pH, COLOR_SLATE_BORDER);

    float cx = pX + 20.0f, cy = pY + 20.0f, cw = pW - 40.0f, ch = 160.0f;
    DrawRectangle(cx, cy, cw, ch, (Color){ 10, 10, 12, 255 });
    DrawRectangleLines(cx, cy, cw, ch, COLOR_SLATE_BORDER);
    DrawText("GRAFICO POPULACIONAL TEMPORAL", cx+10, cy+10, 10, GRAY);
    DrawText(TextFormat("Coelhos: %d", aPrey), cx + cw - 140, cy + 10, 10, WHITE);
    DrawText(TextFormat("Lobos:   %d", aPred), cx + cw - 140, cy + 25, 10, RED);

    int maxPop = 200;
    for (int i=0; i<lotkaHistCount; i++) {
        if (lotkaHistPrey[i] > maxPop) maxPop = lotkaHistPrey[i];
        if (lotkaHistPred[i] > maxPop) maxPop = lotkaHistPred[i];
    }
    if (lotkaHistCount > 1) {
        for (int i=0; i<lotkaHistCount-1; i++) {
            int i1 = (lotkaHistIdx - lotkaHistCount + i + LOTKA_HIST_MAX) % LOTKA_HIST_MAX;
            int i2 = (i1 + 1) % LOTKA_HIST_MAX;
            float x1 = cx + ((float)i / (float)(LOTKA_HIST_MAX - 1)) * cw;
            float x2 = cx + ((float)(i+1) / (float)(LOTKA_HIST_MAX - 1)) * cw;

            float y1_prey = cy + ch - ((float)lotkaHistPrey[i1] / (float)maxPop)*(ch - 20.0f) - 5.0f;
            float y2_prey = cy + ch - ((float)lotkaHistPrey[i2] / (float)maxPop)*(ch - 20.0f) - 5.0f;
            DrawLineEx((Vector2){ x1, y1_prey }, (Vector2){ x2, y2_prey }, 1.8f, WHITE);

            float y1_pred = cy + ch - ((float)lotkaHistPred[i1] / (float)maxPop)*(ch - 20.0f) - 5.0f;
            float y2_pred = cy + ch - ((float)lotkaHistPred[i2] / (float)maxPop)*(ch - 20.0f) - 5.0f;
            DrawLineEx((Vector2){ x1, y1_pred }, (Vector2){ x2, y2_pred }, 1.8f, RED);
        }
    }

    float cY = cy + ch + 15.0f;
    DrawText("PARÂMETROS ECOSSISTEMA", pX + 20, cY, 11, GOLD);
    DrawText("Taxa Natalidade Coelhos: 12% / frame", pX + 20, cY + 25, 11, LIGHTGRAY);
    DrawText("Eficiência Predação Lobos: +40 energia", pX + 20, cY + 45, 11, LIGHTGRAY);

    if (DrawButton((Rectangle){ pX + 20, cY + 80, 200, 25 }, lotkaRunning ? "PAUSAR" : "INICIAR", (Color){ 30, 30, 38, 255 }, (Color){ 50, 50, 60, 255 }, WHITE)) lotkaRunning = !lotkaRunning;
    if (DrawButton((Rectangle){ pX + 240, cY + 80, 210, 25 }, "REINICIAR ECOSSISTEMA", (Color){ 30, 30, 38, 255 }, (Color){ 50, 50, 60, 255 }, RED)) InitLotka();
}

// ===============================================================================
// 8. FRACTAL DE MANDELBROT
// ===============================================================================
static Image mandelImg; static Texture2D mandelTex;
static double mandelCX = -0.7, mandelCY = 0.0, mandelZ = 1.0;
static int mandelMaxIt = 100, mandelPalette = 0;
static float mandelTime = 0.0f; static bool mandelGlide = false, mandelIsDrag = false;
static Vector2 mandelDragStart = {0};

void InitMandelbrot(void) {
    mandelCX = -0.7; mandelCY = 0.0; mandelZ = 1.0; mandelMaxIt = 100; mandelPalette = 0; mandelTime = 0.0f; mandelGlide = false; mandelIsDrag = false;
    mandelImg = GenImageColor(320, 220, BLACK);
    mandelTex = LoadTextureFromImage(mandelImg);
}

Color GetMandelColor(int it, int max, int pal) {
    if (it == max) return BLACK;
    float t = (float)it / (float)max;
    if (pal == 0) return (Color){ (unsigned char)(sinf(t*6.28f)*127+128), (unsigned char)(sinf(t*6.28f+2.0f)*127+128), (unsigned char)(sinf(t*6.28f+4.0f)*127+128), 255 };
    if (pal == 1) return (Color){ (unsigned char)(t*255.0f), (unsigned char)(powf(t,2.0f)*255.0f), (unsigned char)(powf(t,4.0f)*255.0f), 255 };
    if (pal == 2) return (Color){ (unsigned char)(powf(1.0f-t,3.0f)*30.0f + t*40.0f), (unsigned char)(powf(t,1.5f)*120.0f), (unsigned char)(t*255.0f), 255 };
    return (Color){ 0, (unsigned char)(powf(t,0.75f)*255.0f), 0, 255 };
}

void GenerateMandelbrot(void) {
    double start = GetTime(); Color *pixels = (Color *)mandelImg.data;
    int w = 320, h = 220; double aspect = (double)w / (double)h;
    double sizeX = 3.0 / mandelZ, sizeY = (3.0 / aspect) / mandelZ;
    double xMin = mandelCX - sizeX/2.0, yMin = mandelCY - sizeY/2.0;

    for (int py=0; py<h; py++) {
        double y0 = yMin + ((double)py / (double)h) * sizeY;
        for (int px=0; px<w; px++) {
            double x0 = xMin + ((double)px / (double)w) * sizeX;
            double x = 0.0, y = 0.0; int it = 0;
            while (x*x + y*y <= 4.0 && it < mandelMaxIt) {
                double tmp = x*x - y*y + x0; y = 2.0*x*y + y0; x = tmp; it++;
            }
            pixels[py * w + px] = GetMandelColor(it, mandelMaxIt, mandelPalette);
        }
    }
    mandelTime = (float)((GetTime() - start) * 1000.0);
    UpdateTexture(mandelTex, mandelImg.data);
}

void UpdateMandelbrot(void) {
    bool dirty = false;
    float wh = GetMouseWheelMove(); if (wh != 0.0f) { mandelZ = fmax(1.0, mandelZ + wh*mandelZ*0.15); dirty = true; }
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        Vector2 m = GetMousePosition();
        if (m.x >= 40 && m.x <= 40+560 && m.y >= 180 && m.y <= 180+385) { mandelIsDrag = true; mandelDragStart = m; }
    }
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) mandelIsDrag = false;
    if (mandelIsDrag) {
        Vector2 m = GetMousePosition(); float dx = m.x - mandelDragStart.x, dy = m.y - mandelDragStart.y; mandelDragStart = m;
        double aspect = 320.0/220.0, sizeX = 3.0/mandelZ, sizeY = (3.0/aspect)/mandelZ;
        mandelCX -= (double)dx * (sizeX / 560.0); mandelCY -= (double)dy * (sizeY / 385.0); dirty = true;
    }
    if (IsKeyDown(KEY_UP)) { mandelMaxIt = fmin(400, mandelMaxIt + 2); dirty = true; }
    if (IsKeyDown(KEY_DOWN)) { mandelMaxIt = fmax(10, mandelMaxIt - 2); dirty = true; }
    if (IsKeyDown(KEY_E)) { mandelZ = fmax(1.0, mandelZ + mandelZ*0.04); dirty = true; }
    if (IsKeyDown(KEY_Q)) { mandelZ = fmax(1.0, mandelZ - mandelZ*0.04); dirty = true; }
    if (mandelGlide) { mandelZ += mandelZ * 0.005; mandelCX += 0.00015/mandelZ; mandelCY -= 0.0001/mandelZ; dirty = true; }

    static int lastPal = -1; if (mandelPalette != lastPal) { lastPal = mandelPalette; dirty = true; }
    if (dirty || mandelTime == 0.0f) GenerateMandelbrot();
}

void DrawMandelbrot(void) {
    DrawText("CONJUNTO FRACTAL DE MANDELBROT", 40, 70, 20, GOLD);
    DrawText("Arraste o mouse para navegar • Use Scroll para aproximar • Teclas [E]/[Q] aceleram Zoom", 40, 100, 13, GRAY);

    float cx = 40.0f, cy = 180.0f, cw = 560.0f, ch = 385.0f;
    DrawTexturePro(mandelTex, (Rectangle){0,0,320,220}, (Rectangle){cx,cy,cw,ch}, (Vector2){0,0}, 0.0f, WHITE);
    DrawRectangleLines(cx-1, cy-1, cw+2, ch+2, COLOR_SLATE_BORDER);

    DrawRectangle(cx + 15, cy + ch - 55, 210, 42, Fade(BLACK, 0.7f));
    DrawText(TextFormat("Re: %.6f | Im: %.6f", mandelCX, mandelCY), cx + 22, cy + ch - 48, 9, GREEN);
    DrawText(TextFormat("Zoom: %.2e x  (It: %d)", mandelZ, mandelMaxIt), cx + 22, cy + ch - 32, 9, GOLD);

    float pX = 620.0f, pY = 180.0f, pW = 370.0f;
    DrawRectangle(pX, pY, pW, ch, COLOR_SLATE_PANEL);
    DrawRectangleLines(pX, pY, pW, ch, COLOR_SLATE_BORDER);

    DrawText("DASHBOARD FRACTAL", pX+15, pY+15, 12, GOLD);
    DrawText(TextFormat("Tempo Renderização: %.1f ms", mandelTime), pX+15, pY+42, 11, LIGHTGRAY);

    if (DrawButton((Rectangle){ pX+15, pY+75, 160, 25 }, mandelGlide ? "PARAR DRIFT" : "AUTO-DRIFT", (Color){ 30, 30, 38, 255 }, (Color){ 50, 50, 60, 255 }, mandelGlide ? GOLD : WHITE)) mandelGlide = !mandelGlide;
    if (DrawButton((Rectangle){ pX+190, pY+75, 165, 25 }, "RESETAR CAMPO", (Color){ 30, 30, 38, 255 }, (Color){ 50, 50, 60, 255 }, WHITE)) {
        mandelCX = -0.7; mandelCY = 0.0; mandelZ = 1.0; mandelMaxIt = 100; mandelGlide = false; GenerateMandelbrot();
    }

    DrawText("Selecione Paleta:", pX+15, pY+115, 11, GOLD);
    const char *pNames[] = { "NEON RAINBOW", "SOLAR FLARES", "COSMIC ABYSS", "MATRIX GREEN" };
    for (int p=0; p<4; p++) {
        Rectangle btn = { pX+15 + (p%2)*175, pY+135 + (p/2)*28, 165, 23 };
        Color bCol = (mandelPalette == p) ? (Color){ 45, 45, 55, 255 } : (Color){ 22, 22, 26, 255 };
        if (DrawButton(btn, pNames[p], bCol, (Color){50,50,65,255}, (mandelPalette == p) ? GOLD : GRAY)) mandelPalette = p;
    }
}

// ===============================================================================
// 9. MONTE CARLO PI
// ===============================================================================
#define MONTE_PTS 1000
typedef struct { Vector2 pos; bool inside; } MontePt;
static MontePt montePts[MONTE_PTS];
static int monteCount = 0; static long long monteIn = 0, monteTot = 0;
static float monteEstPi = 0, monteErr = 0, monteErrHist[180] = {0};
static int monteHistIdx = 0, monteHistCount = 0; static float monteHistTimer = 0;
static bool monteRunning = true;

void InitMonteCarlo(void) {
    monteIn = 0; monteTot = 0; monteCount = 0; monteEstPi = 0; monteErr = 0;
    monteHistIdx = 0; monteHistCount = 0; monteHistTimer = 0; monteRunning = true;
    for (int i=0; i<180; i++) monteErrHist[i] = 0;
}

void UpdateMonteCarlo(void) {
    if (IsKeyPressed(KEY_SPACE)) monteRunning = !monteRunning;
    if (IsKeyPressed(KEY_R)) InitMonteCarlo();
    if (!monteRunning) return;

    float cx = 40.0f, cy = 180.0f, sz = 400.0f;
    for (int i=0; i<35; i++) {
        float rx = (float)GetRandomValue(-100000, 100000)*0.00001f;
        float ry = (float)GetRandomValue(-100000, 100000)*0.00001f;
        bool ins = (rx*rx + ry*ry <= 1.0f);
        monteTot++; if (ins) monteIn++;

        Vector2 sPos = { cx + sz/2.0f + rx*(sz/2.0f), cy + sz/2.0f + ry*(sz/2.0f) };
        if (monteCount < MONTE_PTS) montePts[monteCount++] = (MontePt){ sPos, ins };
        else montePts[GetRandomValue(0, MONTE_PTS-1)] = (MontePt){ sPos, ins };
    }
    if (monteTot > 0) {
        monteEstPi = 4.0f * ((float)monteIn / (float)monteTot);
        monteErr = fabsf(monteEstPi - 3.14159265f);
    }
    monteHistTimer += GetFrameTime();
    if (monteHistTimer >= 0.15f) {
        monteHistTimer = 0.0f; monteErrHist[monteHistIdx] = monteErr;
        monteHistIdx = (monteHistIdx + 1) % 180;
        if (monteHistCount < 180) monteHistCount++;
    }
}

void DrawMonteCarlo(void) {
    DrawText("ESTIMAÇÃO DE PI POR MONTE CARLO", 40, 70, 20, GOLD);
    DrawText("Modelagem probabilística lançando pontos aleatórios para estimar o valor numérico de Pi.", 40, 100, 13, GRAY);

    float cx = 40.0f, cy = 180.0f, sz = 400.0f;
    DrawRectangle(cx, cy, sz, sz, (Color){ 12, 12, 14, 255 });
    DrawRectangleLines(cx-1, cy-1, sz+2, sz+2, COLOR_SLATE_BORDER);
    DrawCircleLines(cx + sz/2.0f, cy + sz/2.0f, sz/2.0f - 1.5f, Fade(GRAY, 0.4f));

    for (int i=0; i<monteCount; i++) {
        DrawCircleV(montePts[i].pos, 1.5f, montePts[i].inside ? Fade(GREEN, 0.65f) : Fade(RED, 0.65f));
    }

    float pX = 480.0f, pY = 180.0f, pW = 504.0f;
    DrawRectangle(pX, pY, pW, sz, COLOR_SLATE_PANEL);
    DrawRectangleLines(pX, pY, pW, sz, COLOR_SLATE_BORDER);

    DrawText("ESTIMATIVA ATUAL DE PI", pX+20, pY+15, 11, GOLD);
    DrawText(TextFormat("Pi  ≈  %.7f", monteEstPi), pX+20, pY+32, 22, GOLD);
    DrawText(TextFormat("Erro Absoluto:  %.7f", monteErr), pX+20, pY+60, 11, GRAY);

    float tx = pX + 20.0f, ty = pY + 85.0f, tw = pW - 40.0f, th = 110.0f;
    DrawRectangle(tx, ty, tw, th, (Color){ 10, 10, 12, 255 });
    DrawRectangleLines(tx, ty, tw, th, COLOR_SLATE_BORDER);
    DrawText("GRÁFICO LOGARÍTMICO DO ERRO", tx+10, ty+8, 9, GRAY);

    float maxErr = 0.12f; for (int i=0; i<monteHistCount; i++) if (monteErrHist[i] > maxErr) maxErr = monteErrHist[i];
    if (monteHistCount > 1) {
        for (int i=0; i<monteHistCount-1; i++) {
            int i1 = (monteHistIdx - monteHistCount + i + 180) % 180, i2 = (i1 + 1) % 180;
            float x1 = tx + ((float)i/179.0f)*tw, x2 = tx + ((float)(i+1)/179.0f)*tw;
            float y1 = ty + th - (monteErrHist[i1]/maxErr)*(th - 20.0f) - 5.0f;
            float y2 = ty + th - (monteErrHist[i2]/maxErr)*(th - 20.0f) - 5.0f;
            DrawLineEx((Vector2){ x1, y1 }, (Vector2){ x2, y2 }, 1.5f, COLOR_GOLD_TEXT);
        }
    }

    float bY = ty + th + 15.0f;
    DrawText(TextFormat("Pontos Amostrados (N):  %s", TextFormat("%lld", monteTot)), pX+20, bY, 11, LIGHTGRAY);
    DrawText(TextFormat("Pontos Internos:        %s", TextFormat("%lld", monteIn)), pX+20, bY+20, 11, GREEN);

    if (DrawButton((Rectangle){ pX+20, bY+55, 220, 25 }, monteRunning ? "PAUSAR" : "INICIAR", (Color){ 30, 30, 38, 255 }, (Color){ 50, 50, 60, 255 }, WHITE)) monteRunning = !monteRunning;
    if (DrawButton((Rectangle){ pX+260, bY+55, 220, 25 }, "REINICIAR CONTADORES", (Color){ 30, 30, 38, 255 }, (Color){ 50, 50, 60, 255 }, RED)) InitMonteCarlo();
}

// ===============================================================================
// MAIN ENTRY POINT
// ===============================================================================
int main(void) {
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Suite de Simuladores Educacionais Aurelius - Raylib");

    InitGases();
    InitPendulo();
    InitBuracoNegro();
    InitOptica();
    InitConway();
    InitGalton();
    InitLotka();
    InitMandelbrot();
    InitMonteCarlo();

    SetTargetFPS(60);

    const char *tabNames[] = {
        "Gases", "Pêndulo", "Buraco N.", "Óptica", "Conway", "Galton", "Ecológico", "Fractal", "Monte Carlo"
    };

    while (!WindowShouldClose()) {
        // Controle de Teclas Rápidas de Navegação
        if (IsKeyPressed(KEY_ONE)) activeSim = SIM_GASES;
        if (IsKeyPressed(KEY_TWO)) activeSim = SIM_PENDULO;
        if (IsKeyPressed(KEY_THREE)) activeSim = SIM_BURACO_NEGRO;
        if (IsKeyPressed(KEY_FOUR)) activeSim = SIM_OPTICA;
        if (IsKeyPressed(KEY_FIVE)) activeSim = SIM_CONWAY;
        if (IsKeyPressed(KEY_SIX)) activeSim = SIM_GALTON;
        if (IsKeyPressed(KEY_SEVEN)) activeSim = SIM_LOTKA;
        if (IsKeyPressed(KEY_EIGHT)) activeSim = SIM_MANDELBROT;
        if (IsKeyPressed(KEY_NINE)) activeSim = SIM_MONTE_CARLO;

        // Clique nas abas superiores para mudar simulador (Corrigindo Bug de Clique)
        float tabW = (float)SCREEN_WIDTH / 9.0f;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 m = GetMousePosition();
            if (m.y >= 0 && m.y <= 40) {
                int clicked = (int)(m.x / tabW);
                if (clicked >= 0 && clicked < 9) activeSim = (SimState)clicked;
            }
        }

        // Atualização da simulação ativa
        switch (activeSim) {
            case SIM_GASES:         UpdateGases(); break;
            case SIM_PENDULO:       UpdatePendulo(); break;
            case SIM_BURACO_NEGRO:  UpdateBuracoNegro(); break;
            case SIM_OPTICA:        UpdateOptica(); break;
            case SIM_CONWAY:        UpdateConway(); break;
            case SIM_GALTON:        UpdateGalton(); break;
            case SIM_LOTKA:         UpdateLotka(); break;
            case SIM_MANDELBROT:    UpdateMandelbrot(); break;
            case SIM_MONTE_CARLO:   UpdateMonteCarlo(); break;
        }

        BeginDrawing();
            ClearBackground(COLOR_SLATE_BG);

            // Desenha a simulação ativa
            switch (activeSim) {
                case SIM_GASES:         DrawGases(); break;
                case SIM_PENDULO:       DrawPendulo(); break;
                case SIM_BURACO_NEGRO:  DrawBuracoNegro(); break;
                case SIM_OPTICA:        DrawOptica(); break;
                case SIM_CONWAY:        DrawConway(); break;
                case SIM_GALTON:        DrawGalton(); break;
                case SIM_LOTKA:         DrawLotka(); break;
                case SIM_MANDELBROT:    DrawMandelbrot(); break;
                case SIM_MONTE_CARLO:   DrawMonteCarlo(); break;
            }

            // Barra Superior de Navegação
            DrawRectangle(0, 0, SCREEN_WIDTH, 40, COLOR_SLATE_PANEL);
            DrawLine(0, 40, SCREEN_WIDTH, 40, COLOR_SLATE_BORDER);

            for (int i=0; i<9; i++) {
                bool isCur = ((int)activeSim == i);
                Rectangle tRec = { i*tabW, 0, tabW, 40 };

                if (isCur) {
                    DrawRectangleRec(tRec, (Color){ 26, 26, 32, 255 });
                    DrawLineEx((Vector2){ i*tabW, 38 }, (Vector2){ (i+1)*tabW, 38 }, 2.0f, GOLD);
                } else {
                    if (CheckCollisionPointRec(GetMousePosition(), tRec)) {
                        DrawRectangleRec(tRec, (Color){ 18, 18, 22, 180 });
                    }
                }
                if (i > 0) DrawLine(i*tabW, 5, i*tabW, 35, COLOR_SLATE_BORDER);

                Color tCol = isCur ? GOLD : LIGHTGRAY;
                int tw = MeasureText(tabNames[i], 11);
                DrawText(tabNames[i], i*tabW + (tabW - tw)/2.0f, 14, 11, tCol);
            }

        EndDrawing();
    }

    UnloadTexture(mandelTex);
    UnloadImage(mandelImg);
    CloseWindow();
    return 0;
}
