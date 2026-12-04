// El escenario: suelo, rampa, túnel y camión, todo hecho con cajas.
#pragma once
#include <vector>
#include "physics/math3d.h"

struct Color3 {
    unsigned char r, g, b;
};

// Caja orientada: centro, semiejes (mitad del tamaño) y rotación.
struct Caja {
    Vec3 centro;
    Vec3 semi;
    Quat rot;
    Color3 color;
};

struct Impacto {
    float distancia = 0;
    Vec3 punto;
    Vec3 normal;
};

struct Mundo {
    std::vector<Caja> cajas;
};

Mundo crearMundo();

// Comienzo de la recta del medio looping, a ras de suelo (la recta va hacia +X).
Vec3 inicioLooping();

// Rayo contra todas las cajas: devuelve el impacto más cercano dentro de maxDist.
bool lanzarRayo(const Mundo& m, Vec3 origen, Vec3 dir, float maxDist, Impacto& out);

// Si el punto está dentro de alguna caja, da la normal de salida y la profundidad.
bool penetracionPunto(const Mundo& m, Vec3 p, Vec3& normal, float& profundidad);

// Dibujo con raylib (llamar dentro de BeginMode3D).
void dibujarMundo(const Mundo& m);
