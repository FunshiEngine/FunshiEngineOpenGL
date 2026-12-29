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
#include "GestorShaders.h"

#include "ShaderException.h"
#include "ShaderSources.h"
#include "ShaderOclusion.h"

#include "../Backend/IRenderBackend.h"

namespace Rendering {

GestorShaders::GestorShaders(Backend::IRenderBackend& backend)
    : backend_(backend) {
    registrarIncorporados();
}

void GestorShaders::registrarIncorporados() {
    // Los shaders que usa el motor. El nombre es el que pide el codigo que
    // dibuja: si dos dibujantes usan el mismo GLSL, comparten el programa.
    // Fragmentos que los shaders incorporan con #include "nombre".
    registrarFragmento("iluminacion", kFragmentoIluminacion);
    registrarShader("malla", kDefaultVertexShader, kDefaultFragmentShader);
    // Terreno (CDLOD): se ilumina igual que las mallas.
    registrarShader("terreno", kTerrenoVertexShader, kTerrenoFragmentShader);
    // Profundidad del terreno para los mapas de sombra.
    registrarShader("terreno_profundidad", kTerrenoVertexShader,
                    kTerrenoProfundidadFragmentShader);
    registrarShader("linea", kLineVertexShader, kLineFragmentShader);
    registrarShader("sprite", kSpriteVertexShader, kSpriteFragmentShader);
    registrarShader("particulas", kParticulasVertexShader, kParticulasFragmentShader);
    registrarShader("ui3d", kUI3DVertexShader, kUI3DFragmentShader);
    registrarShader("cielo", kSkyVertexShader, kSkyFragmentShader);
    registrarShader("cubemap", kCubemapVertexShader, kCubemapFragmentShader);
    // Pases de profundidad del mapa de sombras: no colorea, solo deja la
    // profundidad de la geometria vista desde la luz.
    registrarShader("profundidad", kDepthVertexShader, kDepthFragmentShader);
    // Luces puntuales: el cubemap guarda la distancia lineal a la luz.
    registrarShader("profundidad_cubo", kDepthCuboVertexShader,
                    kDepthCuboFragmentShader);
    // Resaltado del objeto seleccionado en el editor: silueta (malla y
    // sprite), distancia horizontal y borde. La copia a pantalla la usa la
    // vista a pantalla completa cuando el resaltado esta activo.
    registrarFragmento("resaltado_mascara", kFragmentoResaltadoMascara);
    registrarShader("resaltado_silueta", kDepthVertexShader,
                    kResaltadoSiluetaFragmentShader);
    registrarShader("resaltado_silueta2d", kSpriteVertexShader,
                    kResaltadoSilueta2DFragmentShader);
    registrarShader("resaltado_distancia", kPantallaCompletaVertexShader,
                    kResaltadoDistanciaFragmentShader);
    registrarShader("resaltado_borde", kPantallaCompletaVertexShader,
                    kResaltadoBordeFragmentShader);
    registrarShader("copia_pantalla", kPantallaCompletaVertexShader,
                    kCopiaPantallaFragmentShader);
    // Oclusion Hi-Z: reduce la profundidad de la escena a una imagen chica.
    registrarShader("hiz_reducir", kPantallaCompletaVertexShader,
                    kHiZReducirFragmentShader);
    // Impostores 3D: horneado ortografico (albedo + mapa de normales) y
    // dibujado en tiempo real de carteles iluminados.
    registrarShader("impostor_hornear_albedo", kImpostorHornearVertexShader,
                    kImpostorHornearAlbedoFragmentShader);
    registrarShader("impostor_hornear_normal", kImpostorHornearVertexShader,
                    kImpostorHornearNormalFragmentShader);
    registrarShader("impostor", kImpostorVertexShader, kImpostorFragmentShader);
    // Efectos de pantalla (postproceso del juego): los fragments son del
    // proyecto y comparten el vertice de pantalla completa con UV y el
    // fragmento "efecto_comun". "efecto_paso" copia la imagen sin cambios.
    registrarFragmento("efecto_comun", kFragmentoEfectoComun);
    registrarShader("efecto_paso", kEfectoVertexShader, kEfectoPasoFragmentShader);
}

void GestorShaders::registrarFragmento(const std::string& nombre,
                                        std::string fuente) {
    fragmentos_[nombre] = std::move(fuente);
}

void GestorShaders::registrarShader(const std::string& nombre,
                                     std::string vertex, std::string fragment) {
    fuentes_[nombre] = {std::move(vertex), std::move(fragment)};
}

std::shared_ptr<ShaderProgram> GestorShaders::obtener(
    const std::string& nombre) {
    const auto existente = programas_.find(nombre);
    if (existente != programas_.end()) return existente->second;

    const auto fuente = fuentes_.find(nombre);
    if (fuente == fuentes_.end())
        throw ShaderIncludeException("No hay ningun shader con el nombre: " +
                                      nombre);

    const std::string vertex =
        PreprocesadorShaders::preprocesar(fuente->second.first, fragmentos_);
    const std::string fragment =
        PreprocesadorShaders::preprocesar(fuente->second.second, fragmentos_);

    // emplace no inserta si la construccion lanza: un shader que no compila
    // no deja una entrada a medias en el mapa.
    auto programa = std::make_shared<ShaderProgram>(
        ShaderProgram::fromSource(backend_, vertex.c_str(), fragment.c_str()));
    return programas_.emplace(nombre, std::move(programa)).first->second;
}

bool GestorShaders::tiene(const std::string& nombre) const noexcept {
    return fuentes_.count(nombre) > 0;
}

void GestorShaders::invalidar() {
    programas_.clear();
}

void GestorShaders::olvidar(const std::string& nombre) {
    programas_.erase(nombre);
}

std::size_t GestorShaders::cantidadProgramas() const noexcept {
    return programas_.size();
}

}  // namespace Rendering
