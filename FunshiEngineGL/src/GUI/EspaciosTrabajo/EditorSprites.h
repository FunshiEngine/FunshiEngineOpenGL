/*
    FunshiEngineGL - Motor de juegos 3D con OpenGL e ImGui
    Copyright 2026 Gianfranco Ivan Enrique
    SPDX-License-Identifier: Apache-2.0
*/
#ifndef GUI_ESPACIOS_TRABAJO_EDITOR_SPRITES_H
#define GUI_ESPACIOS_TRABAJO_EDITOR_SPRITES_H

#include <array>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "../../Assets/Imagenes/LienzoSprite.h"
#include "../../Rendering/Backend/IRenderBackend.h"
#include "../RutasAbiertas.h"

class TextureManager;

enum class HerramientaSprite : std::uint8_t {
    Pincel = 0,
    Borrador = 1,
    Cubeta = 2,
    Cuentagotas = 3,
    Linea = 4,
    Rectangulo = 5,
    Elipse = 6,
    Seleccion = 7
};

// Espacio de trabajo a pantalla completa para crear y editar sprites PNG
// pixel a pixel (o spritesheets) y guardarlos con recarga viva en el motor.
class EditorSprites {
public:
    EditorSprites();
    ~EditorSprites();

    EditorSprites(const EditorSprites&) = delete;
    EditorSprites& operator=(const EditorSprites&) = delete;

    void setTextureManager(TextureManager* manager) noexcept {
        textureManager_ = manager;
    }

    // Callback opcional disparado al guardar un PNG (ruta absoluta).
    void setOnSpriteGuardado(std::function<void(const std::string&)> cb) {
        onSpriteGuardado_ = std::move(cb);
    }

    // Abre un PNG existente para editarlo.
    bool abrirArchivo(const std::string& rutaAbsoluta);

    // Crea un lienzo nuevo en memoria.
    void nuevoLienzo(int ancho, int alto, ColorPixel relleno = {0, 0, 0, 0});

    // Dibuja el espacio de trabajo ocupando el rectangulo indicado (debajo de
    // la barra superior del editor).
    void renderizarPantallaCompleta(float x, float y, float ancho, float alto);

    // Reinicia el estado del editor al cambiar de proyecto para no compartir
    // archivos, lienzos ni caches entre proyectos distintos.
    void configurarProyecto(const std::string& raizAssets);

    bool tieneCambiosSinGuardar() const noexcept { return lienzo_.modificado(); }
    const std::string& rutaAbierta() const noexcept { return rutaAbierta_; }
    const std::vector<std::string>& archivosProyecto() const noexcept {
        return archivosPng_;
    }

private:
    bool guardarActual();
    bool guardarComo(const std::string& nombreBase);
    void notificarRecargaTextura(const std::string& rutaAbsoluta);
    void refrescarArchivosProyecto();

    void sincronizarTexturaGpu();
    void liberarTexturaGpu();
    void encuadrarEnCanvas(float canvasAncho, float canvasAlto);

    void manejarAtajosTeclado();
    void dibujarBarraSuperior();
    void dibujarPanelIzquierdo();
    void dibujarCanvasCentral();
    void dibujarPanelDerecho();
    void dibujarModales();

    ColorPixel colorPrimarioPx() const noexcept;
    ColorPixel colorSecundarioPx() const noexcept;
    void setColorPrimario(ColorPixel c) noexcept;
    void registrarColorReciente(ColorPixel c);

    TextureManager* textureManager_ = nullptr;
    std::function<void(const std::string&)> onSpriteGuardado_;

    LienzoSprite lienzo_;
    std::string rutaAbierta_;
    char nombreArchivo_[128] = "nuevo_sprite";
    std::string mensajeEstado_;
    bool mensajeEsError_ = false;

    // Textura GPU sincronizada con lienzo_.version()
    Rendering::Backend::Handle texHandle_ = Rendering::Backend::kInvalidHandle;
    int texW_ = 0;
    int texH_ = 0;
    std::uint64_t texVersion_ = 0;

    // Camara del lienzo
    float panX_ = 0.0f;
    float panY_ = 0.0f;
    float zoom_ = 12.0f;
    bool pendienteEncuadrar_ = true;
    bool mostrarGrillaPixeles_ = true;
    bool mostrarGrillaSheet_ = false;
    int sheetCols_ = 1;
    int sheetFilas_ = 1;
    float previewFps_ = 8.0f;
    bool previewAnimando_ = true;
    int previewFrame_ = 0;
    float previewAcum_ = 0.0f;

    // Herramientas y trazo
    HerramientaSprite herramienta_ = HerramientaSprite::Pincel;
    int tamanoPincel_ = 1;
    bool rellenoFiguras_ = false;
    bool simetriaH_ = false;
    bool simetriaV_ = false;
    float colorPrimario_[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    float colorSecundario_[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    std::vector<ColorPixel> coloresRecientes_;

    // Estado interactivo del trazo en el canvas
    bool trazando_ = false;
    int trazoInicioX_ = 0;
    int trazoInicioY_ = 0;
    int trazoPrevX_ = 0;
    int trazoPrevY_ = 0;
    int trazoActualX_ = 0;
    int trazoActualY_ = 0;
    bool cursorDentro_ = false;
    int cursorPxX_ = 0;
    int cursorPxY_ = 0;

    // Seleccion rectangular
    bool tieneSeleccion_ = false;
    int selX0_ = 0;
    int selY0_ = 0;
    int selX1_ = 0;
    int selY1_ = 0;

    // Modales Nuevo / Redimensionar
    bool abrirModalNuevo_ = false;
    int nuevoAncho_ = 32;
    int nuevoAlto_ = 32;
    bool nuevoTransparente_ = true;

    bool abrirModalRedimensionar_ = false;
    int redimAncho_ = 32;
    int redimAlto_ = 32;
    bool redimReescalar_ = false;

    // Archivos PNG del proyecto
    std::string raizProyectoEscaneada_;
    std::vector<std::string> archivosPng_;
    // Forma canonica de cada archivo de archivosPng_ (mismo orden), calculada
    // al escanear, y la de la ruta abierta, calculada al cambiar de archivo:
    // la lista compara contra la ruta abierta sin resolver rutas por fila.
    std::vector<std::filesystem::path> formasPng_;
    RutasAbiertas::FormaCacheada formaAbierta_;
    bool archivosEscaneados_ = false;
    char filtroSprites_[64] = "";
};

#endif  // GUI_ESPACIOS_TRABAJO_EDITOR_SPRITES_H
