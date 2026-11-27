// Roadster volador: bucle principal.
// La física avanza a paso fijo (1/120 s) y el render va a su ritmo.
// raylib solo se usa para ventana, render, cámara y teclado.
#include <cmath>
#include <string>
#include "raylib.h"
#include "raymath.h"
#include "physics/contacts.h"
#include "physics/rigidbody.h"
#include "physics/wheels.h"
#include "world.h"

constexpr float DT = 1.0f / 120.0f;         // paso de física fijo
constexpr float MAX_FRAME = 0.25f;          // evita la "espiral de la muerte"
constexpr Vec3 SALIDA = {0.0f, 0.6f, 0.0f}; // posición inicial del centro de masas
// El origen del GLB está a la altura del eje de las ruedas; el centro de masas, 10 cm más arriba.
constexpr Vector3 OFFSET_MODELO = {0.0f, -0.10f, 0.0f};

struct Simulacion {
    RigidBody coche;
    Ruedas ruedas;
    Vec3 velocidadAnterior;
    float aceleracionG = 0;  // filtrada para que el HUD sea legible
};

// --------------------------------(GATO GIS00)-------------------------------- física

static Simulacion crearSimulacion() {
    Simulacion s;
    s.coche = crearCuerpo(MASA_COCHE, TAMANO_COCHE, SALIDA);
    s.ruedas = crearRuedas();
    return s;
}

static void medirAceleracion(Simulacion& s, float dt) {
    float a = length(s.coche.velocidad - s.velocidadAnterior) / dt / GRAVEDAD;
    s.aceleracionG += (a - s.aceleracionG) * 0.05f;
    s.velocidadAnterior = s.coche.velocidad;
}

static void pasoFisica(Simulacion& s, const Mundo& mundo, const EntradaConduccion& e, float dt) {
    aplicarFuerza(s.coche, {0, -s.coche.masa * GRAVEDAD, 0});
    actualizarRuedas(s.ruedas, s.coche, mundo, e, dt);
    resolverContactosCarroceria(s.coche, mundo, dt);
    integrar(s.coche, dt);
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

// Cámara de persecución: detrás y por encima, siguiendo el rumbo del coche.
static void seguirCoche(Camera3D& cam, const RigidBody& c, float frame) {
    Vec3 adelante = direccionAMundo(c, {1, 0, 0});
    Vec3 plano = normalize(Vec3{adelante.x, 0, adelante.z});
    if (length(plano) < 0.1f) plano = {1, 0, 0};
    Vec3 deseada = c.posicion - plano * 9.0f + Vec3{0, 3.2f, 0};
    float k = 1.0f - std::exp(-5.0f * frame);
    cam.position = Vector3Lerp(cam.position, aRaylib(deseada), k);
    cam.target = aRaylib(c.posicion + Vec3{0, 0.6f, 0});
}

static void dibujarHud(const Simulacion& s) {
    float kmh = length(s.coche.velocidad) * 3.6f;
    float altura = s.coche.posicion.y - SALIDA.y + 0.06f;  // ~0 con el coche apoyado en el suelo
    DrawRectangle(12, 12, 260, 110, Fade(BLACK, 0.55f));
    DrawText(TextFormat("Velocidad: %6.1f km/h", kmh), 24, 22, 20, RAYWHITE);
    DrawText(TextFormat("Aceleracion: %5.2f g", s.aceleracionG), 24, 50, 20, RAYWHITE);
    DrawText(TextFormat("Altura: %6.2f m", altura), 24, 78, 20, RAYWHITE);
    DrawText("W/S acelerar/frenar  A/D girar  R reiniciar", 12, GetScreenHeight() - 28, 18, RAYWHITE);
    DrawFPS(GetScreenWidth() - 90, 12);
}

// --------------------------------(GATO GIS00)-------------------------------- main

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "Roadster volador");

    Shader shader;
    Model coche = cargarCoche(shader);
    Mundo mundo = crearMundo();
    Simulacion sim = crearSimulacion();
    Camera3D camara{{-9, 4, 0}, {0, 0.6f, 0}, {0, 1, 0}, 55.0f, CAMERA_PERSPECTIVE};

    float acumulador = 0;
    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_R)) sim = crearSimulacion();

        // Paso fijo: la física siempre avanza en trozos de DT, pase lo que pase con los FPS.
        float frame = std::fmin(GetFrameTime(), MAX_FRAME);
        acumulador += frame;
        EntradaConduccion entrada = leerTeclado(sim.coche);
        while (acumulador >= DT) {
            pasoFisica(sim, mundo, entrada, DT);
            acumulador -= DT;
        }

        seguirCoche(camara, sim.coche, frame);
        BeginDrawing();
        ClearBackground({135, 180, 225, 255});
        BeginMode3D(camara);
        dibujarMundo(mundo);
        dibujarCoche(coche, sim.coche);
        EndMode3D();
        dibujarHud(sim);
        EndDrawing();
    }

    UnloadModel(coche);
    UnloadShader(shader);
    CloseWindow();
    return 0;
}
