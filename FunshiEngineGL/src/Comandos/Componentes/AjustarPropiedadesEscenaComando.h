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
#ifndef AJUSTAR_PROPIEDADES_ESCENA_COMANDO_H
#define AJUSTAR_PROPIEDADES_ESCENA_COMANDO_H

#include <funshi/escena/Componentes.h>

#include "../IComando.h"

class EditorController;

// Cambio de las propiedades de la escena (luz ambiente, niebla, gravedad y
// fondo 2D) hecho desde el inspector. Guarda el estado completo de antes y de
// despues; la raiz se busca en cada paso porque la escena puede recargarse.
class AjustarPropiedadesEscenaComando : public IComando {
public:
    AjustarPropiedadesEscenaComando(EditorController* editor,
                                    const funshi::escena::PropiedadesEscena& antes,
                                    const funshi::escena::PropiedadesEscena& despues);

    void ejecutar() override;
    void deshacer() override;
    std::string descripcion() const override;

private:
    void aplicar(const funshi::escena::PropiedadesEscena& datos);

    EditorController* editor_;
    funshi::escena::PropiedadesEscena antes_;
    funshi::escena::PropiedadesEscena despues_;
};

#endif
