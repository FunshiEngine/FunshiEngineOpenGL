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
#ifndef SCENESERIALIZER_H
#define SCENESERIALIZER_H

#include <fstream>
#include <istream>
#include <ostream>
#include <string>
#include <unordered_map>

class EditorController;
class SceneRegistry;
class GameObject;
class AssetManager;
class RegistroDiagnosticos;

template <typename T>
class Position;

// Escena guardada en memoria con los mismos bytes que SceneSerializer::save
// deja en disco: el texto de BBDDObjetos.txt (lineas separadas por '\n') y
// el binario FOB2 de cada objeto bajo el nombre de su archivo.
struct SnapshotEscena {
    std::string indice;
    // "ObjectN<id>.db" -> bytes del binario del objeto.
    std::unordered_map<std::string, std::string> objetos;

    // Misma regla que GameScene::validarIndiceSnapshot: el indice no esta
    // vacio, lista al menos un objeto y cada nombre listado (sin marcadores
    // ni comentarios) tiene un binario no vacio.
    bool valido() const;
    void clear();
};

class SceneSerializer {
private:
    SceneRegistry* scene;
    EditorController* editor;
    // Fuente de mallas compartidas: se inyecta a cada Modelos3D antes de
    // deserializar su path, para que la geometria se cachee en el
    // AssetManager en lugar de re-parsear Assimp por objeto.
    AssetManager* assets;
    RegistroDiagnosticos* diagnosticos;

    // Con `memoria` el binario de cada objeto va a memoria->objetos; sin
    // el, a filename/ObjectN<id>.db.
    void savePreOrder(Position<GameObject*>* root,
                       std::ostream& archive,
                       const std::string& filename,
                       SnapshotEscena* memoria);

    // Con `memoria` el binario de cada objeto sale de memoria->objetos; sin
    // el, de semiPath/ObjectN<id>.db.
    void loadPreOrder(std::istream& file,
                      GameObject* parent,
                      const std::string& semiPath,
                      const SnapshotEscena* memoria,
                      bool& cargaCompleta);

    // Limpia la escena y la reconstruye desde un indice ya abierto.
    // `etiqueta` nombra el origen en los diagnosticos.
    bool reconstruir(std::istream& indice,
                     const std::string& etiqueta,
                     const std::string& semiPath,
                     const SnapshotEscena* memoria);

public:
    SceneSerializer(SceneRegistry* value,
                    EditorController* controller,
                    AssetManager* assetsManager = nullptr,
                    RegistroDiagnosticos* registro = nullptr);

    void save(const std::string& filename);

    bool load(const std::string& pathTxt,
              const std::string& semiPath);

    // Guarda la escena en `destino` con los mismos bytes que save(filename)
    // (indice y binarios) y con el mismo efecto sobre la escena viva: un
    // hijo con id 0 recibe un id libre antes de escribirse.
    void save(SnapshotEscena& destino);

    // Reconstruye la escena desde `origen` igual que load(pathTxt, semiPath)
    // desde los archivos que save(filename) habria escrito.
    bool load(const SnapshotEscena& origen);
};

#endif
