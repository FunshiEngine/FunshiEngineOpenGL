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
#include "HerramientaTerreno.h"

#include <algorithm>
#include <memory>

#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>

#include "RayoPantalla.h"
#include "../Registro/SceneRegistry.h"
#include "../../Comandos/GestorComandos.h"
#include "../../Comandos/Terreno/PincelTerrenoComando.h"
#include "../../Objetos/GameObject.h"
#include "../../Objetos/Componentes/Escena/CameraComponent.h"
#include "../../Objetos/Componentes/Escena/Transform.h"
#include "../../Objetos/Componentes/Terreno/Terreno.h"
#include "../../Rendering/Terreno/TerrenoRenderer.h"

namespace {

// Rayo del mouse en el espacio local del objeto. El mouse se cuenta desde la
// esquina de la vista y la proyeccion usa su proporcion.
bool rayoLocal(CameraComponent* camara, GameObject* objeto, const VistaEscena& vistaEscena,
               Rayo& salida) {
    Transform* global = objeto->getGlobalTransform();
    if (!camara || !global || !vistaEscena.valida()) return false;
    const ImGuiIO& io = ImGui::GetIO();
    float vista[16], proyeccion[16], modelo[16];
    camara->getViewMatrix(vista);
    camara->getProjectionMatrix(proyeccion, vistaEscena.aspecto());
    buildMatrixFromTransform(global, modelo);
    Rayo rayo;
    if (!RayoPantalla::desdePixel(io.MousePos.x - vistaEscena.x, io.MousePos.y - vistaEscena.y,
                                  vistaEscena.ancho, vistaEscena.alto, glm::make_mat4(vista),
                                  glm::make_mat4(proyeccion), rayo))
        return false;
    const glm::mat4 inversa = glm::inverse(glm::make_mat4(modelo));
    salida.origen = glm::vec3(inversa * glm::vec4(rayo.origen, 1.f));
    // Sin normalizar: la escala del objeto no cambia el parametro del rayo.
    salida.direccion = glm::vec3(inversa * glm::vec4(rayo.direccion, 0.f));
    return glm::length(salida.direccion) > 1e-6f;
}

ModoPincelTerreno invertido(ModoPincelTerreno modo) {
    switch (modo) {
        case ModoPincelTerreno::Subir: return ModoPincelTerreno::Bajar;
        case ModoPincelTerreno::Bajar: return ModoPincelTerreno::Subir;
        case ModoPincelTerreno::Hueco: return ModoPincelTerreno::Tapar;
        case ModoPincelTerreno::Tapar: return ModoPincelTerreno::Hueco;
        default: return modo;
    }
}

glm::vec3 colorAnillo(const Terreno& terreno, const OpcionesPincelTerreno& o) {
    switch (o.modo) {
        case ModoPincelTerreno::Pintar: {
            const float* c = terreno.capa(o.capa).color;
            return {c[0], c[1], c[2]};
        }
        case ModoPincelTerreno::Hueco: return {0.95f, 0.25f, 0.2f};
        case ModoPincelTerreno::Tapar: return {0.3f, 0.9f, 0.4f};
        case ModoPincelTerreno::Bajar: return {0.95f, 0.6f, 0.2f};
        default: return {0.25f, 0.7f, 1.0f};
    }
}

}  // namespace

void HerramientaTerreno::elegir(ModoPincelTerreno modo) noexcept {
    opciones_.modo = modo;
    hayPincel_ = true;
}

void HerramientaTerreno::soltar() noexcept {
    hayPincel_ = false;
    activa_ = false;
}

void HerramientaTerreno::terminarTrazo(GameObject* objeto, SceneRegistry* escena,
                                       GestorComandos* comandos) {
    Terreno* terreno = objeto ? objeto->getComponent<Terreno>() : nullptr;
    if (!trazo_.activo()) return;
    if (!terreno) {
        trazo_.cancelar();
        return;
    }
    ParcheTerreno parche = trazo_.terminar(*terreno);
    if (!parche.vacio() && comandos)
        comandos->ejecutar(
            std::make_unique<PincelTerrenoComando>(escena, objeto->getId(), std::move(parche)));
}

bool HerramientaTerreno::procesar(CameraComponent* camara, GameObject* seleccionado,
                                  SceneRegistry* escena, GestorComandos* comandos,
                                  Rendering::TerrenoRenderer* renderer,
                                  const VistaEscena& vista) {
    Terreno* terreno = seleccionado ? seleccionado->getComponent<Terreno>() : nullptr;
    activa_ = panelAbierto_ && hayPincel_ && terreno && terreno->tieneDatos();
    panelAbierto_ = false;
    if (renderer) renderer->setPincel(nullptr, glm::vec3(0.0f), 0.0f, glm::vec3(0.0f));

    // Si se cambio de objeto a mitad de un trazo, el trazo queda en el anterior.
    if (trazo_.activo() && (!activa_ || seleccionado->getId() != idObjetoTrazo_)) {
        GameObject* anterior = escena ? escena->getObjectByID(idObjetoTrazo_) : nullptr;
        terminarTrazo(anterior, escena, comandos);
    }
    if (!activa_) return false;

    const ImGuiIO& io = ImGui::GetIO();
    if (!io.WantCaptureKeyboard) {
        if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            terminarTrazo(seleccionado, escena, comandos);
            soltar();
            return false;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_LeftBracket))
            opciones_.radio = std::max(opciones_.radio / 1.15f, 0.1f);
        if (ImGui::IsKeyPressed(ImGuiKey_RightBracket)) opciones_.radio *= 1.15f;
    }

    // Sobre una ventana del editor manda la ventana (salvo que el trazo ya
    // haya empezado en la escena).
    if (!vista.mouseEncima && !trazo_.activo()) return false;

    Rayo rayo;
    glm::vec3 punto(0.0f);
    // Durante un trazo el rayo corta el terreno como estaba al empezarlo: si
    // no, al subir o bajar el suelo el punto se correria hacia la camara o
    // hacia atras aunque el mouse este quieto.
    const bool toca = rayoLocal(camara, seleccionado, vista, rayo) &&
                      PincelTerreno::cortarRayo(*terreno, rayo.origen, rayo.direccion, punto,
                                                trazo_.alturasIniciales());

    OpcionesPincelTerreno opciones = opciones_;
    if (io.KeyShift) opciones.modo = invertido(opciones.modo);
    if (toca && renderer)
        renderer->setPincel(terreno, punto, opciones.radio, colorAnillo(*terreno, opciones));

    // Ctrl + clic con Fijar: la altura del destino es la del punto.
    if (opciones_.modo == ModoPincelTerreno::Fijar && io.KeyCtrl &&
        ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        if (toca) opciones_.altura = terreno->alturaEn(punto.x, punto.z);
        return true;
    }

    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && toca && !trazo_.activo()) {
        trazo_.empezar(*terreno);
        idObjetoTrazo_ = seleccionado->getId();
    }
    if (trazo_.activo() && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        // El primer frame de un hueco o un tapado ya marca todo el disco; los
        // pinceles de altura y pintura acumulan con el tiempo del frame.
        const float dt = std::clamp(io.DeltaTime, 1.0f / 240.0f, 1.0f / 15.0f);
        if (toca) trazo_.aplicar(*terreno, opciones, punto.x, punto.z, dt);
        return true;
    }
    if (trazo_.activo()) {
        terminarTrazo(seleccionado, escena, comandos);
        return true;
    }
    // Sin trazo: un clic sobre la escena tampoco selecciona mientras hay un
    // pincel (no se quiere perder el terreno por un clic errado).
    return ImGui::IsMouseClicked(ImGuiMouseButton_Left);
}
