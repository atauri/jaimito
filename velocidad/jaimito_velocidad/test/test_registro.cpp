// Test en el PC del registro guardado (registro.h), tareas 1.1 y 1.2.
// Compilar y ejecutar:  g++ -std=c++11 -o test_registro test_registro.cpp && ./test_registro
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include "../registro.h"

static bool cerca(double a, double b, double tol = 1e-9) { return std::fabs(a - b) < tol; }

int main()
{
    static_assert(sizeof(Registro) == 16, "el registro debe ocupar 16 bytes, sin relleno");

    {   // Ida y vuelta: los valores vuelven iguales (a la precisión de metros y mililitros)
        const Registro r = empaquetarRegistro(320.123, 12.5);
        double km = -1, l = -1;
        assert(desempaquetarRegistro(r, &km, &l));
        assert(cerca(km, 320.123) && cerca(l, 12.5));
    }
    {   // La conversión redondea: 12,3456 km -> 12346 m
        const Registro r = empaquetarRegistro(12.3456, 0.0004);
        assert(r.metros == 12346);
        assert(r.mililitros == 0); // 0,4 mL se redondea a 0
        assert(empaquetarRegistro(0.0, 0.0006).mililitros == 1);
    }
    {   // Cero, negativos y no numéricos -> 0; enormes -> máximo
        assert(empaquetarRegistro(0.0, 0.0).metros == 0);
        assert(empaquetarRegistro(-5.0, -1.0).metros == 0);
        assert(empaquetarRegistro(NAN, NAN).mililitros == 0);
        assert(empaquetarRegistro(1e12, 1e12).metros == 4294967295u);
    }

    // ---------- 1.2 Validación ----------
    {   // Versión distinta: se descarta
        Registro r = empaquetarRegistro(10.0, 1.0);
        r.version = REGISTRO_VERSION + 1;
        r.control = controlRegistro(r.version, r.metros, r.mililitros); // control válido, versión no
        double km = 7, l = 7;
        assert(!desempaquetarRegistro(r, &km, &l));
    }
    {   // Suma de control incorrecta (dato dañado): cualquier campo alterado
        Registro base = empaquetarRegistro(10.0, 1.0);
        double km = 0, l = 0;

        Registro r = base;
        r.metros ^= 1;
        assert(!desempaquetarRegistro(r, &km, &l));

        r = base;
        r.mililitros ^= 0x8000;
        assert(!desempaquetarRegistro(r, &km, &l));

        r = base;
        r.control ^= 1;
        assert(!desempaquetarRegistro(r, &km, &l));
    }
    {   // Un registro a cero (memoria borrada) no es válido: la suma de control no cuadra
        Registro r;
        std::memset(&r, 0, sizeof r);
        double km, l;
        assert(!desempaquetarRegistro(r, &km, &l));
        // y uno relleno de 0xFF (flash borrada) tampoco
        std::memset(&r, 0xFF, sizeof r);
        assert(!desempaquetarRegistro(r, &km, &l));
    }
    {   // Un registro con los acumulados a cero sí es válido (tras la puesta a cero)
        const Registro r = empaquetarRegistro(0.0, 0.0);
        double km = 1, l = 1;
        assert(desempaquetarRegistro(r, &km, &l));
        assert(km == 0.0 && l == 0.0);
    }

    std::puts("OK: registro.h");
    return 0;
}
