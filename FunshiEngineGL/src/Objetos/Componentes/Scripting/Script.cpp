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
#include "ScriptDetalle.h"
#include "../../GameObject.h"

Script::~Script() {
    liberarComportamiento();
}

void Script::setDllPath(std::string dllPath) {
    this->dllPath = dllPath; // guarda el path completo del fuente
    camposInspector_.clear();

    size_t lastSlash = dllPath.find_last_of("/\\");
    size_t lastDot = dllPath.find_last_of('.');

    bool esFuenteValida = !dllPath.empty() &&
                          (dllPath.find(".cpp") != std::string::npos ||
                           dllPath.find(".java") != std::string::npos ||
                           dllPath.find(".rs") != std::string::npos ||
                           dllPath.find(".kt") != std::string::npos);

    if (lastSlash != std::string::npos && lastDot != std::string::npos &&
        lastDot > lastSlash && esFuenteValida) {
        this->nameClass =
            dllPath.substr(lastSlash + 1, lastDot - lastSlash - 1);
    } else {
        this->nameClass = "Debe ser <ClassName>.cpp, .java, .rs o .kt";
    }

    // El fuente cambio: liberar handles/instancias previos antes de invalidar
    // para que recompile limpio en play mode sin filtrar bibliotecas ni refs JNI.
    liberarComportamiento();
    comportamiento_ = ComportamientoCargado{};
    cargado_ = false;
    arrancado_ = false;
    checkFuenteInicializado_ = false;
    error_.clear();
}

bool Script::cargarActual(std::string& error) {
    if (dllPath.empty()) {
        error = "No hay fuente de script asignado.";
        return false;
    }
    return ScriptRuntime::compilarYCargar(dllPath, nameClass, comportamiento_,
                                          error);
}

void Script::cargarSiNecesario() {
    if (cargado_ || dllPath.empty()) return;
    cargado_ = true;
    error_.clear();
    if (!cargarActual(error_)) {
        EventoDiagnostico evento;
        evento.nivel = NivelDiagnostico::Error;
        evento.modulo = "Scripts";
        evento.tipoExcepcion = "SCRIPT_LOAD_FAILED";
        evento.mensaje = "No se pudo cargar '" + dllPath + "': " + error_;
        if (diagnosticos_)
            diagnosticos_->registrar(std::move(evento));
        else
            RegistroDiagnosticos::global().registrar(std::move(evento));
        return;
    }
    camposInspector_ = metadatosCampos(comportamiento_.campos);

    // Servicios de escena (audio, busqueda, teclado): la instancia C++ recibe
    // la tabla aca; Java consulta las mismas tablas desde sus metodos nativos
    // Nativo.*. GameScene cablea el contexto real al entrar en Play, antes del
    // primer onStart.
    if (comportamiento_.lenguaje == "cpp" && comportamiento_.instancia)
        static_cast<IScriptBehaviour*>(comportamiento_.instancia)->servicios =
            MotorScript::tablaServicios();

    if (!comportamiento_.campos.empty()) {
        // Emparejar por NOMBRE el arbol leido del .escena con los campos que
        // expone el script recien compilado, ANTES de inyectarlo. Los campos
        // ausentes (script nuevo o SerializeField agregado despues) conservan
        // los valores iniciales de la instancia recien creada en lugar de
        // pisarlos con 0 / cadena vacia.
        const std::vector<ReflejoScripts::ValorCampo> valoresIniciales =
            ScriptRuntime::extraer(comportamiento_);
        valores_ = ReflejoScripts::alinearValores(
            std::move(valores_), comportamiento_.campos, valoresIniciales);
    }

    // Restaurar los valores de SerializeField persistidos en la escena sobre
    // la instancia recien compilada (reemplazos en caliente o editados).
    ScriptRuntime::inyectar(comportamiento_, valores_);
}

void Script::extraerValores() {
    if (comportamiento_.valido())
        valores_ = ScriptRuntime::extraer(comportamiento_);
}

void Script::recargar(GameObject* owner) {
    if (arrancado_) {
        extraerValores();
        if (activoEnPlay_) {
            ScriptRuntime::llamarDesactivar(comportamiento_, owner);
            activoEnPlay_ = false;
        }
        ScriptRuntime::llamarDetener(comportamiento_, owner);
        if (comportamiento_.falloRuntime)
            error_ = comportamiento_.errorRuntime;
    }
    ScriptRuntime::descargar(comportamiento_);
    cargado_ = false;
    arrancado_ = false;
    activoEnPlay_ = false;
    cargarSiNecesario();
}

bool Script::cambioFuenteConThrottle() const {
    if (!cargado_ || !comportamiento_.cargado || comportamiento_.precompilado ||
        !ScriptRuntime::hotReloadHabilitado()) {
        return false;
    }
    const auto ahora = std::chrono::steady_clock::now();
    if (checkFuenteInicializado_ &&
        (ahora - ultimoCheckFuente_ < std::chrono::milliseconds(500))) {
        return false;
    }
    ultimoCheckFuente_ = ahora;
    checkFuenteInicializado_ = true;
    return ScriptRuntime::cambioElFuente(comportamiento_);
}

bool Script::necesitaCompilar() const {
    return !dllPath.empty() && (!cargado_ || cambioFuenteConThrottle());
}

bool Script::listoEnCache() const {
    return !dllPath.empty() &&
           ScriptRuntime::tieneArtefactoVigente(dllPath, nameClass);
}

void Script::iniciarSiNecesario(GameObject* owner) {
    if (dllPath.empty() || aplazarCarga_ || arrancado_) return;
    if (!cargado_) {
        cargarSiNecesario();
        checkFuenteInicializado_ = true;
        ultimoCheckFuente_ = std::chrono::steady_clock::now();
    }
    if (!comportamiento_.valido() || comportamiento_.falloRuntime) {
        if (comportamiento_.falloRuntime) error_ = comportamiento_.errorRuntime;
        return;
    }
    if (!valores_.empty())
        ScriptRuntime::inyectar(comportamiento_, valores_);
    ScriptRuntime::llamarInicio(comportamiento_, owner);
    arrancado_ = true;
    activoEnPlay_ = !owner || owner->estaActivoEnJerarquia();
    if (!comportamiento_.falloRuntime && activoEnPlay_) {
        ScriptRuntime::llamarActivar(comportamiento_, owner);
    }
    if (comportamiento_.falloRuntime) error_ = comportamiento_.errorRuntime;
}

void Script::sincronizarEstadoActivo(GameObject* owner) {
    if (!arrancado_ || !owner || !comportamiento_.valido() ||
        comportamiento_.falloRuntime)
        return;
    const bool activoAhora = owner->estaActivoEnJerarquia();
    if (activoAhora == activoEnPlay_) return;
    activoEnPlay_ = activoAhora;
    if (activoAhora) {
        ScriptRuntime::llamarActivar(comportamiento_, owner);
    } else {
        ScriptRuntime::llamarDesactivar(comportamiento_, owner);
    }
    if (comportamiento_.falloRuntime) error_ = comportamiento_.errorRuntime;
}

bool Script::aplicarCarga(GameObject* owner) {
    if (!dllPath.empty() && !cargado_) {
        cargarSiNecesario();
        checkFuenteInicializado_ = true;
        ultimoCheckFuente_ = std::chrono::steady_clock::now();
        return comportamiento_.valido();
    }
    if (ScriptRuntime::cambioElFuente(comportamiento_)) {
        recargar(owner);
        checkFuenteInicializado_ = true;
        ultimoCheckFuente_ = std::chrono::steady_clock::now();
    }
    return comportamiento_.valido();
}

void Script::actualizar(GameObject* owner, float deltaTime) {
    if (dllPath.empty()) return;

    // La compilacion esta en la cola de GameScene: no compilar inline aca, la
    // cola aplica la carga en su turno (progreso visible en la barra).
    if (aplazarCarga_) return;

    if (!cargado_) {
        cargarSiNecesario();
        checkFuenteInicializado_ = true;
        ultimoCheckFuente_ = std::chrono::steady_clock::now();
    }
    if (!comportamiento_.valido() || comportamiento_.falloRuntime) {
        if (comportamiento_.falloRuntime) error_ = comportamiento_.errorRuntime;
        return;
    }

    // Hot reload: en editor consulta mtime con throttle; en runtime exportado
    // hotReloadHabilitado() es false y no toca disco.
    if (cambioFuenteConThrottle()) {
        recargar(owner);
        checkFuenteInicializado_ = true;
        ultimoCheckFuente_ = std::chrono::steady_clock::now();
    }
    if (!comportamiento_.valido()) return;

    if (!arrancado_) {
        // Reinyectar valores justo antes de iniciar: si el script se cargo en
        // edicion (o un objeto referenciado se agrego despues), ahora la escena
        // de juego esta activa y todas las referencias se resuelven a punteros vivos.
        if (!valores_.empty())
            ScriptRuntime::inyectar(comportamiento_, valores_);
        ScriptRuntime::llamarInicio(comportamiento_, owner);
        arrancado_ = true;
        activoEnPlay_ = !owner || owner->estaActivoEnJerarquia();
        if (!comportamiento_.falloRuntime && activoEnPlay_) {
            ScriptRuntime::llamarActivar(comportamiento_, owner);
        }
    }
    if (comportamiento_.falloRuntime) {
        error_ = comportamiento_.errorRuntime;
        return;
    }
    ScriptRuntime::llamarActualizar(comportamiento_, owner, deltaTime);
    if (comportamiento_.falloRuntime) error_ = comportamiento_.errorRuntime;
}

void Script::detener(GameObject* owner) {
    if (!arrancado_) return;
    if (activoEnPlay_) {
        ScriptRuntime::llamarDesactivar(comportamiento_, owner);
        activoEnPlay_ = false;
    }
    ScriptRuntime::llamarDetener(comportamiento_, owner);
    if (comportamiento_.falloRuntime) error_ = comportamiento_.errorRuntime;
    arrancado_ = false;
    extraerValores(); // que la GUI conserve los ultimos valores editados
}

void Script::notificarContacto(GameObject* owner, Collider* propio,
                               Collider* otro, TipoContacto tipo) {
    if (!arrancado_ || !comportamiento_.valido()) return;
    ScriptRuntime::llamarContacto(comportamiento_, owner, propio, otro, tipo);
    if (comportamiento_.falloRuntime) error_ = comportamiento_.errorRuntime;
}

void Script::liberarComportamiento() {
    if (!comportamiento_.cargado) return;
    camposInspector_ = metadatosCampos(comportamiento_.campos);
    ScriptRuntime::descargar(comportamiento_); // sin owner: no dispara onStop
    cargado_ = false;
    arrancado_ = false;
    activoEnPlay_ = false;
    aplazarCarga_ = false;
}
