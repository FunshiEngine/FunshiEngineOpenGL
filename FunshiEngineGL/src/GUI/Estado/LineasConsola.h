/*
    FunshiEngineGL - Motor de juegos 3D con OpenGL e ImGui
    Copyright 2026 Gianfranco Ivan Enrique

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.

    SPDX-License-Identifier: Apache-2.0
*/
#ifndef LINEASCONSOLA_H
#define LINEASCONSOLA_H

#include <cstdio>
#include <ctime>
#include <string>
#include <unordered_map>
#include <vector>

// Lineas del registro de la Consola: cada una con su nivel, la hora, el texto
// de una linea y el detalle que se ve al elegirla. Logica pura (sin ImGui)
// para poder probar la agrupacion y la hora.
namespace LineasConsola {

enum class Nivel { Info = 0, Aviso = 1, Error = 2 };

struct Linea {
    Nivel nivel = Nivel::Info;
    std::string hora;      // "18:42:01" o vacia
    std::string texto;     // una sola linea
    std::string detalle;   // proyecto, traza, error completo...
    int repeticiones = 1;  // cuantas veces aparecio el mismo mensaje
};

// Junta los mensajes iguales (mismo nivel y texto) en una sola linea con la
// cantidad. La linea queda donde aparecio la ULTIMA vez, con su hora y su
// detalle, asi el orden sigue siendo el de llegada.
inline std::vector<Linea> agrupar(const std::vector<Linea>& lineas) {
    std::unordered_map<std::string, std::size_t> ultima;  // clave -> indice
    std::unordered_map<std::string, int> cantidad;
    auto clave = [](const Linea& l) {
        return std::to_string(static_cast<int>(l.nivel)) + '\x1f' + l.texto;
    };
    for (std::size_t i = 0; i < lineas.size(); ++i) {
        const std::string k = clave(lineas[i]);
        ultima[k] = i;
        cantidad[k] += lineas[i].repeticiones;
    }
    std::vector<Linea> resultado;
    resultado.reserve(ultima.size());
    for (std::size_t i = 0; i < lineas.size(); ++i) {
        const std::string k = clave(lineas[i]);
        if (ultima[k] != i) continue;
        Linea l = lineas[i];
        l.repeticiones = cantidad[k];
        resultado.push_back(std::move(l));
    }
    return resultado;
}

// Texto en una sola linea: los saltos y tabulaciones pasan a espacios.
inline std::string unaLinea(std::string texto) {
    for (char& c : texto)
        if (c == '\n' || c == '\r' || c == '\t') c = ' ';
    return texto;
}

// "2026-12-12T21:42:01.123Z" (UTC) -> "18:42:01" en la hora local de la
// computadora. Si no se puede leer devuelve "".
inline std::string horaLocal(const std::string& fechaUtc) {
    int anio = 0, mes = 0, dia = 0, hora = 0, minuto = 0, segundo = 0;
    if (std::sscanf(fechaUtc.c_str(), "%d-%d-%dT%d:%d:%d", &anio, &mes, &dia, &hora, &minuto,
                    &segundo) != 6)
        return {};
    std::tm utc{};
    utc.tm_year = anio - 1900;
    utc.tm_mon = mes - 1;
    utc.tm_mday = dia;
    utc.tm_hour = hora;
    utc.tm_min = minuto;
    utc.tm_sec = segundo;
#ifdef _WIN32
    const std::time_t tiempo = _mkgmtime(&utc);
#else
    const std::time_t tiempo = timegm(&utc);
#endif
    if (tiempo == static_cast<std::time_t>(-1)) return {};
    std::tm local{};
#ifdef _WIN32
    if (localtime_s(&local, &tiempo) != 0) return {};
#else
    if (!localtime_r(&tiempo, &local)) return {};
#endif
    char buffer[16] = {};
    std::strftime(buffer, sizeof(buffer), "%H:%M:%S", &local);
    return buffer;
}

}  // namespace LineasConsola

#endif
