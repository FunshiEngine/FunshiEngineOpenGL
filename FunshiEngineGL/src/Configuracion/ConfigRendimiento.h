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
#ifndef CONFIG_RENDIMIENTO_H
#define CONFIG_RENDIMIENTO_H

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <string>
#include <system_error>
#include <utility>
#include <vector>
#include <cstdint>

// Interruptores de rendimiento del juego (<Proyecto>/Memory/Rendimiento.json).
// Cada optimizacion del motor se puede apagar por proyecto. Sin archivo (o sin
// una clave) vale lo de abajo: todo prendido salvo la oclusion, que puede
// mostrar un cuadro tarde un objeto que deja de estar tapado.
//
// Modulo sin GL ni GLFW: lo usan el editor, el juego exportado y la CLI.
// Las claves que este motor no conoce se conservan al guardar, para que un
// proyecto abierto en un motor mas viejo no pierda lo que guardo uno nuevo.

struct ConfigRendimiento {
    enum class Perfil { Bajo, Medio, Alto, Personalizado };
    enum class AnimacionFueraDeCamara { Normal, Reducir, Pausar };

    struct Dibujado {
        bool descarteFrustum = true;      // no dibujar lo que queda fuera de la camara
        bool descarteDistancia = true;    // no dibujar mas alla de la distancia
        float distanciaDescarte = 0.0f;   // 0 = el plano lejano de la camara
        int tamanoMinimoPx = 0;           // 0 = sin minimo en pantalla
        bool descarteCarasTraseras = true;
        bool ordenarObjetos = true;       // opacos adelante->atras, transparentes al final
        bool instanciado = true;          // una llamada para muchas copias iguales
        bool loteEstatico = true;         // solo objetos marcados Estatico
        bool oclusion = false;            // no dibujar lo tapado
        bool clusteres = true;            // recortar por pedazos las mallas
        int clusteresMinTriangulos = 512; // minimo de triangulos para partir en clusteres
        float clusteresMargenFrustum = 0.15f; // guard band extra alrededor del frustum (0..1)
        float clusteresRadioCercano = 2.5f;   // radio en metros alrededor de la camara siempre precargado
    };
    struct Calidad {
        bool lod = true;                  // solo objetos con niveles de detalle
        float sesgoLod = 1.0f;            // >1 baja antes el detalle
        bool lodAutomatico = true;        // niveles generados para mallas grandes
        bool impostores = false;          // reemplazar mallas lejanas por carteles con mapa de normales
        float fraccionImpostor = 0.08f;   // fraccion del alto de pantalla bajo la cual cambia a impostor
        int resolucionImpostor = 256;     // pixeles por vista en el atlas del impostor (64..512)
        int vistasImpostor = 8;           // vistas horizontales horneadas alrededor de Y (1, 4, 8 o 16)
        bool particulasPorDistancia = false;
        AnimacionFueraDeCamara animacionFueraDeCamara = AnimacionFueraDeCamara::Normal;
    };
    struct Sombras {
        float distancia = 0.0f;           // 0 = la de cada luz
        bool estaticasCacheadas = true;   // reutilizar los mapas que no cambiaron
        int resolucionMaxima = 4096;
    };
    struct Fisica {
        int hz = 60;
        int subpasosMaximos = 8;
        bool interpolar = false;
        bool dormir = true;
        bool pisoInvisible = true;        // plano en y = -1 debajo de todo
        bool cascoSimplificado = true;    // MallaCollider de muchos vertices: casco aproximado
        // Capas de colision: nombres (la 0 es la de todos por defecto; sin
        // nombres hay solo esa) y pares de capas que no chocan entre si.
        std::vector<std::string> capas;
        std::vector<std::pair<int, int>> noChocan;

        static constexpr int kMaxCapas = 32;
        // Capas con las que choca `capa` (bit i = capa i).
        std::uint32_t mascaraCapa(int capa) const {
            std::uint32_t mascara = 0xFFFFFFFFu;
            for (const auto& par : noChocan) {
                if (par.first == capa) mascara &= ~(1u << par.second);
                if (par.second == capa) mascara &= ~(1u << par.first);
            }
            return mascara;
        }
        bool chocan(int a, int b) const { return (mascaraCapa(a) >> b) & 1u; }
        void fijarChocan(int a, int b, bool si) {
            if (a > b) std::swap(a, b);
            noChocan.erase(std::remove_if(noChocan.begin(), noChocan.end(),
                                          [a, b](const std::pair<int, int>& par) {
                                              return (par.first == a && par.second == b) ||
                                                     (par.first == b && par.second == a);
                                          }),
                           noChocan.end());
            if (!si) noChocan.emplace_back(a, b);
        }
    };

    static constexpr int kVersion = 1;
    static constexpr const char* kNombreArchivo = "Rendimiento.json";

    Perfil perfil = Perfil::Personalizado;
    Dibujado dibujado;
    Calidad calidad;
    Sombras sombras;
    Fisica fisica;
    // Lo leido del archivo, para conservar claves desconocidas al guardar.
    nlohmann::json original = nlohmann::json::object();

    // --- Nombres -----------------------------------------------------------
    static const char* nombre(Perfil p) {
        switch (p) {
            case Perfil::Bajo: return "bajo";
            case Perfil::Medio: return "medio";
            case Perfil::Alto: return "alto";
            default: return "personalizado";
        }
    }
    static bool perfilDesdeNombre(const std::string& n, Perfil& p) {
        if (n == "bajo") p = Perfil::Bajo;
        else if (n == "medio") p = Perfil::Medio;
        else if (n == "alto") p = Perfil::Alto;
        else if (n == "personalizado") p = Perfil::Personalizado;
        else return false;
        return true;
    }
    static const char* nombre(AnimacionFueraDeCamara a) {
        switch (a) {
            case AnimacionFueraDeCamara::Reducir: return "reducir";
            case AnimacionFueraDeCamara::Pausar: return "pausar";
            default: return "normal";
        }
    }
    static bool animacionDesdeNombre(const std::string& n, AnimacionFueraDeCamara& a) {
        if (n == "normal") a = AnimacionFueraDeCamara::Normal;
        else if (n == "reducir") a = AnimacionFueraDeCamara::Reducir;
        else if (n == "pausar") a = AnimacionFueraDeCamara::Pausar;
        else return false;
        return true;
    }

    // --- Perfiles ----------------------------------------------------------
    // Un perfil solo toca dibujado, calidad y sombras: la fisica cambia como
    // se juega y queda siempre a mano.
    void aplicarPerfil(Perfil p) {
        perfil = p;
        switch (p) {
            case Perfil::Bajo:
                dibujado.tamanoMinimoPx = 4;
                calidad.sesgoLod = 2.0f;
                calidad.particulasPorDistancia = true;
                calidad.animacionFueraDeCamara = AnimacionFueraDeCamara::Pausar;
                sombras.distancia = 40.0f;
                sombras.resolucionMaxima = 1024;
                break;
            case Perfil::Medio:
                dibujado.tamanoMinimoPx = 2;
                calidad.sesgoLod = 1.5f;
                calidad.particulasPorDistancia = true;
                calidad.animacionFueraDeCamara = AnimacionFueraDeCamara::Reducir;
                sombras.distancia = 80.0f;
                sombras.resolucionMaxima = 2048;
                break;
            case Perfil::Alto:
                dibujado.tamanoMinimoPx = 0;
                calidad.sesgoLod = 1.0f;
                calidad.particulasPorDistancia = false;
                calidad.animacionFueraDeCamara = AnimacionFueraDeCamara::Normal;
                sombras.distancia = 0.0f;
                sombras.resolucionMaxima = 4096;
                break;
            case Perfil::Personalizado:
                break;
        }
        if (p != Perfil::Personalizado) {
            dibujado.descarteFrustum = true;
            dibujado.descarteDistancia = true;
            dibujado.instanciado = true;
            dibujado.loteEstatico = true;
            calidad.lod = true;
            sombras.estaticasCacheadas = true;
        }
    }

    // --- Validacion --------------------------------------------------------
    // Acota cada valor a su rango. Devuelve cuantos valores tuvo que corregir.
    int validar() {
        int corregidos = 0;
        auto acotarF = [&](float& v, float lo, float hi) {
            const float c = std::isfinite(v) ? std::clamp(v, lo, hi) : lo;
            if (c != v) { v = c; ++corregidos; }
        };
        auto acotarI = [&](int& v, int lo, int hi) {
            const int c = std::clamp(v, lo, hi);
            if (c != v) { v = c; ++corregidos; }
        };
        acotarF(dibujado.distanciaDescarte, 0.0f, 100000.0f);
        acotarI(dibujado.tamanoMinimoPx, 0, 64);
        acotarI(dibujado.clusteresMinTriangulos, 64, 65536);
        acotarF(dibujado.clusteresMargenFrustum, 0.0f, 1.0f);
        acotarF(dibujado.clusteresRadioCercano, 0.0f, 50.0f);
        acotarF(calidad.sesgoLod, 0.25f, 4.0f);
        acotarF(calidad.fraccionImpostor, 0.01f, 1.0f);
        // Resolucion por vista del impostor: potencia de dos entre 64 y 512, hacia abajo.
        {
            int r = std::clamp(calidad.resolucionImpostor, 64, 512);
            int p = 64;
            while (p * 2 <= r) p *= 2;
            if (p != calidad.resolucionImpostor) {
                calidad.resolucionImpostor = p;
                ++corregidos;
            }
        }
        // Cantidad de vistas horizontales del impostor: 1, 4, 8 o 16.
        {
            const int v = calidad.vistasImpostor;
            const int valido = (v >= 16) ? 16 : ((v >= 8) ? 8 : ((v >= 4) ? 4 : 1));
            if (valido != calidad.vistasImpostor) {
                calidad.vistasImpostor = valido;
                ++corregidos;
            }
        }
        acotarF(sombras.distancia, 0.0f, 5000.0f);
        // Potencia de dos entre 256 y 8192, hacia abajo.
        {
            int r = std::clamp(sombras.resolucionMaxima, 256, 8192);
            int p = 256;
            while (p * 2 <= r) p *= 2;
            if (p != sombras.resolucionMaxima) { sombras.resolucionMaxima = p; ++corregidos; }
        }
        acotarI(fisica.hz, 15, 240);
        acotarI(fisica.subpasosMaximos, 1, 16);
        if (fisica.capas.size() > static_cast<std::size_t>(Fisica::kMaxCapas)) {
            fisica.capas.resize(Fisica::kMaxCapas);
            ++corregidos;
        }
        {
            // Pares ordenados (a <= b), dentro de rango y sin repetir.
            std::vector<std::pair<int, int>> pares;
            for (auto par : fisica.noChocan) {
                if (par.first < 0 || par.second < 0 || par.first >= Fisica::kMaxCapas ||
                    par.second >= Fisica::kMaxCapas) {
                    ++corregidos;
                    continue;
                }
                if (par.first > par.second) std::swap(par.first, par.second);
                if (std::find(pares.begin(), pares.end(), par) != pares.end()) {
                    ++corregidos;
                    continue;
                }
                pares.push_back(par);
            }
            fisica.noChocan = std::move(pares);
        }
        return corregidos;
    }

    // --- JSON --------------------------------------------------------------
    nlohmann::json aJson() const {
        nlohmann::json j = original.is_object() ? original : nlohmann::json::object();
        j["version"] = kVersion;
        j["perfil"] = nombre(perfil);
        auto& d = j["dibujado"];
        if (!d.is_object()) d = nlohmann::json::object();
        d["descarteFrustum"] = dibujado.descarteFrustum;
        d["descarteDistancia"] = dibujado.descarteDistancia;
        d["distanciaDescarte"] = dibujado.distanciaDescarte;
        d["tamanoMinimoPx"] = dibujado.tamanoMinimoPx;
        d["descarteCarasTraseras"] = dibujado.descarteCarasTraseras;
        d["ordenarObjetos"] = dibujado.ordenarObjetos;
        d["instanciado"] = dibujado.instanciado;
        d["loteEstatico"] = dibujado.loteEstatico;
        d["oclusion"] = dibujado.oclusion;
        d["clusteres"] = dibujado.clusteres;
        d["clusteresMinTriangulos"] = dibujado.clusteresMinTriangulos;
        d["clusteresMargenFrustum"] = dibujado.clusteresMargenFrustum;
        d["clusteresRadioCercano"] = dibujado.clusteresRadioCercano;
        auto& c = j["calidad"];
        if (!c.is_object()) c = nlohmann::json::object();
        c["lod"] = calidad.lod;
        c["sesgoLod"] = calidad.sesgoLod;
        c["lodAutomatico"] = calidad.lodAutomatico;
        c["impostores"] = calidad.impostores;
        c["fraccionImpostor"] = calidad.fraccionImpostor;
        c["resolucionImpostor"] = calidad.resolucionImpostor;
        c["vistasImpostor"] = calidad.vistasImpostor;
        c["particulasPorDistancia"] = calidad.particulasPorDistancia;
        c["animacionFueraDeCamara"] = nombre(calidad.animacionFueraDeCamara);
        auto& s = j["sombras"];
        if (!s.is_object()) s = nlohmann::json::object();
        s["distancia"] = sombras.distancia;
        s["estaticasCacheadas"] = sombras.estaticasCacheadas;
        s["resolucionMaxima"] = sombras.resolucionMaxima;
        auto& f = j["fisica"];
        if (!f.is_object()) f = nlohmann::json::object();
        f["hz"] = fisica.hz;
        f["subpasosMaximos"] = fisica.subpasosMaximos;
        f["interpolar"] = fisica.interpolar;
        f["dormir"] = fisica.dormir;
        f["pisoInvisible"] = fisica.pisoInvisible;
        f["cascoSimplificado"] = fisica.cascoSimplificado;
        f["capas"] = fisica.capas;
        {
            nlohmann::json pares = nlohmann::json::array();
            for (const auto& par : fisica.noChocan) pares.push_back({par.first, par.second});
            f["noChocan"] = pares;
        }
        return j;
    }

    // Lee lo que haya en `j`; lo que falte o tenga otro tipo queda con su
    // valor por defecto. `error` describe el primer valor ignorado.
    static ConfigRendimiento desdeJson(const nlohmann::json& j, std::string* error = nullptr) {
        ConfigRendimiento r;
        if (!j.is_object()) {
            if (error) *error = "Rendimiento.json no es un objeto";
            return r;
        }
        r.original = j;
        auto avisar = [&](const std::string& m) {
            if (error && error->empty()) *error = m;
        };
        auto leerB = [&](const nlohmann::json& g, const char* k, bool& v) {
            if (!g.contains(k)) return;
            if (g[k].is_boolean()) v = g[k].get<bool>();
            else avisar(std::string(k) + " debe ser true o false");
        };
        auto leerF = [&](const nlohmann::json& g, const char* k, float& v) {
            if (!g.contains(k)) return;
            if (g[k].is_number()) v = g[k].get<float>();
            else avisar(std::string(k) + " debe ser un numero");
        };
        auto leerI = [&](const nlohmann::json& g, const char* k, int& v) {
            if (!g.contains(k)) return;
            if (g[k].is_number())
                v = static_cast<int>(std::lround(std::clamp(g[k].get<double>(), -1e6, 1e6)));
            else avisar(std::string(k) + " debe ser un numero");
        };
        auto grupo = [&](const char* k) -> const nlohmann::json& {
            static const nlohmann::json vacio = nlohmann::json::object();
            return j.contains(k) && j[k].is_object() ? j[k] : vacio;
        };
        if (j.contains("perfil")) {
            if (!j["perfil"].is_string() ||
                !perfilDesdeNombre(j["perfil"].get<std::string>(), r.perfil))
                avisar("perfil debe ser bajo, medio, alto o personalizado");
        }
        const auto& d = grupo("dibujado");
        leerB(d, "descarteFrustum", r.dibujado.descarteFrustum);
        leerB(d, "descarteDistancia", r.dibujado.descarteDistancia);
        leerF(d, "distanciaDescarte", r.dibujado.distanciaDescarte);
        leerI(d, "tamanoMinimoPx", r.dibujado.tamanoMinimoPx);
        leerB(d, "descarteCarasTraseras", r.dibujado.descarteCarasTraseras);
        leerB(d, "ordenarObjetos", r.dibujado.ordenarObjetos);
        leerB(d, "instanciado", r.dibujado.instanciado);
        leerB(d, "loteEstatico", r.dibujado.loteEstatico);
        leerB(d, "oclusion", r.dibujado.oclusion);
        leerB(d, "clusteres", r.dibujado.clusteres);
        leerI(d, "clusteresMinTriangulos", r.dibujado.clusteresMinTriangulos);
        leerF(d, "clusteresMargenFrustum", r.dibujado.clusteresMargenFrustum);
        leerF(d, "clusteresRadioCercano", r.dibujado.clusteresRadioCercano);
        const auto& c = grupo("calidad");
        leerB(c, "lod", r.calidad.lod);
        leerF(c, "sesgoLod", r.calidad.sesgoLod);
        leerB(c, "lodAutomatico", r.calidad.lodAutomatico);
        leerB(c, "impostores", r.calidad.impostores);
        leerF(c, "fraccionImpostor", r.calidad.fraccionImpostor);
        leerI(c, "resolucionImpostor", r.calidad.resolucionImpostor);
        leerI(c, "vistasImpostor", r.calidad.vistasImpostor);
        leerB(c, "particulasPorDistancia", r.calidad.particulasPorDistancia);
        if (c.contains("animacionFueraDeCamara")) {
            if (!c["animacionFueraDeCamara"].is_string() ||
                !animacionDesdeNombre(c["animacionFueraDeCamara"].get<std::string>(),
                                      r.calidad.animacionFueraDeCamara))
                avisar("animacionFueraDeCamara debe ser normal, reducir o pausar");
        }
        const auto& s = grupo("sombras");
        leerF(s, "distancia", r.sombras.distancia);
        leerB(s, "estaticasCacheadas", r.sombras.estaticasCacheadas);
        leerI(s, "resolucionMaxima", r.sombras.resolucionMaxima);
        const auto& f = grupo("fisica");
        leerI(f, "hz", r.fisica.hz);
        leerI(f, "subpasosMaximos", r.fisica.subpasosMaximos);
        leerB(f, "interpolar", r.fisica.interpolar);
        leerB(f, "dormir", r.fisica.dormir);
        leerB(f, "pisoInvisible", r.fisica.pisoInvisible);
        leerB(f, "cascoSimplificado", r.fisica.cascoSimplificado);
        if (f.contains("capas")) {
            if (!f["capas"].is_array()) {
                avisar("capas debe ser una lista de nombres");
            } else {
                for (const auto& nombre : f["capas"]) {
                    if (nombre.is_string())
                        r.fisica.capas.push_back(nombre.get<std::string>());
                    else
                        avisar("capas: cada nombre debe ser texto");
                }
            }
        }
        if (f.contains("noChocan")) {
            if (!f["noChocan"].is_array()) {
                avisar("noChocan debe ser una lista de pares [a, b]");
            } else {
                for (const auto& par : f["noChocan"]) {
                    if (par.is_array() && par.size() == 2 && par[0].is_number_integer() &&
                        par[1].is_number_integer())
                        r.fisica.noChocan.emplace_back(par[0].get<int>(), par[1].get<int>());
                    else
                        avisar("noChocan: cada par debe ser [a, b] con enteros");
                }
            }
        }
        r.validar();
        return r;
    }

    // --- Archivo -----------------------------------------------------------
    // Archivo ausente: valores por defecto y true. Archivo roto: valores por
    // defecto, false y el motivo en `error`.
    static bool cargar(const std::string& ruta, ConfigRendimiento& salida,
                       std::string* error = nullptr) {
        salida = ConfigRendimiento();
        std::error_code ec;
        if (!std::filesystem::exists(ruta, ec)) return true;
        std::ifstream in(ruta, std::ios::binary);
        if (!in) {
            if (error) *error = "no se pudo abrir " + ruta;
            return false;
        }
        nlohmann::json j = nlohmann::json::parse(in, nullptr, false);
        if (j.is_discarded()) {
            if (error) *error = "JSON invalido en " + ruta;
            return false;
        }
        salida = desdeJson(j, error);
        return true;
    }

    // Escribe a un temporal y lo renombra: un corte a mitad no deja el
    // archivo a medias.
    bool guardar(const std::string& ruta, std::string* error = nullptr) const {
        namespace fs = std::filesystem;
        std::error_code ec;
        const fs::path destino(ruta);
        if (destino.has_parent_path()) fs::create_directories(destino.parent_path(), ec);
        const fs::path tmp = destino.string() + ".tmp";
        {
            std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
            if (!out) {
                if (error) *error = "no se pudo escribir " + tmp.string();
                return false;
            }
            out << aJson().dump(2) << '\n';
            if (!out) {
                if (error) *error = "no se pudo escribir " + tmp.string();
                return false;
            }
        }
        fs::rename(tmp, destino, ec);
        if (ec) {
            fs::remove(tmp, ec);
            if (error) *error = "no se pudo reemplazar " + ruta;
            return false;
        }
        return true;
    }

    // --- Configuracion vigente ---------------------------------------------
    // La del proyecto abierto (editor) o la del juego exportado. Las partes
    // del motor que tienen interruptor la leen de aca.
    static ConfigRendimiento& actual() {
        static ConfigRendimiento c;
        return c;
    }
};

#endif // CONFIG_RENDIMIENTO_H
