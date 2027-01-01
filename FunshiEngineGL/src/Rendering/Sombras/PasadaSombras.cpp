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
#include "PasadaSombras.h"

#include <algorithm>
#include <iostream>
#include <limits>

#include <glm/gtc/type_ptr.hpp>

#include "../../Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"
#include "../Estadisticas/EstadisticasCuadro.h"
#include "../../Configuracion/ConfigRendimiento.h"
#include "../../Iluminacion/LightSystem.h"
#include "../../Objetos/Componentes/Escena/Transform.h"
#include "../../Objetos/Componentes/Efectos/AnimadorEsqueletico.h"
#include "../../Objetos/Componentes/Efectos/AnimadorTransform.h"
#include "../../Objetos/Componentes/Render/Model.h"
#include "../../Objetos/Componentes/RigidBody/RigidBody.h"
#include "../../Objetos/Componentes/Scripting/Script.h"
#include "../../Objetos/Componentes/Sombras/Sombras.h"
#include "../../Objetos/Componentes/Terreno/Terreno.h"
#include "../../Objetos/GameObject.h"
#include "../../Assets/Mallas/Mesh.h"
#include "../../Assets/Mallas/AssetManager.h"
#include "../../Iluminacion/MatrizLuz.h"
#include "../Mallas/DibujoModelo.h"
#include "../Mallas/MeshRenderer.h"
#include "../Terreno/TerrenoRenderer.h"

namespace Rendering {

namespace {

// Tipo de luz en LightData: 0 direccional, 1 punto, 2 spot.
TipoLuzProyector tipoDe(int tipoLuz) {
    if (tipoLuz == 0) return TipoLuzProyector::Direccional;
    if (tipoLuz == 2) return TipoLuzProyector::Spot;
    return TipoLuzProyector::Puntual;
}

bool objetoEstaticoParaSombra(GameObject* obj, const Mesh* malla, bool tieneHuesos) {
    if (!obj || !malla || tieneHuesos || malla->revisionGeometria > 0u) return false;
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

PasadaSombras::PasadaSombras(Backend::IRenderBackend& backend)
    : backend_(backend), mapas_(backend), mapasEstaticos_(backend) {}

void PasadaSombras::recogerCandidatos(const Entrada& entrada) {
    candidatos_.clear();
    const int cantidad = (entrada.luces && entrada.duenos) ? entrada.cantidadLuces : 0;
    for (int i = 0; i < cantidad; ++i) {
        GameObject* dueno = entrada.duenos[i];
        if (!dueno) continue;
        Sombras* ajustes = dueno->getComponent<Sombras>();
        if (!ajustes || !ajustes->estaActivado()) continue;

        const LightData& luz = entrada.luces[i];
        CandidatoProyector candidato;
        candidato.indiceLuz = i;
        candidato.posicion = glm::vec3(luz.worldPos[0], luz.worldPos[1], luz.worldPos[2]);
        candidato.direccion =
            glm::vec3(luz.direction[0], luz.direction[1], luz.direction[2]);
        candidato.tipo = tipoDe(luz.type);
        candidato.anguloSpotGrados = luz.spotCutoffDegrees;
        candidato.resolucion = ajustes->getResolucion();
        candidato.sesgo = ajustes->getSesgo();
        candidato.fuerza = ajustes->getFuerza();
        candidato.radio = ajustes->getRadio();
        candidato.distancia = ajustes->getDistancia();
        aplicarTopesProyecto(candidato, ConfigRendimiento::actual().sombras);
        candidatos_.push_back(candidato);
    }
}

bool PasadaSombras::recogerGeometria(const Entrada& entrada) {
    geometria_.clear();
    terrenos_.clear();
    bool hay = false;
    // Une una caja del mundo a la de la escena.
    auto sumar = [&](const glm::vec3& mn, const glm::vec3& mx) {
        escenaMin_ = hay ? glm::min(escenaMin_, mn) : mn;
        escenaMax_ = hay ? glm::max(escenaMax_, mx) : mx;
        hay = true;
    };
    // Caja en el mundo de una caja local transformada.
    auto cajaMundo = [](const glm::mat4& m, const glm::vec3& lmin, const glm::vec3& lmax,
                        glm::vec3& mn, glm::vec3& mx) {
        mn = glm::vec3(std::numeric_limits<float>::max());
        mx = glm::vec3(-std::numeric_limits<float>::max());
        for (int i = 0; i < 8; ++i) {
            const glm::vec3 p(m * glm::vec4((i & 1) ? lmax.x : lmin.x, (i & 2) ? lmax.y : lmin.y,
                                            (i & 4) ? lmax.z : lmin.z, 1.f));
            mn = glm::min(mn, p);
            mx = glm::max(mx, p);
        }
    };
    if (!entrada.objetos || entrada.objetos->isEmpty()) return false;
    Position<GameObject*>* pos = entrada.objetos->first();
    while (pos && pos->getElement()) {
        GameObject* objeto = pos->getElement();
        pos = (pos != entrada.objetos->last()) ? entrada.objetos->next(pos) : nullptr;
        if (!objeto->estaActivoEnJerarquia()) continue;
        const Terreno* terreno = entrada.terrenos ? objeto->getComponent<Terreno>() : nullptr;
        if (terreno && terreno->tieneDatos()) {
            if (Transform* transform = objeto->getGlobalTransform()) {
                float matriz[16];
                buildMatrixFromTransform(transform, matriz);
                GeometriaTerreno t;
                t.terreno = terreno;
                t.modelo = glm::make_mat4(matriz);
                cajaMundo(t.modelo, glm::vec3(0.f),
                          glm::vec3(terreno->ancho(), terreno->alto(), terreno->largo()),
                          t.minimo, t.maximo);
                sumar(t.minimo, t.maximo);
                terrenos_.push_back(t);
            }
        }
        Model* modelo = objeto->getComponent<Model>();
        if (!modelo) continue;
        // Las capas de primer plano (viewmodel/manos) u overlay 3D no proyectan
        // sombra en el mundo ni deben expandir los limites de la escena.
        if (modelo->capaDibujo() != 0u) continue;

        // La misma malla y la misma matriz que el dibujo normal: un objeto
        // que se ve tambien proyecta.
        Geometria g;
        float matriz[16];
        if (entrada.assets) {
            const DibujoModelo dibujo = resolverDibujoModelo(objeto, *entrada.assets);
            if (!dibujo.valido) continue;
            g.malla = dibujo.malla;
            std::copy(dibujo.modelo, dibujo.modelo + 16, matriz);
        } else {
            Transform* transform = objeto->getGlobalTransform();
            g.malla = modelo->getMesh();
            if (!transform || !g.malla) continue;
            buildMatrixFromTransform(transform, matriz);
        }
        if (!g.malla || g.malla->isEmpty()) continue;
        g.modelo = glm::make_mat4(matriz);
        if (const auto* anim = objeto->getComponent<AnimadorEsqueletico>();
            anim && anim->tienePoseValida()) {
            g.animador = anim;
            const auto& huesosSombras = anim->matricesHuesosSombras();
            g.huesos = huesosSombras.data();
            g.cantidadHuesos = static_cast<int>(huesosSombras.size());
        }

        auto it = limitesMalla_.find(g.malla);
        if (it == limitesMalla_.end() || it->second.vertices != g.malla->vertices.size() ||
            it->second.revision != g.malla->revisionGeometria) {
            ::vec3 mn, mx;
            if (!g.malla->computeBounds(mn, mx)) continue;
            CajaCacheMalla entrada;
            entrada.vertices = g.malla->vertices.size();
            entrada.revision = g.malla->revisionGeometria;
            entrada.minimo = glm::vec3(mn.x, mn.y, mn.z);
            entrada.maximo = glm::vec3(mx.x, mx.y, mx.z);
            it = limitesMalla_.insert_or_assign(g.malla, entrada).first;
        }
        cajaMundo(g.modelo, it->second.minimo, it->second.maximo, g.minimo, g.maximo);
        g.estatica = objetoEstaticoParaSombra(objeto, g.malla, g.huesos != nullptr);
        if (g.estatica) {
            sumar(g.minimo, g.maximo);
        } else {
            // Para objetos dinamicos usar su esfera envolvente (invariante a
            // rotacion) al acotar la escena direccional, evitando que un giro
            // en el sitio invalide la matriz de la luz direccional.
            const glm::vec3 c = 0.5f * (g.minimo + g.maximo);
            const float r = 0.5f * glm::length(g.maximo - g.minimo);
            sumar(c - glm::vec3(r), c + glm::vec3(r));
        }
        geometria_.push_back(g);
    }
    if (limitesMalla_.size() > 4096) limitesMalla_.clear();
    return hay;
}

void PasadaSombras::ejecutar(const Entrada& entrada, MeshRenderer& meshRenderer) {
    // Aunque no haya candidatos se sigue: los mapas anteriores se liberan y el
    // shader deja de consultar sombras de un frame que ya no existe.
    recogerCandidatos(entrada);
    mallasDibujadas_ = 0;
    rendererTerrenos_ = entrada.terrenos;
    camara_ = entrada.posicionCamara;
    const bool hayEscena = !candidatos_.empty() && recogerGeometria(entrada);

    // La direccional se encuadra donde mira la camara: el punto del plano a
    // media altura de la escena que tiene delante.
    float radioDireccional = 0.f;
    for (const CandidatoProyector& c : candidatos_)
        if (c.tipo == TipoLuzProyector::Direccional)
            radioDireccional = std::max(radioDireccional, c.radio);
    glm::vec3 centro(0.f);
    if (entrada.hayCamara) {
        const float alturaPlano =
            hayEscena ? 0.5f * (escenaMin_.y + escenaMax_.y) : entrada.posicionCamara.y;
        centro = centroSombraDireccional(entrada.posicionCamara, entrada.frenteCamara,
                                         alturaPlano, std::max(radioDireccional, 0.5f));
    }

    // Si hay mas luces con sombra que proyectores disponibles, priorizar las
    // direccionales primero y luego las spots/puntuales mas cercanas al foco
    // de la camara (en orden estable ante empates).
    if (static_cast<int>(candidatos_.size()) > kMaxProyectoresSombra) {
        std::stable_sort(candidatos_.begin(), candidatos_.end(),
                         [&centro](const CandidatoProyector& a, const CandidatoProyector& b) {
                             const bool aDir = a.tipo == TipoLuzProyector::Direccional;
                             const bool bDir = b.tipo == TipoLuzProyector::Direccional;
                             if (aDir != bDir) return aDir;
                             if (aDir) return false;
                             const glm::vec3 da = a.posicion - centro;
                             const glm::vec3 db = b.posicion - centro;
                             return glm::dot(da, da) < glm::dot(db, db);
                         });
    }

    elegidos_.assign(static_cast<std::size_t>(kMaxProyectoresSombra), ProyectorSombra());
    const ResultadoSeleccion seleccion = seleccionarProyectores(
        candidatos_.data(), static_cast<int>(candidatos_.size()), kMaxProyectoresSombra,
        centro, elegidos_.data(), hayEscena ? &escenaMin_ : nullptr,
        hayEscena ? &escenaMax_ : nullptr);

    // El aviso sale cuando cambia la cantidad de luces que quedan fuera, no
    // en cada cuadro.
    if (avisoLimite_.debeAvisar(seleccion.porLimite)) {
        std::cerr << "[Sombras] " << seleccion.porLimite
                  << " luz(es) con sombra quedaron fuera por el limite de mapas ("
                  << kMaxProyectoresSombra << ").\n";
    }

    // Un proyector cuyo mapa no se pudo crear no ocupa slot: si lo ocupara, el
    // shader leeria en ese slot el mapa de otra luz.
    conMapa_.clear();
    // Reutilizar un mapa cuya firma no cambio: el contenido seria identico.
    const auto& cfgRend = ConfigRendimiento::actual();
    const bool reutilizar = cfgRend.sombras.estaticasCacheadas;
    const bool puedeCopiarProf = reutilizar && backend_.soportaCopiaProfundidad();
    if (!reutilizar) {
        cache_.olvidarTodo();
        cacheEstaticas_.olvidarTodo();
    }
    auto clasificarEnVolumen = [&](const ProyectorSombra& proyector, bool& hayEst,
                                   bool& hayDin) {
        hayEst = false;
        hayDin = false;
        const int caras = proyector.esCubemap ? kCarasCubemap : 1;
        auto toca = [&](const glm::vec3& mn, const glm::vec3& mx) {
            for (int cara = 0; cara < caras; ++cara) {
                const glm::mat4& m = proyector.esCubemap ? proyector.matricesCara[cara]
                                                         : proyector.matrizLuz;
                if (!cajaFueraDelVolumen(m, mn, mx)) return true;
            }
            return false;
        };
        for (const Geometria& g : geometria_) {
            if (!g.huesos && !toca(g.minimo, g.maximo)) continue;
            if (g.estatica) hayEst = true;
            else hayDin = true;
            if (hayEst && hayDin) return;
        }
        if (!hayEst && rendererTerrenos_) {
            for (const GeometriaTerreno& t : terrenos_) {
                if (toca(t.minimo, t.maximo)) {
                    hayEst = true;
                    break;
                }
            }
        }
    };

    for (int i = 0; i < seleccion.elegidos; ++i) {
        ProyectorSombra& proyector = elegidos_[static_cast<std::size_t>(i)];
        const int slot = static_cast<int>(conMapa_.size());
        if (!mapas_.preparar(slot, proyector.resolucion, proyector.esCubemap)) {
            std::cerr << "[Sombras] No se pudo crear el mapa de sombra ("
                      << proyector.resolucion << "px).\n";
            continue;
        }
        const MapaSombras::Mapa& mapa = mapas_.mapa(slot);
        proyector.textura = mapa.textura;
        const int caras = proyector.esCubemap ? kCarasCubemap : 1;

        FirmaSombra firma;
        if (reutilizar) {
            firma = firmaDe(proyector, mapa, FiltroGeometria::Todas);
            firma.agregar(cfgRend.dibujado.descarteCarasTraseras ? 1u : 0u);
            if (cache_.vigente(slot, firma)) {
                Estadisticas::global().registrarMapaSombraReutilizado(caras);
                conMapa_.push_back(proyector);
                continue;
            }
        }
        dibujoCompleto_ = true;

        bool hayEst = false, hayDin = false;
        if (puedeCopiarProf) clasificarEnVolumen(proyector, hayEst, hayDin);
        const bool usarSplitEstatico =
            puedeCopiarProf && hayEst && hayDin &&
            mapasEstaticos_.preparar(slot, proyector.resolucion, proyector.esCubemap);

        if (usarSplitEstatico) {
            const MapaSombras::Mapa& mapaEst = mapasEstaticos_.mapa(slot);
            FirmaSombra firmaEst =
                firmaDe(proyector, mapaEst, FiltroGeometria::SoloEstaticas);
            firmaEst.agregar(cfgRend.dibujado.descarteCarasTraseras ? 1u : 0u);

            if (cacheEstaticas_.vigente(slot, firmaEst)) {
                Estadisticas::global().registrarMapaSombraEstaticoReutilizado(caras);
            } else {
                bool estaticoCompleto = true;
                for (int cara = 0; cara < caras; ++cara) {
                    if (proyector.esCubemap)
                        backend_.bindDepthTargetCuboFace(mapaEst.target, cara);
                    else
                        backend_.bindDepthTarget(mapaEst.target);
                    backend_.setDepthTestEnabled(true);
                    backend_.setDepthMask(true);
                    backend_.setDepthFunc(Backend::kDepthFuncLess);
                    backend_.clearScreen(nullptr);
                    Estadisticas::global().registrarMapaSombra();
                    dibujoCompleto_ = true;
                    dibujarGeometria(meshRenderer,
                                     proyector.esCubemap ? proyector.matricesCara[cara]
                                                         : proyector.matrizLuz,
                                     proyector, FiltroGeometria::SoloEstaticas);
                    if (!dibujoCompleto_) estaticoCompleto = false;
                }
                if (estaticoCompleto)
                    cacheEstaticas_.recordar(slot, firmaEst);
                else
                    cacheEstaticas_.olvidar(slot);
            }

            // Copiar profundidad estatica cacheada al mapa final y dibujar
            // encima solo los objetos dinamicos (sin limpiar el z-buffer).
            dibujoCompleto_ = true;
            for (int cara = 0; cara < caras; ++cara) {
                const bool copiado = backend_.copyDepthTarget(
                    mapaEst.target, mapa.target, proyector.esCubemap ? cara : -1);
                backend_.setDepthTestEnabled(true);
                backend_.setDepthMask(true);
                backend_.setDepthFunc(Backend::kDepthFuncLess);
                if (copiado) {
                    Estadisticas::global().registrarMapaSombra();
                    dibujarGeometria(meshRenderer,
                                     proyector.esCubemap ? proyector.matricesCara[cara]
                                                         : proyector.matrizLuz,
                                     proyector, FiltroGeometria::SoloDinamicas);
                } else {
                    if (proyector.esCubemap)
                        backend_.bindDepthTargetCuboFace(mapa.target, cara);
                    else
                        backend_.bindDepthTarget(mapa.target);
                    backend_.clearScreen(nullptr);
                    Estadisticas::global().registrarMapaSombra();
                    dibujarGeometria(meshRenderer,
                                     proyector.esCubemap ? proyector.matricesCara[cara]
                                                         : proyector.matrizLuz,
                                     proyector, FiltroGeometria::Todas);
                }
            }
        } else {
            cacheEstaticas_.olvidar(slot);
            for (int cara = 0; cara < caras; ++cara) {
                if (proyector.esCubemap)
                    backend_.bindDepthTargetCuboFace(mapa.target, cara);
                else
                    backend_.bindDepthTarget(mapa.target);
                backend_.setDepthTestEnabled(true);
                backend_.setDepthMask(true);
                backend_.setDepthFunc(Backend::kDepthFuncLess);
                // El destino no tiene color: limpiar solo deja la profundidad en 1.
                backend_.clearScreen(nullptr);
                Estadisticas::global().registrarMapaSombra();
                dibujarGeometria(meshRenderer,
                                 proyector.esCubemap ? proyector.matricesCara[cara]
                                                     : proyector.matrizLuz,
                                 proyector, FiltroGeometria::Todas);
            }
        }

        if (reutilizar && dibujoCompleto_)
            cache_.recordar(slot, firma);
        else
            cache_.olvidar(slot);
        conMapa_.push_back(proyector);
    }
    mapas_.liberarDesde(static_cast<int>(conMapa_.size()));
    cache_.olvidarDesde(static_cast<int>(conMapa_.size()));
    mapasEstaticos_.liberarDesde(static_cast<int>(conMapa_.size()));
    cacheEstaticas_.olvidarDesde(static_cast<int>(conMapa_.size()));
    Estadisticas::global().sumarMallasEnSombra(static_cast<std::uint32_t>(mallasDibujadas_));

    // Vuelta al framebuffer de la ventana: el mapa es cuadrado y dejo el
    // viewport en su lado.
    backend_.bindDefaultFramebuffer();
    if (entrada.framebufferAncho > 0 && entrada.framebufferAlto > 0)
        backend_.setViewport(0, 0, entrada.framebufferAncho, entrada.framebufferAlto);

    meshRenderer.setSombras(conMapa_.data(), static_cast<int>(conMapa_.size()));
}

FirmaSombra PasadaSombras::firmaDe(const ProyectorSombra& proyector,
                                   const MapaSombras::Mapa& mapa,
                                   FiltroGeometria filtro) const {
    FirmaSombra firma;
    firma.agregar(static_cast<std::uint64_t>(mapa.textura));
    firma.agregar(static_cast<std::uint64_t>(proyector.resolucion));
    firma.agregar(proyector.esCubemap ? 1u : 0u);
    firma.agregar(glm::value_ptr(proyector.posicionLuz), 3);
    firma.agregar(&proyector.distancia, 1);
    const int caras = proyector.esCubemap ? kCarasCubemap : 1;
    for (int cara = 0; cara < caras; ++cara) {
        const glm::mat4& m = proyector.esCubemap ? proyector.matricesCara[cara]
                                                 : proyector.matrizLuz;
        firma.agregar(glm::value_ptr(m), 16);
    }
    // Lo mismo que dibuja dibujarGeometria: lo que toca alguna cara.
    auto tocaAlguna = [&](const glm::vec3& mn, const glm::vec3& mx) {
        for (int cara = 0; cara < caras; ++cara) {
            const glm::mat4& m = proyector.esCubemap ? proyector.matricesCara[cara]
                                                     : proyector.matrizLuz;
            if (!cajaFueraDelVolumen(m, mn, mx)) return true;
        }
        return false;
    };
    for (const Geometria& g : geometria_) {
        if (filtro == FiltroGeometria::SoloEstaticas && !g.estatica) continue;
        if (filtro == FiltroGeometria::SoloDinamicas && g.estatica) continue;
        if (g.huesos) {
            // La pose cambia sola: el mapa no se puede guardar.
            firma.invalidar();
            return firma;
        }
        if (!tocaAlguna(g.minimo, g.maximo)) continue;
        firma.agregar(g.malla);
        firma.agregar(static_cast<std::uint64_t>(g.malla->vertices.size()));
        firma.agregar(static_cast<std::uint64_t>(g.malla->indices.size()));
        firma.agregar(g.malla->revisionGeometria);
        firma.agregar(glm::value_ptr(g.modelo), 16);
    }
    if (rendererTerrenos_ && filtro != FiltroGeometria::SoloDinamicas) {
        for (const GeometriaTerreno& t : terrenos_) {
            if (!tocaAlguna(t.minimo, t.maximo)) continue;
            firma.agregar(t.terreno);
            firma.agregar(glm::value_ptr(t.modelo), 16);
            firma.agregar(t.terreno->revisionAlturas());
            firma.agregar(t.terreno->revisionHuecos());
            // El detalle del terreno depende de donde esta la camara.
            firma.agregar(glm::value_ptr(camara_), 3);
        }
    }
    return firma;
}

void PasadaSombras::dibujarGeometria(MeshRenderer& meshRenderer, const glm::mat4& matriz,
                                     const ProyectorSombra& proyector,
                                     FiltroGeometria filtro) {
    const auto& cfgRend = ConfigRendimiento::actual();
    const bool usarLodSombra = cfgRend.calidad.lod && cfgRend.calidad.lodAutomatico;
    const bool usarInstanciado = cfgRend.dibujado.instanciado;
    const bool restringirAnim =
        cfgRend.calidad.animacionFueraDeCamara !=
        ConfigRendimiento::AnimacionFueraDeCamara::Normal;
    const float sesgo = std::max(0.5f, cfgRend.calidad.sesgoLod);
    const float d1 = 26.0f / sesgo;
    const float d2 = 55.0f / sesgo;
    const float d1Sq = d1 * d1;
    const float d2Sq = d2 * d2;
    const glm::vec3 refLod = proyector.esCubemap ? proyector.posicionLuz : camara_;

    auto elegirLod = [&](const Geometria& g) -> int {
        if (!usarLodSombra || g.huesos != nullptr) return 0;
        const glm::vec3 c = 0.5f * (g.minimo + g.maximo);
        const glm::vec3 d = c - refLod;
        const float distSq = d.x * d.x + d.y * d.y + d.z * d.z;
        if (distSq > d2Sq) return 2;
        if (distSq > d1Sq) return 1;
        return 0;
    };

    MeshRenderer::ParametrosProfundidad pase;
    pase.matrizLuz = matriz;
    pase.esCubo = proyector.esCubemap;
    pase.posicionLuz = proyector.posicionLuz;
    pase.alcance = proyector.distancia;

    // Los grupos de instancias se conservan entre caras y cuadros: se vacian
    // sin soltar la capacidad y los que quedan sin matrices no se dibujan.
    if (gruposInstanciados_.size() > 4096) gruposInstanciados_.clear();
    for (auto& par : gruposInstanciados_) par.second.clear();

    for (const Geometria& g : geometria_) {
        if (filtro == FiltroGeometria::SoloEstaticas && !g.estatica) continue;
        if (filtro == FiltroGeometria::SoloDinamicas && g.estatica) continue;
        // Lo que queda fuera del volumen de la luz no puede tapar nada.
        const bool fuera = cajaFueraDelVolumen(matriz, g.minimo, g.maximo);
        if (!g.huesos && fuera) continue;
        // Con animacionFueraDeCamara reducida/pausada, solo los esqueletos
        // cercanos a la camara mantienen su animacion activa por sombra.
        if (g.animador && !fuera) {
            if (!restringirAnim) {
                g.animador->marcarDibujado();
            } else {
                const glm::vec3 c = 0.5f * (g.minimo + g.maximo);
                const glm::vec3 d = c - camara_;
                if (d.x * d.x + d.y * d.y + d.z * d.z <= 45.0f * 45.0f) {
                    g.animador->marcarDibujado();
                }
            }
        }
        const int lod = elegirLod(g);
        if (!g.huesos && usarInstanciado && meshRenderer.puedeInstanciar(g.malla)) {
            auto& buf = gruposInstanciados_[{g.malla, lod}];
            const float* ptr = glm::value_ptr(g.modelo);
            buf.insert(buf.end(), ptr, ptr + 16);
            continue;
        }
        MeshRenderer::ParametrosProfundidad paseObjeto = pase;
        paseObjeto.huesos = g.huesos;
        paseObjeto.cantidadHuesos = g.cantidadHuesos;
        if (meshRenderer.intentarRenderSombra(g.malla, glm::value_ptr(g.modelo),
                                              paseObjeto, lod))
            ++mallasDibujadas_;
        else
            dibujoCompleto_ = false;
    }

    for (const auto& par : gruposInstanciados_) {
        const Mesh* malla = par.first.first;
        const int lod = par.first.second;
        const std::vector<float>& matrices = par.second;
        const unsigned int cantidad = static_cast<unsigned int>(matrices.size() / 16);
        if (cantidad == 0) continue;
        bool ok = false;
        if (cantidad >= 2) {
            ok = meshRenderer.intentarRenderSombraInstanciada(
                malla, matrices.data(), cantidad, pase, lod);
        } else {
            ok = meshRenderer.intentarRenderSombra(malla, matrices.data(), pase, lod);
        }
        if (ok)
            mallasDibujadas_ += static_cast<int>(cantidad);
        else
            dibujoCompleto_ = false;
    }

    if (!rendererTerrenos_ || filtro == FiltroGeometria::SoloDinamicas) return;
    for (const GeometriaTerreno& t : terrenos_) {
        if (cajaFueraDelVolumen(matriz, t.minimo, t.maximo)) continue;
        if (rendererTerrenos_->dibujarProfundidad(*t.terreno, glm::value_ptr(t.modelo), matriz,
                                                  camara_, proyector.esCubemap,
                                                  proyector.posicionLuz, proyector.distancia))
            ++mallasDibujadas_;
        else
            dibujoCompleto_ = false;
    }
}

}  // namespace Rendering
