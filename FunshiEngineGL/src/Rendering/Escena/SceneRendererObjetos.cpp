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
#include "SceneRendererDetalle.h"
#include "../Estadisticas/EstadisticasCuadro.h"
#include "DescarteObjetos.h"
#include "LoteEstatico.h"
#include "OrdenDibujo.h"
#include "../Mallas/VistaClusteres.h"
#include "../../Objetos/Componentes/Efectos/AnimadorEsqueletico.h"
#include "../../Objetos/Componentes/Efectos/AnimadorTransform.h"
#include "../../Objetos/Componentes/RigidBody/RigidBody.h"
#include "../../Objetos/Componentes/Scripting/Script.h"

#include <array>
#include <cmath>
#include <unordered_map>
#include "../../Configuracion/ConfigRendimiento.h"

namespace {

bool objetoEstaticoElegibleParaLote(GameObject* obj, const Mesh* malla) {
    if (!obj || !malla || malla->isEmpty() || !malla->hasNormals() || malla->hasSkinning() ||
        malla->revisionGeometria > 0u) {
        return false;
    }
    if (malla->indices.size() / 3 > Rendering::CacheLotesEstaticos::kMaxTriangulosPieza) {
        return false;
    }
    if (obj->getComponent<AnimadorEsqueletico>() || obj->getComponent<AnimadorTransform>()) {
        return false;
    }
    if (const RigidBody* rb = obj->getComponent<RigidBody>(); rb && rb->masa() > 0.0f) {
        return false;
    }
    for (Entity* cur = obj; cur != nullptr; cur = cur->getParentEntity()) {
        if (auto* go = dynamic_cast<GameObject*>(cur)) {
            if (go->getComponent<Script>()) return false;
        }
    }
    return true;
}

}  // namespace

// Recta guia del objeto seleccionado (teclas X/Y/Z): la recta sobre la que
void SceneRenderer::dibujarGuiaEje(const FrameContext& ctx,
                                   const float camaraMundo[3]) {
    if (ctx.guiaEje < GuiaEje::kEjeX || ctx.guiaEje > GuiaEje::kEjeZ) return;
    GameObject* object = ctx.selectedObject;
    if (!object) return;

    Transform* transform = object->getGlobalTransform();
    if (!transform) return;

    float modelArr[16];
    buildMatrixFromTransform(transform, modelArr);

    GuiaEje::Eje eje;
    if (!GuiaEje::calcularEje(modelArr, ctx.guiaEje,
                              ctx.guiaCoordenadasGlobales, &eje))
        return;

    // El color del eje se mide contra el color de la grilla (misma regla que
    // sus ejes): si no, la guia se pierde sobre una grilla de su mismo color.
    float color[4];
    float referencia[3];
    if (colorReferenciaGuia(ctx, referencia)) {
        GuiaEje::colorEfectivo(ctx.guiaEje, referencia, color);
    } else {
        GuiaEje::colorEje(ctx.guiaEje, color);
    }
    // Mismo radio que la grilla (radioDifuminado lee el perfil de apariencia),
    // asi que guia y piso se desvanecen siempre en el mismo circulo.
    // Mas subdivisiones que la grilla: la guia es mucho mas larga que una linea
    // de la grilla, asi que con los 6 trozos de aquella el degradado se veria
    // escalonado a lo largo de toda la recta.
    const Difuminado dif = Difuminado::desdeRadio(
        radioDifuminado(ctx), 24);

    LineBuilder builder;
    GuiaEje::emitir(builder, eje, camaraMundo, color, dif);
    // Geometria ya en mundo (la recta sale de la matriz global): model = null.
    lineRenderer().dibujar(builder, marcadoresBatch_, nullptr, 3.0f);
}

void SceneRenderer::prepararLucesFrame(const FrameContext& ctx) {
    if (!meshRenderer_) return;
    meshRenderer_->setLuces(ctx.lights, ctx.lightCount, ctx.globalAmbient);
}

// Pasada de sombras: la logica vive en Rendering::PasadaSombras; aqui solo se
// arma su entrada con las luces del frame y la camara activa.
void SceneRenderer::prepararSombras(const FrameContext& ctx,
                                    CameraComponent* camara) {
    if (!meshRenderer_) return;

    Rendering::PasadaSombras::Entrada entrada;
    entrada.luces = ctx.lights;
    entrada.duenos = ctx.lightOwners;
    entrada.cantidadLuces = ctx.lightCount;
    entrada.objetos = ctx.gameObjects;
    entrada.assets = ctx.assetManager;
    entrada.terrenos = ctx.modo2D ? nullptr : &terrenoRenderer_;
    entrada.framebufferAncho = ctx.framebufferWidth;
    entrada.framebufferAlto = ctx.framebufferHeight;
    if (camara) {
        const float* pos = camara->getPosition();
        if (pos) {
            entrada.hayCamara = true;
            entrada.posicionCamara = glm::vec3(pos[0], pos[1], pos[2]);
            // El frente de la camara es -Z de su vista (tercera fila de la
            // rotacion de la matriz de vista).
            float vista[16];
            camara->getViewMatrix(vista);
            const glm::vec3 frente(-vista[2], -vista[6], -vista[10]);
            if (glm::length(frente) > 1e-6f) entrada.frenteCamara = glm::normalize(frente);
        }
    }
    pasadaSombras_.ejecutar(entrada, *meshRenderer_);
}

void SceneRenderer::dibujarGameObjectsConOjo(const FrameContext& ctx,
                                             GameObject* camaraOjo,
                                             const float view[16],
                                             const float projection[16],
                                             int anchoPx, int altoPx) {
    auto* gameObjects = ctx.gameObjects;
    if (!gameObjects || gameObjects->isEmpty()) return;

    // Reglas de descarte del proyecto (Rendimiento.json). La distancia
    // maxima nunca pasa del horizonte: mas alla el shader ya descarta cada
    // pixel, asi que no dibujar esos objetos no cambia la imagen.
    const auto& cfg = ConfigRendimiento::actual().dibujado;
    Rendering::ReglasDescarte reglas;
    reglas.frustum = cfg.descarteFrustum;
    reglas.distancia = cfg.descarteDistancia;
    const float horizonte = meshRenderer_ ? meshRenderer_->horizonteFin() : 0.0f;
    reglas.distanciaMaxima = horizonte < 1.0e8f ? horizonte : 0.0f;
    if (cfg.distanciaDescarte > 0.0f)
        reglas.distanciaMaxima = reglas.distanciaMaxima > 0.0f
                                     ? std::min(reglas.distanciaMaxima, cfg.distanciaDescarte)
                                     : cfg.distanciaDescarte;
    reglas.tamanoMinimoPx = cfg.tamanoMinimoPx;
    const Rendering::DescarteObjetos descarte(glm::make_mat4(view), glm::make_mat4(projection),
                                              altoPx, reglas);
    descarte_ = &descarte;

    // Recorte por pedazos de las mallas grandes (dibujado.clusteres): la
    // camara de esta pasada, con la oclusion si esta activa.
    Rendering::VistaClusteres vistaClusteres;
    if (cfg.clusteres && meshRenderer_) {
        const glm::mat4 v = glm::make_mat4(view), p = glm::make_mat4(projection);
        vistaClusteres.frustum = Rendering::Frustum::desdeMatriz(p * v);
        vistaClusteres.camara = descarte.camara();
        vistaClusteres.perspectiva = std::fabs(p[3][3]) < 1e-6f;
        const glm::vec3 frente(-v[0][2], -v[1][2], -v[2][2]);
        if (glm::length(frente) > 1e-6f) vistaClusteres.direccionVista = glm::normalize(frente);
        vistaClusteres.carasTraseras = cfg.descarteCarasTraseras;
        vistaClusteres.margenFrustum = cfg.clusteresMargenFrustum;
        vistaClusteres.radioCercano = cfg.clusteresRadioCercano;
        vistaClusteres.seleccionado = ctx.selectedObject;
        meshRenderer_->fijarVistaClusteres(&vistaClusteres);
    }

    auto recorrer = [&](bool mallas, bool marcadores) {
        Position<GameObject*>* pos = gameObjects->first();
        while (pos && pos->getElement()) {
            dibujarObjectConOjo(ctx, pos->getElement(), camaraOjo, view, projection, mallas,
                                marcadores);
            pos = (pos != gameObjects->last()) ? gameObjects->next(pos) : nullptr;
        }
    };

    std::vector<MallaPendiente> primerPlano;
    std::vector<MallaPendiente> overlay3D;
    std::vector<Rendering::ImpostorRenderer::InstanciaPendiente> impostoresPendientes;
    pendientesPrimerPlano_ = meshRenderer_ ? &primerPlano : nullptr;
    pendientesOverlay3D_ = meshRenderer_ ? &overlay3D : nullptr;
    impostoresPendientes_ =
        (meshRenderer_ && impostorRenderer_.disponible()) ? &impostoresPendientes : nullptr;

    const bool instanciar = cfg.instanciado && meshRenderer_ && backend_.soportaInstanciado();
    const bool loteEstatico = cfg.loteEstatico && meshRenderer_ && lotesPasada_;
    bool impostoresFlushed = false;
    auto dibujarImpostores = [&]() {
        if (impostoresFlushed || !meshRenderer_ || impostoresPendientes.empty()) return;
        impostoresFlushed = true;
        const auto& calidad = ConfigRendimiento::actual().calidad;
        Rendering::ImpostorRenderer::ContextoPasada ctxImp;
        ctxImp.view = view;
        ctxImp.projection = projection;
        ctxImp.camaraMundo = descarte.camara();
        ctxImp.destinoRestaurar = destinoActual_;
        ctxImp.viewportAncho = anchoPx;
        ctxImp.viewportAlto = altoPx;
        ctxImp.instanciar = instanciar;
        ctxImp.wireframeActivo = wireframePasada_;
        ctxImp.resolucion = calidad.resolucionImpostor;
        ctxImp.vistas = calidad.vistasImpostor;

        std::vector<std::size_t> fallidos;
        const auto res = impostorRenderer_.dibujarLote(impostoresPendientes, ctxImp,
                                                       *meshRenderer_, &fallidos);
        if (res.impostoresDibujados > 0 || res.impostoresHorneados > 0) {
            Rendering::Estadisticas::global().registrarImpostores(
                res.impostoresDibujados, res.impostoresHorneados);
            Rendering::Estadisticas::global().registrarObjetoDibujado(
                res.impostoresDibujados);
        }
        // Respaldo: cualquier objeto cuyo impostor no pudo hornearse/dibujarse
        // cae a su malla 3D normal para que nunca desaparezca de la escena.
        for (std::size_t idx : fallidos) {
            if (idx >= impostoresPendientes.size()) continue;
            const auto& inst = impostoresPendientes[idx];
            if (meshRenderer_->intentarRenderMesh(inst.objeto, inst.malla, inst.modelo,
                                                  view, projection, ctx.deltaTime,
                                                  inst.distanciaLejana, 0)) {
                Rendering::Estadisticas::global().registrarObjetoDibujado();
            }
        }
    };

    if ((!cfg.ordenarObjetos && !instanciar && !loteEstatico) || !meshRenderer_) {
        if (meshRenderer_) {
            recorrer(true, false);
            dibujarImpostores();
            recorrer(false, true);
        } else {
            recorrer(true, true);
        }
    } else {
        // Se juntan las mallas visibles del cuadro. Con el orden prendido se
        // ordenan (opacos cerca primero y por material, transparentes al
        // final de atras hacia adelante); con el instanciado, las copias
        // iguales se dibujan en una sola llamada en el lugar de la primera.
        // Los marcadores de depuracion van despues de todas las mallas.
        // Oclusion: con la profundidad de un cuadro anterior se descartan, al
        // juntar, las mallas tapadas; despues de los opacos de este cuadro se
        // captura la profundidad nueva.
        const bool conOclusion = cfg.oclusion && destinoPasada_ && gestorShaders_;
        if (conOclusion) {
            if (!oclusion_) oclusion_ = std::make_unique<Rendering::OclusionHiZ>(backend_);
            oclusion_->empezarPasada(glm::make_mat4(view), glm::make_mat4(projection));
            vistaClusteres.oclusion = oclusion_.get();
        }
        std::vector<MallaPendiente> pendientes;
        pendientes_ = &pendientes;
        recorrer(true, false);
        pendientes_ = nullptr;

        // Material de cada region de cada malla, resuelto una sola vez por
        // objeto en la pasada: lo usan el orden, el instanciado, el lote
        // estatico y el dibujo.
        std::vector<const IMaterial*> materialesPasada;
        std::vector<std::size_t> inicioMateriales(pendientes.size(), 0);
        materialesPasada.reserve(pendientes.size());
        for (std::size_t i = 0; i < pendientes.size(); ++i) {
            inicioMateriales[i] = materialesPasada.size();
            meshRenderer_->resolverMateriales(pendientes[i].objeto, pendientes[i].malla,
                                              materialesPasada);
        }
        auto materialesDe = [&](std::size_t i) -> const IMaterial* const* {
            return materialesPasada.data() + inicioMateriales[i];
        };

        std::vector<std::uint8_t> transparente(pendientes.size(), 0);
        std::vector<std::size_t> orden(pendientes.size());
        for (std::size_t i = 0; i < pendientes.size(); ++i) {
            orden[i] = i;
            transparente[i] = meshRenderer_->esTransparente(pendientes[i].objeto,
                                                            pendientes[i].malla, materialesDe(i))
                                  ? 1
                                  : 0;
        }
        if (cfg.ordenarObjetos) {
            std::vector<Rendering::ClaveDibujo> claves;
            claves.reserve(pendientes.size());
            for (std::size_t i = 0; i < pendientes.size(); ++i) {
                const MallaPendiente& p = pendientes[i];
                Rendering::ClaveDibujo clave;
                clave.transparente = transparente[i] != 0;
                clave.distancia = p.distanciaCentro;
                clave.material = meshRenderer_->materialPrincipal(p.objeto, p.malla, materialesDe(i));
                clave.indice = i;
                claves.push_back(clave);
            }
            Rendering::ordenarDibujos(claves);
            for (std::size_t k = 0; k < claves.size(); ++k) orden[k] = claves[k].indice;
        }

        std::vector<std::vector<std::size_t>> grupos;
        if (instanciar) {
            std::vector<Rendering::ClaveInstancia> claves(orden.size());
            for (std::size_t k = 0; k < orden.size(); ++k) {
                const MallaPendiente& p = pendientes[orden[k]];
                Rendering::ClaveInstancia& c = claves[k];
                c.candidata = !transparente[orden[k]] && p.objeto != ctx.selectedObject &&
                              meshRenderer_->puedeInstanciar(p.malla);
                if (!c.candidata) continue;
                c.malla = p.malla;
                c.firmaMaterial =
                    meshRenderer_->firmaMateriales(p.objeto, p.malla, materialesDe(orden[k]));
                c.espejada = glm::determinant(glm::mat3(glm::make_mat4(p.modelo))) < 0.0f;
                c.nivelDetalle = p.nivelDetalle;
            }
            grupos = Rendering::agruparInstancias(claves);
        } else {
            grupos.reserve(orden.size());
            for (std::size_t k = 0; k < orden.size(); ++k) grupos.push_back({k});
        }

        bool capturada = !conOclusion;
        auto capturar = [&]() {
            if (capturada) return;
            capturada = true;
            oclusion_->capturar(*gestorShaders_, *destinoPasada_, anchoPasada_, altoPasada_);
        };

        // Lote estatico (dibujado.loteEstatico): combina en espacio mundo las
        // piezas estaticas opacas no instanciadas que comparten celda y material.
        std::vector<std::uint8_t> enLoteEstatico(pendientes.size(), 0);
        Rendering::CacheLotesEstaticos::Resultado resultadoLotes;
        if (loteEstatico) {
            std::vector<Rendering::PiezaLoteEstatico> candidatas;
            std::unordered_map<Rendering::ClaveLoteEstatico, int,
                               Rendering::HashClaveLoteEstatico>
                conteoBucket;
            std::vector<std::size_t> piezasPorObjeto(pendientes.size(), 0);
            std::vector<std::size_t> inicioObjeto(pendientes.size(), 0);

            for (const std::vector<std::size_t>& grupo : grupos) {
                if (grupo.size() != 1) continue;
                const std::size_t idx = orden[grupo.front()];
                const MallaPendiente& p = pendientes[idx];
                if (transparente[idx] || p.objeto == ctx.selectedObject || p.nivelDetalle != 0) {
                    continue;
                }
                if (!objetoEstaticoElegibleParaLote(p.objeto, p.malla)) continue;

                const int prio = p.objeto->getComponent<Model>()
                                     ? static_cast<int>(p.objeto->getComponent<Model>()->prioridadRender())
                                     : 0;
                std::uint8_t flags = 0u;
                if (p.malla->hasUvs()) flags |= 1u;
                if (p.malla->hasTangents()) flags |= 2u;
                if (!p.malla->uvs2.empty() && p.malla->uvs2.size() == p.malla->vertices.size()) {
                    flags |= 4u;
                }

                inicioObjeto[idx] = candidatas.size();
                const IMaterial* const* materialesObjeto = materialesDe(idx);
                auto agregarSub = [&](unsigned int ini, unsigned int cant,
                                      const std::string& nomMat, const IMaterial* material) {
                    if (cant < 3) return;
                    Rendering::PiezaLoteEstatico pieza;
                    pieza.indiceOrigen = idx;
                    pieza.idObjeto = p.objeto->getId();
                    pieza.malla = p.malla;
                    pieza.indiceInicio = ini;
                    pieza.indiceCantidad = cant;
                    pieza.nombreMaterial = nomMat;
                    pieza.firmaMaterial = meshRenderer_->firmaMaterialResuelto(p.objeto, material);
                    std::copy(p.modelo, p.modelo + 16, pieza.modelo);
                    pieza.centroMundo = p.centroMundo;
                    pieza.distanciaLejana = p.distanciaLejana;
                    pieza.prioridadRender = prio;

                    Rendering::ClaveLoteEstatico clave;
                    clave.celdaX =
                        static_cast<int>(std::floor(pieza.centroMundo.x /
                                                    Rendering::CacheLotesEstaticos::kTamCelda));
                    clave.celdaZ =
                        static_cast<int>(std::floor(pieza.centroMundo.z /
                                                    Rendering::CacheLotesEstaticos::kTamCelda));
                    clave.firmaMaterial = pieza.firmaMaterial;
                    clave.prioridadRender = prio;
                    clave.flagsAtributos = flags;
                    ++conteoBucket[clave];
                    candidatas.push_back(std::move(pieza));
                    ++piezasPorObjeto[idx];
                };

                if (p.malla->subMallas.empty()) {
                    agregarSub(0u, static_cast<unsigned int>(p.malla->indices.size()), "",
                               materialesObjeto[0]);
                } else {
                    for (std::size_t r = 0; r < p.malla->subMallas.size(); ++r) {
                        const SubMalla& sm = p.malla->subMallas[r];
                        agregarSub(sm.indiceInicio, sm.indiceCantidad, sm.nombreMaterial,
                                   materialesObjeto[r]);
                    }
                }
            }

            // Aceptar un objeto solo si TODAS sus sub-mallas comparten bucket
            // con al menos otra pieza (evita doble dibujo en multi-submalla).
            std::vector<Rendering::PiezaLoteEstatico> piezasElegidas;
            piezasElegidas.reserve(candidatas.size());
            for (std::size_t idx = 0; idx < pendientes.size(); ++idx) {
                const std::size_t cnt = piezasPorObjeto[idx];
                if (cnt == 0) continue;
                bool todasCompartidas = true;
                for (std::size_t k = 0; k < cnt; ++k) {
                    const auto& pz = candidatas[inicioObjeto[idx] + k];
                    Rendering::ClaveLoteEstatico clave;
                    clave.celdaX =
                        static_cast<int>(std::floor(pz.centroMundo.x /
                                                    Rendering::CacheLotesEstaticos::kTamCelda));
                    clave.celdaZ =
                        static_cast<int>(std::floor(pz.centroMundo.z /
                                                    Rendering::CacheLotesEstaticos::kTamCelda));
                    clave.firmaMaterial = pz.firmaMaterial;
                    clave.prioridadRender = pz.prioridadRender;
                    std::uint8_t flags = 0u;
                    if (pz.malla->hasUvs()) flags |= 1u;
                    if (pz.malla->hasTangents()) flags |= 2u;
                    if (!pz.malla->uvs2.empty() &&
                        pz.malla->uvs2.size() == pz.malla->vertices.size()) {
                        flags |= 4u;
                    }
                    clave.flagsAtributos = flags;
                    if (conteoBucket[clave] < 2) {
                        todasCompartidas = false;
                        break;
                    }
                }
                if (todasCompartidas) {
                    enLoteEstatico[idx] = 1;
                    for (std::size_t k = 0; k < cnt; ++k) {
                        piezasElegidas.push_back(candidatas[inicioObjeto[idx] + k]);
                    }
                }
            }

            if (!piezasElegidas.empty()) {
                resultadoLotes = lotesPasada_->construir(
                    piezasElegidas, [this](std::uint64_t idViejo) {
                        if (meshRenderer_) meshRenderer_->descartarMallaGpu(idViejo);
                    });
                // Cualquier pieza que haya quedado suelta tras particionar vuelve
                // al flujo normal (sin duplicarse).
                for (std::size_t idxSuelto : resultadoLotes.noAgrupados) {
                    if (idxSuelto < enLoteEstatico.size()) enLoteEstatico[idxSuelto] = 0;
                }
            }
        }

        // Dibujar primero los lotes estaticos opacos (escriben profundidad antes
        // de la captura Hi-Z y de los objetos transparentes).
        if (!resultadoLotes.lotes.empty()) {
            static constexpr float kIdentidad[16] = {
                1.0f, 0.0f, 0.0f, 0.0f,
                0.0f, 1.0f, 0.0f, 0.0f,
                0.0f, 0.0f, 1.0f, 0.0f,
                0.0f, 0.0f, 0.0f, 1.0f,
            };
            for (const Rendering::LoteEstaticoHorneado& lote : resultadoLotes.lotes) {
                if (!lote.malla || lote.indiceRepresentante >= pendientes.size()) continue;
                const MallaPendiente& rep = pendientes[lote.indiceRepresentante];
                if (meshRenderer_->intentarRenderMesh(rep.objeto, lote.malla.get(), kIdentidad,
                                                      view, projection, ctx.deltaTime,
                                                      lote.distanciaLejana, 0)) {
                    Rendering::Estadisticas::global().registrarLoteEstatico(lote.cantidadObjetos);
                    Rendering::Estadisticas::global().registrarObjetoDibujado(lote.cantidadObjetos);
                }
            }
        }

        std::vector<float> modelos;
        for (const std::vector<std::size_t>& grupo : grupos) {
            // Los impostores son opacos (recorte por alfa): se dibujan antes de
            // capturar profundidad Hi-Z y antes de los objetos transparentes.
            if (transparente[orden[grupo.front()]]) {
                dibujarImpostores();
                capturar();
            }
            const std::size_t idxPrimero = orden[grupo.front()];
            const MallaPendiente& primero = pendientes[idxPrimero];
            if (grupo.size() == 1) {
                if (enLoteEstatico[idxPrimero]) continue;
                meshRenderer_->intentarRenderMesh(primero.objeto, primero.malla, primero.modelo,
                                                  view, projection, ctx.deltaTime,
                                                  primero.distanciaLejana, primero.nivelDetalle,
                                                  materialesDe(idxPrimero));
                Rendering::Estadisticas::global().registrarObjetoDibujado();
                continue;
            }
            modelos.clear();
            float lejana = 0.0f;
            for (std::size_t k : grupo) {
                const MallaPendiente& p = pendientes[orden[k]];
                modelos.insert(modelos.end(), p.modelo, p.modelo + 16);
                lejana = (lejana < 0.0f || p.distanciaLejana < 0.0f)
                             ? -1.0f
                             : std::max(lejana, p.distanciaLejana);
            }
            meshRenderer_->renderMeshInstanciada(primero.objeto, primero.malla, modelos.data(),
                                                 static_cast<unsigned int>(grupo.size()), view,
                                                 projection, lejana, primero.nivelDetalle,
                                                 materialesDe(idxPrimero));
            for (std::size_t n = 0; n < grupo.size(); ++n)
                Rendering::Estadisticas::global().registrarObjetoDibujado();
        }
        dibujarImpostores();
        capturar();
        // La piramide sigue valida mientras se dibuja (los clusteres la
        // usan); se cierra al terminar las mallas.
        if (oclusion_) oclusion_->terminarPasada();
        recorrer(false, true);
    }
    impostoresPendientes_ = nullptr;
    pendientesPrimerPlano_ = nullptr;
    pendientesOverlay3D_ = nullptr;
    if ((!primerPlano.empty() || !overlay3D.empty()) && meshRenderer_) {
        // Proyeccion dedicada de primer plano (nearPrimerPlano corto + fovPrimerPlano)
        // para que armas/brazos nunca se corten contra la camara ni se deformen con
        // el FOV dinamico del mundo.
        float projVm[16];
        std::copy(projection, projection + 16, projVm);
        if (camaraOjo) {
            if (CameraComponent* cam = camaraOjo->getComponent<CameraComponent>()) {
                const float aspect =
                    static_cast<float>(std::max(1, anchoPx)) /
                    static_cast<float>(std::max(1, altoPx));
                cam->getViewmodelProjectionMatrix(projVm, aspect);
            }
        }
        if (!primerPlano.empty()) {
            backend_.clearDepth();
            for (const MallaPendiente& p : primerPlano) {
                meshRenderer_->intentarRenderMesh(p.objeto, p.malla, p.modelo,
                                                  view, projVm, ctx.deltaTime,
                                                  -1.0f, 0);
                Rendering::Estadisticas::global().registrarObjetoDibujado();
            }
        }
        if (!overlay3D.empty()) {
            backend_.clearDepth();
            for (const MallaPendiente& p : overlay3D) {
                meshRenderer_->intentarRenderMesh(p.objeto, p.malla, p.modelo,
                                                  view, projVm, ctx.deltaTime,
                                                  -1.0f, 0);
                Rendering::Estadisticas::global().registrarObjetoDibujado();
            }
        }
    }
    descarte_ = nullptr;
    if (meshRenderer_) meshRenderer_->fijarVistaClusteres(nullptr);
    if (limitesMalla_.size() > 4096) limitesMalla_.clear();
}

bool SceneRenderer::cajaMalla(const Mesh* malla, const float modelo[16], glm::vec3& minimo,
                              glm::vec3& maximo) {
    // Con huesos la caja de la malla en reposo no vale.
    if (!malla || malla->hasSkinning()) return false;
    auto it = limitesMalla_.find(malla);
    if (it == limitesMalla_.end() || it->second.vertices != malla->vertices.size() ||
        it->second.revision != malla->revisionGeometria) {
        ::vec3 mn, mx;
        if (!malla->computeBounds(mn, mx)) return false;
        CajaCacheMalla entrada;
        entrada.vertices = malla->vertices.size();
        entrada.revision = malla->revisionGeometria;
        entrada.minimo = glm::vec3(mn.x, mn.y, mn.z);
        entrada.maximo = glm::vec3(mx.x, mx.y, mx.z);
        it = limitesMalla_.insert_or_assign(malla, entrada).first;
    }
    Rendering::cajaEnMundo(glm::make_mat4(modelo), it->second.minimo, it->second.maximo,
                           minimo, maximo);
    return true;
}

bool SceneRenderer::descartarMalla(const FrameContext& ctx, GameObject* object,
                                   const glm::vec3& minimo, const glm::vec3& maximo) {
    if (!descarte_ || object == ctx.selectedObject) return false;
    Rendering::MotivoDescarte motivo;
    if (descarte_->descartar(minimo, maximo, motivo)) {
        Rendering::Estadisticas::global().registrarDescarte(motivo);
        return true;
    }
    if (oclusion_ && oclusion_->activa() && oclusion_->tapada(minimo, maximo)) {
        Rendering::Estadisticas::global().registrarDescarte(Rendering::MotivoDescarte::Oclusion);
        return true;
    }
    return false;
}

void SceneRenderer::dibujarObjectConOjo(const FrameContext& ctx,
                                        GameObject* object,
                                        GameObject* camaraOjo,
                                        const float view[16],
                                        const float projection[16], bool mallas,
                                        bool marcadores) {
    if (!object || !object->estaActivoEnJerarquia()) return;

    object->setTam(10);
    object->setColor(object->auxColor);

    if (mallas && object->getComponent<Transform>() != nullptr) {
        // El dibujado va siempre por el pipeline moderno (MeshRenderer: VBO/VAO
        // + shader). Si el objeto no tiene malla con normales, simplemente no
        // se dibuja (MeshRenderer lo avisa una vez por malla).
        // Todos los objetos con malla usan el componente Model; la malla se
        // resuelve via resolverDibujoModelo (que usa getGlobalTransform para
        // respetar la jerarquia padre/hijo).
        if (Model* modeloComp = object->getComponent<Model>();
            modeloComp && meshRenderer_ && ctx.assetManager) {
            const std::uint8_t capa = modeloComp->capaDibujo();
            const bool fueraDeMundo = (capa != 0u);
            const DibujoModelo dibujo =
                resolverDibujoModelo(object, *ctx.assetManager);
            glm::vec3 minimo(0.f), maximo(0.f);
            const bool conCaja =
                dibujo.valido && cajaMalla(dibujo.malla, dibujo.modelo, minimo, maximo);
            const bool descartado =
                !fueraDeMundo && conCaja && descartarMalla(ctx, object, minimo, maximo);
            if (dibujo.valido && !descartado) {
                const glm::vec3 camara = descarte_ ? descarte_->camara() : glm::vec3(0.f);
                const float lejana =
                    conCaja && descarte_ ? Rendering::distanciaMasLejana(camara, minimo, maximo)
                                         : -1.0f;
                // Optimizacion opcional por impostor 3D (cartel ortografico con
                // mapa de normales horneado sin Blender).
                const auto& calidad = ConfigRendimiento::actual().calidad;
                const Model::ModoImpostor modoImpostor = modeloComp->modoImpostor();
                bool enviadoAImpostor = false;
                if (impostoresPendientes_ && !fueraDeMundo && conCaja &&
                    (calidad.impostores || modoImpostor == Model::ModoImpostor::Siempre)) {
                    Rendering::ContextoDecisionImpostor dec;
                    dec.habilitadoGlobal = calidad.impostores;
                    dec.fraccionUmbral = calidad.fraccionImpostor;
                    dec.modoObjeto =
                        static_cast<Rendering::ModoImpostorRegla>(modoImpostor);
                    dec.tieneSkinning =
                        dibujo.malla->hasSkinning() || dibujo.malla->revisionGeometria > 0u;
                    dec.esTransparente =
                        meshRenderer_->esTransparente(object, dibujo.malla);
                    dec.fueraDeMundo = fueraDeMundo;
                    dec.seleccionado = (object == ctx.selectedObject);
                    dec.triangulos = dibujo.malla->indices.size() / 3;
                    dec.fraccionPantalla =
                        descarte_ ? descarte_->fraccionPantalla(minimo, maximo) : 1.0f;
                    if (Rendering::debeUsarImpostor(dec)) {
                        Rendering::ImpostorRenderer::InstanciaPendiente imp;
                        imp.objeto = object;
                        imp.malla = dibujo.malla;
                        imp.firmaMaterial =
                            meshRenderer_->firmaMateriales(object, dibujo.malla);
                        std::copy(dibujo.modelo, dibujo.modelo + 16, imp.modelo);
                        imp.distanciaLejana = lejana;
                        impostoresPendientes_->push_back(imp);
                        enviadoAImpostor = true;
                    }
                }
                if (!enviadoAImpostor) {
                    // Nivel de detalle por tamano en pantalla (solo para mallas que
                    // superan el umbral de LOD; el seleccionado y capas de primer
                    // plano/overlay van siempre completos).
                    int nivel = 0;
                    if (!fueraDeMundo && calidad.lod && calidad.lodAutomatico && conCaja &&
                        descarte_ && object != ctx.selectedObject &&
                        dibujo.malla->revisionGeometria == 0u &&
                        dibujo.malla->indices.size() / 3 >= Rendering::kTriangulosMinimosLod) {
                        nivel = Rendering::elegirNivelDetalle(
                            descarte_->fraccionPantalla(minimo, maximo), calidad.sesgoLod,
                            Rendering::kMaxNivelesDetalle);
                    }
                    if (capa == 1u && pendientesPrimerPlano_) {
                        MallaPendiente p;
                        p.objeto = object;
                        p.malla = dibujo.malla;
                        std::copy(dibujo.modelo, dibujo.modelo + 16, p.modelo);
                        p.distanciaLejana = -1.0f;
                        p.distanciaCentro = 0.0f;
                        p.nivelDetalle = 0;
                        pendientesPrimerPlano_->push_back(p);
                    } else if (capa >= 2u && pendientesOverlay3D_) {
                        MallaPendiente p;
                        p.objeto = object;
                        p.malla = dibujo.malla;
                        std::copy(dibujo.modelo, dibujo.modelo + 16, p.modelo);
                        p.distanciaLejana = -1.0f;
                        p.distanciaCentro = 0.0f;
                        p.nivelDetalle = 0;
                        pendientesOverlay3D_->push_back(p);
                    } else if (pendientes_) {
                        MallaPendiente p;
                        p.objeto = object;
                        p.malla = dibujo.malla;
                        std::copy(dibujo.modelo, dibujo.modelo + 16, p.modelo);
                        p.distanciaLejana = lejana;
                        const glm::vec3 centro =
                            conCaja ? (minimo + maximo) * 0.5f
                                    : glm::vec3(dibujo.modelo[12], dibujo.modelo[13], dibujo.modelo[14]);
                        p.centroMundo = centro;
                        p.distanciaCentro = glm::length(centro - camara);
                        p.nivelDetalle = nivel;
                        pendientes_->push_back(p);
                    } else {
                        meshRenderer_->intentarRenderMesh(object, dibujo.malla, dibujo.modelo, view,
                                                          projection, ctx.deltaTime, lejana, nivel);
                        Rendering::Estadisticas::global().registrarObjetoDibujado();
                    }
                }
            }
        }
    }

    if (!marcadores) return;

    if (ctx.mostrarVisualesDepuracion && object->getComponent<Light>())
        dibujarMarcadorLuz(object, ctx.apariencia);

    if (ctx.mostrarVisualesDepuracion &&
        object->getComponent<CameraComponent>() && object != camaraOjo)
        dibujarMarcadorCamara(ctx, object);

    // La visibilidad persistente es independiente del gizmo de edicion del
    // offset, que solo dibuja el collider del objeto seleccionado.
    if (ctx.mostrarVisualesDepuracion && object != camaraOjo) {
        Collider* collider = object->getComponent<Collider>();
        Transform* colliderTransform =
            collider ? collider->getTransform() : nullptr;

        const bool gizmoSeleccionado =
            collider && colliderTransform && ctx.selectedObject == object &&
            collider->getOwner() == ctx.selectedObject &&
            colliderTransform->gizmoHabilitado;
        if (collider &&
            (collider->estaVisibleEnEscena() || gizmoSeleccionado)) {
            float colorCollider[4] = {0.0f, 1.0f, 0.0f, 1.0f};
            if (ctx.apariencia) {
                AparienciaUtil::colorColliderEfectivo(
                    *ctx.apariencia, collider->tieneColorPersonalizado(),
                    collider->getColor(), colorCollider);
            } else if (collider->tieneColorPersonalizado()) {
                const float* propio = collider->getColor();
                for (int i = 0; i < 4; ++i) colorCollider[i] = propio[i];
            }
            collider->dibujarCollider(colorCollider);
        }
    }
}

void SceneRenderer::dibujarParticulas(const FrameContext& ctx, const float view[16],
                                    const float projection[16]) {
    if (!ctx.sistemaParticulas) return;
    if (ctx.sistemaParticulas->particulas().empty()) return;
    particulasRenderer_.dibujar(*ctx.sistemaParticulas, view, projection);
}

void SceneRenderer::dibujarSprites(const FrameContext& ctx, const float view[16],
                                   const float projection[16]) {
    auto* gameObjects = ctx.gameObjects;
    if (!gameObjects || gameObjects->isEmpty()) return;

    struct Entrada {
        SpriteRenderer* sprite;
        float z;
        float model[16];
    };
    std::vector<Entrada> entradas;

    Position<GameObject*>* pos = gameObjects->first();
    while (pos && pos->getElement()) {
        GameObject* object = pos->getElement();
        SpriteRenderer* sprite = object->estaActivoEnJerarquia()
                                     ? object->getComponent<SpriteRenderer>()
                                     : nullptr;
        if (sprite) {
            Transform* transform = object->getGlobalTransform();
            if (transform) {
                Entrada entrada;
                entrada.sprite = sprite;
                buildMatrixFromTransform(transform, entrada.model);
                // La traslacion en Z de la matriz mundo (indice 14, columna 3
                // del layout col-major) es la clave de orden: el sprite no
                // tiene volumen propio y su orden en pantalla lo decide el Z
                // del Transform.
                entrada.z = entrada.model[14];
                entradas.push_back(entrada);
            }
        }
        pos = (pos != gameObjects->last()) ? gameObjects->next(pos) : nullptr;
    }
    if (entradas.empty()) return;

    // Atras->adelante: el primero en dibujarse queda debajo. Con depth mask off
    // en la pasada, el que se dibuja despues siempre gana el pixel, asi que
    // este orden define el solapamiento entre sprites (stable_sort preserva el
    // orden de la jerarquia cuando varios sprites comparten Z=0).
    std::stable_sort(entradas.begin(), entradas.end(),
                     [](const Entrada& a, const Entrada& b) { return a.z < b.z; });

    // Lo que dibuja cada sprite, en orden. La region volteada se guarda por
    // sprite porque el dibujo se hace despues, por tramos.
    std::vector<Rendering::SpriteDraw> dibujos(entradas.size());
    std::vector<std::array<float, 4>> uvVolteados(entradas.size());
    std::vector<Rendering::ClaveSprite> claves(entradas.size());
    for (std::size_t i = 0; i < entradas.size(); ++i) {
        const Entrada& e = entradas[i];
        const std::string& ruta = e.sprite->getRutaTextura();
        Rendering::SpriteDraw& draw = dibujos[i];
        draw.model = e.model;
        draw.view = view;
        draw.projection = projection;
        draw.rutaTextura = ruta.empty() ? nullptr : ruta.c_str();
        draw.tint = e.sprite->getTint();
        draw.tamano = e.sprite->getTamano();
        const float* uv = e.sprite->getUvRect();
        uvVolteados[i] = {uv[2], uv[1], uv[0], uv[3]};
        draw.uvRect = e.sprite->getFlipX() ? uvVolteados[i].data() : uv;
        draw.filtroCercano = e.sprite->getFiltroCercano();

        Rendering::ClaveSprite& clave = claves[i];
        clave.rutaTextura = draw.rutaTextura;
        clave.filtroCercano = draw.filtroCercano;
        std::copy(draw.uvRect, draw.uvRect + 4, clave.uvRect);
        std::copy(draw.tint, draw.tint + 4, clave.tinte);
    }

    // Los sprites consecutivos con la misma textura, filtro, region y tinte
    // van en un solo dibujo (instanciado si el backend lo soporta); el orden
    // de rasterizacion es el mismo que dibujandolos de a uno.
    for (const Rendering::TramoDibujo& tramo : Rendering::agruparSpritesContiguos(claves))
        spriteRenderer_.dibujarLote(dibujos.data() + tramo.inicio, tramo.cantidad);
}

void SceneRenderer::dibujarTilemaps(const FrameContext& ctx,
                                    const float view[16],
                                    const float projection[16]) {
    if (!ctx.gameObjects) return;

    struct Entrada {
        Tilemap* tilemap = nullptr;
        float model[16] = {};
        float z = 0.0f;
        std::string ruta;
    };
    std::vector<Entrada> entradas;

    ListaDE<GameObject*>* gameObjects = ctx.gameObjects;
    if (!gameObjects || gameObjects->isEmpty()) return;

    Position<GameObject*>* pos = gameObjects->first();
    while (pos && pos->getElement()) {
        GameObject* object = pos->getElement();
        Tilemap* tilemap = object->estaActivoEnJerarquia()
                               ? object->getComponent<Tilemap>()
                               : nullptr;
        if (tilemap && !tilemap->mallaHorneada().isEmpty()) {
            Transform* transform = object->getGlobalTransform();
            if (transform) {
                Entrada entrada;
                entrada.tilemap = tilemap;
                buildMatrixFromTransform(transform, entrada.model);
                entrada.z = entrada.model[14];
                entrada.ruta = tilemap->rutaImagenTileset();
                entradas.push_back(std::move(entrada));
            }
        }
        pos = (pos != gameObjects->last()) ? gameObjects->next(pos) : nullptr;
    }
    if (entradas.empty()) return;

    std::stable_sort(entradas.begin(), entradas.end(),
                     [](const Entrada& a, const Entrada& b) { return a.z < b.z; });

    for (const Entrada& e : entradas) {
        Rendering::TilemapDraw draw;
        draw.id = e.tilemap->idInstancia();
        draw.revision = e.tilemap->revision();
        draw.malla = &e.tilemap->mallaHorneada();
        draw.rutaTextura = e.ruta.empty() ? nullptr : e.ruta.c_str();
        draw.model = e.model;
        draw.view = view;
        draw.projection = projection;
        draw.tint = nullptr;
        tilemapRenderer_.dibujar(draw);
    }
}
