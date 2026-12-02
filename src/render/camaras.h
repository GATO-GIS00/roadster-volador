// Cámaras para grabar: giro de presentación, persecución, vista lateral,
// cámara fija (la de siempre) y el recuadro lateral (picture-in-picture).
// Solo leen el estado del coche; no tocan la física.
#pragma once
#include "raylib.h"
#include "physics/rigidbody.h"

enum class ModoCamara { Persecucion, Lateral, Fija };

// Dónde está la cámara y adónde mira, RELATIVO al coche. Se guarda entre frames
// y es lo que se suaviza: así la cámara no se retrasa aunque el coche vaya rápido.
struct Desfase {
    Vec3 pos;
    Vec3 obj;
};

struct Camaras {
    Camera3D principal{};          // la que llena la pantalla
    Camera3D lateral{};            // la del recuadro
    Desfase desfasePrincipal;
    Desfase desfaseLateral;
    ModoCamara modo = ModoCamara::Persecucion;

    bool introActiva = true;       // giro de presentación en marcha
    float tiempoIntro = 0;         // s desde que empezó el giro
    Vec3 rumbo{1, 0, 0};           // hacia dónde mira el coche (suavizado, horizontal)
    Vec3 arriba{0, 1, 0};          // "arriba" para la persecución: el del coche si va
                                   // pegado a una pared o al techo, el del mundo si no

    bool verRecuadro = true;
    RenderTexture2D recuadro{};    // aquí se pinta la vista lateral
};

Camaras crearCamaras(const RigidBody& coche);

// Giro de 3 s alrededor del coche (al arrancar y al reiniciar con R).
void empezarIntro(Camaras& cam, const RigidBody& coche);

// Tecla C: persecución -> lateral -> fija -> persecución...
void siguienteModo(Camaras& cam);
const char* nombreModo(ModoCamara modo);

// Mueve las cámaras un frame. "conduciendo" corta el giro de presentación.
// "apoyado": el coche toca alguna superficie (suelo, pared o techo del túnel).
void actualizarCamaras(Camaras& cam, const RigidBody& coche, bool conduciendo, bool apoyado, float dt);

// ¿Se ve el recuadro? (activado con V y sin el giro de presentación en marcha)
bool recuadroVisible(const Camaras& cam);

// Recuadro: crea el RenderTexture de 1/4 de pantalla (y lo rehace si cambia el tamaño).
void prepararRecuadro(Camaras& cam);
void dibujarRecuadro(const Camaras& cam);
void liberarCamaras(Camaras& cam);
