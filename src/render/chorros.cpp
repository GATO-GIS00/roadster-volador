#include "render/chorros.h"
#include <algorithm>
#include "raylib.h"

constexpr float VIDA_PARTICULA = 0.25f;     // s
constexpr int PARTICULAS_POR_FRAME = 6;     // por tobera activa

static float azar(float a, float b) {
    return a + (b - a) * GetRandomValue(0, 10000) / 10000.0f;
}

// Cuanto más empuje, más rápido sale el chorro y, por tanto, más largo se ve.
static float velocidadChorro(float empuje) {
    return 4.0f + 25.0f * empuje / EMPUJE_PRINCIPAL;
}

static void emitir(Chorros& ch, const Tobera& t, const RigidBody& c) {
    Vec3 salida = -direccionAMundo(c, t.direccion);  // el gas sale al revés del empuje
    Vec3 origen = puntoAMundo(c, t.posicion);
    float v = velocidadChorro(t.empujeActual);
    float abertura = 0.12f * v;                      // el cono se abre un poco
    for (int i = 0; i < PARTICULAS_POR_FRAME; i++) {
        Vec3 ruido{azar(-1, 1), azar(-1, 1), azar(-1, 1)};
        Particula p;
        p.posicion = origen;
        p.velocidad = c.velocidad + salida * v * azar(0.8f, 1.0f) + ruido * abertura;
        p.vidaTotal = p.vida = VIDA_PARTICULA * azar(0.7f, 1.0f);
        p.tamano = t.empujeMax >= EMPUJE_PRINCIPAL ? 0.16f : 0.08f;
        ch.particulas.push_back(p);
    }
}

static void moverParticulas(Chorros& ch, float dt) {
    for (Particula& p : ch.particulas) {
        p.posicion += p.velocidad * dt;
        p.vida -= dt;
    }
    auto muertas = [](const Particula& p) { return p.vida <= 0; };
    ch.particulas.erase(std::remove_if(ch.particulas.begin(), ch.particulas.end(), muertas),
                        ch.particulas.end());
}

void actualizarChorros(Chorros& ch, const Propulsion& p, const RigidBody& c, float dt) {
    for (const Tobera& t : p.toberas)
        if (t.empujeActual > 0) emitir(ch, t, c);
    moverParticulas(ch, dt);
}

void dibujarChorros(const Chorros& ch) {
    for (const Particula& p : ch.particulas) {
        float f = p.vida / p.vidaTotal;            // 1 recién nacida, 0 a punto de morir
        float lado = p.tamano * (2.0f - f);        // se expande al alejarse
        Color col = ColorAlpha({220, 235, 255, 255}, 0.75f * f);
        DrawCube({p.posicion.x, p.posicion.y, p.posicion.z}, lado, lado, lado, col);
    }
}
