/*
    FunshiEngineGL - Motor de juegos 3D con OpenGL e ImGui
    Copyright 2026 Gianfranco Ivan Enrique
    SPDX-License-Identifier: Apache-2.0
*/
#ifndef GUI_ESPACIO_TRABAJO_H
#define GUI_ESPACIO_TRABAJO_H

// Espacios de trabajo a pantalla completa del editor: al cambiar de pestana en
// la barra superior se reemplaza toda la vista de trabajo (no son paneles
// flotantes adicionales sobre el DockSpace de Escena).
enum class EspacioTrabajoEditor {
    Escena = 0,
    Animaciones = 1,
    Sprites = 2,
    Efectos = 3
};

#endif  // GUI_ESPACIO_TRABAJO_H
