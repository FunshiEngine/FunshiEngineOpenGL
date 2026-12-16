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
#include "ConfigPersistence.h"
#include "../Localizacion/Localizacion.h"
#include "../Diagnosticos/RegistroDiagnosticos.h"

#include <nlohmann/json.hpp>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>

namespace {

void escribirJson(const std::string& ruta, const nlohmann::json& j) {
    std::error_code ec;
    const std::string::size_type sep = ruta.find_last_of("/\\");
    if (sep != std::string::npos)
        std::filesystem::create_directories(ruta.substr(0, sep), ec);

    // Escritura atomica: primero a un temporal y despues rename encima del
    // destino. El truncate directo dejaba el JSON cortado si el proceso moria
    // a mitad de escritura (crash/corte de luz) y la configuracion se perdia;
    // con el rename el archivo original solo se reemplaza cuando el nuevo ya
    // esta completo en disco.
    const std::string temporal = ruta + ".tmp";
    {
        std::ofstream out(temporal, std::ios::trunc);
        if (!out.is_open()) return;
        out << j.dump(2) << '\n';
        out.flush();
        if (!out.good()) {
            out.close();
            std::filesystem::remove(temporal, ec);
            return;
        }
    }
    std::filesystem::rename(temporal, ruta, ec);
    if (!ec) return;

    // Respaldo si el rename fallo (p. ej. destino bloqueado en Windows): se
    // descarta el temporal y se reintenta la escritura directa.
    ec.clear();
    std::filesystem::remove(temporal, ec);
    std::ofstream outDirecto(ruta, std::ios::trunc);
    if (!outDirecto.is_open()) return;
    outDirecto << j.dump(2) << '\n';
}

nlohmann::json leerJson(const std::string& ruta) {
    std::ifstream in(ruta);
    if (!in.is_open()) return nlohmann::json::object();
    nlohmann::json j;
    try {
        in >> j;
    } catch (const std::exception& e) {
        registrarExcepcionDiagnostica(
            "Configuracion/ConfigPersistence", e,
            NivelDiagnostico::Advertencia, "configuracion:" + ruta);
        return nlohmann::json::object();
    } catch (...) {
        registrarFalloDiagnostico(
            "Configuracion/ConfigPersistence", "error_desconocido",
            "No se pudo interpretar la configuracion " + ruta,
            NivelDiagnostico::Advertencia);
        return nlohmann::json::object();
    }
    return j.is_object() ? j : nlohmann::json::object();
}

// Camara libre del editor <-> JSON. La usa la escena abierta y cada entrada
// del mapa de escenas.
void leerCamaraEdicion(const nlohmann::json& ce, CamaraEdicion& out) {
    bool valida = false;
    if (ce.contains("posicion") && ce["posicion"].is_array() && ce["posicion"].size() == 3) {
        bool ok = true;
        for (int i = 0; i < 3; ++i) {
            if (!ce["posicion"][i].is_number()) { ok = false; break; }
            const float v = ce["posicion"][i].get<float>();
            if (!std::isfinite(v)) { ok = false; break; }
            out.posicion[i] = v;
        }
        if (ok) valida = true;
    }
    if (ce.contains("rotacion") && ce["rotacion"].is_array() && ce["rotacion"].size() == 4) {
        bool ok = true;
        float r[4] = {};
        for (int i = 0; i < 4; ++i) {
            if (!ce["rotacion"][i].is_number()) { ok = false; break; }
            r[i] = ce["rotacion"][i].get<float>();
            if (!std::isfinite(r[i])) { ok = false; break; }
        }
        if (ok) {
            for (int i = 0; i < 4; ++i) out.rotacion[i] = r[i];
        }
    }
    if (ce.contains("fov") && ce["fov"].is_number()) {
        const float v = ce["fov"].get<float>();
        if (std::isfinite(v) && v > 1.0f && v < 179.0f) out.fov = v;
    }
    if (ce.contains("orthoSize") && ce["orthoSize"].is_number()) {
        const float v = ce["orthoSize"].get<float>();
        if (std::isfinite(v) && v > 0.01f) out.orthoSize = v;
    }
    if (ce.contains("proyeccion") && ce["proyeccion"].is_number_integer()) {
        const int pr = ce["proyeccion"].get<int>();
        out.proyeccion = (pr == 1) ? 1 : 0;
    }
    out.configurada = valida;
}

nlohmann::json camaraEdicionAJson(const CamaraEdicion& c) {
    return {
        {"posicion", {c.posicion[0], c.posicion[1], c.posicion[2]}},
        {"rotacion", {c.rotacion[0], c.rotacion[1], c.rotacion[2], c.rotacion[3]}},
        {"fov", c.fov},
        {"orthoSize", c.orthoSize},
        {"proyeccion", c.proyeccion},
    };
}

} // namespace

void ConfigPersistence::escribirJson(const std::string& ruta, const nlohmann::json& j) {
    ::escribirJson(ruta, j);
}

nlohmann::json ConfigPersistence::leerJson(const std::string& ruta) {
    return ::leerJson(ruta);
}

nlohmann::json ConfigPersistence::aparienciaToJson(const Apariencia& a) {
    nlohmann::json j;
    j["temaClaro"] = a.temaClaro;
    j["blancoYNegro"] = a.blancoYNegro;
    j["acento"] = {a.acento[0], a.acento[1], a.acento[2], a.acento[3]};
    // Los dos colores del cielo se guardan tal como los eligio el usuario (sin
    // correcciones). La clave antigua "fondo" (un unico color para todo el
    // fondo) se sigue LEYENDO para no perder configuraciones viejas, pero no se
    // vuelve a escribir: escribirla con el color superior era un dato falso para
    // cualquier lector que todavia la esperara.
    j["fondoSuperior"] = {a.fondoSuperior[0], a.fondoSuperior[1], a.fondoSuperior[2]};
    j["fondoInferior"] = {a.fondoInferior[0], a.fondoInferior[1], a.fondoInferior[2]};
    j["radioDifuminado"] = a.radioDifuminado;
    j["colorCollider"] = {a.colorCollider[0], a.colorCollider[1],
                          a.colorCollider[2], a.colorCollider[3]};
    return j;
}

Apariencia ConfigPersistence::jsonToApariencia(const nlohmann::json& j) {
    Apariencia a;
    if (j.contains("temaClaro") && j["temaClaro"].is_boolean())
        a.temaClaro = j["temaClaro"].get<bool>();
    if (j.contains("blancoYNegro") && j["blancoYNegro"].is_boolean())
        a.blancoYNegro = j["blancoYNegro"].get<bool>();
    if (j.contains("acento") && j["acento"].is_array() && j["acento"].size() == 4) {
        for (int i = 0; i < 4; ++i)
            if (j["acento"][i].is_number())
                a.acento[i] = j["acento"][i].get<float>();
    }
    // Leemos primero los nuevos campos; si no existen, caemos en el antiguo
    // "fondo" (un solo color para todo el fondo) y lo copiamos a ambos
    // (compatibilidad hacia atras; esa clave es de solo lectura, no se vuelve a
    // escribir).
    bool tieneSuperior = false, tieneInferior = false;
    if (j.contains("fondoSuperior") && j["fondoSuperior"].is_array() && j["fondoSuperior"].size() == 3) {
        for (int i = 0; i < 3; ++i)
            if (j["fondoSuperior"][i].is_number())
                a.fondoSuperior[i] = j["fondoSuperior"][i].get<float>();
        tieneSuperior = true;
    }
    if (j.contains("fondoInferior") && j["fondoInferior"].is_array() && j["fondoInferior"].size() == 3) {
        for (int i = 0; i < 3; ++i)
            if (j["fondoInferior"][i].is_number())
                a.fondoInferior[i] = j["fondoInferior"][i].get<float>();
        tieneInferior = true;
    }
    if (!tieneSuperior || !tieneInferior) {
        if (j.contains("fondo") && j["fondo"].is_array() && j["fondo"].size() == 3) {
            for (int i = 0; i < 3; ++i)
                if (j["fondo"][i].is_number()) {
                    if (!tieneSuperior) a.fondoSuperior[i] = j["fondo"][i].get<float>();
                    if (!tieneInferior) a.fondoInferior[i] = j["fondo"][i].get<float>();
                }
        }
    }

    // Los colores del cielo se respetan tal como quedaron guardados: cualquier
    // valor que el usuario haya elegido con el selector es valido, incluidos los
    // cielos claros. Solo se acota lo que no puede venir de la interfaz y
    // romperia el degradado: componentes no finitos o fuera de [0, 1].
    auto acotarCielo = [](float c[3]) {
        for (int i = 0; i < 3; ++i) {
            if (!std::isfinite(c[i])) {
                c[i] = 0.0f;
            } else if (c[i] < 0.0f) {
                c[i] = 0.0f;
            } else if (c[i] > 1.0f) {
                c[i] = 1.0f;
            }
        }
    };
    acotarCielo(a.fondoSuperior);
    acotarCielo(a.fondoInferior);

    // Radio del difuminado...
    // por defecto, que es el que venia implicito en las constantes de la grilla.
    // Un valor fuera de rango o no finito (editado a mano, corrupto) se acota
    // al rango admitido para que el perfil en memoria sea siempre valido, igual
    // que si el usuario lo hubiera movido con el slider.
    if (j.contains("radioDifuminado") && j["radioDifuminado"].is_number()) {
        const float radio = j["radioDifuminado"].get<float>();
        if (!std::isfinite(radio) ||
            radio < AparienciaUtil::kRadioDifuminadoMinimo) {
            a.radioDifuminado = radio < AparienciaUtil::kRadioDifuminadoMinimo
                                    ? AparienciaUtil::kRadioDifuminadoMinimo
                                    : AparienciaUtil::kRadioDifuminadoPorDefecto;
        } else if (radio > AparienciaUtil::kRadioDifuminadoMaximo) {
            a.radioDifuminado = AparienciaUtil::kRadioDifuminadoMaximo;
        } else {
            a.radioDifuminado = radio;
        }
    }
    if (j.contains("colorCollider") && j["colorCollider"].is_array() &&
        j["colorCollider"].size() == 4) {
        for (int i = 0; i < 4; ++i) {
            if (j["colorCollider"][i].is_number()) {
                const float v = j["colorCollider"][i].get<float>();
                a.colorCollider[i] =
                    std::isfinite(v) ? std::clamp(v, 0.0f, 1.0f) : a.colorCollider[i];
            }
        }
    }
    return a;
}

ConfigPersistence::General ConfigPersistence::cargarGeneral(const std::string& ruta) {
    General g;
    const std::string rutaReal = ruta.empty() ? ProjectPaths::rutaConfiguracionGeneral() : ruta;
    nlohmann::json j = leerJson(rutaReal);
    if (j.empty()) return g;

    // Compatibilidad: formato viejo con seccion "menu". Se lee ANTES de las
    // claves modernas (que van abajo y la pisan) y solo cuando no existe
    // "ultimoProyecto", igual que el lector historico de EditorConfig: si no,
    // el legacy ganaba sobre lo moderno y rompia la prioridad ya probada.
    if (!j.contains("ultimoProyecto") && j.contains("menu") && j["menu"].is_object()) {
        const auto& m = j["menu"];
        if (m.contains("proyecto") && m["proyecto"].is_string())
            g.ultimoProyecto = m["proyecto"].get<std::string>();
        if (m.contains("idioma") && m["idioma"].is_string())
            g.idioma = Localizacion::normalizarIdioma(m["idioma"].get<std::string>());
        if (m.contains("sensibilidadCamara") && m["sensibilidadCamara"].is_number())
            g.sensibilidadCamara = m["sensibilidadCamara"].get<float>();
    }

    if (j.contains("version") && j["version"].is_number_integer())
        g.version = j["version"].get<int>();
    if (j.contains("ultimoProyecto") && j["ultimoProyecto"].is_string())
        g.ultimoProyecto = j["ultimoProyecto"].get<std::string>();
    if (j.contains("idioma") && j["idioma"].is_string())
        // Versiones viejas guardaban el nombre ("Espanol"); se migra al codigo.
        g.idioma = Localizacion::normalizarIdioma(j["idioma"].get<std::string>());
    if (j.contains("sensibilidadCamara") && j["sensibilidadCamara"].is_number())
        g.sensibilidadCamara = j["sensibilidadCamara"].get<float>();
    if (j.contains("sensibilidadMovimientoCamara") && j["sensibilidadMovimientoCamara"].is_number())
        g.sensibilidadMovimientoCamara = j["sensibilidadMovimientoCamara"].get<float>();
    if (j.contains("volumenMaestro") && j["volumenMaestro"].is_number())
        g.volumenMaestro = j["volumenMaestro"].get<float>();
    if (j.contains("escalaInterfaz") && j["escalaInterfaz"].is_number())
        g.escalaInterfaz = j["escalaInterfaz"].get<float>();
    if (j.contains("apariencia") && j["apariencia"].is_object())
        g.apariencia = jsonToApariencia(j["apariencia"]);
    auto cargarMapaAtajos = [](const nlohmann::json& obj, MapaAtajosEditor& destino) {
        for (auto it = obj.begin(); it != obj.end(); ++it) {
            AccionEditor accion = AccionEditor::CamaraAdelante;
            if (!MapaAtajosEditor::accionPorClaveJson(it.key(), accion)) continue;
            if (!it.value().is_object()) continue;
            const auto& v = it.value();
            CombinacionTecla comb;
            if (v.contains("tecla") && v["tecla"].is_string())
                comb.tecla = v["tecla"].get<std::string>();
            if (v.contains("ctrl") && v["ctrl"].is_boolean())
                comb.ctrl = v["ctrl"].get<bool>();
            if (v.contains("shift") && v["shift"].is_boolean())
                comb.shift = v["shift"].get<bool>();
            if (v.contains("alt") && v["alt"].is_boolean())
                comb.alt = v["alt"].get<bool>();
            destino.establecer(accion, comb);
        }
    };

    if (j.contains("atajosEditor") && j["atajosEditor"].is_object()) {
        cargarMapaAtajos(j["atajosEditor"], g.perfilesAtajos.global3D);
    }
    if (j.contains("atajosEditor2D") && j["atajosEditor2D"].is_object()) {
        cargarMapaAtajos(j["atajosEditor2D"], g.perfilesAtajos.global2D);
    }
    if (j.contains("perfilesAtajosEditor") && j["perfilesAtajosEditor"].is_object()) {
        for (auto it = j["perfilesAtajosEditor"].begin();
             it != j["perfilesAtajosEditor"].end(); ++it) {
            if (!it.value().is_object() || GestorPerfilesAtajosEditor::esReservado(it.key()))
                continue;
            MapaAtajosEditor mapa = MapaAtajosEditor::porDefecto3D();
            cargarMapaAtajos(it.value(), mapa);
            g.perfilesAtajos.perfilesPersonalizados[it.key()] = std::move(mapa);
        }
    }
    if (j.contains("atajosPorProyecto") && j["atajosPorProyecto"].is_object()) {
        for (auto it = j["atajosPorProyecto"].begin();
             it != j["atajosPorProyecto"].end(); ++it) {
            if (it.value().is_string()) {
                g.perfilesAtajos.asignarPerfilAProyecto(it.key(), it.value().get<std::string>());
            }
        }
    }
    g.atajosEditor = g.perfilesAtajos.global3D;
    if (j.contains("mods") && j["mods"].is_object()) {
        for (auto it = j["mods"].begin(); it != j["mods"].end(); ++it) {
            if (it.value().is_boolean())
                g.mods[it.key()] = it.value().get<bool>();
        }
    }

    return g;
}

void ConfigPersistence::guardarGeneral(const General& g, const std::string& ruta) {
    const std::string rutaReal = ruta.empty() ? ProjectPaths::rutaConfiguracionGeneral() : ruta;
    nlohmann::json j;
    j["version"] = g.version;
    if (!g.ultimoProyecto.empty()) j["ultimoProyecto"] = g.ultimoProyecto;
    j["idioma"] = g.idioma;
    j["sensibilidadCamara"] = g.sensibilidadCamara;
    j["sensibilidadMovimientoCamara"] = g.sensibilidadMovimientoCamara;
    j["volumenMaestro"] = g.volumenMaestro;
    j["escalaInterfaz"] = g.escalaInterfaz;
    j["apariencia"] = aparienciaToJson(g.apariencia);
    auto serializarMapaAtajos = [](const MapaAtajosEditor& mapa) {
        nlohmann::json obj = nlohmann::json::object();
        for (const auto& m : MapaAtajosEditor::metadatos()) {
            const CombinacionTecla& c = mapa.obtener(m.accion);
            obj[m.claveJson] = {
                {"tecla", c.tecla},
                {"ctrl", c.ctrl},
                {"shift", c.shift},
                {"alt", c.alt},
            };
        }
        return obj;
    };
    const MapaAtajosEditor& mapa3D =
        (g.perfilesAtajos.global3D == MapaAtajosEditor::porDefecto3D() &&
         g.atajosEditor != MapaAtajosEditor::porDefecto3D())
            ? g.atajosEditor
            : g.perfilesAtajos.global3D;
    j["atajosEditor"] = serializarMapaAtajos(mapa3D);
    j["atajosEditor2D"] = serializarMapaAtajos(g.perfilesAtajos.global2D);
    if (!g.perfilesAtajos.perfilesPersonalizados.empty()) {
        nlohmann::json perfilesJson = nlohmann::json::object();
        for (const auto& [nombre, mapa] : g.perfilesAtajos.perfilesPersonalizados) {
            perfilesJson[nombre] = serializarMapaAtajos(mapa);
        }
        j["perfilesAtajosEditor"] = std::move(perfilesJson);
    }
    if (!g.perfilesAtajos.asignacionPorProyecto.empty()) {
        nlohmann::json asigJson = nlohmann::json::object();
        for (const auto& [proj, perfil] : g.perfilesAtajos.asignacionPorProyecto) {
            asigJson[proj] = perfil;
        }
        j["atajosPorProyecto"] = std::move(asigJson);
    }
    for (const auto& [id, activo] : g.mods)
        j["mods"][id] = activo;
    escribirJson(rutaReal, j);
}

ConfigPersistence::Proyecto ConfigPersistence::cargarProyecto(const std::string& nombreProyecto,
                                                              const std::string& ruta) {
    Proyecto p;
    const std::string rutaReal = ruta.empty() ? ProjectPaths::rutaConfiguracionProyecto(nombreProyecto) : ruta;
    nlohmann::json j = leerJson(rutaReal);

    // Fallback: Configuracion.json viejo en Memory/
    if (j.empty() && ruta.empty()) {
        j = leerJson(ProjectPaths::directorioMemory(nombreProyecto) + "/Configuracion.json");
    }
    if (j.empty()) return p;

    if (j.contains("version") && j["version"].is_number_integer())
        p.version = j["version"].get<int>();

    if (j.contains("editor") && j["editor"].is_object()) {
        const auto& ed = j["editor"];
        if (ed.contains("ventanaCamarasAbierta") && ed["ventanaCamarasAbierta"].is_boolean())
            p.ventanaCamarasAbierta = ed["ventanaCamarasAbierta"].get<bool>();
        if (ed.contains("gizmoOperacion") && ed["gizmoOperacion"].is_number_integer())
            p.gizmoOperacion = ed["gizmoOperacion"].get<int>();
        if (ed.contains("gizmoGlobal") && ed["gizmoGlobal"].is_boolean())
            p.gizmoGlobal = ed["gizmoGlobal"].get<bool>();
        if (ed.contains("camaraActivaId") && ed["camaraActivaId"].is_number_integer())
            p.camaraActivaId = ed["camaraActivaId"].get<int>();
        if (ed.contains("camaraEdicion") && ed["camaraEdicion"].is_object())
            leerCamaraEdicion(ed["camaraEdicion"], p.camaraEdicion);
        if (ed.contains("escenaAbierta") && ed["escenaAbierta"].is_string())
            p.escenaAbierta = ed["escenaAbierta"].get<std::string>();
        if (ed.contains("escenas") && ed["escenas"].is_object()) {
            for (auto it = ed["escenas"].begin(); it != ed["escenas"].end(); ++it) {
                if (!it.value().is_object()) continue;
                EstadoEscenaEditor estado;
                const auto& e = it.value();
                if (e.contains("camaraActivaId") && e["camaraActivaId"].is_number_integer())
                    estado.camaraActivaId = e["camaraActivaId"].get<int>();
                if (e.contains("camaraEdicion") && e["camaraEdicion"].is_object())
                    leerCamaraEdicion(e["camaraEdicion"], estado.camaraEdicion);
                p.escenas[it.key()] = estado;
            }
        }
        // Dimension: ausente o no entero -> 3D (proyectos previos al campo).
        if (ed.contains("dimension") && ed["dimension"].is_number_integer())
            p.dimension = dimensionProyectoDesdeEntero(ed["dimension"].get<int>());
        if (ed.contains("ventanas") && ed["ventanas"].is_object()) {
            for (auto it = ed["ventanas"].begin(); it != ed["ventanas"].end(); ++it) {
                if (it.value().is_boolean())
                    p.estadoVentanas[it.key()] = it.value().get<bool>();
            }
        }
    }
    if (j.contains("mods") && j["mods"].is_object()) {
        for (auto it = j["mods"].begin(); it != j["mods"].end(); ++it) {
            if (it.value().is_boolean())
                p.mods[it.key()] = it.value().get<bool>();
        }
    }
    return p;
}

void ConfigPersistence::guardarProyecto(const Proyecto& p, const std::string& nombreProyecto,
                                        const std::string& ruta) {
    const std::string rutaReal = ruta.empty() ? ProjectPaths::rutaConfiguracionProyecto(nombreProyecto) : ruta;
    nlohmann::json j;
    j["version"] = p.version;
    j["editor"]["ventanaCamarasAbierta"] = p.ventanaCamarasAbierta;
    j["editor"]["gizmoOperacion"] = p.gizmoOperacion;
    j["editor"]["gizmoGlobal"] = p.gizmoGlobal;
    j["editor"]["camaraActivaId"] = p.camaraActivaId;
    if (p.camaraEdicion.configurada)
        j["editor"]["camaraEdicion"] = camaraEdicionAJson(p.camaraEdicion);
    if (!p.escenaAbierta.empty()) j["editor"]["escenaAbierta"] = p.escenaAbierta;
    for (const auto& [id, estado] : p.escenas) {
        nlohmann::json e;
        e["camaraActivaId"] = estado.camaraActivaId;
        if (estado.camaraEdicion.configurada)
            e["camaraEdicion"] = camaraEdicionAJson(estado.camaraEdicion);
        j["editor"]["escenas"][id] = e;
    }
    j["editor"]["dimension"] = dimensionProyectoAEntero(p.dimension);
    for (const auto& [nombre, abierta] : p.estadoVentanas)
        j["editor"]["ventanas"][nombre] = abierta;
    for (const auto& [id, activo] : p.mods)
        j["mods"][id] = activo;
    escribirJson(rutaReal, j);
}
