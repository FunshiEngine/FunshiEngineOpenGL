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
#ifndef EDITORCONFIG_H
#define EDITORCONFIG_H

#include <chrono>
#include <map>
#include <string>

#include "Apariencia.h"
#include "AtajosTecladoEditor.h"
#include "CamaraEdicion.h"
#include "DimensionProyecto.h"

// Configuracion global del editor (interfaz + menu), persistida en JSON junto
// al proyecto del usuario. Los datos de escena siguen guardandose en binarios
// (SceneSerializer); el texto estructurado es solo para configuracion:
// legible, editable a mano, con "version" para migrar y tolerante a agregar o
// quitar campos sin romper la carga (un campo ausente conserva el default).
//
// Flujo (main.cpp):
//   1. Al arrancar: cargar() -> aplicar a MenuModel, GameScene y GUIManager.
//   2. Al salir: recoger los valores actuales en datos() y guardar().
class EditorConfig {
public:
    struct Datos {
        int version = 3;
        // Seccion "menu": MenuModel (vista Opciones).
        // Vacio = no hay proyecto abierto todavia (primer arranque o config sin
        // ultimoProyecto). Debe quedarse vacio hasta que el usuario elija o cree
        // uno: si se materializara, guardarGeneral escribe "ultimoProyecto" y
        // sus carpetas se crearian solas al reabrir.
        std::string nombreProyecto = "";
        std::string idioma = "es"; // codigo de Localizacion
        float sensibilidadCamara = 0.15f;
        // Sensibilidad de movimiento (WASD) de la camara del editor. Es global
        // (vista Opciones del menu), como sensibilidadCamara; se aplica a la
        // escena por SensibilidadMovimientoCambio.
        float sensibilidadMovimientoCamara = 1.0f;
        // Volumen maestro de efectos de sonido (0.0 silenciado, 1.0 maxima).
        // Se aplica al bus de efectos por AudioEngine::setVolumenMaestro.
        float volumenMaestro = 1.0f;
        float escalaInterfaz = 0.0f; // 0 = la del monitor
        // Seccion "editor": estado de interfaz (GameScene).
        bool ventanaCamarasAbierta = false;
        int gizmoOperacion = 7;
        // sistema de coordenadas del gizmo: false = LOCAL, true = GLOBAL/WORLD.
        bool gizmoGlobal = false;
        // Id del GameObject elegido como camara activa ("Usar"), -1 = automatico
        // (GameScene usa la primera camara). Se persiste por id porque los
        // archivos de escena ya usan ese id estable.
        int camaraActivaId = -1;
        // Camara libre del viewport del editor (persistida por proyecto).
        CamaraEdicion camaraEdicion;
        // Escena abierta (id del indice de escenas; vacio = la principal) y el
        // estado de las otras escenas por id. Los dos campos de arriba son los
        // de la escena abierta; al cambiar de escena se guardan aca.
        std::string escenaAbierta;
        std::map<std::string, EstadoEscenaEditor> estadoEscenas;
        // Dimension del proyecto (2D/3D), fijada al crearlo. Los proyectos
        // previos a este campo se leen como 3D.
        DimensionProyecto dimension = DimensionProyecto::TresD;
        // stateGUI de cada ventana por su WindowName.
        std::map<std::string, bool> estadoVentanas;
        // Mods activos por id -> habilitado. Los del motor se persisten en
        // Configuracion.json y los del proyecto en ConfiguracionProyecto.json
        // (dos mapas porque el ambito decide que archivo los guarda).
        std::map<std::string, bool> modsMotor;
        std::map<std::string, bool> modsProyecto;
        // Apariencia del editor (tema, modo B/N, acento de la UI y fondo 3D).
        // En la version 2 del archivo para permitir migracion tolerante.
        Apariencia apariencia;
        MapaAtajosEditor atajosEditor;
        GestorPerfilesAtajosEditor perfilesAtajos;
    };

    // Ruta del archivo por plataforma. Vive bajo la raiz de datos, que el motor
    // resuelve una vez al arrancar: junto al binario si ahi se puede escribir y
    // si no en la carpeta de datos del usuario (ver ProjectPaths).
    //   Linux y Windows: <raizDeDatos>/Configuraciones/Configuracion.json
    // Directorio base de FunshiEngine-DATA donde viven todos los proyectos:
    //   Linux y Windows: <raizDeDatos>  (raizDeDatos + "FunshiEngine-DATA")
    static std::string directorioBaseDatos();

    // Directorio raiz de un proyecto especifico: <directorioBase>/<nombreProyecto>
    static std::string directorioProyecto(const std::string& nombreProyecto = "Nuevo Proyecto");

    // Directorio Memory del proyecto (contiene lo que antes se guardaba en FunshiEngine-DATA):
    // <directorioProyecto>/Memory
    static std::string directorioMemory(const std::string& nombreProyecto = "Nuevo Proyecto");

    // Directorio src del proyecto (raiz del explorador de archivos, hermano de Memory):
    // <directorioProyecto>/src<nombreProyecto>
    static std::string directorioSrc(const std::string& nombreProyecto = "Nuevo Proyecto");

    // Nombre de la raiz del explorador de archivos: "src" + nombreProyecto
    static std::string nombreRaizSrc(const std::string& nombreProyecto = "Nuevo Proyecto");

    // Ruta de la configuracion general en la raiz de FunshiEngine-DATA (hermana de los proyectos):
    // <directorioBase>/Configuracion.json
    static std::string rutaConfiguracionGeneral();

    // Ruta de la configuracion especifica del proyecto (dentro de Memory):
    // <directorioProyecto>/Memory/ConfiguracionProyecto.json
    static std::string rutaConfiguracionProyecto(const std::string& nombreProyecto = "Nuevo Proyecto");

    // Ruta de compatibilidad: alias de rutaConfiguracionProyecto
    static std::string rutaConfiguracion(const std::string& nombreProyecto = "Nuevo Proyecto");

    // Directorio de binarios de la escena: <directorioMemory>/Binarios
    static std::string directorioBinarios(const std::string& nombreProyecto = "Nuevo Proyecto");

    // Prefijo para guardar la escena (saveScene): <directorioMemory>/Binarios/Scene
    static std::string rutaScenePrefijo(const std::string& nombreProyecto = "Nuevo Proyecto");

    // Ruta del descriptor de escena: <directorioMemory>/Binarios/SceneBBDDObjetos.txt
    static std::string rutaSceneBBDD(const std::string& nombreProyecto = "Nuevo Proyecto");

    // Directorio de archivos binarios individuales: <directorioMemory>/Binarios/Scene/
    static std::string rutaSceneDir(const std::string& nombreProyecto = "Nuevo Proyecto");

    // Ruta del layout de ventanas de ImGui: <directorioMemory>/imgui.ini
    static std::string rutaImguiIni(const std::string& nombreProyecto = "Nuevo Proyecto");

    // Carpeta con los fuentes de script del proyecto (los que el usuario
    // compila para su juego, junto a los demas assets del explorador):
    // <directorioProyecto>/src<nombreProyecto>/Scripts
    static std::string directorioScripts(const std::string& nombreProyecto = "Nuevo Proyecto");

    // Directorio de exportaciones: <directorioBase>/Exportaciones/<nombreExportacion>/
    // Cada exportación es una carpeta independiente con el juego compilado + Data/
    static std::string directorioExportaciones();
    static std::string directorioExportacion(const std::string& nombreExportacion);

    // Carpeta de proyectos: <directorioBase>/Proyects/
    static std::string directorioProyects();
    // Carpeta de configuraciones globales: <directorioBase>/Configuraciones/
    static std::string directorioConfiguraciones();

    // Crea en disco la estructura de carpetas requerida para el proyecto:
    //   <directorioBase>/Proyects/<nombreProyecto>/Memory/Binarios/Scene
    //   <directorioBase>/Proyects/<nombreProyecto>/src<nombreProyecto>
    //   <directorioBase>/Configuraciones/Configuracion.json
    //   <directorioBase>/Exportaciones/
    // Las carpetas de assets (sonidos, scripts, mods) las crea el usuario.
    // Migra proyectos previos de la estructura antigua (directamente bajo FunshiEngine-DATA/)
    // a la nueva estructura FunshiEngine-DATA/Proyects/
    static void asegurarEstructuraProyecto(const std::string& nombreProyecto = "Nuevo Proyecto");

    // Asegura la estructura base de datos del motor (Proyects/,
    // Configuraciones/, Exportaciones/) y ejecuta las migraciones de estructura
    // antigua. Idempotente y SIN crear ningun proyecto: se llama al arrancar
    // para que el motor tenga donde trabajar, y el proyecto lo elige el usuario.
    static void asegurarEstructuraBase();

    // Renombra un proyecto en disco: <base>/<viejo> -> <base>/<nuevo> y su raiz
    // src dentro (<nuevo>/src<viejo> -> <nuevo>/src<nuevo>). Devuelve false sin
    // tocar nada si falta el origen, si el destino ya existe o ante errores
    // de E/S. El llamador (main) solo conmuta cuando el destino ya existe.
    static bool renombrarProyecto(const std::string& viejo,
                                  const std::string& nuevo);

    // Elimina un proyecto completo en disco: <base>/<nombre> con todo su
    // contenido (Memory, src<nombre>, configuracion). Devuelve false sin tocar
    // nada si falta el proyecto o ante errores de E/S. Irreversible.
    static bool eliminarProyecto(const std::string& nombre);

    // Raiz de assets del proyecto abierto (src<nombre>). main la fija al
    // entrar a un proyecto y la limpia al volver al estado "sin proyecto".
    // Con raiz fijada la serializacion guarda las rutas de assets (mallas,
    // texturas, fuentes de script) RELATIVAS a esa raiz y las resuelve a
    // absolutas al cargar. Asi la escena es portable: renombrar o mover el
    // proyecto desplaza la carpeta src entera y las referencias siguen
    // encajando sin reescritura. Sin raiz (sin proyecto o tests) las rutas
    // se guardan/cargan tal cual, como historicamente.
    static void fijarRaizAssets(const std::string& srcRoot) noexcept;
    static void limpiarRaizAssets() noexcept;
    static bool hayRaizAssets() noexcept;
    // La raiz fijada, para leerla desde afuera (vacia si no hay proyecto
    // abierto). La busqueda de assets por nombre necesita saber donde
    // mirar; fijar/limpiar siguen siendo los unicos setters.
    static const std::string& raizAssetsFijada() noexcept;

    // Convierte una ruta absoluta que cae bajo la raiz de assets en relativa;
    // cualquier otra ruta se devuelve sin tocar.
    static std::string relativizarRuta(const std::string& rutaAbsoluta);
    // Resuelve una ruta guardada: las relativas se unen con la raiz de assets
    // y las absolutas (escenas legacy) se devuelven tal cual.
    static std::string absolutizarRuta(const std::string& rutaGuardada);
    // Reemplaza el prefijo de una ruta; devuelve vacio si la ruta no cae bajo
    // `anterior`. Base de la actualizacion automatica de referencias al
    // mover/renombrar archivos o carpetas dentro del explorador.
    static std::string reemplazarPrefijoRuta(const std::string& ruta,
                                             const std::string& anterior,
                                             const std::string& reemplazo);

    // Ruta por defecto: apunta a Configuracion.json en la raiz de FunshiEngine-DATA
    static std::string rutaPorDefecto();

    // Directorio base por defecto (compatibilidad): directorio Memory de Nuevo Proyecto
    static std::string directorioProyectoPorDefecto();

    // Carga general y del proyecto activo si corresponde
    void cargar(const std::string& ruta);
    // Guarda general y del proyecto activo si corresponde
    void guardar(const std::string& ruta);

    // Guardado y carga independientes para no mezclar configuraciones generales y de proyecto:
    void guardarGeneral(const std::string& ruta = "");
    void cargarGeneral(const std::string& ruta = "");
    void guardarProyecto(const std::string& nombreProyecto, const std::string& ruta = "");
    void cargarProyecto(const std::string& nombreProyecto, const std::string& ruta = "");
    // Recarga cambios externos en ConfiguracionProyecto.json aplicando fusion
    // de tres vias por campo para conservar ediciones locales y adoptar cambios
    // hechos fuera del editor. Devuelve true si algun campo en memoria cambio.
    bool recargarProyectoExterno(const std::string& nombreProyecto,
                                 const std::string& ruta = "");

    // Guardado diferido de la CONFIG GENERAL. Los cambios en vivo de Opciones
    // (apariencia/idioma/sensibilidades) publican un evento mientras el usuario
    // interactua y reescribir el JSON en cada uno era I/O innecesaria. Con
    // solicitarGuardadoGeneral() el cambio queda pendiente y se escribe como
    // maximo una vez por kIntervaloEscritura; main llama a volcarGuardadoGeneral
    // una vez por frame y el pendiente tambien se vuelca en cualquier
    // guardarGeneral() (Ctrl+S, salida, reset o borrado de proyecto), que no
    // espera al intervalo. Los proyectos NO se diferiran: sus cambios son por
    // toggle (ventana abierta/cerrada), no por frame.
    static constexpr std::chrono::milliseconds kIntervaloEscritura{250};
    // `ruta` vacia = la canonica de la config general (es la que usa main).
    void solicitarGuardadoGeneral(const std::string& ruta = "");
    void volcarGuardadoGeneral();

    const Datos& datos() const noexcept { return datos_; }
    Datos& datos() noexcept { return datos_; }

    // Resuelve el mapa de atajos activo segun el proyecto actual y su dimension
    // (2D hereda global2D con W/S <-> SPACE/SHIFT; 3D hereda global3D; o el
    // perfil asociado especificamente al proyecto).
    const MapaAtajosEditor& resolverAtajosActivos() const noexcept {
        return datos_.perfilesAtajos.resolverParaProyecto(
            datos_.nombreProyecto, datos_.dimension == DimensionProyecto::DosD);
    }

    // Vuelve los datos a los defaults de fabrica (accion "Restablecer
    // configuracion" del menu). El llamador (main) conserva luego nombreProyecto
    // para no cambiar de proyecto/carpeta, y reapica escena/ventanas.
    void restablecer() noexcept {
        datos_ = Datos{};
        tieneBaseProyectoDisco_ = false;
    }

private:
    struct BaseProyectoDisco {
        int version = 3;
        bool ventanaCamarasAbierta = false;
        int gizmoOperacion = 7;
        bool gizmoGlobal = false;
        int camaraActivaId = -1;
        CamaraEdicion camaraEdicion;
        std::string escenaAbierta;
        std::map<std::string, EstadoEscenaEditor> escenas;
        DimensionProyecto dimension = DimensionProyecto::TresD;
        std::map<std::string, bool> estadoVentanas;
        std::map<std::string, bool> mods;
    };

    Datos datos_;
    BaseProyectoDisco baseProyectoDisco_;
    std::string rutaBaseProyectoDisco_;
    bool tieneBaseProyectoDisco_ = false;
    // Estado del guardado diferido de la config general (ver arriba).
    bool generalPendiente = false;
    // Ruta destino del guardado pendiente ("" = canonica) para que el volcado
    // escriba donde pidio el que encolo (los tests usan una ruta temporal).
    std::string rutaGeneralPendiente;
    // Epoch por defecto = nunca escribio: el primer volcado no espera al
    // intervalo y una unica edicion persiste en el frame siguiente.
    std::chrono::steady_clock::time_point ultimaEscrituraGeneral{};
};

#endif