#ifndef BITMAP_HPP
#define BITMAP_HPP

#include <cstddef>
#include <vector>

/*
 * BITMAP DE BLOQUES
 *
 * false = libre
 * true  = ocupado
 *
 * Implementa un mapa de bits para gestionar el estado de los bloques en el disco.
 */
class Bitmap {
private:
    std::vector<bool> blocks;

public:
    Bitmap() = default;

    // Inicializa el bitmap con un numero especifico de bloques
    explicit Bitmap(std::size_t totalBloques) : blocks(totalBloques, false) {}

    // Reinicia el bitmap a un estado limpio con el numero dado de bloques
    void inicializar(std::size_t totalBloques) {
        blocks.assign(totalBloques, false);
    }

    // Devuelve el numero total de bloques gestionados por el bitmap
    std::size_t longitud() const {
        return blocks.size();
    }

    // Verifica si un indice esta dentro del rango del bitmap
    bool dentroRango(int index) const {
        return index >= 0 && static_cast<std::size_t>(index) < blocks.size();
    }

    // Verifica si un bloque especifico esta ocupado
    bool estaOcupado(int index) const {
        return dentroRango(index) ? blocks[static_cast<std::size_t>(index)] : false;
    }

    // Busca el primer bloque libre y devuelve su indice, o -1 si no hay bloques libres
    int buscarLibre() const {
        int encontrado = -1;
        for (std::size_t i = 0; i < blocks.size() && encontrado == -1; ++i) {
            if (!blocks[i]) {
                encontrado = static_cast<int>(i);
            }
        }
        return encontrado;
    }

    // Reserva un bloque especifico, devolviendo true si se reservo correctamente o false si el bloque ya estaba ocupado o el indice es invalido
    bool reservar(int index) {
        if (!dentroRango(index) || blocks[static_cast<std::size_t>(index)]) {
            return false;
        }
        blocks[static_cast<std::size_t>(index)] = true;
        return true;
    }

    // Libera un bloque especifico, devolviendo true si se libero correctamente o false si el bloque ya estaba libre o el indice es invalido
    bool liberar(int index) {
        if (!dentroRango(index) || !blocks[static_cast<std::size_t>(index)]) {
            return false;
        }
        blocks[static_cast<std::size_t>(index)] = false;
        return true;
    }
};

#endif