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
// Preambulo compartido por las unidades de SceneObjectTree.cpp (generado al dividirlo).
#ifndef SCENEOBJECTTREEDETALLE_H
#define SCENEOBJECTTREEDETALLE_H

#include "SceneObjectTree.h"
#include "../Tema/TemaEditor.h"
#include "JerarquiaArbol.h"
#include "../../Objetos/GameObject.h"
#include "../../Scenes/Editor/EditorController.h"
#include "../../Scenes/Registro/SceneRegistry.h"
#include "../../Comandos/ComandoAgrupado.h"
#include "../../Comandos/Componentes/AgregarComponenteComando.h"
#include "../../Comandos/Componentes/QuitarComponenteComando.h"
#include "../../Comandos/Objetos/BorrarObjetoComando.h"
#include "../../Comandos/Objetos/CrearObjetoComando.h"
#include "../../Comandos/Objetos/ReparentarComando.h"
#include "../../Comandos/Objetos/DuplicarObjetoComando.h"
#include "../../Comandos/Objetos/LimpiarEscenaComando.h"
#include "../../Comandos/Transform/TransformComando.h"
#include "../../Comandos/GestorComandos.h"
#include "../../Configuracion/AtajosTecladoEditor.h"
#include "../../Objetos/ClonadorObjetos.h"
#include "../../Objetos/GameObjectFactory.h"
#include "../../Objetos/Componentes/Escena/Transform.h"
#include "../../Objetos/Componentes/Nucleo/CatalogoComponentes.h"
#include "../../Objetos/Componentes/Render/Model.h"
#include "../../Objetos/Componentes/RigidBody/RigidBody.h"
#include "../../Objetos/Prefab.h"
#include "../../Objetos/PrefabLibrary.h"
#include "../ObjetosGUI/ArrastreComponente.h"
#include "../../Events/EventBus.h"
#include "../../Herramientas/TypeUtils.h"
#include "../../Herramientas/IconosGUI/IconosGUI.h"
#include <cstring>
#include <filesystem>
#include <imgui.h>
#include "../../Scenes/Editor/ArrastreArchivos.h"
#include <typeinfo>

#endif
