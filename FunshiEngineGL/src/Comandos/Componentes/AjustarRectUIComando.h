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
#ifndef AJUSTARRECTUICOMANDO_H
#define AJUSTARRECTUICOMANDO_H

#include <string>

#include "funshi/escena/Componentes.h"

#include "../IComando.h"

class SceneRegistry;

// Cambio del rectangulo (RectTransformUI) de un elemento de Canvas hecho con
// el raton en la vista de la escena. Guarda el antes y el despues completos:
// el arrastre ya dejo el valor nuevo puesto, asi que ejecutar solo lo repone.
class AjustarRectUIComando : public IComando {
public:
    AjustarRectUIComando(SceneRegistry* registro, int idObjeto,
                         const funshi::escena::RectTransformUI& antes,
                         const funshi::escena::RectTransformUI& despues);

    void ejecutar() override;
    void deshacer() override;
    std::string descripcion() const override;

private:
    void poner(const funshi::escena::RectTransformUI& valor);

    SceneRegistry* registro_;
    int idObjeto_;
    funshi::escena::RectTransformUI antes_;
    funshi::escena::RectTransformUI despues_;
};

#endif
