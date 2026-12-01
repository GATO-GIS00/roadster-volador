// Partículas de los chorros de gas frío (solo visual, no afecta a la física).
#pragma once
#include <vector>
#include "physics/propulsion.h"

struct Particula {
    Vec3 posicion;
    Vec3 velocidad;
    float vida = 0;      // segundos que le quedan
    float vidaTotal = 0;
    float tamano = 0;
};

struct Chorros {
    std::vector<Particula> particulas;
};

// Crea partículas en las toberas activas y mueve las que ya existen.
void actualizarChorros(Chorros& ch, const Propulsion& p, const RigidBody& coche, float dt);

// Dibuja las partículas (llamar dentro de BeginMode3D).
void dibujarChorros(const Chorros& ch);
