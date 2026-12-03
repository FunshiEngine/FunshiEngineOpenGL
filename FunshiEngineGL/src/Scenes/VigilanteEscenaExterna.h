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
#ifndef VIGILANTEESCENAEXTERNA_H
#define VIGILANTEESCENAEXTERNA_H

#include <cstdint>
#include <memory>
#include <string>

class FileSystemWatcher;

// Vigila cambios externos sobre los archivos de escena en disco
// (Memory/Binarios/SceneBBDDObjetos.txt, SceneSceneAssets.json y Scene/*.db)
// y mantiene la bandera de cambios locales sin guardar (Memory/.editor_dirty).
// El motor es completamente independiente de herramientas externas: simplemente
// publica si tiene cambios locales sin guardar y recarga cuando el disco cambia
// externamente y no hay edicion local pendiente.
class VigilanteEscenaExterna {
public:
    struct SelloEscena {
        std::int64_t maxMtimeNs = 0;
        std::uint64_t cantidadArchivos = 0;
        std::uint64_t bytesTotales = 0;

        bool operator==(const SelloEscena& otro) const noexcept {
            return maxMtimeNs == otro.maxMtimeNs &&
                   cantidadArchivos == otro.cantidadArchivos &&
                   bytesTotales == otro.bytesTotales;
        }
        bool operator!=(const SelloEscena& otro) const noexcept {
            return !(*this == otro);
        }
    };

    VigilanteEscenaExterna();
    ~VigilanteEscenaExterna();

    VigilanteEscenaExterna(const VigilanteEscenaExterna&) = delete;
    VigilanteEscenaExterna& operator=(const VigilanteEscenaExterna&) = delete;

    // Configura las rutas a vigilar (directorio Memory/ y rutas de escena).
    // Debe llamarse al cargar una escena.
    void configurar(const std::string& directorioMemory,
                    const std::string& pathTxt,
                    const std::string& semiPath,
                    float debounceSegundos = 0.18f);

    // Registra el sello actual en disco como propio (llamar tras loadScene o saveScene).
    void marcarSincronizadoConDisco();

    // Actualiza la bandera en disco (Memory/.editor_dirty). Si sucia=true la crea
    // con el PID actual; si sucia=false la elimina.
    void fijarCambiosSinGuardar(bool sucia);
    bool tieneCambiosSinGuardar() const noexcept { return cambiosSinGuardar_; }

    // Elimina la bandera .editor_dirty (llamar al cerrar o cambiar de proyecto).
    void limpiarBanderaDirty();

    // Avanza el reloj de debounce y consulta cambios en disco. Devuelve true una
    // sola vez cuando los archivos en disco cambiaron externamente y ya paso la
    // ventana de debounce sin nuevas escrituras.
    bool actualizarYDetectarCambioExterno(float dt);

    // Consulta estatica: verifica si Memory/.editor_dirty existe y pertenece a
    // un proceso vivo. Si el proceso ya murio (crash), limpia el archivo rancio
    // y devuelve false.
    static bool hayCambiosSinGuardarEnDisco(const std::string& directorioMemory,
                                            int* outPid = nullptr);

    static std::string rutaBanderaDirty(const std::string& directorioMemory);
    static SelloEscena calcularSelloDisco(const std::string& pathTxt,
                                          const std::string& semiPath);

private:
    std::string directorioMemory_;
    std::string pathTxt_;
    std::string semiPath_;
    std::unique_ptr<FileSystemWatcher> vigilanteBinarios_;

    SelloEscena selloSincronizado_;
    SelloEscena selloObservado_;
    float debounceSegundos_ = 0.18f;
    float acumuladorDebounce_ = 0.0f;
    float acumuladorPoll_ = 0.0f;
    bool cambioPendienteDebounce_ = false;
    bool cambiosSinGuardar_ = false;
    bool configurado_ = false;
};

#endif
