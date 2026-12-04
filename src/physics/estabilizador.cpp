#include "physics/estabilizador.h"
#include <algorithm>
#include <cmath>

constexpr float INTEGRAL_MAX = 0.5f;                   // rad·s (anti-windup)
constexpr float VELOCIDAD_LANZAMIENTO = 22.0f;         // m/s hacia arriba (~25 m de altura, ~4,5 s en el aire)
constexpr Vec3 IMPULSO_GIRO = {1800.0f, 7000.0f, 2600.0f};  // N·m·s en ejes del coche (alabeo, guiñada, cabeceo)

static PID crearPID(float kp, float ki, float kd) {
    PID p;
    p.Kp = kp;
    p.Ki = ki;
    p.Kd = kd;
    p.integralMax = INTEGRAL_MAX;
    p.salidaMax = 1.0f;   // 1 = válvula abierta todo el tiempo
    return p;
}

Estabilizador crearEstabilizador() {
    Estabilizador e;
    e.cabeceo = crearPID(KP_DEFECTO, KI_DEFECTO, KD_DEFECTO);
    e.alabeo = crearPID(KP_DEFECTO, KI_DEFECTO, KD_DEFECTO);
    e.guinada = crearPID(KP_GUINADA, 0, 0);
    return e;
}

// --------------------------------(GATO GIS00)-------------------------------- error

// El "arriba" del mundo visto desde el coche. El eje para enderezarse es
// arribaCoche × arribaMundo = (0,1,0) × u = (u.z, 0, -u.x): su componente X
// es alabeo y su componente Z es cabeceo. El ángulo es acos(u.y).
static void medirError(Estabilizador& e, const RigidBody& c) {
    Vec3 u = rotate(conjugate(c.orientacion), {0, 1, 0});
    e.inclinacion = std::acos(std::clamp(u.y, -1.0f, 1.0f));
    Vec3 eje{u.z, 0, -u.x};
    float largo = length(eje);
    eje = largo > 1e-4f ? eje / largo : Vec3{1, 0, 0};  // boca abajo exacto: por alabeo
    e.errorAlabeo = eje.x * e.inclinacion;
    e.errorCabeceo = eje.z * e.inclinacion;
}

// Velocidad de guiñada: ω en ejes del coche, componente Y.
static float giroGuinada(const RigidBody& c) {
    return rotate(conjugate(c.orientacion), c.velAngular).y;
}

// --------------------------------(GATO GIS00)-------------------------------- pulsos

// Modulación sigma-delta: acumula u y abre la válvula cada vez que el acumulado
// llega a medio pulso. De media, la tobera está abierta una fracción |u| del tiempo.
static int pulso(float& acumulado, float u) {
    acumulado += u;
    int p = acumulado >= 0.5f ? 1 : (acumulado <= -0.5f ? -1 : 0);
    acumulado -= (float)p;
    return p;
}

static bool pilotoManda(const MandosPropulsion& m) {
    return m.cabeceo != 0 || m.alabeo != 0 || m.guinada != 0;
}

static EstadoPID calcularEstado(const Estabilizador& e, bool enAire, const MandosPropulsion& m) {
    if (!e.encendido) return EstadoPID::Apagado;
    if (!enAire) return EstadoPID::Apoyado;
    if (pilotoManda(m)) return EstadoPID::Manual;
    return EstadoPID::Actuando;
}

void reiniciarEstabilizador(Estabilizador& e) {
    reiniciarPID(e.cabeceo);
    reiniciarPID(e.alabeo);
    reiniciarPID(e.guinada);
    for (float& p : e.pulsos) p = 0;
}

// --------------------------------(GATO GIS00)-------------------------------- público

void estabilizar(Estabilizador& e, const RigidBody& c, bool enAire,
                 MandosPropulsion& m, float dt) {
    medirError(e, c);   // siempre, para el HUD
    e.estado = calcularEstado(e, enAire, m);
    if (e.estado != EstadoPID::Actuando) {
        reiniciarEstabilizador(e);   // al volver a actuar, empieza de cero (sin integral vieja)
        return;
    }
    // Signos: cabeceo +1 = par +Z, alabeo +1 = par +X, guiñada +1 = par +Y.
    m.cabeceo = pulso(e.pulsos[0], actualizarPID(e.cabeceo, e.errorCabeceo, dt));
    m.alabeo = pulso(e.pulsos[1], actualizarPID(e.alabeo, e.errorAlabeo, dt));
    m.guinada = pulso(e.pulsos[2], actualizarPID(e.guinada, -giroGuinada(c), dt));
}

static void sumarGanancias(PID& p, float dKp, float dKi, float dKd) {
    p.Kp = std::max(0.0f, p.Kp + dKp);
    p.Ki = std::max(0.0f, p.Ki + dKi);
    p.Kd = std::max(0.0f, p.Kd + dKd);
}

void cambiarGanancias(Estabilizador& e, float dKp, float dKi, float dKd) {
    sumarGanancias(e.cabeceo, dKp, dKi, dKd);
    sumarGanancias(e.alabeo, dKp, dKi, dKd);
}

void gananciasPorDefecto(Estabilizador& e) {
    e.cabeceo = crearPID(KP_DEFECTO, KI_DEFECTO, KD_DEFECTO);
    e.alabeo = crearPID(KP_DEFECTO, KI_DEFECTO, KD_DEFECTO);
}

// Impulso angular L (N·m·s) -> cambio de velocidad angular Δω = I⁻¹·L.
void lanzarConGiro(RigidBody& c) {
    c.velocidad += Vec3{0, VELOCIDAD_LANZAMIENTO, 0};
    c.velAngular += inerciaInvMundo(c) * direccionAMundo(c, IMPULSO_GIRO);
}
