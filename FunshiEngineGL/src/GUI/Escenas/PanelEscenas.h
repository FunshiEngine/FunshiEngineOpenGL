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
#ifndef PANEL_ESCENAS_H
#define PANEL_ESCENAS_H

#include <functional>
#include <string>

#include "../GeneralUserInterface.h"
#include "../../Scenes/Indice/IndiceEscenas.h"

class IconosGUI;

// Lo que el panel necesita del proyecto. Lo conecta main con el gestor de
// proyectos, asi el panel no conoce ni la escena ni el disco.
struct AccionesEscenas {
    std::function<const IndiceEscenas::Indice&()> indice;
    std::function<std::string()> actual;
    std::function<bool()> hayCambios;
    std::function<bool(const std::string& id, bool guardar)> abrir;
    std::function<bool(const std::string& nombre, bool guardar, std::string& error)> crear;
    std::function<bool(const std::string& id, const std::string& nombre, std::string& error)> duplicar;
    std::function<bool(const std::string& id, const std::string& nombre, std::string& error)> renombrar;
    std::function<bool(const std::string& id, std::string& error)> borrar;
    std::function<bool(const std::string& id, std::string& error)> marcarInicial;
};

// Ventana Escenas: lista las escenas del proyecto, marca la abierta y la
// inicial, y desde el menu contextual de cada una se abre, renombra, duplica,
// marca como inicial o borra. Antes de cambiar de escena con cambios sin
// guardar pregunta si guardarlos. Los dialogos se dibujan aunque la ventana
// este cerrada, porque el menu Archivo tambien los usa.
class PanelEscenas : public GeneralUserInterface {
public:
    explicit PanelEscenas(bool visible);

    void setAcciones(AccionesEscenas acciones) { acciones_ = std::move(acciones); }
    void setIconosGUI(IconosGUI* iconos) noexcept { iconosGUI_ = iconos; }
    bool conectado() const noexcept { return static_cast<bool>(acciones_.indice); }

    // Lectura para el menu Archivo (nullptr / vacio sin proyecto conectado).
    const IndiceEscenas::Indice* indice() const {
        return conectado() ? &acciones_.indice() : nullptr;
    }
    std::string actual() const { return conectado() ? acciones_.actual() : std::string(); }
    // Nombre visible de la escena abierta (vacio sin proyecto conectado).
    std::string nombreActual() const {
        return conectado() ? nombreDe(acciones_.actual()) : std::string();
    }

    // Pedidos desde el menu Archivo.
    void solicitarAbrir(const std::string& id);
    void solicitarNueva();
    // Ejecuta fuera de GameScene::GUI() el cambio o creacion de escena
    // confirmado durante el frame.
    void procesarOperacionDiferida();
    bool hayOperacionDiferida() const noexcept {
        return operacionDiferida_ != Pendiente::Ninguno;
    }

    void contentGUI() override;
    void printGUI() override;

    // Con el juego en marcha no se cambia ni se crea ninguna escena.
    void setBloqueado(bool bloqueado) noexcept { bloqueado_ = bloqueado; }
    bool bloqueado() const noexcept { return bloqueado_; }

private:
    bool bloqueado_ = false;
    enum class Dialogo { Ninguno, Nueva, Renombrar, Duplicar, Borrar, CambiosSinGuardar };
    // Que se hace despues de responder "cambios sin guardar".
    enum class Pendiente { Ninguno, Abrir, Crear };

    AccionesEscenas acciones_;
    IconosGUI* iconosGUI_ = nullptr;
    char filtro_[128] = {};
    Dialogo dialogo_ = Dialogo::Ninguno;
    bool abrirDialogo_ = false;
    Pendiente pendiente_ = Pendiente::Ninguno;
    Pendiente operacionDiferida_ = Pendiente::Ninguno;
    bool guardarDiferido_ = false;
    std::string idDiferido_;
    std::string nombreDiferido_;
    std::string idObjetivo_;
    std::string nombreObjetivo_;
    char nombre_[128] = {};
    std::string error_;
    std::string aviso_;

    void dibujarLista();
    void dibujarDialogos();
    void dialogoNombre(const char* titulo, Dialogo tipo);
    void dialogoBorrar();
    void dialogoCambiosSinGuardar();

    void pedirDialogo(Dialogo d);
    void cerrarDialogo();
    // Valida el nombre con textos del idioma vigente; vacio si sirve.
    std::string validarNombre(const std::string& nombre, const std::string& idIgnorar) const;
    void ejecutarPendiente(bool guardar);
    std::string nombreDe(const std::string& id) const;
};

#endif
