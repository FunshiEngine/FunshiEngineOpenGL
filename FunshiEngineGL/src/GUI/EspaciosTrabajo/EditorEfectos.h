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
#ifndef EDITOREFECTOS_H
#define EDITOREFECTOS_H

#include <array>
#include <chrono>
#include <memory>
#include <string>
#include <vector>

#include "../EditorTexto/DocumentoTexto.h"
#include "../../Rendering/Efectos/ReflexionUniforms.h"
#include "funshi/escena/Componentes.h"

class EditorController;
class SceneRegistry;
class TextEditor;
class TextureManager;
namespace Rendering {
class VistaPreviaEfecto;
}

// Espacio de trabajo "Efectos": el taller de los efectos de pantalla. A la
// izquierda los shaders del proyecto (y crear uno nuevo desde una plantilla),
// en el centro el fragment con resaltado GLSL y a la derecha la vista previa
// en vivo sobre una imagen de prueba, con los uniforms que declara el
// fragment. Al guardar, el juego en Play lo recarga solo.
class EditorEfectos {
public:
    EditorEfectos();
    ~EditorEfectos();

    void configurarProyecto(const std::string& raizAssets);
    void bindEditor(SceneRegistry* escena, EditorController* editor) noexcept {
        escena_ = escena;
        editor_ = editor;
    }
    void setTextureManager(TextureManager* texturas) noexcept { texturas_ = texturas; }

    // Abre un .frag/.glsl (pide confirmar si hay cambios sin guardar).
    bool abrirArchivo(const std::string& rutaAbsoluta);
    void renderizarPantallaCompleta(float x, float y, float ancho, float alto);
    // Recursos GL de la vista previa (con el contexto vivo).
    void destruir();

    bool tieneCambiosSinGuardar() const;
    const std::string& rutaAbierta() const noexcept { return documento_.ruta(); }

private:
    std::string raiz_;
    SceneRegistry* escena_ = nullptr;
    EditorController* editor_ = nullptr;
    TextureManager* texturas_ = nullptr;

    // Lista de shaders.
    std::vector<std::string> archivos_;
    std::array<char, 128> filtro_{};
    std::chrono::steady_clock::time_point ultimaLista_{};

    // Archivo abierto.
    DocumentoTexto documento_;
    std::unique_ptr<TextEditor> texto_;
    std::string pendienteAbrir_;
    bool confirmarDescartar_ = false;
    std::string mensaje_;
    bool mensajeEsError_ = false;

    // Nuevo efecto.
    bool abrirNuevo_ = false;
    std::array<char, 64> nombreNuevo_{};
    std::string errorNuevo_;

    // Vista previa.
    std::unique_ptr<Rendering::VistaPreviaEfecto> vista_;
    std::string errorCompilacion_;
    std::string fuenteCompilada_;
    std::chrono::steady_clock::time_point ultimoCambio_{};
    bool recompilar_ = true;
    float intensidad_ = 1.0f;
    float parametros_[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    bool tiempoPausado_ = false;
    float tiempo_ = 0.0f;
    std::string imagenPrueba_;
    std::vector<Rendering::UniformEfecto> uniforms_;
    std::vector<funshi::escena::ParametroEfecto> valoresPrueba_;

    void refrescarLista(bool forzar);
    void abrirAhora(const std::string& ruta);
    bool guardar();
    void crearNuevo();
    void agregarAlSeleccionado();

    void dibujarBarraSuperior();
    void dibujarLista(float alto);
    void dibujarEstadoVacio();
    void dibujarBarraEstado();
    void dibujarEditor(float alto);
    void dibujarVista(float alto);
    void dibujarValoresPrueba();
    void dibujarModales();
};

#endif  // EDITOREFECTOS_H
