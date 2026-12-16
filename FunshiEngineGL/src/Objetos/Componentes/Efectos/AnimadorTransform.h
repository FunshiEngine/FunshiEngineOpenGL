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
#ifndef OBJETOS_ANIMADORTRANSFORM_H
#define OBJETOS_ANIMADORTRANSFORM_H

#include <memory>
#include <string>

#include "../../../Animacion/ClipAnimacion.h"
#include "../../../Animacion/GrafoAnimacion.h"
#include "../Nucleo/Component.h"

// Componente de animacion declarativa de Transform (3D y 2D): reproduce un
// ClipAnimacion cargado desde JSON (.anim.json) interpolando posicion,
// rotacion y escala sobre el Transform del objeto en cada frame de juego.
//
// El tiempo actual y el clip parseado son estado de ejecucion y no se
// serializan: al cargar la escena, el clip se vuelve a leer desde `rutaClip_`.
class AnimadorTransform : public Component {
public:
    AnimadorTransform();

    // Ruta del clip JSON, relativa a la raiz de assets del proyecto.
    const std::string& rutaClip() const noexcept { return rutaClip_; }
    // Fija la ruta y recarga el clip desde disco (reinicia el tiempo a 0).
    // Si el archivo no existe o es invalido, el motivo queda en `errorClip()`.
    void setRutaClip(const std::string& ruta);

    // Asigna un clip directamente en memoria (util para previews y tests).
    void setClipEnMemoria(std::shared_ptr<const ClipAnimacion> clip);

    const std::shared_ptr<const ClipAnimacion>& clip() const noexcept {
        return clip_;
    }
    const std::string& errorClip() const noexcept { return errorClip_; }

    float velocidad() const noexcept { return velocidad_; }
    void setVelocidad(float velocidad) noexcept;

    bool bucle() const noexcept { return bucle_; }
    void setBucle(bool bucle) noexcept { bucle_ = bucle; }

    bool reproduciendo() const noexcept { return reproduciendo_; }
    void setReproduciendo(bool reproduciendo) noexcept {
        reproduciendo_ = reproduciendo;
    }

    float tiempoActual() const noexcept { return tiempoActual_; }
    void setTiempoActual(float tiempo) noexcept;
    float duracion() const noexcept { return clip_ ? clip_->duracion() : 0.0f; }

    void reiniciar() noexcept {
        tiempoActual_ = 0.0f;
        clipFinalizado_ = false;
    }

    // Diagrama de estados opcional (.animgraph.json).
    const std::string& rutaGrafoEstado() const noexcept { return rutaGrafoEstado_; }
    void setRutaGrafoEstado(const std::string& ruta);
    void setGrafoEnMemoria(std::shared_ptr<const GrafoAnimacion> grafo);
    const std::shared_ptr<const GrafoAnimacion>& grafo() const noexcept {
        return grafo_;
    }
    const std::string& errorGrafo() const noexcept { return errorGrafo_; }
    void recargarGrafoEstado();

    MaquinaEstadosAnimacion& maquinaEstados() noexcept { return maquina_; }
    const MaquinaEstadosAnimacion& maquinaEstados() const noexcept {
        return maquina_;
    }

    void setParamBool(const std::string& nombre, bool valor) {
        maquina_.setBool(nombre, valor);
    }
    void setParamInt(const std::string& nombre, int valor) {
        maquina_.setInt(nombre, valor);
    }
    void setParamFloat(const std::string& nombre, float valor) {
        maquina_.setFloat(nombre, valor);
    }
    void dispararTrigger(const std::string& nombre) {
        maquina_.dispararTrigger(nombre);
    }
    std::string nombreEstadoActual() const {
        return maquina_.nombreEstadoActual();
    }

    // Aplica la pose del instante `tiempoActual_` al Transform del objeto
    // (sin avanzar el reloj). Util para vista previa o tras reiniciar.
    void aplicarPoseActual(GameObject& owner) const;

    void onUpdate(GameObject& owner, float deltaTime) override;

protected:
    void serializeComponent(std::ofstream* file) override;
    void deserializeComponent(std::ifstream* file) override;
    void onLoaded(GameObject& owner) override;

private:
    void recargarClip();
    void aplicarEstadoActual();

    std::string rutaClip_;
    std::string rutaGrafoEstado_;
    float velocidad_ = 1.0f;
    bool bucle_ = true;
    bool reproduciendo_ = true;

    // Estado de ejecucion (no se serializa).
    float tiempoActual_ = 0.0f;
    bool clipFinalizado_ = false;
    int ultimoEstadoAplicadoId_ = 0;
    std::shared_ptr<const ClipAnimacion> clip_;
    std::string errorClip_;
    std::shared_ptr<const GrafoAnimacion> grafo_;
    std::string errorGrafo_;
    MaquinaEstadosAnimacion maquina_;
};

#endif // OBJETOS_ANIMADORTRANSFORM_H
