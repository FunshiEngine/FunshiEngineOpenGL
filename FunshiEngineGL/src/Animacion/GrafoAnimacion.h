/*
    FunshiEngineGL - Motor de juegos 3D con OpenGL e ImGui
    Copyright 2026 Gianfranco Ivan Enrique
    SPDX-License-Identifier: Apache-2.0
*/
#ifndef ANIMACION_GRAFO_ANIMACION_H
#define ANIMACION_GRAFO_ANIMACION_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

// Modulo CPU puro (sin OpenGL ni ImGui) para diagramas de estados de animacion
// (.animgraph.json). Sirve tanto para Animador2D (spritesheets), como para
// AnimadorTransform (clips .anim.json) y AnimadorEsqueletico (clips 3D).

enum class TipoParametroAnimacion : std::uint8_t {
    Bool = 0,
    Int = 1,
    Float = 2,
    Trigger = 3
};

struct ParametroAnimacion {
    std::string nombre;
    TipoParametroAnimacion tipo = TipoParametroAnimacion::Bool;
    bool valorBool = false;
    int valorInt = 0;
    float valorFloat = 0.0f;
};

enum class TipoEstadoAnimacion : std::uint8_t {
    Sprite2D = 0,
    Transform = 1,
    Esqueletico = 2
};

struct EstadoAnimacion {
    int id = 1;
    std::string nombre = "Idle";
    float posX = 120.0f;
    float posY = 120.0f;
    bool esInicial = false;

    TipoEstadoAnimacion tipo = TipoEstadoAnimacion::Sprite2D;

    // Configuracion Sprite2D (Animador2D)
    std::string rutaTextura;  // Opcional: si esta vacia conserva la del SpriteRenderer
    int columnas = 1;
    int filas = 1;
    int primerFrame = 0;
    int ultimoFrame = -1;
    float fps = 8.0f;

    // Configuracion Transform (AnimadorTransform) o Esqueletico (AnimadorEsqueletico)
    std::string rutaClip;     // .anim.json o nombre del clip esqueletico
    float velocidad = 1.0f;
    float duracionBlend = 0.2f;
    bool bucle = true;
};

enum class OperadorCondicionAnim : std::uint8_t {
    EsTrue = 0,
    EsFalse = 1,
    Igual = 2,
    Distinto = 3,
    Mayor = 4,
    MayorIgual = 5,
    Menor = 6,
    MenorIgual = 7,
    Disparado = 8
};

struct CondicionTransicionAnim {
    std::string parametro;
    OperadorCondicionAnim operador = OperadorCondicionAnim::EsTrue;
    float umbralFloat = 0.0f;
    int umbralInt = 0;
};

// desdeId == kIdCualquierEstado indica una transicion desde "Cualquier Estado" (Any State).
inline constexpr int kIdCualquierEstado = -1;

struct TransicionAnimacion {
    int id = 1;
    int desdeId = 1;
    int haciaId = 2;
    bool esperarFinClip = false;
    float duracionBlend = 0.15f;
    std::vector<CondicionTransicionAnim> condiciones;
    // Ajuste manual del arco en coordenadas de mundo respecto al punto medio.
    bool controlManual = false;
    float controlOffsetX = 0.0f;
    float controlOffsetY = 0.0f;
};

struct GrafoAnimacion {
    std::string nombre = "NuevoGrafo";
    float posCualquierEstadoX = 40.0f;
    float posCualquierEstadoY = 40.0f;
    std::vector<ParametroAnimacion> parametros;
    std::vector<EstadoAnimacion> estados;
    std::vector<TransicionAnimacion> transiciones;

    int siguienteIdEstado() const noexcept;
    int siguienteIdTransicion() const noexcept;
    const EstadoAnimacion* buscarEstado(int id) const noexcept;
    EstadoAnimacion* buscarEstado(int id) noexcept;
    const EstadoAnimacion* buscarEstadoPorNombre(const std::string& nombre) const noexcept;
    const EstadoAnimacion* estadoInicial() const noexcept;
    const ParametroAnimacion* buscarParametro(const std::string& nombre) const noexcept;
    ParametroAnimacion* buscarParametro(const std::string& nombre) noexcept;

    // Crea un grafo base listo para usar con un estado inicial "Idle".
    static GrafoAnimacion crearPorDefecto(const std::string& nombre = "Controlador");
};

bool cargarGrafoAnimacionDesdeJson(const std::string& rutaAbsoluta,
                                   GrafoAnimacion& out,
                                   std::string& error);
bool guardarGrafoAnimacionAJson(const std::string& rutaAbsoluta,
                                const GrafoAnimacion& grafo,
                                std::string& error);

// Evaluador en tiempo de ejecucion de un GrafoAnimacion: mantiene los valores
// vivos de parametros, el estado activo y evalua transiciones cada frame.
class MaquinaEstadosAnimacion {
public:
    void reiniciarConGrafo(const GrafoAnimacion* grafo);
    void actualizarReferenciaGrafo(const GrafoAnimacion* grafo);

    void setBool(const std::string& nombre, bool valor);
    void setInt(const std::string& nombre, int valor);
    void setFloat(const std::string& nombre, float valor);
    void dispararTrigger(const std::string& nombre);
    void limpiarTriggers();

    bool getBool(const std::string& nombre, bool defecto = false) const;
    int getInt(const std::string& nombre, int defecto = 0) const;
    float getFloat(const std::string& nombre, float defecto = 0.0f) const;

    int estadoActualId() const noexcept { return estadoActualId_; }
    const EstadoAnimacion* estadoActual() const noexcept;
    std::string nombreEstadoActual() const;
    bool forzarEstadoPorId(int id);
    bool forzarEstadoPorNombre(const std::string& nombre);

    // Evalua transiciones salientes (y desde Any State). Devuelve true si hubo
    // cambio de estado (y llena blendOut con la duracion de blend pedida).
    bool evaluarTransiciones(bool clipFinalizado, float* blendOut = nullptr);

    // La proxima evaluacion vuelve a resolver los indices de parametros y
    // transiciones. Se llama cuando el grafo referenciado se modifico en el
    // lugar (reiniciarConGrafo y actualizarReferenciaGrafo ya lo hacen).
    void invalidarIndices() noexcept { indicesValidos_ = false; }

private:
    // Valores vivos de un nombre de parametro: uno por tipo, cada uno
    // presente o ausente (ausente: las lecturas usan el valor por defecto).
    struct ValoresParametro {
        bool tieneBool = false;
        bool valorBool = false;
        bool tieneInt = false;
        int valorInt = 0;
        bool tieneFloat = false;
        float valorFloat = 0.0f;
        bool tieneTrigger = false;
        bool valorTrigger = false;
    };
    // Condicion resuelta: indice en valores_ de los valores de su parametro y
    // del primer parametro declarado con ese nombre (-1 si no hay).
    struct CondicionResuelta {
        int valores = -1;
        int parametro = -1;
    };

    int indiceValores(const std::string& nombre);
    const ValoresParametro* buscarValores(const std::string& nombre) const;
    int indiceParametro(const std::string& nombre) const;
    CondicionResuelta resolverCondicion(const CondicionTransicionAnim& cond) const;
    void asegurarIndices();
    bool condicionesResueltas(std::size_t transicion) const;
    bool cumpleCondicion(const CondicionTransicionAnim& cond,
                         const CondicionResuelta& resuelta) const;
    void consumirTriggersDe(std::size_t transicion);

    const GrafoAnimacion* grafo_ = nullptr;
    int estadoActualId_ = 0;
    // Valores vivos por nombre: los setters y getters buscan el nombre una
    // vez; las condiciones resueltas guardan el indice.
    std::unordered_map<std::string, int> indiceValores_;
    std::vector<ValoresParametro> valores_;
    // Indices resueltos del grafo referenciado.
    bool indicesValidos_ = false;
    std::size_t parametrosResueltos_ = 0;
    std::size_t transicionesResueltas_ = 0;
    // Condiciones de todas las transiciones en orden; las de la transicion t
    // estan en [primeraCondicion_[t], primeraCondicion_[t + 1]).
    std::vector<CondicionResuelta> condiciones_;
    std::vector<std::size_t> primeraCondicion_;
    // Pares (desdeId, indice de transicion) ordenados por estado de origen y,
    // dentro de cada origen, por orden en el grafo.
    std::vector<std::pair<int, int>> transicionesPorOrigen_;
};

#endif  // ANIMACION_GRAFO_ANIMACION_H
