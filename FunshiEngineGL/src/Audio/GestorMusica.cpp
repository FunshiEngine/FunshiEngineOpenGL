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
#include "GestorMusica.h"

#include <algorithm>

namespace {

float limitar(float valor, float minimo, float maximo) {
    if (valor < minimo) return minimo;
    if (valor > maximo) return maximo;
    return valor;
}

} // namespace

GestorMusica::GestorMusica(IMusicaBackend& backend) : backend_(backend) {}

GestorMusica::~GestorMusica() {
    // Las pistas que el reproductor abrio se cierran aqui: si no, quedan
    // abiertas en el backend.
    const int ids[] = {idActual_, idSiguiente_, fundido_.idSaliente,
                       fundido_.idEntrante};
    for (const int id : ids) {
        if (id == 0) continue;
        backend_.detenerPista(id);
        backend_.cerrarPista(id);
    }
}

// --- lista de pistas ---

void GestorMusica::establecerPistas(const std::vector<std::string>& rutas) {
    pistas_.clear();
    for (const std::string& ruta : rutas) {
        if (ruta.empty()) continue;
        pistas_.push_back(ruta);
    }
}

void GestorMusica::anadirPista(const std::string& ruta) {
    if (ruta.empty()) return;
    pistas_.push_back(ruta);
}

void GestorMusica::limpiarPistas() { pistas_.clear(); }

std::vector<std::string> GestorMusica::pistas() const { return pistas_; }

int GestorMusica::indiceDe(const std::string& ruta) const {
    for (std::size_t i = 0; i < pistas_.size(); ++i) {
        if (pistas_[i] == ruta) return static_cast<int>(i);
    }
    return -1;
}

bool GestorMusica::tienePista(const std::string& ruta) const {
    return indiceDe(ruta) >= 0;
}

void GestorMusica::establecerRepetirLista(bool repetir) {
    repetirLista_ = repetir;
}

bool GestorMusica::repetirLista() const { return repetirLista_; }

// La pista que va despues de la que suena. Si no suena nada, es la primera
// de la lista. Si lo que suena no esta en la lista, no hay siguiente (esa
// pista suena sola). Al llegar al final de la lista se vuelve a la primera
// si la lista se repite; si no, no hay siguiente.
std::string GestorMusica::rutaSiguienteDeLista() const {
    if (pistas_.empty()) return std::string();
    if (idActual_ == 0) return pistas_.front();
    if (indiceActual_ < 0) return std::string();
    const std::size_t siguiente = static_cast<std::size_t>(indiceActual_) + 1;
    if (siguiente >= pistas_.size())
        return repetirLista_ ? pistas_.front() : std::string();
    return pistas_[siguiente];
}

// --- reproduccion ---

bool GestorMusica::reproducir(const std::string& ruta, float volumen,
                               float duracionFundido, bool bucle) {
    if (ruta.empty()) return false;
    const float volumenObjetivo = limitar(volumen, 0.0f, 1.0f);

    // Si ya esta entrando la misma pista en un fundido, ajustar objetivo y bucle
    // sin reabrirla ni reiniciar la posicion.
    if (fundido_.activo && fundido_.idEntrante != 0 && rutaSiguiente_ == ruta) {
        fundido_.volumenObjetivo = volumenObjetivo;
        if (bucleSiguiente_ != bucle) {
            bucleSiguiente_ = bucle;
            fundido_.bucleEntrante = bucle;
            backend_.fijarBuclePista(fundido_.idEntrante, bucle);
        }
        return true;
    }

    // Si ya esta sonando esta misma pista sin fundido activo, ajustar volumen y
    // bucle sin reiniciar desde el principio.
    if (!fundido_.activo && idActual_ != 0 && rutaActual_ == ruta &&
        backend_.estadoPista(idActual_) == EstadoPista::Reproduciendo) {
        volumenActual_ = volumenObjetivo;
        backend_.volumenPista(idActual_, volumenActual_);
        if (bucleActual_ != bucle) {
            bucleActual_ = bucle;
            backend_.fijarBuclePista(idActual_, bucle);
        }
        return true;
    }

    const float duracion =
        duracionFundido < 0.0f ? duracionFundido_ : duracionFundido;
    return iniciarCambio(ruta, volumenObjetivo, duracion, bucle);
}

bool GestorMusica::reproducirSiguiente(float volumen, float duracionFundido) {
    const std::string siguiente = rutaSiguienteDeLista();
    if (siguiente.empty()) return false;
    const float duracion =
        duracionFundido < 0.0f ? duracionFundido_ : duracionFundido;
    return iniciarCambio(siguiente, volumen, duracion, false);
}

// Cambia de pista: abre la nueva, la pone a volumen 0 y deja que el fundido
// la suba mientras baja la que sonaba. Si no habia ninguna, el fundido solo
// sube la nueva.
bool GestorMusica::iniciarCambio(const std::string& ruta, float volumen,
                                 float duracionFundido, bool bucle) {
    if (ruta.empty()) return false;

    // Si habia un fundido en curso, la pista que estaba entrando se retira:
    // el fundido en curso se cancela y empieza otro.
    cancelarEntrada();

    const int id = backend_.abrirPista(ruta);
    if (id == 0) return false;
    backend_.fijarBuclePista(id, bucle);
    if (!backend_.reproducirPista(id, 0.0f)) {
        backend_.cerrarPista(id);
        return false;
    }

    fundido_.activo = true;
    fundido_.idSaliente = idActual_;
    fundido_.idEntrante = id;
    fundido_.duracion = (std::max)(0.0f, duracionFundido);
    fundido_.transcurrido = 0.0f;
    fundido_.progreso = 0.0f;
    fundido_.volumenSaliente = volumenActual_;
    fundido_.volumenEntrante = 0.0f;
    fundido_.volumenObjetivo = limitar(volumen, 0.0f, 1.0f);
    fundido_.indiceSaliente = indiceActual_;
    fundido_.indiceEntrante = indiceDe(ruta);
    fundido_.bucleEntrante = bucle;

    idSiguiente_ = id;
    indiceSiguiente_ = fundido_.indiceEntrante;
    bucleSiguiente_ = bucle;
    rutaSiguiente_ = ruta;

    // Sin fundido el cambio es inmediato: la pista nueva suena ya con su
    // volumen y la vieja se para.
    if (fundido_.duracion <= 0.0f) completarFundido();
    return true;
}

// Retira la pista que estaba entrando en un fundido (si la hay) y deja el
// reproductor como estaba antes de ese fundido.
void GestorMusica::cancelarEntrada() {
    if (!fundido_.activo) return;
    if (fundido_.idEntrante != 0) {
        backend_.detenerPista(fundido_.idEntrante);
        backend_.cerrarPista(fundido_.idEntrante);
    }
    fundido_ = Fundido();
    idSiguiente_ = 0;
    indiceSiguiente_ = -1;
    bucleSiguiente_ = false;
    rutaSiguiente_.clear();
}

void GestorMusica::avanzarFundido(float deltaTime) {
    fundido_.transcurrido += deltaTime;
    float t = fundido_.duracion > 0.0f ? fundido_.transcurrido / fundido_.duracion
                                      : 1.0f;
    t = limitar(t, 0.0f, 1.0f);
    fundido_.progreso = t;

    const float volumenSaliente = fundido_.volumenSaliente * (1.0f - t);
    const float volumenEntrante =
        fundido_.volumenEntrante +
        (fundido_.volumenObjetivo - fundido_.volumenEntrante) * t;
    if (fundido_.idSaliente != 0)
        backend_.volumenPista(fundido_.idSaliente, volumenSaliente);
    if (fundido_.idEntrante != 0)
        backend_.volumenPista(fundido_.idEntrante, volumenEntrante);

    if (t >= 1.0f) completarFundido();
}

// El fundido termino: la pista que salia se para y se cierra, y la que
// entra pasa a ser la actual.
void GestorMusica::completarFundido() {
    if (fundido_.idSaliente != 0) {
        backend_.detenerPista(fundido_.idSaliente);
        backend_.cerrarPista(fundido_.idSaliente);
    }
    // La pista que entra se queda con el volumen final del fundido (si no
    // hubo fundido, con el volumen pedido al reproducirla).
    if (fundido_.idEntrante != 0)
        backend_.volumenPista(fundido_.idEntrante, fundido_.volumenObjetivo);
    idActual_ = fundido_.idEntrante;
    volumenActual_ = fundido_.volumenObjetivo;
    indiceActual_ = fundido_.indiceEntrante;
    bucleActual_ = (idActual_ != 0) ? fundido_.bucleEntrante : false;
    rutaActual_ = rutaSiguiente_;
    idSiguiente_ = 0;
    indiceSiguiente_ = -1;
    bucleSiguiente_ = false;
    rutaSiguiente_.clear();
    fundido_ = Fundido();
}

void GestorMusica::detener(float duracionFundido) {
    // La pista que estaba entrando se retira: el fundido en curso se anula.
    cancelarEntrada();

    if (idActual_ == 0) return;
    if (duracionFundido > 0.0f) {
        // Fundido de salida: el volumen baja hasta cero y despues se para.
        fundido_.activo = true;
        fundido_.idSaliente = idActual_;
        fundido_.idEntrante = 0;
        fundido_.duracion = duracionFundido;
        fundido_.transcurrido = 0.0f;
        fundido_.progreso = 0.0f;
        fundido_.volumenSaliente = volumenActual_;
        fundido_.volumenEntrante = 0.0f;
        fundido_.volumenObjetivo = 0.0f;
        fundido_.indiceSaliente = indiceActual_;
        fundido_.indiceEntrante = -1;
        fundido_.bucleEntrante = false;
        return;
    }

    backend_.detenerPista(idActual_);
    backend_.cerrarPista(idActual_);
    idActual_ = 0;
    volumenActual_ = 0.0f;
    indiceActual_ = -1;
    bucleActual_ = false;
    rutaActual_.clear();
}

// --- bus ---

void GestorMusica::volumenBus(float volumen) {
    volumenBus_ = limitar(volumen, 0.0f, 1.0f);
    backend_.volumenBus(volumenBus_);
}

float GestorMusica::volumenBusActual() const { return volumenBus_; }

void GestorMusica::silenciarBus(bool silenciado) {
    busSilenciado_ = silenciado;
    backend_.silenciarBus(silenciado);
}

bool GestorMusica::busSilenciado() const { return busSilenciado_; }

void GestorMusica::duracionFundido(float segundos) {
    duracionFundido_ = (std::max)(0.0f, segundos);
}

float GestorMusica::duracionFundidoActual() const { return duracionFundido_; }

// --- avance ---

void GestorMusica::actualizar(float deltaTime) {
    if (deltaTime < 0.0f) deltaTime = 0.0f;

    if (fundido_.activo) {
        avanzarFundido(deltaTime);
        return;
    }

    if (idActual_ == 0) return;

    // La pista actual se acabo: si tiene bucle individual activo se relanza;
    // en caso contrario se pasa a la siguiente de la lista.
    if (backend_.estadoPista(idActual_) == EstadoPista::Terminada) {
        if (bucleActual_) {
            if (!backend_.reproducirPista(idActual_, volumenActual_)) {
                const std::string ruta = rutaActual_;
                const float vol = volumenActual_;
                iniciarCambio(ruta, vol, 0.0f, true);
            }
            return;
        }
        const std::string siguiente = rutaSiguienteDeLista();
        if (siguiente.empty()) {
            detener(0.0f);
        } else {
            iniciarCambio(siguiente, volumenActual_, duracionFundido_, false);
        }
        return;
    }

    if (bucleActual_) return;

    // Si a la pista actual le queda justo el fundido, se empieza el cruce
    // antes de que se acabe: asi una pista entra mientras la otra sale.
    if (duracionFundido_ <= 0.0f) return;
    const float duracion = backend_.duracionPista(idActual_);
    const float posicion = backend_.posicionPista(idActual_);
    if (duracion <= 0.0f || posicion < 0.0f) return;
    if ((duracion - posicion) > duracionFundido_) return;

    const std::string siguiente = rutaSiguienteDeLista();
    if (siguiente.empty()) return;
    iniciarCambio(siguiente, volumenActual_, duracionFundido_, false);
}

// --- estado ---

const std::string& GestorMusica::pistaActual() const { return rutaActual_; }

const std::string& GestorMusica::pistaSiguiente() const {
    return rutaSiguiente_;
}

bool GestorMusica::sonando() const {
    return idActual_ != 0 || (fundido_.activo && fundido_.idEntrante != 0);
}

bool GestorMusica::enFundido() const { return fundido_.activo; }

float GestorMusica::progresoFundido() const { return fundido_.progreso; }
