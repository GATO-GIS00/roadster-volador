#include "render/camaras.h"
#include <cmath>
#include "raymath.h"

constexpr float DURACION_INTRO = 3.0f;   // s, una vuelta completa
constexpr float RADIO_INTRO = 7.0f;      // m, cerca para que el coche se vea grande
constexpr float ALTURA_INTRO = 1.4f;     // m, a media altura
constexpr float PI_F = 3.14159265f;

static Vector3 aRaylib(Vec3 v) { return {v.x, v.y, v.z}; }

// Suavizado independiente de los FPS: cuanto mayor "rapidez", antes llega.
static float factorSuave(float rapidez, float dt) {
    return 1.0f - std::exp(-rapidez * dt);
}

static Camera3D camaraBase(float fovy) {
    Camera3D c{};
    c.up = {0, 1, 0};
    c.fovy = fovy;
    c.projection = CAMERA_PERSPECTIVE;
    return c;
}

// --------------------------------(GATO GIS00)-------------------------------- rumbo

// Morro del coche proyectado en el suelo. Si apunta casi en vertical
// (en pleno vuelo), se mantiene el último rumbo para no dar tirones.
static void actualizarRumbo(Camaras& cam, const RigidBody& c, float dt) {
    Vec3 adelante = direccionAMundo(c, {1, 0, 0});
    Vec3 plano{adelante.x, 0, adelante.z};
    if (length(plano) < 0.3f) return;
    cam.rumbo = normalize(cam.rumbo + (normalize(plano) - cam.rumbo) * factorSuave(4.0f, dt));
}

// Derecha del coche en el suelo: rumbo × arriba.
static Vec3 derecha(const Camaras& cam) {
    return {-cam.rumbo.z, 0, cam.rumbo.x};
}

// --------------------------------(GATO GIS00)-------------------------------- modos

// Suaviza el desfase guardado (relativo al coche) y coloca la cámara pegada al
// coche con ese desfase. Como el desfase no depende de lo que se movió el coche,
// la cámara no se queda atrás aunque vaya a 200 km/h; los giros y los cambios
// de altura sí llegan suavemente.
static void seguirSuave(Camera3D& cam, Desfase& d, Vec3 coche, Vec3 offsetPos, Vec3 offsetObj,
                        float rapidez, float dt) {
    float k = factorSuave(rapidez, dt);
    d.pos += (offsetPos - d.pos) * k;
    d.obj += (offsetObj - d.obj) * k;
    cam.position = aRaylib(coche + d.pos);
    cam.target = aRaylib(coche + d.obj);
}

// Las cámaras que no usan desfase (giro y fija) lo actualizan igualmente, para
// que al cambiar a persecución se parta de donde estaba la cámara: sin saltos.
static void sincronizar(Desfase& d, const Camera3D& cam, Vec3 coche) {
    d.pos = Vec3{cam.position.x, cam.position.y, cam.position.z} - coche;
    d.obj = Vec3{cam.target.x, cam.target.y, cam.target.z} - coche;
}

// Persecución: detrás y un poco por encima, mirando un poco por delante del coche.
// "Encima" del coche es cam.arriba: en el techo del túnel la cámara queda por
// debajo del coche (dentro del túnel) en vez de atravesar el tejado.
static void persecucion(Camaras& cam, const RigidBody& c, float dt) {
    Vec3 offsetPos = -cam.rumbo * 7.5f + cam.arriba * 2.2f;
    Vec3 offsetObj = cam.rumbo * 1.5f + cam.arriba * 0.4f;
    seguirSuave(cam.principal, cam.desfasePrincipal, c.posicion, offsetPos, offsetObj, 4.0f, dt);
    cam.principal.fovy = 50.0f;
}

// Perfil: a la derecha del coche y mirándolo siempre de frente, así nunca se
// sale del plano. La cámara sube solo la mitad que el coche: al saltar se ve
// cómo se aleja del suelo (la trayectoria) y si el morro sube o baja.
static void perfil(Camera3D& destino, Desfase& d, Vec3 lado, const RigidBody& c, float dt) {
    float alturaCoche = std::fmax(0.0f, c.posicion.y);
    Vec3 offsetPos = lado * 13.0f + Vec3{0, 1.2f - alturaCoche * 0.5f, 0};
    seguirSuave(destino, d, c.posicion, offsetPos, {0, 0, 0}, 6.0f, dt);
    destino.fovy = 32.0f;   // estrecha: el coche se ve grande aunque esté lejos
}

// Fija: la cámara de antes. Siempre a la misma distancia detrás del coche,
// sin suavizar el objetivo.
static void fija(Camaras& cam, const RigidBody& c, float dt) {
    Vec3 adelante = direccionAMundo(c, {1, 0, 0});
    Vec3 plano = normalize(Vec3{adelante.x, 0, adelante.z});
    if (length(plano) < 0.1f) plano = {1, 0, 0};
    Vec3 deseada = c.posicion - plano * 9.0f + Vec3{0, 3.2f, 0};
    cam.principal.position = Vector3Lerp(cam.principal.position, aRaylib(deseada), factorSuave(5.0f, dt));
    cam.principal.target = aRaylib(c.posicion + Vec3{0, 0.6f, 0});
    cam.principal.fovy = 55.0f;
}

// Giro de presentación: empieza y acaba detrás del coche, así el paso a la
// persecución es casi directo y el suavizado hace el resto.
static void intro(Camaras& cam, const RigidBody& c) {
    float t = cam.tiempoIntro / DURACION_INTRO;
    float suave = t * t * (3 - 2 * t);           // arranca y frena despacio
    float angulo = 2 * PI_F * suave;
    Vec3 atras = -cam.rumbo;
    Vec3 radio = (atras * std::cos(angulo) + derecha(cam) * std::sin(angulo)) * RADIO_INTRO;
    cam.principal.position = aRaylib(c.posicion + radio + Vec3{0, ALTURA_INTRO, 0});
    cam.principal.target = aRaylib(c.posicion + Vec3{0, 0.3f, 0});
    cam.principal.fovy = 50.0f;
}

// ---------------------------------------------------------------- público

Camaras crearCamaras(const RigidBody& coche) {
    Camaras cam;
    cam.principal = camaraBase(50.0f);
    cam.lateral = camaraBase(32.0f);
    empezarIntro(cam, coche);
    return cam;
}

void empezarIntro(Camaras& cam, const RigidBody& coche) {
    cam.introActiva = true;
    cam.tiempoIntro = 0;
    cam.rumbo = {1, 0, 0};
    cam.arriba = {0, 1, 0};
    actualizarRumbo(cam, coche, 100.0f);  // dt grande: coge el rumbo de golpe
    intro(cam, coche);
    sincronizar(cam.desfasePrincipal, cam.principal, coche.posicion);
    perfil(cam.lateral, cam.desfaseLateral, derecha(cam), coche, 100.0f);
}

// Durante el giro de presentación no se enseña: el coche tiene que verse entero.
bool recuadroVisible(const Camaras& cam) {
    return cam.verRecuadro && !cam.introActiva;
}

void siguienteModo(Camaras& cam) {
    if (cam.modo == ModoCamara::Persecucion) cam.modo = ModoCamara::Lateral;
    else if (cam.modo == ModoCamara::Lateral) cam.modo = ModoCamara::Fija;
    else cam.modo = ModoCamara::Persecucion;
}

const char* nombreModo(ModoCamara modo) {
    switch (modo) {
        case ModoCamara::Persecucion: return "persecucion";
        case ModoCamara::Lateral: return "lateral";
        default: return "fija";
    }
}

static void actualizarPrincipal(Camaras& cam, const RigidBody& c, float dt) {
    if (cam.modo == ModoCamara::Persecucion) {
        persecucion(cam, c, dt);
    } else if (cam.modo == ModoCamara::Lateral) {
        perfil(cam.principal, cam.desfasePrincipal, derecha(cam), c, dt);
    } else {
        fija(cam, c, dt);
        sincronizar(cam.desfasePrincipal, cam.principal, c.posicion);
    }
}

// Pegado a una superficie: el "arriba" del coche. En el aire: el del mundo,
// para que la cámara no dé vueltas si el coche gira en un salto.
static void actualizarArriba(Camaras& cam, const RigidBody& c, bool apoyado, float dt) {
    Vec3 objetivo = apoyado ? direccionAMundo(c, {0, 1, 0}) : Vec3{0, 1, 0};
    cam.arriba = normalize(cam.arriba + (objetivo - cam.arriba) * factorSuave(3.0f, dt));
}

void actualizarCamaras(Camaras& cam, const RigidBody& c, bool conduciendo, bool apoyado, float dt) {
    actualizarRumbo(cam, c, dt);
    actualizarArriba(cam, c, apoyado, dt);
    if (cam.introActiva) {
        cam.tiempoIntro += dt;
        if (conduciendo || cam.tiempoIntro >= DURACION_INTRO) cam.introActiva = false;
    }
    if (cam.introActiva) {
        intro(cam, c);
        sincronizar(cam.desfasePrincipal, cam.principal, c.posicion);
    } else {
        actualizarPrincipal(cam, c, dt);
    }
    perfil(cam.lateral, cam.desfaseLateral, derecha(cam), c, dt);
}

// ---------------------------------------------------------------- recuadro

// 30 % del ancho de la ventana, en 16:9: 384x216 a 1280x720 y 576x324 a 1920x1080.
// El RenderTexture se crea a ese tamaño real de píxeles, así se ve nítido al escalar.
constexpr float FRACCION_ANCHO = 0.30f;
static int anchoRecuadro() { return (int)(GetScreenWidth() * FRACCION_ANCHO); }
static int altoRecuadro() { return anchoRecuadro() * 9 / 16; }

// Margen, borde y texto crecen con la ventana (1 a 1280 px de ancho, 1,5 a 1920).
static float escalaRecuadro() { return GetScreenWidth() / 1280.0f; }

void prepararRecuadro(Camaras& cam) {
    int w = anchoRecuadro(), h = altoRecuadro();
    if (cam.recuadro.id != 0 && cam.recuadro.texture.width == w && cam.recuadro.texture.height == h) return;
    if (cam.recuadro.id != 0) UnloadRenderTexture(cam.recuadro);
    cam.recuadro = LoadRenderTexture(w, h);
}

void dibujarRecuadro(const Camaras& cam) {
    if (!recuadroVisible(cam)) return;
    float e = escalaRecuadro();
    float margen = 16 * e, borde = 3 * e;
    float w = (float)cam.recuadro.texture.width, h = (float)cam.recuadro.texture.height;
    float x = GetScreenWidth() - w - margen, y = GetScreenHeight() - h - margen;
    // Las RenderTexture de OpenGL salen boca abajo: alto negativo para darles la vuelta.
    DrawTextureRec(cam.recuadro.texture, {0, 0, w, -h}, {x, y}, WHITE);
    DrawRectangleLinesEx({x - borde, y - borde, w + 2 * borde, h + 2 * borde}, borde, WHITE);
    DrawText("VISTA LATERAL", (int)(x + 8 * e), (int)(y + 6 * e), (int)(16 * e), RAYWHITE);
}

void liberarCamaras(Camaras& cam) {
    if (cam.recuadro.id != 0) UnloadRenderTexture(cam.recuadro);
    cam.recuadro = {};
}
