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
#include "ManifiestoAssetsCore.h"

#include <fstream>
#include <iostream>

#include "Configuracion/EditorConfig.h"
#include "Diagnosticos/RegistroDiagnosticos.h"
#include <nlohmann/json.hpp>

namespace {

// Version del formato del manifiesto: se incrementa al cambiar el esquema.
// El campo es solo informativo; la lectura no exige una version exacta.
constexpr int VERSION_MANIFIESTO = 2;

// Las seis caras del cubemap del Skybox, con la clave de cada una. Se agrupan en
// un array para que escribir, leer y transformar rutas no puedan quedar por debajo
// de las texturas: el manifiesto declara que su contenido tiene precedencia sobre
// los paths del .db, y sin esto las caras solo vivian en el .db (que se escribe al
// salir, no con Ctrl+S) y se perdian en un guardado intermediano.
constexpr std::array<const char*, 6> CARAS_CUBEMAP = {
    "caraMasX", "caraMenosX", "caraMasY",
    "caraMenosY", "caraMasZ", "caraMenosZ"};

std::array<std::string*, 6> carasCubemap(EntradaAssets& entrada) {
    return {&entrada.caraMasX,  &entrada.caraMenosX, &entrada.caraMasY,
            &entrada.caraMenosY, &entrada.caraMasZ,  &entrada.caraMenosZ};
}

std::array<const std::string*, 6> carasCubemap(const EntradaAssets& entrada) {
    return {&entrada.caraMasX,  &entrada.caraMenosX, &entrada.caraMasY,
            &entrada.caraMenosY, &entrada.caraMasZ,  &entrada.caraMenosZ};
}

nlohmann::json entradaAJson(const EntradaAssets& entrada) {
    nlohmann::json objeto = nlohmann::json::object();
    if (!entrada.malla.empty())
        objeto["malla"] = entrada.malla;
    nlohmann::json texturas = nlohmann::json::array();
    for (const std::string& textura : entrada.texturas)
        texturas.push_back(textura);
    objeto["texturas"] = std::move(texturas);
    if (!entrada.scripts.empty()) {
        nlohmann::json scripts = nlohmann::json::array();
        for (const std::string& script : entrada.scripts) {
            if (!script.empty())
                scripts.push_back(script);
        }
        if (!scripts.empty())
            objeto["scripts"] = std::move(scripts);
    }
    const std::array<const std::string*, 6> caras = carasCubemap(entrada);
    for (std::size_t i = 0; i < caras.size(); ++i)
        if (!caras[i]->empty())
            objeto[CARAS_CUBEMAP[i]] = *caras[i];
    if (!entrada.interfazHtml.empty())
        objeto["interfazHtml"] = entrada.interfazHtml;
    if (!entrada.uiTexturas.empty()) {
        bool alguna = false;
        for (const std::string& t : entrada.uiTexturas)
            if (!t.empty()) { alguna = true; break; }
        if (alguna) {
            nlohmann::json uiTex = nlohmann::json::array();
            for (const std::string& t : entrada.uiTexturas)
                uiTex.push_back(t);
            objeto["uiTexturas"] = std::move(uiTex);
        }
    }
    if (!entrada.particulasPerfil.empty())
        objeto["particulasPerfil"] = entrada.particulasPerfil;
    if (!entrada.particulasTextura.empty())
        objeto["particulasTextura"] = entrada.particulasTextura;
    if (!entrada.animacionClip.empty())
        objeto["animacionClip"] = entrada.animacionClip;
    if (!entrada.animacionGrafo.empty())
        objeto["animacionGrafo"] = entrada.animacionGrafo;
    return objeto;
}

bool jsonAEntrada(const nlohmann::json& objeto, EntradaAssets& entrada) {
    if (!objeto.is_object())
        return false;
    if (objeto.contains("malla") && objeto["malla"].is_string())
        entrada.malla = objeto["malla"].get<std::string>();
    // Leer scripts (nuevo formato: array "scripts")
    if (objeto.contains("scripts") && objeto["scripts"].is_array()) {
        for (const auto& script : objeto["scripts"]) {
            if (script.is_string()) {
                std::string scriptStr = script.get<std::string>();
                if (!scriptStr.empty())
                    entrada.scripts.push_back(std::move(scriptStr));
            }
        }
    }
    // Compatibilidad con formato legacy: campo "script" (string simple)
    else if (objeto.contains("script") && objeto["script"].is_string()) {
        std::string scriptStr = objeto["script"].get<std::string>();
        if (!scriptStr.empty())
            entrada.scripts.push_back(std::move(scriptStr));
    }
    if (objeto.contains("texturas") && objeto["texturas"].is_array()) {
        // Solo los slots presentes (hasta 4); los ausentes quedan vacios.
        const std::size_t slots =
            std::min<std::size_t>(objeto["texturas"].size(), entrada.texturas.size());
        for (std::size_t i = 0; i < slots; ++i)
            if (objeto["texturas"][i].is_string())
                entrada.texturas[i] = objeto["texturas"][i].get<std::string>();
    }
    const std::array<std::string*, 6> caras = carasCubemap(entrada);
    for (std::size_t i = 0; i < caras.size(); ++i)
        if (objeto.contains(CARAS_CUBEMAP[i]) &&
            objeto[CARAS_CUBEMAP[i]].is_string())
            *caras[i] = objeto[CARAS_CUBEMAP[i]].get<std::string>();
    if (objeto.contains("interfazHtml") && objeto["interfazHtml"].is_string())
        entrada.interfazHtml = objeto["interfazHtml"].get<std::string>();
    if (objeto.contains("uiTexturas") && objeto["uiTexturas"].is_array()) {
        for (const auto& t : objeto["uiTexturas"]) {
            entrada.uiTexturas.push_back(t.is_string() ? t.get<std::string>()
                                                       : std::string());
        }
    }
    if (objeto.contains("particulasPerfil") &&
        objeto["particulasPerfil"].is_string())
        entrada.particulasPerfil =
            objeto["particulasPerfil"].get<std::string>();
    if (objeto.contains("particulasTextura") &&
        objeto["particulasTextura"].is_string())
        entrada.particulasTextura =
            objeto["particulasTextura"].get<std::string>();
    if (objeto.contains("animacionClip") &&
        objeto["animacionClip"].is_string())
        entrada.animacionClip = objeto["animacionClip"].get<std::string>();
    if (objeto.contains("animacionGrafo") &&
        objeto["animacionGrafo"].is_string())
        entrada.animacionGrafo = objeto["animacionGrafo"].get<std::string>();
    return true;
}

} // namespace

bool ManifiestoAssetsCore::escribirArchivo(
    const std::string& ruta, const std::map<int, EntradaAssets>& entradas) {
    nlohmann::json documento;
    documento["version"] = VERSION_MANIFIESTO;
    documento["formatoEscena"] = 2;
    nlohmann::json assets = nlohmann::json::object();
    for (const auto& [id, entrada] : entradas)
        assets[std::to_string(id)] = entradaAJson(entrada);
    documento["assets"] = std::move(assets);

    std::ofstream archivo(ruta, std::ios::trunc);
    if (!archivo.is_open()) {
        std::cerr << "ManifiestoAssets: no se pudo escribir " << ruta << '\n';
        return false;
    }
    archivo << documento.dump(2) << '\n';
    return archivo.good();
}

bool ManifiestoAssetsCore::leerArchivo(
    const std::string& ruta, std::map<int, EntradaAssets>& entradas) {
    std::ifstream archivo(ruta);
    if (!archivo.is_open())
        return false;

    // Tolerante: un manifiesto corrupto nunca derriba la carga de la escena;
    // se ignora y se sigue con los paths que deja el .db.
    try {
        nlohmann::json documento;
        archivo >> documento;
        if (!documento.is_object() || !documento.contains("assets"))
            return false;
        for (const auto& [clave, valor] : documento["assets"].items()) {
            int id = 0;
            try {
                id = std::stoi(clave);
            } catch (const std::exception&) {
                continue;
            }
            EntradaAssets entrada;
            if (jsonAEntrada(valor, entrada))
                entradas[id] = std::move(entrada);
        }
        return true;
    } catch (const std::exception& e) {
        registrarExcepcionDiagnostica(
            "Scenes/ManifiestoAssets", e, NivelDiagnostico::Advertencia,
            "manifiesto:" + ruta);
        return false;
    }
}

void ManifiestoAssetsCore::relativizarEntrada(EntradaAssets& entrada) {
    entrada.malla = EditorConfig::relativizarRuta(entrada.malla);
    for (std::string& textura : entrada.texturas)
        textura = EditorConfig::relativizarRuta(textura);
    for (std::string& script : entrada.scripts)
        script = EditorConfig::relativizarRuta(script);
    for (std::string* cara : carasCubemap(entrada))
        *cara = EditorConfig::relativizarRuta(*cara);
    entrada.interfazHtml = EditorConfig::relativizarRuta(entrada.interfazHtml);
    for (std::string& textura : entrada.uiTexturas)
        textura = EditorConfig::relativizarRuta(textura);
    entrada.particulasPerfil =
        EditorConfig::relativizarRuta(entrada.particulasPerfil);
    entrada.particulasTextura =
        EditorConfig::relativizarRuta(entrada.particulasTextura);
    entrada.animacionClip =
        EditorConfig::relativizarRuta(entrada.animacionClip);
    entrada.animacionGrafo =
        EditorConfig::relativizarRuta(entrada.animacionGrafo);
}

void ManifiestoAssetsCore::absolutizarEntrada(EntradaAssets& entrada) {
    entrada.malla = EditorConfig::absolutizarRuta(entrada.malla);
    for (std::string& textura : entrada.texturas)
        textura = EditorConfig::absolutizarRuta(textura);
    for (std::string& script : entrada.scripts)
        script = EditorConfig::absolutizarRuta(script);
    for (std::string* cara : carasCubemap(entrada))
        *cara = EditorConfig::absolutizarRuta(*cara);
    entrada.interfazHtml = EditorConfig::absolutizarRuta(entrada.interfazHtml);
    for (std::string& textura : entrada.uiTexturas)
        textura = EditorConfig::absolutizarRuta(textura);
    entrada.particulasPerfil =
        EditorConfig::absolutizarRuta(entrada.particulasPerfil);
    entrada.particulasTextura =
        EditorConfig::absolutizarRuta(entrada.particulasTextura);
    entrada.animacionClip =
        EditorConfig::absolutizarRuta(entrada.animacionClip);
    entrada.animacionGrafo =
        EditorConfig::absolutizarRuta(entrada.animacionGrafo);
}

std::string ManifiestoAssetsCore::resolverRuta(
    const std::string& persistida, const std::string& actual) {
    return (!persistida.empty() && persistida != actual) ? persistida : actual;
}

bool ManifiestoAssetsCore::entradaVacia(const EntradaAssets& entrada) {
    if (!entrada.malla.empty())
        return false;
    for (const std::string& script : entrada.scripts)
        if (!script.empty())
            return false;
    for (const std::string& textura : entrada.texturas)
        if (!textura.empty()) return false;
    for (const std::string* cara : carasCubemap(entrada))
        if (!cara->empty()) return false;
    if (!entrada.interfazHtml.empty()) return false;
    for (const std::string& textura : entrada.uiTexturas)
        if (!textura.empty()) return false;
    if (!entrada.particulasPerfil.empty()) return false;
    if (!entrada.particulasTextura.empty()) return false;
    if (!entrada.animacionClip.empty()) return false;
    if (!entrada.animacionGrafo.empty()) return false;
    return true;
}
