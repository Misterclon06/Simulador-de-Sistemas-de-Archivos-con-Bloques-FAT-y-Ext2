#include <cmath>
#include <fstream>
#include <iomanip>
#include <random>
#include <string>
#include <vector>

#include "experimento_utils.hpp"
#include "ext2.hpp"
#include "fat.hpp"

// Contar bloques ocupados en el disco
int contarOcupados(const Disco& disco) {
    int ocupados = 0;
    for (int i = 0; i < disco.getTotalBloques(); ++i) {
        if (disco.estaOcupado(i)) {
            ++ocupados;
        }
    }
    return ocupados;
}

// Construir un payload de texto repetitivo para llenar bloques
std::string construirPayload(const std::string& prefijo, int idx, int tam) {
    std::string base = prefijo + "_" + std::to_string(idx) + "|";
    std::string out;
    out.reserve(static_cast<std::size_t>(tam));
    while (static_cast<int>(out.size()) < tam) {
        out += base;
    }
    if (static_cast<int>(out.size()) > tam) {
        out.resize(static_cast<std::size_t>(tam));
    }
    return out;
}

// Calcular promedio y desviacion estandar de una serie de valores
SerieEstadistica calcularSerie(const std::vector<double>& valores) {
    SerieEstadistica s;
    if (valores.empty()) {
        return s;
    }

    double suma = 0.0;
    for (double v : valores) {
        suma += v;
    }
    s.promedio = suma / static_cast<double>(valores.size());

    double acum = 0.0;
    for (double v : valores) {
        double d = v - s.promedio;
        acum += d * d;
    }
    s.desviacion = std::sqrt(acum / static_cast<double>(valores.size()));
    return s;
}

// Ejecutar una corrida completa de creacion, escritura, lectura y eliminacion
// de archivos en ambos sistemas, midiendo fragmentacion y uso del disco
MetricaCorrida ejecutarUnaCorrida(int tamDisco, int corrida, int semilla) {
    MetricaCorrida m;
    m.tamDisco = tamDisco;
    m.corrida = corrida;

    std::mt19937 rng(static_cast<std::mt19937::result_type>(semilla));
    const int maxTamArchivo = (tamDisco / 12 > 3) ? (tamDisco / 12) : 3;
    std::uniform_int_distribution<int> distTam(2, maxTamArchivo);

    Disco discoFat(tamDisco);
    FAT fat(discoFat);
    fat.setVerbose(false);

    Disco discoExt2(tamDisco);
    Ext2 ext2(discoExt2);
    ext2.setVerbose(false);

    std::vector<int> fatHeads;
    std::vector<std::string> extNames;

    const int archivosBase = (tamDisco / 20 > 4) ? (tamDisco / 20) : 4;
    for (int i = 0; i < archivosBase; ++i) {
        int tam = distTam(rng);

        auto f = fat.crearArchivo(tam);
        if (!f.empty()) {
            fat.escribirArchivo(f[0], construirPayload("FAT", i, tam * 10));
            fatHeads.push_back(f[0]);
        }

        std::string nombre = "ext_base_" + std::to_string(corrida) + "_" + std::to_string(i);
        ext2.crearArchivo(nombre, tam);
        ext2.escribirArchivo(nombre, construirPayload("EXT2", i, tam * 10));
        extNames.push_back(nombre);
    }

    for (std::size_t i = 0; i < fatHeads.size(); i += 2) {
        fat.eliminarArchivo(fatHeads[i]);
    }
    for (std::size_t i = 0; i < extNames.size(); i += 2) {
        ext2.eliminarArchivo(extNames[i]);
    }

    const int bloquesObjetivo = (tamDisco / 8 > 8) ? (tamDisco / 8) : 8;

    auto objetivoFat = fat.crearArchivo(bloquesObjetivo);
    if (!objetivoFat.empty()) {
        fat.escribirArchivo(objetivoFat[0], construirPayload("FAT_OBJ", corrida, bloquesObjetivo * static_cast<int>(Bloque::TAM_BLOQUE)));
        m.fragFat = fat.calcularFragmentacion(objetivoFat[0]);
        fat.eliminarArchivo(objetivoFat[0]);
    }

    std::string objetivoExt = "ext_obj_" + std::to_string(corrida);
    ext2.crearArchivo(objetivoExt, bloquesObjetivo);
    ext2.escribirArchivo(objetivoExt, construirPayload("EXT_OBJ", corrida, bloquesObjetivo * static_cast<int>(Bloque::TAM_BLOQUE)));
    m.fragExt2 = ext2.calcularFragmentacion(objetivoExt);
    ext2.eliminarArchivo(objetivoExt);

    m.usoFat = (100.0 * static_cast<double>(contarOcupados(discoFat))) /
               static_cast<double>(discoFat.getTotalBloques());
    m.usoExt2 = (100.0 * static_cast<double>(contarOcupados(discoExt2))) /
                static_cast<double>(discoExt2.getTotalBloques());

    for (std::size_t i = 1; i < fatHeads.size(); i += 2) {
        fat.eliminarArchivo(fatHeads[i]);
    }
    for (std::size_t i = 1; i < extNames.size(); i += 2) {
        ext2.eliminarArchivo(extNames[i]);
    }

    return m;
}

// Ejecutar una serie de corridas para un tamano de disco, y calcular estadisticas
ResumenTamDisco resumirTamDisco(int tamDisco, int corridas, int semillaBase, std::vector<MetricaCorrida>& todasLasCorridas) {
    ResumenTamDisco r;
    r.tamDisco = tamDisco;
    r.corridas = corridas;

    std::vector<double> fragFatVals;
    std::vector<double> fragExt2Vals;
    std::vector<double> usoFatVals;
    std::vector<double> usoExt2Vals;

    fragFatVals.reserve(static_cast<std::size_t>(corridas));
    fragExt2Vals.reserve(static_cast<std::size_t>(corridas));
    usoFatVals.reserve(static_cast<std::size_t>(corridas));
    usoExt2Vals.reserve(static_cast<std::size_t>(corridas));

    for (int c = 0; c < corridas; ++c) {
        const int semilla = semillaBase + tamDisco * 101 + c;
        MetricaCorrida m = ejecutarUnaCorrida(tamDisco, c, semilla);
        todasLasCorridas.push_back(m);

        fragFatVals.push_back(m.fragFat);
        fragExt2Vals.push_back(m.fragExt2);
        usoFatVals.push_back(m.usoFat);
        usoExt2Vals.push_back(m.usoExt2);
    }

    r.fragFat = calcularSerie(fragFatVals);
    r.fragExt2 = calcularSerie(fragExt2Vals);
    r.usoFat = calcularSerie(usoFatVals);
    r.usoExt2 = calcularSerie(usoExt2Vals);
    return r;
}

// Funciones para exportar resultados a CSV
bool exportarCorridasCSV(const std::string& ruta, const std::vector<MetricaCorrida>& datos) {
    std::ofstream out(ruta.c_str());
    if (!out) {
        return false;
    }

    out << "tam_disco,corrida,frag_fat,frag_ext2,uso_fat,uso_ext2\n";
    out << std::fixed << std::setprecision(6);
    for (const MetricaCorrida& d : datos) {
        out << d.tamDisco << ","
            << d.corrida << ","
            << d.fragFat << ","
            << d.fragExt2 << ","
            << d.usoFat << ","
            << d.usoExt2 << "\n";
    }
    return true;
}

// Exportar resumen de corridas por tamano de disco a CSV
bool exportarCurvaCSV(const std::string& ruta, const std::vector<ResumenTamDisco>& curva) {
    std::ofstream out(ruta.c_str());
    if (!out) {
        return false;
    }

    out << "tam_disco,corridas,frag_fat_prom,frag_fat_std,frag_ext2_prom,frag_ext2_std,uso_fat_prom,uso_fat_std,uso_ext2_prom,uso_ext2_std\n";
    out << std::fixed << std::setprecision(6);
    for (const ResumenTamDisco& r : curva) {
        out << r.tamDisco << ","
            << r.corridas << ","
            << r.fragFat.promedio << ","
            << r.fragFat.desviacion << ","
            << r.fragExt2.promedio << ","
            << r.fragExt2.desviacion << ","
            << r.usoFat.promedio << ","
            << r.usoFat.desviacion << ","
            << r.usoExt2.promedio << ","
            << r.usoExt2.desviacion << "\n";
    }
    return true;
}
