// Roadster volador: bucle principal.
// La física avanza a paso fijo (1/120 s) y el render va a su ritmo.
// raylib solo se usa para ventana, render, cámara y teclado.
#include <cmath>
#include <string>
#include "raylib.h"
#include "raymath.h"
#include "physics/contacts.h"
#include "physics/estabilizador.h"
#include "physics/propulsion.h"
#include "physics/rigidbody.h"
#include "physics/succion.h"
#include "physics/wheels.h"
#include "render/camaras.h"
#include "render/chorros.h"
#include "world.h"

constexpr float DT = 1.0f / 120.0f;         // paso de física fijo
constexpr float MAX_FRAME = 0.25f;          // evita la "espiral de la muerte"
constexpr Vec3 SALIDA = {0.0f, 0.6f, 0.0f}; // posición inicial del centro de masas
// El origen del GLB está a la altura del eje de las ruedas; el centro de masas, 10 cm más arriba.
constexpr Vector3 OFFSET_MODELO = {0.0f, -0.10f, 0.0f};

struct Simulacion {
    RigidBody coche;
    Ruedas ruedas;
    Propulsion propulsion;
    Succion succion;
    Estabilizador estabilizador;
    Vec3 velocidadAnterior;
    float aceleracionG = 0;  // filtrada para que el HUD sea legible
};

// Lo que pide el piloto en este frame: ruedas y toberas.
struct Mandos {
    EntradaConduccion conduccion;
    MandosPropulsion propulsion;
};

// --------------------------------(GATO GIS00)-------------------------------- física

static Simulacion crearSimulacion() {
    Simulacion s;
    s.propulsion = crearPropulsion();
    s.coche = crearCuerpo(masaTotal(s.propulsion), TAMANO_COCHE, SALIDA);  // 2.350 + 250 kg
    s.ruedas = crearRuedas();
    s.succion = crearSuccion();
    s.estabilizador = crearEstabilizador();
    return s;
}

// R reinicia todo, pero el modo bug, el PID on/off y sus ganancias se mantienen
// (para repetir la misma toma). La integral y el error previo sí se borran.
static Simulacion reiniciarSimulacion(const Simulacion& anterior) {
    Simulacion s = crearSimulacion();
    s.succion.bug = anterior.succion.bug;
    s.estabilizador = anterior.estabilizador;
    reiniciarEstabilizador(s.estabilizador);
    return s;
}

// G: el coche al principio de la recta del medio looping, mirando a la curva,
// ya lanzado y con los ventiladores a tope. Igual cada vez, para repetir la toma.
// Como R, rellena el gas; el PID y el modo bug se quedan como estén.
constexpr float VELOCIDAD_LOOPING = 30.0f;   // m/s (108 km/h): sale a ~17 m/s y vuela ~3 s

static Simulacion prepararLooping(const Simulacion& anterior) {
    Simulacion s = reiniciarSimulacion(anterior);
    s.coche.posicion = inicioLooping() + SALIDA;
    s.coche.velocidad = {VELOCIDAD_LOOPING, 0, 0};
    s.velocidadAnterior = s.coche.velocidad;   // sin pico falso en el HUD de aceleración
    s.succion.encendida = true;
    s.succion.giro = 1.0f;                     // sin esperar la rampa de 0,5 s
    return s;
}

static void medirAceleracion(Simulacion& s, float dt) {
    float a = length(s.coche.velocidad - s.velocidadAnterior) / dt / GRAVEDAD;
    s.aceleracionG += (a - s.aceleracionG) * 0.05f;
    s.velocidadAnterior = s.coche.velocidad;
}

// Gas: gastar lo de este paso, recargar si toca, y actualizar la masa del coche.
static void actualizarGas(Simulacion& s, float dt) {
    gastarGas(s.propulsion, dt);
    recargarCOPV(s.propulsion, cuatroRuedasEnSuelo(s.ruedas), dt);
    cambiarMasa(s.coche, masaTotal(s.propulsion));
}

static void pasoFisica(Simulacion& s, const Mundo& mundo, const Mandos& m, float dt) {
    aplicarFuerza(s.coche, {0, -s.coche.masa * GRAVEDAD, 0});
    MandosPropulsion toberas = m.propulsion;  // el PID puede sustituir las de actitud
    estabilizar(s.estabilizador, s.coche, !algunaRuedaEnContacto(s.ruedas), toberas, dt);
    activarToberas(s.propulsion, toberas);
    aplicarPropulsion(s.propulsion, s.coche);
    actualizarGiro(s.succion, dt);
    aplicarSuccion(s.succion, s.coche, mundo);
    actualizarRuedas(s.ruedas, s.coche, mundo, m.conduccion, dt);
    resolverContactosCarroceria(s.coche, mundo, dt);
    integrar(s.coche, dt);
    actualizarGas(s, dt);
    medirAceleracion(s, dt);
}
// --------------------------------(GATO GIS00)-------------------------------- teclado

static float velocidadAdelante(const RigidBody& c) {
    return dot(c.velocidad, direccionAMundo(c, {1, 0, 0}));
}

// W acelera; S frena y, ya parado, da marcha atrás. A/D giran.
static EntradaConduccion leerTeclado(const RigidBody& c) {
    EntradaConduccion e;
    float v = velocidadAdelante(c);
    bool w = IsKeyDown(KEY_W), s = IsKeyDown(KEY_S);
    if (w) { if (v > -0.5f) e.acelerador = 1; else e.freno = 1; }
    if (s) { if (v > 0.5f) e.freno = 1; else e.acelerador = -0.4f; }
    if (IsKeyDown(KEY_A)) e.direccion += 1;
    if (IsKeyDown(KEY_D)) e.direccion -= 1;
    return e;
}

// +1, -1 o 0 según qué tecla del par está pulsada.
static int ejeTeclas(int positiva, int negativa) {
    return (IsKeyDown(positiva) ? 1 : 0) - (IsKeyDown(negativa) ? 1 : 0);
}

// ESPACIO: 4 principales. I/K cabeceo, J/L guiñada, U/O alabeo (pruebas a mano).
static MandosPropulsion leerToberas() {
    MandosPropulsion m;
    m.principales = IsKeyDown(KEY_SPACE);
    m.cabeceo = ejeTeclas(KEY_K, KEY_I);  // K morro arriba, I morro abajo
    m.guinada = ejeTeclas(KEY_J, KEY_L);  // J izquierda, L derecha
    m.alabeo = ejeTeclas(KEY_O, KEY_U);   // O derecha, U izquierda
    return m;
}

static Mandos leerMandos(const RigidBody& c) {
    return {leerTeclado(c), leerToberas()};
}

// --------------------------------(GATO GIS00)-------------------------------- render

static Vector3 aRaylib(Vec3 v) { return {v.x, v.y, v.z}; }

// Shader con una luz direccional sencilla para que el coche tenga volumen.
static const char* VS_LUZ = R"(#version 330
in vec3 vertexPosition; in vec2 vertexTexCoord; in vec3 vertexNormal;
uniform mat4 mvp; uniform mat4 matNormal;
out vec2 fragTexCoord; out vec3 fragNormal;
void main() {
    fragTexCoord = vertexTexCoord;
    fragNormal = normalize(vec3(matNormal * vec4(vertexNormal, 0.0)));
    gl_Position = mvp * vec4(vertexPosition, 1.0);
})";

static const char* FS_LUZ = R"(#version 330
in vec2 fragTexCoord; in vec3 fragNormal;
uniform sampler2D texture0; uniform vec4 colDiffuse;
out vec4 finalColor;
void main() {
    vec4 base = texture(texture0, fragTexCoord) * colDiffuse;
    float luz = max(dot(normalize(fragNormal), normalize(vec3(0.4, 1.0, 0.3))), 0.0);
    finalColor = vec4(base.rgb * (0.35 + 0.8 * luz), base.a);
})";

static Model cargarCoche(Shader& shader) {
    std::string ruta = std::string(GetApplicationDirectory()) + "assets/roadster.glb";
    Model m = LoadModel(ruta.c_str());
    shader = LoadShaderFromMemory(VS_LUZ, FS_LUZ);
    for (int i = 0; i < m.materialCount; i++) m.materials[i].shader = shader;
    return m;
}

static void dibujarCoche(Model& modelo, const RigidBody& c) {
    Quaternion q{c.orientacion.x, c.orientacion.y, c.orientacion.z, c.orientacion.w};
    modelo.transform = MatrixMultiply(MatrixTranslate(OFFSET_MODELO.x, OFFSET_MODELO.y, OFFSET_MODELO.z),
                                      QuaternionToMatrix(q));
    DrawModel(modelo, aRaylib(c.posicion), 1.0f, WHITE);
}

// Todo lo que se ve en 3D, con la cámara que se le pase (pantalla o recuadro).
struct Escena {
    const Mundo& mundo;
    Model& coche;
    const Simulacion& sim;
    const Chorros& chorros;
};

static void dibujarEscena(const Escena& e, const Camera3D& camara) {
    ClearBackground({135, 180, 225, 255});
    BeginMode3D(camara);
    dibujarMundo(e.mundo);
    dibujarCoche(e.coche, e.sim.coche);
    dibujarChorros(e.chorros);  // al final: son semitransparentes
    EndMode3D();
}

// La vista lateral se pinta en su RenderTexture antes de dibujar la pantalla.
static void pintarRecuadro(Camaras& cam, const Escena& e) {
    if (!recuadroVisible(cam)) return;
    prepararRecuadro(cam);
    BeginTextureMode(cam.recuadro);
    dibujarEscena(e, cam.lateral);
    EndTextureMode();
}

static void dibujarHudConduccion(const Simulacion& s) {
    float kmh = length(s.coche.velocidad) * 3.6f;
    float altura = s.coche.posicion.y - SALIDA.y + 0.06f;  // ~0 con el coche apoyado en el suelo
    DrawRectangle(12, 12, 300, 110, Fade(BLACK, 0.55f));
    DrawText(TextFormat("Velocidad: %6.1f km/h", kmh), 24, 22, 20, RAYWHITE);
    DrawText(TextFormat("Aceleracion: %5.2f g", s.aceleracionG), 24, 50, 20, RAYWHITE);
    DrawText(TextFormat("Altura: %6.2f m", altura), 24, 78, 20, RAYWHITE);
}

static void dibujarHudPropulsion(const Propulsion& p) {
    float dv = deltaVRestante(p);
    DrawRectangle(12, 130, 300, 166, Fade(BLACK, 0.55f));
    DrawText("COPV / GAS FRIO", 24, 140, 18, SKYBLUE);
    DrawText(TextFormat("Presion: %6.0f bar", presionCOPV(p)), 24, 164, 20, RAYWHITE);
    DrawText(TextFormat("Gas: %6.1f kg", p.gas), 24, 190, 20, RAYWHITE);
    DrawText(TextFormat("Empuje: %6.1f kN", empujeTotal(p) / 1000.0f), 24, 216, 20, RAYWHITE);
    DrawText(TextFormat("Quedan: %5.2f s a tope", segundosRestantes(p)), 24, 242, 20, RAYWHITE);
    DrawText(TextFormat("Delta-v: %4.1f m/s (%3.0f km/h)", dv, dv * 3.6f), 24, 268, 20, RAYWHITE);
}

// (La fuente por defecto de raylib no tiene tildes: "SUCCION", no "SUCCIÓN".)
static void dibujarHudSuccion(const Simulacion& s) {
    const Succion& su = s.succion;
    float agarre = agarreG(su, s.coche, algunaRuedaEnContacto(s.ruedas));
    int alto = su.bug ? 142 : 116;
    DrawRectangle(12, 304, 300, alto, Fade(BLACK, 0.55f));
    DrawText(TextFormat("SUCCION: %s", su.encendida ? "ON" : "OFF"), 24, 314, 18, su.encendida ? LIME : GRAY);
    DrawText(TextFormat("ventiladores %3.0f%%", su.giro * 100), 170, 314, 18, LIGHTGRAY);
    DrawText(TextFormat("Delta P: %6.1f kPa", presionEfectiva(su) / 1000.0f), 24, 338, 20, RAYWHITE);
    DrawText(TextFormat("Fuerza: %6.1f kN", su.fuerza / 1000.0f), 24, 364, 20, RAYWHITE);
    DrawText(TextFormat("Agarre: %5.2f g", agarre), 24, 390, 20, RAYWHITE);
    if (su.bug) DrawText("BUG: signo invertido", 24, 416, 20, RED);
}

static const char* textoEstadoPID(EstadoPID estado) {
    switch (estado) {
        case EstadoPID::Actuando: return "actuando";
        case EstadoPID::Manual: return "manual (I/K/J/L/U/O)";
        case EstadoPID::Apoyado: return "en espera (ruedas)";
        default: return "";
    }
}

// Debajo del de succión (que mide 142 px con el modo bug a la vista).
static void dibujarHudPID(const Estabilizador& e) {
    const int y = 454;
    DrawRectangle(12, y, 300, 112, Fade(BLACK, 0.55f));
    DrawText(e.encendido ? "PID ON" : "PID OFF", 24, y + 10, 20, e.encendido ? GREEN : RED);
    DrawText(textoEstadoPID(e.estado), 110, y + 13, 16, LIGHTGRAY);
    DrawText(TextFormat("Kp %4.1f  Ki %4.2f  Kd %4.1f", e.cabeceo.Kp, e.cabeceo.Ki, e.cabeceo.Kd),
             24, y + 36, 20, RAYWHITE);
    DrawText(TextFormat("Error: %5.1f grados", e.inclinacion * RAD2DEG), 24, y + 62, 20, RAYWHITE);
    DrawText(TextFormat("cabeceo %+6.1f  alabeo %+6.1f", e.errorCabeceo * RAD2DEG, e.errorAlabeo * RAD2DEG),
             24, y + 88, 16, LIGHTGRAY);
}

// Ayuda de teclas, abajo a la izquierda (se oculta con H).
static void dibujarAyuda(const Camaras& cam) {
    int y = GetScreenHeight();
    DrawText("P PID on/off  T lanzamiento con giro  1/2 Kp  3/4 Ki  5/6 Kd  0 por defecto",
             12, y - 124, 18, RAYWHITE);
    DrawText(TextFormat("C camara (%s)  V recuadro  H ayuda  F11 pantalla completa", nombreModo(cam.modo)),
             12, y - 100, 18, RAYWHITE);
    DrawText("W/S acelerar/frenar  A/D girar  R reiniciar", 12, y - 76, 18, RAYWHITE);
    DrawText("ESPACIO principales  I/K cabeceo  J/L guinada  U/O alabeo", 12, y - 52, 18, RAYWHITE);
    DrawText("E succion  B modo bug (signo invertido)  G medio looping", 12, y - 28, 18, RAYWHITE);
}

static void dibujarHud(const Simulacion& s, const Camaras& cam, bool verAyuda) {
    dibujarHudConduccion(s);
    dibujarHudPropulsion(s.propulsion);
    dibujarHudSuccion(s);
    dibujarHudPID(s.estabilizador);
    if (verAyuda) dibujarAyuda(cam);
    DrawFPS(GetScreenWidth() - 90, 12);
}

// ---------------------------------------------------------------- ventana y cámaras

constexpr int ANCHO_VENTANA = 1280, ALTO_VENTANA = 720;

// F11: pantalla completa a 1920x1080, y vuelta a la ventana de 1280x720.
static void alternarPantallaCompleta() {
    if (IsWindowFullscreen()) {
        ToggleFullscreen();
        SetWindowSize(ANCHO_VENTANA, ALTO_VENTANA);
    } else {
        SetWindowSize(1920, 1080);
        ToggleFullscreen();
    }
}

// ¿Está pulsando alguna tecla de conducción o de toberas? (corta el giro de presentación)
static bool hayTeclaConduccion() {
    const int teclas[] = {KEY_W, KEY_A, KEY_S, KEY_D, KEY_SPACE,
                          KEY_I, KEY_K, KEY_J, KEY_L, KEY_U, KEY_O, KEY_T};
    for (int t : teclas)
        if (IsKeyDown(t)) return true;
    return false;
}

static void teclasDeVentana(Camaras& cam, bool& verAyuda) {
    if (IsKeyPressed(KEY_C)) siguienteModo(cam);
    if (IsKeyPressed(KEY_V)) cam.verRecuadro = !cam.verRecuadro;
    if (IsKeyPressed(KEY_H)) verAyuda = !verAyuda;
    if (IsKeyPressed(KEY_F11)) alternarPantallaCompleta();
}

// E enciende/apaga los ventiladores; B activa el "modo bug" para grabar el fallo.
static void teclasSuccion(Succion& s) {
    if (IsKeyPressed(KEY_E)) s.encendida = !s.encendida;
    if (IsKeyPressed(KEY_B)) s.bug = !s.bug;
}

// P enciende/apaga el PID; T lanza el coche girando; 1..6 ajustan ganancias; 0 las restaura.
static void teclasPID(Simulacion& s) {
    Estabilizador& e = s.estabilizador;
    if (IsKeyPressed(KEY_P)) e.encendido = !e.encendido;
    if (IsKeyPressed(KEY_T)) lanzarConGiro(s.coche);
    if (IsKeyPressed(KEY_ONE)) cambiarGanancias(e, -0.5f, 0, 0);
    if (IsKeyPressed(KEY_TWO)) cambiarGanancias(e, +0.5f, 0, 0);
    if (IsKeyPressed(KEY_THREE)) cambiarGanancias(e, 0, -0.1f, 0);
    if (IsKeyPressed(KEY_FOUR)) cambiarGanancias(e, 0, +0.1f, 0);
    if (IsKeyPressed(KEY_FIVE)) cambiarGanancias(e, 0, 0, -0.5f);
    if (IsKeyPressed(KEY_SIX)) cambiarGanancias(e, 0, 0, +0.5f);
    if (IsKeyPressed(KEY_ZERO)) gananciasPorDefecto(e);
}

// --------------------------------(GATO GIS00)-------------------------------- main

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(ANCHO_VENTANA, ALTO_VENTANA, "Roadster volador");

    Shader shader;
    Model coche = cargarCoche(shader);
    Mundo mundo = crearMundo();
    Simulacion sim = crearSimulacion();
    Chorros chorros;
    Camaras camaras = crearCamaras(sim.coche);
    Escena escena{mundo, coche, sim, chorros};
    bool verAyuda = true;

    float acumulador = 0;
    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_R)) {
            sim = reiniciarSimulacion(sim);
            empezarIntro(camaras, sim.coche);
        }
        if (IsKeyPressed(KEY_G)) {
            sim = prepararLooping(sim);
            camaras.introActiva = false;   // directo a la cámara que esté elegida
        }
        teclasDeVentana(camaras, verAyuda);
        teclasSuccion(sim.succion);
        teclasPID(sim);

        // Paso fijo: la física siempre avanza en trozos de DT, pase lo que pase con los FPS.
        float frame = std::fmin(GetFrameTime(), MAX_FRAME);
        acumulador += frame;
        Mandos mandos = leerMandos(sim.coche);
        while (acumulador >= DT) {
            pasoFisica(sim, mundo, mandos, DT);
            acumulador -= DT;
        }

        actualizarChorros(chorros, sim.propulsion, sim.coche, frame);
        actualizarCamaras(camaras, sim.coche, hayTeclaConduccion(), algunaRuedaEnContacto(sim.ruedas), frame);

        pintarRecuadro(camaras, escena);
        BeginDrawing();
        dibujarEscena(escena, camaras.principal);
        dibujarRecuadro(camaras);
        dibujarHud(sim, camaras, verAyuda);
        EndDrawing();
    }

    liberarCamaras(camaras);
    UnloadModel(coche);
    UnloadShader(shader);
    CloseWindow();
    return 0;
}
