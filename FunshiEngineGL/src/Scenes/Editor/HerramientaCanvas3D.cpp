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
#include "HerramientaCanvas3D.h"

#include <algorithm>
#include <memory>

#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>

#include "EdicionCanvasComun.h"
#include "EditorController.h"
#include "RayoPantalla.h"
#include "../Juego/Canvas3D.h"
#include "../Juego/RecolectorCanvas.h"
#include "../Registro/SceneRegistry.h"
#include "../../Comandos/Componentes/AjustarRectUIComando.h"
#include "../../Comandos/GestorComandos.h"
#include "../../Objetos/Componentes/Escena/CameraComponent.h"
#include "../../Objetos/Componentes/Interfaz/CanvasUI.h"
#include "../../Objetos/GameObject.h"

namespace {

// Pixel del Canvas donde el rayo corta su plano, aunque caiga fuera del
// rectangulo (al arrastrar, el raton puede salirse del Canvas).
bool pixelEnPlano(const PlanoCanvas& plano, const glm::vec3& origen,
                  const glm::vec3& direccion, float& x, float& y) {
    const glm::vec3 n = plano.normal();
    Rayo r;
    r.origen = origen;
    r.direccion = direccion;
    glm::vec3 punto;
    if (!RayoPantalla::cortarPlano(r, n, glm::dot(n, plano.origen), punto)) return false;
    PlanoCanvasUtil::pixelDe(plano, punto, x, y);
    return true;
}

} // namespace

bool HerramientaCanvas3D::rayo(const VistaEscena& vista, CameraComponent* camara,
                               glm::vec3& origen, glm::vec3& direccion) const {
    if (!camara || !vista.valida()) return false;
    const ImGuiIO& io = ImGui::GetIO();
    float view[16], proyeccion[16];
    camara->getViewMatrix(view);
    camara->getProjectionMatrix(proyeccion, vista.aspecto());
    Rayo r;
    if (!RayoPantalla::desdePixel(io.MousePos.x - vista.x, io.MousePos.y - vista.y,
                                  vista.ancho, vista.alto, glm::make_mat4(view),
                                  glm::make_mat4(proyeccion), r))
        return false;
    origen = r.origen;
    direccion = r.direccion;
    return true;
}

void HerramientaCanvas3D::terminarArrastre(EditorController& editor,
                                           SceneRegistry* registro) {
    const int id = idArrastrado_;
    idArrastrado_ = -1;
    if (id < 0 || !registro) return;
    GameObject* objeto = registro->getObjectByID(id);
    auto* rect = objeto ? objeto->getComponent<RectTransformUI>() : nullptr;
    if (!rect || EdicionCanvasComun::iguales(rect->datos(), datosIniciales_)) return;
    editor.getGestorComandos()->ejecutar(std::make_unique<AjustarRectUIComando>(
        registro, id, datosIniciales_, rect->datos()));
}

bool HerramientaCanvas3D::procesar(EditorController& editor, SceneRegistry* registro,
                                   const VistaEscena& vista,
                                   CameraComponent* camaraEditor,
                                   ListaDE<GameObject*>* objetos,
                                   GameObject* camaraJuego) {
    GameObject* seleccionado = editor.getSelectedObject();

    // Arrastre en curso: el elemento sigue al raton por el plano del Canvas.
    if (idArrastrado_ >= 0) {
        GameObject* objeto = registro ? registro->getObjectByID(idArrastrado_) : nullptr;
        GameObject* canvas = registro ? registro->getObjectByID(idCanvas_) : nullptr;
        auto* rect = objeto ? objeto->getComponent<RectTransformUI>() : nullptr;
        if (!rect || !canvas || objeto != seleccionado) {
            idArrastrado_ = -1;
            return false;
        }
        if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            terminarArrastre(editor, registro);
            return true;
        }
        PlanoCanvas plano;
        glm::vec3 o, d;
        float x = 0.0f, y = 0.0f;
        if (rayo(vista, camaraEditor, o, d) &&
            Canvas3D::plano(*canvas, Canvas3D::camaraDe(*canvas, objetos, camaraJuego),
                            vista.ancho, vista.alto, plano) &&
            pixelEnPlano(plano, o, d, x, y)) {
            const GeometriaUI g =
                moverRectUI(geometriaInicial_, x - inicioX_, y - inicioY_, escala_);
            funshi::escena::RectTransformUI datos = datosIniciales_;
            EdicionCanvasComun::escribir(g, datos);
            rect->fijarDatos(datos);
        }
        return true;
    }

    if (!vista.mouseEncima || !ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        return false;

    const std::vector<GameObject*> canvases = Canvas3D::recolectar(objetos, registro);
    if (canvases.empty()) return false;
    glm::vec3 o, d;
    if (!rayo(vista, camaraEditor, o, d)) return false;
    std::vector<Canvas3D::Impacto> impactos = Canvas3D::impactos(
        canvases, objetos, camaraJuego, nullptr, o, d, vista.ancho, vista.alto);
    if (impactos.empty()) return false;
    // En el editor los Canvas de camara se ven desde afuera: cuenta solo la
    // distancia, no que en el juego vayan por encima.
    std::stable_sort(impactos.begin(), impactos.end(),
                     [](const Canvas3D::Impacto& a, const Canvas3D::Impacto& b) {
                         return a.t < b.t;
                     });

    // Gana el Canvas mas cercano con un elemento bajo el raton; las zonas
    // vacias no tapan a los de atras. Si ninguno tiene elemento ahi, se
    // elige el Canvas de Mundo mas cercano y, si no hay, el primero.
    const Canvas3D::Impacto* elegidoImpacto = nullptr;
    std::vector<RecolectorCanvas::ElementoCanvas> elementos;
    const RecolectorCanvas::ElementoCanvas* arriba = nullptr;
    float ancho = 0.0f, alto = 0.0f;
    auto resolverEn = [&](const Canvas3D::Impacto& i) {
        Canvas3D::tamano(*i.canvas, vista.ancho, vista.alto, ancho, alto);
        elementos = RecolectorCanvas::resolver(*i.canvas, ancho, alto);
        arriba = nullptr;
        for (auto it = elementos.rbegin(); it != elementos.rend(); ++it) {
            if (it->rect.contiene(i.x, i.y)) {
                arriba = &*it;
                break;
            }
        }
    };
    for (const Canvas3D::Impacto& i : impactos) {
        resolverEn(i);
        if (arriba) {
            elegidoImpacto = &i;
            break;
        }
    }
    if (!elegidoImpacto) {
        elegidoImpacto = &impactos.front();
        for (const Canvas3D::Impacto& i : impactos) {
            if (Canvas3D::modoDe(*i.canvas) == Canvas3D::Mundo) {
                elegidoImpacto = &i;
                break;
            }
        }
        resolverEn(*elegidoImpacto);
    }
    const Canvas3D::Impacto& impacto = *elegidoImpacto;
    GameObject* canvas = impacto.canvas;

    auto elementoDe = [&](const GameObject* objeto) -> const RecolectorCanvas::ElementoCanvas* {
        for (const auto& e : elementos)
            if (e.objeto == objeto) return &e;
        return nullptr;
    };

    // El seleccionado tiene prioridad (se mueve aunque otro lo tape); si no,
    // el del nivel de la seleccion; en una zona vacia, el Canvas.
    GameObject* elegido = nullptr;
    if (const auto* sel = elementoDe(seleccionado);
        sel && sel->rect.contiene(impacto.x, impacto.y)) {
        elegido = seleccionado;
    } else if (arriba) {
        elegido = EdicionCanvasComun::elegirDelMismoNivel(canvas, seleccionado,
                                                          arriba->objeto);
    } else {
        elegido = canvas;
    }
    if (elegido != seleccionado) editor.selectObject(elegido);

    const auto* rect = elegido ? elegido->getComponent<RectTransformUI>() : nullptr;
    if (rect && elementoDe(elegido)) {
        idArrastrado_ = elegido->getId();
        idCanvas_ = canvas->getId();
        inicioX_ = impacto.x;
        inicioY_ = impacto.y;
        escala_ = RecolectorCanvas::escalaDe(*canvas, ancho, alto);
        datosIniciales_ = rect->datos();
        geometriaInicial_ = EdicionCanvasComun::geometriaDe(datosIniciales_);
    }
    return true;
}
