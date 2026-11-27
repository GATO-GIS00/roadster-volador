#include "world.h"
#include <cmath>
#include <utility>
#include "raylib.h"
#include "rlgl.h"

constexpr float PI_F = 3.14159265f;

// --------------------------------(GATO GIS00)-------------------------------- construcción

static Caja cajaRecta(Vec3 centro, Vec3 tamano, Color3 color) {
    return {centro, tamano * 0.5f, Quat{}, color};
}

static void anadirSuelo(Mundo& m) {
    m.cajas.push_back(cajaRecta({0, -1, 0}, {1000, 2, 1000}, {70, 74, 82}));
}

// Rampa de 22 m a 15°, empieza en x = 40 a ras de suelo y apunta hacia +X.
static void anadirRampa(Mundo& m) {
    const float largo = 22, grueso = 0.6f, ancho = 8, angulo = 15 * PI_F / 180;
    Vec3 dir{std::cos(angulo), std::sin(angulo), 0};
    Vec3 normal{-std::sin(angulo), std::cos(angulo), 0};
    Vec3 inicio{40, 0, 0};
    Vec3 centro = inicio + dir * (largo * 0.5f) - normal * (grueso * 0.5f);
    m.cajas.push_back({centro, {largo * 0.5f, grueso * 0.5f, ancho * 0.5f},
                       quatFromAxisAngle({0, 0, 1}, angulo), {200, 120, 40}});

    // Pilar que sostiene el final de la rampa.
    Vec3 fin = inicio + dir * largo;
    m.cajas.push_back(cajaRecta({fin.x - 0.6f, fin.y * 0.5f - 0.3f, 0},
                                {1.0f, fin.y - 0.6f, ancho}, {120, 80, 40}));
}

// Túnel paralelo a la pista (z = 40), techo a 4,5 m para circular boca abajo.
static void anadirTunel(Mundo& m) {
    const float x0 = 20, x1 = 100, zc = 40, alto = 4.5f, ancho = 10;
    float largo = x1 - x0, xc = (x0 + x1) * 0.5f;
    Color3 hormigon{150, 150, 160};
    m.cajas.push_back(cajaRecta({xc, alto + 0.25f, zc}, {largo, 0.5f, ancho + 1}, hormigon));
    m.cajas.push_back(cajaRecta({xc, alto * 0.5f, zc - ancho * 0.5f - 0.25f}, {largo, alto, 0.5f}, hormigon));
    m.cajas.push_back(cajaRecta({xc, alto * 0.5f, zc + ancho * 0.5f + 0.25f}, {largo, alto, 0.5f}, hormigon));
}

// Camión cruzado en la pista (x = 120), 4,1 m de alto en total.
static void anadirCamion(Mundo& m) {
    const float x = 120;
    Color3 negro{30, 30, 35}, remolque{220, 220, 225}, cabina{180, 30, 30};
    for (float z : {-8.0f, -5.0f, 4.0f, 6.5f})  // ruedas (bloques)
        m.cajas.push_back(cajaRecta({x, 0.5f, z}, {2.5f, 1.0f, 1.0f}, negro));
    m.cajas.push_back(cajaRecta({x, 0.75f, -0.5f}, {2.3f, 0.5f, 17}, negro));     // chasis
    m.cajas.push_back(cajaRecta({x, 2.55f, 1.0f}, {2.5f, 3.1f, 14}, remolque));   // remolque, techo a 4,1 m
    m.cajas.push_back(cajaRecta({x, 2.2f, -7.6f}, {2.5f, 2.4f, 2.4f}, cabina));    // cabina
}

Mundo crearMundo() {
    Mundo m;
    anadirSuelo(m);
    anadirRampa(m);
    anadirTunel(m);
    anadirCamion(m);
    return m;
}

// --------------------------------(GATO GIS00)-------------------------------- consultas

static float componente(Vec3 v, int i) { return i == 0 ? v.x : (i == 1 ? v.y : v.z); }

static Vec3 ejeLocal(int i, float signo) {
    Vec3 e{};
    if (i == 0) e.x = signo; else if (i == 1) e.y = signo; else e.z = signo;
    return e;
}

// Rayo contra una caja orientada (método de las placas, en ejes de la caja).
static bool rayoCaja(const Caja& c, Vec3 origen, Vec3 dir, Impacto& out) {
    Quat inv = conjugate(c.rot);
    Vec3 o = rotate(inv, origen - c.centro), d = rotate(inv, dir);
    float tEntrada = -1e30f, tSalida = 1e30f;
    Vec3 normalLocal{};
    for (int i = 0; i < 3; i++) {
        float oi = componente(o, i), di = componente(d, i), hi = componente(c.semi, i);
        if (std::fabs(di) < 1e-8f) {
            if (std::fabs(oi) > hi) return false;
            continue;
        }
        float t1 = (-hi - oi) / di, t2 = (hi - oi) / di;
        if (t1 > t2) std::swap(t1, t2);
        if (t1 > tEntrada) { tEntrada = t1; normalLocal = ejeLocal(i, di > 0 ? -1.0f : 1.0f); }
        tSalida = std::fmin(tSalida, t2);
        if (tEntrada > tSalida) return false;
    }
    if (tSalida < 0) return false;
    out.distancia = std::fmax(tEntrada, 0.0f);
    out.punto = origen + dir * out.distancia;
    out.normal = rotate(c.rot, normalLocal);
    return true;
}

bool lanzarRayo(const Mundo& m, Vec3 origen, Vec3 dir, float maxDist, Impacto& out) {
    bool hay = false;
    out.distancia = maxDist;
    for (const Caja& c : m.cajas) {
        Impacto i;
        if (rayoCaja(c, origen, dir, i) && i.distancia <= out.distancia) {
            out = i;
            hay = true;
        }
    }
    return hay;
}

// Punto dentro de una caja: sale por la cara más cercana.
static bool puntoEnCaja(const Caja& c, Vec3 p, Vec3& normal, float& prof) {
    Vec3 l = rotate(conjugate(c.rot), p - c.centro);
    prof = 1e30f;
    for (int i = 0; i < 3; i++) {
        float li = componente(l, i), pen = componente(c.semi, i) - std::fabs(li);
        if (pen < 0) return false;
        if (pen < prof) { prof = pen; normal = rotate(c.rot, ejeLocal(i, li >= 0 ? 1.0f : -1.0f)); }
    }
    return true;
}

bool penetracionPunto(const Mundo& m, Vec3 p, Vec3& normal, float& profundidad) {
    bool hay = false;
    profundidad = 0;
    for (const Caja& c : m.cajas) {
        Vec3 n; float d;
        if (puntoEnCaja(c, p, n, d) && d > profundidad) { normal = n; profundidad = d; hay = true; }
    }
    return hay;
}

// --------------------------------(GATO GIS00)-------------------------------- dibujo

static void dibujarCaja(const Caja& c) {
    float angulo = 2 * std::acos(std::fmin(1.0f, std::fabs(c.rot.w)));
    Vec3 eje = normalize(Vec3{c.rot.x, c.rot.y, c.rot.z});
    if (c.rot.w < 0) eje = -eje;
    Color col{c.color.r, c.color.g, c.color.b, 255};

    rlPushMatrix();
    rlTranslatef(c.centro.x, c.centro.y, c.centro.z);
    if (angulo > 1e-5f) rlRotatef(angulo * 180 / PI_F, eje.x, eje.y, eje.z);
    DrawCube({0, 0, 0}, c.semi.x * 2, c.semi.y * 2, c.semi.z * 2, col);
    DrawCubeWires({0, 0, 0}, c.semi.x * 2, c.semi.y * 2, c.semi.z * 2, Fade(BLACK, 0.35f));
    rlPopMatrix();
}

void dibujarMundo(const Mundo& m) {
    for (const Caja& c : m.cajas) dibujarCaja(c);
    rlPushMatrix();
    rlTranslatef(0, 0.02f, 0);  // la rejilla un pelo por encima del suelo
    DrawGrid(100, 5.0f);
    rlPopMatrix();
}
