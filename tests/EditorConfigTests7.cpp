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
#include "EditorConfigTestsDetalle.h"

#include "../FunshiEngineGL/src/Configuracion/ConfigPersistence.h"

#include <nlohmann/json.hpp>

// Estado del editor por escena: la escena abierta y la camara de cada una
// vuelven igual al leer, y una config de antes (sin esos campos) sigue
// leyendose con los valores de siempre.
void seccion28(const fs::path& base) {
    const std::string ruta = (base / "escenas" / "ConfiguracionProyecto.json").string();
    fs::create_directories(base / "escenas");

    ConfigPersistence::Proyecto p;
    p.escenaAbierta = "c425ae";
    EstadoEscenaEditor principal;
    principal.camaraActivaId = 7;
    principal.camaraEdicion.configurada = true;
    principal.camaraEdicion.posicion[0] = 1.0f;
    principal.camaraEdicion.posicion[1] = 2.0f;
    principal.camaraEdicion.posicion[2] = 3.0f;
    principal.camaraEdicion.fov = 60.0f;
    EstadoEscenaEditor nivel;
    nivel.camaraActivaId = -1;
    nivel.camaraEdicion.configurada = true;
    nivel.camaraEdicion.posicion[1] = 8.0f;
    nivel.camaraEdicion.posicion[2] = 40.0f;
    p.escenas["principal"] = principal;
    p.escenas["c425ae"] = nivel;
    EstadoEscenaEditor sinCamara;  // escena que nunca movio la camara libre
    sinCamara.camaraActivaId = 4;
    p.escenas["sincam"] = sinCamara;
    ConfigPersistence::guardarProyecto(p, "PruebaEscenas", ruta);

    const ConfigPersistence::Proyecto leido = ConfigPersistence::cargarProyecto("PruebaEscenas", ruta);
    CHECK(leido.escenaAbierta == "c425ae", "recuerda la escena abierta");
    CHECK(leido.escenas.size() == 3, "guarda el estado de cada escena");
    const auto itS = leido.escenas.find("sincam");
    CHECK(itS != leido.escenas.end() && itS->second.camaraActivaId == 4 &&
              !itS->second.camaraEdicion.configurada,
          "una escena sin camara libre movida no inventa una");
    const auto itP = leido.escenas.find("principal");
    CHECK(itP != leido.escenas.end() && itP->second.camaraActivaId == 7 &&
              itP->second.camaraEdicion.posicion[0] == 1.0f &&
              itP->second.camaraEdicion.posicion[1] == 2.0f &&
              itP->second.camaraEdicion.posicion[2] == 3.0f &&
              itP->second.camaraEdicion.fov == 60.0f,
          "la camara activa y la camara libre vuelven por escena");
    const auto itN = leido.escenas.find("c425ae");
    CHECK(itN != leido.escenas.end() && itN->second.camaraActivaId == -1 &&
              itN->second.camaraEdicion.posicion[1] == 8.0f &&
              itN->second.camaraEdicion.posicion[2] == 40.0f,
          "cada escena conserva su propia camara");

    // Una config sin escenas: sin escena abierta ni estados guardados.
    const std::string rutaVieja = (base / "escenas" / "Vieja.json").string();
    {
        std::ofstream f(rutaVieja, std::ios::trunc);
        f << R"({"editor": {"camaraActivaId": 3}})";
    }
    const ConfigPersistence::Proyecto viejo = ConfigPersistence::cargarProyecto("Vieja", rutaVieja);
    CHECK(viejo.escenaAbierta.empty() && viejo.escenas.empty(),
          "una config de antes se lee sin estado por escena");

    // Un estado roto no tumba la lectura del resto.
    const std::string rutaRota = (base / "escenas" / "Rota.json").string();
    {
        std::ofstream f(rutaRota, std::ios::trunc);
        f << R"({"editor": {"escenaAbierta": "abc123", "escenas": {"abc123": "no es objeto", "ok": {"camaraActivaId": 2}}}})";
    }
    const ConfigPersistence::Proyecto roto = ConfigPersistence::cargarProyecto("Rota", rutaRota);
    CHECK(roto.escenaAbierta == "abc123", "lee la escena abierta aunque un estado este roto");
    const auto itOk = roto.escenas.find("ok");
    CHECK(itOk != roto.escenas.end() && itOk->second.camaraActivaId == 2,
          "lee los estados que estan bien");
    CHECK(roto.escenas.find("abc123") == roto.escenas.end(), "ignora el estado roto");

    // Sin escena abierta no se escribe la clave.
    ConfigPersistence::Proyecto vacio;
    const std::string rutaVacia = (base / "escenas" / "Vacia.json").string();
    ConfigPersistence::guardarProyecto(vacio, "Vacia", rutaVacia);
    const nlohmann::json j = ConfigPersistence::leerJson(rutaVacia);
    const bool sinClave = !j.contains("editor") || !j["editor"].contains("escenaAbierta");
    CHECK(sinClave, "un proyecto sin escenas no agrega la escena abierta");
}
