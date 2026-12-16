#ifndef CONFIGJUEGOEXPORTADO_H
#define CONFIGJUEGOEXPORTADO_H

// Manifiesto de arranque de una exportacion: JuegoExportado.json junto al
// binario del juego fija el proyecto y el modo juego, para que el doble clic
// arranque la partida sin argumentos de linea de comandos. Header-only puro:
// leer/escribir un JSON no toca mas disco que el archivo indicado.

#include <fstream>
#include <string>
#include <nlohmann/json.hpp>

#include "../Configuracion/DimensionProyecto.h"

namespace ConfigJuegoExportado {

struct Datos {
    std::string proyecto;
    bool modoJuego = true;
    DimensionProyecto dimension = DimensionProyecto::TresD;
    int camaraActivaId = -1;
    std::string icono;  // ruta relativa al directorio del ejecutable (opcional)
};

// Ruta del manifiesto junto al ejecutable (dirEjecutable con o sin
// separador final).
inline std::string rutaPorDefecto(const std::string& dirEjecutable) {
    std::string dir = dirEjecutable;
    if (!dir.empty() && dir.back() != '/' && dir.back() != '\\') dir += '/';
    return dir + "JuegoExportado.json";
}

// false si el archivo no existe, no es JSON valido o no trae un proyecto.
// modoJuego ausente se asume true (la razon de ser del manifiesto es arrancar
// en juego); dimension y camaraActivaId ausentes caen a 3D y seleccion
// automatica (-1) para compatibilidad con manifiestos previos.
inline bool leer(const std::string& ruta, Datos& datos) {
    std::ifstream entrada(ruta);
    if (!entrada.is_open()) return false;
    try {
        const nlohmann::json j = nlohmann::json::parse(entrada, nullptr, false);
        if (j.is_discarded() || !j.is_object()) return false;
        if (!j.contains("proyecto") || !j["proyecto"].is_string()) return false;
        datos = Datos{};
        datos.proyecto = j["proyecto"].get<std::string>();
        if (datos.proyecto.empty()) return false;
        if (j.contains("modoJuego") && j["modoJuego"].is_boolean())
            datos.modoJuego = j["modoJuego"].get<bool>();
        if (j.contains("dimension") && j["dimension"].is_number_integer())
            datos.dimension =
                dimensionProyectoDesdeEntero(j["dimension"].get<int>());
        if (j.contains("camaraActivaId") &&
            j["camaraActivaId"].is_number_integer())
            datos.camaraActivaId = j["camaraActivaId"].get<int>();
        if (j.contains("icono") && j["icono"].is_string())
            datos.icono = j["icono"].get<std::string>();
        return true;
    } catch (...) {
        return false;
    }
}

inline bool leer(const std::string& ruta, std::string& proyecto,
                 bool& modoJuego) {
    Datos datos;
    if (!leer(ruta, datos)) return false;
    proyecto = std::move(datos.proyecto);
    modoJuego = datos.modoJuego;
    return true;
}

inline bool escribir(const std::string& ruta, const Datos& datos) {
    if (datos.proyecto.empty()) return false;
    std::ofstream salida(ruta, std::ios::trunc);
    if (!salida.is_open()) return false;
    nlohmann::json j = {
        {"proyecto", datos.proyecto},
        {"modoJuego", datos.modoJuego},
        {"dimension", dimensionProyectoAEntero(datos.dimension)},
        {"camaraActivaId", datos.camaraActivaId},
    };
    if (!datos.icono.empty()) j["icono"] = datos.icono;
    salida << j.dump(2);
    return salida.good();
}

inline bool escribir(const std::string& ruta, const std::string& proyecto,
                     bool modoJuego) {
    Datos datos;
    datos.proyecto = proyecto;
    datos.modoJuego = modoJuego;
    return escribir(ruta, datos);
}

} // namespace ConfigJuegoExportado

#endif // CONFIGJUEGOEXPORTADO_H