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
#ifndef SETTINGS_TILEMAP_H
#define SETTINGS_TILEMAP_H

#include <cstdint>
#include <memory>
#include <string>

#include "../../../Objetos/Componentes/Juego2D/Tilemap.h"
#include "../../../Rendering/Backend/IRenderBackend.h"
#include "../SettingsComponent.h"

class EditorController;
class GameObject;
class HerramientaTilemap;
class SettingsTransform;

// Inspector del componente Tilemap: asigna el tileset, administra las capas y
// elige que se pinta (tile de la paleta, herramienta, capa). El pintado se hace
// clickeando en la escena (HerramientaTilemap), no en el panel.
class SettingsTilemap : public SettingsComponent {
public:
    SettingsTilemap(GameObject* objeto, EditorController* editor);
    ~SettingsTilemap() override;

    Component* getComponent() override;
    void showDataComponent() override;
    // Desplegado, el Tilemap retiene el foco: se pinta clickeando en la escena.
    bool retieneFoco() const override { return true; }

private:
    void dibujarTileset(Tilemap* tilemap);
    // Imagen soltada como tileset: pide el tamano del tile y genera el .json.
    void dibujarImagenPendiente(Tilemap* tilemap);
    void dibujarCapas(Tilemap* tilemap, HerramientaTilemap* herramienta);
    void dibujarHerramienta(Tilemap* tilemap, HerramientaTilemap& herramienta);
    void dibujarPaleta(Tilemap* tilemap, HerramientaTilemap* herramienta);
    // Editor de colision por tile (caja completa, rectangulo o poligono).
    void dibujarEditorColisionTile(Tilemap* tilemap, HerramientaTilemap* herramienta);
    // Textura del atlas para la paleta (se recarga si cambia la imagen).
    void asegurarAtlas(Tilemap* tilemap);
    void liberarAtlas();

    GameObject* gameObject_ = nullptr;
    EditorController* editor_ = nullptr;
    int capaActiva_ = 0;
    std::uint32_t tileLocal_ = 1;
    bool snapColisionTile_ = true;
    int verticeArrastrado_ = -1;
    bool arrastrandoRect_ = false;
    float rectInicioX_ = 0.0f;
    float rectInicioY_ = 0.0f;
    int anchoCapaNueva_ = 16;
    int altoCapaNueva_ = 16;
    std::string imagenPendiente_;
    int anchoImagenPendiente_ = 0;
    int altoImagenPendiente_ = 0;
    int anchoTile_ = 32;
    int altoTile_ = 32;
    std::string errorImagen_;
    std::string rutaAtlas_;
    Rendering::Backend::Handle atlas_ = Rendering::Backend::kInvalidHandle;
    std::unique_ptr<SettingsTransform> settingsTransformCapa_;
    Transform* ultimoTransformCapa_ = nullptr;
    char bufferNombreCapa_[128] = "";
    int ultimaCapaNombre_ = -1;
};

#endif
