// Las 4 ruedas: suspensión (muelle + amortiguador) y agarre del neumático.
// El agarre total de cada rueda está limitado a μ·N con μ = 1 (máximo 1 g).
#pragma once
#include "physics/rigidbody.h"
#include "world.h"

constexpr float RADIO_RUEDA = 0.44f;        // m (igual que el modelo GLB)
constexpr float SUSPENSION_REPOSO = 0.30f;  // longitud libre del muelle (m)
constexpr float RIGIDEZ_MUELLE = 57600.0f;  // N/m  -> se hunde ~10 cm en reposo
constexpr float AMORTIGUACION = 4500.0f;    // N·s/m
constexpr float AGARRE_MAX = 1.0f;          // coeficiente μ: 1 g
constexpr float TOPE_COMPRESION = 0.15f;    // m: aquí empieza el tope de suspensión
constexpr float TOPE_RIGIDEZ = 500000.0f;   // N/m del tope (con 3 g se hunde ~2 cm más)

struct Rueda {
    Vec3 anclaje;            // punto de la suspensión en ejes del coche
    bool delantera = false;
    bool enContacto = false;
    float compresion = 0;    // cuánto está hundido el muelle (m)
    float fuerzaNormal = 0;  // N que empuja el suelo
    Impacto contacto;
};

struct EntradaConduccion {
    float acelerador = 0;  // -1 (marcha atrás) .. 1
    float freno = 0;       //  0 .. 1
    float direccion = 0;   // -1 (derecha) .. 1 (izquierda)
};

struct Ruedas {
    Rueda r[4];
    float anguloDireccion = 0;  // rad, ruedas delanteras
};

Ruedas crearRuedas();

// true si las 4 ruedas tocan algo (suelo, rampa...).
bool cuatroRuedasEnSuelo(const Ruedas& ruedas);

// true si al menos una rueda toca algo (suelo, pared o techo).
bool algunaRuedaEnContacto(const Ruedas& ruedas);

// Aplica al chasis las fuerzas de suspensión y neumáticos de este paso.
void actualizarRuedas(Ruedas& ruedas, RigidBody& coche, const Mundo& mundo,
                      const EntradaConduccion& entrada, float dt);
