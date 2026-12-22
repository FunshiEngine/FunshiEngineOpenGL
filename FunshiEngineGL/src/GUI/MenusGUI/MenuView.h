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
#ifndef MENUVIEW_H
#define MENUVIEW_H

#include "../GeneralUserInterface.h"
#if defined(__ANDROID__)
struct GLFWwindow;
#else
// GLFW se incluye solo por el botón "Exit"; la lógica de navegación y los
// datos viven en StartMenuModel, no acá. Ningun GL: solo el tipo GLFWwindow.
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#endif

#include "MenuModel.h"
#include "StartMenuPresenter.h"
#include "../../Configuracion/Proyecto/ImportarProyecto.h"

// Vista del menu de inicio: pantalla completa a traves del paquete MenuGUI.
// Es la capa de presentacion del patron MVP que define este paquete. NO
// contiene logica de navegacion ni de datos: dibuja a partir del estado del
// modelo y, ante los clics del usuario, delega la accion de vuelta al modelo
// (la clase base es la vista). Asi la interfaz se puede reemplazar o recorrer
// sin tocar la logica, y cada pantalla se reimplementa sin afectar a las demas.
class IconosGUI;

class MenuView : public GeneralUserInterface {
public:
    // Cuanto mas grande que el editor se dibuja el menu de inicio.
    static constexpr float kEscalaMenu = 1.3f;

private:
    MenuModel* model;
    // Decisiones que afectan al resto del motor (cerrar el menu = "Iniciar
    // Estudio") se notifican por el presenter, nunca directamente al modelo:
    // es el presenter quien informa a main via DebeCerrar().
    StartMenuPresenter* presenter;
    GLFWwindow* window;
    // Modal "Crear proyecto": el estado del dialogo (abierto, dimension
    // elegida y buffer del nombre) es estado de la vista; el modelo guarda la
    // intencion final (dimension + nombre + AccionProyecto::Crear). El campo
    // de nombre arranca vacio en cada apertura y valida no vacio/no repetido.
    // Igual que ContentFolderInterface, se abre un frame despues de pedirlo
    // para que ImGui registre bien el popup.
    char nombreCrearBuffer[256] = "";
    char ubicacionCrearBuffer[512] = "";
    bool ubicacionCrearInicializada_ = false;
    // Modal de renombre: proyecto original en edicion y bandera que pide abrir
    // el modal ("Renombrar", con InputText propio + Confirmar/Cancelar). Igual
    // que ContentFolderInterface (abrirPopupRenombrar), se abre un frame
    // despues de pedirlo para que ImGui lo registre correctamente.
    std::string proyectoRenombrando;
    bool abrirModalRenombrar = false;
    char nombreRenombrarBuffer[256] = "";
    // Modal de eliminacion: proyecto a eliminar y bandera que pide abrir el
    // modal ("EliminarProyecto": aviso irreversible + Eliminar/Cancelar).
    std::string proyectoEliminando;
    bool abrirModalEliminar = false;

    // Seccion Importar: lo que eligio el usuario (analizado una vez, al
    // elegirlo, no en cada frame), el modo (vincular o copiar), el nombre y
    // la ubicacion destino para copia.
    ImportarProyecto::Origen origenImportar;
    bool hayOrigenImportar = false;
    char nombreImportarBuffer[256] = "";
    int modoImportar_ = 0;  // 0 = vincular en sitio, 1 = copiar a ubicacion
    char ubicacionImportarBuffer[512] = "";
    bool ubicacionImportarInicializada_ = false;
    void elegirOrigenImportar(const std::string& ruta);

    // Iconos del editor (cubo, carpeta, ajustes); sin ellos las pantallas se
    // dibujan igual, sin imagenes.
    IconosGUI* iconos_ = nullptr;
    ImTextureID icono(const char* ruta) const;
    // Pestana elegida en Opciones (Audio, Apariencia, Controles, Atajos,
    // Proyectos).
    int pestanaOpciones_ = 0;
    // Alto de la tarjeta del menu principal en el cuadro anterior, para
    // centrarla en la pantalla.
    float altoTarjetaPrincipal_ = 0.0f;
    // Fecha de la ultima modificacion del proyecto elegido ("12/12 18:43"),
    // leida una vez por proyecto.
    std::string proyectoFecha_;
    std::string fechaModificacion_;
    const std::string& fechaModificacion(const std::string& proyecto);

    void renderizarPrincipal();
    void renderizarOpciones();
    // Colores personalizados y temas guardados (pestaña Apariencia).
    bool renderizarColoresApariencia(Apariencia& ap);
    void renderizarPestanaProyectosOpciones();
    // Vista ConfigProyecto: barra de navegacion a la izquierda + panel de la
    // seccion activa (CrearProyecto / Proyectos / Importar) a la derecha.
    void renderizarConfigProyecto();
    void renderizarSeccionCrearProyecto();
    void renderizarSeccionProyectos();
    void renderizarListaProyectos(const std::vector<std::string>& proyectos,
                                  Localizacion::Texto titulo,
                                  Localizacion::Texto textoVacio,
                                  const char* idCaja, bool hastaAbajo);
    void renderizarModalesProyectos();
    void renderizarSeccionImportar();
    void renderizarContenidoImportar();

public:
    MenuView(MenuModel* model, StartMenuPresenter* presenter, GLFWwindow* window);
    void setIconosGUI(IconosGUI* iconos) noexcept { iconos_ = iconos; }

    void initGUI() override;
    void contentGUI() override;
    void endGUI() override;
    void printGUI() override;
};

#endif