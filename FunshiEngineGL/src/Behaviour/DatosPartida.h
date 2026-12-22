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
#ifndef DATOS_PARTIDA_H
#define DATOS_PARTIDA_H

// Datos de la partida para los scripts: pares clave/valor (numero, texto,
// verdadero/falso o JSON) que sobreviven a los cambios de escena y a las
// recargas de scripts, y se borran al detener el juego. Se pueden guardar en
// un archivo y volver a leer (por ejemplo para guardar el progreso).
// Todo se usa desde el hilo principal.

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

class DatosPartida {
public:
    enum class Tipo : int { Ninguno = 0, Numero = 1, Texto = 2, Logico = 3, Json = 4 };

    static constexpr std::size_t kMaxClave = 256;
    static constexpr std::size_t kMaxClaves = 65536;
    // Tope de un texto o JSON guardado en una clave y de un archivo leido.
    static constexpr std::size_t kMaxTexto = 4 * 1024 * 1024;
    static constexpr std::size_t kMaxArchivo = 64 * 1024 * 1024;

    bool fijarNumero(const std::string& clave, double valor);
    bool fijarTexto(const std::string& clave, const std::string& valor);
    bool fijarLogico(const std::string& clave, bool valor);
    // valorJson tiene que ser JSON valido; false si no lo es.
    bool fijarJson(const std::string& clave, const std::string& valorJson);

    Tipo tipo(const std::string& clave) const;
    bool existe(const std::string& clave) const;
    // Sin la clave, o si es de otro tipo, devuelve porDefecto.
    double numero(const std::string& clave, double porDefecto = 0.0) const;
    std::string texto(const std::string& clave, const std::string& porDefecto = {}) const;
    bool logico(const std::string& clave, bool porDefecto = false) const;
    // El valor como JSON (cualquier tipo); "" sin la clave.
    std::string json(const std::string& clave) const;

    bool borrar(const std::string& clave);
    void limpiar();
    std::size_t cantidad() const noexcept { return valores_.size(); }
    // Claves en orden alfabetico.
    std::vector<std::string> claves() const;

    // Serializa el estado actual a JSON legible (hilo principal).
    std::string serializarJson() const;
    // Serializa solo las claves que comienzan por `prefijo` (o todas si vacio).
    std::string serializarJsonPorPrefijo(const std::string& prefijo) const;
    // Escribe texto arbitrario de forma atomica (.tmp + rename), reutilizable
    // por guardado sincronico y asincrono.
    static bool escribirTextoAtomico(const std::string& ruta,
                                     const std::string& texto,
                                     std::string* error = nullptr);
    // Escribe todo como un objeto JSON (primero a un temporal y despues lo
    // reemplaza, asi un corte no deja el archivo a medias).
    bool guardar(const std::string& ruta, std::string* error = nullptr) const;
    // Reemplaza todo por lo del archivo. Si falla, no cambia nada.
    bool cargar(const std::string& ruta, std::string* error = nullptr);
    // Carga desde archivo; con mezclar=true conserva claves previas no presentes.
    bool cargar(const std::string& ruta, bool mezclar, std::string* error = nullptr);

    // Suscripcion reactiva a cambios de claves (exacta o por prefijo).
    using CallbackCambio = std::function<void(const std::string& clave)>;
    std::uint64_t suscribirCambio(const void* dueno, const std::string& patron,
                                  bool esPrefijo, CallbackCambio cb,
                                  std::function<void()> liberar = {});
    bool desuscribirCambio(std::uint64_t id);
    void quitarOyentesDe(const void* dueno);

    static DatosPartida& global();

private:
    struct SuscripcionCambio {
        std::uint64_t id = 0;
        const void* dueno = nullptr;
        std::string patron;
        bool esPrefijo = false;
        CallbackCambio callback;
        std::function<void()> liberar;
        bool activa = true;
        bool enUso = false;
        bool liberada = false;

        void liberarSeguro() {
            if (!liberada) {
                liberada = true;
                callback = nullptr;
                auto fn = std::move(liberar);
                liberar = nullptr;
                if (fn) fn();
            }
        }
    };

    std::map<std::string, nlohmann::json> valores_;
    std::vector<std::shared_ptr<SuscripcionCambio>> oyentes_;
    std::uint64_t proximoIdOyente_ = 1;
    int profundidadEmision_ = 0;

    bool fijar(const std::string& clave, nlohmann::json valor);
    void notificarCambio(const std::string& clave);
    static bool claveValida(const std::string& clave);
    static Tipo tipoDe(const nlohmann::json& valor);
};

#endif
