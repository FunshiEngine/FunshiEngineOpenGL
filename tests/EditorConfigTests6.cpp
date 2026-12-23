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
// Colores personalizados de la apariencia y temas guardados.

#include "EditorConfigTestsDetalle.h"
#include <nlohmann/json.hpp>
#include "../FunshiEngineGL/src/Configuracion/ConfigPersistence.h"
#include "../FunshiEngineGL/src/Configuracion/TemasGuardados.h"

void seccion27(const fs::path& base) {
    using nlohmann::json;

    // Sin colores personalizados el JSON no lleva "colores": la configuracion
    // de quien nunca los toco queda igual que antes.
    const Apariencia deFabrica;
    CHECK(!ConfigPersistence::aparienciaToJson(deFabrica).contains("colores"),
          "sin colores personalizados no se escribe el objeto colores");
    CHECK(ConfigPersistence::jsonToApariencia(ConfigPersistence::aparienciaToJson(deFabrica)) ==
              deFabrica,
          "round trip sin colores personalizados");

    Apariencia ap;
    ap.rol(RolTema::FondoVentana).fijar(0.1f, 0.2f, 0.3f);
    ap.rol(RolTema::Campo).fijar(0.4f, 0.5f, 0.6f, 0.7f);
    ap.estado(RolEstado::Aviso).fijar(0.9f, 0.6f, 0.1f);
    ap.resaltado.fijar(1.0f, 0.0f, 0.5f);
    ap.marcadorCamara.fijar(0.2f, 0.9f, 0.2f);
    const json conColores = ConfigPersistence::aparienciaToJson(ap);
    CHECK(conColores.contains("colores") && conColores["colores"].contains("fondoVentana") &&
              conColores["colores"].contains("aviso") && !conColores["colores"].contains("texto"),
          "solo se escriben los colores que el usuario fijo");
    CHECK(ConfigPersistence::jsonToApariencia(conColores) == ap,
          "round trip con colores personalizados");

    // Configuracion vieja, sin "colores": todo queda del tema.
    json vieja = ConfigPersistence::aparienciaToJson(deFabrica);
    vieja.erase("colores");
    const Apariencia cargada = ConfigPersistence::jsonToApariencia(vieja);
    bool todoDelTema = !cargada.resaltado.personalizado && !cargada.marcadorLuz.personalizado &&
                       !cargada.marcadorCamara.personalizado;
    for (const ColorOpcional& c : cargada.roles) todoDelTema = todoDelTema && !c.personalizado;
    for (const ColorOpcional& c : cargada.estados) todoDelTema = todoDelTema && !c.personalizado;
    CHECK(todoDelTema, "una configuracion sin colores carga todo como del tema");

    // Valores fuera de rango se acotan; los que no son color se ignoran.
    json rara = ConfigPersistence::aparienciaToJson(deFabrica);
    rara["colores"] = {{"texto", {2.0, -1.0, 0.5}},
                       {"borde", "rojo"},
                       {"campo", {0.1}},
                       {"desconocido", {0.1, 0.2, 0.3}}};
    const Apariencia acotada = ConfigPersistence::jsonToApariencia(rara);
    const ColorOpcional& texto = acotada.rol(RolTema::Texto);
    CHECK(texto.personalizado && texto.rgba[0] == 1.0f && texto.rgba[1] == 0.0f &&
              texto.rgba[2] == 0.5f && texto.rgba[3] == 1.0f,
          "los componentes fuera de [0,1] se acotan y el alfa ausente vale 1");
    CHECK(!acotada.rol(RolTema::Borde).personalizado && !acotada.rol(RolTema::Campo).personalizado,
          "un valor que no es un color se ignora");

    // Contraste WCAG: blanco sobre negro es 21:1, un color consigo mismo 1:1.
    const float blanco[3] = {1.0f, 1.0f, 1.0f};
    const float negro[3] = {0.0f, 0.0f, 0.0f};
    CHECK(std::abs(AparienciaUtil::contraste(blanco, negro) - 21.0f) < 0.01f &&
              std::abs(AparienciaUtil::contraste(negro, negro) - 1.0f) < 0.01f,
          "el contraste sigue la formula WCAG");

    // El resaltado sigue al acento hasta que se personaliza; en B/N es gris.
    float r[3];
    AparienciaUtil::resaltadoEfectivo(deFabrica, r);
    CHECK(r[0] == deFabrica.acento[0] && r[2] == deFabrica.acento[2],
          "el resaltado sin personalizar sigue al acento");
    AparienciaUtil::resaltadoEfectivo(ap, r);
    CHECK(r[0] == 1.0f && r[1] == 0.0f && r[2] == 0.5f, "el resaltado personalizado se respeta");
    Apariencia bn = ap;
    bn.blancoYNegro = true;
    float m[3];
    AparienciaUtil::marcadorEfectivo(bn, bn.marcadorCamara,
                                     AparienciaUtil::kMarcadorCamaraPorDefecto, m);
    CHECK(m[0] == m[1] && m[1] == m[2], "en blanco y negro los marcadores quedan grises");

    // Temas guardados: guardar, listar, aplicar, eliminar.
    const fs::path carpeta = base / "temas";
    std::string error;
    Apariencia otra = ap;
    otra.temaClaro = true;
    otra.radioDifuminado = 333.0f;
    CHECK(TemasGuardados::guardar(carpeta.string(), "Mi tema", otra, error),
          "guarda un tema en la carpeta");
    CHECK(TemasGuardados::guardar(carpeta.string(), "Azul", deFabrica, error),
          "guarda un segundo tema");
    CHECK(!TemasGuardados::guardar(carpeta.string(), "  /  ", deFabrica, error) && !error.empty(),
          "un nombre sin caracteres usables no se guarda y se dice por que");
    Apariencia actual;
    actual.radioDifuminado = 120.0f;
    const auto lista = TemasGuardados::listar(carpeta.string(), actual);
    CHECK(lista.size() == 2 && lista[0].nombre == "Azul" && lista[1].nombre == "Mi tema",
          "lista los temas ordenados por nombre");
    if (lista.size() == 2) {
        CHECK(lista[1].apariencia.temaClaro &&
                  lista[1].apariencia.rol(RolTema::FondoVentana) == ap.rol(RolTema::FondoVentana),
              "el tema trae sus colores");
        CHECK(lista[1].apariencia.radioDifuminado == 120.0f,
              "el radio del difuminado no viaja con el tema");
        CHECK(!lista[0].apariencia.rol(RolTema::FondoVentana).personalizado,
              "un tema sin colores no hereda los del perfil actual");
    }
    CHECK(TemasGuardados::eliminar(carpeta.string(), "Azul") &&
              TemasGuardados::listar(carpeta.string(), actual).size() == 1,
          "elimina un tema");
    CHECK(!TemasGuardados::eliminar(carpeta.string(), "Azul"), "eliminar dos veces devuelve false");

    // Exportar e importar.
    const std::string exportado = (base / "fuera" / "tema.json").string();
    CHECK(TemasGuardados::exportar(exportado, "Exportado", otra, error), "exporta un tema");
    TemasGuardados::Tema leido;
    CHECK(TemasGuardados::importar(exportado, actual, leido, error) && leido.nombre == "Exportado" &&
              leido.apariencia.estado(RolEstado::Aviso) == ap.estado(RolEstado::Aviso),
          "importa el tema exportado");
    {
        std::ofstream f(exportado, std::ios::trunc);
        f << R"({"version": 99, "nombre": "x", "apariencia": {}})";
    }
    CHECK(!TemasGuardados::importar(exportado, actual, leido, error) && !error.empty(),
          "una version mas nueva se rechaza");
    {
        std::ofstream f(exportado, std::ios::trunc);
        f << "{ roto";
    }
    CHECK(!TemasGuardados::importar(exportado, actual, leido, error) && !error.empty(),
          "un archivo roto se rechaza");
}
