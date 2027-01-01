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
#include "ScriptGameObjectDetalle.h"

namespace MotorScript {

namespace {

// El handle de interfaz es un puntero opaco al InterfaceComponent del objeto;
// la tabla de servicios lo trata como void* y aca se reinterpreta.
InterfaceComponent* componenteInterfaz(const void* interfaz) {
    return const_cast<InterfaceComponent*>(
        static_cast<const InterfaceComponent*>(interfaz));
}

bool estaEnBajasPendientesInterfaz(const GameObject* objeto) {
    for (const BajaPendiente& marcado : bajasPendientes_) {
        if (mismoObjeto(marcado.objeto, marcado.handle, objeto)) return true;
    }
    return false;
}

template <typename Extractor>
auto buscarInterfazPriorizandoActivo(const char* nombreObjeto,
                                     Extractor&& extraer)
    -> decltype(extraer(*static_cast<GameObject*>(nullptr))) {
    using Resultado = decltype(extraer(*static_cast<GameObject*>(nullptr)));
    if (!g_escena || !nombreObjeto) return nullptr;
    auto* lista = g_escena->getGameObjects();
    if (!lista || lista->isEmpty()) return nullptr;

    Resultado respaldoInactivo = nullptr;
    for (auto* nodo = lista->first(); nodo;
         nodo = (nodo != lista->last()) ? lista->next(nodo) : nullptr) {
        GameObject* o = nodo->getElement();
        if (!o || estaEnBajasPendientesInterfaz(o) ||
            std::strcmp(nombreDelObjeto(o), nombreObjeto) != 0) {
            continue;
        }
        Resultado candidato = extraer(*o);
        if (!candidato) continue;
        if (o->estaActivoEnJerarquia()) return candidato;
        if (!respaldoInactivo) respaldoInactivo = candidato;
    }
    return respaldoInactivo;
}

void sincronizarRigidBodiesSubarbol(GameObject* nodo) {
    if (!nodo) return;
    if (RigidBody* body = nodo->getComponent<RigidBody>()) {
        body->setDuenoActivo(nodo->estaActivoEnJerarquia());
    }
    for (Entity* e : nodo->getChildEntities()) {
        if (auto* hijo = dynamic_cast<GameObject*>(e)) {
            sincronizarRigidBodiesSubarbol(hijo);
        }
    }
}

}  // namespace

void* serviciosInterfazDeObjeto(const char* nombreObjeto) {
    return buscarInterfazPriorizandoActivo(
        nombreObjeto,
        [](GameObject& o) { return o.getComponent<InterfaceComponent>(); });
}

bool serviciosInterfazActiva(const void* interfaz) {
    const InterfaceComponent* c =
        static_cast<const InterfaceComponent*>(interfaz);
    return c ? c->estaActiva() : false;
}

void serviciosInterfazEstablecerActiva(void* interfaz, bool activa) {
    InterfaceComponent* c = componenteInterfaz(interfaz);
    if (!c) return;
    c->setActivo(activa);
}

bool serviciosInterfazEstablecerEstado(void* interfaz, const char* jsonEstado) {
    if (!g_interfaces || !jsonEstado) return false;
    return g_interfaces->establecerEstado(componenteInterfaz(interfaz),
                                          jsonEstado);
}

bool serviciosInterfazEstablecerValor(void* interfaz, const char* clave,
                                      const char* valorJson) {
    if (!g_interfaces || !clave || !valorJson) return false;
    return g_interfaces->establecerValor(componenteInterfaz(interfaz), clave,
                                         valorJson);
}

const char* serviciosInterfazValor(void* interfaz, const char* rutaJson) {
    if (!g_interfaces || !rutaJson) return nullptr;
    return g_interfaces->valor(componenteInterfaz(interfaz), rutaJson);
}

namespace {

// --- Interfaz de juego NATIVA (Canvas que dibuja el motor) -----------------
// Mismas reglas que la interfaz web: el handle es opaco (un puntero al objeto
// que tiene el Canvas) y toda funcion tolera un handle nulo. Un widget es un
// elemento del Canvas y su identificador es el nombre de ese objeto.
GameObject* objetoCanvas(const void* interfaz) {
    return const_cast<GameObject*>(static_cast<const GameObject*>(interfaz));
}

Canvas* canvasDe(const void* interfaz) {
    GameObject* objeto = objetoCanvas(interfaz);
    return objeto ? objeto->getComponent<Canvas>() : nullptr;
}

GameObject* elementoDe(const void* interfaz, const char* idWidget) {
    GameObject* objeto = objetoCanvas(interfaz);
    if (!objeto || !idWidget) return nullptr;
    return RecolectorCanvas::elementoPorNombre(*objeto, idWidget);
}

// Texto del elemento: el suyo o, en un boton, el del primer hijo que lo tenga.
TextoUI* textoDe(GameObject& elemento, int profundidad = 0) {
    if (auto* texto = elemento.getComponent<TextoUI>()) return texto;
    if (profundidad > 8) return nullptr;
    for (Entity* e : elemento.getChildEntities()) {
        auto* hijo = dynamic_cast<GameObject*>(e);
        if (!hijo) continue;
        if (TextoUI* texto = textoDe(*hijo, profundidad + 1)) return texto;
    }
    return nullptr;
}

bool finitos(std::initializer_list<float> valores) {
    for (float v : valores)
        if (!std::isfinite(v)) return false;
    return true;
}

}  // namespace

void* serviciosInterfazNativaDeObjeto(const char* nombreObjeto) {
    return buscarInterfazPriorizandoActivo(
        nombreObjeto, [](GameObject& o) { return canvasQueContiene(o); });
}

bool serviciosInterfazNativaVisible(const void* interfaz) {
    const GameObject* objeto = objetoCanvas(interfaz);
    return objeto ? objeto->estaActivoEnJerarquia() : false;
}

void serviciosInterfazNativaEstablecerVisible(void* interfaz, bool visible) {
    GameObject* objeto = objetoCanvas(interfaz);
    if (!objeto) return;
    if (!canvasDe(interfaz)) {
        static bool advertenciaEmitida = false;
        if (!advertenciaEmitida) {
            advertenciaEmitida = true;
            std::cerr << "[interfaz] interfazNativaEstablecerVisible se llamo "
                         "sobre un objeto sin Canvas ('"
                      << nombreDelObjeto(objeto)
                      << "'); use api->fijarActivo para objetos generales.\n";
        }
    }
    objeto->setState(visible);
    sincronizarRigidBodiesSubarbol(objeto);
}

bool serviciosInterfazNativaEstablecerTexto(void* interfaz,
                                              const char* idWidget,
                                              const char* texto) {
    GameObject* elemento = elementoDe(interfaz, idWidget);
    TextoUI* t = elemento ? textoDe(*elemento) : nullptr;
    if (!t || !texto) return false;
    t->datos().texto = texto;
    return true;
}

bool serviciosInterfazNativaEstablecerVisibleWidget(void* interfaz,
                                                      const char* idWidget,
                                                      bool visible) {
    GameObject* elemento = elementoDe(interfaz, idWidget);
    if (!elemento) return false;
    elemento->setState(visible);
    return true;
}

bool serviciosInterfazNativaBotonPulsado(void* interfaz,
                                          const char* idWidget) {
    Canvas* c = canvasDe(interfaz);
    if (!c || !idWidget) return false;
    return c->sistema().fuePulsado(idWidget);
}

bool serviciosInterfazNativaEstablecerTamanoWidget(void* interfaz,
                                                   const char* idWidget,
                                                   float w, float h) {
    GameObject* elemento = elementoDe(interfaz, idWidget);
    auto* rt = elemento ? elemento->getComponent<RectTransformUI>() : nullptr;
    if (!rt || !finitos({w, h})) return false;
    rt->datos().tamano[0] = w;
    rt->datos().tamano[1] = h;
    return true;
}

bool serviciosInterfazNativaEstablecerColorWidget(void* interfaz,
                                                  const char* idWidget,
                                                  float r, float g, float b,
                                                  float a) {
    GameObject* elemento = elementoDe(interfaz, idWidget);
    if (!elemento || !finitos({r, g, b, a})) return false;
    // El color visible del elemento: el del panel, la imagen, el boton (su
    // color normal) o el texto, en ese orden.
    float* color = nullptr;
    if (auto* p = elemento->getComponent<PanelUI>()) color = p->datos().color;
    else if (auto* i = elemento->getComponent<ImagenUI>()) color = i->datos().color;
    else if (auto* bt = elemento->getComponent<BotonUI>()) color = bt->datos().colorNormal;
    else if (auto* t = elemento->getComponent<TextoUI>()) color = t->datos().color;
    if (!color) return false;
    color[0] = r;
    color[1] = g;
    color[2] = b;
    color[3] = a;
    return true;
}

bool serviciosInterfazNativaEstablecerPosicionWidget(void* interfaz,
                                                     const char* idWidget,
                                                     float x, float y) {
    GameObject* elemento = elementoDe(interfaz, idWidget);
    auto* rt = elemento ? elemento->getComponent<RectTransformUI>() : nullptr;
    if (!rt || !finitos({x, y})) return false;
    rt->datos().posicion[0] = x;
    rt->datos().posicion[1] = y;
    return true;
}

bool serviciosInterfazNativaBotonSobre(const void* interfaz,
                                       const char* idWidget) {
    const Canvas* c = canvasDe(interfaz);
    if (!c || !idWidget) return false;
    return c->sistema().estaSobre(idWidget);
}

bool serviciosInterfazNativaEstablecerTexturaWidget(void* interfaz,
                                                    const char* idWidget,
                                                    const char* ruta) {
    GameObject* elemento = elementoDe(interfaz, idWidget);
    auto* imagen = elemento ? elemento->getComponent<ImagenUI>() : nullptr;
    if (!imagen || !ruta) return false;
    imagen->datos().rutaTextura =
        ruta[0] ? EditorConfig::absolutizarRuta(ruta) : std::string();
    return true;
}

const char* serviciosInterfazNativaListarWidgets(const void* interfaz) {
    static thread_local std::string lista;
    lista.clear();
    GameObject* objeto = objetoCanvas(interfaz);
    if (!objeto) return "";
    const std::vector<std::string> nombres =
        RecolectorCanvas::nombresDeElementos(*objeto);
    for (std::size_t i = 0; i < nombres.size(); ++i) {
        if (i > 0) lista.push_back('\n');
        lista.append(nombres[i]);
    }
    return lista.c_str();
}

void* serviciosInterfazGraficaDeObjeto(const char* nombreObjeto) {
    return buscarInterfazPriorizandoActivo(
        nombreObjeto,
        [](GameObject& o) { return o.getComponent<InterfazGrafica>(); });
}

bool serviciosInterfazCapaActiva(const void* interfazGrafica,
                                 const char* idCapa) {
    const auto* ig = static_cast<const InterfazGrafica*>(interfazGrafica);
    if (!ig || !idCapa) return false;
    const CapaInterfaz* c = ig->buscarCapa(idCapa);
    return c ? c->activa : false;
}

bool serviciosInterfazCapaEstablecerActiva(void* interfazGrafica,
                                           const char* idCapa, bool activa) {
    auto* ig = static_cast<InterfazGrafica*>(interfazGrafica);
    if (!ig || !idCapa) return false;
    CapaInterfaz* c = ig->buscarCapa(idCapa);
    if (!c) return false;
    c->activa = activa;
    return true;
}

bool serviciosInterfazEstadoFijar(void* interfazGrafica, const char* clave,
                                  const char* valorJson) {
    auto* ig = static_cast<InterfazGrafica*>(interfazGrafica);
    if (!ig || !clave || !valorJson) return false;
    return ig->estado().establecer(clave, valorJson);
}

const char* serviciosInterfazEstadoLeer(const void* interfazGrafica,
                                        const char* clave) {
    static thread_local std::string buffer;
    buffer.clear();
    const auto* ig = static_cast<const InterfazGrafica*>(interfazGrafica);
    if (!ig || !clave) return "";
    buffer = ig->estado().leer(clave);
    return buffer.c_str();
}

bool serviciosInterfazCapaBotonPulsado(const void* interfazGrafica,
                                       const char* idCapa,
                                       const char* idWidget) {
    const auto* ig = static_cast<const InterfazGrafica*>(interfazGrafica);
    if (!ig || !idCapa || !idWidget) return false;
    const CapaInterfaz* c = ig->buscarCapa(idCapa);
    if (!c) return false;
    return c->sistemaNativo.fuePulsado(idWidget);
}

bool serviciosInterfazNativaBotonSostiene(const void* interfaz,
                                          const char* idWidget) {
    const Canvas* c = canvasDe(interfaz);
    if (!c || !idWidget) return false;
    return c->sistema().estaPulsado(idWidget);
}

bool serviciosInterfazCapaBotonSostiene(const void* interfazGrafica,
                                        const char* idCapa,
                                        const char* idWidget) {
    const auto* ig = static_cast<const InterfazGrafica*>(interfazGrafica);
    if (!ig || !idCapa || !idWidget) return false;
    const CapaInterfaz* c = ig->buscarCapa(idCapa);
    if (!c) return false;
    return c->sistemaNativo.estaPulsado(idWidget);
}

bool serviciosInterfazCapaBotonSobre(const void* interfazGrafica,
                                     const char* idCapa,
                                     const char* idWidget) {
    const auto* ig = static_cast<const InterfazGrafica*>(interfazGrafica);
    if (!ig || !idCapa || !idWidget) return false;
    const CapaInterfaz* c = ig->buscarCapa(idCapa);
    if (!c) return false;
    return c->sistemaNativo.estaSobre(idWidget);
}

bool serviciosInterfazNativaAlgunBotonSostenido(const void* interfaz) {
    const Canvas* c = canvasDe(interfaz);
    return c ? c->sistema().hayAlgunPulsado() : false;
}

bool serviciosInterfazCapaAlgunBotonSostenido(const void* interfazGrafica,
                                              const char* idCapa) {
    const auto* ig = static_cast<const InterfazGrafica*>(interfazGrafica);
    if (!ig || !idCapa) return false;
    const CapaInterfaz* c = ig->buscarCapa(idCapa);
    return c ? c->sistemaNativo.hayAlgunPulsado() : false;
}

bool serviciosInterfazNativaEstablecerAlfaGrupo(void* interfaz,
                                                const char* idWidget,
                                                float alfa) {
    if (!std::isfinite(alfa)) return false;
    GameObject* objetivo = nullptr;
    if (idWidget && idWidget[0]) {
        objetivo = elementoDe(interfaz, idWidget);
    }
    if (!objetivo) {
        GameObject* raiz = objetoCanvas(interfaz);
        if (raiz && (!idWidget || !idWidget[0] ||
                     std::strcmp(nombreDelObjeto(raiz), idWidget) == 0)) {
            objetivo = raiz;
        }
    }
    if (!objetivo) return false;
    GrupoUI* grupo = objetivo->getComponent<GrupoUI>();
    if (!grupo) {
        auto nuevo = std::make_unique<GrupoUI>();
        grupo = nuevo.get();
        objetivo->addComponent(std::move(nuevo));
    }
    grupo->datos().alfa = std::clamp(alfa, 0.0f, 1.0f);
    return true;
}

float serviciosInterfazNativaAlfaGrupo(const void* interfaz,
                                       const char* idWidget) {
    GameObject* objetivo = (idWidget && idWidget[0])
                               ? elementoDe(interfaz, idWidget)
                               : objetoCanvas(interfaz);
    if (!objetivo) return 1.0f;
    if (const auto* g = objetivo->getComponent<GrupoUI>()) {
        return std::clamp(g->datos().alfa, 0.0f, 1.0f);
    }
    return 1.0f;
}

float serviciosInterfazNativaValor(const void* interfaz, const char* idWidget) {
    GameObject* elemento = elementoDe(interfaz, idWidget);
    if (!elemento) return 0.0f;
    if (const auto* d = elemento->getComponent<DeslizadorUI>()) return d->datos().valor;
    if (const auto* c = elemento->getComponent<CasillaUI>()) return c->datos().marcada ? 1.0f : 0.0f;
    if (const auto* dp = elemento->getComponent<DesplegableUI>()) {
        return static_cast<float>(dp->datos().indiceSeleccionado);
    }
    return 0.0f;
}

bool serviciosInterfazNativaFijarValor(void* interfaz, const char* idWidget,
                                       float valor) {
    if (!std::isfinite(valor)) return false;
    GameObject* elemento = elementoDe(interfaz, idWidget);
    if (!elemento) return false;
    if (auto* d = elemento->getComponent<DeslizadorUI>()) {
        const float vmin = std::min(d->datos().valorMin, d->datos().valorMax);
        const float vmax = std::max(d->datos().valorMin, d->datos().valorMax);
        d->datos().valor = std::clamp(valor, vmin, vmax);
        return true;
    }
    if (auto* c = elemento->getComponent<CasillaUI>()) {
        c->datos().marcada = (valor >= 0.5f);
        return true;
    }
    if (auto* dp = elemento->getComponent<DesplegableUI>()) {
        const int maxIdx = dp->datos().opciones.empty()
                               ? 0
                               : static_cast<int>(dp->datos().opciones.size()) - 1;
        dp->datos().indiceSeleccionado = std::clamp(static_cast<int>(std::lround(valor)), 0, maxIdx);
        return true;
    }
    return false;
}

bool serviciosInterfazNativaMarcado(const void* interfaz, const char* idWidget) {
    GameObject* elemento = elementoDe(interfaz, idWidget);
    const auto* c = elemento ? elemento->getComponent<CasillaUI>() : nullptr;
    return c ? c->datos().marcada : false;
}

bool serviciosInterfazNativaFijarMarcado(void* interfaz, const char* idWidget,
                                         bool marcado) {
    GameObject* elemento = elementoDe(interfaz, idWidget);
    auto* c = elemento ? elemento->getComponent<CasillaUI>() : nullptr;
    if (!c) return false;
    c->datos().marcada = marcado;
    return true;
}

int serviciosInterfazNativaIndiceSeleccionado(const void* interfaz,
                                              const char* idWidget) {
    GameObject* elemento = elementoDe(interfaz, idWidget);
    const auto* dp = elemento ? elemento->getComponent<DesplegableUI>() : nullptr;
    return dp ? dp->datos().indiceSeleccionado : -1;
}

bool serviciosInterfazNativaFijarIndiceSeleccionado(void* interfaz,
                                                    const char* idWidget,
                                                    int indice) {
    GameObject* elemento = elementoDe(interfaz, idWidget);
    auto* dp = elemento ? elemento->getComponent<DesplegableUI>() : nullptr;
    if (!dp) return false;
    const int maxIdx = dp->datos().opciones.empty()
                           ? 0
                           : static_cast<int>(dp->datos().opciones.size()) - 1;
    dp->datos().indiceSeleccionado = std::clamp(indice, 0, maxIdx);
    return true;
}

bool serviciosInterfazNativaFijarOpciones(void* interfaz, const char* idWidget,
                                          const char* opcionesSaltoLinea) {
    GameObject* elemento = elementoDe(interfaz, idWidget);
    auto* dp = elemento ? elemento->getComponent<DesplegableUI>() : nullptr;
    if (!dp || !opcionesSaltoLinea) return false;
    dp->datos().opciones.clear();
    const std::string texto(opcionesSaltoLinea);
    std::size_t ini = 0;
    while (ini <= texto.size()) {
        const std::size_t fin = texto.find('\n', ini);
        std::string item = (fin == std::string::npos) ? texto.substr(ini)
                                                      : texto.substr(ini, fin - ini);
        if (!item.empty() && item.back() == '\r') item.pop_back();
        if (!item.empty()) dp->datos().opciones.push_back(std::move(item));
        if (fin == std::string::npos) break;
        ini = fin + 1;
    }
    const int maxIdx = dp->datos().opciones.empty()
                           ? 0
                           : static_cast<int>(dp->datos().opciones.size()) - 1;
    dp->datos().indiceSeleccionado = std::clamp(dp->datos().indiceSeleccionado, 0, maxIdx);
    return true;
}

bool serviciosInterfazNativaValorCambio(const void* interfaz,
                                        const char* idWidget) {
    const Canvas* c = canvasDe(interfaz);
    if (!c || !idWidget) return false;
    return c->sistema().valorCambio(idWidget);
}

}  // namespace MotorScript
