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
#include "SettingsSpriteRenderer.h"

#include <typeinfo>

#include <imgui.h>

#include "../../../Assets/Imagenes/StbImageLoader.h"
#include "../../../Configuracion/EditorConfig.h"
#include "../../../Events/EditorEventBus.h"
#include "../../../Herramientas/TypeUtils.h"
#include "../../../Objetos/Componentes/Render/SpriteRenderer.h"
#include "../../../Objetos/GameObject.h"
#include "../../../Localizacion/Localizacion.h"
#include "../../../Herramientas/IconosGUI/IconosGUI.h"
#include "../CambioPanel.h"
#include "../Skybox/SelectorArchivoCubemap.h"
#include "../../Widgets/Widgets.h"

#include <filesystem>

using Localizacion::Texto;

SettingsSpriteRenderer::SettingsSpriteRenderer(GameObject* objeto)
    : SettingsComponent(demangle(typeid(SpriteRenderer).name())),
      gameObject_(objeto) {}

Component* SettingsSpriteRenderer::getComponent() {
    return objetivo<SpriteRenderer>(gameObject_);
}

void SettingsSpriteRenderer::asignarTextura(const std::string& ruta) {
    SpriteRenderer* sprite = objetivo<SpriteRenderer>(gameObject_);
    if (!sprite || ruta == sprite->getRutaTextura()) return;
    // Se sondea el formato antes de asignar: si no es una imagen valida, el
    // componente no se toca. Una ruta vacia quita la textura.
    int ancho = 0;
    int alto = 0;
    if (!ruta.empty() && !StbImageLoader::dimensiones(ruta, ancho, alto)) return;
    auto buscar = CambioPanel::localizador(
        contexto_.editor, contexto_.objeto ? contexto_.objeto : gameObject_, sprite,
        [](GameObject* o) -> Component* { return o->getComponent<SpriteRenderer>(); });
    const std::string anterior = sprite->getRutaTextura();
    auto fijar = [buscar](const std::string& valor) {
        if (auto* s = dynamic_cast<SpriteRenderer*>(buscar())) s->setRutaTextura(valor);
    };
    CambioPanel::ejecutar(contexto_.editor, "Cambiar la textura del sprite",
                          [fijar, ruta]() { fijar(ruta); },
                          [fijar, anterior]() { fijar(anterior); });
}

void SettingsSpriteRenderer::showDataComponent() {
    SpriteRenderer* sprite =
        objetivo<SpriteRenderer>(gameObject_);
    if (!sprite) return;
    using Localizacion::tr;

    // Textura: campo de imagen con icono; se le suelta una imagen del
    // explorador o el boton redondo abre la lista de imagenes del proyecto
    // (con "Ninguna" para quitarla).
    const std::string ruta = sprite->getRutaTextura();
    const std::string nombre = std::filesystem::path(ruta).filename().string();
    Widgets::CampoObjeto campo;
    campo.nombre = nombre.c_str();
    campo.nombreVacio = tr(Texto::NingunaImagen);
    campo.detalle = ruta.c_str();
    if (contexto_.iconos && !ruta.empty())
        campo.icono = contexto_.iconos->getIconoPorExtension(SelectorArchivoProyecto::extension(ruta));
    const Widgets::AccionCampoObjeto accion = Widgets::campoObjeto(tr(Texto::Textura), campo);
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
            if (payload->Data) asignarTextura(static_cast<const char*>(payload->Data));
        }
        ImGui::EndDragDropTarget();
    }
    if (accion.elegir)
        selector_.abrir(contexto_, [](const std::string& r) {
            return SelectorArchivoCubemap::esImagenCubemap(r);
        });
    SelectorArchivoProyecto::Textos textos;
    textos.pista = tr(Texto::BuscarArchivo);
    textos.vacia = tr(Texto::SinArchivosEnProyecto);
    textos.ninguno = tr(Texto::NingunaImagen);
    std::string elegida;
    if (selector_.dibujar(contexto_, ruta, textos, elegida)) asignarTextura(elegida);

    if (editorEventBus_ && Widgets::botonAncho("Editar en pestana Sprites")) {
        EditorEvent ev;
        ev.type = EditorEventType::AbrirEnEditorSprites;
        if (!ruta.empty()) ev.ruta = EditorConfig::absolutizarRuta(ruta);
        editorEventBus_->publish(ev);
    }

    bool filtroCercano = sprite->getFiltroCercano();
    if (Widgets::casilla("Filtro pixel-art (Nearest)", &filtroCercano)) {
        sprite->setFiltroCercano(filtroCercano);
        if (gameObject_) gameObject_->setDirty(true);
    }

    float tamano[2] = {sprite->getTamano()[0], sprite->getTamano()[1]};
    if (Widgets::campoVector2(tr(Texto::Tamano), tamano, 0.05f, 0.0f, 0.0f, "%.3f"))
        sprite->setTamano(tamano[0], tamano[1]);

    float tinte[4] = {sprite->getTint()[0], sprite->getTint()[1],
                      sprite->getTint()[2], sprite->getTint()[3]};
    if (Widgets::campoColor4(tr(Texto::Tinte), tinte))
        sprite->setTint(tinte[0], tinte[1], tinte[2], tinte[3]);

    float uv[4] = {sprite->getUvRect()[0], sprite->getUvRect()[1],
                   sprite->getUvRect()[2], sprite->getUvRect()[3]};
    if (Widgets::campoVector(tr(Texto::RegionUV), uv, 4, 0.01f, 0.0f, 1.0f, "%.3f"))
        sprite->setUvRect(uv[0], uv[1], uv[2], uv[3]);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip(
            "%s", tr(Texto::U0V0U1V1Recorte));

    Widgets::nota("%s", tr(Texto::ElOrdenEnPantallaLo));
}
