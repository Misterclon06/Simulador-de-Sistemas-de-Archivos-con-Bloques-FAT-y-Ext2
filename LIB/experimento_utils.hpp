#ifndef EXPERIMENTO_UTILS_HPP
#define EXPERIMENTO_UTILS_HPP

#include <string>
#include <vector>

#include "simulador.hpp"

struct ResultadoExperimento {
    double fragFatProm = 0.0;
    double fragExt2Prom = 0.0;
    double usoFatProm = 0.0;
    double usoExt2Prom = 0.0;
    int corridas = 0;
};

struct MetricaCorrida {
    int tamDisco = 0;
    int corrida = 0;
    double fragFat = 0.0;
    double fragExt2 = 0.0;
    double usoFat = 0.0;
    double usoExt2 = 0.0;
};

struct SerieEstadistica {
    double promedio = 0.0;
    double desviacion = 0.0;
};

struct ResumenTamDisco {
    int tamDisco = 0;
    int corridas = 0;
    SerieEstadistica fragFat;
    SerieEstadistica fragExt2;
    SerieEstadistica usoFat;
    SerieEstadistica usoExt2;
};

int contarOcupados(const Disco& disco);
std::string construirPayload(const std::string& prefijo, int idx, int tam);
SerieEstadistica calcularSerie(const std::vector<double>& valores);
MetricaCorrida ejecutarUnaCorrida(int tamDisco, int corrida, int semilla);
ResumenTamDisco resumirTamDisco(int tamDisco, int corridas, int semillaBase, std::vector<MetricaCorrida>& todasLasCorridas);
bool exportarCorridasCSV(const std::string& ruta, const std::vector<MetricaCorrida>& datos);
bool exportarCurvaCSV(const std::string& ruta, const std::vector<ResumenTamDisco>& curva);

#endif