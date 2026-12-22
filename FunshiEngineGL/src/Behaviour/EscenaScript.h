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
// Escenas y datos de la partida para scripts C++ (servicios v18 y v22). Se
// usan desde IScriptBehaviour con escenas() y partida():
//
//   escenas().alCargarEscena([this](const std::string& escena,
//                                   const std::string& anterior) { ... });
//   if (ganaste) escenas().cargar("Nivel 2");   // al terminar el frame
//
//   partida().fijar("vidas", 3);
//   int vidas = static_cast<int>(partida().numero("vidas", 3));
//   partida().guardar("guardado/partida.json");
//
// Solo vale el primer cambio de escena que se pide en cada frame. Los
// oyentes son de este script: se quitan solos al detenerlo o recargarlo.
// Todo se usa desde el hilo principal.
#ifndef FUNSHI_ESCENA_SCRIPT_H
#define FUNSHI_ESCENA_SCRIPT_H

#include "ScriptGameObject.h"

#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace MotorScript {

class Escenas {
public:
    explicit Escenas(const ScriptServices* s) : s_(s && s->version >= 18 ? s : nullptr) {}

    // Pide pasar a la escena (nombre sin distinguir mayusculas, o id) al
    // terminar el frame. false si no existe o si ya se pidio otra en este frame.
    bool cargar(const std::string& nombre) const {
        return s_ && s_->cargarEscena(nombre.c_str());
    }
    // Pasa a la escena llevando la instancia de objeto indicada (y sus hijos).
    bool cargar(const std::string& nombre, void* objeto) const {
        if (!objeto || !llevar(objeto)) return false;
        return cargar(nombre);
    }
    bool cargarIndice(int indice) const { return v22() && s_->cargarEscenaIndice(indice); }
    bool cargarIndice(int indice, void* objeto) const {
        if (!objeto || !llevar(objeto)) return false;
        return cargarIndice(indice);
    }
    // Marca una instancia (y sus hijos) para llevarla en el proximo cambio de escena.
    bool llevar(void* objeto) const {
        return v23() && objeto && s_->llevarObjetoAEscena(objeto);
    }
    // Marca o desmarca una instancia para que sobreviva a todos los cambios de escena.
    bool mantenerEntreEscenas(void* objeto, bool mantener = true) const {
        return v23() && objeto && s_->mantenerObjetoEntreEscenas(objeto, mantener);
    }
    // Marca una instancia persistente con clave unica: si ya existe otra
    // instancia viva con la misma clave, desactiva y destruye el duplicado y
    // devuelve false. Con reemplazarCopiasPorNombre=true descarta tambien
    // copias del mismo nombre en cualquier escena destino antes de restaurar.
    bool mantenerUnico(void* objeto, const std::string& clave,
                       bool reemplazarCopiasPorNombre = false) const {
        if (!objeto || clave.empty()) return false;
        if (v27() && s_->mantenerObjetoUnicoEntreEscenasOpciones) {
            return s_->mantenerObjetoUnicoEntreEscenasOpciones(
                objeto, clave.c_str(), reemplazarCopiasPorNombre);
        }
        return !reemplazarCopiasPorNombre && v26() &&
               s_->mantenerObjetoUnicoEntreEscenas(objeto, clave.c_str());
    }
    bool esPersistente(const void* objeto) const {
        return v23() && objeto && s_->esObjetoPersistente(objeto);
    }
    // Vuelve a empezar la escena abierta.
    bool recargar() const { return v22() && s_->recargarEscena(); }
    std::string actual() const { return texto(s_ ? s_->escenaActual() : nullptr); }
    std::string actualId() const { return texto(v22() ? s_->escenaActualId() : nullptr); }
    int actualIndice() const { return v22() ? s_->escenaActualIndice() : -1; }
    int cantidad() const { return s_ ? s_->cantidadEscenas() : 0; }
    std::string nombre(int indice) const {
        return texto(s_ ? s_->nombreEscena(indice) : nullptr);
    }
    bool existe(const std::string& nombre) const {
        return v22() && s_->existeEscena(nombre.c_str());
    }

    // --- Avisos. Devuelven un id para quitarOyente (0 si no se pudo). ---
    // La escena ya esta abierta y todos sus scripts pasaron por onStart
    // (tambien al entrar en Play, con anterior vacia).
    int alCargarEscena(std::function<void(const std::string& escena,
                                          const std::string& anterior)> f) const {
        return suscribir(1, std::move(f));
    }
    // Esta escena se deja por otra; llega antes de onStop.
    int alDescargarEscena(std::function<void(const std::string& escena,
                                             const std::string& siguiente)> f) const {
        return suscribir(2, std::move(f));
    }
    bool quitarOyente(int id) const { return v22() && s_->escenaDesuscribir(id); }

private:
    const ScriptServices* s_;

    bool v22() const { return s_ && s_->version >= 22; }
    bool v23() const { return s_ && s_->version >= 23; }
    bool v26() const { return s_ && s_->version >= 26; }
    bool v27() const { return s_ && s_->version >= 27; }
    static std::string texto(const char* t) { return t ? std::string(t) : std::string(); }

    struct Oyente {
        std::function<void(const std::string&, const std::string&)> f;
        static void llamar(void* d, const AvisoEscenaScript* a) {
            static_cast<Oyente*>(d)->f(texto(a->escena), texto(a->otra));
        }
        static void liberar(void* d) { delete static_cast<Oyente*>(d); }
    };
    int suscribir(int aviso,
                  std::function<void(const std::string&, const std::string&)> f) const {
        if (!v22() || !f) return 0;
        auto* o = new Oyente{std::move(f)};
        return s_->escenaSuscribir(aviso, &Oyente::llamar, &Oyente::liberar, o);
    }
};

// Datos de la partida: sobreviven a los cambios de escena y a las recargas,
// y se borran al detener el juego.
class Partida {
public:
    enum class Tipo : int { Ninguno = 0, Numero = 1, Texto = 2, Logico = 3, Json = 4 };

    explicit Partida(const ScriptServices* s) : s_(s && s->version >= 22 ? s : nullptr) {}

    bool disponible() const { return s_ != nullptr; }

    bool fijar(const std::string& clave, double valor) const {
        return s_ && s_->partidaFijarNumero(clave.c_str(), valor);
    }
    bool fijar(const std::string& clave, int valor) const {
        return fijar(clave, static_cast<double>(valor));
    }
    bool fijar(const std::string& clave, bool valor) const {
        return s_ && s_->partidaFijarLogico(clave.c_str(), valor);
    }
    bool fijar(const std::string& clave, const std::string& valor) const {
        return s_ && s_->partidaFijarTexto(clave.c_str(), valor.c_str());
    }
    bool fijar(const std::string& clave, const char* valor) const {
        return fijar(clave, std::string(valor ? valor : ""));
    }
    // valorJson: una lista o un objeto en JSON, por ejemplo {"llaves":2}.
    bool fijarJson(const std::string& clave, const std::string& valorJson) const {
        return s_ && s_->partidaFijarJson(clave.c_str(), valorJson.c_str());
    }

    Tipo tipo(const std::string& clave) const {
        return s_ ? static_cast<Tipo>(s_->partidaTipo(clave.c_str())) : Tipo::Ninguno;
    }
    bool existe(const std::string& clave) const { return tipo(clave) != Tipo::Ninguno; }
    // Sin la clave, o de otro tipo: porDefecto.
    double numero(const std::string& clave, double porDefecto = 0.0) const {
        return s_ ? s_->partidaNumero(clave.c_str(), porDefecto) : porDefecto;
    }
    std::string texto(const std::string& clave, const std::string& porDefecto = "") const {
        const char* t = s_ ? s_->partidaTexto(clave.c_str()) : nullptr;
        return t ? std::string(t) : porDefecto;
    }
    bool logico(const std::string& clave, bool porDefecto = false) const {
        return s_ ? s_->partidaLogico(clave.c_str(), porDefecto) : porDefecto;
    }
    // Cualquier valor como JSON ("" sin la clave).
    std::string json(const std::string& clave) const {
        const char* t = s_ ? s_->partidaJson(clave.c_str()) : nullptr;
        return t ? std::string(t) : std::string();
    }

    bool borrar(const std::string& clave) const {
        return s_ && s_->partidaBorrar(clave.c_str());
    }
    void limpiar() const {
        if (s_) s_->partidaLimpiar();
    }
    // En orden alfabetico.
    std::vector<std::string> claves() const {
        std::vector<std::string> salida;
        if (!s_) return salida;
        const int n = s_->partidaCantidad();
        for (int i = 0; i < n; ++i)
            if (const char* c = s_->partidaClave(i)) salida.emplace_back(c);
        return salida;
    }

    // Guarda todo en un archivo JSON y lo vuelve a leer (cargar reemplaza
    // todo; si falla no cambia nada). Ruta relativa a la carpeta del juego.
    bool guardar(const std::string& ruta) const {
        return s_ && s_->partidaGuardar(ruta.c_str());
    }
    bool cargar(const std::string& ruta) const {
        return s_ && s_->partidaCargar(ruta.c_str());
    }
    // Directorio portable de guardado del juego (v26).
    std::string directorioGuardado() const {
        if (!s_ || s_->version < 26 || !s_->directorioGuardado) return {};
        const char* p = s_->directorioGuardado();
        return p ? std::string(p) : std::string();
    }
    // Guarda o carga en la carpeta portable de usuario (ruta relativa sin '..').
    bool guardarEnUsuario(const std::string& nombreArchivoRelativo) const {
        return s_ && s_->version >= 26 && s_->partidaGuardarEnUsuario &&
               s_->partidaGuardarEnUsuario(nombreArchivoRelativo.c_str());
    }
    bool guardarEnUsuarioPorPrefijo(const std::string& nombreArchivoRelativo,
                                    const std::string& prefijo) const {
        return s_ && s_->version >= 27 && s_->partidaGuardarEnUsuarioPorPrefijo &&
               s_->partidaGuardarEnUsuarioPorPrefijo(
                   nombreArchivoRelativo.c_str(), prefijo.c_str());
    }
    bool cargarDeUsuario(const std::string& nombreArchivoRelativo,
                         bool mezclar = false) const {
        if (!s_) return false;
        if (s_->version >= 27 && s_->partidaCargarDeUsuarioOpciones) {
            return s_->partidaCargarDeUsuarioOpciones(
                nombreArchivoRelativo.c_str(), mezclar);
        }
        return !mezclar && s_->version >= 26 && s_->partidaCargarDeUsuario &&
               s_->partidaCargarDeUsuario(nombreArchivoRelativo.c_str());
    }
    // Variante asincrona de guardarEnUsuario: serializa en el hilo principal,
    // escribe en segundo plano y entrega el resultado en el hilo principal.
    int guardarEnUsuarioAsincrono(const std::string& nombreArchivoRelativo,
                                  std::function<void(bool)> alTerminar = {}) const {
        if (!s_ || s_->version < 26 || !s_->partidaGuardarEnUsuarioAsincrono)
            return 0;
        if (!alTerminar) {
            return s_->partidaGuardarEnUsuarioAsincrono(
                nombreArchivoRelativo.c_str(), nullptr, nullptr, nullptr);
        }
        auto* cb = new CallbackGuardado{std::move(alTerminar)};
        return s_->partidaGuardarEnUsuarioAsincrono(
            nombreArchivoRelativo.c_str(), &CallbackGuardado::llamar,
            &CallbackGuardado::liberar, cb);
    }
    int guardarEnUsuarioPorPrefijoAsincrono(
        const std::string& nombreArchivoRelativo, const std::string& prefijo,
        std::function<void(bool)> alTerminar = {}) const {
        if (!s_ || s_->version < 27 ||
            !s_->partidaGuardarEnUsuarioPorPrefijoAsincrono)
            return 0;
        if (!alTerminar) {
            return s_->partidaGuardarEnUsuarioPorPrefijoAsincrono(
                nombreArchivoRelativo.c_str(), prefijo.c_str(), nullptr,
                nullptr, nullptr);
        }
        auto* cb = new CallbackGuardado{std::move(alTerminar)};
        return s_->partidaGuardarEnUsuarioPorPrefijoAsincrono(
            nombreArchivoRelativo.c_str(), prefijo.c_str(),
            &CallbackGuardado::llamar, &CallbackGuardado::liberar, cb);
    }
    // Suscripcion reactiva a cambios de una clave exacta o por prefijo (v27).
    std::uint64_t alCambiar(const std::string& clave,
                            std::function<void(const std::string&)> cb) const {
        return suscribirCambio(clave, false, std::move(cb));
    }
    std::uint64_t alCambiarPrefijo(
        const std::string& prefijo,
        std::function<void(const std::string&)> cb) const {
        return suscribirCambio(prefijo, true, std::move(cb));
    }
    bool desuscribirCambio(std::uint64_t id) const {
        return s_ && s_->version >= 27 && s_->partidaDesuscribirCambio &&
               s_->partidaDesuscribirCambio(id);
    }

private:
    struct CallbackGuardado {
        std::function<void(bool)> f;
        static void llamar(void* d, bool ok) {
            static_cast<CallbackGuardado*>(d)->f(ok);
        }
        static void liberar(void* d) { delete static_cast<CallbackGuardado*>(d); }
    };
    struct CallbackCambio {
        std::function<void(const std::string&)> f;
        static void llamar(void* d, const char* clave) {
            static_cast<CallbackCambio*>(d)->f(clave ? std::string(clave)
                                                     : std::string());
        }
        static void liberar(void* d) { delete static_cast<CallbackCambio*>(d); }
    };
    std::uint64_t suscribirCambio(
        const std::string& patron, bool esPrefijo,
        std::function<void(const std::string&)> cb) const {
        if (!s_ || s_->version < 27 || !s_->partidaSuscribirCambio || !cb)
            return 0;
        auto* o = new CallbackCambio{std::move(cb)};
        return s_->partidaSuscribirCambio(patron.c_str(), esPrefijo,
                                          &CallbackCambio::llamar,
                                          &CallbackCambio::liberar, o);
    }
    const ScriptServices* s_;
};

}  // namespace MotorScript

#endif  // FUNSHI_ESCENA_SCRIPT_H
