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
#ifndef AVISOS_ESCENA_SCRIPT_H
#define AVISOS_ESCENA_SCRIPT_H

// Avisos de cambio de escena para los scripts: CargarEscena llega cuando la
// escena nueva ya esta abierta y todos sus scripts pasaron por onStart (al
// entrar en Play tambien llega, con la escena del inicio); DescargarEscena
// llega a los scripts de la escena que se deja, antes de su onStop, solo
// cuando la causa es un cambio de escena.
// Cada oyente es del script que lo registro: se quita solo al detenerlo o
// recargarlo. Todo se usa desde el hilo principal.

#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <string>

class AvisosEscenaScript {
public:
    using Dueno = const void*;

    enum class Aviso : int {
        CargarEscena = 1,
        DescargarEscena = 2,
    };

    struct Datos {
        Aviso aviso = Aviso::CargarEscena;
        std::string escena;  // la que se abrio o la que se deja
        std::string otra;    // la que se dejo (Cargar) o a la que se va (Descargar)
    };

    using Oyente = std::function<void(const Datos&)>;
    using Funcion = std::function<void()>;

    // Devuelve un id > 0. liberar se llama una vez cuando el oyente se quita.
    int suscribir(Dueno dueno, Aviso aviso, Oyente oyente, Funcion liberar = {});
    bool desuscribir(int id);
    // Quita los oyentes de ese dueno (nullptr: todos).
    void quitarDe(Dueno dueno);
    std::size_t oyentes(Dueno dueno = nullptr) const;

    void emitir(const Datos& datos);

    static AvisosEscenaScript& global();

private:
    struct Suscripcion {
        int id = 0;
        Dueno dueno = nullptr;
        Aviso aviso = Aviso::CargarEscena;
        Oyente oyente;
        Funcion liberar;
        bool activa = true;
        int enUso = 0;
    };
    std::map<int, std::shared_ptr<Suscripcion>> suscripciones_;
    int proximoId_ = 1;

    void soltar(const std::shared_ptr<Suscripcion>& s);
};

#endif
