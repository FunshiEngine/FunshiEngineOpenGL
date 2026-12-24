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
#include "../../Objetos/Componentes/Render/Model.h"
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

}  // namespace

PasadaSombras::PasadaSombras(Backend::IRenderBackend& backend)
    : backend_(backend), mapas_(backend) {}

void PasadaSombras::recogerCandidatos(const Entrada& entrada) {
    candidatos_.clear();
    const int cantidad = (entrada.luces && entrada.duenos)
                             ? std::min(entrada.cantidadLuces, LightSystem::kMaxLights)
                             : 0;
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
            g.huesos = anim->matricesHuesos().data();
            g.cantidadHuesos = static_cast<int>(anim->matricesHuesos().size());
        }

        const auto clave = std::make_pair(g.malla, g.malla->vertices.size());
        auto it = limitesMalla_.find(clave);
        if (it == limitesMalla_.end()) {
            ::vec3 mn, mx;
            if (!g.malla->computeBounds(mn, mx)) continue;
            it = limitesMalla_.emplace(clave, std::make_pair(glm::vec3(mn.x, mn.y, mn.z),
                                                             glm::vec3(mx.x, mx.y, mx.z)))
                     .first;
        }
        cajaMundo(g.modelo, it->second.first, it->second.second, g.minimo, g.maximo);
        sumar(g.minimo, g.maximo);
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

    elegidos_.assign(static_cast<std::size_t>(kMaxProyectoresSombra), ProyectorSombra());
    const ResultadoSeleccion seleccion = seleccionarProyectores(
        candidatos_.data(), static_cast<int>(candidatos_.size()), kMaxProyectoresSombra,
        centro, elegidos_.data(), hayEscena ? &escenaMin_ : nullptr,
        hayEscena ? &escenaMax_ : nullptr);

    if (seleccion.porLimite > 0) {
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
    if (!reutilizar) cache_.olvidarTodo();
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

        FirmaSombra firma;
        if (reutilizar) {
            firma = firmaDe(proyector, mapa);
            firma.agregar(cfgRend.dibujado.descarteCarasTraseras ? 1u : 0u);
            if (cache_.vigente(slot, firma)) {
                Estadisticas::global().registrarMapaSombraReutilizado(
                    proyector.esCubemap ? kCarasCubemap : 1);
                conMapa_.push_back(proyector);
                continue;
            }
        }
        dibujoCompleto_ = true;

        const int caras = proyector.esCubemap ? kCarasCubemap : 1;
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
                             proyector);
        }
        if (reutilizar && dibujoCompleto_)
            cache_.recordar(slot, firma);
        else
            cache_.olvidar(slot);
        conMapa_.push_back(proyector);
    }
    mapas_.liberarDesde(static_cast<int>(conMapa_.size()));
    cache_.olvidarDesde(static_cast<int>(conMapa_.size()));
    Estadisticas::global().sumarMallasEnSombra(static_cast<std::uint32_t>(mallasDibujadas_));

    // Vuelta al framebuffer de la ventana: el mapa es cuadrado y dejo el
    // viewport en su lado.
    backend_.bindDefaultFramebuffer();
    if (entrada.framebufferAncho > 0 && entrada.framebufferAlto > 0)
        backend_.setViewport(0, 0, entrada.framebufferAncho, entrada.framebufferAlto);

    meshRenderer.setSombras(conMapa_.data(), static_cast<int>(conMapa_.size()));
}

FirmaSombra PasadaSombras::firmaDe(const ProyectorSombra& proyector,
                                   const MapaSombras::Mapa& mapa) const {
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
        if (g.huesos) {
            // La pose cambia sola: el mapa no se puede guardar.
            firma.invalidar();
            return firma;
        }
        if (!tocaAlguna(g.minimo, g.maximo)) continue;
        firma.agregar(g.malla);
        firma.agregar(static_cast<std::uint64_t>(g.malla->vertices.size()));
        firma.agregar(static_cast<std::uint64_t>(g.malla->indices.size()));
        firma.agregar(glm::value_ptr(g.modelo), 16);
    }
    if (rendererTerrenos_) {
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
                                     const ProyectorSombra& proyector) {
    MeshRenderer::ParametrosProfundidad pase;
    pase.matrizLuz = matriz;
    pase.esCubo = proyector.esCubemap;
    pase.posicionLuz = proyector.posicionLuz;
    pase.alcance = proyector.distancia;
    for (const Geometria& g : geometria_) {
        // Lo que queda fuera del volumen de la luz no puede tapar nada.
        const bool fuera = cajaFueraDelVolumen(matriz, g.minimo, g.maximo);
        if (!g.huesos && fuera) continue;
        // Su sombra se ve aunque el objeto este fuera de camara: sigue animado.
        if (g.animador && !fuera) g.animador->marcarDibujado();
        MeshRenderer::ParametrosProfundidad paseObjeto = pase;
        paseObjeto.huesos = g.huesos;
        paseObjeto.cantidadHuesos = g.cantidadHuesos;
        if (meshRenderer.intentarRenderSombra(g.malla, glm::value_ptr(g.modelo), paseObjeto))
            ++mallasDibujadas_;
        else
            dibujoCompleto_ = false;
    }
    if (!rendererTerrenos_) return;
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
