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
#ifndef MESHRENDERER_H
#define MESHRENDERER_H

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <glm/glm.hpp>

#include "../../Iluminacion/LightSystem.h"
#include "../Sombras/MapaSombras.h"
#include "CacheShadersMaterial.h"
#include "Clusteres.h"
#include "NivelesDetalle.h"

class ShaderProgram;

namespace Rendering {
class GestorShaders;
struct VistaClusteres;
}  // namespace Rendering
class MeshGPU;
class TextureGL;
struct Mesh;
struct Image;
class TextureManager;
class GameObject;
class IMaterial;
class IResolutorMateriales;

// Renderer de objetos con el pipeline moderno (VBO/VAO + shader). Replica
// la iluminacion que antes daba el estado fijo (LightSystem + Material) con
// uniforms, para que el pasaje no sea una regresion visual; la grilla y los
// gizmos van por LineRenderer, su propio batch en GPU.
// El MeshGPU se cachea por identidad de la Mesh CPU (que ya es compartida por
// AssetManager), asi dos objetos con la misma malla no re-suben geometria. La
// textura difusa del Material (path -> Image compartida via TextureManager)
// se sube a GPU una sola vez por imagen y se cachea por identidad igual que la
// geometria; si la malla no tiene UVs o el archivo no carga, el objeto se
// dibuja sin textura (se registra el fallo para no reintentar cada frame).
class MeshRenderer {
public:
    MeshRenderer();
    ~MeshRenderer();

    bool available() const noexcept { return shader_ != nullptr; }

    // Backend de render: con el se crean y destruyen los recursos GPU (mallas
    // y texturas). Sin el, el renderer no dibuja.
    void setBackend(Rendering::Backend::IRenderBackend& backend) noexcept {
        backend_ = &backend;
    }

    // Gestor de shaders del motor (dueno de los programas): sin el, el
    // renderer no tiene programa y no dibuja.
    void setGestorShaders(Rendering::GestorShaders* gestorShaders) noexcept {
        gestorShaders_ = gestorShaders;
        shadersMaterial_.setGestorShaders(gestorShaders);
    }

    // Reloj acumulado del renderer para el uniform uTime en shaders de material.
    void avanzarTiempo(float deltaTime) noexcept {
        if (deltaTime > 0.0f && std::isfinite(deltaTime)) tiempoAcumulado_ += deltaTime;
    }
    float tiempoAcumulado() const noexcept { return tiempoAcumulado_; }

    // Manager de imagenes compartidas (flyweight): si no se inyecta, los
    // materiales con textura se dibujan sin ellas (no hay loader de imagenes).
    void setTextureManager(TextureManager* textureManager) noexcept {
        textureManager_ = textureManager;
        ++generacionTexturas_;
    }

    // Resolvedor de materiales por region: decide que material se dibuja en
    // cada region de la malla (una sub-malla con material propio). Si no se
    // inyecta, la malla se dibuja entera con el material unico del objeto.
    void setResolvedorMateriales(IResolutorMateriales* resolvedor) noexcept {
        resolvedorMateriales_ = resolvedor;
    }

    // Luces de la pasada actual (1 vez por pasada, desde LightSystem: la misma
    // semantica que antes tenía el estado fijo de luces, pero calculada en CPU).
    // globalAmbient = modelo de luz.
    void setLuces(const LightData* luces, int lucesCount,
                  const float* globalAmbient);
    void setHorizonteVisual(float inicio, float fin) noexcept {
        horizonteInicio_ = inicio;
        horizonteFin_ = fin;
    }
    // Mas alla de esta distancia el shader descarta cada pixel de la malla.
    float horizonteInicio() const noexcept { return horizonteInicio_; }
    float horizonteFin() const noexcept { return horizonteFin_; }
    void setNiebla(bool activa, const float color[3], float inicio,
                   float fin) noexcept {
        nieblaActiva_ = activa;
        if (color) {
            nieblaColor_[0] = color[0];
            nieblaColor_[1] = color[1];
            nieblaColor_[2] = color[2];
        }
        nieblaInicio_ = inicio;
        nieblaFin_ = fin;
    }

    // Dibuja una malla ya resuelta con su matriz mundo ya calculada. Es el
    // camino que usa un GameObject con componente Model: el contexto solo
    // aporta Material/Color para la iluminacion, y la transformacion viene
    // del Transform global del objeto, de modo que la jerarquia padre/hijo se
    // respeta sin fabricar un objeto temporal.
    // `distanciaLejana`: de la camara a la esquina mas lejana del objeto. Si
    // no llega al fundido del horizonte, las regiones opacas se dibujan sin
    // mezcla (el resultado es el mismo y la GPU trabaja menos). < 0 = no se
    // sabe: se mezcla siempre.
    // Camara de la pasada principal para recortar por pedazos las mallas
    // grandes (dibujado.clusteres); nulo fuera de esa pasada. La vista tiene
    // que vivir mientras este fijada.
    void fijarVistaClusteres(const Rendering::VistaClusteres* vista) noexcept {
        vistaClusteres_ = vista;
    }

    // `materiales`: opcional, el material de cada region ya resuelto con
    // resolverMateriales para este objeto y esta malla en la pasada en curso;
    // nulo = se resuelve cada region al dibujar.
    bool intentarRenderMesh(GameObject* contexto, const Mesh* mesh,
                            const float modelo[16], const float view[16],
                            const float projection[16], float deltaTime,
                            float distanciaLejana = -1.0f, int nivelDetalle = 0,
                            const IMaterial* const* materiales = nullptr);

    // Agrega a `salida` el material de cada region de la malla resuelto con
    // el objeto como contexto: uno por sub-malla, o uno solo (la malla
    // entera) si no tiene regiones. La pasada de objetos lo hace una vez por
    // objeto y pasa el resultado a materialPrincipal, esTransparente,
    // firmaMateriales y al dibujo. Los punteros valen mientras no cambien los
    // componentes del objeto (dentro de la pasada).
    void resolverMateriales(GameObject* contexto, const Mesh* mesh,
                            std::vector<const IMaterial*>& salida) const;

    // Para ordenar el cuadro: material de la primera region del objeto y si
    // alguna region se dibuja con transparencia (alfa difuso < 1).
    // `materiales`: como en intentarRenderMesh.
    const IMaterial* materialPrincipal(GameObject* contexto, const Mesh* mesh,
                                       const IMaterial* const* materiales = nullptr) const;
    bool esTransparente(GameObject* contexto, const Mesh* mesh,
                        const IMaterial* const* materiales = nullptr) const;

    // Instanciado: dibuja la malla una vez por cada matriz de `modelos` (16
    // floats por copia) en una sola llamada por region, con el material que
    // resuelve `contexto` (todas las copias comparten la firma de material).
    // false si el backend no lo soporta o la malla tiene huesos.
    bool puedeInstanciar(const Mesh* mesh) const;
    bool renderMeshInstanciada(GameObject* contexto, const Mesh* mesh, const float* modelos,
                               unsigned int cantidad, const float view[16],
                               const float projection[16], float distanciaLejana,
                               int nivelDetalle = 0,
                               const IMaterial* const* materiales = nullptr);
    // Firma de los valores con que se dibuja una region (colores, brillo, UV,
    // texturas, doble cara): dos objetos con la misma firma por region se
    // pueden dibujar juntos.
    std::size_t firmaMateriales(GameObject* contexto, const Mesh* mesh,
                                const IMaterial* const* materiales = nullptr) const;
    std::size_t firmaMaterialRegion(GameObject* contexto,
                                    const std::string& nombreRegion) const;
    // La misma firma de una region con su material ya resuelto.
    std::size_t firmaMaterialResuelto(GameObject* contexto, const IMaterial* material) const;

    // Dibuja una malla con un material concreto (no resuelto por region) en las
    // matrices dadas. Es el camino de la vista previa de un material: la esfera
    // de muestra se dibuja con el material que se esta editando, sin las
    // regiones que pueda declarar la malla.
    bool renderMeshConMaterial(const Mesh* mesh, const IMaterial* material,
                               const float modelo[16], const float view[16],
                               const float projection[16]);

    // Pases de sombras.
    //
    // Pase de profundidad de un mapa de sombras: la matriz de la luz (o de la
    // cara del cubemap) y, para cubemaps, la posicion y el alcance de la luz
    // (el mapa guarda distancia / alcance).
    struct ParametrosProfundidad {
        glm::mat4 matrizLuz{1.f};
        bool esCubo = false;
        glm::vec3 posicionLuz{0.f};
        float alcance = 1.f;
        // Skinning opcional: matrices de huesos si el objeto tiene
        // AnimadorEsqueletico con pose evaluada.
        const glm::mat4* huesos = nullptr;
        int cantidadHuesos = 0;
    };

    // Dibuja la malla en el pase de profundidad: solo escribe la profundidad
    // vista desde la luz. Devuelve false si no hay programa o si la malla no
    // es dibujable. `nivelDetalle > 0` usa el LOD simplificado si existe.
    bool intentarRenderSombra(const Mesh* mesh, const float modelo[16],
                              const ParametrosProfundidad& pase,
                              int nivelDetalle = 0);

    // Pase de profundidad instanciado para multiples copias sin skinning de la
    // misma malla. Reduce drásticamente los draw calls de sombras.
    bool intentarRenderSombraInstanciada(const Mesh* mesh, const float* modelos,
                                         unsigned int cantidad,
                                         const ParametrosProfundidad& pase,
                                         int nivelDetalle = 0);

    // Silueta del objeto seleccionado (resaltado del editor): dibuja la malla
    // entera con el programa dado, que ya tiene en uso sus uniforms de la
    // pasada (profundidad de la escena, proyeccion). Aca se suben la matriz
    // proyeccion * vista * modelo (uModelLight) y los huesos, igual que en el
    // pase de profundidad. Devuelve false si la malla no es dibujable.
    bool intentarRenderSilueta(const Mesh* mesh, const float modelo[16],
                               const glm::mat4& vistaProyeccion,
                               ShaderProgram& programa,
                               const glm::mat4* huesos, int cantidadHuesos);

    // Hornea una malla en un FBO ortografico usando un programa de horneado de
    // impostor (albedo o mapa de normales). Reutiliza el MeshGPU cacheado, el
    // resolvedor de materiales por region y el cache de texturas GPU.
    bool intentarRenderHornearImpostor(GameObject* contexto, const Mesh* mesh,
                                       const float view[16],
                                       const float projection[16],
                                       ShaderProgram& programa,
                                       bool incluirEmision,
                                       bool incluirNormalMap);

    // Propiedades representativas de iluminacion (ambiente, especular, brillo)
    // del material principal del objeto para iluminar su cartel impostor.
    void propiedadesIluminacionImpostor(GameObject* contexto, const Mesh* mesh,
                                        float ambientOut[3],
                                        float specularOut[3],
                                        float& shininessOut) const;

    // Luces subidas a un programa por la seleccion por dibujo. Con mas de
    // LightSystem::kMaxLights luces en la escena, cada dibujo sube las que
    // mas lo alcanzan (SeleccionLuces), y solo si cambiaron respecto de lo
    // que ya tiene el programa. Cada programa lleva la suya; cantidad -1 es
    // "nada subido todavia".
    struct LucesSubidas {
        int indices[LightSystem::kMaxLights] = {};
        int cantidad = -1;
    };
    // La escena tiene mas luces de las que ilumina un dibujo.
    bool lucesPorDibujo() const noexcept {
        return luces_.size() > static_cast<std::size_t>(LightSystem::kMaxLights);
    }
    // Sube a 'programa' (ya en uso) las luces de un dibujo cuya esfera en el
    // mundo es (centro, radio). Sin luces por dibujo no hace nada: ya estan
    // todas subidas.
    void aplicarLucesPara(ShaderProgram& programa, const float centro[3], float radio,
                          LucesSubidas& subidas) const;

    // Mapas de sombra de la pasada: los proyectores con los que el shader de
    // mallas consulta la profundidad. Los mapas se enlazan a las unidades de
    // textura reservadas para ellos (las del material ocupan las primeras).
    void setSombras(const Rendering::ProyectorSombra* proyectores, int cantidad);

    // Sube el entorno del frame (luces, mapas de sombra y niebla) a otro
    // programa que incluya el fragmento "iluminacion" del shader de mallas,
    // p. ej. el del terreno, y enlaza los mapas de sombra. Deja el programa en
    // uso. Asi todo lo que se ilumina como una malla ve las mismas luces.
    void aplicarEntorno(ShaderProgram& programa);

    // Libera los MeshGPU/TextureGL cacheados (por ejemplo tras recargar
    // mallas o texturas).
    void clearCache();
    // Libera los MeshGPU al cambiar de escena conservando las texturas GPU
    // compartidas (las expiradas se purgan con purgarTexturasExpiradas).
    void limpiarMallas();
    void descartarMallaGpu(std::uint64_t idInstancia);
    void purgarTexturasExpiradas();

private:
    // Resuelve el material de una region de la malla (por su nombre; vacio
    // = la malla entera). La escena lo resuelve con el resolvedor y el objeto
    // como contexto; la vista previa pasa el material que se esta editando.
    using ProveedorMaterial =
        std::function<const IMaterial*(const std::string& nombreRegion)>;

    std::shared_ptr<ShaderProgram> shader_;
    // Programa del pase de profundidad (mapa de sombras). Es aparte del de
    // las mallas: escribe profundidad y nada mas.
    std::shared_ptr<ShaderProgram> shaderSombra_;
    // Pase de profundidad de los cubemaps (luces puntuales).
    std::shared_ptr<ShaderProgram> shaderSombraCubo_;
    // Compilacion determinista: si el shader embebido fallo una vez, queda
    // marcado y inicializar() no vuelve a intentarlo (ni a loguearlo) por frame.
    bool falloShader_ = false;
    Rendering::GestorShaders* gestorShaders_ = nullptr;
    TextureManager* textureManager_ = nullptr;
    // Resolvedor de materiales por region (inyectado).
    IResolutorMateriales* resolvedorMateriales_ = nullptr;
    // Backend de render inyectado (crea y destruye los recursos GPU).
    Rendering::Backend::IRenderBackend* backend_ = nullptr;
    struct TexturaCache {
        std::unique_ptr<TextureGL> tex;
        std::weak_ptr<const Image> ref;
    };
    std::unordered_map<std::uint64_t, std::unique_ptr<MeshGPU>> gpu_;
    // Revision de geometria subida en GPU para detectar mallas dinamicas editadas.
    std::unordered_map<std::uint64_t, std::uint64_t> revisionesGpu_;
    Rendering::CacheShadersMaterial shadersMaterial_;
    float tiempoAcumulado_ = 0.0f;
    // Niveles de detalle de cada malla subida con ellos (calidad.lodAutomatico).
    // Sin entrada: la malla se subio sin niveles.
    std::unordered_map<std::uint64_t, std::vector<Rendering::NivelDetalle>> nivelesGpu_;
    // Clusteres por region de cada malla subida con dibujado.clusteres (vacio
    // si la malla es chica o tiene huesos). Sin entrada: se subio sin armarlos.
    std::unordered_map<std::uint64_t, std::vector<std::vector<Rendering::Cluster>>> clusteresGpu_;
    std::unordered_map<std::uint64_t, int> clusteresUmbralGpu_;
    const Rendering::VistaClusteres* vistaClusteres_ = nullptr;
    std::vector<bool> visiblesClusteres_;
    std::unordered_map<std::uint64_t, TexturaCache> gpuTexturas_;
    // Paths de textura que ya fallaron al cargar: no se reintentan por frame.
    std::unordered_set<std::string> texturasFallidas_;
    std::uint64_t versionTexturas_ = 0;
    // Texturas GPU de los cuatro slots de cada material (difusa, especular,
    // emision y normal), resueltas la primera vez que se dibujan: evitan
    // normalizar la ruta y buscar la imagen en cada dibujo. Valen mientras no
    // cambien la revision del material ni la generacion de texturas (que sube
    // al purgar o soltar texturas GPU y al cambiar el TextureManager). La
    // clave solo se compara: un material borrado deja una entrada que nunca
    // coincide (la revision de otro material en esa direccion es otra).
    struct TexturasMaterial {
        std::uint64_t revision = 0;
        std::uint64_t generacion = 0;
        bool resuelta[4] = {false, false, false, false};
        TextureGL* textura[4] = {nullptr, nullptr, nullptr, nullptr};
    };
    std::unordered_map<const IMaterial*, TexturasMaterial> texturasPorMaterial_;
    std::uint64_t generacionTexturas_ = 1;
    // Mallas sin normales por vertice (no dibujables): el aviso por consola se
    // emite una sola vez por malla, no por frame.
    std::unordered_set<std::uint64_t> mallasSinNormales_;
    std::vector<LightData> luces_;
    // Ambiente de todas las luces sumado al global: no se atenua con la
    // distancia, asi que vale igual para cualquier seleccion.
    float ambienteTotal_[3] = {0.15f, 0.15f, 0.15f};
    LucesSubidas lucesMalla_;
    // Caja local de cada malla (por idInstancia y cantidad de vertices), solo
    // para elegir las luces de cada dibujo.
    struct CajaLocal {
        std::size_t vertices = 0;
        std::uint64_t revision = 0;
        glm::vec3 minimo{0.0f};
        glm::vec3 maximo{0.0f};
    };
    std::unordered_map<std::uint64_t, CajaLocal> cajasLocales_;
    // Mapas de sombra de la pasada actual (los consulta el shader de mallas).
    std::vector<Rendering::ProyectorSombra> sombras_;
    float globalAmbient_[3] = {0.15f, 0.15f, 0.15f};
    float horizonteInicio_ = 40.0f;
    float horizonteFin_ = 150.0f;
    bool nieblaActiva_ = false;
    float nieblaColor_[3] = {0.78f, 0.72f, 0.60f};
    float nieblaInicio_ = 22.0f;
    float nieblaFin_ = 95.0f;
    // Ultima vista recibida y la posicion de camara que sale de ella: la
    // inversa se calcula solo cuando cambia la vista, no por objeto.
    float vistaCamara_[16] = {};
    float posicionCamara_[3] = {};
    bool camaraValida_ = false;

    // Compila el shader por defecto la primera vez. No lanza: si el pipeline
    // moderno no esta disponible, deja available() == false.
    bool inicializar();
    // Dibuja la malla con el material que resuelve el proveedor para cada
    // region (o para la malla entera si no tiene regiones). El contexto puede
    // ser nullptr (vista previa): entonces, sin material, se usan los valores
    // por defecto en vez de los del objeto.
    bool renderMesh(GameObject* contexto, const Mesh* mesh,
                    const float modelo[16], const float view[16],
                    const float projection[16],
                    const ProveedorMaterial& proveedor,
                    float distanciaLejana = -1.0f,
                    const float* modelosInstancias = nullptr,
                    unsigned int cantidadInstancias = 0, int nivelDetalle = 0,
                    const IMaterial* const* materialesRegion = nullptr);
    // Material de una region resuelto con el objeto como contexto.
    const IMaterial* materialDeRegion(GameObject* contexto,
                                      const std::string& nombreRegion) const;
    void configurarSamplers(ShaderProgram* programa = nullptr);
    void aplicarLuces();
    void subirLuces(ShaderProgram& programa) const;
    // Sube a los slots 0..cantidad-1 las luces de esos indices (sin su
    // ambiente, que va en el global) y apunta cada sombra a su slot.
    void subirSlotsLuces(ShaderProgram& programa, const int* indices, int cantidad) const;
    // Esfera en el mundo de un dibujo (todas las copias si es instanciado),
    // con la caja local de la malla calculada una vez.
    bool esferaDibujo(const Mesh* mesh, const float* modelos, unsigned int cantidad,
                      float centro[3], float& radio);
    // Sube los uniforms del material (contrato IMaterial). Si el material es
    // nullptr, se usa el color del objeto o los valores por defecto.
    void aplicarMaterial(GameObject* objeto, const IMaterial* material,
                         ShaderProgram* programa = nullptr);
    // Sube los uniforms de los mapas de sombra (matriz, sesgo, fuerza, texel
    // y a que luz pertenece cada mapa) y enlaza sus texturas.
    void aplicarSombras();
    // Enlaza las texturas de los mapas de sombra a sus unidades (las del
    // material ocupan las cuatro primeras). Se hace en cada dibujado: otras
    // pasadas cambian el contenido de las unidades.
    void enlazarTexturasSombra();
    // Sube la malla a GPU (cache por identidad de la malla) y la devuelve.
    // nullptr si la malla no se puede dibujar.
    const MeshGPU* obtenerGpu(const Mesh* mesh);
    // Clusteres de la region `region` si esta malla se recorta en esta
    // pasada (vista fijada, interruptor prendido, sin instanciado ni nivel de
    // detalle); nulo si se dibuja entera.
    const std::vector<Rendering::Cluster>* clusteresDeRegion(const Mesh* mesh,
                                                             std::size_t region) const;
    // Dibuja solo los clusteres visibles de un rango (los de una region).
    void dibujarRecortado(const MeshGPU& gpu, const std::vector<Rendering::Cluster>& clusteres,
                          const GameObject* contexto, const float modelo[16],
                          const IMaterial* material, unsigned int inicio, unsigned int cantidad);
    // Resuelve los 4 slots de textura del material (difusa/especular/emision/
    // normal) contra el TextureManager inyectado y enlaza las unidades de
    // sampleo correspondientes. La normal exige que la malla tenga tangentes.
    void aplicarTexturas(const IMaterial* material, const Mesh* mesh,
                         ShaderProgram* programa = nullptr);
    // Enlaza un slot: devuelve true si quedo bindeado en la unidad indicada.
    bool enlazarSlotTextura(const std::string& path, int unit,
                            const char* samplerUniform,
                            ShaderProgram* programa = nullptr);
    // Textura GPU de la ruta (la sube la primera vez); nullptr si la ruta
    // esta vacia o la imagen no carga (el fallo se anota y no se reintenta).
    TextureGL* texturaGpu(const std::string& path);
};

#endif