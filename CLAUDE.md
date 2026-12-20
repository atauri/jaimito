# Cómo trabajar en este proyecto

Idioma: español, en el código, los comentarios, los artefactos OpenSpec y los mensajes de commit.

## OpenSpec: trabajar en pasos cortos y revisados

El usuario quiere ir rellenando los artefactos **poco a poco y juntos**, no recibirlos de golpe.

### Ritmo

- Crea los artefactos de uno en uno: proposal, specs, design, tasks. Para al terminar cada uno.
- Dentro de cada fichero, **escribe una sola sección y para** para que el usuario la revise antes de seguir con la siguiente.
- **Nunca más de 5 párrafos** de texto nuevo antes de parar y esperar la revisión (las listas y las tablas cuentan como un párrafo cada una).
- Tras cada sección, resume en 2-3 líneas lo que has escrito y qué queda por decidir. No sigas hasta que el usuario lo apruebe o lo corrija.

### Preguntar antes de escribir

No rellenes huecos con suposiciones. Pregunta primero, con un máximo de 3 preguntas a la vez, y espera las respuestas. Hay dos temas en los que hay que preguntar siempre, aunque parezcan obvios:

1. **Stack tecnológico.** Antes de escribir un `design.md` o cualquier requisito que dependa de la tecnología, pregunta qué placa, librerías, fuentes, protocolos o herramientas se usan o se prefieren. No deduzcas el stack de lo que ya hay en el repositorio sin confirmarlo.
2. **Interfaz.** Antes de escribir los requisitos de una capacidad, pregunta qué elementos de la interfaz se asocian a cada requisito: qué dato se muestra, dónde, con qué unidad, colores y tamaño, y qué ocurre cuando el dato no está disponible. Si hay diseño en Figma, pregunta qué frame corresponde a cada requisito y no lo deduzcas solo.

Además, pregunta cuando falte cualquier dato que cambie lo que vas a escribir (unidades, valores límite, comportamiento ante fallos).

### Qué escribir

- Versiones cortas primero; se amplían después si el usuario lo pide. Mejor 3 requisitos revisados que 10 sin revisar.
- Un requisito por comportamiento, con escenarios breves y verificables (WHEN / THEN).
- Tareas pequeñas, cada una con su verificación.

## Git

- No hagas commit ni push sin que el usuario lo pida. Si lo pide, incluye solo los ficheros de la tarea y avisa de lo que dejas fuera.
- Los mensajes de commit terminan con la línea de coautoría que indique la sesión.

## Entorno

- Windows con PowerShell. El comando `bash` no funciona en esta máquina; usa PowerShell.
- Al editar ficheros con acentos desde PowerShell, no uses `Get-Content`/`Set-Content` sin `-Encoding utf8`: rompe los acentos. Prefiere las herramientas de edición de ficheros.
