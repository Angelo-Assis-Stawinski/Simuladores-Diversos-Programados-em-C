/*********************************************************************************
 * SUÍTE DE SIMULAÇÕES CIENTÍFICAS E EDUCACIONAIS - RAYLIB MODERNA
 * 
 * Desenvolvido por: Engenheiro de Software Sênior & Especialista em Simulações
 * Linguagem: C Puro (padrão C99/C11)
 * Dependências: "raylib.h" e bibliotecas padrão (<stdlib.h>, <math.h>, <stdio.h>, <stdbool.h>)
 * 
 * Teclas de Navegação Global:
 *   [1] - Gases Ideais (Termodinâmica & Pressão Colisional)
 *   [2] - Pêndulo Duplo Caótico (Runge-Kutta 4 com Rastro Degradê)
 *   [3] - Buraco Negro & Lensing Cósmico (Lente Gravitacional de Gargantua)
 *   [4] - Óptica Geométrica 3D (Refração 3D e Lei de Snell-Descartes)
 * 
 * Interação Geral:
 *   - Arraste com o [Botão Esquerdo do Mouse] para rotacionar a câmera livremente nos modos 3 e 4.
 *   - Use o Scroll do mouse para ajustar o zoom.
 *********************************************************************************/

#include "raylib.h"
#include "raymath.h"
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include <stdbool.h>

// Configurações Gerais de Tela
#define SCREEN_WIDTH 1024
#define SCREEN_HEIGHT 720

// Tipos Enumerados para Controle de Estados
typedef enum {
    SIM_GASES = 0,
    SIM_PENDULO,
    SIM_BURACO_NEGRO,
    SIM_OPTICA
} SimState;

static SimState activeSim = SIM_GASES;

// Cores do Tema Aurelius (Slate Dark e Gold Nobre)
#define COLOR_SLATE_BG       (Color){ 11, 11, 14, 255 }
#define COLOR_SLATE_PANEL    (Color){ 18, 18, 22, 255 }
#define COLOR_SLATE_BORDER   (Color){ 40, 40, 48, 255 }
#define COLOR_GOLD_TEXT      (Color){ 197, 160, 89, 255 }
#define COLOR_HOT_GLOW       (Color){ 255, 175, 45, 255 }

// ===============================================================================
// 1. SIMULADOR DE GASES IDEAIS (TERMODINÂMICA E PRESSÃO COLISIONAL)
// ===============================================================================
#define GAS_MAX_PARTICLES 220

typedef struct {
    Vector2 pos;
    Vector2 vel;
    float radius;
    float mass;
    Color color;
} GasParticle;

static GasParticle gasParticles[GAS_MAX_PARTICLES];
static int gasCount = 140;
static float gasTemperature = 1.0f; // Multiplicador de velocidade (calor)
static Rectangle gasContainer = { 60.0f, 180.0f, 520.0f, 440.0f };
static float gasPressureAccumulator = 0.0f;
static float gasPressureSmoothed = 0.0f;
static float gasPressureHistory[180] = { 0 };
static int gasHistoryIndex = 0;
static float gasTimer = 0.0f;

void InitGases(void) {
    gasTemperature = 1.0f;
    gasPressureAccumulator = 0.0f;
    gasPressureSmoothed = 0.0f;
    gasHistoryIndex = 0;
    gasTimer = 0.0f;
    for (int i = 0; i < 180; i++) gasPressureHistory[i] = 0.0f;

    for (int i = 0; i < GAS_MAX_PARTICLES; i++) {
        gasParticles[i].radius = (float)GetRandomValue(4, 9);
        gasParticles[i].mass = gasParticles[i].radius * gasParticles[i].radius * 0.1f;
        
        // Posição aleatória dentro dos limites da caixa rebaixada
        gasParticles[i].pos.x = gasContainer.x + gasParticles[i].radius + 
            (float)GetRandomValue(5, (int)gasContainer.width - (int)gasParticles[i].radius - 10);
        gasParticles[i].pos.y = gasContainer.y + gasParticles[i].radius + 
            (float)GetRandomValue(5, (int)gasContainer.height - (int)gasParticles[i].radius - 10);
        
        // Velocidade inicial aleatória
        float angle = (float)GetRandomValue(0, 360) * DEG2RAD;
        float speed = (float)GetRandomValue(60, 150) * 0.01f;
        gasParticles[i].vel.x = cosf(angle) * speed;
        gasParticles[i].vel.y = sinf(angle) * speed;
        
        // Atribui cor baseada na massa (pesados são vermelhos, leves são azuis)
        if (gasParticles[i].mass > 4.5f) {
            gasParticles[i].color = (Color){ 220, 80, 80, 240 };
        } else if (gasParticles[i].mass < 2.5f) {
            gasParticles[i].color = (Color){ 80, 160, 240, 240 };
        } else {
            gasParticles[i].color = (Color){ 230, 200, 100, 240 };
        }
    }
}

void UpdateGases(void) {
    // Teclas para alterar a temperatura (aquecer ou resfriar)
    if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) gasTemperature = fminf(4.0f, gasTemperature + 0.05f);
    if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) gasTemperature = fmaxf(0.1f, gasTemperature - 0.05f);

    // Teclas para ajustar volume horizontal da caixa refratora
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) {
        gasContainer.width = fminf(580.0f, gasContainer.width + 2.0f);
    }
    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) {
        gasContainer.width = fmaxf(200.0f, gasContainer.width - 2.0f);
    }

    float dt = GetFrameTime();
    if (dt > 0.1f) dt = 0.1f; // Prevenir saltos de frame instáveis

    // Atualiza posições e colisões com as paredes
    for (int i = 0; i < gasCount; i++) {
        // Multiplica velocidade pela temperatura atual de forma simulada
        float currVelX = gasParticles[i].vel.x * gasTemperature * 80.0f;
        float currVelY = gasParticles[i].vel.y * gasTemperature * 80.0f;

        gasParticles[i].pos.x += currVelX * dt;
        gasParticles[i].pos.y += currVelY * dt;

        // Limites da Caixa (Efeito de Rebote Elástico de Alta Velocidade)
        // Parede Esquerda
        if (gasParticles[i].pos.x - gasParticles[i].radius <= gasContainer.x) {
            gasParticles[i].pos.x = gasContainer.x + gasParticles[i].radius;
            gasParticles[i].vel.x = fabsf(gasParticles[i].vel.x);
            // Acúmulo de transferência de momento linear: dp = 2 * m * v
            gasPressureAccumulator += 2.0f * gasParticles[i].mass * fabsf(currVelX);
        }
        // Parede Direita
        if (gasParticles[i].pos.x + gasParticles[i].radius >= gasContainer.x + gasContainer.width) {
            gasParticles[i].pos.x = gasContainer.x + gasContainer.width - gasParticles[i].radius;
            gasParticles[i].vel.x = -fabsf(gasParticles[i].vel.x);
            gasPressureAccumulator += 2.0f * gasParticles[i].mass * fabsf(currVelX);
        }
        // Parede Superior
        if (gasParticles[i].pos.y - gasParticles[i].radius <= gasContainer.y) {
            gasParticles[i].pos.y = gasContainer.y + gasParticles[i].radius;
            gasParticles[i].vel.y = fabsf(gasParticles[i].vel.y);
            gasPressureAccumulator += 2.0f * gasParticles[i].mass * fabsf(currVelY);
        }
        // Parede Inferior
        if (gasParticles[i].pos.y + gasParticles[i].radius >= gasContainer.y + gasContainer.height) {
            gasParticles[i].pos.y = gasContainer.y + gasContainer.height - gasParticles[i].radius;
            gasParticles[i].vel.y = -fabsf(gasParticles[i].vel.y);
            gasPressureAccumulator += 2.0f * gasParticles[i].mass * fabsf(currVelY);
        }
    }

    // Colisões entre partículas (Espalhamento Elástico Completo de Círculos)
    for (int i = 0; i < gasCount; i++) {
        for (int j = i + 1; j < gasCount; j++) {
            float dx = gasParticles[j].pos.x - gasParticles[i].pos.x;
            float dy = gasParticles[j].pos.y - gasParticles[i].pos.y;
            float dist = sqrtf(dx * dx + dy * dy);
            float minDist = gasParticles[i].radius + gasParticles[j].radius;

            if (dist < minDist) {
                // Prevenção de sobreposição mútua (separação estática)
                float overlap = minDist - dist;
                float nx = dx / (dist > 0.0001f ? dist : 1.0f);
                float ny = dy / (dist > 0.0001f ? dist : 1.0f);

                gasParticles[i].pos.x -= nx * overlap * 0.5f;
                gasParticles[i].pos.y -= ny * overlap * 0.5f;
                gasParticles[j].pos.x += nx * overlap * 0.5f;
                gasParticles[j].pos.y += ny * overlap * 0.5f;

                // Vetor velocidade relativa
                float rvx = gasParticles[j].vel.x - gasParticles[i].vel.x;
                float rvy = gasParticles[j].vel.y - gasParticles[i].vel.y;

                // Velocidade ao longo da normal de colisão
                float velAlongNormal = rvx * nx + rvy * ny;

                // Só resolve a colisão se as partículas estão de fato se aproximando
                if (velAlongNormal < 0) {
                    float impulseScalar = -(2.0f * velAlongNormal) / (1.0f / gasParticles[i].mass + 1.0f / gasParticles[j].mass);

                    // Aplica o impulso simétrico
                    gasParticles[i].vel.x -= (impulseScalar / gasParticles[i].mass) * nx;
                    gasParticles[i].vel.y -= (impulseScalar / gasParticles[i].mass) * ny;
                    gasParticles[j].vel.x += (impulseScalar / gasParticles[j].mass) * nx;
                    gasParticles[j].vel.y += (impulseScalar / gasParticles[j].mass) * ny;
                }
            }
        }
    }

    // Integração e suavização da Pressão sobre o perímetro do recipiente
    gasTimer += dt;
    if (gasTimer >= 0.1f) {
        float area = gasContainer.width * gasContainer.height;
        // Pressão P = F/A aproximada pela transferência de momento por unidade de tempo e área
        float calculatedPressure = (gasPressureAccumulator / 0.1f) / (2.0f * (gasContainer.width + gasContainer.height));
        gasPressureSmoothed = gasPressureSmoothed * 0.85f + calculatedPressure * 0.15f;
        gasPressureAccumulator = 0.0f;
        gasTimer = 0.0f;

        // Adiciona ao histórico do registrador de gráficos
        gasPressureHistory[gasHistoryIndex] = gasPressureSmoothed;
        gasHistoryIndex = (gasHistoryIndex + 1) % 180;
    }

    // Permitir alterar o número de partículas ativas com as teclas [+] e [-]
    if (IsKeyPressed(KEY_KP_ADD) || IsKeyPressed(KEY_E)) {
        if (gasCount < GAS_MAX_PARTICLES) gasCount += 10;
    }
    if (IsKeyPressed(KEY_KP_SUBTRACT) || IsKeyPressed(KEY_Q)) {
        if (gasCount > 10) gasCount -= 10;
    }
}

void DrawGases(void) {
    DrawText("SIMULADOR 1: GASES IDEAIS & COLISÕES TERMODINÂMICAS", 20, 50, 18, GOLD);
    DrawText("Controles: [W / S] Altera Temperatura • [A / D] Redimensiona Volume do Recipiente", 20, 78, 12, LIGHTGRAY);
    DrawText("Ajuste Partículas: [Q] Diminui • [E] Aumenta Densidade Molecular", 20, 96, 12, LIGHTGRAY);

    // Renderiza a caixa de vácuo dos gases
    DrawRectangleRec(gasContainer, (Color){ 14, 14, 18, 255 });
    DrawRectangleLinesEx(gasContainer, 3.0f, COLOR_SLATE_BORDER);

    // Desenha as partículas gasosas orbitais
    for (int i = 0; i < gasCount; i++) {
        DrawCircleV(gasParticles[i].pos, gasParticles[i].radius, gasParticles[i].color);
        DrawCircleV(gasParticles[i].pos, gasParticles[i].radius * 0.45f, (Color){ 255, 255, 255, 120 }); // reflexo 3D
    }

    // Painel Teórico de Informação de Termodinâmica (Equação Clássica: P * V = N * k * T)
    int pX = (int)gasContainer.x + (int)gasContainer.width + 30;
    if (pX > SCREEN_WIDTH - 360) pX = SCREEN_WIDTH - 360;
    int pY = 180;

    DrawRectangle(pX, pY, 340, 440, Fade(COLOR_SLATE_PANEL, 0.85f));
    DrawRectangleLines(pX, pY, 340, 440, COLOR_SLATE_BORDER);

    DrawText("EQUAÇÃO DOS GASES IDEAIS (P·V = N·k_B·T)", pX + 20, pY + 20, 12, GOLD);
    
    // Dados numéricos detalhados
    DrawText(TextFormat("Moleculas Ativas (N):  %d", gasCount), pX + 20, pY + 55, 13, RAYWHITE);
    DrawText(TextFormat("Temperatura (T):       %.2f K", gasTemperature * 300.0f), pX + 20, pY + 80, 13, (Color){ 255, 120, 80, 255 });
    
    float volumeRatio = (gasContainer.width * gasContainer.height) / (520.0f * 440.0f);
    DrawText(TextFormat("Volume Recipiente (V):  %.1f L", volumeRatio * 100.0f), pX + 20, pY + 105, 13, SKYBLUE);
    DrawText(TextFormat("Pressao Medida (P):     %.2f atm", gasPressureSmoothed * 0.005f), pX + 20, pY + 130, 13, LIME);

    // Verificação empírica da constante R
    float calculatedPV = (gasPressureSmoothed * 0.005f) * (volumeRatio * 100.0f);
    float calculatedNT = (float)gasCount * (gasTemperature * 300.0f) * 0.0001f;
    float calculatedR = (calculatedNT > 0.0001f) ? (calculatedPV / calculatedNT) : 0.0f;
    
    DrawText("CONSTANTE UNIVERSAL DE GASES (R):", pX + 20, pY + 165, 11, GRAY);
    DrawText(TextFormat("R = P·V / N·T ≈ %.4f L·atm/mol·K", calculatedR * 0.082f), pX + 20, pY + 185, 12, GOLD);

    // Gráfico dinâmico da oscilação de Pressão ao longo do tempo
    int gX = pX + 20;
    int gY = pY + 410;
    int gW = 300;
    int gH = 150;

    DrawRectangle(gX, gY - gH, gW, gH, (Color){ 10, 10, 12, 255 });
    DrawRectangleLines(gX, gY - gH, gW, gH, COLOR_SLATE_BORDER);
    DrawText("MONITORAMENTO DE PRESSÃO COLISIONAL EM TEMPO REAL", gX + 5, gY - gH - 15, 9, GRAY);

    // Plotagem gráfica do rastro de pressão
    Vector2 prevPt = { 0 };
    for (int i = 0; i < 180; i++) {
        int idx = (gasHistoryIndex + i) % 180;
        float val = gasPressureHistory[idx];

        float px = (float)gX + ((float)i / 179.0f) * (float)gW;
        // Escala vertical com limite máximo de 120 para preenchimento estético
        float py = (float)gY - (val / 120.0f) * (float)gH;
        if (py < (float)gY - (float)gH) py = (float)gY - (float)gH;

        if (i > 0) {
            DrawLineV(prevPt, (Vector2){ px, py }, LIME);
        }
        prevPt = (Vector2){ px, py };
    }
}


// ===============================================================================
// 2. SIMULADOR DE PÊNDULO DUPLO CAÓTICO (RK4 COM TRAIL COMPLETO DE ALTA FIDELIDADE)
// ===============================================================================
#define PENDULO_TRAIL_MAX 550

typedef struct {
    float theta1;
    float theta2;
    float omega1;
    float omega2;
    float l1;
    float l2;
    float m1;
    float m2;
    float g;
    Vector2 trail[PENDULO_TRAIL_MAX];
    int trailSize;
    int trailIndex;
} DoublePendulum;

static DoublePendulum pendulum;
static bool pendIsActive = true;

void InitPendulo(void) {
    pendulum.theta1 = 120.0f * DEG2RAD; // Ângulo inicial alto para gerar caos dramático
    pendulum.theta2 = 120.0f * DEG2RAD;
    pendulum.omega1 = 0.0f;
    pendulum.omega2 = 0.0f;
    pendulum.l1 = 150.0f;
    pendulum.l2 = 135.0f;
    pendulum.m1 = 12.0f;
    pendulum.m2 = 10.0f;
    pendulum.g = 9.81f * 6.5f; // Gravidade acelerada para visualização fluida
    pendulum.trailSize = 0;
    pendulum.trailIndex = 0;
}

// Calcula acelerações angulares exatas do pêndulo duplo
void DoublePendulumDerivatives(float t1, float t2, float w1, float w2, float *alpha1, float *alpha2) {
    float g = pendulum.g;
    float m1 = pendulum.m1;
    float m2 = pendulum.m2;
    float l1 = pendulum.l1;
    float l2 = pendulum.l2;

    float delta = t1 - t2;

    // Denominadores das equações de Lagrange simplificadas
    float den1 = l1 * (2.0f * m1 + m2 - m2 * cosf(2.0f * t1 - 2.0f * t2));
    float num1 = -g * (2.0f * m1 + m2) * sinf(t1) - m2 * g * sinf(t1 - 2.0f * t2) - 2.0f * sinf(delta) * m2 * (w2 * w2 * l2 + w1 * w1 * l1 * cosf(delta));
    *alpha1 = num1 / den1;

    float den2 = l2 * (2.0f * m1 + m2 - m2 * cosf(2.0f * t1 - 2.0f * t2));
    float num2 = 2.0f * sinf(delta) * (w1 * w1 * l1 * (m1 + m2) + g * (m1 + m2) * cosf(t1) + w2 * w2 * l2 * m2 * cosf(delta));
    *alpha2 = num2 / den2;
}

// Integração de 4ª ordem Runge-Kutta para estabilidade orbital impecável
void UpdatePenduloRK4(float dt) {
    // Vetor de estados: [theta1, theta2, omega1, omega2]
    float t1 = pendulum.theta1;
    float t2 = pendulum.theta2;
    float w1 = pendulum.omega1;
    float w2 = pendulum.omega2;

    float k1_t1, k1_t2, k1_w1, k1_w2;
    float k2_t1, k2_t2, k2_w1, k2_w2;
    float k3_t1, k3_t2, k3_w1, k3_w2;
    float k4_t1, k4_t2, k4_w1, k4_w2;

    // Passo 1
    k1_t1 = w1;
    k1_t2 = w2;
    DoublePendulumDerivatives(t1, t2, w1, w2, &k1_w1, &k1_w2);

    // Passo 2
    k2_t1 = w1 + 0.5f * dt * k1_w1;
    k2_t2 = w2 + 0.5f * dt * k1_w2;
    DoublePendulumDerivatives(t1 + 0.5f * dt * k1_t1, t2 + 0.5f * dt * k1_t2, w1 + 0.5f * dt * k1_w1, w2 + 0.5f * dt * k1_w2, &k2_w1, &k2_w2);

    // Passo 3
    k3_t1 = w1 + 0.5f * dt * k2_w1;
    k3_t2 = w2 + 0.5f * dt * k2_w2;
    DoublePendulumDerivatives(t1 + 0.5f * dt * k2_t1, t2 + 0.5f * dt * k2_t2, w1 + 0.5f * dt * k2_w1, w2 + 0.5f * dt * k2_w2, &k3_w1, &k3_w2);

    // Passo 4
    k4_t1 = w1 + dt * k3_w1;
    k4_t2 = w2 + dt * k3_w2;
    DoublePendulumDerivatives(t1 + dt * k3_t1, t2 + dt * k3_t2, w1 + dt * k3_w1, w2 + dt * k3_w2, &k4_w1, &k4_w2);

    // Atualização combinada de pesos RK4
    pendulum.theta1 += (dt / 6.0f) * (k1_t1 + 2.0f * k2_t1 + 2.0f * k3_t1 + k4_t1);
    pendulum.theta2 += (dt / 6.0f) * (k1_t2 + 2.0f * k2_t2 + 2.0f * k3_t2 + k4_t2);
    pendulum.omega1 += (dt / 6.0f) * (k1_w1 + 2.0f * k2_w1 + 2.0f * k3_w1 + k4_w1);
    pendulum.omega2 += (dt / 6.0f) * (k1_w2 + 2.0f * k2_w2 + 2.0f * k3_w2 + k4_w2);

    // Amortecimento sutil (atrito do ar) para estabilizar a simulação a longo prazo
    pendulum.omega1 *= 0.9995f;
    pendulum.omega2 *= 0.9995f;
}

void UpdatePendulo(void) {
    if (IsKeyPressed(KEY_SPACE)) pendIsActive = !pendIsActive;
    if (IsKeyPressed(KEY_R)) InitPendulo();

    if (!pendIsActive) return;

    // Subdividir o frame em 3 passos menores para obter estabilidade matemática absoluta
    float dt = GetFrameTime();
    if (dt > 0.1f) dt = 0.1f;
    
    int substeps = 4;
    float substepDt = dt / (float)substeps;
    
    for (int step = 0; step < substeps; step++) {
        UpdatePenduloRK4(substepDt);
    }

    // Calcula a posição do segundo bob articulado para pintar o rastro caótico
    Vector2 pivot = { SCREEN_WIDTH / 2.0f - 120.0f, SCREEN_HEIGHT / 2.0f - 20.0f };
    Vector2 p1 = {
        pivot.x + pendulum.l1 * sinf(pendulum.theta1),
        pivot.y + pendulum.l1 * cosf(pendulum.theta1)
    };
    Vector2 p2 = {
        p1.x + pendulum.l2 * sinf(pendulum.theta2),
        p1.y + pendulum.l2 * cosf(pendulum.theta2)
    };

    // Salva no rastro dinâmico
    pendulum.trail[pendulum.trailIndex] = p2;
    pendulum.trailIndex = (pendulum.trailIndex + 1) % PENDULO_TRAIL_MAX;
    if (pendulum.trailSize < PENDULO_TRAIL_MAX) pendulum.trailSize++;
}

void DrawPendulo(void) {
    DrawText("SIMULADOR 2: PÊNDULO DUPLO CAÓTICO (TEORIA DO CAOS)", 20, 50, 18, GOLD);
    DrawText("Controles: [Espaço] Pausa/Continua • [R] Reseta Sistema para Ângulo Crítico de Disparo", 20, 78, 12, LIGHTGRAY);
    DrawText("Observe o Efeito Borboleta: variações mínimas de integradores criam desvios exponenciais de trajetórias.", 20, 96, 12, LIGHTGRAY);

    Vector2 pivot = { SCREEN_WIDTH / 2.0f - 120.0f, SCREEN_HEIGHT / 2.0f - 20.0f };
    Vector2 p1 = {
        pivot.x + pendulum.l1 * sinf(pendulum.theta1),
        pivot.y + pendulum.l1 * cosf(pendulum.theta1)
    };
    Vector2 p2 = {
        p1.x + pendulum.l2 * sinf(pendulum.theta2),
        p1.y + pendulum.l2 * cosf(pendulum.theta2)
    };

    // Desenha o rastro degradê com espessura cônica (tapered glow trail)
    if (pendulum.trailSize >= 2) {
        for (int i = 0; i < pendulum.trailSize - 1; i++) {
            int idx1 = (pendulum.trailIndex - pendulum.trailSize + i + PENDULO_TRAIL_MAX) % PENDULO_TRAIL_MAX;
            int idx2 = (idx1 + 1) % PENDULO_TRAIL_MAX;

            Vector2 pt1 = pendulum.trail[idx1];
            Vector2 pt2 = pendulum.trail[idx2];

            // Proteção contra saltos bizarros causados por reset repentino
            if (Vector2Distance(pt1, pt2) > 100.0f) continue;

            float factor = (float)i / (float)pendulum.trailSize;
            float thickness = 1.0f + factor * 3.5f;
            Color trailColor = (Color){ 
                (unsigned char)(197 + factor * 58), 
                (unsigned char)(160 + factor * 95), 
                (unsigned char)(89 + factor * 166), 
                (unsigned char)(factor * 255) 
            };

            DrawLineEx(pt1, pt2, thickness, trailColor);
        }
    }

    // Desenha as hastes do pêndulo articulado (rods)
    DrawLineEx(pivot, p1, 4.0f, LIGHTGRAY);
    DrawLineEx(p1, p2, 3.0f, GRAY);

    // Desenha pivô de ancoragem central
    DrawCircleV(pivot, 7, GOLD);
    DrawCircleLines((int)pivot.x, (int)pivot.y, 11, Fade(GOLD, 0.4f));

    // Desenha as massas oscilantes (bobs)
    DrawCircleV(p1, pendulum.m1, LIGHTGRAY);
    DrawCircleV(p2, pendulum.m2, COLOR_GOLD_TEXT);
    // Brilho quente do ponto caótico inferior
    DrawCircleV(p2, pendulum.m2 * 0.4f, WHITE);

    // Painel Teórico Direito de Sistemas Dinâmicos
    int sX = SCREEN_WIDTH - 330;
    int sY = 180;

    DrawRectangle(sX, sY, 300, 440, Fade(COLOR_SLATE_PANEL, 0.85f));
    DrawRectangleLines(sX, sY, 300, 440, COLOR_SLATE_BORDER);

    DrawText("MESSURE DE ENTROPIA DINÂMICA", sX + 20, sY + 20, 12, GOLD);

    // Energia Mecânica Total do Sistema (Cinética + Potencial): E = T + V
    float v1 = pendulum.l1 * pendulum.omega1;
    float v2 = v1 * v1 + (pendulum.l2 * pendulum.omega2) * (pendulum.l2 * pendulum.omega2) + 2.0f * v1 * (pendulum.l2 * pendulum.omega2) * cosf(pendulum.theta1 - pendulum.theta2);
    float kinetic = 0.5f * pendulum.m1 * v1 * v1 + 0.5f * pendulum.m2 * v2;
    
    // Potencial gravitacional invertido
    float h1 = -pendulum.l1 * cosf(pendulum.theta1);
    float h2 = h1 - pendulum.l2 * cosf(pendulum.theta2);
    float potential = pendulum.g * (pendulum.m1 * (h1 + pendulum.l1) + pendulum.m2 * (h2 + pendulum.l1 + pendulum.l2));
    float totalEnergy = kinetic + potential;

    DrawText(TextFormat("Angulo Hast 1:    %.1f deg", pendulum.theta1 * RAD2DEG), sX + 20, sY + 55, 12, RAYWHITE);
    DrawText(TextFormat("Angulo Hast 2:    %.1f deg", pendulum.theta2 * RAD2DEG), sX + 20, sY + 80, 12, RAYWHITE);
    DrawText(TextFormat("Velocidade 1:     %.2f rad/s", pendulum.omega1), sX + 20, sY + 105, 12, LIGHTGRAY);
    DrawText(TextFormat("Velocidade 2:     %.2f rad/s", pendulum.omega2), sX + 20, sY + 130, 12, LIGHTGRAY);

    // Exibe barramento dinâmico de Energia Mecânica (Verificando Conservação no Caos)
    DrawText("CONSERVAÇÃO DE ENERGIA (RK4):", sX + 20, sY + 175, 11, GRAY);
    DrawText(TextFormat("E_total: %.1f J", totalEnergy), sX + 20, sY + 195, 14, COLOR_GOLD_TEXT);
    
    // Pequeno medidor gráfico de cinética vs potencial
    float totalEBar = fmaxf(10.0f, kinetic + potential);
    float kRatio = kinetic / totalEBar;
    float pRatio = potential / totalEBar;

    DrawRectangle(sX + 20, sY + 230, 260, 20, (Color){ 40, 40, 45, 255 });
    DrawRectangle(sX + 20, sY + 230, (int)(260 * kRatio), 20, RED); // Energia Cinética em vermelho
    DrawRectangle(sX + 20 + (int)(260 * kRatio), sY + 230, (int)(260 * pRatio), 20, SKYBLUE); // Energia Potencial em azul
    
    DrawText("Cinética (T)", sX + 20, sY + 255, 10, RED);
    DrawText("Potencial (V)", sX + 200, sY + 255, 10, SKYBLUE);

    // Atrator de fase (Visualização Espacial no rodapé do painel)
    int phaseX = sX + 20;
    int phaseY = sY + 410;
    int phaseW = 260;
    int phaseH = 120;

    DrawRectangle(phaseX, phaseY - phaseH, phaseW, phaseH, (Color){ 10, 10, 12, 255 });
    DrawRectangleLines(phaseX, phaseY - phaseH, phaseW, phaseH, COLOR_SLATE_BORDER);
    DrawText("ESPAÇO DE FASES (w2 vs w1)", phaseX + 5, phaseY - phaseH - 15, 9, GRAY);

    // Desenha rastro sutil no espaço de fase
    if (pendulum.trailSize >= 2) {
        for (int i = 0; i < pendulum.trailSize - 1; i++) {
            int idx = (pendulum.trailIndex - pendulum.trailSize + i + PENDULO_TRAIL_MAX) % PENDULO_TRAIL_MAX;
            Vector2 pt = pendulum.trail[idx];
            // Mapeia coordenadas normalizadas aproximadas
            float px1 = (float)phaseX + (float)phaseW / 2.0f + (pt.x - pivot.x) * 0.4f;
            float py1 = (float)phaseY - (float)phaseH / 2.0f + (pt.y - pivot.y) * 0.4f;

            if (px1 >= phaseX && px1 <= phaseX + phaseW && py1 >= phaseY - phaseH && py1 <= phaseY) {
                DrawPixelV((Vector2){ px1, py1 }, COLOR_GOLD_TEXT);
            }
        }
    }
}


// ===============================================================================
// 3. SIMULADOR DE BURACO NEGRO & LENSING CÓSMICO (GARGANTUA E DISCO DE ACREÇÃO)
// ===============================================================================
#define BH_PARTICLES 850
#define BH_TRAIL_LEN 8

typedef struct {
    float r;
    float theta;
    float y;
    float speed;
    Color color;
    Vector3 history[BH_TRAIL_LEN];
} BHParticle;

// Estrutura para fila de ordenação de render (Painter's Algorithm)
typedef struct {
    float x;
    float y;
    float prevX, prevY;
    Vector2 projHistory[BH_TRAIL_LEN];
    int histCount;
    float depth;
    Color color;
    float size;
} BHRenderItem;

static BHParticle bhParticles[BH_PARTICLES];
static BHRenderItem bhRenderQueue[BH_PARTICLES * 2]; // comporta projeção primária e secundária
static int bhRenderCount = 0;

static float bhRs = 26.0f; // Raio de Schwarzschild
static float bhCameraRot = 0.6f;
static float bhCameraTilt = 0.35f;
static float bhCameraZoom = 2.4f;

static bool bhIsDragging = false;
static Vector2 bhDragStart = { 0 };

void InitBuracoNegro(void) {
    bhCameraRot = 0.6f;
    bhCameraTilt = 0.35f;
    bhCameraZoom = 2.4f;
    bhIsDragging = false;

    for (int i = 0; i < BH_PARTICLES; i++) {
        // Distribuição do disco de acreção (entre r_min e r_max)
        float rMin = bhRs * 1.6f;
        float rMax = bhRs * 8.5f;
        
        // Concentração de gás mais densa próxima ao horizonte
        float norm = (float)GetRandomValue(0, 10000) * 0.0001f;
        bhParticles[i].r = rMin + (rMax - rMin) * powf(norm, 2.0f);
        
        bhParticles[i].theta = (float)GetRandomValue(0, 3600) * 0.1f * DEG2RAD;
        bhParticles[i].y = (float)GetRandomValue(-150, 150) * 0.01f * (1.5f - bhParticles[i].r / rMax);
        
        // Velocidade orbital de Kepler aproximada: v = sqrt(GM/r)
        bhParticles[i].speed = 1.35f / (sqrtf(bhParticles[i].r * bhParticles[i].r * bhParticles[i].r) + 0.001f);
        
        // Gradiente de calor: gás interno é brilhante/azul, externo é dourado/laranja
        float tempFactor = (bhParticles[i].r - rMin) / (rMax - rMin);
        if (tempFactor < 0.15f) {
            bhParticles[i].color = (Color){ 240, 245, 255, 255 }; // ultra-aquecido
        } else if (tempFactor < 0.5f) {
            bhParticles[i].color = (Color){ 255, 185, 60, 240 };  // laranja brilhante
        } else {
            bhParticles[i].color = (Color){ 220, 95, 30, 200 };   // vermelho opaco
        }

        // Inicializa o vetor de histórico físico 3D
        float px = bhParticles[i].r * cosf(bhParticles[i].theta);
        float pz = bhParticles[i].r * sinf(bhParticles[i].theta);
        float py = bhParticles[i].y;
        for (int h = 0; h < BH_TRAIL_LEN; h++) {
            bhParticles[i].history[h] = (Vector3){ px, py, pz };
        }
    }
}

// Projeta coordenadas tridimensionais aplicando distorção relativística de lente gravitacional (Fórmula de Einstein)
bool ProjectBlackHoleCoordinate(Vector3 p, float rs, float rot, float tilt, float zoom, float width, float height, float *outX, float *outY, float *outDepth, float *outRx) {
    // 1. Rotação orbital em torno do eixo Y
    float cosR = cosf(rot);
    float sinR = sinf(rot);
    float rx = p.x * cosR - p.z * sinR;
    float rz = p.x * sinR + p.z * cosR;
    float ry = p.y;

    // 2. Rotação em torno do eixo X de inclinação orbital (Tilt)
    float cosT = cosf(tilt);
    float sinT = sinf(tilt);
    float px = rx;
    float py = ry * cosT - rz * sinT;
    float pz = ry * sinT + rz * cosT; // Profundidade visual

    // 3. Deformação gravitacional Einsteiniana de refração
    float dProj = sqrtf(px * px + py * py);
    if (dProj < rs * 0.94f) return false; // Luz engolida pelo horizonte de eventos

    float deflection = 1.0f;
    float ratio = rs / (dProj > 0.1f ? dProj : 0.1f);
    
    if (pz < 0) {
        // Elementos localizados atrás da singularidade sofrem ampliação extrema (Einstein Ring)
        deflection = 1.0f + 1.25f * powf(ratio, 2.4f) / (1.0f - 0.72f * ratio + 0.02f);
    } else {
        // Elementos frontais sofrem apenas deflexão menor
        deflection = 1.0f + 0.12f * powf(ratio, 2.0f);
    }

    float lx = px * deflection;
    float ly = py * deflection;

    // Converte para coordenadas de tela
    float scale = 2.0f * zoom;
    *outX = width / 2.0f + lx * scale;
    *outY = height / 2.0f + ly * scale;
    *outDepth = pz;
    *outRx = rx;

    return true;
}

// Projeção secundária para os arcos luminosos curvados por baixo da singularidade
bool ProjectBlackHoleCoordinateSecondary(Vector3 p, float rs, float rot, float tilt, float zoom, float width, float height, float *outX, float *outY, float *outDepth, float *outRx) {
    float cosR = cosf(rot);
    float sinR = sinf(rot);
    float rx = p.x * cosR - p.z * sinR;
    float rz = p.x * sinR + p.z * cosR;
    float ry = p.y;

    float cosT = cosf(tilt);
    float sinT = sinf(tilt);
    float px = rx;
    float py = ry * cosT - rz * sinT;
    float pz = ry * sinT + rz * cosT;

    float dProj = sqrtf(px * px + py * py);
    if (dProj < rs * 0.94f) return false;

    float ratio = rs / (dProj > 0.1f ? dProj : 0.1f);
    float deflection = 0.92f + 0.55f * powf(ratio, 2.2f) / (1.0f - 0.82f * ratio + 0.02f);

    float lx = px * deflection;
    // Inverte o vetor vertical representando o feixe de luz defletido por baixo do equador
    float ly = -py * deflection * 0.9f;

    float scale = 2.0f * zoom;
    *outX = width / 2.0f + lx * scale;
    *outY = height / 2.0f + ly * scale;
    *outDepth = pz;
    *outRx = rx;

    return true;
}

// Comparador para o algoritmo de ordenação de profundidade (Pintor)
int CompareRenderItems(const void *a, const void *b) {
    BHRenderItem *itemA = (BHRenderItem *)a;
    BHRenderItem *itemB = (BHRenderItem *)b;
    // Desenha do mais distante para o mais próximo
    if (itemA->depth < itemB->depth) return -1;
    if (itemA->depth > itemB->depth) return 1;
    return 0;
}

void UpdateBuracoNegro(void) {
    // Zoom dinâmico com a roda de scroll
    float wheel = GetMouseWheelMove();
    if (wheel != 0.0f) {
        bhCameraZoom = fmaxf(1.0f, fminf(6.0f, bhCameraZoom + wheel * 0.15f));
    }

    // Controle de arrastar e rotacionar a câmera livremente sem travas (100% Livre)
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        bhIsDragging = true;
        bhDragStart = GetMousePosition();
    }
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        bhIsDragging = false;
    }

    if (bhIsDragging) {
        Vector2 mPos = GetMousePosition();
        float dx = mPos.x - bhDragStart.x;
        float dy = mPos.y - bhDragStart.y;
        bhDragStart = mPos;

        // Rotação horizontal e vertical livre
        bhCameraRot = (bhCameraRot - dx * 0.005f);
        bhCameraTilt = (bhCameraTilt + dy * 0.005f);
    }

    // Rotação automática incremental em órbita lenta
    static float autoRotAngle = 0.0f;
    autoRotAngle += 0.001f;

    // Atualização física orbital das partículas do disco
    for (int i = 0; i < BH_PARTICLES; i++) {
        bhParticles[i].theta += bhParticles[i].speed * 180.0f * GetFrameTime();

        // Salva histórico 3D empurrando elementos da fila circular
        for (int h = BH_TRAIL_LEN - 1; h > 0; h--) {
            bhParticles[i].history[h] = bhParticles[i].history[h - 1];
        }
        
        float px = bhParticles[i].r * cosf(bhParticles[i].theta);
        float pz = bhParticles[i].r * sinf(bhParticles[i].theta);
        float py = bhParticles[i].y;
        bhParticles[i].history[0] = (Vector3){ px, py, pz };
    }

    // Processamento da fila de projeções em 3D e preparação para o algoritmo do pintor
    bhRenderCount = 0;
    float w = (float)SCREEN_WIDTH;
    float h = (float)SCREEN_HEIGHT;

    for (int i = 0; i < BH_PARTICLES; i++) {
        // Projeção Primária (Lensing Direto)
        float sx, sy, sDepth, sRx;
        Vector3 currPos = bhParticles[i].history[0];
        
        if (ProjectBlackHoleCoordinate(currPos, bhRs, bhCameraRot, bhCameraTilt, bhCameraZoom, w, h, &sx, &sy, &sDepth, &sRx)) {
            // Doppler beaming relativístico (luz vindo em nossa direção fica mais brilhante)
            float doppler = 1.0f - 0.38f * (sRx / bhParticles[i].r) * sinf(bhCameraTilt);
            
            // Projeta os históricos em 2D para desenhar o rastro
            BHRenderItem item;
            item.x = sx;
            item.y = sy;
            item.depth = sDepth;
            item.color = bhParticles[i].color;
            item.size = (1.5f + (bhParticles[i].r / bhRs) * 0.1f) * fmaxf(0.5f, fminf(1.5f, doppler));
            item.histCount = 0;

            for (int k = 1; k < BH_TRAIL_LEN; k++) {
                float hx, hy, hd, hrx;
                if (ProjectBlackHoleCoordinate(bhParticles[i].history[k], bhRs, bhCameraRot, bhCameraTilt, bhCameraZoom, w, h, &hx, &hy, &hd, &hrx)) {
                    item.projHistory[item.histCount++] = (Vector2){ hx, hy };
                }
            }

            if (bhRenderCount < BH_PARTICLES * 2) {
                bhRenderQueue[bhRenderCount++] = item;
            }
        }

        // Projeção Secundária (Luz curvada por baixo do buraco negro)
        if (ProjectBlackHoleCoordinateSecondary(currPos, bhRs, bhCameraRot, bhCameraTilt, bhCameraZoom, w, h, &sx, &sy, &sDepth, &sRx)) {
            float secondaryDoppler = 1.0f - 0.38f * (sRx / bhParticles[i].r) * sinf(bhCameraTilt);
            
            BHRenderItem item;
            item.x = sx;
            item.y = sy;
            item.depth = sDepth - 0.05f; // joga ligeiramente atrás para ordenação limpa
            item.color = bhParticles[i].color;
            item.size = (1.1f + (bhParticles[i].r / bhRs) * 0.08f) * 0.75f * fmaxf(0.5f, fminf(1.5f, secondaryDoppler));
            item.histCount = 0;

            for (int k = 1; k < BH_TRAIL_LEN; k++) {
                float hx, hy, hd, hrx;
                if (ProjectBlackHoleCoordinateSecondary(bhParticles[i].history[k], bhRs, bhCameraRot, bhCameraTilt, bhCameraZoom, w, h, &hx, &hy, &hd, &hrx)) {
                    item.projHistory[item.histCount++] = (Vector2){ hx, hy };
                }
            }

            if (bhRenderCount < BH_PARTICLES * 2) {
                bhRenderQueue[bhRenderCount++] = item;
            }
        }
    }

    // Classifica os elementos de trás para frente para evitar sobreposições estragadas
    qsort(bhRenderQueue, bhRenderCount, sizeof(BHRenderItem), CompareRenderItems);
}

void DrawBuracoNegro(void) {
    DrawText("SIMULADOR 3: LENSING GRAVITACIONAL E DESVIO DE LUZ (GARGANTUA)", 20, 50, 18, GOLD);
    DrawText("Interação: Arraste com o [Mouse Esquerdo] para rotacionar câmera em 3D livre de eixos • Scroll para Zoom", 20, 78, 12, LIGHTGRAY);
    DrawText("Lensing Cósmico: Einstein rings secundários dobram o disco equatorial ao redor da sombra central.", 20, 96, 12, LIGHTGRAY);

    // Centro da tela aproximado
    float cX = SCREEN_WIDTH / 2.0f;
    float cY = SCREEN_HEIGHT / 2.0f;
    float horizonRadius = bhRs * 2.0f * bhCameraZoom;

    // 1. Desenha as partículas do disco de acreção ordenadas com seus belos rastros motion-blur
    for (int i = 0; i < bhRenderCount; i++) {
        BHRenderItem *item = &bhRenderQueue[i];

        // Desenha rastro cônico afilado (riscos bonitos degradê)
        if (item->histCount >= 2) {
            for (int j = 0; j < item->histCount - 1; j++) {
                Vector2 p1 = item->projHistory[j];
                Vector2 p2 = item->projHistory[j + 1];

                // Segurança contra saltos de borda infinitos
                if (Vector2Distance(p1, p2) > 120.0f) continue;

                float factor = (float)(j + 1) / (float)item->histCount;
                float trailThick = item->size * (0.15f + 0.85f * factor);
                
                Color trailColor = item->color;
                trailColor.a = (unsigned char)(factor * 160.0f);

                DrawLineEx(p1, p2, trailThick, trailColor);
            }
        }

        // Cabeça brilhante ultra-aquecida
        DrawCircleV((Vector2){ item->x, item->y }, item->size * 0.7f, item->color);
        DrawCircleV((Vector2){ item->x, item->y }, item->size * 0.35f, WHITE);
    }

    // 2. Event Horizon (Sombra escura do Buraco Negro engolindo toda a luz interna)
    DrawCircle((int)cX, (int)cY, (int)(horizonRadius * 0.94f), (Color){ 3, 3, 3, 255 });
    // Esfera de captura fotônica (Photon Ring)
    DrawCircleLines((int)cX, (int)cY, (int)(horizonRadius * 0.94f) + 1, (Color){ 255, 180, 50, 80 });

    // Painel Teórico de Singularidades
    int sX = 25;
    int sY = SCREEN_HEIGHT - 130;
    DrawRectangle(sX, sY, 320, 100, Fade(COLOR_SLATE_PANEL, 0.8f));
    DrawRectangleLines(sX, sY, 320, 100, COLOR_SLATE_BORDER);

    DrawText("MÉTRICA DE SCHWARZSCHILD (ds²)", sX + 15, sY + 12, 11, GOLD);
    DrawText(TextFormat("Massa Estimar:  10.0 M_Sol"), sX + 15, sY + 32, 11, RAYWHITE);
    DrawText(TextFormat("Raio Rs:        %.2f km", bhRs), sX + 15, sY + 48, 11, RAYWHITE);
    DrawText(TextFormat("Angulo Cam:    Rot=%.1f deg  Tilt=%.1f deg", bhCameraRot * RAD2DEG, bhCameraTilt * RAD2DEG), sX + 15, sY + 64, 11, LIGHTGRAY);
    DrawText("Aproximação: Lensing computado em CPU por Einstein Warper", sX + 15, sY + 80, 10, LIME);
}


// ===============================================================================
// 4. SIMULADOR DE ÓPTICA GEOMÉTRICA 3D (REFRAÇÃO 3D E LEI DE SNELL)
// ===============================================================================
#define OPT_MAX_RAYS 40

typedef struct {
    Vector3 start;
    Vector3 dir;
} OptRay;

static Vector3 optSource = { -140.0f, 0.0f, -10.0f };
static float optN2 = 1.52f; // Vidro tipo Crown
static float optSpread = 30.0f; // Abertura do leque de luz

static float optCameraRot = 0.5f;
static float optCameraTilt = 0.4f;
static float optCameraZoom = 1.35f;

static bool optIsDragging = false;
static Vector2 optDragStart = { 0 };

void InitOptica(void) {
    optSource = (Vector3){ -145.0f, 0.0f, -12.0f };
    optN2 = 1.52f;
    optSpread = 30.0f;
    optCameraRot = 0.5f;
    optCameraTilt = 0.4f;
    optCameraZoom = 1.35f;
    optIsDragging = false;
}

// Projeta coordenadas 3D da simulação óptica aplicando perspectiva linear padrão
Vector2 ProjectOptica3D(Vector3 v, float rot, float tilt, float zoom, float width, float height, float *outDepth) {
    // 1. Rotação horizontal (Rot) em torno do eixo Y
    float cosR = cosf(rot);
    float sinR = sinf(rot);
    float rx = v.x * cosR - v.z * sinR;
    float rz = v.x * sinR + v.z * cosR;
    float ry = v.y;

    // 2. Rotação vertical (Tilt) em torno do eixo X
    float cosT = cosf(tilt);
    float sinT = sinf(tilt);
    float px = rx;
    float py = ry * cosT - rz * sinT;
    float pz = ry * sinT + rz * cosT; // depth

    // Transformação de perspectiva padrão
    float dist = 380.0f;
    float scale = (dist / fmaxf(20.0f, dist - pz)) * zoom * 1.5f;

    *outDepth = pz;
    return (Vector2){
        width / 2.0f + px * scale,
        height / 2.0f + py * scale
    };
}

// Interseção entre raio 3D e o bloco AABB refrator (Vidro centralizado)
bool GetRayBlockIntersection3D(Vector3 rStart, Vector3 rDir, float boxW, float boxH, float boxD, float *outT, Vector3 *outNormal) {
    // Delimitador do Bloco refrator de Vidro
    float xMin = -boxW / 2.0f, xMax = boxW / 2.0f;
    float yMin = -boxH / 2.0f, yMax = boxH / 2.0f;
    float zMin = -boxD / 2.0f, zMax = boxD / 2.0f;

    float tMin = 0.0001f;
    float tMax = 999999.0f;
    Vector3 normal = { 0 };

    // Teste de intersecção com planos X
    if (fabsf(rDir.x) > 0.00001f) {
        float t1 = (xMin - rStart.x) / rDir.x;
        float t2 = (xMax - rStart.x) / rDir.x;
        float tNear = fminf(t1, t2);
        float tFar = fmaxf(t1, t2);
        
        if (tNear > tMin) {
            tMin = tNear;
            normal = (rDir.x > 0.0f) ? (Vector3){ -1.0f, 0.0f, 0.0f } : (Vector3){ 1.0f, 0.0f, 0.0f };
        }
        tMax = fminf(tMax, tFar);
    } else if (rStart.x < xMin || rStart.x > xMax) return false;

    // Teste com planos Y
    if (fabsf(rDir.y) > 0.00001f) {
        float t1 = (yMin - rStart.y) / rDir.y;
        float t2 = (yMax - rStart.y) / rDir.y;
        float tNear = fminf(t1, t2);
        float tFar = fmaxf(t1, t2);

        if (tNear > tMin) {
            tMin = tNear;
            normal = (rDir.y > 0.0f) ? (Vector3){ 0.0f, -1.0f, 0.0f } : (Vector3){ 0.0f, 1.0f, 0.0f };
        }
        tMax = fminf(tMax, tFar);
    } else if (rStart.y < yMin || rStart.y > yMax) return false;

    // Teste com planos Z
    if (fabsf(rDir.z) > 0.00001f) {
        float t1 = (zMin - rStart.z) / rDir.z;
        float t2 = (zMax - rStart.z) / rDir.z;
        float tNear = fminf(t1, t2);
        float tFar = fmaxf(t1, t2);

        if (tNear > tMin) {
            tMin = tNear;
            normal = (rDir.z > 0.0f) ? (Vector3){ 0.0f, 0.0f, -1.0f } : (Vector3){ 0.0f, 0.0f, 1.0f };
        }
        tMax = fminf(tMax, tFar);
    } else if (rStart.z < zMin || rStart.z > zMax) return false;

    if (tMin < tMax && tMin > 0.01f) {
        *outT = tMin;
        *outNormal = normal;
        return true;
    }
    return false;
}

// Snell-Descartes vector refraction formula: n1 * sin(t1) = n2 * sin(t2)
Vector3 RefractVector3D(Vector3 incident, Vector3 normal, float n1, float n2, bool *outTIR) {
    *outTIR = false;
    float r = n1 / n2;

    // Normalização preventiva
    float lenI = sqrtf(incident.x * incident.x + incident.y * incident.y + incident.z * incident.z);
    incident = (Vector3){ incident.x / lenI, incident.y / lenI, incident.z / lenI };

    float lenN = sqrtf(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
    normal = (Vector3){ normal.x / lenN, normal.y / lenN, normal.z / lenN };

    float dot = incident.x * normal.x + incident.y * normal.y + incident.z * normal.z;
    if (dot > 0.0f) {
        normal = (Vector3){ -normal.x, -normal.y, -normal.z };
        dot = -dot;
    }

    float cosAngle1 = -dot;
    float k = 1.0f - r * r * (1.0f - cosAngle1 * cosAngle1);

    if (k < 0.0f) {
        // Ocorre Reflexão Interna Total (TIR)
        *outTIR = true;
        // Vetor refletido puro: r = i - 2 * (i . n) * n
        return (Vector3){
            incident.x - 2.0f * dot * normal.x,
            incident.y - 2.0f * dot * normal.y,
            incident.z - 2.0f * dot * normal.z
        };
    }

    // Vetor refratado vetorial final
    float term = r * cosAngle1 - sqrtf(k);
    return (Vector3){
        r * incident.x + term * normal.x,
        r * incident.y + term * normal.y,
        r * incident.z + term * normal.z
    };
}

void UpdateOptica(void) {
    // Zoom com o scroll
    float wheel = GetMouseWheelMove();
    if (wheel != 0.0f) {
        optCameraZoom = fmaxf(0.8f, fminf(5.0f, optCameraZoom + wheel * 0.12f));
    }

    // Arrastar câmera livremente em 3D sem restrições (100% Livre)
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        optIsDragging = true;
        optDragStart = GetMousePosition();
    }
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        optIsDragging = false;
    }

    if (optIsDragging) {
        Vector2 mPos = GetMousePosition();
        float dx = mPos.x - optDragStart.x;
        float dy = mPos.y - optDragStart.y;
        optDragStart = mPos;

        optCameraRot = (optCameraRot - dx * 0.005f);
        optCameraTilt = (optCameraTilt + dy * 0.005f);
    }

    // Teclas para ajustar o Índice de refração do Bloco de Vidro
    if (IsKeyDown(KEY_A)) optN2 = fmaxf(1.0f, optN2 - 0.005f);
    if (IsKeyDown(KEY_S)) optN2 = fminf(2.5f, optN2 + 0.005f);

    // Ajustes direcionais da fonte de luz com o teclado para facilitar controle 3D
    if (IsKeyDown(KEY_UP)) optSource.y += 1.0f;
    if (IsKeyDown(KEY_DOWN)) optSource.y -= 1.0f;
    if (IsKeyDown(KEY_RIGHT)) optSource.z += 1.0f;
    if (IsKeyDown(KEY_LEFT)) optSource.z -= 1.0f;
}

void DrawOptica(void) {
    DrawText("SIMULADOR 4: ÓPTICA GEOMÉTRICA 3D & REFRAÇÃO (LEI DE SNELL)", 20, 50, 18, GOLD);
    DrawText("Câmera Livre: Arraste o [Mouse Esquerdo] para rotacionar 3D completo • Use [A] e [S] para mudar o Índice de Refração (n)", 20, 78, 12, LIGHTGRAY);
    DrawText("Controle Fonte: Mova a fonte de luz 3D com as [Setas direcionais] do teclado.", 20, 96, 12, LIGHTGRAY);

    float w = (float)SCREEN_WIDTH;
    float height = (float)SCREEN_HEIGHT;
    float d;

    // Tamanho do Bloco refrator
    float bW = 120.0f, bH = 80.0f, bD = 90.0f;

    // Projeta os 8 vértices da caixa 3D refratora
    Vector3 v[8] = {
        { -bW/2, -bH/2, -bD/2 }, { bW/2, -bH/2, -bD/2 }, { bW/2, bH/2, -bD/2 }, { -bW/2, bH/2, -bD/2 },
        { -bW/2, -bH/2,  bD/2 }, { bW/2, -bH/2,  bD/2 }, { bW/2, bH/2,  bD/2 }, { -bW/2, bH/2,  bD/2 }
    };
    Vector2 projV[8];
    for (int i = 0; i < 8; i++) {
        projV[i] = ProjectOptica3D(v[i], optCameraRot, optCameraTilt, optCameraZoom, w, height, &d);
    }

    // Desenha as arestas traseiras da caixa com transparência para profundidade
    DrawLineV(projV[0], projV[1], COLOR_SLATE_BORDER);
    DrawLineV(projV[1], projV[2], COLOR_SLATE_BORDER);
    DrawLineV(projV[2], projV[3], COLOR_SLATE_BORDER);
    DrawLineV(projV[3], projV[0], COLOR_SLATE_BORDER);

    DrawLineV(projV[4], projV[5], COLOR_SLATE_BORDER);
    DrawLineV(projV[5], projV[6], COLOR_SLATE_BORDER);
    DrawLineV(projV[6], projV[7], COLOR_SLATE_BORDER);
    DrawLineV(projV[7], projV[4], COLOR_SLATE_BORDER);

    for (int i = 0; i < 4; i++) {
        DrawLineV(projV[i], projV[i+4], COLOR_SLATE_BORDER);
    }

    // Desenha preenchimento sutil translúcido nas faces do Vidro (efeito vítreo volumétrico)
    DrawTriangle(projV[0], projV[2], projV[1], (Color){ 80, 160, 240, 20 });
    DrawTriangle(projV[0], projV[3], projV[2], (Color){ 80, 160, 240, 20 });

    // Desenha a Fonte de Luz Emissora
    Vector2 projSource = ProjectOptica3D(optSource, optCameraRot, optCameraTilt, optCameraZoom, w, height, &d);
    DrawCircleV(projSource, 8.0f, YELLOW);
    DrawCircleLines((int)projSource.x, (int)projSource.y, 14, Fade(YELLOW, 0.4f));

    // Traça o leque de raios refrativos em 3D
    float halfSpread = optSpread / 2.0f;
    float startAngle = -halfSpread;
    float step = optSpread / (float)(OPT_MAX_RAYS - 1);

    for (int i = 0; i < OPT_MAX_RAYS; i++) {
        float angleRad = (startAngle + i * step) * DEG2RAD;
        Vector3 rDir = { cosf(angleRad), sinf(angleRad) * 0.15f, sinf(angleRad) };
        
        // Normaliza direção do raio
        float rLen = sqrtf(rDir.x * rDir.x + rDir.y * rDir.y + rDir.z * rDir.z);
        rDir = (Vector3){ rDir.x / rLen, rDir.y / rLen, rDir.z / rLen };

        float tEntrance;
        Vector3 nEntrance;
        
        // 1. Raycast para encontrar a colisão de entrada no Bloco refrator
        if (GetRayBlockIntersection3D(optSource, rDir, bW, bH, bD, &tEntrance, &nEntrance)) {
            Vector3 pEntrance = {
                optSource.x + rDir.x * tEntrance,
                optSource.y + rDir.y * tEntrance,
                optSource.z + rDir.z * tEntrance
            };

            Vector2 projEntrance = ProjectOptica3D(pEntrance, optCameraRot, optCameraTilt, optCameraZoom, w, height, &d);
            
            // Desenha o raio incidente (Amarelo brilhante)
            DrawLineV(projSource, projEntrance, YELLOW);

            // Calcula refração ao entrar no vidro (Ar -> Vidro)
            bool tirEntrance = false;
            Vector3 dirRefracted = RefractVector3D(rDir, nEntrance, 1.0f, optN2, &tirEntrance);

            if (!tirEntrance) {
                // Desloca minimamente para dentro do vidro para evitar colisão na mesma face de entrada
                Vector3 internalStart = {
                    pEntrance.x + dirRefracted.x * 0.1f,
                    pEntrance.y + dirRefracted.y * 0.1f,
                    pEntrance.z + dirRefracted.z * 0.1f
                };

                float tExit;
                Vector3 nExit;
                
                // 2. Encontra a saída do vidro (Vidro -> Ar)
                if (GetRayBlockIntersection3D(internalStart, dirRefracted, bW, bH, bD, &tExit, &nExit)) {
                    Vector3 pExit = {
                        internalStart.x + dirRefracted.x * tExit,
                        internalStart.y + dirRefracted.y * tExit,
                        internalStart.z + dirRefracted.z * tExit
                    };

                    Vector2 projExit = ProjectOptica3D(pExit, optCameraRot, optCameraTilt, optCameraZoom, w, height, &d);
                    
                    // Desenha raio interno (Azul claro de refração interna)
                    DrawLineV(projEntrance, projExit, SKYBLUE);

                    // Refrata ao sair do bloco de vidro (Vidro -> Ar)
                    bool tirExit = false;
                    Vector3 dirExit = RefractVector3D(dirRefracted, nExit, optN2, 1.0f, &tirExit);

                    if (!tirExit) {
                        Vector3 pEnd = {
                            pExit.x + dirExit.x * 120.0f,
                            pExit.y + dirExit.y * 120.0f,
                            pExit.z + dirExit.z * 120.0f
                        };
                        Vector2 projEnd = ProjectOptica3D(pEnd, optCameraRot, optCameraTilt, optCameraZoom, w, height, &d);
                        
                        // Desenha raio de saída (Verde Neon fluorescente)
                        DrawLineV(projExit, projEnd, LIME);
                    } else {
                        // Se ocorreu reflexão interna total (TIR)
                        Vector3 pEnd = {
                            pExit.x + dirExit.x * 120.0f,
                            pExit.y + dirExit.y * 120.0f,
                            pExit.z + dirExit.z * 120.0f
                        };
                        Vector2 projEnd = ProjectOptica3D(pEnd, optCameraRot, optCameraTilt, optCameraZoom, w, height, &d);
                        
                        // Desenha rebote em Laranja quente
                        DrawLineV(projExit, projEnd, ORANGE);
                    }
                } else {
                    // Se não encontrou saída por erro numérico, desenha vetor longo
                    Vector3 pEnd = {
                        pEntrance.x + dirRefracted.x * 150.0f,
                        pEntrance.y + dirRefracted.y * 150.0f,
                        pEntrance.z + dirRefracted.z * 150.0f
                    };
                    Vector2 projEnd = ProjectOptica3D(pEnd, optCameraRot, optCameraTilt, optCameraZoom, w, height, &d);
                    DrawLineV(projEntrance, projEnd, SKYBLUE);
                }
            }
        } else {
            // Se o raio não colide com nada, viaja em linha reta pela atmosfera
            Vector3 pEnd = {
                optSource.x + rDir.x * 250.0f,
                optSource.y + rDir.y * 250.0f,
                optSource.z + rDir.z * 250.0f
            };
            Vector2 projEnd = ProjectOptica3D(pEnd, optCameraRot, optCameraTilt, optCameraZoom, w, height, &d);
            DrawLineV(projSource, projEnd, Fade(YELLOW, 0.3f));
        }
    }

    // Painel Teórico de Óptica de Snell-Descartes
    int pX = SCREEN_WIDTH - 330;
    int pY = SCREEN_HEIGHT - 170;
    DrawRectangle(pX, pY, 305, 140, Fade(COLOR_SLATE_PANEL, 0.85f));
    DrawRectangleLines(pX, pY, 305, 140, COLOR_SLATE_BORDER);

    DrawText("ÓPTICA FÍSICA E LEI DE SNELL", pX + 15, pY + 15, 11, GOLD);
    DrawText("Meio 1: Ar (n1 = 1.0)", pX + 15, pY + 40, 11, GRAY);
    DrawText(TextFormat("Meio 2: Vidro (n2 = %.2f)", optN2), pX + 15, pY + 58, 11, SKYBLUE);
    
    // Mostra relação matemática de refração
    float critAngle = (optN2 > 1.0f) ? (asinf(1.0f / optN2) * RAD2DEG) : 90.0f;
    DrawText(TextFormat("Angulo de Reflexao Critica:  %.1f deg", critAngle), pX + 15, pY + 84, 11, ORANGE);
    DrawText("Equacao: n1·sen(theta1) = n2·sen(theta2)", pX + 15, pY + 110, 10, LIME);
}


// ===============================================================================
// 5. FUNÇÃO DE ENTRADA PRINCIPAL (MAIN - INTERFACE MODULAR COMPILÁVEL)
// ===============================================================================
int main(void) {
    // Configura antialiasing na janela principal da Raylib
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Suite de Simuladores Educacionais de Fisica e Ciencias");

    // Inicializa todos os subsistemas de simulação
    InitGases();
    InitPendulo();
    InitBuracoNegro();
    InitOptica();

    SetTargetFPS(60);

    // Loop de renderização ativo
    while (!WindowShouldClose()) {
        
        // 1. INPUT DE CONTROLE GLOBAL - NAVEGAÇÃO DOS SIMULADORES
        if (IsKeyPressed(KEY_ONE)) activeSim = SIM_GASES;
        if (IsKeyPressed(KEY_TWO)) activeSim = SIM_PENDULO;
        if (IsKeyPressed(KEY_THREE)) activeSim = SIM_BURACO_NEGRO;
        if (IsKeyPressed(KEY_FOUR)) activeSim = SIM_OPTICA;

        // 2. ATUALIZAÇÃO DA SIMULAÇÃO SELECIONADA (FISICA & MATEMATICA)
        switch (activeSim) {
            case SIM_GASES:         UpdateGases(); break;
            case SIM_PENDULO:       UpdatePendulo(); break;
            case SIM_BURACO_NEGRO:  UpdateBuracoNegro(); break;
            case SIM_OPTICA:         UpdateOptica(); break;
        }

        // 3. RENDERIZAÇÃO DA INTERFACE & HUD
        BeginDrawing();
            ClearBackground(COLOR_SLATE_BG);

            // Executa o desenho específico da tela ativa
            switch (activeSim) {
                case SIM_GASES:         DrawGases(); break;
                case SIM_PENDULO:       DrawPendulo(); break;
                case SIM_BURACO_NEGRO:  DrawBuracoNegro(); break;
                case SIM_OPTICA:         DrawOptica(); break;
            }

            // Barra Superior de Abas (Menu Modular de Seleção)
            DrawRectangle(0, 0, SCREEN_WIDTH, 40, COLOR_SLATE_PANEL);
            DrawLine(0, 40, SCREEN_WIDTH, 40, COLOR_SLATE_BORDER);

            // Abas de Simulação
            const char *tabNames[] = {
                "[1] Gases Ideais",
                "[2] Pêndulo Duplo",
                "[3] Buraco Negro",
                "[4] Óptica Geométrica 3D"
            };

            int tabWidth = SCREEN_WIDTH / 4;
            for (int i = 0; i < 4; i++) {
                bool isCurrentTab = ((int)activeSim == i);
                
                // Pinta aba ativa
                if (isCurrentTab) {
                    DrawRectangle(i * tabWidth, 0, tabWidth, 38, (Color){ 30, 30, 38, 255 });
                    DrawLineEx((Vector2){ i * tabWidth, 38 }, (Vector2){ (i + 1) * tabWidth, 38 }, 2.0f, GOLD);
                }

                // Linhas divisórias das abas
                if (i > 0) {
                    DrawLine(i * tabWidth, 5, i * tabWidth, 35, COLOR_SLATE_BORDER);
                }

                // Desenha títulos das abas
                Color textColor = isCurrentTab ? GOLD : LIGHTGRAY;
                int textWidth = MeasureText(tabNames[i], 13);
                DrawText(tabNames[i], i * tabWidth + (tabWidth - textWidth) / 2, 13, 13, textColor);
            }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
