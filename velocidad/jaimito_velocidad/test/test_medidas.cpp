// Test en el PC del cálculo de distancia y consumo (medidas.h), tareas 2.1-2.2 y
// 3.1-3.4. Cada bloque reproduce un escenario de las specs distancia-recorrida
// y consumo-combustible.
// Compilar y ejecutar:  g++ -std=c++11 -o test_medidas test_medidas.cpp && ./test_medidas
#include <cassert>
#include <cmath>
#include <cstdio>
#include "../medidas.h"

static bool cerca(double a, double b, double tol = 1e-6) { return std::fabs(a - b) < tol; }

// Caudal de aire que da `lh` litros/hora sin corrección
static double mafPara(double lh) { return lh * RELACION_AIRE_COMBUSTIBLE * DENSIDAD_GASOLINA_G_L / 3600.0; }

int main()
{
    // ---------- 2.1 Distancia: integración trapezoidal ----------
    {   // Velocidad constante: 80 km/h durante 1 s -> 0,0222 km
        CalculoViaje v;
        v.registrarCiclo(0, true, 80, true, 6);
        v.registrarCiclo(1000, true, 80, true, 6);
        assert(cerca(v.km(), 80.0 / 3600.0));
        assert(cerca(v.km(), 0.0222, 5e-5));
    }
    {   // Aceleración: 40 -> 50 km/h en 1 s -> 0,0125 km
        CalculoViaje v;
        v.registrarCiclo(0, true, 40, true, 6);
        v.registrarCiclo(1000, true, 50, true, 6);
        assert(cerca(v.km(), 0.0125, 1e-9));
    }
    {   // Tiempo real: 1,4 s en lugar de 1 s
        CalculoViaje v;
        v.registrarCiclo(0, true, 80, true, 6);
        v.registrarCiclo(1400, true, 80, true, 6);
        assert(cerca(v.km(), 80.0 * 1.4 / 3600.0));
    }
    {   // Vehículo parado: no suma distancia
        CalculoViaje v;
        v.registrarCiclo(0, true, 0, true, 2);
        v.registrarCiclo(1000, true, 0, true, 2);
        assert(v.km() == 0.0);
    }
    {   // Inicio del viaje
        CalculoViaje v;
        assert(v.km() == 0.0 && v.litros() == 0.0);
    }

    // ---------- 2.2 Descarte de intervalos y pausa sin conexión ----------
    {   // Lectura fallida entre dos válidas: ese intervalo no suma y la siguiente
        // lectura válida es el nuevo punto de partida
        CalculoViaje v;
        v.registrarCiclo(0, true, 80, true, 6);
        v.registrarCiclo(1000, false, 0, true, 6); // velocidad fallida
        v.registrarCiclo(2000, true, 80, true, 6); // nuevo punto de partida
        assert(v.km() == 0.0);
        v.registrarCiclo(3000, true, 80, true, 6); // intervalo (2000, 3000) válido
        assert(cerca(v.km(), 80.0 / 3600.0));
    }
    {   // Caudal de aire fallido: tampoco suma distancia (intervalo único)
        CalculoViaje v;
        v.registrarCiclo(0, true, 80, true, 6);
        v.registrarCiclo(1000, true, 80, false, 0);
        v.registrarCiclo(2000, true, 80, true, 6);
        assert(v.km() == 0.0 && v.litros() == 0.0);
    }
    {   // Separación: más de 3 s no suma; exactamente 3 s sí
        CalculoViaje v;
        v.registrarCiclo(0, true, 80, true, 6);
        v.registrarCiclo(3001, true, 80, true, 6);
        assert(v.km() == 0.0);
        CalculoViaje w;
        w.registrarCiclo(0, true, 80, true, 6);
        w.registrarCiclo(3000, true, 80, true, 6);
        assert(cerca(w.km(), 80.0 * 3.0 / 3600.0));
    }
    {   // Pérdida y recuperación: se conserva lo acumulado y el hueco no suma
        CalculoViaje v;
        v.registrarCiclo(0, true, 80, true, 6);
        v.registrarCiclo(1000, true, 80, true, 6);
        const double antes = v.km();
        assert(antes > 0);
        v.perderConexion();
        v.registrarCiclo(2000, true, 80, true, 6); // primera lectura tras reconectar
        assert(v.km() == antes);
        v.registrarCiclo(3000, true, 80, true, 6);
        assert(cerca(v.km(), antes + 80.0 / 3600.0));
    }

    // ---------- 3.1 Caudal de combustible ----------
    assert(cerca(caudalCombustibleLh(6.0, 0.0), 1.97, 0.005)); // 1,97 L/h sin corrección
    assert(cerca(caudalCombustibleLh(6.0, 5.0), 2.07, 0.005)); // 2,07 L/h con +5 %
    {   // Ajustes recientes (< 15 s): corrigen; ajustes antiguos: no
        CalculoViaje v;
        v.registrarAjustes(0, 3.0, 2.0); // suma +5 %
        v.registrarCiclo(14999, true, 50, true, 6);
        assert(cerca(v.caudalLh(14999).valor, caudalCombustibleLh(6.0, 5.0)));
        CalculoViaje w;
        w.registrarAjustes(0, 3.0, 2.0);
        w.registrarCiclo(15000, true, 50, true, 6); // edad 15 s: ya no vigentes
        assert(cerca(w.caudalLh(15000).valor, caudalCombustibleLh(6.0, 0.0)));
        CalculoViaje x; // sin ajustes
        x.registrarCiclo(1000, true, 50, true, 6);
        assert(cerca(x.caudalLh(1000).valor, caudalCombustibleLh(6.0, 0.0)));
    }
    {   // Caudal disponible solo con una lectura reciente y válida
        CalculoViaje v;
        assert(!v.caudalLh(0).disponible);
        v.registrarCiclo(1000, true, 50, true, 6);
        assert(v.caudalLh(1500).disponible);
        assert(!v.caudalLh(4500).disponible); // más de 3 s
        v.registrarCiclo(5000, true, 50, false, 0);
        assert(!v.caudalLh(5000).disponible);
    }

    // ---------- 3.2 Litros acumulados ----------
    {   // 1 s a 2 L/h suma 0,00056 L
        CalculoViaje v;
        v.registrarCiclo(0, true, 50, true, mafPara(2.0));
        v.registrarCiclo(1000, true, 50, true, mafPara(2.0));
        assert(cerca(v.litros(), 2.0 / 3600.0, 1e-9));
        assert(cerca(v.litros(), 0.00056, 5e-6));
    }
    {   // Caudal medio del intervalo: media de los dos extremos
        CalculoViaje v;
        v.registrarCiclo(0, true, 50, true, mafPara(2.0));
        v.registrarCiclo(1000, true, 50, true, mafPara(4.0));
        assert(cerca(v.litros(), 3.0 / 3600.0, 1e-9));
    }
    {   // Intervalo descartado: ni litros ni km
        CalculoViaje v;
        v.registrarCiclo(0, true, 50, true, mafPara(2.0));
        v.registrarCiclo(1000, false, 0, true, mafPara(2.0));
        assert(v.litros() == 0.0 && v.km() == 0.0);
    }
    {   // La pérdida de conexión conserva los litros
        CalculoViaje v;
        v.registrarCiclo(0, true, 50, true, mafPara(2.0));
        v.registrarCiclo(1000, true, 50, true, mafPara(2.0));
        const double antes = v.litros();
        v.perderConexion();
        v.registrarCiclo(9000, true, 50, true, mafPara(2.0));
        assert(v.litros() == antes);
    }

    // ---------- 3.3 Consumo instantáneo en L/h (media móvil con factor de olvido) ----------
    {   // Régimen constante: 5,4 L/h, sea cual sea el filtro, también a baja velocidad
        CalculoViaje v;
        for (int i = 0; i <= 30; i++)
            v.registrarCiclo(i * 1000, true, 72, true, mafPara(5.4));
        const Valor c = v.instantaneoLh(30000);
        assert(c.disponible && cerca(c.valor, 5.4, 1e-9));
    }
    {   // Parado o casi parado: sigue siendo L/h
        CalculoViaje v;
        for (int i = 0; i <= 5; i++)
            v.registrarCiclo(i * 1000, true, 2, true, mafPara(0.8));
        const Valor c = v.instantaneoLh(5000);
        assert(c.disponible && cerca(c.valor, 0.8, 1e-9));
    }
    {   // Sin intervalos válidos: no disponible
        CalculoViaje v;
        assert(!v.instantaneoLh(0).disponible);
        v.registrarCiclo(0, true, 72, true, mafPara(5.4));
        assert(!v.instantaneoLh(0).disponible); // un solo ciclo
        v.registrarCiclo(1000, true, 72, true, mafPara(5.4));
        assert(v.instantaneoLh(1000).disponible);
        // sin ciclos nuevos durante CADUCIDAD_INSTANTANEO_MS deja de estar disponible
        assert(v.instantaneoLh(5999).disponible);
        assert(!v.instantaneoLh(6000).disponible);
    }
    {   // Cambio de régimen: de 5,4 a 7,2 L/h
        CalculoViaje v;
        for (int i = 0; i <= 30; i++)
            v.registrarCiclo(i * 1000, true, 72, true, mafPara(5.4));
        for (int i = 31; i <= 35; i++) // 5 s = dos constantes de tiempo (tau = 2,5 s)
            v.registrarCiclo(i * 1000, true, 72, true, mafPara(7.2));
        const double tras5s = v.instantaneoLh(35000).valor;
        // el filtro ha recorrido ~86 % del salto (6,96 ideal; algo menos por el retraso del primer tramo)
        assert(tras5s > 6.8 && tras5s < 7.0);
        for (int i = 36; i <= 65; i++) // 30 s más: ya está en el nuevo régimen
            v.registrarCiclo(i * 1000, true, 72, true, mafPara(7.2));
        assert(cerca(v.instantaneoLh(65000).valor, 7.2, 0.01));
    }
    {   // El resultado queda entre el régimen anterior y el nuevo
        CalculoViaje v;
        v.registrarCiclo(0, true, 72, true, mafPara(5.4));
        v.registrarCiclo(1000, true, 72, true, mafPara(5.4));
        v.registrarCiclo(2000, true, 72, true, mafPara(7.2));
        v.registrarCiclo(3000, true, 72, true, mafPara(7.2));
        const double a = v.instantaneoLh(3000).valor;
        assert(a > 5.4 && a < 7.2);
    }
    {   // Tras un hueco largo se empieza de cero y no arrastra el régimen anterior
        CalculoViaje v;
        for (int i = 0; i <= 5; i++)
            v.registrarCiclo(i * 1000, true, 72, true, mafPara(5.4));
        v.registrarCiclo(26000, true, 72, true, mafPara(7.2));
        v.registrarCiclo(27000, true, 72, true, mafPara(7.2));
        assert(cerca(v.instantaneoLh(27000).valor, 7.2, 1e-9));
    }
    // ---------- 3.4 Consumo medio del viaje ----------
    {   // 100 km/h a 8 L/h = 8 L/100 km; 3 min = 5 km y 0,4 L
        CalculoViaje v;
        assert(!v.medio().disponible);
        for (int i = 0; i <= 180; i++)
            v.registrarCiclo(i * 1000, true, 100, true, mafPara(8.0));
        assert(cerca(v.km(), 5.0, 1e-9));
        assert(cerca(v.litros(), 0.4, 1e-9));
        assert(v.medio().disponible && cerca(v.medio().valor, 8.0, 1e-9));
    }
    {   // Inicio del viaje: menos de 0,1 km -> no disponible
        CalculoViaje v;
        for (int i = 0; i <= 3; i++) // 3 s a 100 km/h = 0,0833 km
            v.registrarCiclo(i * 1000, true, 100, true, mafPara(8.0));
        assert(v.km() < KM_MINIMOS_MEDIO);
        assert(!v.medio().disponible);
    }
    {   // Los fallos no desvían el cociente: litros y km salen de los mismos tramos
        CalculoViaje v;
        for (int i = 0; i <= 180; i++)
        {
            const bool falla = (i % 7 == 3);
            v.registrarCiclo(i * 1000, !falla, 100, true, mafPara(8.0));
        }
        assert(v.km() > 0.1);
        assert(cerca(v.medio().valor, 8.0, 1e-9));
    }

    // ---------- Acumulados guardados: restaurar y poner a cero (tarea 1.3) ----------
    {   // Lo nuevo se suma a lo restaurado; el medio solo usa el viaje
        CalculoViaje v;
        v.restaurar(320.0, 25.6);
        assert(cerca(v.km(), 320.0) && cerca(v.litros(), 25.6));
        assert(v.viajeKm() == 0.0 && v.viajeLitros() == 0.0);
        assert(!v.medio().disponible); // el viaje aún no ha empezado
        for (int i = 0; i <= 3; i++) // 3 s a 100 km/h y 8 L/h
            v.registrarCiclo(i * 1000, true, 100, true, mafPara(8.0));
        assert(cerca(v.km(), 320.0 + 3.0 * 100.0 / 3600.0, 1e-9));
        assert(cerca(v.litros(), 25.6 + 3.0 * 8.0 / 3600.0, 1e-9));
        assert(!v.medio().disponible); // 0,083 km de viaje
    }
    {   // El consumo medio es solo del viaje, no de lo acumulado
        CalculoViaje v;
        v.restaurar(100.0, 10.0); // 10 L/100 km
        for (int i = 0; i <= 180; i++) // 5 km a 8 L/100 km
            v.registrarCiclo(i * 1000, true, 100, true, mafPara(8.0));
        assert(cerca(v.medio().valor, 8.0, 1e-6));
        assert(cerca(v.km(), 105.0, 1e-6) && cerca(v.litros(), 10.4, 1e-6));
    }
    {   // Poner a cero: km y litros acumulados a 0; el viaje no cambia
        CalculoViaje v;
        v.restaurar(320.0, 25.6);
        for (int i = 0; i <= 180; i++)
            v.registrarCiclo(i * 1000, true, 100, true, mafPara(8.0));
        v.reiniciar();
        assert(v.km() == 0.0 && v.litros() == 0.0);
        assert(cerca(v.viajeKm(), 5.0, 1e-9) && cerca(v.medio().valor, 8.0, 1e-9));
    }

    // ---------- Gasolina disponible ----------
    {
        CalculoViaje v;
        assert(cerca(v.gasolinaDisponible(), 40.0));
        v.restaurar(100.0, 11.5);
        assert(cerca(v.gasolinaDisponible(), 28.5));
        v.restaurar(500.0, 42.3); // más de la capacidad
        assert(v.gasolinaDisponible() == 0.0);
        v.reiniciar(); // repostaje
        assert(cerca(v.gasolinaDisponible(), 40.0));
    }

    std::puts("OK: medidas.h");
    return 0;
}
