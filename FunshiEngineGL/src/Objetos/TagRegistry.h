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
#ifndef TAGREGISTRY_H
#define TAGREGISTRY_H

#include <set>
#include <string>
#include <vector>

class TagRegistry {
public:
    static void registrar(const std::string& tag) {
        if (!tag.empty()) tags().insert(tag);
    }

    static std::vector<std::string> registrados() {
        return std::vector<std::string>(tags().begin(), tags().end());
    }

    static void reiniciarPorDefecto() {
        tags() = std::set<std::string>{"Untagged",
            "gameObject", "simpleObject", "iluminacion", "sonido",
            "interface", "grilla", "camara"};
    }

private:
    static std::set<std::string>& tags() {
        static std::set<std::string> valores{"Untagged",
            "gameObject", "simpleObject", "iluminacion", "sonido",
            "interface", "grilla", "camara"};
        return valores;
    }
};

#endif
