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

// ---------------------------------------------------------------- túnel

// Túnel paralelo a la pista, de x = 20 a x = 200, centrado en z = 40.
// Sección: suelo, cuarto de tubo, pared, cuarto de tubo y techo (a cada lado),
// para que con la succión el coche pueda subir rodando de lado a la pared y al techo.
constexpr float TUNEL_X0 = 20, TUNEL_X1 = 200, TUNEL_Z = 40;  // 180 m: da tiempo a subir al techo
// El radio manda: con 2,5 m el coche (2 m de ancho) abarcaba 43° de curva, el
// centro del suelo quedaba a 0,3-0,5 m de la superficie y la succión se perdía.
// Con 6 m abarca 18° y el hueco solo crece ~5 cm. Por eso el túnel es casi un tubo.
constexpr float TUNEL_ALTO = 12.0f, TUNEL_ANCHO = 16.0f;
constexpr float TUNEL_RADIO = 6.0f;        // radio de los cuartos de tubo
constexpr int TUNEL_TRAMOS = 12;           // cajas por cuarto de tubo (7,5° cada una)
constexpr float TUNEL_GROSOR = 0.4f;
constexpr Color3 HORMIGON{150, 150, 160};

// Placa a lo largo de todo el túnel. Su cara interior tiene el centro en
// (y, z) = "cara", mira hacia "normal" (hacia dentro) y mide "ancho".
static Caja placaTunel(float caraY, float caraZ, float normalY, float normalZ, float ancho) {
    float largo = TUNEL_X1 - TUNEL_X0;
    Vec3 normal{0, normalY, normalZ};
    Vec3 cara{(TUNEL_X0 + TUNEL_X1) * 0.5f, caraY, caraZ};
    float angulo = std::atan2(normalZ, normalY);  // gira el +Y de la caja hasta la normal
    return {cara - normal * (TUNEL_GROSOR * 0.5f), {largo * 0.5f, TUNEL_GROSOR * 0.5f, ancho * 0.5f},
            quatFromAxisAngle({1, 0, 0}, angulo), HORMIGON};
}

// Cuarto de tubo con centro (cy, cz). "sy" y "sz" (±1) eligen la esquina:
// el arco va de la dirección (sy, 0) a la (0, sz) en el plano (y, z).
static void cuartoDeTubo(Mundo& m, float cy, float cz, float sy, float sz) {
    const float paso = (PI_F / 2) / TUNEL_TRAMOS;
    for (int i = 0; i < TUNEL_TRAMOS; i++) {
        float b = (i + 0.5f) * paso;                       // ángulo en el centro del tramo
        float dy = sy * std::cos(b), dz = sz * std::sin(b);
        float r = TUNEL_RADIO * std::cos(paso * 0.5f);     // la cuerda queda un pelín dentro
        float ancho = 2 * TUNEL_RADIO * std::sin(paso * 0.5f) + 0.05f;  // solapa para no dejar rendijas
        m.cajas.push_back(placaTunel(cy + dy * r, cz + dz * r, -dy, -dz, ancho));
    }
}

static void anadirTunel(Mundo& m) {
    const float zIzq = TUNEL_Z - TUNEL_ANCHO * 0.5f, zDer = TUNEL_Z + TUNEL_ANCHO * 0.5f;
    const float R = TUNEL_RADIO, H = TUNEL_ALTO;
    // Cuartos de tubo: suelo-pared y pared-techo, a cada lado.
    cuartoDeTubo(m, R,     zIzq + R, -1, -1);
    cuartoDeTubo(m, H - R, zIzq + R,  1, -1);
    cuartoDeTubo(m, R,     zDer - R, -1,  1);
    cuartoDeTubo(m, H - R, zDer - R,  1,  1);
    // Tramos rectos: paredes (si sobra altura) y techo. El suelo es el del mundo.
    if (H > 2 * R) {
        m.cajas.push_back(placaTunel(H * 0.5f, zIzq, 0,  1, H - 2 * R));
        m.cajas.push_back(placaTunel(H * 0.5f, zDer, 0, -1, H - 2 * R));
    }
    m.cajas.push_back(placaTunel(H, TUNEL_Z, -1, 0, TUNEL_ANCHO - 2 * R));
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
