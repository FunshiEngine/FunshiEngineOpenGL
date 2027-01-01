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
#include "RenderTarget.h"

#include <algorithm>

using Rendering::Backend::IRenderBackend;
using Rendering::Backend::kInvalidHandle;

RenderTarget::~RenderTarget() { destroy(); }

void RenderTarget::destroy() {
    if (target_ != kInvalidHandle) {
        backend_->destroyRenderTarget(target_);
        target_ = kInvalidHandle;
    }
    colorTex_ = kInvalidHandle;
    depthTex_ = kInvalidHandle;
    width = 0;
    height = 0;
    anchoReservado_ = 0;
    altoReservado_ = 0;
}

void RenderTarget::crear(int anchoTexturas, int altoTexturas) {
    destroy();

    target_ = backend_->createRenderTarget(anchoTexturas, altoTexturas);
    if (target_ == kInvalidHandle) {
        colorTex_ = kInvalidHandle;
        depthTex_ = kInvalidHandle;
        return;
    }
    colorTex_ = backend_->renderTargetColorTexture(target_);
    depthTex_ = backend_->renderTargetDepthTexture(target_);
    anchoReservado_ = anchoTexturas;
    altoReservado_ = altoTexturas;
}

void RenderTarget::resize(int w, int h) {
    if (w <= 0 || h <= 0) return;
    if (width == w && height == h && anchoReservado_ == w && altoReservado_ == h) return;

    crear(w, h);
    if (target_ == kInvalidHandle) return;
    width = w;
    height = h;
}

void RenderTarget::resizeReservando(int w, int h, int reservaAncho, int reservaAlto) {
    if (w <= 0 || h <= 0) return;
    if (target_ == kInvalidHandle || anchoReservado_ < w || altoReservado_ < h) {
        crear(std::max(w, reservaAncho), std::max(h, reservaAlto));
        if (target_ == kInvalidHandle) return;
    }
    width = w;
    height = h;
}

void RenderTarget::bind() {
    if (target_ == kInvalidHandle) return;
    backend_->bindRenderTarget(target_);
}

void RenderTarget::unbind() {
    backend_->bindDefaultFramebuffer();
}