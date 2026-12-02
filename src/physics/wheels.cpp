#include "physics/wheels.h"
#include <algorithm>
#include <cmath>

constexpr float FUERZA_MOTOR = MASA_COCHE * GRAVEDAD * 1.1f;  // total, tracción a las 4
constexpr float FUERZA_FRENO = MASA_COCHE * GRAVEDAD * 1.2f;  // total
constexpr float GIRO_MAX = 0.55f;                             // rad (~31°)

static Rueda crearRueda(Vec3 anclaje, bool delantera) {
    Rueda r;
    r.anclaje = anclaje;
    r.delantera = delantera;
    return r;
}

Ruedas crearRuedas() {
    // Centros de rueda del GLB: x = ±1,47, z = ±0,94. El anclaje queda 0,2 m
    // por encima del centro de la rueda en reposo (centro de masas a +0,1 m).
    const float x = 1.47f, z = 0.94f, y = 0.10f;
    Ruedas w;
    w.r[0] = crearRueda({ x, y, -z}, true);   // delantera izquierda
    w.r[1] = crearRueda({ x, y,  z}, true);   // delantera derecha
    w.r[2] = crearRueda({-x, y, -z}, false);  // trasera izquierda
    w.r[3] = crearRueda({-x, y,  z}, false);  // trasera derecha
    return w;
}

// Menos giro a más velocidad, para que sea conducible.
static float anguloObjetivo(float direccion, float velocidad) {
    return direccion * GIRO_MAX / (1.0f + std::fabs(velocidad) / 20.0f);
}

// Rayo desde el anclaje hacia "abajo del coche": ¿toca algo la rueda?
static bool detectarSuelo(Rueda& r, const RigidBody& c, const Mundo& m) {
    Vec3 origen = puntoAMundo(c, r.anclaje);
    Vec3 abajo = direccionAMundo(c, {0, -1, 0});
    float alcance = SUSPENSION_REPOSO + RADIO_RUEDA;
    r.enContacto = lanzarRayo(m, origen, abajo, alcance, r.contacto);
    return r.enContacto;
}

// Muelle + amortiguador: N = k·x + c·dx/dt (nunca tira del coche hacia el suelo).
// Tope de suspensión (el "taco de goma"): muy rígido al final del recorrido.
// Sin él, con la succión (3 g) el muelle se hundiría ~31 cm y los bajos rozarían.
static float fuerzaTope(float compresion) {
    return TOPE_RIGIDEZ * std::max(0.0f, compresion - TOPE_COMPRESION);
}

static float fuerzaSuspension(Rueda& r, float dt) {
    float nueva = SUSPENSION_REPOSO + RADIO_RUEDA - r.contacto.distancia;
    float velocidadCompresion = (nueva - r.compresion) / dt;
    r.compresion = nueva;
    float muelle = RIGIDEZ_MUELLE * nueva + fuerzaTope(nueva);
    return std::max(0.0f, muelle + AMORTIGUACION * velocidadCompresion);
}

// Dirección "hacia delante" de la rueda, girada si es delantera y pegada al suelo.
static Vec3 adelanteRueda(const Rueda& r, const RigidBody& c, float angulo, Vec3 normal) {
    Vec3 local{1, 0, 0};
    if (r.delantera) local = rotate(quatFromAxisAngle({0, 1, 0}, angulo), local);
    Vec3 f = direccionAMundo(c, local);
    return normalize(f - normal * dot(f, normal));
}

// Fuerza longitudinal: motor, freno y una pequeña resistencia a la rodadura.
static float fuerzaLongitudinal(const EntradaConduccion& e, float vAdelante, float masaRueda, float dt) {
    float motor = e.acelerador * FUERZA_MOTOR / 4.0f;
    float frenoMax = e.freno * FUERZA_FRENO / 4.0f;
    float paraFrenar = std::fabs(vAdelante) * masaRueda / dt;  // no invertir el sentido
    float freno = -std::copysign(std::min(frenoMax, paraFrenar), vAdelante);
    return motor + freno - 15.0f * vAdelante;
}

// Círculo de agarre: la fuerza en el plano del suelo no supera μ·N.
static Vec3 limitarAgarre(Vec3 fuerza, float normal) {
    float maximo = AGARRE_MAX * normal;
    float modulo = length(fuerza);
    return modulo > maximo ? fuerza * (maximo / modulo) : fuerza;
}

static void fuerzasRueda(Rueda& r, RigidBody& c, const EntradaConduccion& e, float angulo, float dt) {
    r.fuerzaNormal = fuerzaSuspension(r, dt);
    Vec3 n = r.contacto.normal;
    Vec3 adelante = adelanteRueda(r, c, angulo, n);
    Vec3 lado = cross(adelante, n);

    Vec3 v = velocidadEnPunto(c, r.contacto.punto);
    float masaRueda = c.masa / 4.0f;
    float lateral = -dot(v, lado) * masaRueda / dt * 0.5f;  // anula el derrape
    float longitudinal = fuerzaLongitudinal(e, dot(v, adelante), masaRueda, dt);

    Vec3 agarre = limitarAgarre(adelante * longitudinal + lado * lateral, r.fuerzaNormal);
    Vec3 suspension = direccionAMundo(c, {0, 1, 0}) * r.fuerzaNormal;
    aplicarFuerzaEnPunto(c, suspension + agarre, r.contacto.punto);
}

void actualizarRuedas(Ruedas& ruedas, RigidBody& c, const Mundo& m,
                      const EntradaConduccion& e, float dt) {
    float vAdelante = dot(c.velocidad, direccionAMundo(c, {1, 0, 0}));
    ruedas.anguloDireccion = anguloObjetivo(e.direccion, vAdelante);

    for (Rueda& r : ruedas.r) {
        if (detectarSuelo(r, c, m)) {
            fuerzasRueda(r, c, e, ruedas.anguloDireccion, dt);
        } else {
            r.compresion = 0;
            r.fuerzaNormal = 0;
        }
    }
}

bool cuatroRuedasEnSuelo(const Ruedas& ruedas) {
    for (const Rueda& r : ruedas.r)
        if (!r.enContacto) return false;
    return true;
}

bool algunaRuedaEnContacto(const Ruedas& ruedas) {
    for (const Rueda& r : ruedas.r)
        if (r.enContacto) return true;
    return false;
}
