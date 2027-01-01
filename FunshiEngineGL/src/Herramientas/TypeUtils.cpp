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
#include "TypeUtils.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <shared_mutex>
#include <typeinfo>
#include <unordered_map>
#include <utility>

#if defined(__GNUG__)
#include <cxxabi.h>
#include <cstdlib>
#endif

namespace {
// MSVC no "demanglea": typeid().name() ya viene en forma legible pero con el
// prefijo de verificacion de compilador ("class Transform", "struct XCoord").
// Esos prefijos no son plataforma-portables: en Linux el demangle produce el
// nombre pelado ("Transform") y la serializacion de la escena pierde consistencia
// en Windows (ComponentFactory no reconoce "class Transform" al deserializar).
void quitarPrefijoClassKey(std::string& nombre) {
    constexpr const char* prefijos[] = {"class ", "struct ", "union ", "enum "};
    for (const char* prefijo : prefijos) {
        const std::size_t len = std::char_traits<char>::length(prefijo);
        if (nombre.rfind(prefijo, 0) == 0) {
            nombre.erase(0, len);
            break;
        }
    }
}
} // namespace

std::string demangle(const char* name) {
#if defined(__GNUG__)
    int status = 0;
    char* demangled = abi::__cxa_demangle(name, nullptr, nullptr, &status);
    std::string result((status == 0 && demangled) ? demangled : name);
    std::free(demangled);
    return result;
#else
    // En MSVC no necesita demangling, pero si normalizacion del prefijo de tipo
    // para que los nombres serializados coincidan con los de GCC/Linux.
    std::string resultado = name ? name : "";
    quitarPrefijoClassKey(resultado);
    return resultado;
#endif
}

std::string nombreSimpleTipo(const std::string& nombre) {
    std::string base = demangle(nombre.c_str());
    // Un nombre persistido en un archivo puede traer el prefijo de class-key
    // aunque el demangle de la plataforma no lo toque: p. ej. "class Transform"
    // escrito por un build de Windows y leido en Linux.
    quitarPrefijoClassKey(base);
    // Namespace: se queda con el ultimo componente ("Objetos::Componentes::Color"
    // -> "Color"), que es la clave con la que se registran los componentes.
    const std::size_t separador = base.rfind("::");
    if (separador != std::string::npos) base = base.substr(separador + 2);
    return base;
}

namespace {

// Cache global de nombres simples por tipo, indexada por el nombre crudo de
// typeid() (el mismo criterio de igualdad que std::type_index en GCC). Se
// guarda la copia del nombre crudo y no el type_info: el type_info de un tipo
// definido en una biblioteca de scripts deja de existir al descargarla. Los
// nodos de unordered_map no se mueven al crecer, asi que las referencias a la
// clave y al nombre son estables. No se destruye nunca: puede consultarse
// desde destructores de objetos estaticos al cerrar.
struct CacheNombresTipo {
    std::shared_mutex mutex;
    std::unordered_map<std::string, std::string> nombres;
};

CacheNombresTipo& cacheNombresTipo() {
    static CacheNombresTipo* cache = new CacheNombresTipo();
    return *cache;
}

// Devuelve la entrada (nombre crudo, nombre simple) del tipo, calculandola la
// primera vez.
const std::pair<const std::string, std::string>& buscarOCalcularNombre(
    const std::type_info& tipo) {
    CacheNombresTipo& cache = cacheNombresTipo();
    std::string crudo(tipo.name());
    {
        std::shared_lock<std::shared_mutex> lectura(cache.mutex);
        auto it = cache.nombres.find(crudo);
        if (it != cache.nombres.end()) return *it;
    }
    std::string simple = nombreSimpleTipo(crudo);
    std::unique_lock<std::shared_mutex> escritura(cache.mutex);
    return *cache.nombres.emplace(std::move(crudo), std::move(simple)).first;
}

// Atajo por hilo indexado por la direccion del type_info: evita el hash y el
// bloqueo en las consultas repetidas. La entrada se confirma comparando el
// nombre crudo guardado en la cache global con el del tipo consultado, de modo
// que una direccion reutilizada por otro tipo (biblioteca descargada y otra
// cargada en su lugar) no devuelve un nombre ajeno. Es de tamano fijo y
// trivialmente destructible (sigue usable durante el cierre del hilo); una
// colision solo reemplaza la entrada.
struct EntradaAtajoNombre {
    const std::type_info* tipo;
    const char* crudo;
    const std::string* nombre;
};
constexpr std::size_t kEntradasAtajoNombre = 64;
thread_local EntradaAtajoNombre atajoNombres[kEntradasAtajoNombre] = {};

} // namespace

const std::string& nombreSimpleTipo(const std::type_info& tipo) {
    const std::uintptr_t direccion = reinterpret_cast<std::uintptr_t>(&tipo);
    EntradaAtajoNombre& entrada =
        atajoNombres[(direccion >> 4) % kEntradasAtajoNombre];
    if (entrada.tipo == &tipo && std::strcmp(entrada.crudo, tipo.name()) == 0)
        return *entrada.nombre;
    const auto& par = buscarOCalcularNombre(tipo);
    entrada.tipo = &tipo;
    entrada.crudo = par.first.c_str();
    entrada.nombre = &par.second;
    return par.second;
}