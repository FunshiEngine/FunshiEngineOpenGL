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
#include "GameSceneDetalle.h"
#include "Editor/ReglasSimulacion.h"
#include "../Configuracion/ConfigRendimiento.h"
#include <cmath>
#include "../Behaviour/EventosScript.h"
#include "../Red/RedScripts.h"
#include "../Rendering/Estadisticas/EstadisticasCuadro.h"

void GameScene::emitirParticulas(float deltaTime) {
    if (deltaTime <= 0.0f) return;
    const auto& calidad = ConfigRendimiento::actual().calidad;
    const bool porDistancia = calidad.particulasPorDistancia && hayOjoUltimoCuadro_;
    auto* objetos = getGameObjectsScene();
    if (!objetos || objetos->isEmpty()) return;
    Position<GameObject*>* posicion = objetos->first();
    while (posicion && posicion->getElement()) {
        GameObject* objeto = posicion->getElement();
        posicion = (posicion != objetos->last()) ? objetos->next(posicion)
                                                  : nullptr;
        if (!objeto || !objeto->estaActivoEnJerarquia()) continue;
        EmisorParticulas* emisor = objeto->getComponent<EmisorParticulas>();
        if (!emisor) continue;
        // La transformacion global se calcula en un buffer del objeto: la
        // posicion se copia de inmediato (el emisor la usa ya).
        Transform* global = objeto->getGlobalTransform();
        if (!global) continue;
        const float* origen = global->getTranslatef();
        float fraccion = 1.0f;
        if (porDistancia) {
            const float dx = origen[0] - ojoUltimoCuadro_[0];
            const float dy = origen[1] - ojoUltimoCuadro_[1];
            const float dz = origen[2] - ojoUltimoCuadro_[2];
            fraccion = fraccionEmisionPorDistancia(std::sqrt(dx * dx + dy * dy + dz * dz),
                                                   calidad.sesgoLod);
        }
        emisor->emitir(sistemaParticulas, origen, deltaTime, fraccion,
                       global->getRotatef());
    }
}

void GameScene::update(float value) {
    deltaTime = value;
    MotorScript::fijarDeltaTimeSinEscala(value);
    const float escalaTiempoJuego =
        (start && !simulacionPausada) ? MotorScript::obtenerEscalaTiempo() : 1.0f;
    const float dtJuego = value * escalaTiempoJuego;
    if (audioEngine) audioEngine->actualizarMusica(value);

    if (managerGUI && !modoJuego && rastreadorCambios_) {
        const std::size_t tamUndo =
            (editorController && editorController->getGestorComandos())
                ? editorController->getGestorComandos()->cantidadDeshacer()
                : 0;
        if (rastreadorCambios_->actualizarFrame(value, start, gizmoInUse(),
                                                tamUndo, sceneRegistry.get(),
                                                getGameObjectsScene())) {
            recargarEscenaDesdeDisco();
        }
    }

    // HUD nativo: se recoge el raton y se actualiza el estado de los widgets
    // antes de que corran los scripts, para que un script vea el clic en el
    // mismo frame en que ocurre. Fuera del modo juego no hay nada que
    // recoger (la funcion vacia la lista y sale).
    actualizarInterfazNativa();

    // Particulas: primero se mueven las que viven y despues los emisores
    // sueltan las nuevas. Corre en el editor y en juego (a diferencia de los
    // componentes, que solo avanzan en play), asi que un efecto se ve mientras
    // se edita.
    const float dtParticulas = start ? dtJuego : value;
    sistemaParticulas.actualizar(dtParticulas);
    emitirParticulas(dtParticulas);
    if (resetSimulacionPendiente && start) {
        resetSimulacionPendiente = false;
        if (!snapshotSimulacionDisponible()) {
            std::cerr << "[escena] no se pudo restaurar el estado inicial de "
                         "la simulacion; la ejecucion continua sin cambios\n";
            inputScripts.avanzarFrame();
            return;
        }
        MotorScript::restaurarEstadoVentanaEditorSiModificada();
        MotorScript::reiniciarEstadoRuntimeV32();
        limpiarRuntimeSimulacion();
        // El snapshot ya se valido al entrar al reset: se restaura sin
        // recorrer otra vez el indice y los binarios.
        if (restaurarSnapshotSimulacionValidado()) {
            if (marcaUndoSimulacionValida_ && editorController &&
                editorController->getGestorComandos()) {
                editorController->getGestorComandos()->descartarHastaMarca(
                    tamUndoAntesDeSimulacion_,
                    static_cast<const IComando*>(ultimoUndoAntesDeSimulacion_));
            }
            previousStart = false;
            std::cout << "[escena] simulacion restaurada al estado inicial\n";
        } else {
            std::cerr << "[escena] no se pudo restaurar el estado inicial de "
                         "la simulacion\n";
        }
        inputScripts.avanzarFrame();
        return;
    }
    // Mientras se manipula el gizmo NO se avanza la simulacion: de lo
    // contrario la gravedad/contactos eyectan el cuerpo y la sync de vuelta
    // arrastra al objeto (efecto 'sale disparado'). Al soltar, la sim sigue.
    // La fisica SOLO corre en modo play (start==true); en editor (start==false)
    // stepSimulation no tiene consumidor (syncPhysicsToGameObject no escribe),
    // y solo causa explosiones por penetracion con el suelo (plano y=-1).

    // Transicion editor->simulacion: el cuerpo fue creado en una pose PASADA (al
    // agregar el RigidBody o al ultimo sync). Mientras estuvo en pausa el
    // usuario pudo mover el objeto o el offset del collider; si el primer
    // stepSimulation corre con el body viejo, la sync de vuelta escribe la
    // pose del collider desde una posicion descartada. Se empuja el body a
    // la pose VISUAL actual antes de arrancar.
    if (start && !previousStart) {
        inicializarSimulacionEscena(cambiandoEscena_);
    }

    // Al terminar: avisar a los scripts para que hagan limpieza (onStop) y
    // restaurar el snapshot inicial tanto en Juego como en Depuracion.
    if (previousStart && !start) {
        MotorScript::restaurarEstadoVentanaEditorSiModificada();
        MotorScript::reiniciarEstadoRuntimeV32();
        limpiarRuntimeSimulacion();
        const bool cambioDeEscena =
            escenasJuego_.actualId() != escenasJuego_.inicioId();
        const bool restaurar = ReglasSimulacion::debeRestaurarSnapshotAlDetener(
            simulacionEraModoJuego_, cambioDeEscena);
        if (restaurar) {
            if (!restaurarSnapshotSimulacion()) {
                std::cerr << "[escena] no se pudo restaurar el estado inicial "
                             "al terminar la simulacion\n";
                // Si el juego paso a otra escena, el editor no puede quedarse con
                // ella: se vuelve a abrir la escena del editor desde disco.
                if (cambioDeEscena && !rutaEscenaTxt_.empty())
                    loadScene(rutaEscenaTxt_, directorioEscena_);
                // Solo si fallo la restauracion del snapshot se invalida el
                // historial de deshacer (la escena pudo recargarse desde disco).
                if (editorController && editorController->getGestorComandos())
                    editorController->getGestorComandos()->limpiar();
            } else {
                if (marcaUndoSimulacionValida_ && editorController &&
                    editorController->getGestorComandos()) {
                    editorController->getGestorComandos()->descartarHastaMarca(
                        tamUndoAntesDeSimulacion_,
                        static_cast<const IComando*>(ultimoUndoAntesDeSimulacion_));
                }
                // La escena volvio exactamente al estado previo a simular: conservar
                // el estado de guardado que tenia antes de simular.
                const bool cambiosPrevios =
                    rastreadorCambios_ &&
                    rastreadorCambios_->cambiosAntesDeSimulacion();
                if (!cambiosPrevios) {
                    limpiarDirtyEscena();
                }
                if (rastreadorCambios_) {
                    rastreadorCambios_->fijarCambiosSinGuardar(cambiosPrevios);
                    if (editorController && editorController->getGestorComandos()) {
                        rastreadorCambios_->setUltimoTamUndo(
                            editorController->getGestorComandos()->cantidadDeshacer());
                    }
                }
            }
        } else {
            if (editorController) editorController->registerSceneRigidBodies();
            if (rastreadorCambios_) {
                rastreadorCambios_->fijarCambiosSinGuardar(
                    rastreadorCambios_->cambiosAntesDeSimulacion() ||
                    rastreadorCambios_->edicionEnDepuracion());
            }
        }
        marcaUndoSimulacionValida_ = false;
        tamUndoAntesDeSimulacion_ = 0;
        ultimoUndoAntesDeSimulacion_ = nullptr;
        if (rastreadorCambios_) {
            rastreadorCambios_->setCambiosAntesDeSimulacion(false);
            rastreadorCambios_->setEdicionEnDepuracion(false);
        }
        escenasJuego_.terminar();
        cambiandoEscena_ = false;
        avisoCargaPendiente_ = false;
        escenaAnteriorAviso_.clear();
        simulacionEraModoJuego_ = false;
        eliminarSnapshotSimulacion();

        std::cout << "[escena] simulacion detenida: audio cortado, servicios "
                     "desconectados y scripts avisados con onStop"
                  << std::endl;
        if (rastreadorCambios_ && rastreadorCambios_->recargaExternaPendiente() &&
            !rastreadorCambios_->tieneCambiosSinGuardar()) {
            rastreadorCambios_->setRecargaExternaPendiente(false);
            recargarEscenaDesdeDisco();
        }
    }
    previousStart = start;

    // La fisica y los scripts SOLO avanzan en modo play (start==true) y sin
    // pausa (F6): con simulacionPausada congelada se congela el motor pero la
    // GUI/editor sigue, para reanudar desde el mismo frame.
    aplicarPropiedadesEscena();
    if (phisics && start && !gizmoInUse() && !simulacionPausada) {
        auto* objetosFisica = getGameObjectsScene();
        if (objetosFisica && !objetosFisica->isEmpty()) {
            Position<GameObject*>* pos = objetosFisica->first();
            while (pos && pos->getElement()) {
                GameObject* objeto = pos->getElement();
                if (RigidBody* body = objeto->getComponent<RigidBody>())
                    body->setDuenoActivo(objeto->estaActivoEnJerarquia());
                pos = (pos != objetosFisica->last())
                          ? objetosFisica->next(pos)
                          : nullptr;
            }
        }
        if (editorController) editorController->sincronizarTilemaps(objetosFisica);
        if (dtJuego > 0.0f) {
            Rendering::CronometroEstadisticas tiempo(
                Rendering::CronometroEstadisticas::Destino::Fisica);
            phisics->stepSimulation(dtJuego);
        }
        const EstadisticasMundoFisico mundo = phisics->estadisticas();
        Rendering::Estadisticas::global().fijarFisica(
            {mundo.cuerposActivos, mundo.cuerposDormidos, mundo.paresFaseAncha,
             mundo.alTopeSubpasos});
        const auto notificar = [](Collider* propio, Collider* otro,
                                  TipoContacto tipo) {
            if (!propio || !otro) return;
            GameObject* owner = propio->getOwner();
            if (!owner || !owner->estaActivoEnJerarquia()) return;
            GameObject* otroOwner = otro->getOwner();
            if (otroOwner && !otroOwner->estaActivoEnJerarquia()) return;
            ListaDE<Component*>* componentes = owner->getComponents();
            if (!componentes || componentes->isEmpty()) return;
            Position<Component*>* componente = componentes->first();
            while (componente) {
                if (Script* script =
                        dynamic_cast<Script*>(componente->getElement()))
                    script->notificarContacto(owner, propio, otro, tipo);
                componente =
                    componente != componentes->last()
                        ? componentes->next(componente)
                        : nullptr;
            }
        };
        // Buffer de eventos de la escena, tomado prestado durante el reparto
        // y devuelto vacio al final: conserva su capacidad entre cuadros.
        std::vector<EventoContacto> eventosContacto;
        eventosContacto.swap(eventosContactoCuadro_);
        phisics->tomarEventosContacto(eventosContacto);
        if (!detectorColisionesSinCuerpo_) {
            detectorColisionesSinCuerpo_ =
                std::make_unique<DetectorColisionesSinCuerpo>();
        }
        std::vector<EventoContacto> eventosSinCuerpo =
            detectorColisionesSinCuerpo_->detectar(objetosFisica);
        eventosContacto.insert(eventosContacto.end(), eventosSinCuerpo.begin(),
                               eventosSinCuerpo.end());
        for (const EventoContacto& evento : eventosContacto) {
            notificar(evento.colliderA, evento.colliderB, evento.tipo);
            notificar(evento.colliderB, evento.colliderA, evento.tipo);

            // Emitir evento global de colision a cualquier script suscrito,
            // sin requerir que el receptor pertenezca a ninguno de los dos
            // GameObjects involucrados. Sin suscripciones a colisiones no se
            // arman los datos del evento (se consulta por contacto: un oyente
            // de notificar puede suscribirse en el mismo cuadro).
            if (evento.colliderA && evento.colliderB &&
                EventosScript::global().hayOyentesDeColision()) {
                GameObject* ownerA = evento.colliderA->getOwner();
                GameObject* ownerB = evento.colliderB->getOwner();
                const bool aValido =
                    ownerA && (!sceneRegistry || sceneRegistry->contains(ownerA)) &&
                    ownerA->estaActivoEnJerarquia();
                const bool bValido =
                    ownerB && (!sceneRegistry || sceneRegistry->contains(ownerB)) &&
                    ownerB->estaActivoEnJerarquia();
                if (aValido && bValido) {
                    EventosScript::DatosColision col;
                    col.tipoContacto =
                        evento.tipo == TipoContacto::Inicio        ? 1
                        : evento.tipo == TipoContacto::Persistencia ? 2
                                                                    : 3;
                    col.objetoA = ownerA;
                    col.objetoB = ownerB;
                    col.colliderA = evento.colliderA;
                    col.colliderB = evento.colliderB;
                    col.idObjetoA = ownerA->getId();
                    col.idObjetoB = ownerB->getId();
                    col.nombreA = ownerA->inputName;
                    col.nombreB = ownerB->inputName;
                    col.etiquetaA = ownerA->getTag();
                    col.etiquetaB = ownerB->getTag();
                    for (int k = 0; k < 3; ++k) {
                        col.punto[k] = evento.punto[k];
                        col.normal[k] = evento.normal[k];
                    }
                    col.impulso = evento.impulso;
                    col.esSensor = evento.esSensor;
                    EventosScript::global().emitirColision(col.tipoContacto, col);
                }
            }
        }
        eventosContacto.clear();
        eventosContactoCuadro_.swap(eventosContacto);
    }

    // Sincronizar la fisica de vuelta a los GameObjects del mundo
    // (GameObject::update escribe en los Transforms via RigidBody).
    procesarColaCompilacion();
    // La red avanza aunque el juego este en pausa o se mueva un gizmo: si no,
    // los otros jugadores dejan de recibir pings y se desconectan. Los avisos
    // que llegan en la pausa esperan y se entregan al seguir.
    if (start) {
        FunshiRed::RedScripts& red = FunshiRed::RedScripts::global();
        red.retenerAvisos(gizmoInUse() || simulacionPausada);
        red.actualizar(value);
    }
    if (start && !gizmoInUse() && !simulacionPausada) {
        // Tareas de scripts: resultados de trabajos en segundo plano, lo
        // pedido para el hilo principal y esperas cumplidas, antes de los
        // onUpdate. En pausa no avanzan; respetan escalaTiempo.
        ScriptRuntime::tareas().procesar(dtJuego);
        // Sincronizar onEnable/onDisable incluso sobre objetos inactivos
        // (GameObject::update salta los desactivados).
        sincronizarScriptsActivosEscena();
        auto* gameObjects = getGameObjectsScene();
        if (!gameObjects->isEmpty()) {
            Position<GameObject*>* pos = gameObjects->first();
            while (pos && pos->getElement()) {
                pos->getElement()->update(dtJuego);
                pos = (pos != gameObjects->last()) ? gameObjects->next(pos)
                                                   : nullptr;
            }
        }
        // Altas/bajas de objetos pedidas por scripts: tras el recorrido (crear
        // o borrar adentro reconstruiria la vista e invalidaria el iterador).
        MotorScript::procesarPeticionesObjetos();
        // Con todos los scripts de la escena arrancados: aviso CargarEscena
        // (y se sueltan los mensajes de red que esperaban).
        avisarEscenaCargadaSiCorresponde();
        // Cambio de escena pedido por un script: despues de recorrer y
        // modificar los objetos de la escena que se deja.
        aplicarCambioEscenaPendiente();
    }

    const bool cargandoScripts =
        start && modoJuego && MotorScript::estadoPantallaCarga().habilitada &&
        (compiladorScripts_.enCurso() || avisoCargaPendiente_);
    MotorScript::fijarPantallaCargaVisibleMotor(cargandoScripts);

    compiladorScripts_.actualizarOverlay(value);

    // Publicar el estado de la compilacion para la barra "Estado" (se dibuja
    // al final del frame, por eso el "Mostrar" de la cola es visible).
    if (managerGUI)
        managerGUI->getStatusBarGUI()->setEstadoCompilacion(
            compiladorScripts_.enCurso(), compiladorScripts_.cargaActual(),
            compiladorScripts_.cargaHecha(), compiladorScripts_.cargaTotal(),
            compiladorScripts_.resultados(),
            compiladorScripts_.overlayProgresoVisible(),
            compiladorScripts_.overlayResultadoVisible());
    inputScripts.avanzarFrame();
}

void GameScene::inicializarSimulacionEscena(bool porCambioEscena) {
    // Un inicio de Play lee las escenas del proyecto; tras un cambio de
    // escena pedido por un script se conserva lo que ya se sabia.
    if (!porCambioEscena) {
        simulacionEraModoJuego_ = modoJuego;
        if (managerGUI != nullptr) {
            MotorScript::capturarEstadoVentanaEditor();
        }
        MotorScript::reiniciarEstadoRuntimeV32();
        if (editorController && editorController->getGestorComandos()) {
            const auto* gestorCmd = editorController->getGestorComandos();
            tamUndoAntesDeSimulacion_ = gestorCmd->cantidadDeshacer();
            ultimoUndoAntesDeSimulacion_ = gestorCmd->ultimo();
            marcaUndoSimulacionValida_ = true;
        } else {
            tamUndoAntesDeSimulacion_ = 0;
            ultimoUndoAntesDeSimulacion_ = nullptr;
            marcaUndoSimulacionValida_ = false;
        }
        if (rastreadorCambios_) {
            if (rastreadorCambios_->recargaExternaPendiente() &&
                !rastreadorCambios_->tieneCambiosSinGuardar()) {
                recargarEscenaDesdeDisco();
            }
            rastreadorCambios_->setCambiosAntesDeSimulacion(
                rastreadorCambios_->tieneCambiosSinGuardar());
            rastreadorCambios_->setEdicionEnDepuracion(false);
        }
        escenasJuego_.iniciar(fuenteEscenas_ ? fuenteEscenas_()
                                             : CatalogoEscenasJuego::Catalogo{});
        // Al entrar en Play tambien llega CargarEscena (sin escena anterior).
        avisoCargaPendiente_ = true;
        escenaAnteriorAviso_.clear();
    }
    cambiandoEscena_ = false;
    escenasJuego_.tomarPendiente();
    inputScripts.reset();
    // El snapshot de simulacion solo existe en el editor para volver al
    // estado previo al pulsar Stop/Reset; en el juego exportado no se crea.
    if (managerGUI != nullptr && directorioSnapshot_.empty()) {
        guardarSnapshotSimulacion();
    }
    auto* gameObjects = getGameObjectsScene();
    if (gameObjects && !gameObjects->isEmpty()) {
        Position<GameObject*>* pos = gameObjects->first();
        while (pos && pos->getElement()) {
            GameObject* objeto = pos->getElement();
            if (RigidBody* body = objeto->getComponent<RigidBody>()) {
                body->setDuenoActivo(objeto->estaActivoEnJerarquia());
                body->syncGameObjectToPhysics();
            }
            pos = (pos != gameObjects->last()) ? gameObjects->next(pos)
                                               : nullptr;
        }
    }

    // Audio: inyectar el motor y disparar los AudioSource automaticos.
    sincronizarAudioPlay(true, porCambioEscena);

    // Scripts: cablear los servicios de escena (audio, busqueda, teclado,
    // particulas y camara activa) a la tabla que consultan los scripts.
    auto fijarCamaraDesdeScript = [](void* contexto,
                                     GameObject* camara) -> bool {
        auto* escena = static_cast<GameScene*>(contexto);
        if (!escena || !camara || !camara->getComponent<CameraComponent>())
            return false;
        escena->setActiveCamera(camara);
        return escena->getActiveCameraId() == camara->getId();
    };
    MotorScript::inyectarServiciosScript(
        audioEngine.get(), sceneRegistry.get(), &inputScripts,
        phisics.get(), editorController.get(),
        interfazJuego_ ? &interfazJuego_->estadoInterfaces() : nullptr,
        &sistemaParticulas, fijarCamaraDesdeScript, this);
    conectarEscenasScript();

    // Los scripts vigentes en cache o precompilados se cargan en lote; solo
    // los pendientes de compilar entran a la cola progresiva del editor.
    encolarScriptsIniciales();
    if (!porCambioEscena || compiladorScripts_.enCurso()) {
        compiladorScripts_.notificarInicioPlay();
    }

    std::cout << "[escena] simulacion iniciada: audio, servicios de "
                 "scripts y cola de compilacion armados"
              << std::endl;
}

void GameScene::registrarTeclaScript(int key, int action) {
    inputScripts.onKey(key, action);
    if (interfazJuego_) interfazJuego_->tecla(key, action);
}

void GameScene::registrarMouseScript(double x, double y) {
    inputScripts.onMouseMove(x, y);
}

void GameScene::registrarBotonMouseScript(int button, int action) {
    inputScripts.onMouseButton(button, action);
}

void GameScene::registrarGamepadScript(const unsigned char* botones,
                                       int numBotones, const float* ejes,
                                       int numEjes) {
    inputScripts.actualizarGamepad(botones, numBotones, ejes, numEjes);
}

void GameScene::descartarDeltaMouseScript() {
    inputScripts.descartarDeltaMouse();
}
