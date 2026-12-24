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
#include "../Comandos/ComandoAgrupado.h"
#include "../GUI/SceneGUI/SeleccionArbol.h"
#include "../Localizacion/Localizacion.h"
#include "../Scenes/Editor/HerramientaTilemap.h"

using Localizacion::Texto;

void EditorInput::onKey(GLFWwindow* window, int key, int scancode, int action,
                        int mods) {
    (void)scancode;
    (void)mods;
    if (scene) scene->registrarTeclaScript(key, action);
    if (modoSoloJuego_) return;

    if (mapaAtajos_.coincide(AccionEditor::VolverMenuODetener, key, mods) &&
        action == GLFW_PRESS) {
        // Volver al menu de inicio desde el editor: la maquina de estados es
        // la fuente de verdad; main refleja su decision en la fachada MenuGUI.
        if (capturaTeclado()) {
            // Un InputText de ImGui esta activo: Escape revierte el texto en
            // edicion y no corta la edicion de datos del editor.
            trazarTeclaDescartada("Escape",
                                  std::string("la interfaz tiene el teclado (") +
                                      motivoCaptura() + ")");
        } else if (dentroDelEditor()) {
            const bool estabaSimulando = orquestador && orquestador->enSimulacion();
            if (orquestador) orquestador->manejarTeclaEscape();
            if (estabaSimulando && (!orquestador || !orquestador->enSimulacion())) {
                limpiarNavegacionTransitoria();
            }
        } else {
            trazarTeclaDescartada("Escape",
                                  "la aplicacion no esta en edicion");
        }
        aplicarModoCursor(window);
        return;
    }

    if (mapaAtajos_.coincide(AccionEditor::AlternarCursorLibre, key, mods) &&
        action == GLFW_PRESS && dentroDelEditor() &&
        scene && !scene->isEditorActivo() && !modoJuegoActivo() &&
        !capturaTeclado()) {
        cursorOcultoPorC = !cursorOcultoPorC;
        mouseDerechoParaNavegar = false;
        orbitando = false;
        limpiarMovimientoCamara();
        aplicarModoCursor(window);
        return;
    }

    // Ctrl+S: guardado en caliente del proyecto (misma rutina que el guardado
    // al salir, inyectada por main). Se intercepta ANTES de la maquina de
    // movimiento para que el "S" con Ctrl no mueva la camara hacia atras.
    // Guarda SIEMPRE, tambien con un InputText enfocado: el atajo no le quita
    // nada al campo, y con el guard anterior (el mismo que Escape) renombrar un
    // objeto y guardar sin salir del campo perdia el nombre en silencio. La
    // decision vive en AtajosEditor.h, con su test.
    if (mapaAtajos_.coincide(AccionEditor::GuardarProyecto, key, mods) &&
        action == GLFW_PRESS) {
        if (accionGuardar &&
            (!orquestador || !orquestador->enModoJuego()) &&
            AtajosEditor::debeGuardar(capturaTeclado()))
            accionGuardar();
        return;
    }

    // Ctrl+Z: deshacer (undo). Se avisa en la barra de estado que cambio tomo
    // el estado (mismo aviso momentaneo que Ctrl+S), o que no hay nada que
    // deshacer, para que el atajo nunca sea silencioso. Con un campo de texto
    // enfocado el editor cede la tecla: ahi Ctrl+Z es el deshacer del campo.
    if (mapaAtajos_.coincide(AccionEditor::Deshacer, key, mods) &&
        action == GLFW_PRESS) {
        if (!AtajosEditor::cedeAlCampoDeTexto(capturaTeclado())) deshacer();
        return;
    }

    // Ctrl+Y: rehacer (redo). Es el UNICO atajo de redo: la "Y" con Ctrl deja de
    // ser el atajo de escala del gizmo (3/U) y no se solapa con ningun otro.
    // La "Y" suelta la tomo la guia de eje (X/Y/Z), que necesita las tres
    // letras libres para dibujar la recta del eje pulsado. Como Ctrl+Z, cede la
    // tecla al campo de texto (que tiene su propio rehacer).
    if (mapaAtajos_.coincide(AccionEditor::Rehacer, key, mods) &&
        action == GLFW_PRESS) {
        if (!AtajosEditor::cedeAlCampoDeTexto(capturaTeclado())) rehacer();
        return;
    }

    // Ctrl+D (configurable) o Supr sin modificadores: borrado rapido del
    // seleccionado (o grupo seleccionado en un solo ComandoAgrupado).
    const bool esSuprSecundario = (key == GLFW_KEY_DELETE && mods == 0);
    if ((mapaAtajos_.coincide(AccionEditor::EliminarSeleccion, key, mods) ||
         esSuprSecundario) &&
        action == GLFW_PRESS) {
        if (enEspacioEscena() && !AtajosEditor::cedeAlCampoDeTexto(capturaTeclado()))
            eliminarSeleccion();
        return;
    }

    // Alt+Up (configurable): sube la seleccion al objeto visible anterior en
    // la jerarquia (admite repeticion al mantener pulsado).
    if (mapaAtajos_.coincide(AccionEditor::SeleccionarAnterior, key, mods) &&
        (action == GLFW_PRESS || action == GLFW_REPEAT)) {
        if (enEspacioEscena() && !AtajosEditor::cedeAlCampoDeTexto(capturaTeclado()))
            seleccionarAnterior();
        return;
    }

    // Ctrl+A (configurable): selecciona todos los objetos visibles no raiz.
    if (mapaAtajos_.coincide(AccionEditor::SeleccionarTodo, key, mods) &&
        action == GLFW_PRESS) {
        if (enEspacioEscena() && !AtajosEditor::cedeAlCampoDeTexto(capturaTeclado()))
            seleccionarTodo();
        return;
    }

    // F5/F6/F7: teclas de funcion de la simulacion (Depuracion/Pausa/Stop). La regla
    // por estado vive en el orquestador (funcion de marco de la arquitectura,
    // igual que Escape) y los controles del menu usan las mismas transiciones.
    // Aca solo se reenvia el evento: el reflejo de la decision sobre
    // GameScene::start y la pausa lo hace
    // main en el bucle, para que ninguna puerta escriba ese estado por su cuenta.
    // F5 y F7 salen/entran de nav libre, por eso se recalcula tambien el modo
    // del cursor.
    if (action == GLFW_PRESS &&
        (mapaAtajos_.coincide(AccionEditor::SimulacionIniciar, key, mods) ||
         mapaAtajos_.coincide(AccionEditor::SimulacionPausar, key, mods) ||
         mapaAtajos_.coincide(AccionEditor::SimulacionDetener, key, mods))) {
        if (orquestador) {
            const auto tecla = mapaAtajos_.coincide(AccionEditor::SimulacionIniciar, key, mods)
                                   ? OrquestadorEstadoGUI::TeclaSimulacion::Depuracion
                                   : mapaAtajos_.coincide(AccionEditor::SimulacionPausar, key, mods)
                                         ? OrquestadorEstadoGUI::TeclaSimulacion::Pausa
                                         : OrquestadorEstadoGUI::TeclaSimulacion::Stop;
            const bool estabaSimulando = orquestador->enSimulacion();
            orquestador->manejarTeclaSimulacion(tecla);
            if (estabaSimulando && !orquestador->enSimulacion()) {
                limpiarNavegacionTransitoria();
            }
            aplicarModoCursor(window);
        }
        return;
    }

    // X/Y/Z: guia de eje sobre el objeto seleccionado. Dibujan la recta del
    // eje pulsado pasando por el objeto (las otras dos coordenadas quedan
    // fijadas a las suyas) para marcar sobre que eje se puede mover, y la guia
    // se apaga con el gizmo mientras esta activa. Como las teclas son de un
    // caracter ("Y" suelta, "Z" suelta), se exigen las mismas guardas que E y
    // los atajos del gizmo: dentro del editor (tambien durante el play), sin
    // editor oculto y con el teclado libre de ImGui. Ctrl queda excluido
    // (Ctrl+Y = rehacer, Ctrl+Z = deshacer) y el estado vive en
    // EditorController, que lo comparte con el gizmo y el renderer.
    if (action == GLFW_PRESS && !capturaTeclado()) {
        int eje = -1;
        if (mapaAtajos_.coincide(AccionEditor::GuiaEjeX, key, mods)) eje = 0;
        else if (mapaAtajos_.coincide(AccionEditor::GuiaEjeY, key, mods)) eje = 1;
        else if (mapaAtajos_.coincide(AccionEditor::GuiaEjeZ, key, mods)) eje = 2;
        if (eje >= 0) {
            if (dentroDelEditor() && scene &&
                (!orquestador || !orquestador->enModoJuego()) &&
                scene->isEditorActivo() &&
                !orbitando) {
                scene->alternarGuiaEje(eje);
                // Aviso momentaneo en la barra de estado (mismo mecanismo que el
                // guardado y el undo): la guia se ve como una recta que cruza la
                // escena, asi que sin este texto no queda claro si quedo prendida
                // ni sobre que eje se puede mover el objeto.
                static const char* kNombresEje[3] = {"X", "Y", "Z"};
                const bool prendida = scene->hayGuiaEje();
                scene->mostrarMensaje(Localizacion::formato(
                    prendida ? Texto::GuiaEjeActiva : Texto::GuiaEjeApagada, kNombresEje[eje]));
            }
            return;
        }
    }

    // Maquina de estado de movimiento: las teclas NO mueven la camara aca;
    // solo registran si estan apretadas/sueltas y aplicarMovimiento() las
    // combina por frame. GLFW_REPEAT no cambia el estado.
    if (action == GLFW_PRESS) {
        if (mapaAtajos_.coincideTecla(AccionEditor::CamaraAdelante, key)) teclaAdelante = true;
        if (mapaAtajos_.coincideTecla(AccionEditor::CamaraAtras, key)) teclaAtras = true;
        if (mapaAtajos_.coincideTecla(AccionEditor::CamaraIzquierda, key)) teclaIzquierda = true;
        if (mapaAtajos_.coincideTecla(AccionEditor::CamaraDerecha, key)) teclaDerecha = true;
        if (mapaAtajos_.coincideTecla(AccionEditor::CamaraSubir, key)) teclaArriba = true;
        if (mapaAtajos_.coincideTecla(AccionEditor::CamaraBajar, key)) teclaAbajo = true;
        // Ajustar radio de orbita con Adelante/Atras durante orbita (editor oculto + clic derecho).
        const bool esOrbitaAcercar = mapaAtajos_.coincideTecla(AccionEditor::CamaraAdelante, key);
        const bool esOrbitaAlejar = mapaAtajos_.coincideTecla(AccionEditor::CamaraAtras, key);
        if (!modoJuegoActivo() && orbitando && (esOrbitaAcercar || esOrbitaAlejar)) {
            const float factor = 1.01f;  // ~1% por pulsacion
            float radioAnterior = radioOrbita;
            if (esOrbitaAcercar) { // disminuir radio (acercarse)
                radioOrbita /= factor;
                if (radioOrbita < CameraComponent::radioMin) radioOrbita = CameraComponent::radioMin;
            } else if (esOrbitaAlejar) { // aumentar radio (alejarse)
                radioOrbita *= factor;
                if (radioOrbita > CameraComponent::radioMax) radioOrbita = CameraComponent::radioMax;
            }
            // Desplazar camara sobre la recta del radio (mismo logico que onScroll).
            if (CameraComponent* camara = scene ? scene->getViewportCamera() : nullptr) {
                camara->refreshFromTransform();
                const float* origen = origenOrbita;
                const float radX = camara->getYawX() * (3.14159265358979f / 180.f);
                float horizDir[3] = { std::sin(radX), 0.f, -std::cos(radX) };
                float deltaRadio = radioOrbita - radioAnterior;
                const float* pos = camara->getPosition();
                float nuevaPos[3] = {
                    pos[0] - horizDir[0] * deltaRadio,
                    pos[1],
                    pos[2] - horizDir[2] * deltaRadio
                };
                camara->setPosition(nuevaPos);
                camara->escribirATransform();
            }
            return;
        }
    } else if (action == GLFW_REPEAT) {
        // Auto-repeat: ajustar radio de orbita manteniendo Adelante/Atras (solo durante orbita).
        const bool esOrbitaAcercar = mapaAtajos_.coincideTecla(AccionEditor::CamaraAdelante, key);
        const bool esOrbitaAlejar = mapaAtajos_.coincideTecla(AccionEditor::CamaraAtras, key);
        if (!modoJuegoActivo() && orbitando && (esOrbitaAcercar || esOrbitaAlejar)) {
            const float factor = 1.01f;  // ~1% por repeticion
            float radioAnterior = radioOrbita;
            if (esOrbitaAcercar) {
                radioOrbita /= factor;
                if (radioOrbita < CameraComponent::radioMin) radioOrbita = CameraComponent::radioMin;
            } else if (esOrbitaAlejar) {
                radioOrbita *= factor;
                if (radioOrbita > CameraComponent::radioMax) radioOrbita = CameraComponent::radioMax;
            }
            // Desplazar camara sobre la recta del radio (mismo logico que onScroll).
            if (CameraComponent* camara = scene ? scene->getViewportCamera() : nullptr) {
                camara->refreshFromTransform();
                const float* origen = origenOrbita;
                const float radX = camara->getYawX() * (3.14159265358979f / 180.f);
                float horizDir[3] = { std::sin(radX), 0.f, -std::cos(radX) };
                float deltaRadio = radioOrbita - radioAnterior;
                const float* pos = camara->getPosition();
                float nuevaPos[3] = {
                    pos[0] - horizDir[0] * deltaRadio,
                    pos[1],
                    pos[2] - horizDir[2] * deltaRadio
                };
                camara->setPosition(nuevaPos);
                camara->escribirATransform();
            }
            return;
        }
    } else if (action == GLFW_RELEASE) {
        if (mapaAtajos_.coincideTecla(AccionEditor::CamaraAdelante, key)) teclaAdelante = false;
        if (mapaAtajos_.coincideTecla(AccionEditor::CamaraAtras, key)) teclaAtras = false;
        if (mapaAtajos_.coincideTecla(AccionEditor::CamaraIzquierda, key)) teclaIzquierda = false;
        if (mapaAtajos_.coincideTecla(AccionEditor::CamaraDerecha, key)) teclaDerecha = false;
        if (mapaAtajos_.coincideTecla(AccionEditor::CamaraSubir, key)) teclaArriba = false;
        if (mapaAtajos_.coincideTecla(AccionEditor::CamaraBajar, key)) teclaAbajo = false;
        return;
    }

    if (mapaAtajos_.coincide(AccionEditor::AlternarInterfazEditor, key, mods) &&
        action == GLFW_PRESS) {
        // Durante orbita: bloquear toggle de editor (E).
        if (orbitando) {
            trazarTeclaDescartada("E", "en orbita");
            return;
        }
        // Dentro del editor o del play: desde el menu de inicio la E no debe
        // "activar el editor" mostrando sus interfaces sobre el menu (fallo de
        // la maquina de estados). Con un InputText de ImGui activo, E tampoco
        // toca las interfaces.
        if (dentroDelEditor() && !capturaTeclado()) {
            if (scene) scene->toggleEditorInterfaces();
            cursorOcultoPorC = false;
            mouseDerechoParaNavegar = false;
            orbitando = false;
            aplicarModoCursor(window);
        } else if (!dentroDelEditor()) {
            trazarTeclaDescartada("E", "la aplicacion no esta en edicion");
        } else {
            trazarTeclaDescartada("E",
                                  std::string("la interfaz tiene el teclado (") +
                                      motivoCaptura() + ")");
        }
    }

    // Alterna el sistema de coordenadas del gizmo entre LOCAL y GLOBAL.
    if (mapaAtajos_.coincide(AccionEditor::GizmoEspacioLocalGlobal, key, mods) &&
        action == GLFW_PRESS &&
        (!orquestador || !orquestador->enModoJuego())) {
        if (scene) scene->setGizmoGlobal(!scene->isGizmoGlobal());
    }

    // Atajos de operacion del gizmo (configurables + numeros 1/2/3 como acceso rapido).
    if (action == GLFW_PRESS && (!orquestador || !orquestador->enModoJuego())) {
        if (mapaAtajos_.coincide(AccionEditor::GizmoTrasladar, key, mods) ||
            (key == GLFW_KEY_1 && !(mods & GLFW_MOD_CONTROL))) {
            if (scene) {
                scene->clearGuiaEje();
                scene->setGizmoOperation(OperacionGizmo::Trasladar);
            }
        } else if (mapaAtajos_.coincide(AccionEditor::GizmoRotar, key, mods) ||
                   (key == GLFW_KEY_2 && !(mods & GLFW_MOD_CONTROL))) {
            if (scene) {
                scene->clearGuiaEje();
                scene->setGizmoOperation(OperacionGizmo::Rotar);
            }
        } else if (mapaAtajos_.coincide(AccionEditor::GizmoEscalar, key, mods) ||
                   (key == GLFW_KEY_3 && !(mods & GLFW_MOD_CONTROL))) {
            if (scene) {
                scene->clearGuiaEje();
                scene->setGizmoOperation(OperacionGizmo::Escalar);
            }
        }
    }
}

void EditorInput::deshacer() {
    if (!scene || (orquestador && orquestador->enModoJuego())) return;
    if (auto* ec = scene->getEditorController()) {
        const std::string descripcion = ec->deshacer();
        scene->mostrarMensaje(descripcion.empty()
                                  ? std::string(Localizacion::tr(Texto::NadaQueDeshacer))
                                  : Localizacion::formato(Texto::DeshacerX, descripcion.c_str()));
    }
}

void EditorInput::rehacer() {
    if (!scene || (orquestador && orquestador->enModoJuego())) return;
    if (auto* ec = scene->getEditorController()) {
        const std::string descripcion = ec->rehacer();
        scene->mostrarMensaje(descripcion.empty()
                                  ? std::string(Localizacion::tr(Texto::NadaQueRehacer))
                                  : Localizacion::formato(Texto::RehacerX, descripcion.c_str()));
    }
}

void EditorInput::eliminarSeleccion() {
    if (!scene || (orquestador && orquestador->enModoJuego())) return;
    auto* ec = scene->getEditorController();
    if (!ec) return;
    // Con el pincel del Tilemap activo y celdas seleccionadas
    // (Shift + arrastre), Ctrl+D borra esos tiles, no el objeto.
    HerramientaTilemap& pincel = ec->getHerramientaTilemap();
    if (pincel.activa() && pincel.haySeleccion()) {
        if (pincel.borrarSeleccion(ec->getSelectedObject(), ec->getScene(),
                                   ec->getGestorComandos()))
            scene->mostrarMensaje(Localizacion::tr(Texto::TilesBorrados));
        return;
    }
    SceneRegistry* registro = ec->getScene();
    const auto objetivos = ec->seleccionSinDescendientes();
    if (!objetivos.empty() && registro) {
        if (objetivos.size() == 1) {
            GameObject* seleccionado = objetivos[0];
            const std::string nombre = seleccionado->inputName;
            ec->getGestorComandos()->ejecutar(
                std::make_unique<BorrarObjetoComando>(ec, seleccionado, registro));
            scene->mostrarMensaje(
                Localizacion::formato(Texto::EliminadoConDeshacer, nombre.c_str()));
        } else {
            const std::size_t cantidad = objetivos.size();
            auto grupo = std::make_unique<ComandoAgrupado>("Eliminar objetos");
            for (GameObject* obj : objetivos) {
                grupo->agregar(
                    std::make_unique<BorrarObjetoComando>(ec, obj, registro));
            }
            ec->getGestorComandos()->ejecutar(std::move(grupo));
            const std::string resumen = std::to_string(cantidad);
            scene->mostrarMensaje(
                Localizacion::formato(Texto::EliminadoConDeshacer, resumen.c_str()));
        }
    } else {
        scene->mostrarMensaje(Localizacion::tr(Texto::NadaQueBorrar));
    }
}

void EditorInput::seleccionarAnterior() {
    if (!scene || (orquestador && orquestador->enModoJuego())) return;
    auto* ec = scene->getEditorController();
    if (!ec) return;
    const auto visibles = scene->objetosVisiblesArbol();
    GameObject* anterior = SeleccionArbol::anteriorVisible<GameObject*>(
        visibles, ec->getSelectedObject(), nullptr);
    if (anterior) ec->selectObject(anterior);
}

void EditorInput::seleccionarTodo() {
    if (!scene || (orquestador && orquestador->enModoJuego())) return;
    auto* ec = scene->getEditorController();
    if (!ec) return;
    SceneRegistry* registro = ec->getScene();
    GameObject* raiz = registro ? registro->getRoot() : nullptr;
    const auto visibles = SeleccionArbol::todosSinRaiz<GameObject*>(
        scene->objetosVisiblesArbol(), raiz, nullptr);
    if (!visibles.empty()) ec->seleccionarLista(visibles);
}
