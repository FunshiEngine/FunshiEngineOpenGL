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
// Script C++ con campos vec3 cargado de verdad (compilado a .so y abierto con
// dlopen). El ejecutable de esta prueba enlaza vec3 igual que el motor: sin
// exportar sus simbolos a las bibliotecas que carga. Si vec3 vuelve a depender
// de una definicion que solo existe en el motor, el script queda con un
// simbolo sin resolver y la carga falla aca, igual que en el editor.
#include "ScriptsRuntimeTestsDetalle.h"

std::string fuenteScriptVec3() {
    return
        "#include \"Behaviour/IScriptBehaviour.h\"\n"
        "\n"
        "class FUNSHI_NOMBRE_CLASE : public IScriptBehaviour {\n"
        "public:\n"
        "    vec3 destino = vec3(1.0f, 2.0f, 3.0f);\n"
        "    std::vector<vec3> puntos{vec3(), vec3(0.0f, 4.0f, 0.0f)};\n"
        "    float largo = 0.0f;\n"
        "    float producto = 0.0f;\n"
        "\n"
        "    REFLECT_INICIO(FUNSHI_NOMBRE_CLASE)\n"
        "        REFLECT_CAMPO(destino)\n"
        "        REFLECT_ARRAY(puntos)\n"
        "        REFLECT_CAMPO(largo)\n"
        "        REFLECT_CAMPO(producto)\n"
        "    REFLECT_FIN\n"
        "\n"
        "    void onStart(GameObject*) override {}\n"
        "    void onUpdate(GameObject*, float) override {\n"
        "        const vec3 paso = (destino + vec3(1.0f, 0.0f, 0.0f)) * 2.0f;\n"
        "        largo = paso.magnitude();\n"
        "        producto = destino.dot(puntos.back());\n"
        "    }\n"
        "\n"
        "    std::vector<::ReflejoScripts::DefCampo>\n"
        "    camposReflejados() const override { return reflexion(); }\n"
        "};\n"
        "\n"
        "extern \"C\" IScriptBehaviour* FUNSHI_CREAR_COMPORTAMIENTO(\n"
        "    const MotorScript::ApiScriptGameObject* api) {\n"
        "    (void)api;\n"
        "    return new FUNSHI_NOMBRE_CLASE();\n"
        "}\n";
}

void probarScriptConVec3(const fs::path& dir) {
    const std::string fuente = (dir / "ConVec3.cpp").string();
    escribirFuente(fuente, fuenteScriptVec3());
    ComportamientoCargado conVec3;
    std::string error;
    const bool ok =
        ScriptRuntime::compilarYCargar(fuente, "ConVec3", conVec3, error);
    CHECK(ok, "el script con campos vec3 compila y carga");
    if (!ok) {
        std::cout << "  Error del backend: " << error << std::endl;
        return;
    }
    if (!conVec3.valido()) return;

    const ValorCampo* destino = nullptr;
    const ValorCampo* puntos = nullptr;
    std::vector<ValorCampo> valores = extraerCampos(conVec3);
    for (const auto& v : valores) {
        if (v.nombre == "destino") destino = &v;
        if (v.nombre == "puntos") puntos = &v;
    }
    CHECK(destino && destino->tag == TagTipo::Vec3,
          "el campo vec3 se refleja con el tipo Vec3");
    CHECK(puntos && puntos->tag == TagTipo::Vec3s,
          "el std::vector<vec3> se refleja con el tipo Vec3s");
    if (destino && destino->tag == TagTipo::Vec3) {
        const vec3& d = destino->como<vec3>();
        CHECK(casiIgual(d.x, 1.0f) && casiIgual(d.y, 2.0f) &&
                  casiIgual(d.z, 3.0f),
              "el valor inicial del vec3 se lee desde el script");
    }
    if (puntos && puntos->tag == TagTipo::Vec3s)
        CHECK(puntos->como<std::vector<vec3>>().size() == 2,
              "la lista de vec3 trae sus 2 elementos");

    for (auto& v : valores)
        if (v.nombre == "destino") v.contenido = vec3(2.0f, 0.0f, 1.0f);
    inyectarCampos(conVec3, valores);
    ScriptRuntime::llamarActualizar(conVec3, nullptr, 0.016f);

    for (const auto& v : extraerCampos(conVec3)) {
        if (v.nombre == "destino") {
            const vec3& d = v.como<vec3>();
            CHECK(casiIgual(d.x, 2.0f) && casiIgual(d.y, 0.0f) &&
                      casiIgual(d.z, 1.0f),
                  "el vec3 inyectado llega al script");
        }
        // (2+1, 0, 1) * 2 = (6, 0, 2): largo = sqrt(40).
        if (v.nombre == "largo")
            CHECK(casiIgual(v.como<float>(), std::sqrt(40.0f)),
                  "el script suma, escala y mide un vec3");
        // (2, 0, 1) . (0, 4, 0) = 0.
        if (v.nombre == "producto")
            CHECK(casiIgual(v.como<float>(), 0.0f),
                  "el script calcula el producto escalar de dos vec3");
    }
    ScriptRuntime::descargar(conVec3, nullptr);
}
