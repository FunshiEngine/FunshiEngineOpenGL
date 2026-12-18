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
#include "EditorConfig.h"

#include "ConfigPersistence.h"
#include "ProjectManager.h"
#include "ProjectPaths.h"
#include "../Herramientas/PathUtils.h"

// ============================================================================
// Configuracion del editor: fachada sobre la UNICA implementacion del esquema
// (ConfigPersistence, JSON con nlohmann vendoriado en External/nlohmann) y de
// las rutas (ProjectPaths), mas el estado en memoria (Datos) y el guardado
// diferido de la configuracion general. El ciclo de vida de los proyectos
// (CRUD, migraciones y estructura en disco) vive en ProjectManager; aqui solo
// se delega. Carga tolerante: si el archivo falta, esta corrupto o le faltan
// campos, se quedan los valores por defecto y se conserva lo que si se pudo
// leer. El binario solo persiste datos de escena, no configuracion.
// ============================================================================

// ============================================================================
// Rutas del motor: una sola fuente de verdad es ProjectPaths (mismo ancla, el
// directorio del ejecutable). Estas funciones quedan como fachada estable que
// ya usan main, escenas, tests y el exportador; toda la composicion de rutas
// vive en ProjectPaths.
// ============================================================================

std::string EditorConfig::directorioBaseDatos() {
    return ProjectPaths::directorioBase();
}

std::string EditorConfig::directorioProyects() {
    return ProjectPaths::directorioProyects();
}

std::string EditorConfig::directorioConfiguraciones() {
    return ProjectPaths::directorioConfiguraciones();
}

std::string EditorConfig::directorioProyecto(const std::string& nombreProyecto) {
    return ProjectPaths::directorioProyecto(nombreProyecto);
}

std::string EditorConfig::directorioMemory(const std::string& nombreProyecto) {
    return ProjectPaths::directorioMemory(nombreProyecto);
}

std::string EditorConfig::directorioSrc(const std::string& nombreProyecto) {
    return ProjectPaths::directorioSrc(nombreProyecto);
}

std::string EditorConfig::nombreRaizSrc(const std::string& nombreProyecto) {
    return ProjectPaths::nombreRaizSrc(nombreProyecto);
}

std::string EditorConfig::rutaConfiguracionGeneral() {
    return ProjectPaths::rutaConfiguracionGeneral();
}

std::string EditorConfig::rutaConfiguracionProyecto(const std::string& nombreProyecto) {
    return ProjectPaths::rutaConfiguracionProyecto(nombreProyecto);
}

std::string EditorConfig::rutaConfiguracion(const std::string& nombreProyecto) {
    // Alias de compatibilidad: apunta a la configuracion del proyecto.
    return rutaConfiguracionProyecto(nombreProyecto);
}

std::string EditorConfig::directorioBinarios(const std::string& nombreProyecto) {
    return ProjectPaths::directorioBinarios(nombreProyecto);
}

std::string EditorConfig::rutaScenePrefijo(const std::string& nombreProyecto) {
    return ProjectPaths::rutaScenePrefijo(nombreProyecto);
}

std::string EditorConfig::rutaSceneBBDD(const std::string& nombreProyecto) {
    return ProjectPaths::rutaSceneBBDD(nombreProyecto);
}

std::string EditorConfig::rutaSceneDir(const std::string& nombreProyecto) {
    return ProjectPaths::rutaSceneDir(nombreProyecto);
}

std::string EditorConfig::rutaImguiIni(const std::string& nombreProyecto) {
    return ProjectPaths::rutaImguiIni(nombreProyecto);
}

std::string EditorConfig::directorioScripts(const std::string& nombreProyecto) {
    return ProjectPaths::directorioScripts(nombreProyecto);
}

std::string EditorConfig::directorioExportaciones() {
    return ProjectPaths::directorioExportaciones();
}

std::string EditorConfig::directorioExportacion(const std::string& nombreExportacion) {
    return ProjectPaths::directorioExportacion(nombreExportacion);
}

void EditorConfig::asegurarEstructuraProyecto(const std::string& nombreProyecto) {
    // Toda la estructura y las migraciones legacy viven en ProjectManager:
    // aqui solo se delega (las rutas que usa ProjectManager coinciden con las
    // de ProjectPaths, que alimenta a EditorConfig).
    ProjectManager::asegurarEstructuraBase();
    const std::string nombre =
        nombreProyecto.empty() ? "Nuevo Proyecto" : nombreProyecto;
    ProjectManager::crearProyecto(nombre);
}

std::string EditorConfig::rutaPorDefecto() {
    // La "ruta por defecto" al arrancar sin argumento es la config general,
    // que vive en la raiz de FunshiEngine-DATA junto a las carpetas de proyecto.
    // Desde ahi se lee el ultimo proyecto abierto para saber que proyecto cargar.
    return rutaConfiguracionGeneral();
}

void EditorConfig::asegurarEstructuraBase() {
    // Solo la base y las migraciones legacy; NO crea proyecto (eso es una
    // decision del usuario). Toda la logica vive en ProjectManager.
    ProjectManager::asegurarEstructuraBase();
}

bool EditorConfig::renombrarProyecto(const std::string& viejo,
                                     const std::string& nuevo) {
    return ProjectManager::renombrarProyecto(viejo, nuevo);
}

bool EditorConfig::eliminarProyecto(const std::string& nombre) {
    return ProjectManager::eliminarProyecto(nombre);
}

std::string EditorConfig::directorioProyectoPorDefecto() {
    return directorioMemory("Nuevo Proyecto");
}

// ============================================================================
// Raiz de assets activa (src<nombre> del proyecto abierto) y conversion de
// rutas para la serializacion portable (ver EditorConfig.h).
// ============================================================================

namespace {

// Raiz de assets del proyecto abierto en main; vacia cuando no hay proyecto
// (tests, menú). Con raiz vacia las rutas se guardan/cargan tal cual.
std::string& raizAssets() {
    static std::string raiz;
    return raiz;
}

// La regla de "esta ruta cae bajo este prefijo" vive en PathUtils (rutaBajo),
// compartida por todos los que cotejan rutas: en Windows '/' y '\' equivalen
// para el sistema de archivos y el motor mezcla los dos (ProjectPaths arma
// con '/', el explorador trae '\' de std::filesystem). Cotejarlos en literal
// hacia que mover/renombrar no reescribiera ninguna referencia.

// Heuristica de ruta absoluta (legacy): empieza con separador (unix/windows)
// o con letra de unidad ("C:"). Los almacenados relativos (nuevo formato)
// nunca empiezan asi.
bool esRutaAbsoluta(const std::string& ruta) {
    if (ruta.empty()) return false;
    if (ruta[0] == '/' || ruta[0] == '\\') return true;
    return ruta.size() >= 2 &&
           std::isalpha(static_cast<unsigned char>(ruta[0])) && ruta[1] == ':';
}

} // namespace

void EditorConfig::fijarRaizAssets(const std::string& srcRoot) noexcept {
    raizAssets() = srcRoot;
}

void EditorConfig::limpiarRaizAssets() noexcept {
    raizAssets().clear();
}

bool EditorConfig::hayRaizAssets() noexcept {
    return !raizAssets().empty();
}

const std::string& EditorConfig::raizAssetsFijada() noexcept {
    return raizAssets();
}

std::string EditorConfig::relativizarRuta(const std::string& rutaAbsoluta) {
    const std::string& raiz = raizAssets();
    if (raiz.empty() || !rutaBajo(rutaAbsoluta, raiz)) return rutaAbsoluta;
    if (rutaAbsoluta.size() == raiz.size()) return std::string();
    return rutaAbsoluta.substr(raiz.size() + 1);
}

std::string EditorConfig::absolutizarRuta(const std::string& rutaGuardada) {
    const std::string& raiz = raizAssets();
    if (raiz.empty() || rutaGuardada.empty() || esRutaAbsoluta(rutaGuardada))
        return rutaGuardada;
    return raiz + "/" + rutaGuardada;
}

std::string EditorConfig::reemplazarPrefijoRuta(const std::string& ruta,
                                                const std::string& anterior,
                                                const std::string& reemplazo) {
    if (anterior.empty() || anterior == reemplazo || !rutaBajo(ruta, anterior))
        return std::string();
    return reemplazo + ruta.substr(anterior.size());
}

// ============================================================================
// Carga: la funcion publica `cargar` es el punto de entrada historico;
// delega en cargarGeneral + cargarProyecto para el arranque completo.
// ============================================================================

void EditorConfig::cargar(const std::string& ruta) {
    // ruta puede ser la config general (nueva) o la legacy; en ambos casos
    // cargamos primero la config general para obtener nombreProyecto, y luego
    // la config especifica de ese proyecto.
    cargarGeneral(ruta.empty() ? rutaConfiguracionGeneral() : ruta);
    cargarProyecto(datos_.nombreProyecto);
}

void EditorConfig::cargarGeneral(const std::string& ruta) {
    // Una sola implementacion del esquema JSON: ConfigPersistence (y una sola
    // de rutas: ProjectPaths). Este metodo solo vuelca los campos de la config
    // general; los de proyecto no se tocan. Archivo ausente/corrupto/parcial ->
    // los defaults que trae ConfigPersistence::General.
    const ConfigPersistence::General g = ConfigPersistence::cargarGeneral(ruta);

    datos_.version = g.version;
    if (!g.ultimoProyecto.empty())
        datos_.nombreProyecto = g.ultimoProyecto;
    datos_.idioma = g.idioma;
    datos_.sensibilidadCamara = g.sensibilidadCamara;
    datos_.sensibilidadMovimientoCamara = g.sensibilidadMovimientoCamara;
    datos_.volumenMaestro = g.volumenMaestro;
    datos_.escalaInterfaz = g.escalaInterfaz;
    datos_.apariencia = g.apariencia;
    datos_.perfilesAtajos = g.perfilesAtajos;
    datos_.atajosEditor = g.perfilesAtajos.global3D;
    datos_.modsMotor = g.mods;
}

void EditorConfig::cargarProyecto(const std::string& nombreProyecto,
                                  const std::string& ruta) {
    const ConfigPersistence::Proyecto p =
        ConfigPersistence::cargarProyecto(nombreProyecto, ruta);

    datos_.version = p.version;
    datos_.ventanaCamarasAbierta = p.ventanaCamarasAbierta;
    datos_.gizmoOperacion = p.gizmoOperacion;
    datos_.gizmoGlobal = p.gizmoGlobal;
    datos_.camaraActivaId = p.camaraActivaId;
    datos_.camaraEdicion = p.camaraEdicion;
    datos_.escenaAbierta = p.escenaAbierta;
    datos_.estadoEscenas = p.escenas;
    datos_.dimension = p.dimension;
    // Se asigna entero (y no se fusiona) para que entrar a un proyecto sin
    // configuracion arranque en defaults en lugar de heredar los del anterior.
    datos_.estadoVentanas = p.estadoVentanas;
    datos_.modsProyecto = p.mods;

    baseProyectoDisco_.version = p.version;
    baseProyectoDisco_.ventanaCamarasAbierta = p.ventanaCamarasAbierta;
    baseProyectoDisco_.gizmoOperacion = p.gizmoOperacion;
    baseProyectoDisco_.gizmoGlobal = p.gizmoGlobal;
    baseProyectoDisco_.camaraActivaId = p.camaraActivaId;
    baseProyectoDisco_.camaraEdicion = p.camaraEdicion;
    baseProyectoDisco_.escenaAbierta = p.escenaAbierta;
    baseProyectoDisco_.escenas = p.escenas;
    baseProyectoDisco_.dimension = p.dimension;
    baseProyectoDisco_.estadoVentanas = p.estadoVentanas;
    baseProyectoDisco_.mods = p.mods;
    rutaBaseProyectoDisco_ =
        ruta.empty() ? ProjectPaths::rutaConfiguracionProyecto(nombreProyecto) : ruta;
    tieneBaseProyectoDisco_ = true;
}

bool EditorConfig::recargarProyectoExterno(const std::string& nombreProyecto,
                                           const std::string& ruta) {
    const std::string rutaReal =
        ruta.empty() ? ProjectPaths::rutaConfiguracionProyecto(nombreProyecto) : ruta;
    const ConfigPersistence::Proyecto disco =
        ConfigPersistence::cargarProyecto(nombreProyecto, rutaReal);

    if (!tieneBaseProyectoDisco_ || rutaBaseProyectoDisco_ != rutaReal) {
        cargarProyecto(nombreProyecto, rutaReal);
        return true;
    }

    bool cambio = false;
    auto adoptarSiNoTocado = [&cambio](auto& local, const auto& base,
                                       const auto& valDisco) {
        if (valDisco != base && local == base) {
            local = valDisco;
            cambio = true;
        }
    };
    adoptarSiNoTocado(datos_.ventanaCamarasAbierta,
                      baseProyectoDisco_.ventanaCamarasAbierta,
                      disco.ventanaCamarasAbierta);
    adoptarSiNoTocado(datos_.gizmoOperacion, baseProyectoDisco_.gizmoOperacion,
                      disco.gizmoOperacion);
    adoptarSiNoTocado(datos_.gizmoGlobal, baseProyectoDisco_.gizmoGlobal,
                      disco.gizmoGlobal);
    adoptarSiNoTocado(datos_.camaraActivaId, baseProyectoDisco_.camaraActivaId,
                      disco.camaraActivaId);
    adoptarSiNoTocado(datos_.camaraEdicion, baseProyectoDisco_.camaraEdicion,
                      disco.camaraEdicion);

    auto fusionarMapa = [&cambio](auto& local, const auto& baseMap,
                                  const auto& discoMap) {
        for (const auto& [k, vDisco] : discoMap) {
            const auto itBase = baseMap.find(k);
            const auto itLocal = local.find(k);
            const bool cambioExterno = (itBase == baseMap.end() || itBase->second != vDisco);
            const bool tocadoLocal =
                (itBase == baseMap.end()) ? (itLocal != local.end())
                                          : (itLocal == local.end() || itLocal->second != itBase->second);
            if (cambioExterno && !tocadoLocal) {
                local[k] = vDisco;
                cambio = true;
            }
        }
        for (const auto& [k, vBase] : baseMap) {
            if (discoMap.find(k) == discoMap.end()) {
                const auto itLocal = local.find(k);
                if (itLocal != local.end() && itLocal->second == vBase) {
                    local.erase(itLocal);
                    cambio = true;
                }
            }
        }
    };
    fusionarMapa(datos_.estadoEscenas, baseProyectoDisco_.escenas, disco.escenas);
    fusionarMapa(datos_.estadoVentanas, baseProyectoDisco_.estadoVentanas,
                 disco.estadoVentanas);
    fusionarMapa(datos_.modsProyecto, baseProyectoDisco_.mods, disco.mods);

    baseProyectoDisco_.version = disco.version;
    baseProyectoDisco_.ventanaCamarasAbierta = disco.ventanaCamarasAbierta;
    baseProyectoDisco_.gizmoOperacion = disco.gizmoOperacion;
    baseProyectoDisco_.gizmoGlobal = disco.gizmoGlobal;
    baseProyectoDisco_.camaraActivaId = disco.camaraActivaId;
    baseProyectoDisco_.camaraEdicion = disco.camaraEdicion;
    baseProyectoDisco_.escenaAbierta = disco.escenaAbierta;
    baseProyectoDisco_.escenas = disco.escenas;
    baseProyectoDisco_.dimension = disco.dimension;
    baseProyectoDisco_.estadoVentanas = disco.estadoVentanas;
    baseProyectoDisco_.mods = disco.mods;
    return cambio;
}

// ============================================================================
// Guardado
// ============================================================================

void EditorConfig::guardar(const std::string& ruta) {
    // Guardado completo de compatibilidad: guarda general + proyecto.
    // En el flujo nuevo, main llama a guardarGeneral/guardarProyecto por separado.
    guardarGeneral(ruta);
    guardarProyecto(datos_.nombreProyecto);
}

void EditorConfig::guardarGeneral(const std::string& ruta) {
    ConfigPersistence::General g;
    g.version = datos_.version;
    // Ultimo proyecto abierto: al arrancar se retoma este proyecto sin pedir al
    // usuario. Con el nombre vacio (primer arranque sin proyecto elegido) la
    // clave no la escribe ConfigPersistence::guardarGeneral: de lo contrario al
    // releer quedaria "Nuevo Proyecto" y se crearian sus carpetas solas.
    g.ultimoProyecto = datos_.nombreProyecto;
    g.idioma = datos_.idioma;
    g.sensibilidadCamara = datos_.sensibilidadCamara;
    g.sensibilidadMovimientoCamara = datos_.sensibilidadMovimientoCamara;
    g.volumenMaestro = datos_.volumenMaestro;
    g.escalaInterfaz = datos_.escalaInterfaz;
    g.apariencia = datos_.apariencia;
    if (datos_.perfilesAtajos.global3D == MapaAtajosEditor::porDefecto3D() &&
        datos_.atajosEditor != MapaAtajosEditor::porDefecto3D()) {
        datos_.perfilesAtajos.global3D = datos_.atajosEditor;
    }
    g.perfilesAtajos = datos_.perfilesAtajos;
    g.atajosEditor = datos_.perfilesAtajos.global3D;
    g.mods = datos_.modsMotor;

    ConfigPersistence::guardarGeneral(g, ruta);

    // Fin del guardado diferido: hubo escritura (inmediata) ahora.
    generalPendiente = false;
    ultimaEscrituraGeneral = std::chrono::steady_clock::now();
}

void EditorConfig::guardarProyecto(const std::string& nombreProyecto,
                                   const std::string& ruta) {
    const std::string rutaReal =
        ruta.empty() ? ProjectPaths::rutaConfiguracionProyecto(nombreProyecto) : ruta;
    ConfigPersistence::Proyecto p;
    p.version = datos_.version;
    p.ventanaCamarasAbierta = datos_.ventanaCamarasAbierta;
    p.gizmoOperacion = datos_.gizmoOperacion;
    p.gizmoGlobal = datos_.gizmoGlobal;
    p.camaraActivaId = datos_.camaraActivaId;
    p.camaraEdicion = datos_.camaraEdicion;
    p.escenaAbierta = datos_.escenaAbierta;
    p.escenas = datos_.estadoEscenas;
    // La escena abierta tambien queda en el mapa, asi su estado sobrevive
    // aunque la proxima vez se abra otra.
    if (!datos_.escenaAbierta.empty())
        p.escenas[datos_.escenaAbierta] = {datos_.camaraActivaId, datos_.camaraEdicion};
    p.dimension = datos_.dimension;
    p.estadoVentanas = datos_.estadoVentanas;
    p.mods = datos_.modsProyecto;

    ConfigPersistence::Proyecto base;
    const ConfigPersistence::Proyecto* ptrBase = nullptr;
    if (tieneBaseProyectoDisco_ && rutaBaseProyectoDisco_ == rutaReal) {
        base.version = baseProyectoDisco_.version;
        base.ventanaCamarasAbierta = baseProyectoDisco_.ventanaCamarasAbierta;
        base.gizmoOperacion = baseProyectoDisco_.gizmoOperacion;
        base.gizmoGlobal = baseProyectoDisco_.gizmoGlobal;
        base.camaraActivaId = baseProyectoDisco_.camaraActivaId;
        base.camaraEdicion = baseProyectoDisco_.camaraEdicion;
        base.escenaAbierta = baseProyectoDisco_.escenaAbierta;
        base.escenas = baseProyectoDisco_.escenas;
        base.dimension = baseProyectoDisco_.dimension;
        base.estadoVentanas = baseProyectoDisco_.estadoVentanas;
        base.mods = baseProyectoDisco_.mods;
        ptrBase = &base;
    }

    const ConfigPersistence::Proyecto resultado =
        ConfigPersistence::guardarProyectoFusionado(p, ptrBase, nombreProyecto, rutaReal);
    datos_.ventanaCamarasAbierta = resultado.ventanaCamarasAbierta;
    datos_.gizmoOperacion = resultado.gizmoOperacion;
    datos_.gizmoGlobal = resultado.gizmoGlobal;
    datos_.camaraActivaId = resultado.camaraActivaId;
    datos_.camaraEdicion = resultado.camaraEdicion;
    datos_.escenaAbierta = resultado.escenaAbierta;
    datos_.estadoEscenas = resultado.escenas;
    datos_.dimension = resultado.dimension;
    datos_.estadoVentanas = resultado.estadoVentanas;
    datos_.modsProyecto = resultado.mods;

    baseProyectoDisco_.version = resultado.version;
    baseProyectoDisco_.ventanaCamarasAbierta = resultado.ventanaCamarasAbierta;
    baseProyectoDisco_.gizmoOperacion = resultado.gizmoOperacion;
    baseProyectoDisco_.gizmoGlobal = resultado.gizmoGlobal;
    baseProyectoDisco_.camaraActivaId = resultado.camaraActivaId;
    baseProyectoDisco_.camaraEdicion = resultado.camaraEdicion;
    baseProyectoDisco_.escenaAbierta = resultado.escenaAbierta;
    baseProyectoDisco_.escenas = resultado.escenas;
    baseProyectoDisco_.dimension = resultado.dimension;
    baseProyectoDisco_.estadoVentanas = resultado.estadoVentanas;
    baseProyectoDisco_.mods = resultado.mods;
    rutaBaseProyectoDisco_ = rutaReal;
    tieneBaseProyectoDisco_ = true;
}

// ============================================================================
// Guardado diferido de la configuracion general (ver EditorConfig.h)
// ============================================================================

void EditorConfig::solicitarGuardadoGeneral(const std::string& ruta) {
    generalPendiente = true;
    rutaGeneralPendiente = ruta;
    volcarGuardadoGeneral();
}

void EditorConfig::volcarGuardadoGeneral() {
    if (!generalPendiente) return;
    const auto ahora = std::chrono::steady_clock::now();
    if (ahora - ultimaEscrituraGeneral < kIntervaloEscritura) return;
    guardarGeneral(rutaGeneralPendiente);
}
