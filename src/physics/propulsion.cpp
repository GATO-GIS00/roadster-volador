#include "physics/propulsion.h"
#include <algorithm>
#include <cmath>

// --------------------------------(GATO GIS00)-------------------------------- montaje

// 4 principales en la trasera, a la altura del centro de masas y simétricas
// en Z: empujan hacia delante sin generar par.
static void montarPrincipales(Propulsion& p) {
    const float zs[4] = {-0.75f, -0.35f, 0.35f, 0.75f};
    for (int i = 0; i < 4; i++)
        p.toberas[i] = {{-2.15f, 0.0f, zs[i]}, {1, 0, 0}, EMPUJE_PRINCIPAL};
}

// 6 de actitud, lejos del centro de masas para que el brazo (y el par) sea grande.
static void montarActitud(Propulsion& p) {
    p.toberas[T_DELANTE_ARRIBA]    = {{ 2.0f, 0, 0},     {0, 1, 0},  EMPUJE_ACTITUD};
    p.toberas[T_DETRAS_ARRIBA]     = {{-2.0f, 0, 0},     {0, 1, 0},  EMPUJE_ACTITUD};
    p.toberas[T_IZQUIERDA_ARRIBA]  = {{ 0, 0, -0.95f},   {0, 1, 0},  EMPUJE_ACTITUD};
    p.toberas[T_DERECHA_ARRIBA]    = {{ 0, 0,  0.95f},   {0, 1, 0},  EMPUJE_ACTITUD};
    p.toberas[T_DELANTE_DERECHA]   = {{ 2.0f, 0, 0},     {0, 0, 1},  EMPUJE_ACTITUD};
    p.toberas[T_DELANTE_IZQUIERDA] = {{ 2.0f, 0, 0},     {0, 0, -1}, EMPUJE_ACTITUD};
}

Propulsion crearPropulsion() {
    Propulsion p;
    montarPrincipales(p);
    montarActitud(p);
    return p;
}

// Cada eje usa una tobera por sentido.
void activarToberas(Propulsion& p, const MandosPropulsion& m) {
    for (int i = 0; i < 4; i++) p.toberas[i].activa = m.principales;
    p.toberas[T_DELANTE_ARRIBA].activa    = m.cabeceo > 0;
    p.toberas[T_DETRAS_ARRIBA].activa     = m.cabeceo < 0;
    p.toberas[T_IZQUIERDA_ARRIBA].activa  = m.alabeo > 0;
    p.toberas[T_DERECHA_ARRIBA].activa    = m.alabeo < 0;
    p.toberas[T_DELANTE_IZQUIERDA].activa = m.guinada > 0;
    p.toberas[T_DELANTE_DERECHA].activa   = m.guinada < 0;
}

// --------------------------------(GATO GIS00)-------------------------------- empuje

float caudalMasico(float empuje) {
    return empuje / VE;
}

float calcularEmpuje(const Tobera& t, float gas) {
    if (!t.activa || gas <= 0) return 0;      // cerrada o sin gas: nada

    float mPunto = caudalMasico(t.empujeMax); // kg/s que deja pasar la válvula abierta
    float empujeMomento = mPunto * VE;        // F = ṁ · v_e

    // Término de presión: (P_e - P_a) · A_e. Lo dejamos a 0 porque el Isp de
    // 65 s ya es el EFECTIVO (medido): incluye el efecto de la presión en la
    // salida de la tobera. Sumarlo otra vez lo contaría dos veces.
    float empujePresion = 0.0f;

    return empujeMomento + empujePresion;
}

void aplicarPropulsion(Propulsion& p, RigidBody& c) {
    for (Tobera& t : p.toberas) {
        t.empujeActual = calcularEmpuje(t, p.gas);
        if (t.empujeActual <= 0) continue;
        Vec3 fuerza = direccionAMundo(c, t.direccion) * t.empujeActual;
        aplicarFuerzaEnPunto(c, fuerza, puntoAMundo(c, t.posicion));  // descentrada -> par
    }
}

// --------------------------------(GATO GIS00)-------------------------------- gas

void gastarGas(Propulsion& p, float dt) {
    for (const Tobera& t : p.toberas)
        p.gas -= caudalMasico(t.empujeActual) * dt;
    p.gas = std::max(0.0f, p.gas);
}

void recargarCOPV(Propulsion& p, bool cuatroRuedasEnSuelo, float dt) {
    if (!cuatroRuedasEnSuelo) return;
    p.gas = std::min(GAS_MAX, p.gas + RECARGA_COMPRESOR * dt);
}

float masaTotal(const Propulsion& p) {
    return MASA_COCHE + p.gas;
}

// --------------------------------(GATO GIS00)-------------------------------- HUD

// Gas ideal a temperatura constante: P proporcional a la masa que queda.
float presionCOPV(const Propulsion& p) {
    return PRESION_MAX * p.gas / GAS_MAX;
}

float empujeTotal(const Propulsion& p) {
    float total = 0;
    for (const Tobera& t : p.toberas) total += t.empujeActual;
    return total;
}

float segundosRestantes(const Propulsion& p) {
    float caudalPrincipales = 4 * caudalMasico(EMPUJE_PRINCIPAL);  // ≈ 125,5 kg/s
    return p.gas / caudalPrincipales;
}

// Tsiolkovski: Δv = Isp · g0 · ln(m0 / mf)
float deltaVRestante(const Propulsion& p) {
    float m0 = masaTotal(p);   // ahora: coche + gas que queda
    float mf = MASA_COCHE;     // al final: coche con los COPV vacíos
    return ISP * G0 * std::log(m0 / mf);
}
