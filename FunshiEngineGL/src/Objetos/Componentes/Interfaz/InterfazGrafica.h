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
#ifndef INTERFAZ_GRAFICA_H
#define INTERFAZ_GRAFICA_H

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "../Nucleo/Component.h"
#include "InterfaceComponent.h"
#include "../../../UI/LienzoUI.h"
#include "../../../UI/SistemaUI.h"

// Tipo de motor de render/logica que impulsa una capa dentro de InterfazGrafica.
enum class TipoCapaInterfaz : std::uint8_t {
    Nativa = 0,
    Web = 1,
    Kotlin = 2,
};

inline const char* nombreTipoCapaInterfaz(TipoCapaInterfaz tipo) {
    switch (tipo) {
        case TipoCapaInterfaz::Nativa: return "nativa";
        case TipoCapaInterfaz::Web:    return "web";
        case TipoCapaInterfaz::Kotlin: return "kotlin";
    }
    return "nativa";
}

inline bool tipoCapaInterfazDesdeNombre(const std::string& nombre,
                                        TipoCapaInterfaz& out) {
    if (nombre == "nativa" || nombre == "native" || nombre == "ui") {
        out = TipoCapaInterfaz::Nativa;
        return true;
    }
    if (nombre == "web" || nombre == "html") {
        out = TipoCapaInterfaz::Web;
        return true;
    }
    if (nombre == "kotlin" || nombre == "kt") {
        out = TipoCapaInterfaz::Kotlin;
        return true;
    }
    return false;
}

struct ConfigCapaWeb {
    std::string rutaHtml;
    AnclaInterfaz ancla = AnclaInterfaz::Centro;
    glm::vec2 desplazamiento{0.0f, 0.0f};
    bool tamanoAuto = true;
    glm::vec2 tamano{0.0f, 0.0f};
};

struct ConfigCapaKotlin {
    std::string rutaScriptKt;
    std::string nombreClase;
    std::string parametrosJson;
};

// Bus clave-valor JSON compartido entre todas las capas (Nativa, Web, Kotlin)
// de una misma InterfazGrafica.
class EstadoInterfazCompartido {
public:
    bool establecer(const std::string& clave, const std::string& valorJson);
    std::string leer(const std::string& clave) const;
    bool existe(const std::string& clave) const;
    void limpiar();

    const std::map<std::string, std::string>& entradas() const noexcept {
        return valores_;
    }

    std::size_t revision() const noexcept { return revision_; }

    std::string serializarJson() const;
    bool deserializarJson(const std::string& jsonObjeto);

    // Reemplaza placeholders `{{clave}}` por el valor legible almacenado.
    std::string resolverPlaceholders(const std::string& texto) const;

private:
    std::map<std::string, std::string> valores_;
    std::size_t revision_ = 0;
};

// Una capa ordenable dentro del componente unificado InterfazGrafica.
// Un mismo componente puede combinar libremente capas Nativa, Web y Kotlin.
struct CapaInterfaz {
    std::string id;
    TipoCapaInterfaz tipo = TipoCapaInterfaz::Nativa;
    bool activa = true;
    float zLocal = 0.0f;

    // Datos por tipo:
    LienzoUI lienzoNativo;      // Tipo::Nativa y salida reconciliada de Kotlin
    SistemaUI sistemaNativo;    // Estado vivo de interaccion (no serializado)
    ConfigCapaWeb web;          // Tipo::Web
    ConfigCapaKotlin kotlin;    // Tipo::Kotlin

    // Adaptador runtime para que las capas Web reutilicen OverlayInterfaces y
    // VistasWebUI sin duplicar el pipeline CEF / Android WebView.
    std::unique_ptr<InterfaceComponent> adaptadorWebRuntime;

    // Identificador opaco de instancia Kotlin UI (gestionado por MotorInterfazKotlin).
    std::uint64_t handleKotlinRuntime = 0;
    std::string errorKotlinRuntime;

    CapaInterfaz() = default;
    CapaInterfaz(const CapaInterfaz& otra);
    CapaInterfaz& operator=(const CapaInterfaz& otra);
    CapaInterfaz(CapaInterfaz&&) noexcept = default;
    CapaInterfaz& operator=(CapaInterfaz&&) noexcept = default;

    // Sincroniza el adaptador Web interno con `web` + `zGlobal` + `activa`.
    InterfaceComponent* sincronizarAdaptadorWeb(bool componenteActivo,
                                                float zComponente);
};

// Componente unificado de Interfaces Graficas del juego.
// Agrupa capas Nativa (LienzoUI/UIRenderer), Web (HTML/CSS/JS) y Kotlin
// (InterfazKotlin DSL declarativa) en un solo componente configurable, con
// orden de apilado (z, zLocal), despacho de entrada de arriba hacia abajo y
// estado compartido.
class InterfazGrafica : public Component {
public:
    InterfazGrafica() = default;
    ~InterfazGrafica() override;

    bool estaActiva() const noexcept { return activo_; }
    void setActiva(bool valor) noexcept { activo_ = valor; }

    float getZ() const noexcept { return z_; }
    void setZ(float valor) noexcept { z_ = valor; }

    EstadoInterfazCompartido& estado() noexcept { return estado_; }
    const EstadoInterfazCompartido& estado() const noexcept { return estado_; }

    std::vector<CapaInterfaz>& capas() noexcept { return capas_; }
    const std::vector<CapaInterfaz>& capas() const noexcept { return capas_; }

    CapaInterfaz* buscarCapa(const std::string& id);
    const CapaInterfaz* buscarCapa(const std::string& id) const;

    CapaInterfaz& agregarCapaNativa(const std::string& id, float zLocal = 0.0f);
    CapaInterfaz& agregarCapaWeb(const std::string& id,
                                 const std::string& rutaHtml = "",
                                 float zLocal = 0.0f);
    CapaInterfaz& agregarCapaKotlin(const std::string& id,
                                    const std::string& rutaScriptKt = "",
                                    const std::string& nombreClase = "",
                                    float zLocal = 0.0f);

    bool quitarCapa(const std::string& id);
    bool quitarCapaIndice(std::size_t indice);
    bool moverCapa(std::size_t desde, std::size_t hasta);

    // Devuelve punteros a las capas activas ordenadas por zLocal ascendente
    // (atras -> adelante para dibujar).
    std::vector<CapaInterfaz*> capasActivasOrdenadas();

    // Actualiza la interaccion de las capas Nativa y Kotlin de adelante hacia
    // atras (mayor zLocal primero): si una capa superior captura el puntero,
    // las inferiores reciben entrada sin hover/clic para evitar clic-a-traves.
    // Devuelve true si alguna capa interactiva capturo el puntero.
    bool actualizarInteraccion(const EntradaUI& entrada, float anchoPantalla,
                               float altoPantalla);
    // Variante que devuelve la entrada filtrada (sin los punteros tapados por
    // las capas de esta interfaz) para permitir multi-touch entre capas.
    EntradaUI actualizarInteraccionFiltrando(const EntradaUI& entrada,
                                             float anchoPantalla,
                                             float altoPantalla,
                                             bool* outCapturoAlgo = nullptr);

    // Aplica los placeholders `{{clave}}` del estado compartido a una copia
    // temporal o devuelve el texto resuelto de un widget.
    bool hayInteractivoSobre() const noexcept;

    // Migracion retrocompatible sin perdida desde InterfaceComponent.
    static std::unique_ptr<InterfazGrafica> desdeInterfaceComponent(
        const InterfaceComponent& web, const std::string& idCapa = "capa_web");

protected:
    void serializeComponent(std::ofstream* file) override;
    void deserializeComponent(std::ifstream* file) override;

private:
    bool activo_ = true;
    float z_ = 0.0f;
    std::vector<CapaInterfaz> capas_;
    EstadoInterfazCompartido estado_;
};

#endif  // INTERFAZ_GRAFICA_H
