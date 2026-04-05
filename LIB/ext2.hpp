#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include "simulador.hpp"
#include "inodo.hpp"

/*
 * EXT2 = inodo + punteros
 *
 * EXT2 asigna bloques a archivos usando un inodo que contiene punteros a bloques de datos.
 * EXT2 usa un inodo que apunta a bloques por niveles.
 * 
 * mas informacion en inodo.hpp
 * 
 */

class Ext2 {
private:
    Disco& disco;
    std::unordered_map<std::string, Inodo> archivos; 
    bool verbose;

    // Marcar un error en el proceso de asignacion
    static void marcarErrorEstado(bool& error, std::string& mensajeError, const std::string& msg) {
        if (!error) {
            error = true;
            mensajeError = msg;
        }
    }

    // Serializar una lista de bloques a una cadena separada por comas (para indirectos)
    static std::string serializarListaBloques(const std::vector<int>& bloques) {
        std::string datos;
        for (int b : bloques) {
            datos += std::to_string(b) + ",";
        }
        return datos;
    }

    // Liberar bloques en caso de error durante creacion
    void liberarBloques(const std::vector<int>& bloques) {
        for (int b : bloques) {
            disco.liberarBloque(b);
        }
    }

    // Parsear una cadena de bloques separada por comas (simulado para indirectos)
    static std::vector<int> parsearListaBloques(const std::string& data) {
        std::vector<int> bloques;
        std::string token;
        for (char c : data) {
            if (c == ',') {
                if (!token.empty()) {
                    bloques.push_back(std::stoi(token));
                    token.clear();
                }
            } else {
                token += c;
            }
        }
        return bloques;
    }

    // Imprimir lista de bloques
    static void imprimirListaBloques(const std::vector<int>& bloques) {
        for (int bloque : bloques) {
            std::cout << bloque << " ";
        }
    }

    // Obtener todos los bloques de datos asignados a un inodo, siguiendo directos e indirectos
    std::vector<int> obtenerBloquesDatos(const Inodo& inodo) {
        std::vector<int> bloques;

        for (int b : inodo.bloquesDirectos) {
            if (b != -1) {
                bloques.push_back(b);
            }
        }

        if (inodo.indirectoSimple != -1) {
            std::string data = leerBloqueDisco(inodo.indirectoSimple);
            std::vector<int> indirectos = parsearListaBloques(data);
            bloques.insert(bloques.end(), indirectos.begin(), indirectos.end()); // me parece mejor que un for la verdad xd
        }

        if (inodo.indirectoDoble != -1) {
            std::string dataDoble = leerBloqueDisco(inodo.indirectoDoble);
            std::vector<int> bloquesIndirectos = parsearListaBloques(dataDoble);
            for (int bloqueIndirectoSimple : bloquesIndirectos) {
                std::string dataSimple = leerBloqueDisco(bloqueIndirectoSimple);
                std::vector<int> hojas = parsearListaBloques(dataSimple);
                bloques.insert(bloques.end(), hojas.begin(), hojas.end());
            }
        }

        return bloques;
    }

    // se que son wrapped pero por comodidad la vdd lo hago asi

    // Asigna un bloque en disco y devuelve su ID
    int asignarBloqueDisco() {
        return disco.asignarBloque();
    }

    // Lee un bloque de disco
    std::string leerBloqueDisco(int id) {
        return disco.leerBloque(id);
    }

    // Escribe datos en un bloque de disco
    void asignarBloquesDirectos(Inodo& inodo, std::vector<int>& bloquesReservados, int& bloquesRestantes, bool& error, std::string& mensajeError) {
        int idx = 0;
        while (!error && bloquesRestantes > 0 && idx < Inodo::DIR_BLOQUES) {
            int bloque = asignarBloqueDisco();
            if (bloque == -1) {
                marcarErrorEstado(error, mensajeError, "Error: No hay bloques libres");
            } else {
                bloquesReservados.push_back(bloque);
                inodo.bloquesDirectos[idx] = bloque;
                ++idx;
                --bloquesRestantes;
            }
        }
    }

    // Asigna bloques para el indirecto simple, si es necesario
    void asignarIndirectoSimple(Inodo& inodo, std::vector<int>& bloquesReservados, int& bloquesRestantes, bool& error, std::string& mensajeError) {
        if (error || bloquesRestantes <= 0) {
            return;
        }

        int bloqueIndirecto = asignarBloqueDisco();
        if (bloqueIndirecto == -1) {
            marcarErrorEstado(error, mensajeError, "Error: No hay bloques para indirecto simple");
            return;
        }

        bloquesReservados.push_back(bloqueIndirecto);
        inodo.indirectoSimple = bloqueIndirecto;

        std::vector<int> punteros;
        const std::size_t capacidadIndirecta = 256;

        while (!error && bloquesRestantes > 0 && punteros.size() < capacidadIndirecta) {
            int bloque = asignarBloqueDisco();
            if (bloque == -1) {
                marcarErrorEstado(error, mensajeError, "Error: Espacio insuficiente durante indirecto simple");
            } else {
                bloquesReservados.push_back(bloque);
                punteros.push_back(bloque);
                --bloquesRestantes;
            }
        }

        if (!error) {
            disco.escribirBloque(bloqueIndirecto, serializarListaBloques(punteros));
        }
    }

    // Asigna bloques para el indirecto doble, si es necesario
    void asignarIndirectoDoble(Inodo& inodo, std::vector<int>& bloquesReservados, int& bloquesRestantes, bool& error, std::string& mensajeError) {
        if (error || bloquesRestantes <= 0) {
            return;
        }

        int bloqueIndirectoDoble = asignarBloqueDisco();
        if (bloqueIndirectoDoble == -1) {
            marcarErrorEstado(error, mensajeError, "Error: No hay bloques para indirecto doble");
            return;
        }

        bloquesReservados.push_back(bloqueIndirectoDoble);
        inodo.indirectoDoble = bloqueIndirectoDoble;

        std::vector<int> punterosIndirectos;
        while (!error && bloquesRestantes > 0 && punterosIndirectos.size() < 256) {
            int bloqueIndirectoSimple = asignarBloqueDisco();
            if (bloqueIndirectoSimple == -1) {
                marcarErrorEstado(error, mensajeError, "Error: Espacio insuficiente durante indirecto doble");
            } else {
                bloquesReservados.push_back(bloqueIndirectoSimple);
                punterosIndirectos.push_back(bloqueIndirectoSimple);

                std::vector<int> punterosSimples;
                for (int i = 0; i < 256 && bloquesRestantes > 0 && !error; ++i) {
                    int bloque = asignarBloqueDisco();
                    if (bloque == -1) {
                        marcarErrorEstado(error, mensajeError, "Error: Espacio insuficiente en hojas de indirecto doble");
                    } else {
                        bloquesReservados.push_back(bloque);
                        punterosSimples.push_back(bloque);
                        --bloquesRestantes;
                    }
                }

                if (!error) {
                    disco.escribirBloque(bloqueIndirectoSimple, serializarListaBloques(punterosSimples));
                }
            }
        }

        if (!error) {
            disco.escribirBloque(bloqueIndirectoDoble, serializarListaBloques(punterosIndirectos));
        }
    }

    // Liberar bloques asignados a un inodo
    void liberarBloquesDirectos(const Inodo& inodo) {
        for (int bloque : inodo.bloquesDirectos) {
            if (bloque != -1) {
                disco.liberarBloque(bloque);
            }
        }
    }

    // Liberar bloques asignados indirectos
    void liberarEstructuraIndirectoSimple(int bloqueIndirectoSimple) {
        if (bloqueIndirectoSimple == -1) {
            return;
        }

        std::vector<int> punteros = parsearListaBloques(leerBloqueDisco(bloqueIndirectoSimple));
        for (int bloque : punteros) {
            disco.liberarBloque(bloque);
        }
        disco.liberarBloque(bloqueIndirectoSimple);
    }

    // Liberar bloques asignados a indirecto doble
    void liberarEstructuraIndirectoDoble(int bloqueIndirectoDoble) {
        if (bloqueIndirectoDoble == -1) {
            return;
        }

        std::vector<int> bloquesIndirectos = parsearListaBloques(leerBloqueDisco(bloqueIndirectoDoble));
        for (int bloqueIndirectoSimple : bloquesIndirectos) {
            liberarEstructuraIndirectoSimple(bloqueIndirectoSimple);
        }
        disco.liberarBloque(bloqueIndirectoDoble);
    }

    public:

    // Constructor
    Ext2(Disco& d) : disco(d), verbose(true) {}

    // Habilitar o deshabilitar mensajes detallados
    void setVerbose(bool value) {
        verbose = value;
    }

    // Crear archivo con un numero especifico de bloques
    void crearArchivo(const std::string& nombre, int numBloques) {
        const bool nombreDisponible = (archivos.find(nombre) == archivos.end());
        if (!nombreDisponible) {
            if (verbose) {
                std::cout << "Error: El archivo ya existe\n";
            }
        } else {
            Inodo inodo;
            std::vector<int> bloquesReservados;
            int bloquesRestantes = numBloques;
            bool error = false;
            std::string mensajeError;

            if (numBloques <= 0) {
                marcarErrorEstado(error, mensajeError, "Error: numBloques debe ser > 0");
            }

            asignarBloquesDirectos(inodo, bloquesReservados, bloquesRestantes, error, mensajeError);
            asignarIndirectoSimple(inodo, bloquesReservados, bloquesRestantes, error, mensajeError);
            asignarIndirectoDoble(inodo, bloquesReservados, bloquesRestantes, error, mensajeError);

            if (!error && bloquesRestantes > 0) {
                marcarErrorEstado(error, mensajeError, "Error: No se pudo asignar el total de bloques solicitados");
            }

            if (error) {
                if (verbose) {
                    std::cout << mensajeError << "\n";
                }
                liberarBloques(bloquesReservados);
            } else {
                archivos[nombre] = inodo;
                if (verbose) {
                    std::cout << "Archivo EXT2 '" << nombre << "' creado con " << numBloques << " bloques\n";
                }
            }
        }
    }

    
     // Leer archivo: mostrar todos los bloques asignados
    void leerArchivo(const std::string& nombre) {
        auto it = archivos.find(nombre);
        if (it == archivos.end()) {
            if (verbose) {
                std::cout << "Error: Archivo no encontrado\n";
            }
        } else {
            Inodo& inodo = it->second;
            std::cout << "Bloques del archivo '" << nombre << "':\n";

            // Bloques directos
            std::cout << "Directos: ";
            for (int bloque : inodo.bloquesDirectos) {
                if (bloque != -1) std::cout << bloque << " ";
            }
            std::cout << "\n";

            // Indirecto simple
            if (inodo.indirectoSimple != -1) {
                std::cout << "Indirecto simple (bloque " << inodo.indirectoSimple << "): ";
                std::string data = leerBloqueDisco(inodo.indirectoSimple);
                std::vector<int> punterosIndirectos = parsearListaBloques(data);
                imprimirListaBloques(punterosIndirectos);
                std::cout << "\n";
            }

            // Indirecto doble
            if (inodo.indirectoDoble != -1) {
                std::cout << "Indirecto doble (bloque " << inodo.indirectoDoble << "):\n";
                std::string dataDoble = leerBloqueDisco(inodo.indirectoDoble);
                std::vector<int> bloquesIndirectos = parsearListaBloques(dataDoble);
                for (int bloqueIndirecto : bloquesIndirectos) {
                    std::cout << "  Bloque indirecto " << bloqueIndirecto << " contiene: ";
                    std::string dataSimple = leerBloqueDisco(bloqueIndirecto);
                    std::vector<int> punteros = parsearListaBloques(dataSimple);
                    imprimirListaBloques(punteros);
                    std::cout << "\n";
                }
            }
        }
    }

    // Escribe contenido en los bloques de datos del archivo EXT2.
    void escribirArchivo(const std::string& nombre, const std::string& contenido) {
        if (archivos.find(nombre) == archivos.end()) {
            if (verbose) {
                std::cout << "Error: Archivo no encontrado\n";
            }
        } else {
            Inodo& inodo = archivos[nombre];
            std::vector<int> bloques = obtenerBloquesDatos(inodo);

            std::size_t offset = 0;
            for (int bloque : bloques) {
                std::string parte = contenido.substr(offset, Bloque::TAM_BLOQUE);
                disco.escribirBloque(bloque, parte);
                if (offset < contenido.size()) {
                    offset += parte.size();
                }
            }

            if (offset < contenido.size()) {
                if (verbose) {
                    std::cout << "Aviso: contenido truncado por falta de bloques en EXT2\n";
                }
            }
        }
    }

    // Lee contenido concatenando los bloques de datos del archivo.
    std::string leerContenidoArchivo(const std::string& nombre) {
        if (archivos.find(nombre) == archivos.end()) {
            return "";
        }
        Inodo& inodo = archivos[nombre];
        std::vector<int> bloques = obtenerBloquesDatos(inodo);
        std::string contenido;
        for (int bloque : bloques) {
            contenido += leerBloqueDisco(bloque);
        }
        return contenido;
    }

    // Porcentaje de saltos no contiguos entre bloques de datos.
    double calcularFragmentacion(const std::string& nombre) {
        if (archivos.find(nombre) == archivos.end()) {
            return 0.0;
        }

        Inodo& inodo = archivos[nombre];
        std::vector<int> bloques = obtenerBloquesDatos(inodo);
        if (bloques.size() <= 1) {
            return 0.0;
        }

        int saltosNoContiguos = 0;
        for (std::size_t i = 1; i < bloques.size(); ++i) {
            if (bloques[i] != bloques[i - 1] + 1) {
                ++saltosNoContiguos;
            }
        }

        return (100.0 * static_cast<double>(saltosNoContiguos)) /
               static_cast<double>(bloques.size() - 1);
    }

    // Eliminar archivo: liberar todos los bloques
    void eliminarArchivo(const std::string& nombre) {
        auto it = archivos.find(nombre);
        if (it == archivos.end()) {
            if (verbose) {
                std::cout << "Error: Archivo no encontrado\n";
            }
        } else {
            const Inodo& inodo = it->second;

            liberarBloquesDirectos(inodo);
            liberarEstructuraIndirectoSimple(inodo.indirectoSimple);
            liberarEstructuraIndirectoDoble(inodo.indirectoDoble);

            archivos.erase(nombre);
            if (verbose) {
                std::cout << "Archivo EXT2 '" << nombre << "' eliminado\n";
            }
        }
    }
};
