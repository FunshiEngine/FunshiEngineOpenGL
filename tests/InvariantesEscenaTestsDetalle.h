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
// Preambulo compartido por las unidades de InvariantesEscenaTests.
#ifndef INVARIANTESESCENATESTSDETALLE_H
#define INVARIANTESESCENATESTSDETALLE_H

// Pruebas headless de los invariantes de la escena que cualquier cambio de
// rendimiento tiene que conservar:
//   - punteros estables a GameObject y Component ante altas, bajas y
//     reparentado (identidad en las ABI de scripts, inspector y comandos);
//   - orden de actualizacion por objeto (RigidBody, Script, onUpdate en orden
//     de insercion);
//   - direccion estable del transform global entre cuadros y atajo al
//     Transform local sin padre o con padre identidad;
//   - bytes de FOB2 identicos tras guardar, recargar y volver a guardar;
//   - refresco del Color desde auxColor en cada pasada de dibujo.
//
// Patron de las suites headless: CHECK propio, TempPruebas::CarpetaPrueba para
// las carpetas temporales y salida final "OK/FALLOS: N comprobaciones"
// saliendo con 0 o 1.

#include <cstddef>
#include <iostream>
#include <memory>
#include <ostream>
#include <istream>
#include <string>
#include <utility>
#include <vector>

#include "TempPruebas.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Nucleo/Component.h"
#include "../FunshiEngineGL/src/Objetos/GameObject.h"

#define CHECK(cond, msg)                                                       \
    do {                                                                       \
        ++total;                                                               \
        if (!(cond)) {                                                         \
            ++fallos;                                                          \
            std::cout << "  [FALLO] " << msg << " (linea " << __LINE__ << ")"  \
                      << std::endl;                                            \
        }                                                                      \
    } while (0)

namespace InvariantesEscenaTestsDetalle {

extern int total;
extern int fallos;

// Componente de prueba sin persistencia. Cada N es un tipo distinto, asi que
// un objeto admite varios a la vez (la unicidad de componentes es por tipo).
// Si tiene registro, anota su numero en cada onUpdate.
template <int N>
class ComponentePrueba : public Component {
public:
    std::vector<int>* registro = nullptr;

    void onUpdate(GameObject& /*owner*/, float /*deltaTime*/) override {
        if (registro) registro->push_back(N);
    }

protected:
    void serializeComponent(std::ostream* /*file*/) override {}
    void deserializeComponent(std::istream* /*file*/) override {}
};

// Componentes del objeto en orden de insercion (la lista que recorre update).
std::vector<Component*> componentesDe(GameObject& objeto);

// true si `parte` aparece en `todo` en el mismo orden (no necesariamente
// contiguo).
bool esSubsecuencia(const std::vector<Component*>& parte,
                    const std::vector<Component*>& todo);

}  // namespace InvariantesEscenaTestsDetalle
using namespace InvariantesEscenaTestsDetalle;

// Funciones repartidas entre las unidades.
void punterosEstablesAnteMutaciones();
void ordenDeActualizacionPorObjeto();
void direccionDelTransformGlobalEntreCuadros();
void bytesDeFob2TrasGuardarYRecargar();
void refrescoDelColorDesdeAuxColor();

#endif
