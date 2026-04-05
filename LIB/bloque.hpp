#ifndef BLOQUE_HPP
#define BLOQUE_HPP

#include <cstddef>
#include <string>

/*
 * BLOQUE DEL DISCO
 *
 * El bloque solo almacena datos y su identificador.
 * El estado libre/ocupado lo administra el bitmap.
 * 
 */
class Bloque {
private:
    int id;
    std::string contenido;

public:
    static constexpr std::size_t TAM_BLOQUE = 16;

    explicit Bloque(int id) : id(id), contenido("") {}

    // Devuelve el ID del bloque
    int getId() const {
        return id;
    }

    // Devuelve el contenido del bloque
    std::string getContenido() const {
        return contenido;
    }

    // Escribe datos en el bloque, sobrescribiendo el contenido anterior.
    void escribir(const std::string& data) {
        contenido = data;
    }

    // Libera el bloque, limpiando su contenido.
    void liberar() {
        contenido.clear();
    }
};

#endif