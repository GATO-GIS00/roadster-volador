// Controlador PID genérico: u = Kp·e + Ki·∫e·dt + Kd·de/dt
// Con anti-windup (la integral no crece sin límite) y salida saturada.
#pragma once

struct PID {
    float Kp = 0, Ki = 0, Kd = 0;
    float integral = 0;          // ∫e·dt acumulada
    float errorPrevio = 0;       // para la derivada
    bool primeraVez = true;      // sin error previo: la derivada sería un pico falso
    float integralMax = 1.0f;    // anti-windup: |∫e·dt| nunca pasa de aquí
    float salidaMax = 1.0f;      // saturación: |u| nunca pasa de aquí
};

// Un paso del PID: devuelve u para este error.
float actualizarPID(PID& pid, float error, float dt);

// Olvida la integral y el error previo (p. ej. al volver a tomar el mando).
void reiniciarPID(PID& pid);
