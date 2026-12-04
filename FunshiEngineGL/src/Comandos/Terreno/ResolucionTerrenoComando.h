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
#ifndef RESOLUCION_TERRENO_COMANDO_H
#define RESOLUCION_TERRENO_COMANDO_H

#include <memory>
#include <string>

#include "../IComando.h"

class SceneRegistry;
class Terreno;

namespace funshi::assets {
struct DatosTerrenoAsset;
}  // namespace funshi::assets

// Cambio de la cantidad de vertices de un terreno como una entrada del
// historial. Remuestrear pierde detalle al bajar, asi que se guardan los datos
// enteros de antes y de despues. Se crea despues de aplicar el cambio: la
// primera ejecucion no hace nada.
class ResolucionTerrenoComando : public IComando {
public:
    using Datos = std::shared_ptr<const funshi::assets::DatosTerrenoAsset>;

    ResolucionTerrenoComando(SceneRegistry* escena, int idObjeto, Datos antes, Datos despues,
                             std::string descripcion);

    void ejecutar() override;
    void deshacer() override;
    std::string descripcion() const override { return descripcion_; }

private:
    Terreno* terreno() const;

    SceneRegistry* escena_ = nullptr;
    int idObjeto_ = -1;
    Datos antes_;
    Datos despues_;
    std::string descripcion_;
    bool yaAplicado_ = true;
};

#endif  // RESOLUCION_TERRENO_COMANDO_H
