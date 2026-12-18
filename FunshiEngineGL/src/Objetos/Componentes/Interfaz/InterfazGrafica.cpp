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
#include "InterfazGrafica.h"

#include <algorithm>
#include <fstream>
#include <nlohmann/json.hpp>
#include <sstream>

#include "../../../Configuracion/EditorConfig.h"
#include "../../../UI/KotlinUI/MotorInterfazKotlin.h"

namespace {

constexpr std::size_t kMarcaInterfazGrafica = 0x49475531u;  // "IGU1"
constexpr std::uint8_t kVersionInterfazGrafica = 1;
constexpr std::size_t kCotaPayload = 8u * 1024u * 1024u;
constexpr std::size_t kCotaCapas = 256;
constexpr std::size_t kCotaWidgets = 4096;
constexpr std::size_t kCotaTexto = 65536;

void escribirStr(std::ostream& out, const std::string& s) {
    const std::size_t len = s.size();
    out.write(reinterpret_cast<const char*>(&len), sizeof(len));
    if (len > 0) out.write(s.data(), static_cast<std::streamsize>(len));
}

bool leerStr(std::istream& in, std::string& s, std::size_t cota) {
    std::size_t len = 0;
    in.read(reinterpret_cast<char*>(&len), sizeof(len));
    if (!in.good() || len > cota) return false;
    s.assign(len, '\0');
    if (len > 0) in.read(&s[0], static_cast<std::streamsize>(len));
    return in.good();
}

void escribirWidgetBin(std::ostream& out, const WidgetUI& w) {
    escribirStr(out, w.id);
    const std::uint8_t tipo = static_cast<std::uint8_t>(w.tipo);
    const std::uint8_t ancla = static_cast<std::uint8_t>(w.ancla);
    out.write(reinterpret_cast<const char*>(&tipo), sizeof(tipo));
    out.write(reinterpret_cast<const char*>(&ancla), sizeof(ancla));
    out.write(reinterpret_cast<const char*>(&w.desplazamiento.x), sizeof(float));
    out.write(reinterpret_cast<const char*>(&w.desplazamiento.y), sizeof(float));
    out.write(reinterpret_cast<const char*>(&w.tamano.x), sizeof(float));
    out.write(reinterpret_cast<const char*>(&w.tamano.y), sizeof(float));
    out.write(reinterpret_cast<const char*>(&w.color.r), sizeof(float));
    out.write(reinterpret_cast<const char*>(&w.color.g), sizeof(float));
    out.write(reinterpret_cast<const char*>(&w.color.b), sizeof(float));
    out.write(reinterpret_cast<const char*>(&w.color.a), sizeof(float));
    out.write(reinterpret_cast<const char*>(&w.colorTexto.r), sizeof(float));
    out.write(reinterpret_cast<const char*>(&w.colorTexto.g), sizeof(float));
    out.write(reinterpret_cast<const char*>(&w.colorTexto.b), sizeof(float));
    out.write(reinterpret_cast<const char*>(&w.colorTexto.a), sizeof(float));
    escribirStr(out, w.texto);
    escribirStr(out, EditorConfig::relativizarRuta(w.rutaTextura));
    out.write(reinterpret_cast<const char*>(&w.tamanoTexto), sizeof(float));
    const std::uint8_t vis = w.visible ? 1 : 0;
    const std::uint8_t align = static_cast<std::uint8_t>(w.alineacionTexto);
    const std::uint8_t wrap = w.ajustarLinea ? 1 : 0;
    out.write(reinterpret_cast<const char*>(&vis), sizeof(vis));
    out.write(reinterpret_cast<const char*>(&align), sizeof(align));
    out.write(reinterpret_cast<const char*>(&wrap), sizeof(wrap));
}

bool leerWidgetBin(std::istream& in, WidgetUI& w) {
    if (!leerStr(in, w.id, 512)) return false;
    std::uint8_t tipo = 0, ancla = 0;
    in.read(reinterpret_cast<char*>(&tipo), sizeof(tipo));
    in.read(reinterpret_cast<char*>(&ancla), sizeof(ancla));
    if (!in.good()) return false;
    w.tipo = tipo <= static_cast<std::uint8_t>(TipoWidgetUI::Boton)
                 ? static_cast<TipoWidgetUI>(tipo)
                 : TipoWidgetUI::Etiqueta;
    w.ancla = ancla < static_cast<std::uint8_t>(kTotalAnclasUI)
                  ? static_cast<AnclaUI>(ancla)
                  : AnclaUI::ArribaIzquierda;
    in.read(reinterpret_cast<char*>(&w.desplazamiento.x), sizeof(float));
    in.read(reinterpret_cast<char*>(&w.desplazamiento.y), sizeof(float));
    in.read(reinterpret_cast<char*>(&w.tamano.x), sizeof(float));
    in.read(reinterpret_cast<char*>(&w.tamano.y), sizeof(float));
    in.read(reinterpret_cast<char*>(&w.color.r), sizeof(float));
    in.read(reinterpret_cast<char*>(&w.color.g), sizeof(float));
    in.read(reinterpret_cast<char*>(&w.color.b), sizeof(float));
    in.read(reinterpret_cast<char*>(&w.color.a), sizeof(float));
    in.read(reinterpret_cast<char*>(&w.colorTexto.r), sizeof(float));
    in.read(reinterpret_cast<char*>(&w.colorTexto.g), sizeof(float));
    in.read(reinterpret_cast<char*>(&w.colorTexto.b), sizeof(float));
    in.read(reinterpret_cast<char*>(&w.colorTexto.a), sizeof(float));
    if (!leerStr(in, w.texto, kCotaTexto)) return false;
    std::string rutaTex;
    if (!leerStr(in, rutaTex, 4096)) return false;
    w.rutaTextura = EditorConfig::absolutizarRuta(rutaTex);
    in.read(reinterpret_cast<char*>(&w.tamanoTexto), sizeof(float));
    std::uint8_t vis = 1, align = 0, wrap = 0;
    in.read(reinterpret_cast<char*>(&vis), sizeof(vis));
    in.read(reinterpret_cast<char*>(&align), sizeof(align));
    in.read(reinterpret_cast<char*>(&wrap), sizeof(wrap));
    if (!in.good()) return false;
    w.visible = vis != 0;
    w.alineacionTexto = align < static_cast<std::uint8_t>(kTotalAlineacionesTextoUI)
                            ? static_cast<AlineacionTextoUI>(align)
                            : AlineacionTextoUI::Izquierda;
    w.ajustarLinea = wrap != 0;
    return true;
}

std::string valorLegibleDeJson(const std::string& rawJson) {
    try {
        const nlohmann::json j = nlohmann::json::parse(rawJson);
        if (j.is_string()) return j.get<std::string>();
        return j.dump();
    } catch (...) {
        return rawJson;
    }
}

}  // namespace

// ============================================================================
// EstadoInterfazCompartido
// ============================================================================

bool EstadoInterfazCompartido::establecer(const std::string& clave,
                                          const std::string& valorJson) {
    if (clave.empty()) return false;
    const auto it = valores_.find(clave);
    if (it != valores_.end() && it->second == valorJson) return true;
    valores_[clave] = valorJson;
    ++revision_;
    return true;
}

std::string EstadoInterfazCompartido::leer(const std::string& clave) const {
    const auto it = valores_.find(clave);
    return it != valores_.end() ? it->second : std::string();
}

bool EstadoInterfazCompartido::existe(const std::string& clave) const {
    return valores_.find(clave) != valores_.end();
}

void EstadoInterfazCompartido::limpiar() {
    if (!valores_.empty()) {
        valores_.clear();
        ++revision_;
    }
}

std::string EstadoInterfazCompartido::serializarJson() const {
    nlohmann::json obj = nlohmann::json::object();
    for (const auto& par : valores_) {
        try {
            obj[par.first] = nlohmann::json::parse(par.second);
        } catch (...) {
            obj[par.first] = par.second;
        }
    }
    return obj.dump();
}

bool EstadoInterfazCompartido::deserializarJson(const std::string& jsonObjeto) {
    try {
        const nlohmann::json j = nlohmann::json::parse(jsonObjeto);
        if (!j.is_object()) return false;
        for (auto it = j.begin(); it != j.end(); ++it) {
            valores_[it.key()] = it.value().dump();
        }
        ++revision_;
        return true;
    } catch (...) {
        return false;
    }
}

std::string EstadoInterfazCompartido::resolverPlaceholders(
    const std::string& texto) const {
    if (valores_.empty() || texto.find("{{") == std::string::npos) return texto;
    std::string salida;
    salida.reserve(texto.size());
    std::size_t pos = 0;
    while (pos < texto.size()) {
        const std::size_t inicio = texto.find("{{", pos);
        if (inicio == std::string::npos) {
            salida.append(texto, pos, std::string::npos);
            break;
        }
        salida.append(texto, pos, inicio - pos);
        const std::size_t fin = texto.find("}}", inicio + 2);
        if (fin == std::string::npos) {
            salida.append(texto, inicio, std::string::npos);
            break;
        }
        const std::string clave = texto.substr(inicio + 2, fin - (inicio + 2));
        const auto it = valores_.find(clave);
        if (it != valores_.end()) {
            salida += valorLegibleDeJson(it->second);
        } else {
            salida.append(texto, inicio, fin + 2 - inicio);
        }
        pos = fin + 2;
    }
    return salida;
}

// ============================================================================
// CapaInterfaz
// ============================================================================

CapaInterfaz::CapaInterfaz(const CapaInterfaz& otra)
    : id(otra.id),
      tipo(otra.tipo),
      activa(otra.activa),
      zLocal(otra.zLocal),
      lienzoNativo(otra.lienzoNativo),
      web(otra.web),
      kotlin(otra.kotlin) {}

CapaInterfaz& CapaInterfaz::operator=(const CapaInterfaz& otra) {
    if (this == &otra) return *this;
    if (handleKotlinRuntime != 0) {
        MotorInterfazKotlin::destruirInstancia(handleKotlinRuntime);
        handleKotlinRuntime = 0;
    }
    id = otra.id;
    tipo = otra.tipo;
    activa = otra.activa;
    zLocal = otra.zLocal;
    lienzoNativo = otra.lienzoNativo;
    sistemaNativo = SistemaUI{};
    web = otra.web;
    kotlin = otra.kotlin;
    adaptadorWebRuntime.reset();
    errorKotlinRuntime.clear();
    return *this;
}

InterfaceComponent* CapaInterfaz::sincronizarAdaptadorWeb(bool componenteActivo,
                                                          float zComponente) {
    if (tipo != TipoCapaInterfaz::Web) return nullptr;
    if (!adaptadorWebRuntime) {
        adaptadorWebRuntime = std::make_unique<InterfaceComponent>();
    }
    adaptadorWebRuntime->setRutaHtml(web.rutaHtml);
    adaptadorWebRuntime->setActivo(componenteActivo && activa);
    adaptadorWebRuntime->setAncla(web.ancla);
    adaptadorWebRuntime->setDesplazamiento(web.desplazamiento);
    adaptadorWebRuntime->setTamanoAuto(web.tamanoAuto);
    adaptadorWebRuntime->setTamano(web.tamano);
    adaptadorWebRuntime->setZ(zComponente + zLocal * 0.001f);
    return adaptadorWebRuntime.get();
}

// ============================================================================
// InterfazGrafica
// ============================================================================

InterfazGrafica::~InterfazGrafica() {
    for (CapaInterfaz& capa : capas_) {
        if (capa.handleKotlinRuntime != 0) {
            MotorInterfazKotlin::destruirInstancia(capa.handleKotlinRuntime);
            capa.handleKotlinRuntime = 0;
        }
    }
}

CapaInterfaz* InterfazGrafica::buscarCapa(const std::string& id) {
    for (CapaInterfaz& c : capas_) {
        if (c.id == id) return &c;
    }
    return nullptr;
}

const CapaInterfaz* InterfazGrafica::buscarCapa(const std::string& id) const {
    for (const CapaInterfaz& c : capas_) {
        if (c.id == id) return &c;
    }
    return nullptr;
}

CapaInterfaz& InterfazGrafica::agregarCapaNativa(const std::string& id,
                                                 float zLocal) {
    CapaInterfaz capa;
    capa.id = id.empty() ? ("capa_nativa_" + std::to_string(capas_.size() + 1))
                         : id;
    capa.tipo = TipoCapaInterfaz::Nativa;
    capa.zLocal = zLocal;
    capas_.push_back(std::move(capa));
    return capas_.back();
}

CapaInterfaz& InterfazGrafica::agregarCapaWeb(const std::string& id,
                                              const std::string& rutaHtml,
                                              float zLocal) {
    CapaInterfaz capa;
    capa.id = id.empty() ? ("capa_web_" + std::to_string(capas_.size() + 1)) : id;
    capa.tipo = TipoCapaInterfaz::Web;
    capa.zLocal = zLocal;
    capa.web.rutaHtml = rutaHtml;
    capas_.push_back(std::move(capa));
    return capas_.back();
}

CapaInterfaz& InterfazGrafica::agregarCapaKotlin(
    const std::string& id, const std::string& rutaScriptKt,
    const std::string& nombreClase, float zLocal) {
    CapaInterfaz capa;
    capa.id = id.empty() ? ("capa_kotlin_" + std::to_string(capas_.size() + 1))
                         : id;
    capa.tipo = TipoCapaInterfaz::Kotlin;
    capa.zLocal = zLocal;
    capa.kotlin.rutaScriptKt = rutaScriptKt;
    capa.kotlin.nombreClase = nombreClase;
    capas_.push_back(std::move(capa));
    return capas_.back();
}

bool InterfazGrafica::quitarCapa(const std::string& id) {
    for (std::size_t i = 0; i < capas_.size(); ++i) {
        if (capas_[i].id == id) return quitarCapaIndice(i);
    }
    return false;
}

bool InterfazGrafica::quitarCapaIndice(std::size_t indice) {
    if (indice >= capas_.size()) return false;
    if (capas_[indice].handleKotlinRuntime != 0) {
        MotorInterfazKotlin::destruirInstancia(capas_[indice].handleKotlinRuntime);
        capas_[indice].handleKotlinRuntime = 0;
    }
    capas_.erase(capas_.begin() + static_cast<std::ptrdiff_t>(indice));
    return true;
}

bool InterfazGrafica::moverCapa(std::size_t desde, std::size_t hasta) {
    if (desde >= capas_.size() || hasta >= capas_.size() || desde == hasta)
        return false;
    CapaInterfaz elem = std::move(capas_[desde]);
    capas_.erase(capas_.begin() + static_cast<std::ptrdiff_t>(desde));
    capas_.insert(capas_.begin() + static_cast<std::ptrdiff_t>(hasta),
                  std::move(elem));
    return true;
}

std::vector<CapaInterfaz*> InterfazGrafica::capasActivasOrdenadas() {
    std::vector<CapaInterfaz*> salida;
    if (!activo_) return salida;
    for (CapaInterfaz& c : capas_) {
        if (c.activa) salida.push_back(&c);
    }
    std::stable_sort(salida.begin(), salida.end(),
                     [](const CapaInterfaz* a, const CapaInterfaz* b) {
                         return a->zLocal < b->zLocal;
                     });
    return salida;
}

bool InterfazGrafica::actualizarInteraccion(const EntradaUI& entrada,
                                            float anchoPantalla,
                                            float altoPantalla) {
    bool capturado = false;
    (void)actualizarInteraccionFiltrando(entrada, anchoPantalla, altoPantalla,
                                         &capturado);
    return capturado;
}

EntradaUI InterfazGrafica::actualizarInteraccionFiltrando(
    const EntradaUI& entrada, float anchoPantalla, float altoPantalla,
    bool* outCapturoAlgo) {
    if (outCapturoAlgo) *outCapturoAlgo = false;
    if (!activo_) return entrada;
    auto ordenadas = capasActivasOrdenadas();

    // 1. Reconciliar capas Kotlin (antes de hit-test para tener layout al dia).
    for (CapaInterfaz* capa : ordenadas) {
        if (capa->tipo == TipoCapaInterfaz::Kotlin &&
            !capa->kotlin.rutaScriptKt.empty()) {
            MotorInterfazKotlin::sincronizarCapa(*capa, estado_, anchoPantalla,
                                                 altoPantalla);
        }
    }

    // 2. Despachar entrada de ADELANTE hacia ATRAS (mayor zLocal primero),
    //    filtrando por puntero para no bloquear dedos en otras capas.
    bool capturado = false;
    EntradaUI restante = entrada;
    for (auto it = ordenadas.rbegin(); it != ordenadas.rend(); ++it) {
        CapaInterfaz* capa = *it;
        if (capa->tipo != TipoCapaInterfaz::Nativa &&
            capa->tipo != TipoCapaInterfaz::Kotlin) {
            continue;
        }
        capa->lienzoNativo.layout(anchoPantalla, altoPantalla);
        capa->sistemaNativo.actualizar(capa->lienzoNativo, restante);
        if (capa->sistemaNativo.hayInteractivoSobre()) {
            capturado = true;
        }
        restante = capa->sistemaNativo.filtrarNoTapados(restante);

        // Si una capa Kotlin recibio clics en uno o mas botones, despachar cada
        // evento hacia Kotlin y re-sincronizar si cambio el estado reactivo.
        if (capa->tipo == TipoCapaInterfaz::Kotlin &&
            capa->handleKotlinRuntime != 0) {
            bool cambioEstado = false;
            for (const std::string& pulsado : capa->sistemaNativo.idsPulsados()) {
                if (MotorInterfazKotlin::despacharEvento(*capa, estado_, pulsado,
                                                         "click")) {
                    cambioEstado = true;
                }
            }
            if (cambioEstado) {
                MotorInterfazKotlin::sincronizarCapa(
                    *capa, estado_, anchoPantalla, altoPantalla);
            }
        }
    }
    if (outCapturoAlgo) *outCapturoAlgo = capturado;
    return restante;
}

bool InterfazGrafica::hayInteractivoSobre() const noexcept {
    if (!activo_) return false;
    for (const CapaInterfaz& c : capas_) {
        if (!c.activa) continue;
        if ((c.tipo == TipoCapaInterfaz::Nativa ||
             c.tipo == TipoCapaInterfaz::Kotlin) &&
            c.sistemaNativo.hayInteractivoSobre()) {
            return true;
        }
    }
    return false;
}

std::unique_ptr<InterfazGrafica> InterfazGrafica::desdeInterfaceComponent(
    const InterfaceComponent& web, const std::string& idCapa) {
    auto res = std::make_unique<InterfazGrafica>();
    res->setActiva(web.estaActiva());
    res->setZ(web.getZ());
    CapaInterfaz& capa = res->agregarCapaWeb(idCapa, web.getRutaHtml(), 0.0f);
    capa.web.ancla = web.getAncla();
    capa.web.desplazamiento = web.getDesplazamiento();
    capa.web.tamanoAuto = web.usaTamanoAuto();
    capa.web.tamano = web.getTamano();
    return res;
}

void InterfazGrafica::serializeComponent(std::ofstream* file) {
    if (!file || !file->is_open()) return;

    const std::size_t marca = kMarcaInterfazGrafica;
    file->write(reinterpret_cast<const char*>(&marca), sizeof(marca));
    const std::uint8_t ver = kVersionInterfazGrafica;
    file->write(reinterpret_cast<const char*>(&ver), sizeof(ver));

    std::ostringstream bloque(std::ios::binary);
    const std::uint8_t actByte = activo_ ? 1 : 0;
    bloque.write(reinterpret_cast<const char*>(&actByte), sizeof(actByte));
    bloque.write(reinterpret_cast<const char*>(&z_), sizeof(float));
    escribirStr(bloque, estado_.serializarJson());

    const std::size_t numCapas = capas_.size();
    bloque.write(reinterpret_cast<const char*>(&numCapas), sizeof(numCapas));
    for (const CapaInterfaz& c : capas_) {
        escribirStr(bloque, c.id);
        const std::uint8_t tipoByte = static_cast<std::uint8_t>(c.tipo);
        const std::uint8_t cAct = c.activa ? 1 : 0;
        bloque.write(reinterpret_cast<const char*>(&tipoByte), sizeof(tipoByte));
        bloque.write(reinterpret_cast<const char*>(&cAct), sizeof(cAct));
        bloque.write(reinterpret_cast<const char*>(&c.zLocal), sizeof(float));

        if (c.tipo == TipoCapaInterfaz::Nativa) {
            const std::size_t nW = c.lienzoNativo.widgets().size();
            bloque.write(reinterpret_cast<const char*>(&nW), sizeof(nW));
            for (const WidgetUI& w : c.lienzoNativo.widgets()) {
                escribirWidgetBin(bloque, w);
            }
        } else if (c.tipo == TipoCapaInterfaz::Web) {
            escribirStr(bloque, EditorConfig::relativizarRuta(c.web.rutaHtml));
            const std::uint8_t anc = static_cast<std::uint8_t>(c.web.ancla);
            const std::uint8_t autoB = c.web.tamanoAuto ? 1 : 0;
            bloque.write(reinterpret_cast<const char*>(&anc), sizeof(anc));
            bloque.write(reinterpret_cast<const char*>(&c.web.desplazamiento.x), sizeof(float));
            bloque.write(reinterpret_cast<const char*>(&c.web.desplazamiento.y), sizeof(float));
            bloque.write(reinterpret_cast<const char*>(&autoB), sizeof(autoB));
            bloque.write(reinterpret_cast<const char*>(&c.web.tamano.x), sizeof(float));
            bloque.write(reinterpret_cast<const char*>(&c.web.tamano.y), sizeof(float));
        } else if (c.tipo == TipoCapaInterfaz::Kotlin) {
            escribirStr(bloque, EditorConfig::relativizarRuta(c.kotlin.rutaScriptKt));
            escribirStr(bloque, c.kotlin.nombreClase);
            escribirStr(bloque, c.kotlin.parametrosJson);
        }
    }

    const std::string payload = bloque.str();
    const std::size_t tam = payload.size();
    file->write(reinterpret_cast<const char*>(&tam), sizeof(tam));
    if (tam > 0) file->write(payload.data(), static_cast<std::streamsize>(tam));
}

void InterfazGrafica::deserializeComponent(std::ifstream* file) {
    if (!file || !file->is_open()) return;
    std::size_t marca = 0;
    file->read(reinterpret_cast<char*>(&marca), sizeof(marca));
    if (!file->good() || marca != kMarcaInterfazGrafica) return;

    std::uint8_t ver = 0;
    file->read(reinterpret_cast<char*>(&ver), sizeof(ver));
    std::size_t tam = 0;
    file->read(reinterpret_cast<char*>(&tam), sizeof(tam));
    if (!file->good() || tam > kCotaPayload) {
        file->setstate(std::ios::failbit);
        return;
    }

    std::string buffer(tam, '\0');
    if (tam > 0) file->read(&buffer[0], static_cast<std::streamsize>(tam));
    if (!file->good()) return;

    std::istringstream in(buffer, std::ios::binary);
    std::uint8_t actByte = 1;
    in.read(reinterpret_cast<char*>(&actByte), sizeof(actByte));
    activo_ = actByte != 0;
    in.read(reinterpret_cast<char*>(&z_), sizeof(float));

    std::string estadoJson;
    if (!leerStr(in, estadoJson, kCotaPayload)) return;
    estado_.limpiar();
    if (!estadoJson.empty()) estado_.deserializarJson(estadoJson);

    std::size_t numCapas = 0;
    in.read(reinterpret_cast<char*>(&numCapas), sizeof(numCapas));
    if (!in.good() || numCapas > kCotaCapas) return;

    std::vector<CapaInterfaz> cargadas;
    cargadas.reserve(numCapas);
    for (std::size_t i = 0; i < numCapas; ++i) {
        CapaInterfaz c;
        if (!leerStr(in, c.id, 512)) break;
        std::uint8_t tipoByte = 0, cAct = 1;
        in.read(reinterpret_cast<char*>(&tipoByte), sizeof(tipoByte));
        in.read(reinterpret_cast<char*>(&cAct), sizeof(cAct));
        in.read(reinterpret_cast<char*>(&c.zLocal), sizeof(float));
        if (!in.good()) break;
        c.tipo = tipoByte <= static_cast<std::uint8_t>(TipoCapaInterfaz::Kotlin)
                     ? static_cast<TipoCapaInterfaz>(tipoByte)
                     : TipoCapaInterfaz::Nativa;
        c.activa = cAct != 0;

        if (c.tipo == TipoCapaInterfaz::Nativa) {
            std::size_t nW = 0;
            in.read(reinterpret_cast<char*>(&nW), sizeof(nW));
            if (!in.good() || nW > kCotaWidgets) break;
            for (std::size_t wi = 0; wi < nW; ++wi) {
                WidgetUI w;
                if (!leerWidgetBin(in, w)) break;
                c.lienzoNativo.agregar(std::move(w));
            }
        } else if (c.tipo == TipoCapaInterfaz::Web) {
            std::string rutaHtml;
            if (!leerStr(in, rutaHtml, 4096)) break;
            c.web.rutaHtml = EditorConfig::absolutizarRuta(rutaHtml);
            std::uint8_t anc = 4, autoB = 1;
            in.read(reinterpret_cast<char*>(&anc), sizeof(anc));
            in.read(reinterpret_cast<char*>(&c.web.desplazamiento.x), sizeof(float));
            in.read(reinterpret_cast<char*>(&c.web.desplazamiento.y), sizeof(float));
            in.read(reinterpret_cast<char*>(&autoB), sizeof(autoB));
            in.read(reinterpret_cast<char*>(&c.web.tamano.x), sizeof(float));
            in.read(reinterpret_cast<char*>(&c.web.tamano.y), sizeof(float));
            if (!in.good()) break;
            c.web.ancla = anc <= static_cast<std::uint8_t>(AnclaInterfaz::AbajoDerecha)
                              ? static_cast<AnclaInterfaz>(anc)
                              : AnclaInterfaz::Centro;
            c.web.tamanoAuto = autoB != 0;
        } else if (c.tipo == TipoCapaInterfaz::Kotlin) {
            std::string rutaKt;
            if (!leerStr(in, rutaKt, 4096)) break;
            c.kotlin.rutaScriptKt = EditorConfig::absolutizarRuta(rutaKt);
            if (!leerStr(in, c.kotlin.nombreClase, 512)) break;
            if (!leerStr(in, c.kotlin.parametrosJson, kCotaTexto)) break;
        }
        cargadas.push_back(std::move(c));
    }

    for (CapaInterfaz& vieja : capas_) {
        if (vieja.handleKotlinRuntime != 0) {
            MotorInterfazKotlin::destruirInstancia(vieja.handleKotlinRuntime);
            vieja.handleKotlinRuntime = 0;
        }
    }
    capas_ = std::move(cargadas);
}
