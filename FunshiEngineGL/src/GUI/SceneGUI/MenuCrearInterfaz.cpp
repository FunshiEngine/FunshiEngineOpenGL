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
#include "MenuCrearInterfaz.h"

#include <memory>
#include <string>
#include <utility>

#include <imgui.h>

#include "../../Comandos/Objetos/CrearObjetoComando.h"
#include "../Widgets/Widgets.h"
#include "../../Localizacion/Localizacion.h"
#include "../../Objetos/Componentes/Interfaz/CanvasUI.h"
#include "../../Objetos/GameObject.h"
#include "../../Objetos/GameObjectFactory.h"
#include "../../Scenes/Editor/EditorController.h"
#include "../../Scenes/Registro/SceneRegistry.h"

namespace MenuCrearInterfaz {
namespace {

std::unique_ptr<GameObject> nuevoObjeto(SceneRegistry* escena,
                                        const std::string& nombre) {
    return GameObjectFactory::createSimpleObject(escena ? escena->getRoot() : nullptr,
                                                 nombre);
}

void agregarRect(GameObject& objeto, float ancho, float alto) {
    auto rt = std::make_unique<RectTransformUI>();
    rt->datos().tamano[0] = ancho;
    rt->datos().tamano[1] = alto;
    objeto.addComponent(std::move(rt));
}

// Rectangulo que ocupa todo el padre.
void agregarRectEstirado(GameObject& objeto) {
    auto rt = std::make_unique<RectTransformUI>();
    auto& d = rt->datos();
    d.anclaMin[0] = d.anclaMin[1] = 0.0f;
    d.anclaMax[0] = d.anclaMax[1] = 1.0f;
    d.tamano[0] = d.tamano[1] = 0.0f;
    objeto.addComponent(std::move(rt));
}

void agregarTexto(GameObject& objeto, const std::string& texto) {
    auto t = std::make_unique<TextoUI>();
    t->datos().texto = texto;
    objeto.addComponent(std::move(t));
}

std::unique_ptr<GameObject> armar(SceneRegistry* escena, ElementoUI elemento) {
    switch (elemento) {
    case ElementoUI::Canvas: {
        auto o = nuevoObjeto(escena, "Canvas");
        o->addComponent(std::make_unique<Canvas>());
        return o;
    }
    case ElementoUI::Panel: {
        auto o = nuevoObjeto(escena, "Panel");
        agregarRect(*o, 400.0f, 300.0f);
        o->addComponent(std::make_unique<PanelUI>());
        return o;
    }
    case ElementoUI::Imagen: {
        auto o = nuevoObjeto(escena, "Imagen");
        agregarRect(*o, 100.0f, 100.0f);
        o->addComponent(std::make_unique<ImagenUI>());
        return o;
    }
    case ElementoUI::Texto: {
        auto o = nuevoObjeto(escena, "Texto");
        agregarRect(*o, 200.0f, 50.0f);
        agregarTexto(*o, "Texto");
        return o;
    }
    case ElementoUI::Boton: {
        auto o = nuevoObjeto(escena, "Boton");
        agregarRect(*o, 160.0f, 40.0f);
        o->addComponent(std::make_unique<BotonUI>());
        return o;
    }
    }
    return nullptr;
}

// Crea `objeto` bajo `padre` con un comando (asi se puede deshacer) y
// devuelve el objeto ya en la escena.
GameObject* crearConComando(EditorController* editor, SceneRegistry* escena,
                            std::unique_ptr<GameObject> objeto,
                            GameObject* padre) {
    auto comando = std::make_unique<CrearObjetoComando>(editor, escena,
                                                        std::move(objeto), padre);
    CrearObjetoComando* creado = comando.get();
    editor->getGestorComandos()->ejecutar(std::move(comando));
    return escena->getObjectByID(creado->idCreado());
}

} // namespace

GameObject* crear(EditorController* editor, SceneRegistry* escena,
                  ElementoUI elemento,
                  GameObject* padreExplicito,
                  bool usarPadreExplicito) {
    if (!editor || !escena) return nullptr;
    GameObject* raiz = escena->getRoot();

    GameObject* padreBase = raiz;
    if (usarPadreExplicito) {
        padreBase = (padreExplicito && escena->contains(padreExplicito))
                        ? padreExplicito
                        : raiz;
    }

    GameObject* padre = padreBase;
    std::unique_ptr<GameObject> canvasNuevo;
    if (elemento != ElementoUI::Canvas) {
        GameObject* candidato = usarPadreExplicito
                                    ? padreBase
                                    : editor->getSelectedObject();
        if (candidato && candidato != raiz && canvasQueContiene(*candidato)) {
            padre = candidato;
        } else {
            canvasNuevo = armar(escena, ElementoUI::Canvas);
        }
    }

    std::unique_ptr<GameObject> objeto = armar(escena, elemento);
    if (!objeto) return nullptr;

    // El primer objeto entra con el comando; lo que cuelga de el se agrega
    // despues, y deshacer el comando se lleva el subarbol entero.
    GameObject* creado = nullptr;
    if (canvasNuevo) {
        GameObject* canvas = crearConComando(editor, escena, std::move(canvasNuevo), padreBase);
        if (!canvas) return nullptr;
        creado = editor->createGameObject(std::move(objeto), canvas);
    } else {
        creado = crearConComando(editor, escena, std::move(objeto), padre);
    }
    if (!creado) return nullptr;

    if (elemento == ElementoUI::Boton) {
        auto texto = nuevoObjeto(escena, "Texto");
        agregarRectEstirado(*texto);
        agregarTexto(*texto, Localizacion::tr(Localizacion::Texto::CrearBotonUI));
        texto->getComponent<TextoUI>()->datos().tamanoFuente = 20.0f;
        editor->createGameObject(std::move(texto), creado);
    }

    editor->selectObject(creado);
    return creado;
}

bool dibujarDiferido(ElementoUI& outElemento) {
    if (!ImGui::BeginMenu(Localizacion::etiqueta(Localizacion::Texto::SubmenuInterfazUI).c_str()))
        return false;
    struct Opcion {
        Localizacion::Texto texto;
        ElementoUI elemento;
    };
    static const Opcion kOpciones[] = {
        {Localizacion::Texto::CompCanvas, ElementoUI::Canvas},
        {Localizacion::Texto::CrearPanelUI, ElementoUI::Panel},
        {Localizacion::Texto::CrearImagenUI, ElementoUI::Imagen},
        {Localizacion::Texto::CrearTextoUI, ElementoUI::Texto},
        {Localizacion::Texto::CrearBotonUI, ElementoUI::Boton},
    };
    bool elegido = false;
    for (const Opcion& opcion : kOpciones) {
        if (Widgets::opcionMenu(Localizacion::etiqueta(opcion.texto).c_str())) {
            outElemento = opcion.elemento;
            elegido = true;
        }
    }
    ImGui::EndMenu();
    return elegido;
}

void dibujar(EditorController* editor, SceneRegistry* escena,
             GameObject* padreExplicito, bool usarPadreExplicito) {
    ElementoUI elemento = ElementoUI::Canvas;
    if (dibujarDiferido(elemento)) {
        crear(editor, escena, elemento, padreExplicito, usarPadreExplicito);
    }
}

} // namespace MenuCrearInterfaz
