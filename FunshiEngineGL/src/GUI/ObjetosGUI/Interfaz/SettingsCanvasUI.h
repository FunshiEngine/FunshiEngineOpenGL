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
#ifndef SETTINGS_CANVAS_UI_H
#define SETTINGS_CANVAS_UI_H

#include <typeinfo>

#include "../SettingsComponent.h"
#include "../../../Herramientas/TypeUtils.h"
#include "../../../Objetos/GameObject.h"
#include "../../../Objetos/Componentes/Interfaz/CanvasUI.h"

// Paneles del inspector de los componentes del Canvas. Editan los datos del
// componente directamente, como el resto de los paneles simples.
class EditorController;

template <typename C>
class SettingsComponenteUI : public SettingsComponent {
protected:
    GameObject* gameObject_ = nullptr;

    virtual void dibujar(C& componente) = 0;

public:
    explicit SettingsComponenteUI(GameObject* objeto)
        : SettingsComponent(demangle(typeid(C).name())), gameObject_(objeto) {}

    Component* getComponent() override { return objetivo<C>(gameObject_); }

    void showDataComponent() override {
        if (C* c = objetivo<C>(gameObject_)) dibujar(*c);
    }
};

class SettingsCanvas : public SettingsComponenteUI<Canvas> {
public:
    // `editor` da la escena para ofrecer sus camaras en el modo Camara (puede
    // ser nulo: entonces el nombre se escribe a mano).
    SettingsCanvas(GameObject* objeto, EditorController* editor)
        : SettingsComponenteUI(objeto), editor_(editor) {}

protected:
    void dibujar(Canvas& canvas) override;

private:
    void editarCamara(funshi::escena::Canvas& datos);

    EditorController* editor_ = nullptr;
};

class SettingsRectTransformUI : public SettingsComponenteUI<RectTransformUI> {
public:
    using SettingsComponenteUI::SettingsComponenteUI;

protected:
    void dibujar(RectTransformUI& rect) override;
};

class SettingsImagenUI : public SettingsComponenteUI<ImagenUI> {
public:
    using SettingsComponenteUI::SettingsComponenteUI;

protected:
    void dibujar(ImagenUI& imagen) override;
};

class SettingsPanelUI : public SettingsComponenteUI<PanelUI> {
public:
    using SettingsComponenteUI::SettingsComponenteUI;

protected:
    void dibujar(PanelUI& panel) override;
};

class SettingsTextoUI : public SettingsComponenteUI<TextoUI> {
public:
    using SettingsComponenteUI::SettingsComponenteUI;

protected:
    void dibujar(TextoUI& texto) override;
};

class SettingsBotonUI : public SettingsComponenteUI<BotonUI> {
public:
    using SettingsComponenteUI::SettingsComponenteUI;

protected:
    void dibujar(BotonUI& boton) override;
};

class SettingsGrupoUI : public SettingsComponenteUI<GrupoUI> {
public:
    using SettingsComponenteUI::SettingsComponenteUI;

protected:
    void dibujar(GrupoUI& grupo) override;
};

class SettingsDeslizadorUI : public SettingsComponenteUI<DeslizadorUI> {
public:
    using SettingsComponenteUI::SettingsComponenteUI;

protected:
    void dibujar(DeslizadorUI& deslizador) override;
};

class SettingsCasillaUI : public SettingsComponenteUI<CasillaUI> {
public:
    using SettingsComponenteUI::SettingsComponenteUI;

protected:
    void dibujar(CasillaUI& casilla) override;
};

class SettingsDesplegableUI : public SettingsComponenteUI<DesplegableUI> {
public:
    using SettingsComponenteUI::SettingsComponenteUI;

protected:
    void dibujar(DesplegableUI& desplegable) override;
};

#endif // SETTINGS_CANVAS_UI_H
