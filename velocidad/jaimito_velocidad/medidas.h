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

struct ConsumoInstantaneo
{
    enum Tipo : uint8_t { NO_DISPONIBLE, L_100KM, L_H };
    Tipo tipo;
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
            ventana_[pos_] = {t, dtS, dL, dKm};
            pos_ = (pos_ + 1) % TAM_VENTANA;
            if (n_ < TAM_VENTANA)
                n_++;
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

    double km() const { return km_; }
    double litros() const { return litros_; }

    // Caudal de combustible del último ciclo válido (L/h).
    Valor caudalLh(uint32_t ahora) const
    {
        if (!hayLh_ || (ahora - tLh_) > MAX_ENTRE_LECTURAS_MS)
            return {false, 0.0};
        return {true, lhActual_};
    }

    // Consumo sobre los últimos VENTANA_INSTANTANEO_MS: 100 * litros / km, o L/h
    // si la velocidad media es inferior a VELOCIDAD_MINIMA_L100_KMH.
    ConsumoInstantaneo instantaneo(uint32_t ahora) const
    {
        double dtS = 0, dL = 0, dKm = 0;
        for (uint8_t i = 0; i < n_; i++)
        {
            // Solo intervalos que terminan dentro de la ventana, para que ésta
            // abarque VENTANA_INSTANTANEO_MS y no un intervalo más
            if ((ahora - ventana_[i].t) >= VENTANA_INSTANTANEO_MS)
                continue;
            dtS += ventana_[i].dtS;
            dL += ventana_[i].dL;
            dKm += ventana_[i].dKm;
        }
        if (dtS <= 0.0)
            return {ConsumoInstantaneo::NO_DISPONIBLE, 0.0};
        const double velMedia = dKm / (dtS / 3600.0);
        if (velMedia < VELOCIDAD_MINIMA_L100_KMH)
            return {ConsumoInstantaneo::L_H, dL / (dtS / 3600.0)};
        return {ConsumoInstantaneo::L_100KM, 100.0 * dL / dKm};
    }

    // Consumo medio del viaje (L/100 km), una vez recorridos KM_MINIMOS_MEDIO.
    Valor medio() const
    {
        if (km_ < KM_MINIMOS_MEDIO)
            return {false, 0.0};
        return {true, 100.0 * litros_ / km_};
    }

private:
    struct Previo
    {
        bool valido;
        uint32_t t;
        double kmh;
        double lh;
    };
    struct Tramo
    {
        uint32_t t; // instante final del intervalo
        double dtS;
        double dL;
        double dKm;
    };
    static const uint8_t TAM_VENTANA = 16;

    double km_ = 0.0;
    double litros_ = 0.0;
    uint32_t fallos_ = 0, huecos_ = 0, intervalos_ = 0, sumaPeriodoMs_ = 0;
    Previo previo_ = {false, 0, 0.0, 0.0};

    double ajustePct_ = 0.0;
    uint32_t tAjuste_ = 0;
    bool hayAjuste_ = false;

    double lhActual_ = 0.0;
    uint32_t tLh_ = 0;
    bool hayLh_ = false;

    Tramo ventana_[TAM_VENTANA];
    uint8_t pos_ = 0;
    uint8_t n_ = 0;
};
