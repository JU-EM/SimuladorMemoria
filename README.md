# SimuMem: Simulador de Gestión de Espacio Libre en Memoria

Simulador en C++17 + Qt 6 que muestra, instante por instante, cómo el sistema operativo asigna
memoria a los procesos y cómo aparece la fragmentación.

- **Particiones:** fijas y dinámicas (con división y fusión de huecos)
- **Políticas de memoria:** Primer Ajuste, Mejor Ajuste y Peor Ajuste
- **Planificación de CPU:** FCFS, SJF, SRTF, Prioridad y Round Robin (quantum q)
- **Indicadores en cada t:** usado U, fragmentación interna FI, fragmentación externa FE,
  libre L, índice IFE, en KB y en %, verificados con S = U + FI + L
- **Gráficos:** mapa de memoria a escala, dona, evolución temporal, diagrama de estados,
  bitácora y comparación automática de las tres políticas

## Compilar en EndeavourOS / Arch

```bash
sudo pacman -S --needed qt6-base qt6-svg cmake gcc ttf-roboto
cd SimuladorMemoria
cmake -B build
cmake --build build -j
./build/SimuladorMemoria
```

`qt6-svg` hace falta para las flechas de los combos (archivos `.svg`), y `ttf-roboto` para la
tipografía de la interfaz. Sin Roboto la aplicación funciona igual, pero usa otra fuente.

### Pruebas en consola (sin interfaz)

```bash
./build/prueba_fase1        # U, FI y L del Ejercicio 3
./build/prueba_fase2        # Primer, Mejor y Peor Ajuste del Ejercicio 1
./build/prueba_simulador    # simulación completa instante por instante
```

## Estructura

```
SimuladorMemoria/
├── CMakeLists.txt
├── recursos/                 flechas SVG + recursos.qrc
└── src/
    ├── main.cpp
    ├── modelo/               C++ puro: NO depende de Qt
    │   ├── Bloque.h          un rectángulo de memoria (d_i, s_i, pid, m_j)
    │   ├── Proceso.h         datos de entrada + estado de simulación
    │   ├── Politicas.h       elegirHueco(): Primer / Mejor / Peor Ajuste
    │   ├── Memoria.h/.cpp    asignar, dividir, liberar, fusionar; U, FI, L
    │   ├── Planificador.h/.cpp  FCFS, SJF, SRTF, Prioridad, RR
    │   └── Simulador.h/.cpp  bucle por instante t + instantáneas + FE
    ├── vista/                interfaz Qt
    │   ├── Tema.h/.cpp       colores y hoja de estilo (QSS)
    │   ├── Iconos.h/.cpp     íconos dibujados con QPainter
    │   ├── Componentes.h/.cpp  tarjetas, banda oscura, KPI, pastillas de estado
    │   ├── Graficos.h/.cpp   mapa de memoria, dona, evolución, estados, barras
    │   └── VentanaPrincipal.h/.cpp  páginas y lógica de la interfaz
    └── pruebas/              programas de consola
```

## Ciclo de la simulación en cada instante t

1. **Llegadas:** los procesos con a_j = t entran a la cola de memoria Q_mem
   (o se rechazan si nunca podrían caber).
2. **Asignación de memoria:** para cada proceso de Q_mem se calcula i* con la política elegida.
   Si C_j = ∅, el proceso sigue esperando.
3. **Planificación de CPU:** se elige j* entre los procesos ya cargados, la cola de listos R(t).
4. **Instantánea:** se guardan los bloques, los estados y las métricas, y se verifica la
   conservación. Esto es lo que se grafica.
5. **Ejecución:** el proceso en CPU avanza una unidad. Si termina, libera su bloque y,
   en particiones dinámicas, los huecos adyacentes se fusionan.

**Convenciones:**
- Un proceso que termina al final de la unidad t aparece liberado en t + 1.
- En Round Robin, el proceso que agota su quantum vuelve a R(t) antes que los que se cargan
  en el instante siguiente.
- Los empates se resuelven por menor índice (memoria) o por menor llegada (CPU).
- FE(t) = L(t) cuando algún proceso de Q_mem cumple C_j = ∅ ∧ L(t) ≥ m_j.
