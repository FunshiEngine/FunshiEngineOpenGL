#ifndef ENTITY_H
#define ENTITY_H

#include <cstdint>
#include <memory>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <vector>

#include "../Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"
#include "../Objetos/Componentes/Nucleo/Component.h"
#include "../GestorDeArchivos/Binario.h"
#include "../Objetos/Componentes/Escena/Transform.h"

// Declaracion adelantada: al leer los componentes hace falta el dueno (el
// componente se crea con el y su hook de post-carga lo recibe).
class GameObject;

// Base de toda entidad de la escena: es duena de sus componentes, conoce su
// lugar en la jerarquia y sabe como escribir y leer su estado en el binario.
//
// La parte comun de la serializacion (el orden de los bloques, el transform
// de origen y la lista de componentes) vive aqui; el derivado solo aporta los
// atributos que son suyos (id, nombre, estado, tag), cuyo formato es parte del
// binario de escena.
class Entity {
protected:
    // The list is a non-owning compatibility view. componentOwners owns every
    // component stored in it.
    std::unique_ptr<ListaDE<Component*>> components;
    std::vector<std::unique_ptr<Component>> componentOwners;
    std::unique_ptr<Binario> myBinario;
    Entity* parentEntity = nullptr;
    std::vector<Entity*> childEntities;
    Transform* transformOrigin = nullptr;
    std::unique_ptr<Transform> ownedTransformOrigin;
    // Buffer reutilizable para el transform global. NO puede ser un
    // unique_ptr recreado por llamada: getGlobalTransform() devuelve puntero a
    // este miembro y otros sistemas (gizmo, colliders, settings) lo guardan
    // entre frames; si se reasignara, quedarian punteros a memoria liberada
    // (heap-use-after-free). El valor se sobrescribe en cada llamada, pero la
    // direccion es estable mientras la entidad viva.
    Transform globalTransformCache;
    // Entradas con las que se calculo globalTransformCache: el Transform
    // local y el global del padre (o el transform de origen) usados, con sus
    // revisiones. Si ninguno cambio de objeto ni de revision, la cache vale.
    struct CacheTransformGlobal {
        bool valida = false;
        const Transform* ultimoLocal = nullptr;
        const Transform* ultimoPadre = nullptr;
        std::uint64_t revisionLocal = 0;
        std::uint64_t revisionPadre = 0;
    } cacheGlobal_;
    // Ultima pasada de transforms globales en preorden que calculo el global
    // de esta entidad (0 = ninguna), el resultado de esa pasada y si el
    // global puede seguir a un hueso (la entidad o un ancestro tiene un
    // SocketHueso): entonces la pasada no lo fija y se recalcula en cada
    // consulta.
    std::uint64_t pasadaGlobal_ = 0;
    Transform* globalDePasada_ = nullptr;
    bool globalSigueHueso_ = true;
    std::uint32_t versionSerializacionLectura_ = 1;
    std::uint32_t flagsSerializacionLectura_ = 0;
    // Indice por tipo de las consultas getComponent<T>: para cada tipo pedido
    // guarda el resultado del recorrido de la lista (el primer componente, en
    // orden de insercion, que es un T o deriva de T; nullptr si no hay). Asi
    // una consulta repetida, presente o ausente, no vuelve a recorrer la lista
    // ni a hacer dynamic_cast por nodo. Se vacia en cada alta, baja o
    // extraccion de componentes y al vaciar la lista; la version const de
    // getComponent lo completa, por eso es mutable (la escena es de un solo
    // hilo). La clave es la direccion del type_info del tipo pedido.
    struct ConsultaPorTipo {
        const std::type_info* tipo;
        void* componente;
    };
    mutable std::vector<ConsultaPorTipo> consultasPorTipo_;
    // Contador del registro de escena en el que esta la entidad (nullptr
    // fuera de una escena). Cada alta, baja o extraccion de componentes lo
    // incrementa para que el registro rearme sus vistas por tipo.
    std::uint64_t* contadorCambiosComponentes_ = nullptr;

    void invalidarConsultasPorTipo() noexcept {
        consultasPorTipo_.clear();
        // El Transform, el SocketHueso o el AnimadorEsqueletico que usa el
        // global pueden haber cambiado.
        avisarCambioJerarquia();
    }
    void avisarCambioComponentes() noexcept {
        if (contadorCambiosComponentes_) ++*contadorCambiosComponentes_;
    }

    // Resuelve getComponent<T> desde el indice o, la primera vez, con el
    // recorrido de la lista, y anota el resultado.
    template <typename T>
    T* buscarComponente() const {
        const std::type_info* clave = &typeid(T);
        for (const ConsultaPorTipo& consulta : consultasPorTipo_) {
            if (consulta.tipo == clave) return static_cast<T*>(consulta.componente);
        }
        T* encontrado = nullptr;
        if (components && !components->isEmpty()) {
            Position<Component*>* position = components->first();
            while (position != nullptr) {
                if (auto* component = dynamic_cast<T*>(position->getElement())) {
                    encontrado = component;
                    break;
                }
                position = (position != components->last()) ? components->next(position) : nullptr;
            }
        }
        consultasPorTipo_.push_back({clave, static_cast<void*>(encontrado)});
        return encontrado;
    }

    void clearComponents();

    // Atributos que son de la entidad concreta (id, nombre, estado, tag).
    virtual std::uint32_t serializeFlags() const { return 0u; }
    virtual void serializeLocalAtributes() = 0;
    virtual void deserializeLocalAtributes() = 0;

    // Bloques del binario que no dependen del tipo de entidad.
    void serializeGlobalAtributes();
    void serializeExternalAtributes();
    void serializeTransformOrigin();
    void deserializeGlobalAtributes();
    void deserializeExternalAtributes();
    void deserializeTransformOrigin();
    void serializeEntityComponents();
    // Los componentes se crean con su dueno (y su hook de post-carga lo
    // recibe), asi que quien los lee pasa el objeto que los contiene.
    void deserializeEntityComponents(GameObject& owner);
    // Punto de extension: una entidad concreta (p. ej. el modelo, que guarda
    // la ruta del archivo) escribe despues su parte propia.
    virtual void serializeEntity();
    virtual void deserializeEntity();

public:
    static constexpr std::uint32_t kObjetoFlagNombreExtendido = 1u << 0;

    Entity();
    Entity(Entity* origin);
    virtual ~Entity();

    Binario* getMyBinario();
    void setOriginTransform(Transform* newOriginTransform);
    Transform* getOriginTransform() const { return transformOrigin; }

    void setParentEntity(Entity* parent);
    Entity* getParentEntity() const { return parentEntity; }
    const std::vector<Entity*>& getChildEntities() const { return childEntities; }

    // Componentes: la entidad es duena de los suyos. addComponent devuelve
    // true si el componente quedo agregado y false si se rechazo. La lista
    // que devuelve getComponents() es de solo consulta: las altas y bajas
    // pasan por addComponent, deleteComponent y extractComponent, que
    // mantienen el indice por tipo de getComponent<T>.
    bool addComponent(Component* component);
    bool addComponent(std::unique_ptr<Component> component);
    void deleteComponent(Component* component);
    std::unique_ptr<Component> extractComponent(Component* component);
    Component* getComponentByName(const std::string& typeName);
    // El registro de escena pasa su contador de cambios de componentes al
    // registrar la entidad y nullptr al sacarla; fuera de una escena las
    // altas y bajas de componentes no avisan a nadie.
    void fijarContadorCambiosComponentes(std::uint64_t* contador) noexcept {
        contadorCambiosComponentes_ = contador;
    }
    const Component* getComponentByName(const std::string& typeName) const;
    bool hasComponent(const std::string& typeName) const;
    ListaDE<Component*>* getComponents();
    const ListaDE<Component*>* getComponents() const { return components.get(); }

    // Primer componente, en orden de insercion, que es un T o deriva de T
    // (getComponent<Collider>() encuentra cualquier collider); nullptr si no
    // hay. La respuesta sale del indice por tipo de la entidad.
    template <typename T>
    T* getComponent() {
        return buscarComponente<std::remove_cv_t<T>>();
    }

    // Version de solo lectura: deja consultar los componentes de un objeto
    // constante (por ejemplo, para resolver el material de una region sin
    // poder modificar el objeto). Comparte el indice con la version mutable.
    template <typename T>
    const T* getComponent() const {
        return buscarComponente<std::remove_cv_t<T>>();
    }

    // Devuelven false si el archivo binario no se pudo abrir (sin directorio,
    // sin permisos): quien llama (SceneSerializer) lo avisa en el log en vez de
    // dejar que cada write()/read() falle en silencio. El nombre del archivo
    // lo decide el derivado (cada entidad se guarda en su propio archivo).
    virtual bool saveEntity(std::string filename) = 0;
    virtual bool loadEntity(std::string filename) = 0;

    // Cambios que pueden cambiar un transform global sin escribir ningun
    // Transform: el padre, el transform de origen o los componentes de una
    // entidad. Cada uno incrementa un contador global del proceso.
    static void avisarCambioJerarquia() noexcept;

    // Pasada de transforms globales en preorden (la usa SceneRegistry).
    // empezarPasadaTransforms devuelve el numero de la pasada nueva;
    // actualizarGlobalEnPasada calcula el global de la entidad con el de su
    // padre, que en preorden ya paso por la misma pasada, y lo fija;
    // terminarPasadaTransforms anota los contadores de revisiones de
    // Transform y de cambios de jerarquia. Mientras ninguno de los dos
    // cambie, getGlobalTransform de una entidad fijada por esa pasada
    // devuelve el resultado fijado sin subir por los padres.
    static std::uint64_t empezarPasadaTransforms() noexcept;
    void actualizarGlobalEnPasada(std::uint64_t pasada);
    static void terminarPasadaTransforms(std::uint64_t pasada) noexcept;
    // true si la pasada sigue vigente: es la ultima que termino y desde
    // entonces no cambio ningun Transform ni ninguna jerarquia.
    static bool pasadaTransformsVigente(std::uint64_t pasada) noexcept;

    // Transform global (el local compuesto con el de los padres). Sin padre
    // ni transform de origen, o con un padre cuyo global es la identidad,
    // devuelve el Transform local; si no, devuelve globalTransformCache, cuya
    // direccion no cambia mientras la entidad viva. El calculo se repite solo
    // si cambio la revision del Transform local o la del global del padre, o
    // si el objeto esta pegado a un hueso con un SocketHueso activo (entonces
    // se recalcula en cada consulta). Despues de una pasada en preorden
    // vigente devuelve el resultado fijado por la pasada, que es el mismo.
    virtual Transform* getGlobalTransform();

private:
    // Compone el Transform local con el global del padre (o el transform de
    // origen); nullptr como padre devuelve el local.
    Transform* calcularGlobal(Transform* local, Transform* parentGlobal);
};

#endif
