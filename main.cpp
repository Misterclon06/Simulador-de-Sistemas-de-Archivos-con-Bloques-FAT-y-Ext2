#include <iostream>
#include <iomanip>
#include <string>
#include <vector>

#include "LIB/ext2.hpp"
#include "LIB/experimento_utils.hpp"
#include "LIB/fat.hpp"

#ifndef ANALYSIS_SEED
#define ANALYSIS_SEED 2026
#endif

int main() {
    std::cout << "\n========================================\n";
    std::cout << "  SIMULADOR DE SISTEMAS DE ARCHIVOS\n";
    std::cout << "========================================\n\n";

    std::cout << "[FAT] Escenario de asignacion y fragmentacion\n";
    std::cout << "----------------------------------------\n";
    Disco discoFAT(50);
    FAT fat(discoFAT);

    // Generar fragmentacion: liberar huecos y luego pedir mas bloques que el hueco inicial
    auto archivoA = fat.crearArchivo(3);
    auto archivoB = fat.crearArchivo(3);
    if (!archivoA.empty() && !archivoB.empty()) {
        fat.eliminarArchivo(archivoA[0]);
    }

    auto archivoFAT = fat.crearArchivo(5);
    if (!archivoFAT.empty()) {
        std::cout << "\n[FAT] Tabla luego de crear el archivo principal\n";
        fat.escribirArchivo(archivoFAT[0], "Contenido FAT de ejemplo para lectura y escritura por bloques.");
        fat.mostrarTabla();

        std::cout << "\n[FAT] Recorrido de bloques\n";
        fat.leerArchivo(archivoFAT[0]);
        std::cout << "Contenido FAT: " << fat.leerContenidoArchivo(archivoFAT[0]) << '\n';
        std::cout << "Fragmentacion FAT: " << fat.calcularFragmentacion(archivoFAT[0]) << "%\n";

        std::cout << "\n[FAT] Limpieza de archivos de prueba\n";
        fat.eliminarArchivo(archivoFAT[0]);
        fat.eliminarArchivo(archivoB[0]);
        fat.mostrarTabla();
    }

    std::cout << "\n[EXT2] Escenario de bloques directos/indirectos\n";
    std::cout << "----------------------------------------\n";
    Disco discoExt2(50);
    Ext2 ext2(discoExt2);

    // Generar fragmentacion en EXT2 con asignaciones intercaladas.
    ext2.crearArchivo("base.tmp", 8);
    ext2.crearArchivo("relleno.tmp", 6);
    ext2.eliminarArchivo("base.tmp");

    ext2.crearArchivo("documento.txt", 20);
    ext2.escribirArchivo("documento.txt", "Contenido EXT2 de ejemplo para demostrar lectura, escritura y fragmentacion.");

    std::cout << "\n[EXT2] Estructura del archivo\n";
    ext2.leerArchivo("documento.txt");
    std::cout << "Contenido EXT2: " << ext2.leerContenidoArchivo("documento.txt") << '\n';
    std::cout << "Fragmentacion EXT2: " << ext2.calcularFragmentacion("documento.txt") << "%\n";

    std::cout << "\n[EXT2] Estado del disco durante la simulacion\n";
    discoExt2.mostrarEstado();

    std::cout << "\n[EXT2] Eliminando archivos temporales\n";
    ext2.eliminarArchivo("documento.txt");
    ext2.eliminarArchivo("relleno.tmp");

    std::cout << "\n[EXT2] Estado final del disco\n";
    discoExt2.mostrarEstado();

    std::cout << "\n[EXPERIMENTO] Comparativa FAT vs EXT2 (datos sinteticos/aleatorios)\n";
    std::cout << "----------------------------------------\n";
    const int corridas = 10;
    const int semillaBase = ANALYSIS_SEED;
    const std::vector<int> tamanosDisco = {60, 90, 120, 150};

    std::vector<MetricaCorrida> corridasDetalladas;
    std::vector<ResumenTamDisco> curva;
    for (int tam : tamanosDisco) {
        curva.push_back(resumirTamDisco(tam, corridas, semillaBase, corridasDetalladas));
    }

    std::cout << "Corridas por tamano: " << corridas << " | Semilla base: " << semillaBase << "\n";
    std::cout << "Tamanos analizados: ";
    for (std::size_t i = 0; i < tamanosDisco.size(); ++i) {
        std::cout << tamanosDisco[i];
        if (i + 1 != tamanosDisco.size()) {
            std::cout << ", ";
        }
    }
    std::cout << "\n\n";

    std::cout << std::left
              << std::setw(8) << "Disco"
              << std::setw(16) << "Frag FAT"
              << std::setw(16) << "Frag EXT2"
              << std::setw(16) << "Uso FAT"
              << std::setw(16) << "Uso EXT2" << "\n";
    std::cout << std::string(72, '-') << "\n";
    for (const ResumenTamDisco& r : curva) {
        std::cout << std::left
                  << std::setw(8) << r.tamDisco
                  << std::setw(16) << (std::to_string(r.fragFat.promedio).substr(0, 6) + " +- " + std::to_string(r.fragFat.desviacion).substr(0, 5))
                  << std::setw(16) << (std::to_string(r.fragExt2.promedio).substr(0, 6) + " +- " + std::to_string(r.fragExt2.desviacion).substr(0, 5))
                  << std::setw(16) << (std::to_string(r.usoFat.promedio).substr(0, 6) + " +- " + std::to_string(r.usoFat.desviacion).substr(0, 5))
                  << std::setw(16) << (std::to_string(r.usoExt2.promedio).substr(0, 6) + " +- " + std::to_string(r.usoExt2.desviacion).substr(0, 5))
                  << "\n";
    }

    const std::string csvCorridas = "metricas_corrida.csv";
    const std::string csvCurva = "curva_comportamiento.csv";
    bool okCorridas = exportarCorridasCSV(csvCorridas, corridasDetalladas);
    bool okCurva = exportarCurvaCSV(csvCurva, curva);

    std::cout << "\nExportacion CSV\n";
    std::cout << "  - " << csvCorridas << ": " << (okCorridas ? "OK" : "ERROR") << "\n";
    std::cout << "  - " << csvCurva << ": " << (okCurva ? "OK" : "ERROR") << "\n";

    std::cout << "\nFin de la simulacion.\n";

    return 0;
}