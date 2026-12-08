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
#include "DropEscena.h"

#include <iostream>
#include <string>

#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>

#include "ArrastreArchivos.h"
#include "EditorController.h"
#include "GizmoController.h"
#include "RayoPantalla.h"
#include "../../Objetos/Componentes/Escena/CameraComponent.h"

namespace DropEscena {

namespace {

// Distancia a la que se crea el objeto si el rayo no corta el plano de juego
// (por ejemplo, mirando al cielo).
constexpr float kDistanciaSinPlano = 10.f;

bool puntoBajoMouse(CameraComponent* camara, bool modo2D, glm::vec3& punto,
                    bool enPanel, float vpX, float vpY, float vpW, float vpH) {
    if (!camara) return false;
    const ImGuiIO& io = ImGui::GetIO();
    const float w = (enPanel && vpW > 1.f) ? vpW : io.DisplaySize.x;
    const float h = (enPanel && vpH > 1.f) ? vpH : io.DisplaySize.y;
    if (w <= 0.f || h <= 0.f) return false;
    const float mx = enPanel ? (io.MousePos.x - vpX) : io.MousePos.x;
    const float my = enPanel ? (io.MousePos.y - vpY) : io.MousePos.y;
    float vista[16], proyeccion[16];
    camara->getViewMatrix(vista);
    camara->getProjectionMatrix(proyeccion, w / h);
    Rayo rayo;
    if (!RayoPantalla::desdePixel(mx, my, w, h, glm::make_mat4(vista),
                                  glm::make_mat4(proyeccion), rayo))
        return false;
    const glm::vec3 normal = modo2D ? glm::vec3(0.f, 0.f, 1.f) : glm::vec3(0.f, 1.f, 0.f);
    if (!RayoPantalla::cortarPlano(rayo, normal, 0.f, punto))
        punto = rayo.origen + rayo.direccion * kDistanciaSinPlano;
    return true;
}

bool esScript(TipoArchivo tipo) {
    return tipo == TipoArchivo::ScriptCpp ||
           tipo == TipoArchivo::ScriptJava ||
           tipo == TipoArchivo::ScriptRust ||
           tipo == TipoArchivo::ScriptKotlin;
}

}  // namespace

void procesar(EditorController& editor, CameraComponent* camara,
              ListaDE<GameObject*>* objetos, GizmoController* picking, bool modo2D,
              bool enPanelSceneView, bool sobreSceneView,
              float vpX, float vpY, float vpW, float vpH) {
    const ImGuiPayload* payload = ImGui::GetDragDropPayload();
    if (!payload || !payload->IsDataType("ARCHIVO_PATH") || !payload->Data) return;
    // Sobre otra ventana del editor decide esa ventana; si esta sobre "Scene view"
    // (o sin ventana encima en pantalla completa), el drop entra a la escena.
    if (enPanelSceneView) {
        if (!sobreSceneView) return;
    } else if (ImGui::IsWindowHovered(ImGuiHoveredFlags_AnyWindow)) {
        return;
    }

    const std::string ruta(static_cast<const char*>(payload->Data));
    const TipoArchivo tipo = TiposArchivo::clasificar(ruta);
    const bool aceptado = ArrastreArchivos::aceptaEnEscena(tipo);

    const ImGuiIO& io = ImGui::GetIO();
    GameObject* debajo =
        picking ? picking->pickObject(io.MousePos.x, io.MousePos.y, camara, objetos) : nullptr;
    const bool aplicarAObjeto = debajo && esScript(tipo);

    // Indicacion junto al cursor mientras se arrastra.
    ImDrawList* dibujo = ImGui::GetForegroundDrawList();
    const std::string texto =
        !aceptado ? std::string("No se puede soltar: tipo no soportado")
        : aplicarAObjeto ? std::string("Agregar ") + TiposArchivo::nombre(tipo) + " al objeto"
                         : std::string("Crear objeto: ") + TiposArchivo::nombre(tipo);
    const ImVec2 posicion(io.MousePos.x + 18.f, io.MousePos.y + 30.f);
    const ImVec2 medida = ImGui::CalcTextSize(texto.c_str());
    dibujo->AddRectFilled(ImVec2(posicion.x - 6.f, posicion.y - 4.f),
                          ImVec2(posicion.x + medida.x + 6.f, posicion.y + medida.y + 4.f),
                          ImGui::GetColorU32(ImGuiCol_PopupBg), 4.f);
    dibujo->AddText(posicion, ImGui::GetColorU32(aceptado ? ImGuiCol_Text : ImGuiCol_TextDisabled),
                    texto.c_str());

    if (!aceptado || !ImGui::IsMouseReleased(ImGuiMouseButton_Left)) return;

    ArrastreArchivos::Resultado resultado;
    if (aplicarAObjeto) {
        resultado = ArrastreArchivos::aplicarAObjeto(editor, *debajo, ruta);
    } else {
        ArrastreArchivos::Destino destino;
        destino.conPosicion = puntoBajoMouse(camara, modo2D, destino.posicion,
                                             enPanelSceneView, vpX, vpY, vpW, vpH);
        resultado = ArrastreArchivos::crearDesdeArchivo(editor, ruta, destino);
    }
    if (resultado.ok && resultado.objeto)
        editor.selectObject(resultado.objeto);
    else
        std::cerr << "[Escena] No se pudo usar " << ruta << ": " << resultado.mensaje << '\n';
}

}  // namespace DropEscena
