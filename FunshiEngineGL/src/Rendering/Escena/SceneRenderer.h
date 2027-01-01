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
#ifndef SCENERENDERER_H
#define SCENERENDERER_H

#include <chrono>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "../Backend/IRenderBackend.h"
#include "../Cielo/Cielo.h"
#include "../Lineas/GrillaRenderer.h"
#include "../Lineas/GuiaEje.h"
#include "../Sombras/PasadaSombras.h"
#include "../Render2D/SpriteRenderer.h"
#include "../Render2D/ParticulasRenderer.h"
#include "../Render2D/TilemapRenderer.h"
#include "../Terreno/TerrenoRenderer.h"
#include "../UI/CanvasRenderer3D.h"
#include "../Mallas/ImpostorRenderer.h"
#include "LoteEstatico.h"
#include "OclusionHiZ.h"

// Clases de otras capas que la pasada de render necesita (solo data CPU).
class GameObject;
class CameraComponent;
class SceneRegistry;
class RenderTarget;
class TextureManager;
class IResolutorMateriales;
class ShaderProgram;
struct Mesh;
// Componente de sprite (capa de entidades), no el renderer Rendering::SpriteRenderer.
class SpriteRenderer;
class Tilemap;

namespace Rendering {
class DescarteObjetos;
class GestorShaders;
class PasadaEfectos;
struct EfectoResuelto;
}  // namespace Rendering
struct Apariencia;
struct LightData;
class Skybox;
class PropiedadesEscena;

template <typename T>
class ListaDE;

// Pasada de render de la escena 3D (Fase 3 del desacoplamiento grafico).
//
// Extraida de GameScene: concentra en Rendering TODO el pasaje de dibujado de
// la escena (vistas previas de camara, pasada principal, grilla, objetos,
// marcadores y el diag del frame) y consume la capa de entidades SOLO como
// data (GameObjects via un FrameContext por llamada). El renderer es dueno del
// MeshRenderer (pipeline moderno VBO/VAO + shader), de la grilla y de los
// RenderTarget utilizados por las vistas previas. Ningun GL vive aqui: todo
// pasa por IRenderBackend.
// Forward declaration del AssetManager global (en namespace global)
class AssetManager;

class SceneRenderer {
public:
    // El backend de render se inyecta: los recursos GPU (mallas, texturas,
    // batches y objetivos de render) se crean y se destruyen con el.
    explicit SceneRenderer(Rendering::Backend::IRenderBackend& backend);
    ~SceneRenderer();

    // Manager de imagenes compartidas: se inyecta al MeshRenderer para que
    // los materiales con textura se suban una sola vez a GPU.
    void setTextureManager(TextureManager* textureManager) noexcept;

    // Resolvedor de materiales por region: decide el material de cada region
    // de la malla (sub-malla con material propio).
    void setResolvedorMateriales(IResolutorMateriales* resolvedor) noexcept;

    // Gestor de shaders del motor (dueno de los programas): se reparte a los
    // renderers de la pasada y a los programas del cielo.
    void setGestorShaders(Rendering::GestorShaders* gestorShaders) noexcept;
    // Renderer de terrenos: la herramienta de pinceles lo usa para subir solo
    // la zona tocada y dibujar el anillo del pincel.
    Rendering::TerrenoRenderer& getTerrenoRenderer() noexcept { return terrenoRenderer_; }

    // Datos CPU de la pasada que el renderer necesita de la escena. Los punteros
    // apuntan a memoria del llamador y solo valen durante render().
// Forward declaration del AssetManager global (en namespace global)
class AssetManager;

    struct FrameContext {
        ListaDE<GameObject*>* gameObjects = nullptr;
        // Opcional: registro dueno de gameObjects (su vista plana). Con el, las
        // pasadas que buscan los objetos de un tipo (terrenos, tilemaps,
        // sprites, canvas) recorren sus vistas por tipo en lugar de la lista
        // entera; con una lista suelta la recorren a ella.
        SceneRegistry* registro = nullptr;
        const Apariencia* apariencia = nullptr;
        ::AssetManager* assetManager = nullptr;
        float deltaTime = 0.0f;
        bool mostrarVisualesDepuracion = true;
        GameObject* selectedObject = nullptr;
        // Luces ya recogidas (LightSystem::collectLights) con el modelo global.
        const LightData* lights = nullptr;
        int lightCount = 0;
        // Objeto dueno de cada luz, en el mismo orden que lights. Lo rellena
        // la misma llamada que recoge las luces, asi que el indice de una luz
        // y el de su dueno no pueden separarse.
        GameObject** lightOwners = nullptr;
        const float* globalAmbient = nullptr;
        // Tamano del framebuffer de la ventana (pasada principal).
        int framebufferWidth = 0;
        int framebufferHeight = 0;
        // Opcional: RenderTarget destino de la pasada principal (panel "Scene view").
        // Si es nullptr, dibuja directo al framebuffer por defecto (pantalla completa).
        RenderTarget* destinoPrincipal = nullptr;
        int destinoAncho = 0;
        int destinoAlto = 0;
        // Opcional: reserva del destino principal. Con reserva positiva el
        // destino conserva sus texturas mientras alcancen para destinoAncho x
        // destinoAlto (RenderTarget::resizeReservando) y la pasada dibuja en
        // el rectangulo (0, 0, destinoAncho, destinoAlto); sin reserva el
        // destino queda con el tamano exacto. La usa la transicion de
        // viewport, donde el tamano cambia en cada cuadro.
        int destinoReservaAncho = 0;
        int destinoReservaAlto = 0;
        // Guia de eje activa: 0 = X, 1 = Y, 2 = Z, -1 = ninguna (GuiaEje.h).
        // Es la recta que el editor dibuja sobre el objeto seleccionado para
        // marcarle sobre que eje puede moverse. Solo se dibuja en la pasada
        // principal (las vistas previas de camara no la muestran).
        int guiaEje = GuiaEje::kSinGuia;
        // Sistema de referencia de la guia, sincronizado con el toggle
        // LOCAL/GLOBAL del gizmo (tecla G): en true la recta sigue el eje del
        // mundo, en false el eje local rotado del objeto.
        bool guiaCoordenadasGlobales = true;
        // Proyecto 2D: el plano de juego es el XY. La pasada omite el cielo
        // degradado/cubemap (el fondo queda del color de limpieza) y el
        // difuminado por distancia (en ortografica el horizonte de la grilla no
        // aplica: la vista no converge).
        bool modo2D = false;
        // Sistema de particulas de la escena: el renderer dibuja lo que hay
        // sin saber de donde viene (el emisor es de la capa de entidades).
        const SistemaParticulas* sistemaParticulas = nullptr;
        // Propiedades de la escena (niebla). nullptr: la niebla sale del
        // primer Skybox visible, como en las escenas viejas.
        const PropiedadesEscena* propiedadesEscena = nullptr;
        // Color de limpieza del fondo ya resuelto por la escena. nullptr: el
        // del perfil de apariencia.
        const float* fondo = nullptr;
        // Camara activa del juego: la de los Canvas en modo Camara que no
        // nombran ninguna.
        GameObject* camaraJuego = nullptr;
        // Vista del editor (no en modo juego): la pasada principal muestra
        // tambien los Canvas en modo Camara, delante de su camara.
        bool vistaEditor = false;
        // Botones de la barra de la vista de escena (OpcionesVistaEscena.h):
        // grilla del piso y objetos dibujados solo con sus aristas. La malla
        // solo se aplica a la pasada principal; las vistas previas de camara
        // muestran lo que vera el juego.
        bool mostrarGrilla = true;
        bool modoMalla = false;
        // Escala de la interfaz (la de ImGui): el ancho del resaltado de la
        // seleccion se mide en pixeles y crece con ella.
        float escalaInterfaz = 1.0f;
        // Hay interfaz del editor que muestra las vistas previas de camara
        // (sus ventanas). Sin ella (juego exportado) las camaras con "Vista
        // previa" no dibujan la suya y viewportTargets() queda vacio.
        bool hayInterfazEditor = true;
    };

    // Renderiza las vistas previas y la pasada principal de la escena desde la
    // camara activa, con 'activeCameraObject' como objeto que observa (no
    // dibuja su propio marcador).
    void render(const FrameContext& ctx, GameObject* activeCameraObject,
                CameraComponent* camara);

    // Resultado de la ultima pasada de vistas previas (textura FBO por camara
    // con "Vista previa" activo + el objeto que la genero). La GUI las muestra
    // como ImGui::Image.
    const std::vector<std::unique_ptr<RenderTarget>>&
    viewportTargets() const noexcept {
        return viewportsCamaras_;
    }
    const std::vector<GameObject*>& viewportObjects() const noexcept {
        return viewportsObjetos_;
    }

    // Caches del lote estatico de la pasada principal y de cada vista previa.
    const Rendering::CacheLotesPorVista& lotesEstaticos() const noexcept {
        return lotesPorVista_;
    }

    // Libera caches GPU ligados a la escena actual sin descartar shaders ni
    // texturas compartidas (estas se purgan aparte si expiraron).
    void limpiarCachesEscena();
    void purgarTexturasExpiradas();

    // Descarta la geometria cachead en la grilla (higiene defensiva al
    // apagar la aplicacion: el contexto GL puede cerrarse antes que la escena).
    void destruir();

private:
    // Color de limpieza del fondo de la pasada: el que resolvio la escena o,
    // si no lo dio, el del perfil de apariencia.
    static void colorFondo(const FrameContext& ctx, float out[3]);
    void dibujarViewportsPrevios(const FrameContext& ctx);
    void dibujarEscena(const FrameContext& ctx, const float view[16],
                       const float projection[16], GameObject* camaraOjo,
                       int viewportAncho, int viewportAlto,
                       bool esPasadaPrincipal);
    void prepararLucesFrame(const FrameContext& ctx);
    // Pasada de sombras: elige las luces que proyectan sombra, dibuja la
    // escena desde cada una hacia su mapa de profundidad y deja los mapas
    // listos para que el shader de mallas los consulte. Se hace una vez por
    // frame (el mapa depende de la luz, no de la camara) y antes de las
    // vistas previas, para que todas las pasadas vean las mismas sombras.
    void prepararSombras(const FrameContext& ctx, CameraComponent* camara);
    // `altoPx`: alto del destino, para el tamano minimo en pantalla.
    void dibujarGameObjectsConOjo(const FrameContext& ctx, GameObject* camaraOjo,
                                  const float view[16],
                                  const float projection[16], int anchoPx,
                                  int altoPx);
    // `mallas`/`marcadores`: que parte del objeto se dibuja. Con el orden de
    // dibujo prendido, primero se juntan las mallas de todos los objetos y
    // los marcadores de depuracion se dibujan despues.
    void dibujarObjectConOjo(const FrameContext& ctx, GameObject* object,
                             GameObject* camaraOjo, const float view[16],
                             const float projection[16], bool mallas = true,
                             bool marcadores = true);
    // Caja en el mundo de la malla con la matriz dada. false si no se puede
    // saber (malla con huesos o sin vertices).
    bool cajaMalla(const Mesh* malla, const float modelo[16], glm::vec3& minimo,
                   glm::vec3& maximo);
    // true si la caja del objeto queda fuera de la camara, lejos o chica
    // (segun Rendimiento.json) y no hay que dibujarla.
    bool descartarMalla(const FrameContext& ctx, GameObject* object, const glm::vec3& minimo,
                        const glm::vec3& maximo);
    // Pasada de sprites 2D: recoge los objetos con componente SpriteRenderer,
    // los ordena por la Z de su Transform (atras->adelante) y los dibuja con
    // blend activo y sin escritura de profundidad. Va despues de las mallas 3D
    // para que un sprite no quede tapado por el estado del pipeline anterior.
    // Particululas: se dibujan despues de los sprites, con el mismo criterio
    // (no escriben profundidad; el orden de dibujo decide el solapamiento).
    // Canvas en modo Camara y Mundo, en el plano que les toca, del mas
    // lejano al mas cercano.
    void dibujarCanvas3D(const FrameContext& ctx, const float view[16],
                         const float projection[16], GameObject* camaraOjo,
                         int viewportAncho, int viewportAlto,
                         bool esPasadaPrincipal);
    void dibujarParticulas(const FrameContext& ctx, const float view[16],
                           const float projection[16]);
    void dibujarSprites(const FrameContext& ctx, const float view[16],
                        const float projection[16]);
    // Pasada de tilemaps 2D: recoge los objetos con componente Tilemap, ordena
    // por la Z de su Transform (atras->adelante) y dibuja la malla horneada de
    // cada uno (un draw call por atlas) con blend activo y sin escritura de
    // profundidad. Va antes de los sprites para que estos queden por encima.
    void dibujarTilemaps(const FrameContext& ctx, const float view[16],
                         const float projection[16]);
    // Pasada de terrenos (componente Terreno, CDLOD): va despues de los
    // objetos opacos y con las mismas luces, sombras y niebla.
    void dibujarTerrenos(const FrameContext& ctx, const float view[16],
                         const float projection[16]);
    // Resaltado del objeto seleccionado (y sus hijos) en la pasada principal
    // del editor. recogerResaltado arma la lista de mallas y sprites a
    // resaltar (una vez por frame: no depende de la camara) y devuelve si hay
    // algo; dibujarResaltado dibuja la silueta en una mascara, comparandola con
    // la profundidad de "destino", y pinta el borde sobre "destino".
    bool recogerResaltado(const FrameContext& ctx);
    // Efectos de pantalla de los componentes EfectoPantalla de la escena que
    // se ven desde esta camara (actualiza sus pesos y fundidos).
    std::vector<Rendering::EfectoResuelto> resolverEfectosComponentes(
        const FrameContext& ctx, GameObject* camaraObjeto, CameraComponent* camara);
    void dibujarResaltado(const FrameContext& ctx, const float view[16],
                          const float projection[16], RenderTarget& destino,
                          int ancho, int alto);
    // Vista a pantalla completa (GUI oculta) con resaltado: la escena se dibuja
    // en destinoVentana_ para poder leer su profundidad y se copia a la
    // ventana. Devuelve false si no pudo (y el llamador dibuja directo).
    bool dibujarVentanaConResaltado(const FrameContext& ctx,
                                    GameObject* activeCameraObject,
                                    CameraComponent* camara);
    void dibujarMarcadorLuz(GameObject* object, const Apariencia* apariencia);
    void dibujarMarcadorCamara(const FrameContext& ctx, GameObject* object);
    // Cielo degradado (fullscreen triangle): se dibuja ANTES que la grilla y
    // los objetos, con depth test habilitado y depth mask deshabilitado, para
    // que quede "detras" de todo sin escribir profundidad. El color sale de la
    // direccion de vista de cada pixel, asi que el cielo acompanha a la camara
    // (mirar abajo da el color inferior, arriba el superior, y el horizonte
    // queda en la transicion) en vez de quedar clavado a la pantalla.
    void dibujarCielo(const FrameContext& ctx, const float view[16],
                      const float projection[16], const float camaraMundo[3]);
    // Skybox cubemap: se dibuja en lugar del degradado si hay un componente
    // Skybox visible con 6 caras validas. Mismo estado de depth que el cielo.
    //
    // Dibuja el cubemap del Skybox alrededor de la camara. Devuelve si se
    // dibujo de verdad: cuando no hay cubemap utilizable (falta una cara, no
    // decodifica, el backend no crea la textura o no hay malla) el llamador
    // tiene que caer al degradado. Antes devolvia void y el llamador hacia
    // return igual, con lo que esos casos dejaban el fondo en negro.
    bool dibujarSkyboxCubemap(const Skybox* skybox, const float view[16],
                              const float projection[16]);
    // Sube a GPU las 6 caras dadas y deja el handle en skyboxCubemap_. Devuelve
    // false si alguna cara no se pudo decodificar o la textura no se pudo crear;
    // en ese caso no queda nada cacheado y la pasada cae al degradado.
    bool cargarCubemap(const std::string rutas[6]);
    // Recta de la guia de eje (X/Y/Z) sobre el objeto seleccionado: va hasta el
    // horizonte con el difuminado de la grilla y el color del eje.
    void dibujarGuiaEje(const FrameContext& ctx, const float camaraMundo[3]);
    void dibujarGrillaEditor(const FrameContext& ctx,
                             const float camaraMundo[3],
                             const float projection[16]);
    void dibujarGrilla2D(const FrameContext& ctx,
                         const float camaraMundo[3],
                         const float projection[16]);
    void dibujarGrilla(const FrameContext& ctx, GameObject* object,
                       const float camaraMundo[3]);
    // Radio del difuminado del piso para este frame: el que eligio el usuario
    // en Opciones (Apariencia::radioDifuminado), acotado por el propio Difuminado
    // y con el valor por defecto si la pasada no trae perfil de apariencia. Lo
    // los leen la grilla, la guia de eje y el far plane efectivo de camara.
    static float radioDifuminado(const FrameContext& ctx);
    // Color contra el que se mide el contraste de la guia de eje: el color
    // EFECTIVO de la grilla del suelo (el mismo que usa su propio dibujado, con
    // el modo blanco y negro ya resuelto) y, cuando no hay grilla visible, el
    // fondo del viewport. Devuelve false si la pasada no trae perfil de
    // apariencia.
    bool colorReferenciaGuia(const FrameContext& ctx, float out[3]) const;

    // Backend de render de la pasada: se inyecta al construir el renderer.
    Rendering::Backend::IRenderBackend& backend_;
    std::unique_ptr<class MeshRenderer> meshRenderer_;
    // Descarte de la pasada de objetos en curso (nullptr fuera de ella).
    const Rendering::DescarteObjetos* descarte_ = nullptr;
    // Mallas visibles del cuadro, para dibujarlas ordenadas (solo con
    // dibujado.ordenarObjetos; nullptr = se dibujan al recorrer la escena).
    struct MallaPendiente {
        GameObject* objeto = nullptr;
        const Mesh* malla = nullptr;
        float modelo[16] = {};
        float distanciaLejana = -1.0f;
        float distanciaCentro = 0.0f;
        glm::vec3 centroMundo{0.0f};
        int nivelDetalle = 0;
    };
    // Lotes estaticos por vista (pasada principal y cada vista previa) y la
    // cache de la vista que se esta dibujando (nullptr fuera de una pasada).
    Rendering::CacheLotesPorVista lotesPorVista_;
    Rendering::CacheLotesEstaticos* lotesPasada_ = nullptr;
    Rendering::ImpostorRenderer impostorRenderer_;
    std::vector<Rendering::ImpostorRenderer::InstanciaPendiente>* impostoresPendientes_ = nullptr;
    std::vector<MallaPendiente>* pendientes_ = nullptr;
    std::vector<MallaPendiente>* pendientesPrimerPlano_ = nullptr;
    std::vector<MallaPendiente>* pendientesOverlay3D_ = nullptr;
    // Caja local de cada malla: recorrer los vertices en cada frame cuesta.
    // Guarda cantidad de vertices y revisionGeometria para invalidar mallas
    // dinamicas sin crecer la tabla al deformar cada cuadro.
    struct CajaCacheMalla {
        std::size_t vertices = 0;
        std::uint64_t revision = 0;
        glm::vec3 minimo{0.0f};
        glm::vec3 maximo{0.0f};
    };
    std::map<const Mesh*, CajaCacheMalla> limitesMalla_;
    GrillaRenderer grillaRenderer_;
    // Pasada de sombras (mapas de profundidad por luz que proyecta sombra).
    Rendering::PasadaSombras pasadaSombras_;
    // Pasada de sprites 2D (componente SpriteRenderer): mismo pipeline moderno
    // sobre su propio shader y malla de quad.
    Rendering::SpriteRenderer spriteRenderer_;
    // Pasada de tilemaps 2D (componente Tilemap): sube una malla horneada por
    // tilemap y la reutiliza hasta que cambia su revision.
    Rendering::TilemapRenderer tilemapRenderer_;
    // Pasada de terrenos: GPU y quadtree por terreno, rehechos por revision.
    Rendering::TerrenoRenderer terrenoRenderer_;
    Rendering::ParticulasRenderer particulasRenderer_;
    Rendering::CanvasRenderer3D canvasRenderer3D_;
    // Programas del cielo: el del degradado (triangulo a pantalla completa) y el
    // del cubemap del componente Skybox. Se crean en la primera pasada que los
    // necesita y se reusan: ShaderProgram cachea las locations de los uniforms
    // (buscarlas por pasada era trabajo repetido) y libera el handle al
    // destruirse. El flag de fallo evita reintentar compilar un shader roto
    // frame a frame (el texto de origen no cambia, no puede pasar de rojo a
    // verde) y con el, tambien, repetir su mensaje de error.
    std::shared_ptr<ShaderProgram> cieloProgram_;
    bool cieloShaderFallado_ = false;
    std::shared_ptr<ShaderProgram> skyboxProgram_;
    bool skyboxShaderFallado_ = false;
    // Gestor de shaders (dueno de los programas de la pasada).
    Rendering::GestorShaders* gestorShaders_ = nullptr;
    // Cubemap cacheado del componente Skybox: la textura GPU, la malla del cubo
    // y la clave (rutas + fechas de modificacion de las 6 caras) que valido la
    // textura. Se sube una sola vez por conjunto de caras y se reemplaza solo si
    // cambia algun archivo; la malla del cubo no depende de las caras y se crea
    // una sola vez. Se liberan en destruir().
    Rendering::Backend::Handle skyboxCubemap_ = Rendering::Backend::kInvalidHandle;
    Rendering::Backend::Handle skyboxCuboMalla_ = Rendering::Backend::kInvalidHandle;
    std::string skyboxClave_;
    std::string skyboxRutasCache_[6];
    bool skyboxRutasValidas_ = false;
    std::chrono::steady_clock::time_point ultimoCheckSkybox_{};
    // Batch de lineas compartido por los marcadores de luz y de camara (ambos
    // son 12 aristas): se sube y se dibuja por gizmo, en un solo draw cada uno.
    LineBatch marcadoresBatch_;
    // Vista previa viva por camara con el checkbox "Vista previa" (Fase 2).
    // Se reconstruye cada frame: texturas FBO + el objeto que las genera.
    std::vector<std::unique_ptr<RenderTarget>> viewportsCamaras_;
    std::vector<GameObject*> viewportsObjetos_;
    // Resaltado de la seleccion: lo que se resalta este frame, los targets de
    // la mascara y de las distancias, el destino interno de la vista a
    // pantalla completa y los programas (se piden al gestor una vez).
    struct MallaResaltada {
        const Mesh* malla = nullptr;
        float modelo[16] = {};
        const glm::mat4* huesos = nullptr;
        int cantidadHuesos = 0;
    };
    struct SpriteResaltado {
        ::SpriteRenderer* sprite = nullptr;
        float modelo[16] = {};
    };
    std::vector<MallaResaltada> resaltadoMallas_;
    std::vector<SpriteResaltado> resaltadoSprites_;
    struct TilemapResaltado {
        ::Tilemap* tilemap = nullptr;
        float modelo[16] = {};
        std::string ruta;
    };
    std::vector<TilemapResaltado> resaltadoTilemaps_;
    std::unique_ptr<RenderTarget> resaltadoMascara_;
    std::unique_ptr<RenderTarget> resaltadoDistancias_;
    std::unique_ptr<RenderTarget> destinoVentana_;
    // Oclusion Hi-Z (dibujado.oclusion) de la pasada principal, y el destino
    // donde se esta dibujando esa pasada (nullptr: la ventana, sin
    // profundidad legible, o una vista previa).
    std::unique_ptr<Rendering::OclusionHiZ> oclusion_;
    RenderTarget* destinoPasada_ = nullptr;
    // Destino actualmente ligado en la pasada (principal, efectos, resaltado o
    // vista previa de camara): permite restaurar el FBO tras hornear impostores.
    RenderTarget* destinoActual_ = nullptr;
    bool wireframePasada_ = false;
    int anchoPasada_ = 0;
    int altoPasada_ = 0;
    // La pasada principal tiene que ir a un target propio para leer su
    // profundidad (oclusion prendida y el backend puede leer sin esperar).
    bool oclusionPedida() const;
    // Efectos de pantalla del juego (postproceso): la escena se dibuja en
    // una imagen aparte y pasa por los efectos que prendieron los scripts.
    // Solo en el juego (no en la vista del editor).
    std::unique_ptr<Rendering::PasadaEfectos> pasadaEfectos_;
    std::shared_ptr<ShaderProgram> resaltadoSilueta_;
    std::shared_ptr<ShaderProgram> resaltadoSilueta2D_;
    std::shared_ptr<ShaderProgram> resaltadoDistancia_;
    std::shared_ptr<ShaderProgram> resaltadoBorde_;
    std::shared_ptr<ShaderProgram> copiaPantalla_;
    bool resaltadoFallado_ = false;
    static constexpr int kPreviewW = 400;
    static constexpr int kPreviewH = 250;
};

#endif
