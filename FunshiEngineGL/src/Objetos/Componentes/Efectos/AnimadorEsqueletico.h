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
#ifndef OBJETOS_ANIMADORESQUELETICO_H
#define OBJETOS_ANIMADORESQUELETICO_H

#include "../../../Configuracion/ConfigRendimiento.h"
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <glm/glm.hpp>

#include "../../../Animacion/Esqueleto.h"
#include "../../../Animacion/EvaluadorEsqueleto.h"
#include "../../../Animacion/GrafoAnimacion.h"
#include "../Nucleo/Component.h"

// Componente de animacion esquelética (skinning GPU): reproduce los clips
// importados por Assimp en la Mesh del componente Model hermano y mantiene las
// matrices de huesos (`uBones[MAX_BONES]`) listas para MeshRenderer y sombras.
// Soporta velocidad, bucle y crossfade (blending) al cambiar de clip.
// Cuanto tiempo evalua un animador segun si se vio y el modo del proyecto
// (calidad.animacionFueraDeCamara). Visible (o modo normal): todo lo pendiente.
// Reducir: fuera de camara, una vez cada kCuadrosReducir con el tiempo
// acumulado. Pausar: fuera de camara no evalua; al volver a verse se pone al
// dia. Devuelve el tiempo a evaluar o un valor negativo si no toca.
class RitmoFueraDeCamara {
public:
    static constexpr int kCuadrosReducir = 4;
    float paso(bool visto, float deltaTime, ConfigRendimiento::AnimacionFueraDeCamara modo) noexcept {
        pendiente_ += deltaTime;
        if (visto || modo == ConfigRendimiento::AnimacionFueraDeCamara::Normal) return tomar();
        ++cuadrosSinVer_;
        if (modo == ConfigRendimiento::AnimacionFueraDeCamara::Reducir &&
            cuadrosSinVer_ % kCuadrosReducir == 0)
            return tomar();
        return -1.0f;
    }

private:
    float tomar() noexcept {
        const float t = pendiente_;
        pendiente_ = 0.0f;
        cuadrosSinVer_ = 0;
        return t;
    }
    float pendiente_ = 0.0f;
    int cuadrosSinVer_ = 0;
};

class AnimadorEsqueletico : public Component {
public:
    AnimadorEsqueletico();

    // Nombre del clip activo (vacio = primer clip disponible del esqueleto).
    const std::string& clipActivo() const noexcept { return clipActivo_; }
    void setClipActivo(const std::string& nombre);

    // Cambia de clip con transicion suave (crossfade) opcional en segundos.
    // Si duracionBlend < 0 usa `duracionBlend_` por defecto.
    void reproducirClip(const std::string& nombre, float duracionBlend = -1.0f,
                        bool bucle = true);

    float velocidad() const noexcept { return velocidad_; }
    void setVelocidad(float velocidad) noexcept;

    bool bucle() const noexcept { return bucle_; }
    void setBucle(bool bucle) noexcept { bucle_ = bucle; }

    bool reproduciendo() const noexcept { return reproduciendo_; }
    void setReproduciendo(bool reproduciendo) noexcept {
        reproduciendo_ = reproduciendo;
    }

    float duracionBlend() const noexcept { return duracionBlend_; }
    void setDuracionBlend(float segundos) noexcept;

    // Ignorar traslacion del hueso raiz (root motion): util cuando el movimiento
    // del personaje/viewmodel lo controla un script (FPS, trepar, saltar valla).
    bool ignorarRootMotion() const noexcept { return ignorarRootMotion_; }
    void setIgnorarRootMotion(bool ignorar) noexcept {
        ignorarRootMotion_ = ignorar;
        dibujado_ = true;
    }

    // Huesos (y su subarbol) ocultos en la pasada principal de camara
    // (ej. "cabeza,cuello" para primera persona sin duplicar el .glb).
    const std::vector<std::string>& huesosOcultos() const noexcept {
        return huesosOcultos_;
    }
    std::string huesosOcultosTexto() const;
    void setHuesosOcultos(const std::string& listaComas);
    void setHuesosOcultos(std::vector<std::string> lista);

    // Si es false (por defecto), la pasada de sombras sigue usando el cuerpo
    // completo aunque haya huesos ocultos en camara.
    bool ocultarHuesosEnSombras() const noexcept {
        return ocultarHuesosEnSombras_;
    }
    void setOcultarHuesosEnSombras(bool ocultar) noexcept {
        ocultarHuesosEnSombras_ = ocultar;
        dibujado_ = true;
    }

    float tiempoActual() const noexcept { return tiempoActual_; }
    void reiniciar() noexcept;

    // Diagrama de estados opcional (.animgraph.json).
    const std::string& rutaGrafoEstado() const noexcept { return rutaGrafoEstado_; }
    void setRutaGrafoEstado(const std::string& ruta);
    void setGrafoEnMemoria(std::shared_ptr<const GrafoAnimacion> grafo);
    const std::shared_ptr<const GrafoAnimacion>& grafo() const noexcept {
        return grafo_;
    }
    const std::string& errorGrafo() const noexcept { return errorGrafo_; }
    void recargarGrafoEstado();

    MaquinaEstadosAnimacion& maquinaEstados() noexcept { return maquina_; }
    const MaquinaEstadosAnimacion& maquinaEstados() const noexcept {
        return maquina_;
    }

    void setParamBool(const std::string& nombre, bool valor) {
        maquina_.setBool(nombre, valor);
    }
    void setParamInt(const std::string& nombre, int valor) {
        maquina_.setInt(nombre, valor);
    }
    void setParamFloat(const std::string& nombre, float valor) {
        maquina_.setFloat(nombre, valor);
    }
    void dispararTrigger(const std::string& nombre) {
        maquina_.dispararTrigger(nombre);
    }
    std::string nombreEstadoActual() const {
        return maquina_.nombreEstadoActual();
    }

    // Matrices finales de skinning (uBones[0..N-1]) evaluadas para el frame.
    const std::vector<glm::mat4>& matricesHuesos() const noexcept {
        return matricesHuesos_;
    }
    // Matrices para la pasada de sombras: conserva los huesos ocultos si
    // `ocultarHuesosEnSombras_` es false (sombras de cuerpo completo en FPS).
    const std::vector<glm::mat4>& matricesHuesosSombras() const noexcept {
        if (!ocultarHuesosEnSombras_ && !matricesHuesosCompletas_.empty()) {
            return matricesHuesosCompletas_;
        }
        return matricesHuesos_;
    }
    bool tienePoseValida() const noexcept { return !matricesHuesos_.empty(); }

    // Matriz en espacio local del modelo de un hueso evaluado (sin offsetMatrix),
    // util para sockets de armas/accesorios y hitboxes ligadas a huesos.
    bool obtenerMatrizHueso(const std::string& nombreHueso,
                            glm::mat4& outMatrizModelo) const noexcept;

    // La llaman la pasada principal y la de sombras cuando dibujan la malla:
    // con calidad.animacionFueraDeCamara, un animador que no se dibujo en el
    // ultimo cuadro se actualiza menos o se pausa.
    void marcarDibujado() const noexcept { dibujado_ = true; }

    // Evalua las matrices sobre un esqueleto dado sin depender del componente
    // Model (util para pruebas headless o inicializacion explicita).
    void evaluar(const DatosEsqueleto& esqueleto, float deltaTime);

    // Igual que evaluar(const DatosEsqueleto&, float), pero conserva entre
    // llamadas los datos derivados del esqueleto (canal de cada nodo por clip,
    // nodo raiz, indice del clip, mapa de huesos y mascara de huesos ocultos)
    // mientras se evalue el mismo objeto `esqueleto`, que no debe modificarse
    // mientras tanto. Con otro esqueleto, o si el anterior se destruyo, los
    // vuelve a calcular. Con `esqueleto` nulo no hace nada.
    void evaluar(const std::shared_ptr<const DatosEsqueleto>& esqueleto,
                 float deltaTime);

    void onLoaded(GameObject& owner) override;
    void onUpdate(GameObject& owner, float deltaTime) override;

protected:
    void serializeComponent(std::ostream* file) override;
    void deserializeComponent(std::istream* file) override;

private:
    // Indice de clip resuelto para un nombre sobre el esqueleto conservado.
    struct IndiceClipCacheado {
        std::string nombre;
        int indice = -1;
        bool valido = false;
    };

    int resolverIndiceClip(const DatosEsqueleto& esqueleto,
                           const std::string& nombre) const;
    int indiceClipCacheado(const DatosEsqueleto& esqueleto,
                           const std::string& nombre,
                           IndiceClipCacheado& cache) const;
    void aplicarEstadoActual(float blendOverride = -1.0f);
    // Evalua sobre `esqueleto`; con `conservar` usa y completa los datos
    // derivados del esqueleto conservado entre llamadas.
    void evaluarEsqueleto(const DatosEsqueleto& esqueleto, float deltaTime,
                          bool conservar);
    // Marca en nodoOculto_ los nodos ocultos y sus descendientes.
    void calcularMascaraOcultos(const DatosEsqueleto& esqueleto);
    // Descarta los datos derivados del esqueleto conservado.
    void olvidarEsqueleto();

    std::string clipActivo_;
    std::string rutaGrafoEstado_;
    float velocidad_ = 1.0f;
    bool bucle_ = true;
    bool reproduciendo_ = true;
    float duracionBlend_ = 0.2f;
    bool ignorarRootMotion_ = false;
    bool ocultarHuesosEnSombras_ = false;
    std::vector<std::string> huesosOcultos_;

    // Estado de ejecucion (no se serializa).
    float tiempoActual_ = 0.0f;
    bool clipFinalizado_ = false;
    int ultimoEstadoAplicadoId_ = 0;
    std::string clipAnterior_;
    float tiempoAnterior_ = 0.0f;
    bool bucleAnterior_ = true;
    float tiempoBlend_ = 0.0f;
    float duracionBlendActiva_ = 0.0f;
    std::vector<glm::mat4> matricesHuesos_;
    std::vector<glm::mat4> matricesHuesosCompletas_;
    std::vector<glm::mat4> transformsGlobalesHuesos_;
    // Copia del mapa nombre->hueso del ultimo esqueleto evaluado: la lee
    // obtenerMatrizHueso entre cuadros. Se vuelve a copiar solo si el mapa del
    // esqueleto evaluado es distinto.
    std::unordered_map<std::string, int> mapaHuesosCache_;
    // Memoria de trabajo de EvaluadorEsqueleto y de la mascara de huesos
    // ocultos, reutilizada entre cuadros.
    EvaluadorEsqueleto::Memoria memoriaEvaluacion_;
    std::vector<bool> nodoOculto_;
    // Esqueleto conservado por evaluar(shared_ptr) y sus datos derivados. El
    // weak_ptr distingue un esqueleto nuevo creado en la direccion de uno ya
    // destruido.
    std::weak_ptr<const DatosEsqueleto> esqueletoConservado_;
    const DatosEsqueleto* esqueletoConservadoPtr_ = nullptr;
    EvaluadorEsqueleto::CacheEsqueleto cacheEsqueleto_;
    bool mapaHuesosValido_ = false;
    // La mascara nodoOculto_ corresponde a huesosOcultos_ y al esqueleto
    // conservado.
    bool mascaraOcultosValida_ = false;
    IndiceClipCacheado indiceClipActivo_;
    IndiceClipCacheado indiceClipAnterior_;
    // Dibujado desde la ultima actualizacion (arranca en true: el primer
    // cuadro siempre evalua la pose).
    mutable bool dibujado_ = true;
    RitmoFueraDeCamara ritmo_;
    std::shared_ptr<const GrafoAnimacion> grafo_;
    std::string errorGrafo_;
    MaquinaEstadosAnimacion maquina_;
};

#endif // OBJETOS_ANIMADORESQUELETICO_H
