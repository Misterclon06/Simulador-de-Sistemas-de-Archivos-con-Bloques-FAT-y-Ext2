#include <iostream>
#include <vector>

#include "bloque.hpp"

/*
 * INODO (solo pa ext2 xd)
 *
 * El inodo almacena punteros a bloques de datos.
 * Para simplificar, se simula con un vector de enteros.
 * - Bloques directos: apuntan directamente a bloques de datos.
 * - Bloque indirecto simple: apunta a un bloque que contiene una lista de bloques de datos.
 * - Bloque indirecto doble: apunta a un bloque que contiene una lista de bloques indirectos simples.
 * 
 * -1 = bloque no asignado
 * 
 */

class Inodo {
public:
    static const int DIR_BLOQUES = 12;      
    static const int TAM_BLOQUE = static_cast<int>(Bloque::TAM_BLOQUE);     

    std::vector<int> bloquesDirectos;       
    int indirectoSimple;                    
    int indirectoDoble;                     

    Inodo() : indirectoSimple(-1), indirectoDoble(-1) {
        bloquesDirectos.resize(DIR_BLOQUES, -1);
    }
};
