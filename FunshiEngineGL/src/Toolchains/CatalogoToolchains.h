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
#ifndef CATALOGO_TOOLCHAINS_H
#define CATALOGO_TOOLCHAINS_H

#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

// Identificador de cada sistema de exportacion, scripting o entorno de pruebas
// gestionable desde Opciones -> Proyectos (y FunshiEngineCLI).
enum class IdToolchain : std::uint8_t {
    AndroidExport = 0,
    EscritorioNativo,
    ScriptingJava,
    ScriptingKotlin,
    ScriptingRust,
    AndroidEmulator,
    Scrcpy,
    Total
};

enum class CategoriaToolchain : std::uint8_t {
    Exportacion = 0,
    Scripting,
    PruebasYEntorno
};

enum class EstadoToolchain : std::uint8_t {
    NoInstalado = 0,
    Incompleto,
    Listo
};

struct SubDependenciaToolchain {
    std::string nombre;
    bool instalada = false;
    bool requerida = true;
    std::string ruta;
    std::string detalle;
};

struct EstadoSistemaToolchain {
    IdToolchain id = IdToolchain::AndroidExport;
    std::string clave;
    std::string titulo;
    std::string descripcion;
    std::string licencia;
    CategoriaToolchain categoria = CategoriaToolchain::Exportacion;
    EstadoToolchain estado = EstadoToolchain::NoInstalado;
    std::string resumen;
    std::string rutaBase;
    std::string rutaLog;
    std::uint64_t espacioRequeridoMB = 0;
    bool instalableEnMotor = false;
    bool actualizableEnMotor = false;
    std::vector<SubDependenciaToolchain> subdependencias;
};

struct ResultadoEspacioDisco {
    bool verificado = false;
    bool suficiente = true;
    std::uint64_t disponibleMB = 0;
    std::uint64_t requeridoMB = 0;
    std::string rutaConsultada;
    std::string mensaje;
};

struct DispositivoAndroid {
    std::string serial;
    std::string estadoAdb;  // "device", "offline", "unauthorized"
    std::string modelo;
    bool esEmulador = false;
};

inline const char* claveDeToolchain(IdToolchain id) noexcept {
    switch (id) {
        case IdToolchain::AndroidExport: return "android";
        case IdToolchain::EscritorioNativo: return "desktop";
        case IdToolchain::ScriptingJava: return "java";
        case IdToolchain::ScriptingKotlin: return "kotlin";
        case IdToolchain::ScriptingRust: return "rust";
        case IdToolchain::AndroidEmulator: return "emulator";
        case IdToolchain::Scrcpy: return "scrcpy";
        case IdToolchain::Total: break;
    }
    return "desconocido";
}

inline bool toolchainDesdeClave(const std::string& clave, IdToolchain& out) noexcept {
    if (clave == "android" || clave == "android_export") {
        out = IdToolchain::AndroidExport;
        return true;
    }
    if (clave == "desktop" || clave == "escritorio") {
        out = IdToolchain::EscritorioNativo;
        return true;
    }
    if (clave == "java" || clave == "jdk") {
        out = IdToolchain::ScriptingJava;
        return true;
    }
    if (clave == "kotlin" || clave == "kotlinc") {
        out = IdToolchain::ScriptingKotlin;
        return true;
    }
    if (clave == "rust" || clave == "rustc") {
        out = IdToolchain::ScriptingRust;
        return true;
    }
    if (clave == "emulator" || clave == "avd") {
        out = IdToolchain::AndroidEmulator;
        return true;
    }
    if (clave == "scrcpy") {
        out = IdToolchain::Scrcpy;
        return true;
    }
    return false;
}

inline const char* textoEstadoToolchain(EstadoToolchain e) noexcept {
    switch (e) {
        case EstadoToolchain::NoInstalado: return "No instalado";
        case EstadoToolchain::Incompleto: return "Incompleto";
        case EstadoToolchain::Listo: return "Listo";
    }
    return "Desconocido";
}

// Espacio libre minimo recomendado (en MB) para descarga + extraccion limpia.
inline std::uint64_t espacioRequeridoMBDeToolchain(IdToolchain id) noexcept {
    switch (id) {
        case IdToolchain::AndroidExport: return 4500;
        case IdToolchain::EscritorioNativo: return 0;
        case IdToolchain::ScriptingJava: return 600;
        case IdToolchain::ScriptingKotlin: return 300;
        case IdToolchain::ScriptingRust: return 1500;
        case IdToolchain::AndroidEmulator: return 5500;
        case IdToolchain::Scrcpy: return 80;
        case IdToolchain::Total: break;
    }
    return 0;
}

inline std::string formatearTamanoMB(std::uint64_t mb) {
    std::ostringstream oss;
    if (mb >= 1024) {
        oss << std::fixed << std::setprecision(1)
            << (static_cast<double>(mb) / 1024.0) << " GB";
    } else {
        oss << mb << " MB";
    }
    return oss.str();
}

#endif  // CATALOGO_TOOLCHAINS_H
