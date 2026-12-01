#include "physics/rigidbody.h"

Mat3 inerciaCaja(float masa, Vec3 t) {
    // Caja maciza: I = m/12 · (a² + b²) para cada eje con las otras dos medidas.
    float k = masa / 12.0f;
    return diagonal({k * (t.y * t.y + t.z * t.z),    // eje X (alabeo)
                     k * (t.x * t.x + t.z * t.z),    // eje Y (guiñada)
                     k * (t.x * t.x + t.y * t.y)});  // eje Z (cabeceo)
}

RigidBody crearCuerpo(float masa, Vec3 tamano, Vec3 posicion) {
    RigidBody c;
    c.masa = masa;
    c.inerciaLocal = inerciaCaja(masa, tamano);
    c.inerciaLocalInv = diagonal({1.0f / c.inerciaLocal.m[0][0],
                                  1.0f / c.inerciaLocal.m[1][1],
                                  1.0f / c.inerciaLocal.m[2][2]});
    c.posicion = posicion;
    return c;
}

static Mat3 escalar(const Mat3& a, float k) {
    Mat3 r = a;
    for (auto& fila : r.m)
        for (float& v : fila) v *= k;
    return r;
}

void cambiarMasa(RigidBody& c, float masaNueva) {
    float k = masaNueva / c.masa;  // I es proporcional a m
    c.inerciaLocal = escalar(c.inerciaLocal, k);
    c.inerciaLocalInv = escalar(c.inerciaLocalInv, 1.0f / k);
    c.masa = masaNueva;
}

Vec3 calcularPar(Vec3 centro, Vec3 punto, Vec3 fuerza) {
    return cross(punto - centro, fuerza);
}

void aplicarFuerza(RigidBody& c, Vec3 fuerza) {
    c.fuerzaAcum += fuerza;
}

void aplicarFuerzaEnPunto(RigidBody& c, Vec3 fuerza, Vec3 punto) {
    c.fuerzaAcum += fuerza;
    c.parAcum += calcularPar(c.posicion, punto, fuerza);
}

// I⁻¹ en el mundo = R · I⁻¹local · Rᵀ
Mat3 inerciaInvMundo(const RigidBody& c) {
    Mat3 r = matFromQuat(c.orientacion);
    return r * c.inerciaLocalInv * transpose(r);
}

static Mat3 inerciaMundo(const RigidBody& c) {
    Mat3 r = matFromQuat(c.orientacion);
    return r * c.inerciaLocal * transpose(r);
}

// Aceleración angular con el término giroscópico: α = I⁻¹ (τ − ω × Iω)
static Vec3 aceleracionAngular(const RigidBody& c) {
    Vec3 giroscopico = cross(c.velAngular, inerciaMundo(c) * c.velAngular);
    return inerciaInvMundo(c) * (c.parAcum - giroscopico);
}

// dq/dt = ½ · (0, ω) · q
static Quat integrarOrientacion(Quat q, Vec3 w, float dt) {
    Quat dq = Quat{0, w.x, w.y, w.z} * q;
    q.w += 0.5f * dq.w * dt;
    q.x += 0.5f * dq.x * dt;
    q.y += 0.5f * dq.y * dt;
    q.z += 0.5f * dq.z * dt;
    return normalize(q);
}

void integrar(RigidBody& c, float dt) {
    // Euler semi-implícito: primero velocidades, luego posiciones con la velocidad nueva.
    c.velocidad += (c.fuerzaAcum / c.masa) * dt;
    c.velAngular += aceleracionAngular(c) * dt;

    c.posicion += c.velocidad * dt;
    c.orientacion = integrarOrientacion(c.orientacion, c.velAngular, dt);

    c.fuerzaAcum = {};
    c.parAcum = {};
}

Vec3 velocidadEnPunto(const RigidBody& c, Vec3 punto) {
    return c.velocidad + cross(c.velAngular, punto - c.posicion);
}

Vec3 puntoAMundo(const RigidBody& c, Vec3 puntoLocal) {
    return c.posicion + rotate(c.orientacion, puntoLocal);
}

Vec3 direccionAMundo(const RigidBody& c, Vec3 dirLocal) {
    return rotate(c.orientacion, dirLocal);
}
