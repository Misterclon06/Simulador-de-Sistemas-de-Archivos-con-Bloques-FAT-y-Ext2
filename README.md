# Simulador FAT vs EXT2

Proyecto de simulacion de sistemas de archivos para comparar FAT y EXT2 sobre un disco modelado por bloques, con metricas de fragmentacion y uso de disco.

## Caracteristicas

- Simulacion de disco con asignacion de bloques y bitmap de ocupacion.
- Implementacion de FAT con cadena de bloques por tabla de indices.
- Implementacion de EXT2 con inodo (12 directos, indirecto simple e indirecto doble).
- Escenarios de prueba y experimento comparativo FAT vs EXT2.
- Exportacion de resultados a CSV.
- Seed de analisis configurable desde Make.

## Estructura Del Proyecto

```text
.
├── LIB/
│   ├── bitmap.hpp
│   ├── bloque.hpp
│   ├── simulador.hpp
│   ├── fat.hpp
│   ├── inodo.hpp
│   ├── ext2.hpp
│   ├── experimento_utils.hpp
│   └── experimento_utils.cpp
├── main.cpp
├── makefile
├── README.md
└── .gitignore
```

## Requisitos

- g++ con soporte C++17
- make

## Compilacion

```bash
make
```

## Ejecucion

```bash
make run
```

## Configurar Seed Del Analisis

Por defecto se usa `2026`.

```bash
make clean && make
```

Para usar otra seed:

```bash
make clean && make SEED=1337
```

## Limpieza

```bash
make clean
```

## Salidas

Durante la ejecucion se imprimen:

- Escenario FAT (asignacion, lectura, fragmentacion y limpieza).
- Escenario EXT2 (estructura de bloques, lectura y fragmentacion).
- Comparativa sintetica FAT vs EXT2 para varios tamanos de disco.

Ademas, se exportan:

- `metricas_corrida.csv`
- `curva_comportamiento.csv`

## Notas De Diseno

- La capacidad logica de bloque esta centralizada en `Bloque::TAM_BLOQUE`.
- La ocupacion libre/ocupado se controla con bitmap, no dentro del bloque.
- La seed de experimento se inyecta por compilacion con `-DANALYSIS_SEED=<valor>` desde el makefile.
