#pragma once
// Cuándo guardar los acumulados: una sola vez por parada (design.md, decisión
// 2). Lógica pura, sin Arduino: se prueba en el PC (test/test_persistencia.cpp).
//
// La marca "guardado en esta parada" se enciende al intentar la escritura, tenga
// éxito o no: un fallo se reintenta en la siguiente parada, no en cada lectura.
class Persistencia
{
public:
    // Llamar con cada lectura de velocidad. Devuelve true si hay que guardar ahora.
    bool registrarVelocidad(bool valida, double kmh)
    {
        if (!valida)
            return false; // sin lectura válida no se considera parado
        if (kmh > 0.0)
        {
            guardadoEnParada_ = false; // se mueve: la próxima parada vuelve a guardar
            return false;
        }
        if (guardadoEnParada_)
            return false;
        guardadoEnParada_ = true;
        return true;
    }

    // Tras poner a cero se guarda al instante, así que esta parada ya está guardada
    void marcarGuardado() { guardadoEnParada_ = true; }

private:
    bool guardadoEnParada_ = false;
};
