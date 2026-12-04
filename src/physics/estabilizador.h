// Estabilizador de actitud: 3 PID que mueven las 6 toberas de actitud para
// que el coche se quede plano en el aire.
//  - Cabeceo y alabeo: error = ángulo entre el "arriba" del coche y el del mundo.
//  - Guiñada: no hay ángulo bueno ni malo, solo se frena el giro (error = -ω).
// Las válvulas solo abren o cierran (2000 N o nada), así que la salida del PID
// (-1..1) se convierte en pulsos: u = 0,3 -> abierta el 30 % de los pasos.
#pragma once
#include "physics/pid.h"
#include "physics/propulsion.h"

// Valores buenos por defecto (tecla 0) para cabeceo y alabeo.
constexpr float KP_DEFECTO = 3.0f;    // por radián de error
constexpr float KI_DEFECTO = 0.1f;
constexpr float KD_DEFECTO = 3.0f;    // por rad/s
constexpr float KP_GUINADA = 2.0f;    // freno de guiñada (fijo): u = 2·(-ω)

enum class EstadoPID { Apagado, Actuando, Manual, Apoyado };

struct Estabilizador {
    bool encendido = false;
    PID cabeceo, alabeo, guinada;
    float pulsos[3] = {0, 0, 0};   // acumuladores de la modulación (cabeceo, alabeo, guiñada)
    float errorCabeceo = 0;        // rad
    float errorAlabeo = 0;         // rad
    float inclinacion = 0;         // rad: ángulo total con la vertical (para el HUD)
    EstadoPID estado = EstadoPID::Apagado;
};

Estabilizador crearEstabilizador();

// Si toca, sustituye cabeceo/alabeo/guiñada de los mandos por lo que pide el PID.
// Solo actúa encendido, en el aire y sin que el piloto pulse I/K/J/L/U/O.
void estabilizar(Estabilizador& e, const RigidBody& coche, bool enAire,
                 MandosPropulsion& mandos, float dt);

// Borra integral, error previo y pulsos (conserva on/off y ganancias).
void reiniciarEstabilizador(Estabilizador& e);

// Teclas 1..6: suma (o resta) a Kp, Ki y Kd de cabeceo y alabeo. Nunca bajan de 0.
void cambiarGanancias(Estabilizador& e, float dKp, float dKi, float dKd);

// Tecla 0.
void gananciasPorDefecto(Estabilizador& e);

// Tecla T: salto vertical + impulso angular fijo, para repetir siempre la misma toma.
void lanzarConGiro(RigidBody& coche);
