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
// Servicios del sistema global de eventos para scripts (v24). Cada suscripcion
// queda asociada al script que la registra (TareasScript::duenoActual) y se
// limpia automaticamente al detenerlo, recargarlo o descargarlo.

#include "ScriptServiciosEventos.h"
#include "EventosScript.h"
#include "ScriptGameObject.h"
#include "ScriptRuntime.h"
#include "../Hilos/TareasScript.h"

#include <mutex>
#include <string>

namespace MotorScript {

namespace {

EventosScript& busEventos() {
    static std::once_flag unaVez;
    std::call_once(unaVez, [] {
        ScriptRuntime::alSoltarScript([](const void* instancia) {
            EventosScript::global().quitarDe(instancia);
        });
    });
    return EventosScript::global();
}

std::string texto(const char* s) { return s ? std::string(s) : std::string(); }

}  // namespace

std::int64_t serviciosEventoSuscribir(
    const FiltroEventoScriptC* filtroC,
    void (*oyente)(void* datos, const EventoScriptC* evento),
    void (*liberar)(void* datos), void* datos) {
    EventosScript::Funcion soltar;
    if (liberar) soltar = [liberar, datos] { liberar(datos); };
    if (!oyente || !filtroC || !filtroC->nombreEvento ||
        filtroC->nombreEvento[0] == '\0') {
        if (soltar) soltar();
        return 0;
    }

    EventosScript::Filtro filtro;
    filtro.nombreEvento = texto(filtroC->nombreEvento);
    filtro.objeto = filtroC->objeto;
    filtro.etiquetaA = texto(filtroC->etiquetaA);
    filtro.etiquetaB = texto(filtroC->etiquetaB);
    filtro.claveUnica = texto(filtroC->claveUnica);

    return busEventos().suscribir(
        TareasScript::duenoActual(), filtro,
        [oyente, datos](const EventosScript::Datos& d) {
            EventoScriptC ev{};
            ev.nombre = d.nombre.c_str();
            ev.origen = static_cast<int>(d.origen);
            ev.datos = d.datos.c_str();
            ev.emisor = d.emisor;
            ev.esColision = d.esColision;
            ev.tipoContacto = d.colision.tipoContacto;
            ev.objetoA = d.colision.objetoA;
            ev.objetoB = d.colision.objetoB;
            ev.colliderA = d.colision.colliderA;
            ev.colliderB = d.colision.colliderB;
            ev.idObjetoA = d.colision.idObjetoA;
            ev.idObjetoB = d.colision.idObjetoB;
            ev.nombreA = d.colision.nombreA.c_str();
            ev.nombreB = d.colision.nombreB.c_str();
            ev.etiquetaA = d.colision.etiquetaA.c_str();
            ev.etiquetaB = d.colision.etiquetaB.c_str();
            ev.puntoX = d.colision.punto[0];
            ev.puntoY = d.colision.punto[1];
            ev.puntoZ = d.colision.punto[2];
            ev.normalX = d.colision.normal[0];
            ev.normalY = d.colision.normal[1];
            ev.normalZ = d.colision.normal[2];
            ev.impulso = d.colision.impulso;
            ev.esSensor = d.colision.esSensor;
            oyente(datos, &ev);
        },
        std::move(soltar));
}

bool serviciosEventoDesuscribir(std::int64_t id) {
    return busEventos().desuscribir(id);
}

bool serviciosEventoPublicar(const char* nombre, const char* datos, void* emisor) {
    return busEventos().publicarPersonalizado(texto(nombre), texto(datos), emisor);
}

bool serviciosEventoEsDelMotor(const char* nombre) {
    return EventosScript::esEventoDelMotor(texto(nombre));
}

int serviciosEventoCantidadSuscriptores(const char* nombre) {
    return static_cast<int>(busEventos().oyentesDeEvento(texto(nombre)));
}

}  // namespace MotorScript
