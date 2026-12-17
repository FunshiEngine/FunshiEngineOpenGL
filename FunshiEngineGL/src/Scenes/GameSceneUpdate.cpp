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
#include "../Behaviour/EventosScript.h"
#include "../Red/RedScripts.h"

void GameScene::emitirParticulas(float deltaTime) {
    if (deltaTime <= 0.0f) return;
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
        emisor->emitir(sistemaParticulas, global->getTranslatef(), deltaTime);
    }
}

void GameScene::update(float value) {
    deltaTime = value;

    if (managerGUI && !modoJuego && vigilanteEscena_) {
        if (!start) {
            if (gizmoInUse()) {
                vigilanteEscena_->fijarCambiosSinGuardar(true);
            }
            if (editorController && editorController->getGestorComandos()) {
                const std::size_t tamUndo =
                    editorController->getGestorComandos()->cantidadDeshacer();
                if (tamUndo != ultimoTamUndo_) {
                    ultimoTamUndo_ = tamUndo;
                    if (tamUndo > 0) vigilanteEscena_->fijarCambiosSinGuardar(true);
                }
            }
            if (!vigilanteEscena_->tieneCambiosSinGuardar()) {
                if (sceneRegistry && sceneRegistry->getRoot() &&
                    sceneRegistry->getRoot()->isDirty()) {
                    vigilanteEscena_->fijarCambiosSinGuardar(true);
                } else if (auto* objs = getGameObjectsScene(); objs && !objs->isEmpty()) {
                    for (auto* p = objs->first(); p != nullptr;
                         p = (p != objs->last()) ? objs->next(p) : nullptr) {
                        if (GameObject* o = p->getElement(); o && o->isDirty()) {
                            vigilanteEscena_->fijarCambiosSinGuardar(true);
                            break;
                        }
                    }
                }
            }
        } else {
            // En Depuracion (editor vivo con simulacion): registrar si el
            // usuario modifico realmente algo para no pedir guardar en vano
            // al cambiar de escena despues de salir sin haber editado.
            if (gizmoInUse()) edicionEnDepuracion_ = true;
            if (editorController && editorController->getGestorComandos()) {
                const std::size_t tamUndo =
                    editorController->getGestorComandos()->cantidadDeshacer();
                if (tamUndo != ultimoTamUndo_) {
                    ultimoTamUndo_ = tamUndo;
                    edicionEnDepuracion_ = true;
                }
            }
            if (!edicionEnDepuracion_) {
                if (sceneRegistry && sceneRegistry->getRoot() &&
                    sceneRegistry->getRoot()->isDirty()) {
                    edicionEnDepuracion_ = true;
                } else if (auto* objs = getGameObjectsScene(); objs && !objs->isEmpty()) {
                    for (auto* p = objs->first(); p != nullptr;
                         p = (p != objs->last()) ? objs->next(p) : nullptr) {
                        if (GameObject* o = p->getElement(); o && o->isDirty()) {
                            edicionEnDepuracion_ = true;
                            break;
                        }
                    }
                }
            }
        }
        if (vigilanteEscena_->actualizarYDetectarCambioExterno(value)) {
            if (!start && !vigilanteEscena_->tieneCambiosSinGuardar()) {
                recargarEscenaDesdeDisco();
            } else if (start) {
                recargaExternaPendiente_ = true;
            }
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
    sistemaParticulas.actualizar(value);
    emitirParticulas(value);
    if (resetSimulacionPendiente && start) {
        resetSimulacionPendiente = false;
        if (!snapshotSimulacionDisponible()) {
            std::cerr << "[escena] no se pudo restaurar el estado inicial de "
                         "la simulacion; la ejecucion continua sin cambios\n";
            inputScripts.avanzarFrame();
            return;
        }
        limpiarRuntimeSimulacion();
        if (restaurarSnapshotSimulacion()) {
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
        // Un inicio de Play lee las escenas del proyecto; tras un cambio de
        // escena pedido por un script se conserva lo que ya se sabia.
        const bool porCambioEscena = cambiandoEscena_;
        if (!cambiandoEscena_) {
            simulacionEraModoJuego_ = modoJuego;
            cambiosAntesDeSimulacion_ =
                vigilanteEscena_ && vigilanteEscena_->tieneCambiosSinGuardar();
            edicionEnDepuracion_ = false;
            escenasJuego_.iniciar(fuenteEscenas_ ? fuenteEscenas_()
                                                 : CatalogoEscenasJuego::Catalogo{});
            // Al entrar en Play tambien llega CargarEscena (sin escena anterior).
            avisoCargaPendiente_ = true;
            escenaAnteriorAviso_.clear();
        }
        cambiandoEscena_ = false;
        escenasJuego_.tomarPendiente();
        inputScripts.reset();
        if (directorioSnapshot_.empty()) guardarSnapshotSimulacion();
        // El historial de deshacer (Ctrl+Z) se conserva al entrar en Play:
        // los comandos operan por ID estable y el snapshot restaura exactamente
        // la escena previa con los mismos IDs al detener la simulacion.
        // Feedback visual inmediato: aunque no haya nada que recompilar, se ve
        // que "Activar" disparo la carga/verificacion de scripts.
        overlayProgresoVisible_ = true;
        overlayProgresoTimer_ = kOverlayProgresoMin;
        overlayResultadoPendiente_ = true;
        // Los campos de SerializeField que referencian GameObjects se guardan
        // por nombre; aca se configura el resolver hacia los objetos de ESTA
        // escena (valido mientras se construye el arbol de valores).
        auto* gameObjects = getGameObjectsScene();
        if (!gameObjects->isEmpty()) {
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
            phisics.get(), editorController.get(), &estadoInterfaces_,
            &sistemaParticulas, fijarCamaraDesdeScript, this);
        conectarEscenasScript();

        // Todos los scripts que necesitan (re)compilarse entran a la cola: su
        // progreso se ve en la barra "Estado" antes de bloquear con g++/javac.
        encolarScriptsIniciales();

        std::cout << "[escena] simulacion iniciada: audio, servicios de "
                     "scripts y cola de compilacion armados"
                  << std::endl;
    }

    // Al terminar: avisar a los scripts para que hagan limpieza (onStop).
    // En Juego (o si se cambio de escena) se restaura el snapshot inicial; en
    // Depuracion sobre la misma escena se conservan las ediciones del usuario.
    if (previousStart && !start) {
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
                // La escena volvio exactamente al estado previo a Play: conservar
                // el estado de guardado que tenia antes de simular.
                if (!cambiosAntesDeSimulacion_) {
                    if (auto* objs = getGameObjectsScene(); objs && !objs->isEmpty()) {
                        for (auto* p = objs->first(); p != nullptr;
                             p = (p != objs->last()) ? objs->next(p) : nullptr) {
                            if (GameObject* o = p->getElement()) o->setDirty(false);
                        }
                    }
                }
                if (vigilanteEscena_)
                    vigilanteEscena_->fijarCambiosSinGuardar(cambiosAntesDeSimulacion_);
                if (editorController && editorController->getGestorComandos())
                    ultimoTamUndo_ =
                        editorController->getGestorComandos()->cantidadDeshacer();
            }
        } else {
            // Depuracion en la misma escena: conservar arbol y ediciones del
            // usuario, resincronizar cuerpos y solo marcar sin guardar si hubo
            // cambios previos o ediciones durante la depuracion.
            if (editorController) editorController->registerSceneRigidBodies();
            if (vigilanteEscena_) {
                vigilanteEscena_->fijarCambiosSinGuardar(
                    cambiosAntesDeSimulacion_ || edicionEnDepuracion_);
            }
        }
        cambiosAntesDeSimulacion_ = false;
        edicionEnDepuracion_ = false;
        escenasJuego_.terminar();
        cambiandoEscena_ = false;
        avisoCargaPendiente_ = false;
        escenaAnteriorAviso_.clear();
        simulacionEraModoJuego_ = false;
        eliminarSnapshotSimulacion();

        std::cout << "[escena] simulacion detenida: audio cortado, servicios "
                     "desconectados y scripts avisados con onStop"
                  << std::endl;
        if (recargaExternaPendiente_ && vigilanteEscena_ &&
            !vigilanteEscena_->tieneCambiosSinGuardar()) {
            recargaExternaPendiente_ = false;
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
        phisics->stepSimulation(value);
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
        std::vector<EventoContacto> eventosContacto =
            phisics->tomarEventosContacto();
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
            // GameObjects involucrados.
            if (evento.colliderA && evento.colliderB) {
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
        // onUpdate. En pausa no avanzan.
        ScriptRuntime::tareas().procesar(value);
        auto* gameObjects = getGameObjectsScene();
        if (!gameObjects->isEmpty()) {
            Position<GameObject*>* pos = gameObjects->first();
            while (pos && pos->getElement()) {
                pos->getElement()->update(value);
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

    // Overlay de carga de scripts: mientras hay trabajo en cola se mantiene
    // visible un minimo; al terminar deja un aviso breve con el resultado.
    if (compilacionEnCurso_ && !overlayEnCursoPrev_)
        overlayResultadoPendiente_ = true;
    overlayEnCursoPrev_ = compilacionEnCurso_;

    if (compilacionEnCurso_) {
        overlayProgresoTimer_ = kOverlayProgresoMin;
        overlayResultadoTimer_ = 0.0f;
        overlayProgresoVisible_ = true;
        overlayResultadoVisible_ = false;
    } else if (overlayProgresoTimer_ > 0.0f) {
        overlayProgresoTimer_ -= value;
        if (overlayProgresoTimer_ <= 0.0f) {
            overlayProgresoVisible_ = false;
            if (overlayResultadoPendiente_) {
                overlayResultadoTimer_ = kOverlayResultadoSeg;
                overlayResultadoVisible_ = true;
                overlayResultadoPendiente_ = false;
            }
        }
    } else if (overlayResultadoTimer_ > 0.0f) {
        overlayResultadoTimer_ -= value;
        if (overlayResultadoTimer_ <= 0.0f) overlayResultadoVisible_ = false;
    }

    // Publicar el estado de la compilacion para la barra "Estado" (se dibuja
    // al final del frame, por eso el "Mostrar" de la cola es visible).
    if (managerGUI)
        managerGUI->getStatusBarGUI()->setEstadoCompilacion(
            compilacionEnCurso_, cargaActual_, cargaHecha_, cargaTotal_,
            resultadosCarga_, overlayProgresoVisible_,
            overlayResultadoVisible_);
    inputScripts.avanzarFrame();
}

void GameScene::registrarTeclaScript(int key, int action) {
    inputScripts.onKey(key, action);
    // La interfaz web con foco (la que esta bajo el mouse) tambien la recibe.
    overlayInterfaces_.tecla(key, action);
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
