#ifndef SIMULADOR_HPP
#define SIMULADOR_HPP

#include <iostream>
#include <string>
#include <vector>

#include "bitmap.hpp"
#include "bloque.hpp"

/*
 * SIMULADOR DE DISCO Y SISTEMAS DE ARCHIVOS
 *
 * Se simula un disco con bloques, un bitmap para gestionar el estado de los bloques,
 * 
 * El simulador permite crear, escribir, leer y eliminar archivos en ambos sistemas de archivos (FAT y ext2),
 * asi como mostrar el estado del disco y la fragmentacion de los archivos.
 * 
 */

class Disco {
private:
    std::vector<Bloque> bloques;
    Bitmap bitmap;
    int totalBloques;

public:
    explicit Disco(int numBloques) : bloques(), bitmap(static_cast<std::size_t>(numBloques)), totalBloques(numBloques) {
        bloques.reserve(static_cast<std::size_t>(numBloques));
        for (int i = 0; i < numBloques; ++i) {
            bloques.emplace_back(i);
        }
    }

    // Asigna el primer bloque libre y devuelve su indice.
    int asignarBloque() {
        int libre = bitmap.buscarLibre();
        if (libre == -1) {
            return -1;
        }
        if (!bitmap.reservar(libre)) {
            return -1;
        }
        bloques[static_cast<std::size_t>(libre)].escribir("");
        return libre;
    }

    // Libera un bloque especifico.
    void liberarBloque(int id) {
        if (id >= 0 && id < totalBloques) {
            bloques[static_cast<std::size_t>(id)].liberar();
            bitmap.liberar(id);
        }
    }

    // Escribe datos en un bloque.
    void escribirBloque(int id, const std::string& data) {
        if (id >= 0 && id < totalBloques) {
            if (!bitmap.estaOcupado(id)) {
                bitmap.reservar(id);
            }
            bloques[static_cast<std::size_t>(id)].escribir(data);
        }
    }

    // Lee datos de un bloque.
    std::string leerBloque(int id) {
        if (id >= 0 && id < totalBloques && bitmap.estaOcupado(id)) {
            return bloques[static_cast<std::size_t>(id)].getContenido();
        }
        return "";
    }

    // Verifica si un bloque especifico esta ocupado.
    bool estaOcupado(int id) const {
        return bitmap.estaOcupado(id);
    }

    // Muestra el estado del disco (bloques ocupados/libres).
    void mostrarEstado() const {
        int ocupados = 0;
        std::vector<int> usados;
        usados.reserve(static_cast<std::size_t>(totalBloques));

        for (int i = 0; i < totalBloques; ++i) {
            if (bitmap.estaOcupado(i)) {
                ++ocupados;
                usados.push_back(i);
            }
        }

        std::cout << "Estado del disco\n";
        std::cout << "  Total: " << totalBloques
                  << " | Ocupados: " << ocupados
                  << " | Libres: " << (totalBloques - ocupados) << "\n";
        std::cout << "  Mapa ([X]=ocupado, [ ]=libre):\n";

        const int porFila = 25;
        for (int i = 0; i < totalBloques; ++i) {
            if (i % porFila == 0) {
                std::cout << "  " << i << ": ";
            }
            std::cout << (bitmap.estaOcupado(i) ? "[X]" : "[ ]");
            if ((i + 1) % porFila == 0 || i + 1 == totalBloques) {
                std::cout << "\n";
            }
        }

        std::cout << "  Indices ocupados: ";
        if (usados.empty()) {
            std::cout << "ninguno\n";
        } else {
            for (std::size_t i = 0; i < usados.size(); ++i) {
                std::cout << usados[i];
                if (i + 1 != usados.size()) {
                    std::cout << ", ";
                }
                if ((i + 1) % 15 == 0 && i + 1 != usados.size()) {
                    std::cout << "\n                   ";
                }
            }
            std::cout << "\n";
        }
    }

    // Devuelve el numero total de bloques en el disco.
    int getTotalBloques() const {
        return totalBloques;
    }
};

#endif