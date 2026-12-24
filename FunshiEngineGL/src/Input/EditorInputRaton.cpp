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
#include "EditorInputDetalle.h"
#include "../Scenes/Editor/ModoViewport.h"
#include "../Scenes/Editor/Zoom2D.h"

void EditorInput::onMouseButton(GLFWwindow* window, int button, int action,
                                int mods) {
    if (modoJuegoActivo() && scene) {
        if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS && (mods & GLFW_MOD_CONTROL) &&
            !cursorLiberadoDelJuego_) {
            cursorLiberadoDelJuego_ = true;
            aplicarModoCursor(window);
            return;
        }
        if (cursorLiberadoDelJuego_) {
            // El mouse es del editor: los clics no llegan al juego. Uno fuera
            // de los botones del editor le devuelve el cursor al juego.
            if (action == GLFW_PRESS && !capturaMouse()) {
                cursorLiberadoDelJuego_ = false;
                aplicarModoCursor(window);
            }
            return;
        }
    }
    if (scene) {
        // Si el cursor visible esta sobre un boton del HUD nativo al pulsar,
        // el clic pertenece a la interfaz; un release siempre se reenvia para
        // no dejar botones pegados.
        const bool cursorVisible =
            !window ||
            glfwGetInputMode(window, GLFW_CURSOR) != GLFW_CURSOR_DISABLED;
        const bool sobreInterfaz =
            action == GLFW_PRESS && cursorVisible &&
            scene->ratonSobreInterfazNativa();
        if (!sobreInterfaz) scene->registrarBotonMouseScript(button, action);
    }
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (modoJuegoActivo() || !enEspacioEscena() || !scene ||
            !ModoViewportUtil::esPan(scene->getModoViewport())) {
            panIzquierdoActivo_ = false;
            arrastreIzquierdoAcumulado_ = 0.0f;
            return;
        }
        if (action == GLFW_PRESS) {
            const bool editorActivo = scene->isEditorActivo();
            const bool sobreSceneView = scene->ratonSobreSceneView();
            const bool puedePan =
                dentroDelEditor() &&
                (!editorActivo || sobreSceneView || !capturaMouse()) &&
                !scene->viewportPanBloqueado();
            if (puedePan) {
                panIzquierdoActivo_ = true;
                arrastreIzquierdoAcumulado_ = 0.0f;
                panIzquierdoConShift_ = mapaAtajos_.coincideModificadoresGlfw(
                    AccionEditor::SeleccionMultipleAlternar, mods);
                if (window) glfwGetCursorPos(window, &lastMousePosX, &lastMousePosY);
                firstTimeMouseX = false;
                firstTimeMouseY = false;
            }
        } else if (action == GLFW_RELEASE) {
            if (panIzquierdoActivo_) {
                const bool fueClicSinArrastre =
                    !ModoViewportUtil::superoUmbralArrastre(arrastreIzquierdoAcumulado_);
                const bool conShift = panIzquierdoConShift_;
                panIzquierdoActivo_ = false;
                arrastreIzquierdoAcumulado_ = 0.0f;
                if (fueClicSinArrastre && window) {
                    double mx = 0.0, my = 0.0;
                    glfwGetCursorPos(window, &mx, &my);
                    scene->solicitarSeleccionClic(
                        static_cast<float>(mx), static_cast<float>(my), conShift);
                }
            }
        }
        return;
    }
    if (button != GLFW_MOUSE_BUTTON_RIGHT) return;
    if (modoJuegoActivo()) {
        mouseDerechoParaNavegar = false;
        clicDerechoEnViewport_ = false;
        arrastreDerechoAcumulado_ = 0.0f;
        orbitando = false;
        aplicarModoCursor(window);
        return;
    }
    if (action == GLFW_PRESS) {
        const bool gizmoCapturing = scene && scene->isGizmoCapturingInput();
        const bool editorActivo = scene && scene->isEditorActivo();
        const bool cursorYaCapturado =
            glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED;
        const bool sobreSceneView = scene && scene->ratonSobreSceneView();
        const bool puedeUsarEscena =
            (!editorActivo || !capturaMouse() || sobreSceneView) && !gizmoCapturing;

        // En 2D la camara esta fija mirando el plano: la orbita (que rota la
        // camara) no aplica, asi que el clic derecho no la inicia.
        const bool es2D =
            scene && scene->getDimensionProyecto() == DimensionProyecto::DosD;
        if (!editorActivo && cursorOcultoPorC && cursorYaCapturado &&
            puedeUsarEscena && !es2D) {
            clicDerechoEnViewport_ = false;
            // Con la GUI oculta y el cursor capturado por C, el clic derecho
            // inicia orbita alrededor del punto al que mira la camara.
            if (CameraComponent* camara = scene ? scene->getViewportCamera() : nullptr) {
                camara->refreshFromTransform();
                const float* pos = camara->getPosition();
                const float* dir = camara->getDirection();
                // origen = pos + dir * radio. La camara queda sobre la
                // circunferencia y el origen sobre la recta en direccion y
                // sentido a donde mira la camara.
                float radio = 10.0f;
                origenOrbita[0] = pos[0] + dir[0] * radio;
                origenOrbita[1] = pos[1] + dir[1] * radio;
                origenOrbita[2] = pos[2] + dir[2] * radio;
                // Calcular radio horizontal real (distancia XZ camara <-> origen).
                float dx = pos[0] - origenOrbita[0];
                float dz = pos[2] - origenOrbita[2];
                radioOrbita = std::sqrt(dx * dx + dz * dz);
                orbitando = true;
            }
        } else if (puedeUsarEscena && dentroDelEditor()) {
            // Si el cursor estaba visible, el clic derecho lo captura mientras
            // se navega, sin iniciar orbita. Se guarda la posicion antes de
            // ocultar el cursor por si se suelta sin arrastrar (menu del viewport).
            mouseDerechoParaNavegar = true;
            clicDerechoEnViewport_ = !cursorYaCapturado;
            arrastreDerechoAcumulado_ = 0.0f;
            if (window && clicDerechoEnViewport_) {
                glfwGetCursorPos(window, &clicDerechoX_, &clicDerechoY_);
            }
        }
    } else {
        // Umbral en pixeles para distinguir un clic contextual de un arrastre
        // de navegacion con el raton.
        constexpr float kUmbralArrastreMenu = 6.0f;
        const bool abrirMenuViewport =
            clicDerechoEnViewport_ &&
            arrastreDerechoAcumulado_ <= kUmbralArrastreMenu &&
            dentroDelEditor() && !modoJuegoActivo() && !orbitando;
        clicDerechoEnViewport_ = false;
        arrastreDerechoAcumulado_ = 0.0f;
        mouseDerechoParaNavegar = false;
        orbitando = false;
        aplicarModoCursor(window);
        if (abrirMenuViewport && scene) {
            scene->solicitarMenuContextualViewport(
                static_cast<float>(clicDerechoX_),
                static_cast<float>(clicDerechoY_));
        }
        return;
    }
    aplicarModoCursor(window);
}

void EditorInput::onMouse(GLFWwindow* window, double xpos, double ypos) {
    if (modoJuegoActivo() ||
        (window &&
         glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED)) {
        // El HUD nativo se queda el raton cuando el puntero esta encima de un
        // boton: si el movimiento siguiera llegando al script, la camara
        // giraria mientras el jugador pulsa. Con el cursor capturado no hay
        // puntero visible, asi que el HUD no captura nada.
        const bool cursorVisible =
            window && glfwGetInputMode(window, GLFW_CURSOR) !=
                          GLFW_CURSOR_DISABLED;
        const bool sobreInterfaz =
            cursorVisible && scene && scene->ratonSobreInterfazNativa();
        if (!sobreInterfaz && scene && !cursorLiberadoDelJuego_) scene->registrarMouseScript(xpos, ypos);
    }
    if (modoJuegoActivo()) {
        firstTimeMouseX = true;
        firstTimeMouseY = true;
        return;
    }
    float dx;
    float dy;
    if (firstTimeMouseX) {
        dx = 0;
        dy = 0;
        lastMousePosX = xpos;
        firstTimeMouseX = false;
    }
    if (firstTimeMouseY) {
        dx = 0;
        dy = 0;
        lastMousePosY = ypos;
        firstTimeMouseY = false;
    }

    dx = static_cast<float>(xpos - lastMousePosX);
    dy = static_cast<float>(ypos - lastMousePosY);

    lastMousePosX = xpos;
    lastMousePosY = ypos;

    if (mouseDerechoParaNavegar && clicDerechoEnViewport_) {
        arrastreDerechoAcumulado_ += std::fabs(dx) + std::fabs(dy);
    }

    // Pan con boton izquierdo en ModoViewport::Pan (se cancela si se cambia de
    // modo, se sale del espacio Escena o se bloquea por gizmo/pincel/canvas).
    if (panIzquierdoActivo_) {
        if (!enEspacioEscena() || !scene ||
            !ModoViewportUtil::esPan(scene->getModoViewport()) ||
            scene->viewportPanBloqueado() ||
            (window && glfwGetWindowAttrib(window, GLFW_FOCUSED) == GLFW_FALSE)) {
            panIzquierdoActivo_ = false;
            arrastreIzquierdoAcumulado_ = 0.0f;
        } else {
            arrastreIzquierdoAcumulado_ += std::fabs(dx) + std::fabs(dy);
            if (CameraComponent* camara = scene->getViewportCamera()) {
                const bool ortografica =
                    camara->getProjection() == CameraComponent::Projection::Orthographic;
                float der = 0.0f;
                float arr = 0.0f;
                ModoViewportUtil::desplazamientoMundo(
                    dx, dy, ortografica, camara->getOrthoSize(),
                    scene->altoViewportActivo(),
                    scene->getSensibilidadMovimientoCamara(), der, arr);
                camara->desplazarPlanoVista(der, arr);
            }
            return;
        }
    }

    const bool gizmoCapturing = scene && scene->isGizmoCapturingInput();
    const bool editorActivo = scene && scene->isEditorActivo();
    // El mouse solo rota la camara cuando el cursor esta capturado o mientras
    // se sostiene clic derecho. Con la GUI oculta, C captura el cursor para
    // mirada libre; el clic derecho en ese estado activa orbita. Si el cursor
    // estaba visible, el clic derecho solo permite mirar mientras se sostiene.
    const bool navegandoLibre =
        !editorActivo && cursorOcultoPorC &&
        (!editorActivo || !capturaMouse()) && !gizmoCapturing &&
        !orbitando;
    const bool navegandoConDerecho =
        mouseDerechoParaNavegar && !gizmoCapturing && !orbitando;
    // En 2D la camara mira el plano y no rota: ni orbita ni yaw/pitch, para que
    // los sprites queden siempre de frente. El desplazamiento (WASD) sigue vivo.
    const bool es2D =
        scene && scene->getDimensionProyecto() == DimensionProyecto::DosD;

    if (orbitando && !gizmoCapturing && !es2D) {
        if (CameraComponent* camara = scene ? scene->getViewportCamera() : nullptr) {
            const float sensibilidad =
                scene ? scene->getSensibilidadCamara() : 1.0f;
            camara->orbitAround(origenOrbita, radioOrbita,
                                dx * sensibilidad, dy * sensibilidad);
        }
    } else if ((navegandoLibre || navegandoConDerecho) && !es2D) {
        if (CameraComponent* camara = scene ? scene->getViewportCamera() : nullptr) {
            const float sensibilidad =
                scene ? scene->getSensibilidadCamara() : 1.0f;
            camara->updateYaw(dx * sensibilidad, dy * sensibilidad);
        }
    }
}

void EditorInput::onScroll(GLFWwindow* window, double xoffset, double yoffset) {
    (void)window;
    (void)xoffset;
    if (modoJuegoActivo() || !enEspacioEscena()) return;
    // Proyecto 2D: la rueda hace zoom ortografico (ver mas cerca/lejos) cuando
    // el cursor esta sobre el viewport o los paneles del editor estan ocultos.
    // En 2D no hay orbita, asi que esta es la unica accion de la rueda.
    if (scene && scene->getDimensionProyecto() == DimensionProyecto::DosD &&
        !orbitando &&
        (scene->ratonSobreSceneView() || !scene->isEditorGUIVisible())) {
        if (CameraComponent* camara = scene->getViewportCamera()) {
            camara->setOrthoSize(
                Zoom2D::aplicar(camara->getOrthoSize(),
                                static_cast<float>(yoffset)));
        }
        return;
    }
    // Ajustar radio de orbita con la rueda del mouse solo durante orbita.
    // Invertido: rueda arriba (yoffset>0) = decrementa, abajo = incrementa.
    if (!orbitando) return;
    const float factor = 1.01f;  // ~1% por notch
    float radioAnterior = radioOrbita;
    if (yoffset > 0) {
        radioOrbita /= factor;
        if (radioOrbita < CameraComponent::radioMin) radioOrbita = CameraComponent::radioMin;
    } else if (yoffset < 0) {
        radioOrbita *= factor;
        if (radioOrbita > CameraComponent::radioMax) radioOrbita = CameraComponent::radioMax;
    }
    // Desplazar la camara suavemente sobre la recta del radio por el delta.
    // La nueva posicion = origen - horizDir * radioOrbita.
    // Delta = radioOrbita - radioAnterior. Si radio disminuye (rueda arriba),
    // delta < 0 -> camara se acerca al origen (avanza sobre -horizDir).
    // Si radio aumenta (rueda abajo), delta > 0 -> camara se aleja (retrocede).
    if (CameraComponent* camara = scene ? scene->getViewportCamera() : nullptr) {
        camara->refreshFromTransform();
        const float* origen = origenOrbita;
        const float radX = camara->getYawX() * (3.14159265358979f / 180.f);
        float horizDir[3] = { std::sin(radX), 0.f, -std::cos(radX) };
        float deltaRadio = radioOrbita - radioAnterior;
        const float* pos = camara->getPosition();
        // Mover posicion a lo largo de la recta del radio (suave, tiempo real).
        // origen - horizDir * (radioAnterior + deltaRadio) = pos - horizDir * deltaRadio.
        float nuevaPos[3] = {
            pos[0] - horizDir[0] * deltaRadio,
            pos[1],
            pos[2] - horizDir[2] * deltaRadio
        };
        camara->setPosition(nuevaPos);
        camara->escribirATransform();
    }
}

// El input no dibuja: entrega el estado de la orbita y la GUI lo presenta.
EstadoOrbita EditorInput::estadoOrbita() const {
    EstadoOrbita estado;
    estado.activa = orbitando;
    estado.radio = radioOrbita;
    estado.radioMinimo = CameraComponent::radioMin;
    estado.radioMaximo = CameraComponent::radioMax;
    return estado;
}
