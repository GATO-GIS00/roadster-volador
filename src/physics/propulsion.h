// Propulsión de gas frío: depósitos COPV de nitrógeno y 10 toberas.
// Coordenadas locales del coche: +X adelante, +Y arriba, +Z a la derecha,
// medidas desde el centro de masas.
#pragma once
#include "physics/rigidbody.h"

constexpr float G0 = 9.81f;                 // gravedad estándar para el Isp (m/s²)
constexpr float ISP = 65.0f;                // impulso específico del N2 frío (s)
constexpr float VE = ISP * G0;              // velocidad de escape efectiva ≈ 637,7 m/s
constexpr float GAS_MAX = 250.0f;           // kg de nitrógeno con los COPV llenos
constexpr float PRESION_MAX = 690.0f;       // bar con los COPV llenos
constexpr float RECARGA_COMPRESOR = 5.0f;   // kg/s, solo con las 4 ruedas en el suelo

constexpr float EMPUJE_PRINCIPAL = 20000.0f;  // N por tobera principal
constexpr float EMPUJE_ACTITUD = 2000.0f;     // N por tobera de actitud

// Índices de las toberas de actitud (las 4 primeras son las principales).
enum ToberaActitud {
    T_DELANTE_ARRIBA = 4,   // morro, empuja hacia +Y   -> morro arriba
    T_DETRAS_ARRIBA,        // cola, empuja hacia +Y    -> morro abajo
    T_IZQUIERDA_ARRIBA,     // lado izq., empuja +Y     -> alabeo a la derecha
    T_DERECHA_ARRIBA,       // lado der., empuja +Y     -> alabeo a la izquierda
    T_DELANTE_DERECHA,      // morro, empuja hacia +Z   -> guiñada a la derecha
    T_DELANTE_IZQUIERDA,    // morro, empuja hacia -Z   -> guiñada a la izquierda
    NUM_TOBERAS
};

struct Tobera {
    Vec3 posicion;            // dónde está, en ejes del coche
    Vec3 direccion;           // hacia dónde EMPUJA al coche (el chorro sale al revés)
    float empujeMax = 0;      // N
    bool activa = false;      // ¿abierta en este paso?
    float empujeActual = 0;   // N que está dando ahora
};

struct Propulsion {
    Tobera toberas[NUM_TOBERAS];
    float gas = GAS_MAX;      // kg de nitrógeno que queda
};

// Qué toberas pide abrir el piloto (o, más adelante, el PID).
struct MandosPropulsion {
    bool principales = false;
    int cabeceo = 0;   // +1 morro arriba, -1 morro abajo
    int guinada = 0;   // +1 a la izquierda, -1 a la derecha
    int alabeo = 0;    // +1 a la derecha, -1 a la izquierda
};

Propulsion crearPropulsion();

// Abre o cierra cada tobera según los mandos.
void activarToberas(Propulsion& p, const MandosPropulsion& m);

// Caudal de gas que gasta una tobera que da "empuje" newtons: ṁ = F / v_e.
float caudalMasico(float empuje);

// Empuje de una tobera: F = ṁ · v_e (+ término de presión, que vale 0).
float calcularEmpuje(const Tobera& t, float gas);

// Calcula el empuje de cada tobera y lo aplica en su punto del coche.
void aplicarPropulsion(Propulsion& p, RigidBody& coche);

// Resta del depósito el gas de las toberas activas (sin bajar de 0).
void gastarGas(Propulsion& p, float dt);

// El compresor eléctrico rellena los COPV si las 4 ruedas tocan el suelo.
void recargarCOPV(Propulsion& p, bool cuatroRuedasEnSuelo, float dt);

// Masa total: coche vacío + gas que queda.
float masaTotal(const Propulsion& p);

// Datos para el HUD.
float presionCOPV(const Propulsion& p);         // bar
float empujeTotal(const Propulsion& p);         // N
float segundosRestantes(const Propulsion& p);   // s con las 4 principales a tope
float deltaVRestante(const Propulsion& p);      // m/s (Tsiolkovski)
