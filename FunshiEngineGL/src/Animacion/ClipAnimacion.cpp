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
#include "ClipAnimacion.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>

#include <glm/gtc/quaternion.hpp>
#include <nlohmann/json.hpp>

namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kDegToRad = kPi / 180.0f;
constexpr float kRadToDeg = 180.0f / kPi;

float aplicarEasing(float t, EasingAnimacion easing) {
    if (t <= 0.0f) return 0.0f;
    if (t >= 1.0f) return 1.0f;
    if (easing == EasingAnimacion::Suave)
        return t * t * (3.0f - 2.0f * t);
    return t;
}

glm::quat rotacionACuaternion(const float r[4]) {
    glm::vec3 eje(r[1], r[2], r[3]);
    const float len = glm::length(eje);
    if (len < 1e-6f) eje = glm::vec3(0.0f, 1.0f, 0.0f);
    else eje /= len;
    return glm::angleAxis(r[0] * kDegToRad, eje);
}

void cuaternionARotacion(const glm::quat& qIn, float out[4]) {
    glm::quat q = glm::normalize(qIn);
    if (q.w < 0.0f) q = -q;
    const float wClamped = std::min(1.0f, std::max(-1.0f, q.w));
    const float anguloRad = 2.0f * std::acos(wClamped);
    const float s = std::sqrt(std::max(0.0f, 1.0f - wClamped * wClamped));
    out[0] = anguloRad * kRadToDeg;
    if (s < 1e-5f) {
        out[1] = 0.0f;
        out[2] = 1.0f;
        out[3] = 0.0f;
    } else {
        out[1] = q.x / s;
        out[2] = q.y / s;
        out[3] = q.z / s;
    }
}

bool leerVectorFloat(const nlohmann::json& arr, int n, float* out) {
    if (!arr.is_array() || static_cast<int>(arr.size()) != n) return false;
    for (int i = 0; i < n; ++i) {
        if (!arr[static_cast<std::size_t>(i)].is_number()) return false;
        const float v = arr[static_cast<std::size_t>(i)].get<float>();
        if (!std::isfinite(v)) return false;
        out[i] = v;
    }
    return true;
}

const char* nombreEasing(EasingAnimacion e) {
    return e == EasingAnimacion::Suave ? "suave" : "lineal";
}

// true si los tiempos de los keyframes no decrecen y ninguno es NaN.
bool keyframesOrdenados(const std::vector<KeyframeTransform>& keyframes) {
    float previo = -std::numeric_limits<float>::infinity();
    for (const KeyframeTransform& k : keyframes) {
        if (!(k.tiempo >= previo)) return false;
        previo = k.tiempo;
    }
    return true;
}

}  // namespace

float ClipAnimacion::duracion() const noexcept {
    if (keyframes.empty()) return 0.0f;
    float maxTiempo = 0.0f;
    for (const KeyframeTransform& k : keyframes) {
        if (k.tiempo > maxTiempo) maxTiempo = k.tiempo;
    }
    return maxTiempo;
}

void ClipAnimacion::ordenarKeyframes() {
    std::stable_sort(keyframes.begin(), keyframes.end(),
                     [](const KeyframeTransform& a, const KeyframeTransform& b) {
                         return a.tiempo < b.tiempo;
                     });
}

PoseAnimacion ClipAnimacion::evaluar(float tiempo) const {
    PoseAnimacion pose;
    if (keyframes.empty()) return pose;

    // Con keyframes ordenados por tiempo, `corte` es el primero con tiempo
    // mayor que `tiempo`: el anterior de cada canal es el ultimo con ese canal
    // antes del corte y el siguiente el primero desde el corte. Si no estan
    // ordenados (el editor cambia tiempos sin reordenar) se recorren todos.
    const bool ordenados = !std::isnan(tiempo) && keyframesOrdenados(keyframes);
    const std::size_t corte =
        ordenados ? static_cast<std::size_t>(
                        std::upper_bound(keyframes.begin(), keyframes.end(), tiempo,
                                         [](float t, const KeyframeTransform& k) {
                                             return t < k.tiempo;
                                         }) -
                        keyframes.begin())
                  : 0;

    auto evaluarCanal = [&](auto tieneFn, auto escribirUnoFn,
                            auto interpolarFn) {
        const KeyframeTransform* anterior = nullptr;
        const KeyframeTransform* siguiente = nullptr;
        if (ordenados) {
            for (std::size_t i = corte; i > 0; --i) {
                if (tieneFn(keyframes[i - 1])) {
                    anterior = &keyframes[i - 1];
                    break;
                }
            }
            for (std::size_t i = corte; i < keyframes.size(); ++i) {
                if (tieneFn(keyframes[i])) {
                    siguiente = &keyframes[i];
                    break;
                }
            }
        } else {
            for (const KeyframeTransform& k : keyframes) {
                if (!tieneFn(k)) continue;
                if (k.tiempo <= tiempo) {
                    if (!anterior || k.tiempo >= anterior->tiempo) anterior = &k;
                } else {
                    if (!siguiente || k.tiempo < siguiente->tiempo) siguiente = &k;
                }
            }
        }
        if (!anterior && !siguiente) return;
        if (!anterior) {
            escribirUnoFn(*siguiente);
            return;
        }
        if (!siguiente) {
            escribirUnoFn(*anterior);
            return;
        }
        const float span = siguiente->tiempo - anterior->tiempo;
        if (span <= 1e-6f) {
            escribirUnoFn(*siguiente);
            return;
        }
        const float tLineal = (tiempo - anterior->tiempo) / span;
        const float t = aplicarEasing(tLineal, anterior->easing);
        interpolarFn(*anterior, *siguiente, t);
    };

    evaluarCanal(
        [](const KeyframeTransform& k) { return k.tienePosicion; },
        [&](const KeyframeTransform& k) {
            pose.tienePosicion = true;
            for (int i = 0; i < 3; ++i) pose.posicion[i] = k.posicion[i];
        },
        [&](const KeyframeTransform& a, const KeyframeTransform& b, float t) {
            pose.tienePosicion = true;
            for (int i = 0; i < 3; ++i)
                pose.posicion[i] = a.posicion[i] + (b.posicion[i] - a.posicion[i]) * t;
        });

    evaluarCanal(
        [](const KeyframeTransform& k) { return k.tieneRotacion; },
        [&](const KeyframeTransform& k) {
            pose.tieneRotacion = true;
            for (int i = 0; i < 4; ++i) pose.rotacion[i] = k.rotacion[i];
        },
        [&](const KeyframeTransform& a, const KeyframeTransform& b, float t) {
            pose.tieneRotacion = true;
            const glm::quat qa = rotacionACuaternion(a.rotacion);
            const glm::quat qb = rotacionACuaternion(b.rotacion);
            cuaternionARotacion(glm::slerp(qa, qb, t), pose.rotacion);
        });

    evaluarCanal(
        [](const KeyframeTransform& k) { return k.tieneEscala; },
        [&](const KeyframeTransform& k) {
            pose.tieneEscala = true;
            for (int i = 0; i < 3; ++i) pose.escala[i] = k.escala[i];
        },
        [&](const KeyframeTransform& a, const KeyframeTransform& b, float t) {
            pose.tieneEscala = true;
            for (int i = 0; i < 3; ++i)
                pose.escala[i] = a.escala[i] + (b.escala[i] - a.escala[i]) * t;
        });

    return pose;
}

bool cargarClipDesdeJson(const std::string& rutaAbsoluta, ClipAnimacion& out,
                         std::string& error) {
    error.clear();
    std::ifstream archivo(rutaAbsoluta);
    if (!archivo.is_open()) {
        error = "no se pudo abrir el clip '" + rutaAbsoluta + "'";
        return false;
    }

    nlohmann::json raiz = nlohmann::json::parse(archivo, nullptr, false);
    if (raiz.is_discarded() || !raiz.is_object()) {
        error = "el archivo '" + rutaAbsoluta + "' no es un objeto JSON valido";
        return false;
    }
    if (!raiz.contains("keyframes") || !raiz["keyframes"].is_array()) {
        error = "el clip debe incluir una lista 'keyframes'";
        return false;
    }

    ClipAnimacion clip;
    if (raiz.contains("nombre")) {
        if (!raiz["nombre"].is_string()) {
            error = "el campo 'nombre' debe ser texto";
            return false;
        }
        clip.nombre = raiz["nombre"].get<std::string>();
    }
    if (raiz.contains("bucle")) {
        if (!raiz["bucle"].is_boolean()) {
            error = "el campo 'bucle' debe ser booleano";
            return false;
        }
        clip.bucle = raiz["bucle"].get<bool>();
    }

    const nlohmann::json& arr = raiz["keyframes"];
    clip.keyframes.reserve(arr.size());
    for (std::size_t i = 0; i < arr.size(); ++i) {
        const nlohmann::json& item = arr[i];
        if (!item.is_object()) {
            error = "cada keyframe debe ser un objeto JSON";
            return false;
        }
        if (!item.contains("tiempo") || !item["tiempo"].is_number()) {
            error = "cada keyframe debe tener un 'tiempo' numerico";
            return false;
        }
        KeyframeTransform k;
        k.tiempo = item["tiempo"].get<float>();
        if (!std::isfinite(k.tiempo) || k.tiempo < 0.0f) {
            error = "el tiempo de un keyframe no puede ser negativo ni invalido";
            return false;
        }
        if (item.contains("posicion")) {
            if (!leerVectorFloat(item["posicion"], 3, k.posicion)) {
                error = "posicion debe ser un arreglo de 3 numeros";
                return false;
            }
            k.tienePosicion = true;
        }
        if (item.contains("rotacion")) {
            if (!leerVectorFloat(item["rotacion"], 4, k.rotacion)) {
                error = "rotacion debe ser un arreglo de 4 numeros [grados, x, y, z]";
                return false;
            }
            k.tieneRotacion = true;
        }
        if (item.contains("escala")) {
            if (!leerVectorFloat(item["escala"], 3, k.escala)) {
                error = "escala debe ser un arreglo de 3 numeros";
                return false;
            }
            k.tieneEscala = true;
        }
        if (item.contains("easing")) {
            if (!item["easing"].is_string()) {
                error = "easing debe ser 'lineal' o 'suave'";
                return false;
            }
            const std::string e = item["easing"].get<std::string>();
            if (e == "suave") k.easing = EasingAnimacion::Suave;
            else if (e == "lineal") k.easing = EasingAnimacion::Lineal;
            else {
                error = "easing desconocido: '" + e + "'";
                return false;
            }
        }
        clip.keyframes.push_back(k);
    }

    clip.ordenarKeyframes();
    out = std::move(clip);
    return true;
}

bool guardarClipAJson(const std::string& rutaAbsoluta,
                      const ClipAnimacion& clip, std::string& error) {
    error.clear();
    for (const KeyframeTransform& k : clip.keyframes) {
        if (!std::isfinite(k.tiempo) || k.tiempo < 0.0f) {
            error = "el tiempo de un keyframe no puede ser negativo ni invalido";
            return false;
        }
    }

    ClipAnimacion ordenado = clip;
    ordenado.ordenarKeyframes();

    nlohmann::json raiz;
    raiz["version"] = 1;
    raiz["nombre"] = ordenado.nombre;
    raiz["bucle"] = ordenado.bucle;
    nlohmann::json arr = nlohmann::json::array();
    for (const KeyframeTransform& k : ordenado.keyframes) {
        nlohmann::json item;
        item["tiempo"] = k.tiempo;
        if (k.tienePosicion)
            item["posicion"] = {k.posicion[0], k.posicion[1], k.posicion[2]};
        if (k.tieneRotacion)
            item["rotacion"] = {k.rotacion[0], k.rotacion[1], k.rotacion[2],
                                k.rotacion[3]};
        if (k.tieneEscala)
            item["escala"] = {k.escala[0], k.escala[1], k.escala[2]};
        item["easing"] = nombreEasing(k.easing);
        arr.push_back(std::move(item));
    }
    raiz["keyframes"] = std::move(arr);

    std::error_code ec;
    const std::filesystem::path ruta(rutaAbsoluta);
    if (ruta.has_parent_path())
        std::filesystem::create_directories(ruta.parent_path(), ec);
    if (ec) {
        error = "no se pudo preparar la carpeta de '" + rutaAbsoluta + "'";
        return false;
    }

    std::ofstream archivo(rutaAbsoluta);
    if (!archivo.is_open()) {
        error = "no se pudo escribir el clip '" + rutaAbsoluta + "'";
        return false;
    }
    archivo << raiz.dump(2) << "\n";
    archivo.close();
    if (archivo.fail()) {
        error = "no se pudo escribir el clip '" + rutaAbsoluta + "'";
        return false;
    }
    return true;
}
