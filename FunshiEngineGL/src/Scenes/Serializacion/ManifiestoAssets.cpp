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
#include "ManifiestoAssets.h"

#include <functional>
#include <map>

#include "ManifiestoAssetsCore.h"
#include "Objetos/Componentes/Efectos/AnimadorEsqueletico.h"
#include "Objetos/Componentes/Efectos/AnimadorTransform.h"
#include "Objetos/Componentes/Efectos/EmisorParticulas.h"
#include "Objetos/Componentes/Interfaz/InterfaceComponent.h"
#include "Objetos/Componentes/Interfaz/CanvasUI.h"
#include "Objetos/Componentes/Juego2D/Animador2D.h"
#include "Objetos/Componentes/Render/Material.h"
#include "Objetos/Componentes/Render/Model.h"
#include "Objetos/Componentes/Scripting/Script.h"
#include "Objetos/Componentes/Render/Skybox.h"
#include "Objetos/GameObject.h"

namespace {

// Fotografia los paths de asset de un GameObject (malla + 4 texturas +
// script). La malla sale del propio objeto cuando es un Modelos3D; si no,
// de su componente Model (si lo lleva). La lista de componentes es del
// objeto, no se libera aqui.
EntradaAssets recogerDeObjeto(GameObject& objeto) {
    EntradaAssets entrada;

    if (auto* modelo = objeto.getComponent<Model>())
        entrada.malla = modelo->getPath();

    auto* componentes = objeto.getComponents();
    if (componentes && !componentes->isEmpty()) {
        auto* pos = componentes->first();
        while (pos != nullptr) {
            if (Component* componente = pos->getElement(); componente != nullptr) {
                if (auto* material = dynamic_cast<Material*>(componente)) {
                    entrada.texturas[0] = material->getDiffuseMapPath();
                    entrada.texturas[1] = material->getSpecularMapPath();
                    entrada.texturas[2] = material->getNormalMapPath();
                    entrada.texturas[3] = material->getEmissionMapPath();
                } else if (auto* model = dynamic_cast<Model*>(componente)) {
                    if (entrada.malla.empty())
                        entrada.malla = model->getPath();
                } else if (auto* script = dynamic_cast<Script*>(componente)) {
                    entrada.scripts.push_back(script->getPath());
                } else if (auto* skybox = dynamic_cast<Skybox*>(componente)) {
                    entrada.caraMasX = skybox->getCaraMasX();
                    entrada.caraMenosX = skybox->getCaraMenosX();
                    entrada.caraMasY = skybox->getCaraMasY();
                    entrada.caraMenosY = skybox->getCaraMenosY();
                    entrada.caraMasZ = skybox->getCaraMasZ();
                    entrada.caraMenosZ = skybox->getCaraMenosZ();
                } else if (auto* interfaz =
                               dynamic_cast<InterfaceComponent*>(componente)) {
                    entrada.interfazHtml = interfaz->getRutaHtml();
                } else if (auto* imagen = dynamic_cast<ImagenUI*>(componente)) {
                    entrada.uiTexturas.push_back(imagen->datos().rutaTextura);
                } else if (auto* emisor =
                               dynamic_cast<EmisorParticulas*>(componente)) {
                    entrada.particulasPerfil = emisor->rutaPerfil();
                    entrada.particulasTextura = emisor->texturaParticula();
                } else if (auto* animador =
                               dynamic_cast<AnimadorTransform*>(componente)) {
                    entrada.animacionClip = animador->rutaClip();
                    if (!animador->rutaGrafoEstado().empty())
                        entrada.animacionGrafo = animador->rutaGrafoEstado();
                } else if (auto* anim2d =
                               dynamic_cast<Animador2D*>(componente)) {
                    if (!anim2d->rutaGrafoEstado().empty())
                        entrada.animacionGrafo = anim2d->rutaGrafoEstado();
                } else if (auto* animEsq =
                               dynamic_cast<AnimadorEsqueletico*>(componente)) {
                    if (!animEsq->rutaGrafoEstado().empty())
                        entrada.animacionGrafo = animEsq->rutaGrafoEstado();
                }
            }
            pos = (pos == componentes->last()) ? nullptr : componentes->next(pos);
        }
    }
    return entrada;
}

// Aplica una ruta persistida (ya absolutizada) a un solo campo: se asigna
// solo si es no vacia y difiere de la vigente. Devuelve 1 si se asigno.
int aplicarCampo(const std::string& persistida, const std::string& vigente,
                 const std::function<void(const std::string&)>& asignar) {
    std::string resolucion = ManifiestoAssetsCore::resolverRuta(persistida, vigente);
    if (resolucion == vigente)
        return 0;
    asignar(resolucion);
    return 1;
}

// Vuelca una entrada persistida (absoluta) sobre el objeto, asignando solo
// los campos que cambiaron (guarda de recargas innecesarias de malla/script).
int aplicarEnObjeto(GameObject& objeto, const EntradaAssets& entrada) {
    int cambios = 0;
    // Contador local para indices de scripts: se reinicia a 0 por cada objeto
    size_t scriptIndex = 0;

    if (auto* modelo = objeto.getComponent<Model>()) {
        cambios += aplicarCampo(entrada.malla, modelo->getPath(),
                                [modelo](const std::string& p) { modelo->setPath(p); });
    }

    auto* componentes = objeto.getComponents();
    if (componentes && !componentes->isEmpty()) {
        auto* pos = componentes->first();
        while (pos != nullptr) {
            if (Component* componente = pos->getElement(); componente != nullptr) {
                if (auto* material = dynamic_cast<Material*>(componente)) {
                    cambios += aplicarCampo(
                        entrada.texturas[0], material->getDiffuseMapPath(),
                        [material](const std::string& p) { material->setDiffuseMapPath(p); });
                    cambios += aplicarCampo(
                        entrada.texturas[1], material->getSpecularMapPath(),
                        [material](const std::string& p) { material->setSpecularMapPath(p); });
                    cambios += aplicarCampo(
                        entrada.texturas[2], material->getNormalMapPath(),
                        [material](const std::string& p) { material->setNormalMapPath(p); });
                    cambios += aplicarCampo(
                        entrada.texturas[3], material->getEmissionMapPath(),
                        [material](const std::string& p) { material->setEmissionMapPath(p); });
                } else if (auto* model = dynamic_cast<Model*>(componente)) {
                    cambios += aplicarCampo(entrada.malla, model->getPath(),
                                            [model](const std::string& p) { model->setPath(p); });
                } else if (auto* script = dynamic_cast<Script*>(componente)) {
                    // Match scripts by index: the nth script in the object gets the nth path from the manifest
                    // Copia local del tamanio para evitar cualquier problema de optimizacion
                    const size_t scriptCount = entrada.scripts.size();
                    if (scriptCount == 0) {
                        // No hay scripts en el manifiesto, saltamos
                    } else if (scriptIndex < scriptCount) {
                        // Verificacion defensiva exhaustiva: indice en rango [0, scriptCount-1]
                        // Usamos una variable auxiliar para evitar cualquier optimizacion
                        const size_t safeIndex = scriptIndex;
                        // Acceso seguro: usamos at() que lanza excepcion si fuera de rango
                        try {
                            const std::string& scriptPath = entrada.scripts.at(safeIndex);
                            cambios += aplicarCampo(scriptPath, script->getPath(),
                                                    [script](const std::string& p) { script->setDllPath(p); });
                            scriptIndex++;
                        } catch (const std::out_of_range&) {
                            // Si por alguna razon el indice esta fuera de rango, reseteamos y continuamos
                            scriptIndex = 0;
                        }
                    } else {
                        // Indice fuera de rango: reseteamos para el siguiente objeto
                        scriptIndex = 0;
                    }
                    // Reseteo defensivo adicional
                    if (scriptIndex >= entrada.scripts.size()) {
                        scriptIndex = 0;
                    }
                } else if (auto* skybox = dynamic_cast<Skybox*>(componente)) {
                    cambios += aplicarCampo(entrada.caraMasX, skybox->getCaraMasX(),
                                            [skybox](const std::string& p) { skybox->setCaraMasX(p); });
                    cambios += aplicarCampo(entrada.caraMenosX, skybox->getCaraMenosX(),
                                            [skybox](const std::string& p) { skybox->setCaraMenosX(p); });
                    cambios += aplicarCampo(entrada.caraMasY, skybox->getCaraMasY(),
                                            [skybox](const std::string& p) { skybox->setCaraMasY(p); });
                    cambios += aplicarCampo(entrada.caraMenosY, skybox->getCaraMenosY(),
                                            [skybox](const std::string& p) { skybox->setCaraMenosY(p); });
                    cambios += aplicarCampo(entrada.caraMasZ, skybox->getCaraMasZ(),
                                            [skybox](const std::string& p) { skybox->setCaraMasZ(p); });
                    cambios += aplicarCampo(entrada.caraMenosZ, skybox->getCaraMenosZ(),
                                            [skybox](const std::string& p) { skybox->setCaraMenosZ(p); });
                } else if (auto* interfaz =
                               dynamic_cast<InterfaceComponent*>(componente)) {
                    cambios += aplicarCampo(
                        entrada.interfazHtml, interfaz->getRutaHtml(),
                        [interfaz](const std::string& p) {
                            interfaz->setRutaHtml(p);
                        });
                } else if (auto* imagen = dynamic_cast<ImagenUI*>(componente)) {
                    if (!entrada.uiTexturas.empty()) {
                        std::string& ruta = imagen->datos().rutaTextura;
                        cambios += aplicarCampo(
                            entrada.uiTexturas.front(), ruta,
                            [&ruta](const std::string& p) { ruta = p; });
                    }
                } else if (auto* emisor =
                               dynamic_cast<EmisorParticulas*>(componente)) {
                    cambios += aplicarCampo(
                        entrada.particulasPerfil, emisor->rutaPerfil(),
                        [emisor](const std::string& p) {
                            emisor->setRutaPerfil(p);
                        });
                    cambios += aplicarCampo(
                        entrada.particulasTextura, emisor->texturaParticula(),
                        [emisor](const std::string& p) {
                            emisor->setTexturaParticula(p);
                        });
                } else if (auto* animador =
                               dynamic_cast<AnimadorTransform*>(componente)) {
                    cambios += aplicarCampo(
                        entrada.animacionClip, animador->rutaClip(),
                        [animador](const std::string& p) {
                            animador->setRutaClip(p);
                        });
                    cambios += aplicarCampo(
                        entrada.animacionGrafo, animador->rutaGrafoEstado(),
                        [animador](const std::string& p) {
                            animador->setRutaGrafoEstado(p);
                        });
                } else if (auto* anim2d =
                               dynamic_cast<Animador2D*>(componente)) {
                    cambios += aplicarCampo(
                        entrada.animacionGrafo, anim2d->rutaGrafoEstado(),
                        [anim2d](const std::string& p) {
                            anim2d->setRutaGrafoEstado(p);
                        });
                } else if (auto* animEsq =
                               dynamic_cast<AnimadorEsqueletico*>(componente)) {
                    cambios += aplicarCampo(
                        entrada.animacionGrafo, animEsq->rutaGrafoEstado(),
                        [animEsq](const std::string& p) {
                            animEsq->setRutaGrafoEstado(p);
                        });
                }
            }
            pos = (pos == componentes->last()) ? nullptr : componentes->next(pos);
        }
    }
    return cambios;
}

} // namespace

bool ManifiestoAssets::guardar(const std::string& rutaArchivo,
                               ListaDE<GameObject*>* objetos) {
    if (!objetos || objetos->isEmpty())
        return ManifiestoAssetsCore::escribirArchivo(rutaArchivo,
                                                     std::map<int, EntradaAssets>());

    std::map<int, EntradaAssets> entradas;
    auto* pos = objetos->first();
    while (pos != nullptr) {
        if (GameObject* objeto = pos->getElement(); objeto != nullptr) {
            EntradaAssets entrada = recogerDeObjeto(*objeto);
            if (!ManifiestoAssetsCore::entradaVacia(entrada)) {
                ManifiestoAssetsCore::relativizarEntrada(entrada);
                entradas[objeto->getId()] = std::move(entrada);
            }
        }
        pos = (pos == objetos->last()) ? nullptr : objetos->next(pos);
    }
    return ManifiestoAssetsCore::escribirArchivo(rutaArchivo, entradas);
}

bool ManifiestoAssets::cargar(const std::string& rutaArchivo,
                              ListaDE<GameObject*>* objetos) {
    if (!objetos || objetos->isEmpty())
        return false;

    std::map<int, EntradaAssets> entradas;
    if (!ManifiestoAssetsCore::leerArchivo(rutaArchivo, entradas))
        return false;

    int aplicados = 0;
    for (const auto& [id, persistida] : entradas) {
        GameObject* objetivo = nullptr;
        auto* pos = objetos->first();
        while (pos != nullptr) {
            if (GameObject* candidato = pos->getElement();
                candidato != nullptr && candidato->getId() == id) {
                objetivo = candidato;
                break;
            }
            pos = (pos == objetos->last()) ? nullptr : objetos->next(pos);
        }
        if (objetivo == nullptr)
            continue;

        EntradaAssets entrada = persistida;
        ManifiestoAssetsCore::absolutizarEntrada(entrada);
        aplicados += aplicarEnObjeto(*objetivo, entrada);
    }
    return aplicados > 0;
}