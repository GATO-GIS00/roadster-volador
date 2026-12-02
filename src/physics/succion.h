// Succión con ventiladores bajo el suelo (como la patente de Tesla).
// 4 ventiladores vacían UNA cámara bajo todo el suelo del coche (sellada con
// faldones). La depresión ΔP es la misma en todo el suelo, así que la fuerza
// F = ΔP · A actúa en el centro del suelo y no hace volcar el coche.
// Tira hacia la superficie que el coche tiene DEBAJO (su propio "abajo", no el
// de la gravedad): por eso sirve también en paredes y techos.
#pragma once
#include "physics/rigidbody.h"
#include "world.h"

constexpr float DELTA_P = 11500.0f;              // Pa = 11,5 kPa de depresión
constexpr float AREA_SUELO = 4.0f;               // m² de suelo del coche
constexpr float FUERZA_SUCCION = DELTA_P * AREA_SUELO;  // 46.000 N = 46 kN
constexpr float HUECO_PLENO = 0.15f;             // m: hasta aquí, fuerza completa
constexpr float HUECO_MAX = 0.50f;               // m: desde aquí, fuerza 0
constexpr float TIEMPO_RAMPA = 0.5f;             // s que tardan en arrancar/parar
constexpr int NUM_VENTILADORES = 4;

struct Ventilador {
    Vec3 posicion;           // en el suelo del coche, ejes locales
    float hueco = HUECO_MAX; // m entre el suelo del coche y la superficie, aquí
};

struct Succion {
    Ventilador v[NUM_VENTILADORES];
    bool encendida = false;
    bool bug = false;        // "modo bug": signo invertido, empuja en vez de tirar
    float giro = 0;          // 0 parados .. 1 a tope (rampa de arranque/parada)
    float huecoMedio = HUECO_MAX;  // m, el que "ve" la cámara de succión
    float fuerza = 0;        // N que hace ahora (negativa si empuja)
};

Succion crearSuccion();

// Rampa: los ventiladores aceleran o frenan en TIEMPO_RAMPA segundos.
void actualizarGiro(Succion& s, float dt);

// 1 pegado a la superficie, 0 lejos de ella (bajada lineal entre 0,15 y 0,5 m).
float factorHueco(float hueco);

// Mide el hueco, calcula F = ΔP · A y la aplica en el centro del suelo.
void aplicarSuccion(Succion& s, RigidBody& coche, const Mundo& mundo);

// Datos para el HUD.
float presionEfectiva(const Succion& s);      // Pa: F / A
// Cuántos "g" aprietan el coche contra la superficie: (succión + componente
// de su peso hacia la superficie) / peso. 0 si no toca nada.
float agarreG(const Succion& s, const RigidBody& coche, bool tocaSuperficie);
