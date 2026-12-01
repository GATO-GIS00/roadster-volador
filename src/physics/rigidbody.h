// Cuerpo rígido 3D: el chasis del Roadster.
// Ejes locales del coche: +X adelante, +Y arriba, +Z a la derecha.
#pragma once
#include "physics/math3d.h"

constexpr float GRAVEDAD = 9.81f;          // m/s²
constexpr float MASA_COCHE = 2350.0f;      // kg, coche vacío (sin gas en los COPV)
constexpr Vec3 TAMANO_COCHE = {4.3f, 1.25f, 2.0f};  // largo, alto, ancho (m)

struct RigidBody {
    float masa = MASA_COCHE;
    Mat3 inerciaLocal;       // tensor de inercia en ejes del coche
    Mat3 inerciaLocalInv;    // su inversa (diagonal, así que es trivial)

    Vec3 posicion;           // centro de masas en el mundo (m)
    Vec3 velocidad;          // m/s
    Quat orientacion;        // local -> mundo
    Vec3 velAngular;         // rad/s, en ejes del mundo

    Vec3 fuerzaAcum;         // suma de fuerzas de este paso (N)
    Vec3 parAcum;            // suma de pares de este paso (N·m)
};

// Tensor de inercia de una caja maciza de tamaño (largo, alto, ancho).
Mat3 inerciaCaja(float masa, Vec3 tamano);

// Crea el chasis en reposo en una posición.
RigidBody crearCuerpo(float masa, Vec3 tamano, Vec3 posicion);

// Par que produce una fuerza aplicada en un punto: r × F.
Vec3 calcularPar(Vec3 centro, Vec3 punto, Vec3 fuerza);

// Fuerza en el centro de masas (sin par), p. ej. la gravedad.
void aplicarFuerza(RigidBody& c, Vec3 fuerza);

// Fuerza en un punto del mundo: empuja y además hace girar.
void aplicarFuerzaEnPunto(RigidBody& c, Vec3 fuerza, Vec3 punto);

// Cambia la masa (p. ej. al gastar gas). La inercia se escala en la misma
// proporción: suponemos que el gas está repartido como el resto del coche.
void cambiarMasa(RigidBody& c, float masaNueva);

// Avanza el cuerpo dt segundos (Euler semi-implícito) y vacía los acumuladores.
void integrar(RigidBody& c, float dt);

// Utilidades de consulta.
Mat3 inerciaInvMundo(const RigidBody& c);
Vec3 velocidadEnPunto(const RigidBody& c, Vec3 punto);
Vec3 puntoAMundo(const RigidBody& c, Vec3 puntoLocal);
Vec3 direccionAMundo(const RigidBody& c, Vec3 dirLocal);
