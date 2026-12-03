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
#ifndef PINCEL_TERRENO_COMANDO_H
#define PINCEL_TERRENO_COMANDO_H

#include <string>

#include "../IComando.h"
#include "../../Objetos/Componentes/Terreno/PincelTerreno.h"

class SceneRegistry;

// Un trazo de pincel sobre un terreno (mouse abajo -> arriba) como una sola
// entrada del historial. El trazo ya se aplico mientras se pintaba: la
// primera ejecucion no hace nada y las siguientes (rehacer) escriben el
// estado de despues; deshacer() escribe el de antes. El objeto se busca por
// id, asi el comando no guarda punteros que un borrado podria invalidar.
class PincelTerrenoComando : public IComando {
public:
    PincelTerrenoComando(SceneRegistry* escena, int idObjeto, ParcheTerreno parche);

    void ejecutar() override;
    void deshacer() override;
    std::string descripcion() const override;

private:
    class Terreno* terreno() const;

    SceneRegistry* escena_ = nullptr;
    int idObjeto_ = -1;
    ParcheTerreno parche_;
    bool yaAplicado_ = true;
};

#endif  // PINCEL_TERRENO_COMANDO_H
