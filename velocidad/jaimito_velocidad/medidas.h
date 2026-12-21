#pragma once
// Cálculo de la distancia recorrida y del consumo del viaje (specs
// distancia-recorrida y consumo-combustible). Lógica pura, sin Arduino: el
// tiempo entra como parámetro en milisegundos y se prueba en el PC
// (test/test_medidas.cpp).
//
// Un "intervalo" es el tiempo entre dos ciclos consecutivos con velocidad Y
// caudal de aire válidos, separados como mucho MAX_ENTRE_LECTURAS_MS. El mismo
// intervalo suma kilómetros y litros, de modo que el consumo medio se calcula
// siempre sobre los mismos tramos (design.md, decisión 4).
#include <stdint.h>
#include <math.h>
#include "config.h"

// L/h = MAF * 3600 / (relación aire/combustible * densidad), corregido por
// los ajustes de combustible (suma de corto y largo plazo, en %).
inline double caudalCombustibleLh(double mafGs, double ajustePct)
{
    return mafGs * 3600.0 / (RELACION_AIRE_COMBUSTIBLE * DENSIDAD_GASOLINA_G_L) *
           (1.0 + ajustePct / 100.0);
}

struct Valor
{
    bool disponible;
    double valor;
};

class CalculoViaje
{
public:
    // Ajustes de combustible leídos en el instante t (suma de 06 y 07).
    void registrarAjustes(uint32_t t, double cortoPlazoPct, double largoPlazoPct)
    {
        ajustePct_ = cortoPlazoPct + largoPlazoPct;
        tAjuste_ = t;
        hayAjuste_ = true;
    }

    // Resultado de un ciclo de lectura (velocidad y caudal de aire) completado
    // en el instante t. Si falta alguna de las dos lecturas, el ciclo no sirve
    // de punto de partida ni de llegada de un intervalo.
    void registrarCiclo(uint32_t t, bool velocidadOk, double kmh, bool mafOk, double mafGs)
    {
        if (!mafOk)
            hayLh_ = false;
        if (!velocidadOk || !mafOk)
        {
            previo_.valido = false;
            fallos_++;
            return;
        }

        const bool ajustesVigentes = hayAjuste_ && (t - tAjuste_) < AJUSTES_VIGENCIA_MS;
        const double lh = caudalCombustibleLh(mafGs, ajustesVigentes ? ajustePct_ : 0.0);
        lhActual_ = lh;
        tLh_ = t;
        hayLh_ = true;

        if (previo_.valido && (t - previo_.t) > MAX_ENTRE_LECTURAS_MS)
            huecos_++;
        if (previo_.valido && (t - previo_.t) <= MAX_ENTRE_LECTURAS_MS)
        {
            sumaPeriodoMs_ += t - previo_.t;
            intervalos_++;
            const double dtS = (t - previo_.t) / 1000.0;
            const double dKm = (previo_.kmh + kmh) / 2.0 * dtS / 3600.0;
            const double dL = (previo_.lh + lh) / 2.0 * dtS / 3600.0;
            km_ += dKm;
            litros_ += dL;
            viajeKm_ += dKm;
            viajeLitros_ += dL;

            // Media móvil con factor de olvido: lo anterior pesa lambda = e^(-dt/tau)
            if (!hayFiltro_ || (t - tFiltro_) >= CADUCIDAD_INSTANTANEO_MS)
                fLitros_ = fKm_ = fTiempoS_ = 0.0; // datos demasiado viejos: se empieza de cero
            const double lambda = exp(-(double)(t - previo_.t) / (double)CONSTANTE_OLVIDO_MS);
            fLitros_ = fLitros_ * lambda + dL;
            fKm_ = fKm_ * lambda + dKm;
            fTiempoS_ = fTiempoS_ * lambda + dtS;
            tFiltro_ = t;
            hayFiltro_ = true;
        }
        previo_ = {true, t, kmh, lh};
    }

    // Se pierde la conexión: se conserva lo acumulado, pero la primera lectura
    // tras reconectar es un nuevo punto de partida.
    void perderConexion()
    {
        previo_.valido = false;
        hayLh_ = false;
    }

    // Diagnóstico: ciclos sin lectura válida, intervalos descartados por pasar de
    // MAX_ENTRE_LECTURAS_MS, intervalos sumados y su periodo medio (ms)
    uint32_t fallos() const { return fallos_; }
    uint32_t huecos() const { return huecos_; }
    uint32_t intervalos() const { return intervalos_; }
    uint32_t periodoMedioMs() const { return intervalos_ ? sumaPeriodoMs_ / intervalos_ : 0; }

    // Acumulados guardados: se restauran al arrancar y el cálculo continúa desde
    // ellos (specs persistencia-acumulados y reinicio-acumulados).
    void restaurar(double km, double litros)
    {
        km_ = km;
        litros_ = litros;
    }

    // Puesta a cero de km y litros acumulados; el filtro del instantáneo no cambia
    void reiniciar()
    {
        km_ = 0.0;
        litros_ = 0.0;
    }

    double km() const { return km_; }
    double litros() const { return litros_; }

    // Caudal de combustible del último ciclo válido (L/h).
    Valor caudalLh(uint32_t ahora) const
    {
        if (!hayLh_ || (ahora - tLh_) > MAX_ENTRE_LECTURAS_MS)
            return {false, 0.0};
        return {true, lhActual_};
    }

    // Consumo instantáneo en L/h suavizado con la media móvil con factor de
    // olvido (constante de tiempo CONSTANTE_OLVIDO_MS): litros filtrados /
    // tiempo filtrado. No disponible si el último intervalo válido tiene
    // CADUCIDAD_INSTANTANEO_MS o más.
    Valor instantaneoLh(uint32_t ahora) const
    {
        if (!hayFiltro_ || (ahora - tFiltro_) >= CADUCIDAD_INSTANTANEO_MS || fTiempoS_ <= 0.0)
            return {false, 0.0};
        return {true, fLitros_ / (fTiempoS_ / 3600.0)};
    }

    // Km y litros del viaje en curso (desde el encendido): no se restauran ni
    // se ponen a cero con los acumulados.
    double viajeKm() const { return viajeKm_; }
    double viajeLitros() const { return viajeLitros_; }

    // Consumo medio del viaje (L/100 km), una vez recorridos KM_MINIMOS_MEDIO.
    Valor medio() const
    {
        if (viajeKm_ < KM_MINIMOS_MEDIO)
            return {false, 0.0};
        return {true, 100.0 * viajeLitros_ / viajeKm_};
    }

    // Capacidad del depósito menos los litros acumulados, sin bajar de 0
    double gasolinaDisponible() const
    {
        return litros_ < CAPACIDAD_DEPOSITO_L ? CAPACIDAD_DEPOSITO_L - litros_ : 0.0;
    }

private:
    struct Previo
    {
        bool valido;
        uint32_t t;
        double kmh;
        double lh;
    };
    double km_ = 0.0;
    double litros_ = 0.0;
    double viajeKm_ = 0.0;
    double viajeLitros_ = 0.0;
    uint32_t fallos_ = 0, huecos_ = 0, intervalos_ = 0, sumaPeriodoMs_ = 0;
    Previo previo_ = {false, 0, 0.0, 0.0};

    double ajustePct_ = 0.0;
    uint32_t tAjuste_ = 0;
    bool hayAjuste_ = false;

    double lhActual_ = 0.0;
    uint32_t tLh_ = 0;
    bool hayLh_ = false;

    // Acumulados con factor de olvido (litros, km y segundos) y fin del último intervalo
    double fLitros_ = 0.0, fKm_ = 0.0, fTiempoS_ = 0.0;
    uint32_t tFiltro_ = 0;
    bool hayFiltro_ = false;
};
