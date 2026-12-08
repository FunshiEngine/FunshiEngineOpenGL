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
#ifndef BACKEND_ANDROID_WEBVIEW_H
#define BACKEND_ANDROID_WEBVIEW_H

#include <string>
#include <unordered_map>

#include "IWebUIBackend.h"

// Implementacion de IWebUIBackend para Android respaldada por el
// android.webkit.WebView del sistema (via puente JNI FunshiWebViewBridge en
// MainActivity.kt), sin empaquetar Chromium/CEF en el APK.
// Compila tambien en Desktop (modo puente simulado) para pruebas unitarias.
class BackendAndroidWebView : public IWebUIBackend {
public:
    const char* nombre() const override { return "android_webview"; }

    int ejecutarSubproceso(int argc, char** argv) override;
    bool inicializar(int argc, char** argv) override;
    void bombear() override;

    bool cargar(VistaWebUI& vista, const std::string& rutaHtml,
                int ancho, int alto, std::string& error) override;
    void redimensionar(VistaWebUI& vista, int ancho, int alto) override;
    void actualizar(VistaWebUI& vista, float deltaTime) override;
    void establecerEstado(VistaWebUI& vista,
                          const std::string& jsonEstado) override;
    std::string leerSalida(VistaWebUI& vista) override;
    std::uint64_t render(VistaWebUI& vista) override;

    void ratonMover(VistaWebUI& vista, int x, int y) override;
    void ratonBoton(VistaWebUI& vista, BotonRatonWebUI boton,
                    bool abajo) override;
    void ratonRueda(VistaWebUI& vista, float delta) override;
    void tecla(VistaWebUI& vista, int codigo, bool abajo,
               bool repetir) override;
    void foco(VistaWebUI& vista, bool activo) override;

    void descargar(VistaWebUI& vista) override;
    void apagar() override;

    // Permite registrar salidas recibidas desde JS (`FunshiUI.salida`) via JNI.
    void registrarSalidaDesdeJni(void* handleInterno, const std::string& json);

private:
    struct EstadoVista {
        std::string rutaHtml;
        std::string ultimoEstado;
        std::string salidaPendiente;
        int ancho = 0;
        int alto = 0;
    };
    bool inicializado_ = false;
    std::unordered_map<void*, EstadoVista> vistas_;
};

#endif  // BACKEND_ANDROID_WEBVIEW_H
