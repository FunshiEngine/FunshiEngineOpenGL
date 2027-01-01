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
#ifndef NOMBREUNICO_H
#define NOMBREUNICO_H

// Nombre por defecto de los objetos nuevos, sin repetir los del arbol de
// escena.
//
// Mismo criterio que GameScene ya usaba para "Camara N": un prefijo y un
// sufijo numerico creciente hasta encontrar un nombre libre. Vive en un header
// (mismo criterio que SoltarEnCarpeta.h: pocas lineas sin dependencias) para
// que lo compartan la factoria, la escena y los tests.
//
// Motivo: sin nombre, el arbol de escena cae al nombre de clase
// (SceneObjectTree: `if (etiqueta.empty()) etiqueta = demangle(...)`), asi que
// el usuario ve "SimpleObject" en vez del nombre del objeto, y como el vacio
// se guarda y se recarga fielmente, se queda asi para siempre.

#include <algorithm>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

#include "GameObject.h"

namespace NombresUnicos {

// Todos los nombres no vacios de `raiz` y TODO su subarbol (raiz puede ser
// nula: el caller que todavia no tiene escena sigue pidiendo un nombre libre).
inline void recolectar(const GameObject* nodo, std::vector<std::string>& nombres) {
    if (!nodo) return;
    const std::string nombre(nodo->inputName);
    if (!nombre.empty()) nombres.push_back(nombre);
    for (auto* hijo : nodo->getChildEntities()) {
        if (hijo) recolectar(dynamic_cast<const GameObject*>(hijo), nombres);
    }
}

inline std::vector<std::string> enUso(const GameObject* raiz) {
    std::vector<std::string> nombres;
    recolectar(raiz, nombres);
    return nombres;
}

// `base` si no esta tomada, si no `base 1`, `base 2`, ... hasta quedar libre.
// `contador` es una pista de arranque (se actualiza al final) para no escanear
// desde 1 cada vez: el mismo truco que el contador de camaras.
inline std::string porDefecto(const std::string& base, int& contador,
                              const GameObject* raiz) {
    const std::vector<std::string> nombres = enUso(raiz);
    int sufijo = contador > 0 ? contador : 1;
    for (;;) {
        const std::string candidato = base + " " + std::to_string(sufijo);
        bool libre = true;
        for (const std::string& n : nombres)
            if (n == candidato) {
                libre = false;
                break;
            }
        if (libre) break;
        ++sufijo;
    }
    contador = sufijo;
    return base + " " + std::to_string(sufijo);
}

// true si `nombre` es exactamente `base`, un espacio y un numero >= 1 escrito
// como lo escribe std::to_string (sin signo ni ceros a la izquierda); deja el
// numero en `sufijo`. Son los nombres que porDefecto y los nombres libres de
// los scripts comparan contra "base N".
inline bool sufijoNumerico(const char* nombre, const std::string& base, int& sufijo) {
    if (std::strlen(nombre) <= base.size() + 1) return false;
    if (std::memcmp(nombre, base.data(), base.size()) != 0 || nombre[base.size()] != ' ')
        return false;
    const char* p = nombre + base.size() + 1;
    if (*p < '1' || *p > '9') return false;
    long long valor = 0;
    for (; *p != '\0'; ++p) {
        if (*p < '0' || *p > '9') return false;
        valor = valor * 10 + (*p - '0');
        if (valor > std::numeric_limits<int>::max()) return false;
    }
    sufijo = static_cast<int>(valor);
    return true;
}

// Que nombres de la forma `base` y `base N` estan tomados.
struct SufijosEnUso {
    bool base = false;
    std::vector<int> numeros;

    void anotar(const char* nombre, const std::string& baseBuscada) {
        if (nombre[0] == '\0') return;
        int n = 0;
        if (baseBuscada == nombre) {
            base = true;
        } else if (sufijoNumerico(nombre, baseBuscada, n)) {
            numeros.push_back(n);
        }
    }

    // Primer N >= desde con `base N` libre. Ordena `numeros`.
    int primerLibreDesde(int desde) {
        std::sort(numeros.begin(), numeros.end());
        int sufijo = desde;
        while (std::binary_search(numeros.begin(), numeros.end(), sufijo)) ++sufijo;
        return sufijo;
    }
};

// Anota los nombres de `nodo` y de todo su subarbol (los mismos que recorre
// recolectar) sin copiarlos.
inline void anotarSubarbol(const GameObject* nodo, const std::string& base,
                           SufijosEnUso& uso) {
    if (!nodo) return;
    uso.anotar(nodo->inputName, base);
    for (auto* hijo : nodo->getChildEntities()) {
        if (hijo) anotarSubarbol(dynamic_cast<const GameObject*>(hijo), base, uso);
    }
}

// Deja `contador` en el mismo valor que porDefecto(base, contador, raiz), sin
// armar el nombre ni copiar los del arbol.
inline void avanzarContador(const std::string& base, int& contador,
                            const GameObject* raiz) {
    SufijosEnUso uso;
    anotarSubarbol(raiz, base, uso);
    contador = uso.primerLibreDesde(contador > 0 ? contador : 1);
}

} // namespace NombresUnicos

#endif // NOMBREUNICO_H
