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
#ifndef RENDERTARGET_H
#define RENDERTARGET_H

#include "../Backend/IRenderBackend.h"

// Render-to-texture para las vistas previas de camara: wrapper RAII de un
// handle opaco del backend (FBO en OpenGL, pas-swapchain en Vulkan). No ve GL;
// la creacion del FBO y la carga de funciones (glfwGetProcAddress) vive en
// OpenGL3Backend, asi funciona igual en Linux y Windows sin GLAD/glew externo.
class RenderTarget {
private:
    // Backend con el que se crean y destruyen los recursos: se inyecta, no se
    // busca en un singleton.
    Rendering::Backend::IRenderBackend* backend_ = nullptr;
    Rendering::Backend::Handle target_ = Rendering::Backend::kInvalidHandle;
    Rendering::Backend::Handle colorTex_ = Rendering::Backend::kInvalidHandle;
    Rendering::Backend::Handle depthTex_ = Rendering::Backend::kInvalidHandle;
    // Tamano en uso: el rectangulo (0, 0, width, height) de las texturas.
    int width = 0;
    int height = 0;
    // Tamano de las texturas. Coincide con el tamano en uso salvo con
    // resizeReservando, que puede dejarlas mas grandes.
    int anchoReservado_ = 0;
    int altoReservado_ = 0;

    void destroy();
    void crear(int anchoTexturas, int altoTexturas);

public:
    explicit RenderTarget(Rendering::Backend::IRenderBackend& backend) noexcept
        : backend_(&backend) {}
    ~RenderTarget();

    RenderTarget(const RenderTarget&) = delete;
    RenderTarget& operator=(const RenderTarget&) = delete;

    // Deja el objetivo con texturas del tamano exacto (w, h): lo recrea si el
    // tamano en uso o el de las texturas es otro. Ignora tamanos no positivos.
    void resize(int w, int h);
    // Fija el tamano en uso (w, h) sin recrear el objetivo mientras sus
    // texturas alcancen; si no alcanzan, las recrea con
    // max(w, reservaAncho) x max(h, reservaAlto). Se dibuja en el rectangulo
    // (0, 0, w, h) y se muestra con las UV de getUvMaxU/getUvMaxV. Ignora
    // tamanos no positivos.
    void resizeReservando(int w, int h, int reservaAncho, int reservaAlto);
    void bind();
    void unbind();

    // Handle del target en el backend (para leerlo con iniciarLecturaColor).
    Rendering::Backend::Handle getTargetHandle() const { return target_; }
    Rendering::Backend::Handle getColorTexture() const { return colorTex_; }
    // Profundidad legible (kInvalidHandle si el backend no la expone).
    Rendering::Backend::Handle getDepthTexture() const { return depthTex_; }
    // Tamano en uso.
    int getWidth() const { return width; }
    int getHeight() const { return height; }
    // Tamano de las texturas (igual al tamano en uso salvo con reserva).
    int getAllocatedWidth() const { return anchoReservado_; }
    int getAllocatedHeight() const { return altoReservado_; }
    // Coordenada de textura donde termina el tamano en uso (1 sin reserva):
    // la imagen ocupa las UV [0, getUvMaxU()] x [0, getUvMaxV()].
    float getUvMaxU() const {
        return anchoReservado_ > 0 ? static_cast<float>(width) / anchoReservado_ : 1.0f;
    }
    float getUvMaxV() const {
        return altoReservado_ > 0 ? static_cast<float>(height) / altoReservado_ : 1.0f;
    }
};
#endif