#include "physics/contacts.h"
#include <algorithm>

constexpr float RIGIDEZ_CHOQUE = 200000.0f;    // N/m
constexpr float AMORTIGUACION_CHOQUE = 20000.0f;  // N·s/m
constexpr float ROCE_CARROCERIA = 0.6f;

// Caja de colisión: no llega tan abajo como las ruedas (los bajos quedan a -0,4 m).
constexpr Vec3 CAJA_CENTRO = {0.0f, 0.15f, 0.0f};
constexpr Vec3 CAJA_SEMI = {2.15f, 0.55f, 0.95f};

static Vec3 esquinaLocal(int i) {
    return {CAJA_CENTRO.x + (i & 1 ? CAJA_SEMI.x : -CAJA_SEMI.x),
            CAJA_CENTRO.y + (i & 2 ? CAJA_SEMI.y : -CAJA_SEMI.y),
            CAJA_CENTRO.z + (i & 4 ? CAJA_SEMI.z : -CAJA_SEMI.z)};
}

// Rozamiento que se opone al deslizamiento, sin invertirlo en un paso.
static Vec3 roce(Vec3 vTangente, float normal, float masaPunto, float dt) {
    float v = length(vTangente);
    if (v < 1e-4f) return {};
    float f = std::min(ROCE_CARROCERIA * normal, v * masaPunto / dt);
    return vTangente * (-f / v);
}

static void empujarEsquina(RigidBody& c, Vec3 p, Vec3 n, float prof, float dt) {
    Vec3 v = velocidadEnPunto(c, p);
    float vn = dot(v, n);
    float normal = std::max(0.0f, RIGIDEZ_CHOQUE * prof - AMORTIGUACION_CHOQUE * vn);
    Vec3 tangente = v - n * vn;
    aplicarFuerzaEnPunto(c, n * normal + roce(tangente, normal, c.masa / 8.0f, dt), p);
}

void resolverContactosCarroceria(RigidBody& c, const Mundo& m, float dt) {
    for (int i = 0; i < 8; i++) {
        Vec3 p = puntoAMundo(c, esquinaLocal(i));
        Vec3 n; float prof;
        if (penetracionPunto(m, p, n, prof)) empujarEsquina(c, p, n, prof, dt);
    }
}
