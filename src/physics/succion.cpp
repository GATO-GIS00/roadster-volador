#include "physics/succion.h"
#include <algorithm>

// Borde de los faldones que cierran la cámara de succión: 0,45 m bajo el centro
// de masas, 5 cm por debajo de la carrocería (en reposo quedan a ~9 cm del suelo).
// Sin ese margen, en la curva de arriba del túnel el hueco crecía y se despegaba :).
constexpr float Y_SUELO = -0.45f;
// Los rayos salen desde dentro del coche, como los de las ruedas, para no
// empezar ya metidos en la superficie cuando la suspensión está muy hundida.
constexpr float Y_ORIGEN_RAYO = 0.10f;

Succion crearSuccion() {
    Succion s;
    const float x = 1.0f, z = 0.5f;  // 4 ventiladores repartidos bajo el suelo
    s.v[0].posicion = { x, Y_SUELO, -z};
    s.v[1].posicion = { x, Y_SUELO,  z};
    s.v[2].posicion = {-x, Y_SUELO, -z};
    s.v[3].posicion = {-x, Y_SUELO,  z};
    return s;
}

void actualizarGiro(Succion& s, float dt) {
    float objetivo = s.encendida ? 1.0f : 0.0f;
    float paso = dt / TIEMPO_RAMPA;
    if (s.giro < objetivo) s.giro = std::min(objetivo, s.giro + paso);
    else s.giro = std::max(objetivo, s.giro - paso);
}

float factorHueco(float hueco) {
    if (hueco <= HUECO_PLENO) return 1.0f;
    if (hueco >= HUECO_MAX) return 0.0f;
    return (HUECO_MAX - hueco) / (HUECO_MAX - HUECO_PLENO);
}

// Distancia desde el suelo del coche hasta lo que tenga debajo (su "abajo").
static float medirHueco(const Ventilador& v, const RigidBody& c, const Mundo& m) {
    Vec3 origen = puntoAMundo(c, {v.posicion.x, Y_ORIGEN_RAYO, v.posicion.z});
    Vec3 abajo = direccionAMundo(c, {0, -1, 0});
    float alSuelo = Y_ORIGEN_RAYO - Y_SUELO;          // 0,5 m del origen a la placa
    Impacto i;
    if (!lanzarRayo(m, origen, abajo, alSuelo + HUECO_MAX, i)) return HUECO_MAX;
    return std::max(0.0f, i.distancia - alSuelo);
}

// Una sola cámara: cuenta el hueco medio de los 4 puntos.
static float medirHuecoMedio(Succion& s, const RigidBody& c, const Mundo& m) {
    float suma = 0;
    for (Ventilador& v : s.v) {
        v.hueco = medirHueco(v, c, m);
        suma += v.hueco;
    }
    return suma / NUM_VENTILADORES;
}

void aplicarSuccion(Succion& s, RigidBody& c, const Mundo& m) {
    s.huecoMedio = medirHuecoMedio(s, c, m);
    float signo = s.bug ? -1.0f : 1.0f;              // BUG: empuja en vez de tirar
    s.fuerza = signo * FUERZA_SUCCION * s.giro * factorHueco(s.huecoMedio);
    if (s.fuerza == 0) return;
    Vec3 abajo = direccionAMundo(c, {0, -1, 0});
    Vec3 centroSuelo = puntoAMundo(c, {0, Y_SUELO, 0});
    aplicarFuerzaEnPunto(c, abajo * s.fuerza, centroSuelo);
}

float presionEfectiva(const Succion& s) {
    return s.fuerza / AREA_SUELO;
}

float agarreG(const Succion& s, const RigidBody& c, bool tocaSuperficie) {
    if (!tocaSuperficie) return 0;
    float peso = c.masa * GRAVEDAD;
    // Parte del peso que empuja hacia la superficie: +1 en el suelo, 0 en la pared, -1 en el techo.
    float pesoHaciaSuperficie = peso * dot(Vec3{0, -1, 0}, direccionAMundo(c, {0, -1, 0}));
    return (s.fuerza + pesoHaciaSuperficie) / peso;
}
