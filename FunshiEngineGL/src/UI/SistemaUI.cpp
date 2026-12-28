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
#include "SistemaUI.h"

#include <algorithm>
#include <cmath>

namespace {

float cuantizarValor(float valor, float vmin, float vmax, float paso) {
    if (vmax < vmin) std::swap(vmin, vmax);
    float v = std::clamp(valor, vmin, vmax);
    if (paso > 1e-6f) {
        const float pasos = std::round((v - vmin) / paso);
        v = std::clamp(vmin + pasos * paso, vmin, vmax);
    }
    return v;
}

float altoItemDesplegable(const RectUI& rect) {
    return std::max(24.0f, rect.alto);
}

RectUI rectOpcionDesplegable(const RectUI& rect, std::size_t idx) {
    const float h = altoItemDesplegable(rect);
    return RectUI{rect.x, rect.y + rect.alto + static_cast<float>(idx) * h,
                  rect.ancho, h};
}

}  // namespace

void SistemaUI::actualizar(const LienzoUI& lienzo, const EntradaUI& entrada) {
    const std::vector<WidgetUI>& widgets = lienzo.widgets();
    // El layout lo calcula quien sabe el tamano de la pantalla (la escena);
    // aqui solo se usa el que ya esta.
    const std::vector<RectUI>& rectangulos = lienzo.rectangulos();

    // El estado se indexa igual que la lista de widgets: si el lienzo cambio
    // (widgets anadidos o quitados), el vector se ajusta.
    estados_.resize(widgets.size());
    ids_.resize(widgets.size());
    for (std::size_t i = 0; i < widgets.size(); ++i) {
        ids_[i] = widgets[i].id;
        Estado& e = estados_[i];
        e.sobre = false;
        e.pulsado = false;
        e.pulsaEsteFrame = false;
        e.valorCambioEsteFrame = false;
        e.opcionSobre = -1;
        e.tieneValor = true;
        e.valor = widgets[i].valor;
        e.marcada = widgets[i].marcada;
        e.indiceSeleccionado = widgets[i].indiceSeleccionado;
        e.abierto = (widgets[i].tipo == TipoWidgetUI::Desplegable) &&
                    (widgets[i].abierto ||
                     (!widgets[i].id.empty() && widgets[i].id == idDesplegableAbierto_));
    }

    interactivoSobre_ = false;
    ratonTapado_ = false;
    idInteractivoSobre_.clear();
    punterosTapados_.clear();
    usoVectorPunteros_ = !entrada.punteros.empty();

    if (rectangulos.size() != widgets.size()) return;

    auto aplicarArrastreDeslizador = [&](std::size_t idx, float px) {
        const WidgetUI& w = widgets[idx];
        const RectUI& r = rectangulos[idx];
        const float t = (r.ancho > 1e-4f)
                            ? std::clamp((px - r.x) / r.ancho, 0.0f, 1.0f)
                            : 0.0f;
        const float vmin = std::min(w.valorMin, w.valorMax);
        const float vmax = std::max(w.valorMin, w.valorMax);
        const float nuevo = cuantizarValor(vmin + t * (vmax - vmin), vmin, vmax, w.paso);
        if (std::fabs(nuevo - estados_[idx].valor) > 1e-5f) {
            estados_[idx].valor = nuevo;
            estados_[idx].valorCambioEsteFrame = true;
        }
    };

    auto evaluarPuntero = [&](const PunteroUI& p) -> bool {
        // 1) Si hay un deslizador en arrastre activo, mantener captura mientras
        //    el boton siga pulsado para arrastrar suavemente fuera de la barra.
        if (!idArrastrando_.empty()) {
            const std::size_t idxDrag = indiceDeEstado(idArrastrando_);
            if (idxDrag != LienzoUI::kNoEncontrado &&
                widgets[idxDrag].visible && widgets[idxDrag].interactivo &&
                widgets[idxDrag].tipo == TipoWidgetUI::Deslizador && p.pulsado) {
                Estado& estado = estados_[idxDrag];
                estado.sobre = true;
                estado.pulsado = true;
                interactivoSobre_ = true;
                ratonTapado_ = true;
                if (idInteractivoSobre_.empty()) idInteractivoSobre_ = widgets[idxDrag].id;
                aplicarArrastreDeslizador(idxDrag, p.posicion.x);
                return true;
            }
            if (!p.pulsado) idArrastrando_.clear();
        }

        // 2) Si hay un desplegable abierto, su lista superpuesta tiene prioridad
        //    maxima de hit-test sobre el resto del lienzo.
        if (!idDesplegableAbierto_.empty()) {
            const std::size_t idxDrop = indiceDeEstado(idDesplegableAbierto_);
            if (idxDrop == LienzoUI::kNoEncontrado || !widgets[idxDrop].visible ||
                !widgets[idxDrop].interactivo ||
                widgets[idxDrop].tipo != TipoWidgetUI::Desplegable) {
                idDesplegableAbierto_.clear();
            } else {
                const WidgetUI& dw = widgets[idxDrop];
                const RectUI& dr = rectangulos[idxDrop];
                for (std::size_t k = 0; k < dw.opciones.size(); ++k) {
                    const RectUI rOp = rectOpcionDesplegable(dr, k);
                    if (rOp.contiene(p.posicion.x, p.posicion.y)) {
                        Estado& st = estados_[idxDrop];
                        st.sobre = true;
                        st.opcionSobre = static_cast<int>(k);
                        st.pulsado = st.pulsado || p.pulsado;
                        interactivoSobre_ = true;
                        ratonTapado_ = true;
                        if (idInteractivoSobre_.empty()) idInteractivoSobre_ = dw.id;
                        if (p.clic) {
                            st.pulsaEsteFrame = true;
                            if (st.indiceSeleccionado != static_cast<int>(k)) {
                                st.indiceSeleccionado = static_cast<int>(k);
                                st.valorCambioEsteFrame = true;
                            }
                            st.abierto = false;
                            idDesplegableAbierto_.clear();
                        }
                        return true;
                    }
                }
                // Clic fuera de la lista y fuera de la cabecera: cerrar desplegable.
                if (p.clic && !dr.contiene(p.posicion.x, p.posicion.y)) {
                    estados_[idxDrop].abierto = false;
                    idDesplegableAbierto_.clear();
                }
            }
        }

        // 3) Hit-test normal de arriba hacia abajo.
        for (std::size_t i = widgets.size(); i-- > 0;) {
            const WidgetUI& widget = widgets[i];
            if (!widget.visible) continue;
            const bool interactivo =
                widgetEsInteractivo(widget.tipo) && widget.interactivo;
            if (!interactivo && !widget.bloqueaRaton) continue;
            const RectUI& rect = rectangulos[i];
            if (!rect.contiene(p.posicion.x, p.posicion.y)) continue;
            ratonTapado_ = true;
            if (interactivo) {
                Estado& estado = estados_[i];
                estado.sobre = true;
                estado.pulsado = estado.pulsado || p.pulsado;
                estado.pulsaEsteFrame = estado.pulsaEsteFrame || p.clic;
                interactivoSobre_ = true;
                if (idInteractivoSobre_.empty()) {
                    idInteractivoSobre_ = widgets[i].id;
                }
                if (widget.tipo == TipoWidgetUI::Deslizador && (p.clic || p.pulsado)) {
                    idArrastrando_ = widget.id;
                    aplicarArrastreDeslizador(i, p.posicion.x);
                } else if (widget.tipo == TipoWidgetUI::Casilla && p.clic) {
                    estado.marcada = !estado.marcada;
                    estado.valor = estado.marcada ? 1.0f : 0.0f;
                    estado.valorCambioEsteFrame = true;
                } else if (widget.tipo == TipoWidgetUI::Desplegable && p.clic) {
                    const bool estabaAbierto = estado.abierto;
                    estado.abierto = !estabaAbierto;
                    idDesplegableAbierto_ = estado.abierto ? widget.id : std::string();
                }
            }
            return true;
        }
        return false;
    };

    if (usoVectorPunteros_) {
        punterosTapados_.resize(entrada.punteros.size(), false);
        for (std::size_t k = 0; k < entrada.punteros.size(); ++k) {
            punterosTapados_[k] = evaluarPuntero(entrada.punteros[k]);
        }
    } else {
        PunteroUI unico;
        unico.id = 0;
        unico.posicion = entrada.posicion;
        unico.pulsado = entrada.botonIzquierdo;
        unico.clic = entrada.clicIzquierdo;
        punterosTapados_.push_back(evaluarPuntero(unico));
    }
}

EntradaUI SistemaUI::filtrarNoTapados(const EntradaUI& entrada) const {
    const EntradaUI bloqueada{Vec2UI{-1e6f, -1e6f}, false, false};
    if (usoVectorPunteros_) {
        EntradaUI restante = bloqueada;
        restante.punteros.reserve(entrada.punteros.size());
        for (std::size_t k = 0; k < entrada.punteros.size(); ++k) {
            const bool tapado =
                k < punterosTapados_.size() && punterosTapados_[k];
            if (!tapado) {
                restante.punteros.push_back(entrada.punteros[k]);
            }
        }
        return restante;
    }
    return ratonTapado_ ? bloqueada : entrada;
}

std::size_t SistemaUI::indiceDeEstado(const std::string& id) const {
    if (id.empty()) return LienzoUI::kNoEncontrado;
    for (std::size_t i = 0; i < estados_.size(); ++i) {
        // El identificador se busca en el estado: el sistema guarda el
        // estado por posicion de la lista, asi que hace falta el id del
        // widget. Se resuelve con la lista que se recibio en el ultimo
        // actualizar; si no se conoce, no hay forma de saberlo.
        if (ids_[i] == id) return i;
    }
    return LienzoUI::kNoEncontrado;
}

bool SistemaUI::estaSobre(const std::string& id) const {
    const std::size_t indice = indiceDeEstado(id);
    if (indice == LienzoUI::kNoEncontrado) return false;
    return estados_[indice].sobre;
}

bool SistemaUI::sobreIndice(std::size_t indice) const {
    if (indice >= estados_.size()) return false;
    return estados_[indice].sobre;
}

bool SistemaUI::estaPulsado(const std::string& id) const {
    const std::size_t indice = indiceDeEstado(id);
    if (indice == LienzoUI::kNoEncontrado) return false;
    return estados_[indice].pulsado;
}

bool SistemaUI::pulsadoIndice(std::size_t indice) const {
    if (indice >= estados_.size()) return false;
    return estados_[indice].pulsado;
}

bool SistemaUI::fuePulsado(const std::string& id) const {
    const std::size_t indice = indiceDeEstado(id);
    if (indice == LienzoUI::kNoEncontrado) return false;
    return estados_[indice].pulsaEsteFrame;
}

void SistemaUI::limpiarClics() {
    for (Estado& estado : estados_) {
        estado.pulsaEsteFrame = false;
        estado.valorCambioEsteFrame = false;
    }
}

bool SistemaUI::valorCambio(const std::string& id) const {
    const std::size_t indice = indiceDeEstado(id);
    if (indice == LienzoUI::kNoEncontrado) return false;
    return estados_[indice].valorCambioEsteFrame;
}

float SistemaUI::valorActual(const std::string& id, float porDefecto) const {
    const std::size_t indice = indiceDeEstado(id);
    if (indice == LienzoUI::kNoEncontrado || !estados_[indice].tieneValor) return porDefecto;
    return estados_[indice].valor;
}

bool SistemaUI::marcadoActual(const std::string& id, bool porDefecto) const {
    const std::size_t indice = indiceDeEstado(id);
    if (indice == LienzoUI::kNoEncontrado || !estados_[indice].tieneValor) return porDefecto;
    return estados_[indice].marcada;
}

int SistemaUI::indiceSeleccionadoActual(const std::string& id, int porDefecto) const {
    const std::size_t indice = indiceDeEstado(id);
    if (indice == LienzoUI::kNoEncontrado || !estados_[indice].tieneValor) return porDefecto;
    return estados_[indice].indiceSeleccionado;
}

bool SistemaUI::desplegableAbierto(const std::string& id) const {
    const std::size_t indice = indiceDeEstado(id);
    if (indice == LienzoUI::kNoEncontrado) return false;
    return estados_[indice].abierto;
}

bool SistemaUI::desplegableAbiertoIndice(std::size_t indice) const {
    if (indice >= estados_.size()) return false;
    return estados_[indice].abierto;
}

int SistemaUI::opcionSobreIndice(std::size_t indice) const {
    if (indice >= estados_.size()) return -1;
    return estados_[indice].opcionSobre;
}

float SistemaUI::valorDeslizadorIndice(std::size_t indice, float respaldo) const {
    if (indice >= estados_.size() || !estados_[indice].tieneValor) return respaldo;
    return estados_[indice].valor;
}

bool SistemaUI::marcadoCasillaIndice(std::size_t indice, bool respaldo) const {
    if (indice >= estados_.size() || !estados_[indice].tieneValor) return respaldo;
    return estados_[indice].marcada;
}

int SistemaUI::seleccionDesplegableIndice(std::size_t indice, int respaldo) const {
    if (indice >= estados_.size() || !estados_[indice].tieneValor) return respaldo;
    return estados_[indice].indiceSeleccionado;
}
