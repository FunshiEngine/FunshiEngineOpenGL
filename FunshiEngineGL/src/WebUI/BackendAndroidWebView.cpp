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
#include "BackendAndroidWebView.h"

#include <cstdint>

int BackendAndroidWebView::ejecutarSubproceso(int, char**) {
    // Android WebView corre en el servicio del sistema: no relanza subprocesos.
    return -1;
}

bool BackendAndroidWebView::inicializar(int, char**) {
    inicializado_ = true;
    return true;
}

void BackendAndroidWebView::bombear() {
    // El Looper principal de Android bombea los mensajes del WebView.
}

bool BackendAndroidWebView::cargar(VistaWebUI& vista,
                                   const std::string& rutaHtml, int ancho,
                                   int alto, std::string& error) {
    if (rutaHtml.empty() || ancho <= 0 || alto <= 0) {
        error = "Parametros invalidos para vista Android WebView.";
        return false;
    }
    static std::uintptr_t contador = 1;
    void* handle = reinterpret_cast<void*>(contador++);
    EstadoVista ev;
    ev.rutaHtml = rutaHtml;
    ev.ancho = ancho;
    ev.alto = alto;
    vistas_[handle] = std::move(ev);

    vista.manejador = handle;
    vista.ruta = rutaHtml;
    vista.backend = nombre();
    vista.ancho = ancho;
    vista.alto = alto;
    vista.cargada = true;
    error.clear();
    return true;
}

void BackendAndroidWebView::redimensionar(VistaWebUI& vista, int ancho,
                                          int alto) {
    if (!vista.manejador || ancho <= 0 || alto <= 0) return;
    auto it = vistas_.find(vista.manejador);
    if (it == vistas_.end()) return;
    it->second.ancho = ancho;
    it->second.alto = alto;
    vista.ancho = ancho;
    vista.alto = alto;
}

void BackendAndroidWebView::actualizar(VistaWebUI&, float) {}

void BackendAndroidWebView::establecerEstado(VistaWebUI& vista,
                                             const std::string& jsonEstado) {
    if (!vista.manejador) return;
    auto it = vistas_.find(vista.manejador);
    if (it != vistas_.end()) it->second.ultimoEstado = jsonEstado;
}

std::string BackendAndroidWebView::leerSalida(VistaWebUI& vista) {
    if (!vista.manejador) return {};
    auto it = vistas_.find(vista.manejador);
    if (it == vistas_.end()) return {};
    std::string s = std::move(it->second.salidaPendiente);
    it->second.salidaPendiente.clear();
    return s;
}

std::uint64_t BackendAndroidWebView::render(VistaWebUI& vista) {
    // En Android, FunshiWebViewBridge renderiza el WebView como overlay nativo
    // sincronizado con el z-order; no requiere textura offscreen en GL.
    return vista.textura;
}

void BackendAndroidWebView::ratonMover(VistaWebUI&, int, int) {}
void BackendAndroidWebView::ratonBoton(VistaWebUI&, BotonRatonWebUI, bool) {}
void BackendAndroidWebView::ratonRueda(VistaWebUI&, float) {}
void BackendAndroidWebView::tecla(VistaWebUI&, int, bool, bool) {}
void BackendAndroidWebView::foco(VistaWebUI&, bool) {}

void BackendAndroidWebView::descargar(VistaWebUI& vista) {
    if (vista.manejador) {
        vistas_.erase(vista.manejador);
    }
    vista = VistaWebUI{};
}

void BackendAndroidWebView::apagar() {
    vistas_.clear();
    inicializado_ = false;
}

void BackendAndroidWebView::registrarSalidaDesdeJni(void* handleInterno,
                                                    const std::string& json) {
    auto it = vistas_.find(handleInterno);
    if (it != vistas_.end()) it->second.salidaPendiente = json;
}
