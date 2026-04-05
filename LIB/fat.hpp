#ifndef FAT_HPP
#define FAT_HPP

#include <iostream>
#include <string>
#include <vector>

#include "simulador.hpp"

/*
 * SIMULACION DE SISTEMA DE ARCHIVOS FAT
 *
 * FAT enlaza bloques por indice.
 * -2 = bloque libre
 * -1 = fin de archivo
 * >=0 = indice del siguiente bloque en la cadena
 * 
 * un poco mas simple que ext2, ya que se enlaza por indice, aunque usaremos el mismo algoritmo "first fit".
 * 
 */

class FAT {
private:
    std::vector<int> tabla;
    Disco& disco;
    bool verbose;

    // Reconstruye la cadena de bloques a partir del primer bloque, siguiendo los punteros en la tabla FAT.
    std::vector<int> obtenerCadenaBloques(int primerBloque) const {
        std::vector<int> cadena;
        int actual = primerBloque;
        std::size_t pasos = 0;
        while (actual != -1 && actual != -2 && pasos < tabla.size() &&
            actual >= 0 && static_cast<std::size_t>(actual) < tabla.size()) {
            cadena.push_back(actual);
            actual = tabla[static_cast<std::size_t>(actual)];
            ++pasos;
        }
        return cadena;
    }

public:

    // Constructor: inicializa la tabla FAT con -2
    FAT(Disco& d) : disco(d), verbose(true) {
        tabla.assign(static_cast<std::size_t>(disco.getTotalBloques()), -2);
    }

    // Habilitar o deshabilitar mensajes detallados
    void setVerbose(bool value) {
        verbose = value;
    }

    // asigna bloques enlazados
    std::vector<int> crearArchivo(int numBloques) {
        if (numBloques <= 0) {
            return {};
        }

        std::vector<int> bloquesAsignados;
        int anterior = -1;
        bool errorAsignacion = false;

        for (int i = 0; i < numBloques && !errorAsignacion; ++i) {
            int bloqueId = disco.asignarBloque();
            if (bloqueId == -1) {
                if (verbose) {
                    std::cout << "Error: No hay suficientes bloques libres\n";
                }
                for (int b : bloquesAsignados) {
                    disco.liberarBloque(b);
                    tabla[static_cast<std::size_t>(b)] = -2;
                }
                errorAsignacion = true;
            } else {
                bloquesAsignados.push_back(bloqueId);
                if (anterior != -1) {
                    tabla[static_cast<std::size_t>(anterior)] = bloqueId; 
                }
                anterior = bloqueId;
            }
        }

        if (errorAsignacion) {
            return {};
        }

        if (anterior != -1) {
            tabla[static_cast<std::size_t>(anterior)] = -1; // Marcar ultimo bloque como fin de archivo
        }

        if (verbose) {
            std::cout << "Archivo creado con bloques: ";
            for (int b : bloquesAsignados) std::cout << b << " ";
            std::cout << "\n";
        }
        return bloquesAsignados;
    }

    // Leer archivo: sigue los punteros desde el primer bloque
    void leerArchivo(int primerBloque) {
        std::cout << "Leyendo archivo FAT desde bloque " << primerBloque << ": ";
        std::vector<int> cadena = obtenerCadenaBloques(primerBloque);
        for (int bloque : cadena) {
            std::cout << bloque << " -> ";
        }
        std::cout << "FIN\n";
    }

    // Escribe contenido en los bloques del archivo (simulado por bloques fijos).
    void escribirArchivo(int primerBloque, const std::string& contenido) {
        std::vector<int> cadena = obtenerCadenaBloques(primerBloque);
        if (cadena.empty()) {
            if (verbose) {
                std::cout << "Error: Cadena FAT invalida\n";
            }
        } else {
            std::size_t offset = 0;
            for (int bloque : cadena) {
                std::string parte = contenido.substr(offset, Bloque::TAM_BLOQUE);
                disco.escribirBloque(bloque, parte);
                if (offset < contenido.size()) {
                    offset += parte.size();
                }
            }

            if (offset < contenido.size()) {
                if (verbose) {
                    std::cout << "Aviso: contenido truncado por falta de bloques en FAT\n";
                }
            }
        }
    }

    // Reconstruye el contenido leyendo los bloques en cadena.
    std::string leerContenidoArchivo(int primerBloque) {
        std::vector<int> cadena = obtenerCadenaBloques(primerBloque);
        std::string contenido;
        for (int bloque : cadena) {
            contenido += disco.leerBloque(bloque);
        }
        return contenido;
    }

    // Porcentaje de saltos no contiguos entre bloques del archivo.
    double calcularFragmentacion(int primerBloque) const {
        std::vector<int> cadena = obtenerCadenaBloques(primerBloque);
        if (cadena.size() <= 1) {
            return 0.0;
        }

        int saltosNoContiguos = 0;
        for (std::size_t i = 1; i < cadena.size(); ++i) {
            if (cadena[i] != cadena[i - 1] + 1) {
                ++saltosNoContiguos;
            }
        }

        return (100.0 * static_cast<double>(saltosNoContiguos)) /
               static_cast<double>(cadena.size() - 1);
    }

    // Eliminar archivo: libera bloques y actualiza tabla
    void eliminarArchivo(int primerBloque) {
        int actual = primerBloque;
        std::size_t pasos = 0;
        while (actual != -1 && actual != -2 && pasos < tabla.size()) {
            int siguiente = tabla[static_cast<std::size_t>(actual)];
            disco.liberarBloque(actual);
            tabla[static_cast<std::size_t>(actual)] = -2; // Marcar como libre
            actual = siguiente;
            ++pasos;
        }
        if (verbose) {
            std::cout << "Archivo FAT eliminado\n";
        }
    }

    void mostrarTabla() const {
        int libres = 0;
        int eof = 0;
        int enlaces = 0;

        for (int valor : tabla) {
            if (valor == -2) {
                ++libres;
            } else if (valor == -1) {
                ++eof;
            } else {
                ++enlaces;
            }
        }

        std::cout << "Tabla FAT (resumen)\n";
        std::cout << "  Entradas: " << tabla.size()
                  << " | Libres: " << libres
                  << " | EOF: " << eof
                  << " | Enlaces: " << enlaces << "\n";
        std::cout << "  Entradas activas (bloque -> valor):\n";

        bool hayActivas = false;
        for (std::size_t i = 0; i < tabla.size(); ++i) {
            if (tabla[i] != -2) {
                hayActivas = true;
                std::cout << "    " << i << " -> ";
                if (tabla[i] == -1) {
                    std::cout << "EOF";
                } else {
                    std::cout << tabla[i];
                }
                std::cout << "\n";
            }
        }

        if (!hayActivas) {
            std::cout << "    (sin entradas activas)\n";
        }
    }
};

#endif