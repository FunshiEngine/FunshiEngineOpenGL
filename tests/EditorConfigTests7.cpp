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

#include "../FunshiEngineGL/src/Configuracion/AppsPorExtension.h"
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

// Color de wireframe del collider (#6): default, modo B/N, restablecer y JSON.
void seccion29(const fs::path& base) {
    Apariencia ap;
    CHECK(ap.colorCollider[0] == 0.0f && ap.colorCollider[1] == 1.0f &&
              ap.colorCollider[2] == 0.0f && ap.colorCollider[3] == 1.0f,
          "colorCollider nace en verde opaco por defecto");

    ap.colorCollider[0] = 0.25f;
    ap.colorCollider[1] = 0.5f;
    ap.colorCollider[2] = 0.75f;
    ap.colorCollider[3] = 0.8f;

    float ef[4] = {};
    AparienciaUtil::colorColliderEfectivo(ap, ef);
    CHECK(ef[0] == 0.25f && ef[1] == 0.5f && ef[2] == 0.75f && ef[3] == 0.8f,
          "sin B/N colorColliderEfectivo devuelve el color elegido");

    ap.blancoYNegro = true;
    ap.temaClaro = false;
    AparienciaUtil::colorColliderEfectivo(ap, ef);
    CHECK(ef[0] == 1.0f && ef[1] == 1.0f && ef[2] == 1.0f && ef[3] == 0.8f,
          "en B/N oscuro colorColliderEfectivo es blanco conservando alpha");

    ap.temaClaro = true;
    AparienciaUtil::colorColliderEfectivo(ap, ef);
    CHECK(ef[0] == 0.0f && ef[1] == 0.0f && ef[2] == 0.0f && ef[3] == 0.8f,
          "en B/N claro colorColliderEfectivo es negro conservando alpha");

    // Color personalizado por componente: prevalece en modo normal y respeta B/N.
    const float propio[4] = {0.9f, 0.3f, 0.1f, 0.6f};
    ap.blancoYNegro = false;
    AparienciaUtil::colorColliderEfectivo(ap, true, propio, ef);
    CHECK(ef[0] == 0.9f && ef[1] == 0.3f && ef[2] == 0.1f && ef[3] == 0.6f,
          "en modo normal el color personalizado del collider reemplaza al global");
    ap.blancoYNegro = true;
    ap.temaClaro = false;
    AparienciaUtil::colorColliderEfectivo(ap, true, propio, ef);
    CHECK(ef[0] == 1.0f && ef[1] == 1.0f && ef[2] == 1.0f && ef[3] == 0.6f,
          "en B/N oscuro el color propio se fuerza a blanco conservando su alpha");

    ap.blancoYNegro = false;
    const std::string ruta = (base / "color_collider.json").string();
    ConfigPersistence::General g;
    g.apariencia = ap;
    ConfigPersistence::guardarGeneral(g, ruta);
    const ConfigPersistence::General leida = ConfigPersistence::cargarGeneral(ruta);
    CHECK(leida.apariencia == ap && leida.apariencia.colorCollider[0] == 0.25f &&
              leida.apariencia.colorCollider[1] == 0.5f &&
              leida.apariencia.colorCollider[2] == 0.75f &&
              leida.apariencia.colorCollider[3] == 0.8f,
          "colorCollider sobrevive el round-trip JSON de Apariencia");

    // Acotamiento ante valores corruptos/fuera de rango.
    const std::string rutaCorrupta = (base / "color_collider_corrupto.json").string();
    {
        std::ofstream f(rutaCorrupta, std::ios::trunc);
        f << R"({"apariencia": {"colorCollider": [-2.0, 3.5, 0.5, 1.5]}})";
    }
    const ConfigPersistence::General acotada = ConfigPersistence::cargarGeneral(rutaCorrupta);
    CHECK(acotada.apariencia.colorCollider[0] == 0.0f &&
              acotada.apariencia.colorCollider[1] == 1.0f &&
              acotada.apariencia.colorCollider[2] == 0.5f &&
              acotada.apariencia.colorCollider[3] == 1.0f,
          "colorCollider fuera de rango se acota a [0, 1]");

    ap.restablecer();
    CHECK(ap.colorCollider[0] == 0.0f && ap.colorCollider[1] == 1.0f &&
              ap.colorCollider[2] == 0.0f && ap.colorCollider[3] == 1.0f,
          "restablecer vuelve colorCollider al verde por defecto");

    // Aplicacion externa por defecto segun extension de script.
    const std::string rutaApps = (base / "AppsPorExtension.json").string();
    AppsPorExtension::invalidarCache();
    CHECK(AppsPorExtension::obtener(".java", rutaApps).empty(),
          "sin configurar devuelve vacio (usa Editor de texto nativo)");
    AppsPorExtension::establecer("JAVA", "/usr/bin/code", rutaApps);
    AppsPorExtension::establecer(".cpp", "kate", rutaApps);
    AppsPorExtension::invalidarCache();
    CHECK(AppsPorExtension::obtener(".java", rutaApps) == "/usr/bin/code" &&
              AppsPorExtension::obtener("CPP", rutaApps) == "kate",
          "AppsPorExtension normaliza extensiones y persiste en disco");
    CHECK(AppsPorExtension::nombreLegible("/usr/bin/code") == "code",
          "nombreLegible extrae el nombre del ejecutable");
    AppsPorExtension::quitar(".java", rutaApps);
    AppsPorExtension::invalidarCache();
    CHECK(AppsPorExtension::obtener(".java", rutaApps).empty() &&
              AppsPorExtension::obtener(".cpp", rutaApps) == "kate",
          "quitar vuelve la extension al Editor de texto nativo sin afectar otras");
}

void seccion30(const fs::path& base) {
    const fs::path dir = base / "concurrencia";
    std::error_code ec;
    fs::create_directories(dir, ec);
    const std::string ruta = (dir / "ConfiguracionProyecto.json").string();

    // 1. Claves desconocidas en disco se preservan al guardar.
    {
        std::ofstream f(ruta, std::ios::trunc);
        f << R"({"version":3,"campoExterno":"valor_cli","editor":{"camaraActivaId":2,"extraEditor":42,"ventanas":{"Inspector":true}}})";
    }
    EditorConfig cfg;
    cfg.cargarProyecto("Conc", ruta);
    CHECK(cfg.datos().camaraActivaId == 2, "cargarProyecto lee camaraActivaId inicial");

    // 2. Herramienta externa cambia camaraActivaId en disco mientras el editor
    //    solo alterna un panel; guardarProyecto fusiona ambos cambios.
    {
        ConfigPersistence::Proyecto ext = ConfigPersistence::cargarProyecto("Conc", ruta);
        ext.camaraActivaId = 9;
        ConfigPersistence::guardarProyecto(ext, "Conc", ruta);
    }
    cfg.datos().estadoVentanas["Consola"] = true;
    cfg.guardarProyecto("Conc", ruta);

    const nlohmann::json j = ConfigPersistence::leerJson(ruta);
    CHECK(j.contains("campoExterno") && j["campoExterno"] == "valor_cli",
          "guardarProyecto preserva claves desconocidas en la raiz");
    CHECK(j["editor"].contains("extraEditor") && j["editor"]["extraEditor"] == 42,
          "guardarProyecto preserva claves desconocidas dentro de editor");
    CHECK(j["editor"]["camaraActivaId"] == 9,
          "guardarProyecto conserva camaraActivaId editada externamente");
    CHECK(j["editor"]["ventanas"]["Consola"] == true &&
              j["editor"]["ventanas"]["Inspector"] == true,
          "guardarProyecto conserva cambios locales de paneles junto a los previos");

    // 3. recargarProyectoExterno adopta cambios externos en campos no tocados
    //    y conserva ediciones locales en campos tocados.
    cfg.datos().gizmoGlobal = true;
    {
        ConfigPersistence::Proyecto ext = ConfigPersistence::cargarProyecto("Conc", ruta);
        ext.camaraActivaId = 15;
        ext.ventanaCamarasAbierta = true;
        ConfigPersistence::guardarProyecto(ext, "Conc", ruta);
    }
    const bool cambio = cfg.recargarProyectoExterno("Conc", ruta);
    CHECK(cambio, "recargarProyectoExterno informa cambios adoptados");
    CHECK(cfg.datos().camaraActivaId == 15 && cfg.datos().ventanaCamarasAbierta,
          "recargarProyectoExterno adopta campos cambiados externamente");
    CHECK(cfg.datos().gizmoGlobal == true,
          "recargarProyectoExterno conserva campo editado localmente");
}
