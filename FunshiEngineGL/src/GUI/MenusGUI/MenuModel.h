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
#ifndef MENUMODEL_H
#define MENUMODEL_H

#include <functional>
#include <string>
#include <vector>

#include "../../Configuracion/Apariencia.h"
#include "../../Configuracion/AtajosTecladoEditor.h"
#include "../../Configuracion/DimensionProyecto.h"
#include "../../Localizacion/Localizacion.h"

// Modelo del paquete MenuGUI: la capa de logica pura del menu de inicio del
// motor (sin ImGui/GLFW ni rendering). Es el patron MVP de este paquete:
// - MenuModel    (este archivo): estado + navegacion entre vistas + datos de
//   configuracion. Independiente de la interfaz y testeable.
// - MenuView     (MenuView.h): presentacion. Solo lee el estado y delega las
//   acciones de vuelta aca; nunca decide la logica.
// - StartMenuPresenter (StartMenuPresenter.h): puente con el resto del motor:
//   traduce el estado del modelo a "el menu esta abierto/cerrado" para main
//   y sincroniza de vuelta cambios externos (p. ej. el nombre leido del
//   proyecto en disco).
// - MenuGUI      (MenuGUI.h): fachada del paquete; main no conoce las clases
//   internas, solo interactua con la interfaz publica del paquete (ver
//   README.md del paquete).
// El modelo centraliza el estado del menu para que las vistas se puedan
// reemplazar o recorrer sin tocar la logica.
class MenuModel {
public:
    enum class Vista { Principal, Opciones, ConfigProyecto, Ninguna };

    // Seccion activa de la vista ConfigProyecto. La vista se organiza como una
    // barra de navegacion (izquierda) + panel de la seccion elegida (derecha).
    enum class SeccionConfig { CrearProyecto, Proyectos, Importar };

    // Intencion de la ultima accion de proyecto del usuario. Solo informa la
    // redaccion de los mensajes de sincronizacion: la autoridad para decidir
    // entre crear y abrir es la existencia real de la carpeta (fs::exists) en
    // el gestor de proyectos, no esta bandera.
    enum class AccionProyecto { Ninguna, Abrir, Crear };

    // Abre el menu principal (por ejemplo desde el editor con Escape).
    void mostrarMenu();
    // Cierra el menu y deja el motor listo para editar (boton Iniciar Estudio).
    void iniciarEstudio();
    void abrirOpciones();
    void abrirConfigProyecto();
    // Vuelve de Opciones/ConfigProyecto al menu principal.
    void volver();

    bool estaVisible() const noexcept;
    Vista getVista() const noexcept;

    // Seccion activa de ConfigProyecto (barra de navegacion).
    SeccionConfig getSeccionConfig() const noexcept;
    void setSeccionConfig(SeccionConfig seccion);

    // Intencion de proyecto (informativa; ver AccionProyecto). Se limpia al
    // consumirse en el gestor de proyectos.
    AccionProyecto getAccionProyecto() const noexcept;
    void setAccionProyecto(AccionProyecto accion);
    void limpiarAccionProyecto() noexcept;

    // Dimension elegida para el proyecto nuevo (2D/3D). Se lee al crear.
    DimensionProyecto getDimensionProyecto() const noexcept;
    void setDimensionProyecto(DimensionProyecto dimension);

    // Carpeta padre donde crear el nuevo proyecto (vacia = carpeta Proyects/ por defecto).
    const std::string& getUbicacionCrearProyecto() const noexcept;
    void setUbicacionCrearProyecto(const std::string& ubicacion);
    void limpiarUbicacionCrearProyecto() noexcept;

    const std::string& getNombreProyecto() const noexcept;
    void setNombreProyecto(const std::string& nombre);

    // Proyectos disponibles: las carpetas de <directorioBase>/FunshiEngine-DATA
    // (los proyectos SON carpetas). La lista la rellena la fachada
    // (MenuGUI::actualizarProyectos) desde el disco; la vista solo la muestra.
    const std::vector<std::string>& getProyectosDisponibles() const noexcept;
    void setProyectosDisponibles(const std::vector<std::string>& proyectos);

    // Ultimos proyectos abiertos (hasta 4), priorizando el recien creado si hay.
    const std::vector<std::string>& getProyectosRecientes() const noexcept;
    void setProyectosRecientes(const std::vector<std::string>& proyectos);

    const std::string& getUltimoProyectoCreado() const noexcept;
    void setUltimoProyectoCreado(const std::string& nombre);

    // True si ya hay un proyecto con ese nombre en la lista. Coteja sin
    // distinguir mayusculas en Windows (su filesystem tampoco las distingue) y
    // distinguiendo en Linux, igual que la unicidad real de las carpetas.
    bool existeProyecto(const std::string& nombre) const;

    // Edicion de nombre por click derecho: la vista registra aqui el nombre
    // original de la carpeta a renombrar y main la consume al confirmar.
    // Vacia = confirmacion normal (crear/cambiar). Con valor = renombrar esa
    // carpeta al nombre confirmado (modelo puro, sin disco/ImGui).
    const std::string& getProyectoARenombrar() const noexcept;
    void setProyectoARenombrar(const std::string& nombre);
    void limpiarProyectoARenombrar() noexcept;

    // Eliminacion por click derecho: la vista registra aqui el nombre de la
    // carpeta a eliminar y main la consume al confirmar el modal (borrado de
    // disco + reset del estado si era el proyecto activo). Vacia = sin
    // eliminacion pendiente.
    const std::string& getProyectoAEliminar() const noexcept;
    void setProyectoAEliminar(const std::string& nombre);
    void limpiarProyectoAEliminar() noexcept;

    // Desvinculacion por click derecho: quita el proyecto de proyectos.json sin
    // borrar sus archivos del disco. Vacia = sin solicitud pendiente.
    const std::string& getProyectoADesvincular() const noexcept;
    void setProyectoADesvincular(const std::string& nombre);
    void limpiarProyectoADesvincular() noexcept;

    // Importar proyecto (Configurar proyecto): la vista pide vincular en su
    // ubicacion actual (copiar = false) o copiar a destinoPadre (copiar = true);
    // main ejecuta la operacion y deja el resultado. Carpeta vacia = sin pedido.
    struct PedidoImportar {
        std::string carpeta;
        std::string nombre;
        bool copiar = false;
        std::string destinoPadre;
    };
    struct ResultadoImportar {
        bool hay = false;
        bool exito = false;
        Localizacion::Texto texto = Localizacion::Texto::ProyectoImportado;  // %s = nombre
        std::string nombre;
    };
    const PedidoImportar& getImportacion() const noexcept;
    void pedirImportacion(const std::string& carpeta, const std::string& nombre,
                          bool copiar = false,
                          const std::string& destinoPadre = std::string());
    void limpiarImportacion() noexcept;
    const ResultadoImportar& getResultadoImportacion() const noexcept;
    void setResultadoImportacion(const ResultadoImportar& resultado);

    const std::string& getIdioma() const noexcept;
    void setIdioma(const std::string& valor);
    const std::vector<std::string>& getIdiomas() const noexcept;

// Idioma: codigo de Localizacion ("es", "en"). setIdioma acepta tambien los
// nombres viejos ("Espanol", "English") y los normaliza.
// traducir: el texto en el idioma actual (Localizacion::texto, posicion
// numeroIdioma * N + texto). Vive en el modelo para que el efecto del idioma
// sea probable sin ImGui. Todos los textos estan en Localizacion/Textos.inc.
    const char* traducir(Localizacion::Texto texto) const;

    // Sensibilidad global del mouse look de la camara (vista Opciones del
    // menu). Multiplicador aplicado en main al offset del raton; 1.0 = 1:1
    // pixel/grado (comportamiento historico).
    float getSensibilidadCamara() const noexcept;
    void setSensibilidadCamara(float sensibilidad);
    // Sensibilidad de MOVIMIENTO (WASD) de la camara del editor (vista
    // Opciones): multiplica la velocidad base de la camara activa. Se aplica a
    // la escena por SensibilidadMovimientoCambio (independiente del mouse look).
    float getSensibilidadMovimientoCamara() const noexcept;
    void setSensibilidadMovimientoCamara(float sensibilidad);

    // Volumen maestro de efectos de sonido (0.0 silenciado, 1.0 maxima).
    // Se publica como VolumenMaestro para que AudioEngine lo aplique al bus de
    // efectos; se persiste en la configuracion general.
    float getVolumenMaestro() const noexcept;
    void setVolumenMaestro(float volumen);

    // Escala de la interfaz: 0 = la del monitor (automatica); si no, el factor
    // elegido (0.5 a 4). Se publica como EscalaInterfazCambio.
    float getEscalaInterfaz() const noexcept;
    void setEscalaInterfaz(float escala);

    // Perfil de apariencia (tema, modo B/N, acento de la UI y fondo 3D). La
    // vista Opciones lo edita y main lo aplica a ImGui y a la escena.
    const Apariencia& getApariencia() const noexcept;
    void setApariencia(const Apariencia& valor);

    // Atajos y perfiles configurables del editor (global 3D/2D y por proyecto).
    const MapaAtajosEditor& getAtajosEditor() const noexcept;
    void setAtajosEditor(const MapaAtajosEditor& valor);
    const GestorPerfilesAtajosEditor& getPerfilesAtajos() const noexcept;
    void setPerfilesAtajos(const GestorPerfilesAtajosEditor& valor);

    // Dimension y ruta conocidas de cada proyecto listado (cargadas por MenuGUI).
    void setDimensionesProyectos(std::map<std::string, DimensionProyecto> dims);
    DimensionProyecto getDimensionDeProyecto(const std::string& nombre) const noexcept;
    void setRutasProyectos(std::map<std::string, std::string> rutas);
    const std::string& getRutaDeProyecto(const std::string& nombre) const noexcept;

    // Vuelve idioma, sensibilidad y apariencia a los valores de fabrica (accion
    // "Restablecer configuracion" de Opciones). El nombre del proyecto se
    // conserva: define la carpeta/proyecto y un reset lo destruiria. El resto
    // del motor (estado de ventanas, gizmo, camara) lo reaplica main via
    // ReiniciarConfiguracion.
    void restablecerConfiguracion();

    // Campo modificado (patron observer simple y testeable): la fachada se
    // suscribe para publicar el cambio en el bus de GUI (EditorEventBus) SIN
    // que la vista conozca el bus. Asi toda mutacion del modelo (vista o main)
    // fluye por un unico lugar y los cambios en vivo llegan a la escena.
    enum class Campo {
        Nombre,
        Idioma,
        SensibilidadCamara,
        SensibilidadMovimientoCamara,
        Apariencia,
        VolumenMaestro, // volumen maestro de efectos de sonido
        EscalaInterfaz, // escala de la interfaz (0 = automatica)
        AtajosEditor,   // atajos/teclas configurables del editor
        Reiniciar, // restablecerConfiguracion() completo
    };
    using OnCampoCambio = std::function<void(Campo)>;
    void setOnCampoCambio(OnCampoCambio cb);

private:
    Vista vista = Vista::Principal;
    // Seccion inicial de ConfigProyecto: la barra abre en "Crear proyecto".
    SeccionConfig seccionConfig = SeccionConfig::CrearProyecto;
    AccionProyecto accionProyecto = AccionProyecto::Ninguna;
    DimensionProyecto dimensionProyecto = DimensionProyecto::TresD;
    std::string ubicacionCrearProyecto;
    std::string nombreProyecto = "Nuevo Proyecto";
    std::vector<std::string> proyectosDisponibles;
    std::vector<std::string> proyectosRecientes;
    std::string ultimoProyectoCreado;
    std::map<std::string, DimensionProyecto> dimensionesProyectos;
    std::map<std::string, std::string> rutasProyectos;
    // Carpeta original en edicion por click derecho (vacia = confirmar normal).
    std::string proyectoARenombrar;
    // Carpeta pendiente de eliminacion (vacia = sin eliminacion registrada).
    std::string proyectoAEliminar;
    // Proyecto pendiente de quitar del registro (sin borrar archivos).
    std::string proyectoADesvincular;
    PedidoImportar importacion;
    ResultadoImportar resultadoImportacion;
    std::string idioma = "es";
    float sensibilidadCamara = 0.15f;
    // Sensibilidad de movimiento (WASD) de la camara del editor. Se configura
    // en la vista Opciones junto a la sensibilidad de camara y se aplica a la
    // escena por SensibilidadMovimientoCambio.
    float sensibilidadMovimientoCamara = 1.0f;
    float volumenMaestro = 1.0f;
    float escalaInterfaz = 0.0f;
    Apariencia apariencia;
    GestorPerfilesAtajosEditor perfilesAtajos;
    // Un solo observador (la fachada). Puntero a funcion/closure NO propietario;
    // si no hay observador, no hacer nada.
    OnCampoCambio onCampoCambio;
};

#endif