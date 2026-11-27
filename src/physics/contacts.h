// Choques de la carrocería con el escenario (por ejemplo, contra el camión
// o al volcar). Se comprueban las 8 esquinas de la caja del coche y se
// empujan hacia fuera con un muelle muy rígido (método de penalización).
#pragma once
#include "physics/rigidbody.h"
#include "world.h"

void resolverContactosCarroceria(RigidBody& coche, const Mundo& mundo, float dt);
