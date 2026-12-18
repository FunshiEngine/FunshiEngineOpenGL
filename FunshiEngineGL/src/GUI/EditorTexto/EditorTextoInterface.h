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
#ifndef EDITORTEXTOINTERFACE_H
#define EDITORTEXTOINTERFACE_H

#include <memory>
#include <string>
#include <vector>

#include "../GeneralUserInterface.h"
#include "DocumentoTexto.h"

class TextEditor;

// Editor de texto y scripts del motor: una pestana por archivo, con fuente
// monoespaciada (Noto Sans Mono), paleta moderna sincronizada con el tema,
// barra de herramientas integrada, buscador en linea (Ctrl+F), barra de estado
// inferior (linea/columna/lenguaje), marca de cambios sin guardar y recarga
// automatica ante cambios externos.
class EditorTextoInterface : public GeneralUserInterface {
public:
    EditorTextoInterface();
    ~EditorTextoInterface() override;

    // Abre el archivo (o enfoca su pestana si ya estaba abierto) y muestra la
    // ventana.
    void abrir(const std::string& ruta);
    // Cierra todas las pestanas abiertas y limpia el estado interno (al cambiar
    // de proyecto).
    void cerrarTodas();
    // Solicita traer la ventana al frente en el proximo frame (apertura explicita).
    void solicitarFoco() noexcept { traerAlFrente_ = true; }
    bool focoSolicitado() const noexcept { return traerAlFrente_; }
    std::size_t cantidadAbiertos() const noexcept { return pestanas_.size(); }
    // Indica si el archivo esta abierto en alguna pestana o es la pestana activa.
    bool estaAbierto(const std::string& ruta) const;
    bool esArchivoActivo(const std::string& ruta) const;
    std::string rutaActiva() const;

    void contentGUI() override;
    void printGUI() override;

private:
    struct Pestana {
        DocumentoTexto documento;
        std::string rutaNormalizada;
        std::unique_ptr<TextEditor> editor;
        std::string nombreLenguaje = "Texto";
        bool sucio = false;
        bool cambioEnDisco = false;
    };

    void guardar(Pestana& pestana);
    void recargar(Pestana& pestana);
    void cerrar(std::size_t indice);
    void revisarDisco();
    void aplicarPaletaTema(TextEditor& editor) const;
    void dibujarBarraHerramientas();
    void dibujarBarraBusqueda(Pestana& pestana);
    void dibujarBarraEstado(const Pestana& pestana);
    void dibujarEstadoVacio();
    void dibujarModalCerrar();
    void buscarEnPestana(Pestana& pestana, bool haciaAtras);

    std::vector<std::unique_ptr<Pestana>> pestanas_;
    int activa_ = -1;
    int enfocar_ = -1;
    bool traerAlFrente_ = false;
    int pidiendoCerrar_ = -1;
    std::string mensaje_;
    bool mensajeEsError_ = false;
    double ultimaRevision_ = 0.0;

    // Buscador en linea (Ctrl+F).
    bool buscando_ = false;
    bool enfocarBusqueda_ = false;
    char filtroBusqueda_[256] = "";
    int totalCoincidencias_ = 0;
};

#endif
