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
// Interruptores de rendimiento del proyecto (Memory/Rendimiento.json).
#include "EditorConfigTestsDetalle.h"
#include "../FunshiEngineGL/src/Configuracion/ConfigRendimiento.h"

#include <nlohmann/json.hpp>

void seccion31(const fs::path& base) {
    using CR = ConfigRendimiento;
    const fs::path dir = base / "rendimiento";
    fs::create_directories(dir);
    const std::string ruta = (dir / CR::kNombreArchivo).string();

    // 1. Sin archivo: valores de siempre y carga exitosa.
    {
        CR c;
        c.dibujado.instanciado = false;
        std::string error;
        CHECK(CR::cargar(ruta, c, &error) && error.empty(), "sin archivo carga sin error");
        CHECK(c.dibujado.instanciado && c.dibujado.descarteFrustum, "sin archivo: descarte e instanciado prendidos");
        CHECK(c.dibujado.descarteCarasTraseras && c.dibujado.ordenarObjetos &&
                  c.dibujado.clusteres && !c.dibujado.oclusion &&
                  c.dibujado.clusteresMinTriangulos == 512 &&
                  std::fabs(c.dibujado.clusteresMargenFrustum - 0.15f) < 1e-4f &&
                  std::fabs(c.dibujado.clusteresRadioCercano - 2.5f) < 1e-4f,
              "sin archivo: caras traseras, orden, clusteres y precarga cercanos por defecto; oclusion apagada");
        CHECK(c.fisica.hz == 60 && c.fisica.subpasosMaximos == 8 && c.fisica.dormir &&
                  c.fisica.pisoInvisible && c.fisica.cascoSimplificado,
              "sin archivo: 60 Hz, 8 subpasos, dormir, piso invisible y casco simplificado");
        CHECK(c.calidad.lod && c.calidad.lodAutomatico,
              "sin archivo: LOD general y automatico prendidos");
        CHECK(!c.calidad.impostores &&
                  std::fabs(c.calidad.fraccionImpostor - 0.08f) < 1e-5f &&
                  c.calidad.resolucionImpostor == 256 && c.calidad.vistasImpostor == 8,
              "sin archivo: impostores apagados por defecto (opcionales)");
        CHECK(c.perfil == CR::Perfil::Personalizado, "sin archivo: perfil personalizado");
    }

    // 2. Ida y vuelta.
    {
        CR c;
        c.aplicarPerfil(CR::Perfil::Bajo);
        c.dibujado.descarteCarasTraseras = false;
        c.dibujado.ordenarObjetos = false;
        c.fisica.hz = 50;
        c.calidad.animacionFueraDeCamara = CR::AnimacionFueraDeCamara::Reducir;
        c.calidad.impostores = true;
        c.calidad.fraccionImpostor = 0.12f;
        c.calidad.resolucionImpostor = 512;
        c.calidad.vistasImpostor = 16;
        std::string error;
        CHECK(c.guardar(ruta, &error), "guardar Rendimiento.json");
        CHECK(!fs::exists(ruta + ".tmp"), "guardar no deja el temporal");
        CR l;
        CHECK(CR::cargar(ruta, l, &error) && error.empty(), "cargar lo guardado");
        CHECK(l.perfil == CR::Perfil::Bajo, "ida y vuelta: perfil");
        CHECK(!l.dibujado.descarteCarasTraseras && !l.dibujado.ordenarObjetos && l.fisica.hz == 50,
              "ida y vuelta: valores");
        CHECK(l.calidad.animacionFueraDeCamara == CR::AnimacionFueraDeCamara::Reducir,
              "ida y vuelta: animacion fuera de camara");
        CHECK(l.calidad.impostores &&
                  std::fabs(l.calidad.fraccionImpostor - 0.12f) < 1e-5f &&
                  l.calidad.resolucionImpostor == 512 && l.calidad.vistasImpostor == 16,
              "ida y vuelta: configuracion de impostores");
        CHECK(l.sombras.resolucionMaxima == 1024 && l.dibujado.tamanoMinimoPx == 4,
              "ida y vuelta: valores del perfil bajo");
    }

    // 3. Claves desconocidas se conservan.
    {
        std::ofstream(ruta) << R"({"version": 9, "futuro": {"x": 1},
            "fisica": {"hz": 30, "capas": ["Defecto", "Jugador"]}})";
        CR c;
        CHECK(CR::cargar(ruta, c), "cargar archivo de un motor mas nuevo");
        CHECK(c.fisica.hz == 30, "lee las claves conocidas");
        CHECK(c.guardar(ruta), "guardar sobre el de un motor mas nuevo");
        std::ifstream in(ruta);
        nlohmann::json j = nlohmann::json::parse(in, nullptr, false);
        CHECK(j.contains("futuro") && j["futuro"]["x"] == 1, "conserva un grupo desconocido");
        CHECK(j["fisica"].contains("capas") && j["fisica"]["capas"].size() == 2,
              "conserva una clave desconocida dentro de un grupo conocido");
        CHECK(j["version"] == CR::kVersion, "escribe su version");
    }

    // 4. Validacion: rangos, potencia de dos, tipos y enums.
    {
        nlohmann::json j = {
            {"perfil", "ultra"},
            {"dibujado", {{"tamanoMinimoPx", 500}, {"instanciado", "si"}}},
            {"calidad", {{"sesgoLod", 0.0}, {"animacionFueraDeCamara", "congelar"},
                         {"fraccionImpostor", 5.0}, {"resolucionImpostor", 300},
                         {"vistasImpostor", 6}}},
            {"sombras", {{"resolucionMaxima", 3000}, {"distancia", -5}}},
            {"fisica", {{"hz", 1000}, {"subpasosMaximos", 0}}},
        };
        std::string error;
        CR c = CR::desdeJson(j, &error);
        CHECK(!error.empty(), "un valor invalido se informa");
        CHECK(c.perfil == CR::Perfil::Personalizado, "perfil desconocido: queda personalizado");
        CHECK(c.dibujado.tamanoMinimoPx == 64, "tamano minimo acotado a 64");
        CHECK(c.dibujado.instanciado, "tipo equivocado: valor por defecto");
        CHECK(c.calidad.sesgoLod == 0.25f, "sesgo de LOD acotado");
        CHECK(std::fabs(c.calidad.fraccionImpostor - 1.0f) < 1e-5f &&
                  c.calidad.resolucionImpostor == 256 && c.calidad.vistasImpostor == 4,
              "parametros de impostores acotados y normalizados");
        CHECK(c.calidad.animacionFueraDeCamara == CR::AnimacionFueraDeCamara::Normal,
              "animacion desconocida: normal");
        CHECK(c.sombras.resolucionMaxima == 2048, "resolucion a potencia de dos hacia abajo");
        CHECK(c.sombras.distancia == 0.0f, "distancia de sombras no negativa");
        CHECK(c.fisica.hz == 240 && c.fisica.subpasosMaximos == 1, "fisica acotada");
        CR v;
        v.calidad.sesgoLod = std::nanf("");
        CHECK(v.validar() == 1 && v.calidad.sesgoLod == 0.25f, "NaN se corrige");
    }

    // 5. Perfiles: no tocan la fisica y alto deja todo al maximo.
    {
        CR c;
        c.fisica.hz = 45;
        c.aplicarPerfil(CR::Perfil::Medio);
        CHECK(c.fisica.hz == 45, "un perfil no cambia la fisica");
        CHECK(c.sombras.resolucionMaxima == 2048 && c.calidad.particulasPorDistancia, "perfil medio");
        c.aplicarPerfil(CR::Perfil::Alto);
        CHECK(c.dibujado.tamanoMinimoPx == 0 && c.sombras.distancia == 0.0f &&
                  !c.calidad.particulasPorDistancia,
              "perfil alto");
        CR::Perfil p;
        CHECK(CR::perfilDesdeNombre("bajo", p) && p == CR::Perfil::Bajo, "nombre de perfil");
        CHECK(!CR::perfilDesdeNombre("Bajo", p), "nombres de perfil en minusculas");
    }

    // 6. Archivo roto: valores por defecto y error.
    {
        std::ofstream(ruta, std::ios::trunc) << "{ roto";
        CR c;
        c.fisica.hz = 99;
        std::string error;
        CHECK(!CR::cargar(ruta, c, &error) && !error.empty(), "JSON invalido informa error");
        CHECK(c.fisica.hz == 60, "JSON invalido deja los valores por defecto");
    }
}
