#include "physics/pid.h"
#include <algorithm>

static float limitar(float x, float maximo) {
    return std::clamp(x, -maximo, maximo);
}

// Anti-windup: si el actuador está saturado mucho rato, la integral seguiría
// creciendo y luego tardaría una eternidad en "descargarse" (sobreoscilación).
// Limitándola, nunca acumula más de lo que se puede corregir.
static void acumularIntegral(PID& pid, float error, float dt) {
    pid.integral = limitar(pid.integral + error * dt, pid.integralMax);
}

static float derivar(PID& pid, float error, float dt) {
    float d = pid.primeraVez ? 0.0f : (error - pid.errorPrevio) / dt;
    pid.errorPrevio = error;
    pid.primeraVez = false;
    return d;
}

float actualizarPID(PID& pid, float error, float dt) {
    acumularIntegral(pid, error, dt);
    float derivada = derivar(pid, error, dt);
    float u = pid.Kp * error + pid.Ki * pid.integral + pid.Kd * derivada;
    return limitar(u, pid.salidaMax);
}

void reiniciarPID(PID& pid) {
    pid.integral = 0;
    pid.errorPrevio = 0;
    pid.primeraVez = true;
}
