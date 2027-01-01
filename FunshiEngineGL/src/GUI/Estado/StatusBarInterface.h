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
#ifndef STATUSBARINTERFACE_H
#define STATUSBARINTERFACE_H

#include "../GeneralUserInterface.h"
#include "../../Behaviour/ScriptRuntime.h"
#include "LineasConsola.h"
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

class SceneRegistry;
class EditorEventBus;

// Registro del editor: muestra el toolchain externo (compilador C++, javac,
// libjvm, cache de artefactos), el estado de los scripts de la escena y los
// diagnosticos. Se dibuja dentro de la pestana "Registro" de la Consola.
class StatusBarInterface : public GeneralUserInterface {
private:
    SceneRegistry* scene_ = nullptr;
    // Estado de compilacion publicado por GameScene cada frame.
    bool compilando_ = false;
    std::string actual_;
    std::size_t hecha_ = 0;
    std::size_t total_ = 0;
    std::vector<ScriptRuntime::ResultadoCarga> resultados_;
    bool toolchainListo_ = false;
    bool toolchainEnCurso_ = false;
    ScriptRuntime::EstadoHerramientas toolchain_;
    struct EstadoToolchainAsync {
        std::mutex mtx;
        bool listo = false;
        ScriptRuntime::EstadoHerramientas datos;
    };
    std::shared_ptr<EstadoToolchainAsync> toolchainAsync_ =
        std::make_shared<EstadoToolchainAsync>();
    // Mensaje temporal para feedback (p. ej. exportacion).
    std::string mensajeTemporal_;
    float temporizadorMensaje_ = 0.0f;
    // Canal de GUI interna (lo posee GUIManager; puntero NO propietario).
    EditorEventBus* busEditor = nullptr;
    // Respaldo del log de diagnosticos: ruta del archivo y si hay uno vigente.
    // Respaldo de "Limpiar": al lado del archivo del log vigente (cada proyecto
    // tiene el suyo). Se recalcula cuando el registro cambia de archivo.
    std::filesystem::path rutaRespaldo_;
    std::filesystem::path archivoLogVisto_;
    bool hayRespaldo_ = false;

    // Registro de la Consola: filtros por nivel, busqueda y la linea elegida
    // (por su nivel y texto, que no cambian al llegar mensajes nuevos).
    bool nivelesVisibles_[3] = {true, true, true};
    char busqueda_[128] = "";
    std::string elegida_;
    int cantidades_[3] = {0, 0, 0};
    // Dibujo con recorte: posiciones en lineasCache_ de las lineas que pasan
    // los filtros (se reutiliza entre cuadros), clave de la linea con su menu
    // contextual abierto y cantidad de lineas dibujadas en el ultimo cuadro.
    std::vector<std::size_t> indicesVisibles_;
    std::string claveMenuAbierto_;
    std::size_t lineasDibujadas_ = 0;

    // Cache de lineas agrupadas: solo se reconstruye cuando cambian los
    // diagnosticos, el estado de compilacion, el mensaje temporal, el idioma o
    // vence el intervalo corto de refresco de scripts en escena.
    std::vector<LineasConsola::Linea> lineasCache_;
    bool cacheLineasValida_ = false;
    std::uint64_t ultimaRevisionDiag_ = 0;
    std::uint64_t revisionEstadoLocal_ = 0;
    std::uint64_t ultimaRevisionLocal_ = 0;
    std::size_t ultimoIdioma_ = 0;
    std::chrono::steady_clock::time_point ultimoRefrescoEscena_{};

    // Junta en lineas el toolchain, los scripts de la escena, los
    // diagnosticos y el mensaje temporal, con los repetidos agrupados.
    const std::vector<LineasConsola::Linea>& obtenerLineasCacheadas();
    std::vector<LineasConsola::Linea> recogerLineas();
    void limpiarRegistro();
    void recuperarRegistro();
    void revisarArchivoLog();
    std::string textoRegistroVisible(bool soloElegida);

public:
    explicit StatusBarInterface(bool stateGUI);

    void bindScene(SceneRegistry* scene);
    void setEditorEventBus(EditorEventBus* bus);
    // Recibe estado de compilacion desde GameScene y lo convierte a log.
    void setEstadoCompilacion(
        bool enCurso, const std::string& actual, std::size_t hecha,
        std::size_t total,
        const std::vector<ScriptRuntime::ResultadoCarga>& resultados,
        bool overlayProgreso, bool overlayResultado);
    // Muestra un mensaje temporal en la barra de estado (p. ej. resultado de exportacion).
    void mostrarMensaje(const std::string& mensaje);

    // Controles del registro en la barra de la Consola: Limpiar, Recuperar,
    // filtros por nivel con su cantidad y buscador a la derecha.
    void dibujarBarraRegistro();
    void contentGUI() override;
    void printGUI() override;
    // Lineas del registro que dibujo el ultimo contentGUI(): solo las que
    // caen en la ventana, la elegida y la que tiene su menu abierto.
    std::size_t lineasDibujadas() const noexcept { return lineasDibujadas_; }
};

#endif // STATUSBARINTERFACE_H
