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
// Cambio de escena con el juego en marcha (Play del editor y juego
// exportado): los scripts piden la escena por nombre y el cambio se aplica al
// terminar el frame.
#include "GameSceneDetalle.h"

#include "../Behaviour/AvisosEscenaScript.h"
#include "../Behaviour/EventosScript.h"
#include "../Red/RedScripts.h"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <unordered_set>
#include <vector>

namespace {

bool archivosEscenaExisten(const CatalogoEscenasJuego::Escena& escena) {
    std::error_code ec;
    return std::filesystem::is_regular_file(escena.rutaBBDD, ec);
}

bool esDescendienteDeAlguno(const GameObject* candidato,
                            const std::unordered_set<const GameObject*>& conjunto) {
    if (!candidato) return false;
    for (Entity* p = candidato->getParentEntity(); p != nullptr; p = p->getParentEntity()) {
        if (conjunto.count(static_cast<const GameObject*>(p)) != 0) return true;
    }
    return false;
}

void quitarRigidBodiesDeSubarbol(GameObject* raiz, PhysicsEngine* fisica) {
    if (!raiz || !fisica) return;
    if (RigidBody* body = raiz->getComponent<RigidBody>()) fisica->removeRigidBody(body);
    for (Entity* hijo : raiz->getChildEntities()) {
        if (auto* go = dynamic_cast<GameObject*>(hijo))
            quitarRigidBodiesDeSubarbol(go, fisica);
    }
}

void refrescarRigidBodiesDeSubarbol(GameObject* raiz, EditorController* editor) {
    if (!raiz || !editor) return;
    if (raiz->getComponent<RigidBody>()) editor->refreshRigidBody(raiz);
    for (Entity* hijo : raiz->getChildEntities()) {
        if (auto* go = dynamic_cast<GameObject*>(hijo))
            refrescarRigidBodiesDeSubarbol(go, editor);
    }
}

// La instancia guardada `objeto` con `handle` es el objeto vivo `vivo`.
bool esElMismo(GameObject* objeto, ObjetoHandle handle,
               const GameObject* vivo) noexcept {
    return objeto == vivo && vivo && handle == vivo->getHandle();
}

bool subarbolContiene(const GameObject* raiz, const GameObject* buscado) {
    if (!raiz || !buscado) return false;
    if (raiz == buscado) return true;
    for (Entity* hijo : raiz->getChildEntities()) {
        if (auto* go = dynamic_cast<GameObject*>(hijo)) {
            if (subarbolContiene(go, buscado)) return true;
        }
    }
    return false;
}

} // namespace

void GameScene::fijarFuenteEscenas(
    std::function<CatalogoEscenasJuego::Catalogo()> fuente) {
    fuenteEscenas_ = std::move(fuente);
}

bool GameScene::solicitarCambioEscena(const std::string& nombreOId) {
    if (!start) return false;
    return escenasJuego_.solicitar(nombreOId);
}

bool GameScene::llevarObjetoAEscena(GameObject* objeto) {
    if (!start || !sceneRegistry || !objeto || objeto == sceneRegistry->getRoot() ||
        !sceneRegistry->contains(objeto))
        return false;
    const bool yaMarcado = std::any_of(
        objetosALlevarEscena_.begin(), objetosALlevarEscena_.end(),
        [objeto](const ObjetoRetenido& r) { return esElMismo(r.objeto, r.handle, objeto); });
    if (!yaMarcado) objetosALlevarEscena_.push_back({objeto, objeto->getHandle()});
    return true;
}

bool GameScene::mantenerObjetoEntreEscenas(GameObject* objeto, bool mantener) {
    if (!start || !sceneRegistry || !objeto || objeto == sceneRegistry->getRoot() ||
        !sceneRegistry->contains(objeto))
        return false;
    auto it = std::find_if(
        objetosPersistentesEscena_.begin(), objetosPersistentesEscena_.end(),
        [objeto](const ObjetoRetenido& r) { return esElMismo(r.objeto, r.handle, objeto); });
    if (mantener) {
        if (it == objetosPersistentesEscena_.end())
            objetosPersistentesEscena_.push_back({objeto, objeto->getHandle()});
    } else if (it != objetosPersistentesEscena_.end()) {
        objetosPersistentesEscena_.erase(it);
        persistentesUnicosEscena_.erase(
            std::remove_if(persistentesUnicosEscena_.begin(),
                           persistentesUnicosEscena_.end(),
                           [objeto](const PersistenteUnico& u) {
                               return esElMismo(u.objeto, u.handle, objeto);
                           }),
            persistentesUnicosEscena_.end());
    }
    return true;
}

bool GameScene::mantenerObjetoUnicoEntreEscenas(
    GameObject* objeto, const std::string& clave,
    bool reemplazarCopiasPorNombre) {
    if (!start || !sceneRegistry || !objeto || objeto == sceneRegistry->getRoot() ||
        !sceneRegistry->contains(objeto) || clave.empty())
        return false;

    persistentesUnicosEscena_.erase(
        std::remove_if(persistentesUnicosEscena_.begin(),
                       persistentesUnicosEscena_.end(),
                       [this](const PersistenteUnico& u) {
                           return !u.objeto ||
                                  sceneRegistry->resolver(u.handle) != u.objeto;
                       }),
        persistentesUnicosEscena_.end());

    for (PersistenteUnico& u : persistentesUnicosEscena_) {
        if (u.clave == clave) {
            if (esElMismo(u.objeto, u.handle, objeto)) {
                mantenerObjetoEntreEscenas(objeto, true);
                if (reemplazarCopiasPorNombre) {
                    u.reemplazarCopiasPorNombre = true;
                    if (u.nombreOriginal.empty()) {
                        u.nombreOriginal = objeto->getName();
                    }
                }
                return true;
            }
            // Ya existe una instancia viva con la misma clave: se desactiva de
            // inmediato y se programa su destruccion al final del frame.
            objeto->setState(false);
            if (const auto* srv = MotorScript::tablaServicios()) {
                srv->destruirObjeto(objeto);
            }
            return false;
        }
    }

    if (!mantenerObjetoEntreEscenas(objeto, true)) return false;
    PersistenteUnico registro;
    registro.clave = clave;
    registro.objeto = objeto;
    registro.handle = objeto->getHandle();
    registro.escenaOrigenId = escenasJuego_.actualId();
    registro.idOriginal = objeto->getId();
    registro.nombreOriginal = objeto->getName();
    registro.reemplazarCopiasPorNombre = reemplazarCopiasPorNombre;
    persistentesUnicosEscena_.push_back(std::move(registro));
    return true;
}

bool GameScene::esObjetoPersistente(const GameObject* objeto) const {
    if (!start || !objeto) return false;
    // Se compara sin desreferenciar `objeto`: es persistente si alguna marca
    // tiene esa direccion y su handle sigue resolviendo a ella.
    return std::any_of(
        objetosPersistentesEscena_.begin(), objetosPersistentesEscena_.end(),
        [this, objeto](const ObjetoRetenido& r) {
            return r.objeto == objeto &&
                   (!sceneRegistry || sceneRegistry->resolver(r.handle) == objeto);
        });
}

void GameScene::conectarEscenasScript() {
    // La escena del inicio vuelve desde el snapshot aunque no este guardada.
    escenasJuego_.fijarDisponible([this](const CatalogoEscenasJuego::Escena& escena) {
        return (escena.id == escenasJuego_.inicioId() && snapshotSimulacionDisponible()) ||
               archivosEscenaExisten(escena);
    });
    MotorScript::ServiciosEscenasScript servicios;
    servicios.contexto = this;
    servicios.solicitar = [](void* contexto, const char* nombre) {
        return static_cast<GameScene*>(contexto)->solicitarCambioEscena(nombre);
    };
    servicios.actual = [](void* contexto) -> const char* {
        return static_cast<GameScene*>(contexto)->escenasJuego_.actualNombre().c_str();
    };
    servicios.cantidad = [](void* contexto) {
        return static_cast<GameScene*>(contexto)->escenasJuego_.cantidad();
    };
    servicios.nombre = [](void* contexto, int indice) -> const char* {
        return static_cast<GameScene*>(contexto)->escenasJuego_.nombre(indice).c_str();
    };
    servicios.solicitarIndice = [](void* contexto, int indice) {
        auto* escena = static_cast<GameScene*>(contexto);
        return escena->start && escena->escenasJuego_.solicitarIndice(indice);
    };
    servicios.recargar = [](void* contexto) {
        auto* escena = static_cast<GameScene*>(contexto);
        return escena->start && escena->escenasJuego_.recargar();
    };
    servicios.actualId = [](void* contexto) -> const char* {
        return static_cast<GameScene*>(contexto)->escenasJuego_.actualId().c_str();
    };
    servicios.actualIndice = [](void* contexto) {
        return static_cast<GameScene*>(contexto)->escenasJuego_.actualIndice();
    };
    servicios.existe = [](void* contexto, const char* nombre) {
        return static_cast<GameScene*>(contexto)->escenasJuego_.existe(nombre);
    };
    servicios.llevarObjeto = [](void* contexto, void* objeto) {
        return static_cast<GameScene*>(contexto)->llevarObjetoAEscena(
            static_cast<GameObject*>(objeto));
    };
    servicios.mantenerObjeto = [](void* contexto, void* objeto, bool mantener) {
        return static_cast<GameScene*>(contexto)->mantenerObjetoEntreEscenas(
            static_cast<GameObject*>(objeto), mantener);
    };
    servicios.esPersistente = [](void* contexto, const void* objeto) {
        return static_cast<GameScene*>(contexto)->esObjetoPersistente(
            static_cast<const GameObject*>(objeto));
    };
    servicios.mantenerUnico = [](void* contexto, void* objeto,
                                 const char* clave) {
        return clave && static_cast<GameScene*>(contexto)
                            ->mantenerObjetoUnicoEntreEscenas(
                                static_cast<GameObject*>(objeto), clave, false);
    };
    servicios.mantenerUnicoOpciones = [](void* contexto, void* objeto,
                                         const char* clave,
                                         bool reemplazarCopiasPorNombre) {
        return clave && static_cast<GameScene*>(contexto)
                            ->mantenerObjetoUnicoEntreEscenas(
                                static_cast<GameObject*>(objeto), clave,
                                reemplazarCopiasPorNombre);
    };
    MotorScript::inyectarEscenasScript(&servicios);
    // El servidor de la partida tambien puede pedir el cambio.
    FunshiRed::RedScripts::global().fijarPedirEscena(
        [this](const std::string& nombre) { return solicitarCambioEscena(nombre); });
}

void GameScene::prepararEscenaCargadaJuego(int camaraActivaId, bool preservarEstado) {
    if (editorController) editorController->registerSceneRigidBodies();
    // Primero se quitan los inspectores: apuntan a objetos que ya no existen.
    if (managerGUI) managerGUI->removeSettingsGUI();
    if (selecteableGUI) {
        selecteableGUI->bindScene(sceneRegistry.get(), editorController.get(),
                                   &events, preservarEstado);
        selecteableGUI->setReturnableEntity(nullptr);
    }
    if (camaras_) {
        camaras_->limpiarCacheCamaraActiva();
        camaras_->reiniciarContadorCamaras();
    }
    setActiveCameraById(camaraActivaId);
    getGameObjectsScene();
}

bool GameScene::cargarEscenaJuego(const CatalogoEscenasJuego::Escena& escena) {
    if (!sceneSerializer || !archivosEscenaExisten(escena)) return false;
    const auto guardCarga =
        RastreadorCambiosEscena::guardCargaDe(rastreadorCambios_.get());
    if (interfazJuego_) interfazJuego_->limpiarEstadoSimulacion();
    herramientaCanvas_.reiniciar();
    herramientaCanvas3D_.reiniciar();
    if (sceneRenderer) sceneRenderer->limpiarCachesEscena();
    sceneSerializer->load(escena.rutaBBDD, escena.rutaDir);
    // Como al abrirla en el editor: el manifiesto de assets manda sobre las
    // rutas del .db (en el juego exportado no hay manifiesto).
    const std::string sufijo = "BBDDObjetos.txt";
    const std::string& ruta = escena.rutaBBDD;
    if (ruta.size() > sufijo.size() &&
        ruta.compare(ruta.size() - sufijo.size(), sufijo.size(), sufijo) == 0) {
        ManifiestoAssets::cargar(ruta.substr(0, ruta.size() - sufijo.size()) +
                                     "SceneAssets.json",
                                 getGameObjectsScene());
    }
    prepararEscenaCargadaJuego(escena.camaraActivaId);
    limpiarDirtyEscena();
    if (assetManager) assetManager->clearUnusedMeshes();
    if (textureManager) textureManager->clearUnusedTextures();
    return true;
}

void GameScene::aplicarCambioEscenaPendiente() {
    if (!escenasJuego_.hayPendiente()) return;
    const std::string id = escenasJuego_.tomarPendiente();
    const CatalogoEscenasJuego::Escena* encontrada =
        CatalogoEscenasJuego::porId(escenasJuego_.catalogo(), id);
    if (!start || !encontrada) return;
    const CatalogoEscenasJuego::Escena destino = *encontrada;
    const std::string anterior = escenasJuego_.actualNombre();

    // Los scripts de la escena que se deja se enteran antes de su onStop.
    AvisosEscenaScript::Datos aviso;
    aviso.aviso = AvisosEscenaScript::Aviso::DescargarEscena;
    aviso.escena = anterior;
    aviso.otra = destino.nombre;
    AvisosEscenaScript::global().emitir(aviso);
    {
        EventosScript::Datos ev;
        ev.nombre = EventosScript::kEscenaDescargada;
        ev.datos = anterior;
        EventosScript::global().emitirMotor(ev);
    }

    // Lo que llega por red mientras carga espera a los scripts nuevos.
    FunshiRed::RedScripts::global().empezarCargaEscena();

    // Extraer instancias vivas (y sus subarboles) marcadas como persistentes o
    // pasadas para llevar a la escena destino ANTES de detener/vaciar la escena
    // saliente, conservando componentes, hijos y estado vivo de sus scripts.
    struct SubarbolTransferido {
        std::vector<std::unique_ptr<GameObject>> objetos;
    };
    std::vector<SubarbolTransferido> transferidos;
    std::vector<ObjetoRetenido> persistentesConservados;
    std::vector<PersistenteUnico> unicosConservados;
    GameObject* camaraTransferida = nullptr;
    if (sceneRegistry) {
        GameObject* raizEscena = sceneRegistry->getRoot();
        std::unordered_set<const GameObject*> conjuntoTransferir;
        std::vector<GameObject*> ordenCandidatos;
        auto agregarCandidato = [&](GameObject* go) {
            if (!go || go == raizEscena || !sceneRegistry->contains(go)) return;
            if (conjuntoTransferir.insert(go).second) ordenCandidatos.push_back(go);
        };
        for (const PersistenteUnico& u : persistentesUnicosEscena_) {
            if (u.objeto && u.objeto != raizEscena &&
                sceneRegistry->resolver(u.handle) == u.objeto) {
                unicosConservados.push_back(u);
            }
        }
        for (const ObjetoRetenido& r : objetosPersistentesEscena_) {
            if (r.objeto && r.objeto != raizEscena &&
                sceneRegistry->resolver(r.handle) == r.objeto) {
                persistentesConservados.push_back(r);
                agregarCandidato(r.objeto);
            }
        }
        for (const ObjetoRetenido& r : objetosALlevarEscena_) {
            if (sceneRegistry->resolver(r.handle) == r.objeto) agregarCandidato(r.objeto);
        }

        GameObject* camaraActivaObj =
            camaras_ ? camaras_->getActiveCameraObject() : nullptr;
        for (GameObject* go : ordenCandidatos) {
            if (esDescendienteDeAlguno(go, conjuntoTransferir)) continue;
            if (camaraActivaObj && subarbolContiene(go, camaraActivaObj))
                camaraTransferida = camaraActivaObj;
            quitarRigidBodiesDeSubarbol(go, phisics.get());
            SubarbolTransferido item;
            item.objetos = sceneRegistry->takeSubtree(go);
            if (!item.objetos.empty()) transferidos.push_back(std::move(item));
        }
    }
    objetosALlevarEscena_.clear();
    objetosPersistentesEscena_.clear();
    persistentesUnicosEscena_.clear();

    // Los scripts de la escena que se deja reciben onStop y los sonidos se
    // cortan, igual que al terminar la partida. Los objetos ya extraidos no
    // pasan por onStop y conservan sus variables y oyentes de escena.
    limpiarRuntimeSimulacion(false);
    bool cargada = false;
    if (destino.id == escenasJuego_.inicioId() && snapshotSimulacionDisponible())
        cargada = restaurarSnapshotSimulacion();
    if (!cargada) cargada = cargarEscenaJuego(destino);
    if (cargada) {
        // Descartar copias de disco/snapshot de objetos registrados con
        // mantenerUnico antes de restaurar los persistentes y antes de compilar
        // o ejecutar onStart() sobre duplicados.
        if (sceneRegistry && editorController && !unicosConservados.empty()) {
            const auto guardCarga =
                RastreadorCambiosEscena::guardCargaDe(rastreadorCambios_.get());
            for (const PersistenteUnico& u : unicosConservados) {
                if (u.reemplazarCopiasPorNombre && !u.nombreOriginal.empty()) {
                    std::vector<GameObject*> aBorrar;
                    if (auto* lista = sceneRegistry->getGameObjects();
                        lista && !lista->isEmpty()) {
                        for (auto* nodo = lista->first(); nodo;
                             nodo = (nodo != lista->last()) ? lista->next(nodo)
                                                            : nullptr) {
                            GameObject* cand = nodo->getElement();
                            if (cand && cand != sceneRegistry->getRoot() &&
                                cand->getName() == u.nombreOriginal) {
                                aBorrar.push_back(cand);
                            }
                        }
                    }
                    for (GameObject* cand : aBorrar) {
                        if (sceneRegistry->contains(cand)) {
                            editorController->deleteGameObject(cand);
                        }
                    }
                    continue;
                }
                if (u.escenaOrigenId != destino.id || u.idOriginal <= 0) continue;
                GameObject* duplicado = sceneRegistry->getObjectByID(u.idOriginal);
                if (duplicado && duplicado != sceneRegistry->getRoot()) {
                    editorController->deleteGameObject(duplicado);
                }
            }
        }
        if (sceneRegistry && !transferidos.empty()) {
            for (SubarbolTransferido& item : transferidos) {
                GameObject* restaurado = sceneRegistry->restoreSubtree(
                    std::move(item.objetos), sceneRegistry->getRoot());
                if (restaurado) {
                    refrescarRigidBodiesDeSubarbol(restaurado, editorController.get());
                }
            }
            for (const ObjetoRetenido& r : persistentesConservados) {
                if (r.objeto && sceneRegistry->resolver(r.handle) == r.objeto)
                    objetosPersistentesEscena_.push_back(r);
            }
            for (const PersistenteUnico& u : unicosConservados) {
                if (u.objeto && sceneRegistry->resolver(u.handle) == u.objeto)
                    persistentesUnicosEscena_.push_back(u);
            }
            if (camaraTransferida && sceneRegistry->contains(camaraTransferida)) {
                setActiveCamera(camaraTransferida);
            }
            getGameObjectsScene();
        }
        escenasJuego_.fijarActual(destino.id);
        std::cout << "[escena] juego en la escena '" << destino.nombre << "'\n";

        // Inicializar la escena destino de inmediato antes del render de este
        // frame: servicios, audio, carga en lote de scripts cacheados, pase de
        // onStart() y recoleccion de HUD, evitando el salto visual de 1 frame.
        avisoCargaPendiente_ = true;
        escenaAnteriorAviso_ = anterior;
        inicializarSimulacionEscena(true);
        aplicarPropiedadesEscena();
        if (!compiladorScripts_.enCurso() && compiladorScripts_.colaVacia()) {
            ejecutarInicioScriptsEscena();
            MotorScript::procesarPeticionesObjetos();
            avisarEscenaCargadaSiCorresponde();
            // Objetos creados o activados durante onStart()/alCargarEscena y
            // persistentes cuya visibilidad cambio deben completar inicio y
            // onEnable()/onDisable() antes de construir y renderizar la UI.
            MotorScript::procesarPeticionesObjetos();
            ejecutarInicioScriptsEscena();
            sincronizarScriptsActivosEscena();
            MotorScript::procesarPeticionesObjetos();
        }
        actualizarInterfazNativa();
        cambiandoEscena_ = false;
        previousStart = true;
        return;
    } else {
        std::cerr << "[escena] no se pudo cargar la escena '" << destino.nombre
                  << "'\n";
    }
    cambiandoEscena_ = true;
    avisoCargaPendiente_ = true;
    escenaAnteriorAviso_ = anterior;
    previousStart = false;
}

void GameScene::avisarEscenaCargadaSiCorresponde() {
    // Cuando no queda nada por compilar, el recorrido de este frame ya llamo
    // a onStart de todos los scripts de la escena.
    if (!avisoCargaPendiente_ || compiladorScripts_.enCurso() ||
        !compiladorScripts_.colaVacia())
        return;
    avisoCargaPendiente_ = false;
    AvisosEscenaScript::Datos aviso;
    aviso.aviso = AvisosEscenaScript::Aviso::CargarEscena;
    aviso.escena = escenasJuego_.actualNombre();
    aviso.otra = escenaAnteriorAviso_;
    escenaAnteriorAviso_.clear();
    AvisosEscenaScript::global().emitir(aviso);
    {
        EventosScript::Datos ev;
        ev.nombre = EventosScript::kEscenaCargada;
        ev.datos = aviso.escena;
        EventosScript::global().emitirMotor(ev);
    }
    // Recien ahora los scripts nuevos tienen sus oyentes de red.
    FunshiRed::RedScripts::global().terminarCargaEscena();
}
