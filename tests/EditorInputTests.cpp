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
// Pruebas headless de la separacion entre el input del editor y la interfaz.
//
// El modulo de input traduce los eventos de GLFW a acciones del editor y no
// dibuja: el estado de la interfaz (si el teclado o el mouse pertenecen a un
// widget) le llega por una interfaz, y el dibujo de la barra de la orbita vive
// en la GUI. Lo que se comprueba aqui:
//
//  1. La implementacion sobre ImGui devuelve EXACTAMENTE las banderas que el
//     input leia antes de la separacion (WantCaptureKeyboard y
//     WantCaptureMouse): si el valor cambiara, una tecla del editor pasaria a
//     actuar sobre un widget (o al reves).
//  2. Sin contexto de ImGui no hay captura y no hay crash: el motor puede
//     arrancar antes de crear el contexto.
//  3. El motivo de la captura nombra el widget que la sostiene.
//  4. El progreso de la barra de la orbita se acota a su rango.
//  5. La operacion del gizmo que usa el input es la del gizmo (el numero
//     persistido en la configuracion no puede cambiar sin migrar el archivo).

#include <imgui.h>

#include <cmath>
#include <iostream>
#include <string>

#include "../FunshiEngineGL/src/Configuracion/AtajosTecladoEditor.h"
#include "../FunshiEngineGL/src/GUI/Estado/EstadoInterfazImGui.h"
#include "../FunshiEngineGL/src/GUI/Navegacion/SidebarOrbitaGUI.h"
#include "../FunshiEngineGL/src/GUI/SceneGUI/SeleccionArbol.h"
#include "../FunshiEngineGL/src/Scenes/Editor/ModoViewport.h"
#include "../FunshiEngineGL/src/Scenes/Editor/OperacionGizmo.h"
#include "../FunshiEngineGL/src/Scenes/Editor/TransicionViewport.h"
#include "../FunshiEngineGL/src/Scenes/Editor/Zoom2D.h"

#include "ImGuizmo.h"

namespace {
int total = 0;
int fallos = 0;

#define CHECK(cond, msg)                                                      \
    do {                                                                      \
        ++total;                                                              \
        if (!(cond)) {                                                        \
            ++fallos;                                                         \
            std::cout << "FALLO: " << msg << " (linea " << __LINE__ << ")"    \
                      << std::endl;                                           \
        }                                                                     \
    } while (0)

bool cerca(float a, float b, float tol = 1e-5f) {
    return std::fabs(a - b) <= tol;
}
} // namespace

// La operacion del gizmo se persiste como numero: los valores de la
// enumeracion son los del gizmo y no pueden cambiar sin migrar la
// configuracion. La comparacion se fija en tiempo de compilacion.
static_assert(static_cast<int>(OperacionGizmo::Trasladar) ==
                  static_cast<int>(ImGuizmo::TRANSLATE),
              "la operacion de trasladar debe ser la del gizmo");
static_assert(static_cast<int>(OperacionGizmo::Rotar) ==
                  static_cast<int>(ImGuizmo::ROTATE),
              "la operacion de rotar debe ser la del gizmo");
static_assert(static_cast<int>(OperacionGizmo::Escalar) ==
                  static_cast<int>(ImGuizmo::SCALE),
              "la operacion de escalar debe ser la del gizmo");
static_assert(static_cast<int>(OperacionGizmo::Universal) ==
                  static_cast<int>(ImGuizmo::UNIVERSAL),
              "la operacion universal debe ser la del gizmo");
static_assert(static_cast<int>(OperacionGizmo::Ninguna) == 0,
              "sin operacion es cero");

int main() {
    // --- 1. Sin contexto de ImGui: no hay captura y no hay crash ------------
    {
        EstadoInterfazImGui estado;
        CHECK(!estado.capturaTeclado(),
              "sin contexto de ImGui el teclado no esta capturado");
        CHECK(!estado.capturaMouse(),
              "sin contexto de ImGui el mouse no esta capturado");
        CHECK(estado.motivoCapturaTeclado() == "sin captura",
              "sin contexto de ImGui el motivo es 'sin captura'");
    }

    // --- 2. Con contexto: los mismos valores que leia el input ------------
    ImGui::CreateContext();
    {
        EstadoInterfazImGui estado;
        ImGuiIO& io = ImGui::GetIO();

        CHECK(estado.capturaTeclado() == io.WantCaptureKeyboard,
              "la captura de teclado es la misma bandera de ImGui");
        CHECK(estado.capturaMouse() == io.WantCaptureMouse,
              "la captura de mouse es la misma bandera de ImGui");
        CHECK(estado.motivoCapturaTeclado() == "sin captura",
              "sin widget activo el motivo es 'sin captura'");

        // Un campo de texto en edicion es el motivo mas especifico: la
        // bandera de ImGui no dice que widget la sostiene.
        io.WantTextInput = true;
        const std::string motivo = estado.motivoCapturaTeclado();
        CHECK(motivo.find("campo de texto") != std::string::npos,
              "el motivo nombra el campo de texto en edicion");
        io.WantTextInput = false;

        // Con la bandera de ImGui prendida, la interfaz la ve prendida: es
        // lo que hacia que el input cediera la tecla.
        io.WantCaptureKeyboard = true;
        CHECK(estado.capturaTeclado(),
              "con la bandera prendida la interfaz captura el teclado");
        io.WantCaptureKeyboard = false;
        CHECK(!estado.capturaTeclado(),
              "con la bandera apagada la interfaz no captura el teclado");

        // Un menu abierto se lleva el teclado aunque ImGui no lo pida: Escape
        // cierra el menu y no saca al editor al menu de inicio.
        io.DisplaySize = ImVec2(800.0f, 600.0f);
        io.DeltaTime = 1.0f / 60.0f;
        io.Fonts->Build();
        ImGui::NewFrame();
        ImGui::OpenPopup("##menuDePrueba");
        const bool abierto = ImGui::BeginPopup("##menuDePrueba");
        CHECK(abierto, "el popup de prueba se abre");
        io.WantCaptureKeyboard = false;
        CHECK(estado.capturaTeclado(),
              "con un menu abierto la interfaz captura el teclado");
        CHECK(estado.motivoCapturaTeclado() == "menu o popup abierto",
              "el motivo nombra el menu abierto");
        if (abierto) ImGui::EndPopup();
        ImGui::EndFrame();
    }
    ImGui::DestroyContext();

    // --- 3. Destruido el contexto: vuelve al estado sin captura -----------
    {
        EstadoInterfazImGui estado;
        CHECK(!estado.capturaTeclado(),
              "sin contexto el teclado no esta capturado");
        CHECK(!estado.capturaMouse(),
              "sin contexto el mouse no esta capturado");
        CHECK(estado.motivoCapturaTeclado() == "sin captura",
              "sin contexto el motivo es 'sin captura'");
    }

    // --- 4. El progreso de la barra de la orbita se acota ------------------
    CHECK(cerca(SidebarOrbitaGUI::progreso(3.0f, 3.0f, 50.0f), 0.0f),
          "en el radio minimo el progreso es cero");
    CHECK(cerca(SidebarOrbitaGUI::progreso(50.0f, 3.0f, 50.0f), 1.0f),
          "en el radio maximo el progreso es uno");
    CHECK(cerca(SidebarOrbitaGUI::progreso(26.5f, 3.0f, 50.0f), 0.5f),
          "en la mitad del rango el progreso es la mitad");
    CHECK(cerca(SidebarOrbitaGUI::progreso(1.0f, 3.0f, 50.0f), 0.0f),
          "por debajo del radio minimo el progreso no es negativo");
    CHECK(cerca(SidebarOrbitaGUI::progreso(99.0f, 3.0f, 50.0f), 1.0f),
          "por encima del radio maximo el progreso no pasa de uno");
    CHECK(cerca(SidebarOrbitaGUI::progreso(10.0f, 5.0f, 5.0f), 0.0f),
          "sin rango no hay progreso que dibujar");

    // --- 5. La operacion del gizmo se traduce desde el numero persistido ---
    CHECK(operacionDesdeNumero(0) == OperacionGizmo::Ninguna,
          "el numero cero es la ausencia de operacion");
    CHECK(operacionDesdeNumero(7) == OperacionGizmo::Trasladar,
          "el numero de trasladar se traduce a trasladar");
    CHECK(operacionDesdeNumero(120) == OperacionGizmo::Rotar,
          "el numero de rotar se traduce a rotar");
    CHECK(operacionDesdeNumero(896) == OperacionGizmo::Escalar,
          "el numero de escalar se traduce a escalar");
    CHECK(operacionDesdeNumero(14463) == OperacionGizmo::Universal,
          "el numero universal se traduce a universal");
    CHECK(operacionDesdeNumero(999) == OperacionGizmo::Trasladar,
          "un numero desconocido cae en la operacion por defecto");
    CHECK(numeroDeOperacion(OperacionGizmo::Rotar) == 120,
          "el numero de la operacion es el que se persiste");

    // --- 6. MapaAtajosEditor: defaults, coincidencia, conflictos y formato ---
    {
        MapaAtajosEditor mapa;
        CHECK(mapa.coincide(AccionEditor::GuardarProyecto, 83 /*S*/, 0x0002 /*CTRL*/),
              "GuardarProyecto por defecto coincide con Ctrl+S");
        CHECK(!mapa.coincide(AccionEditor::GuardarProyecto, 83 /*S*/, 0),
              "GuardarProyecto no dispara sin Ctrl");
        CHECK(mapa.obtener(AccionEditor::GuardarProyecto).formatear() == "Ctrl+S",
              "formatear muestra Ctrl+S");
        CHECK(mapa.conflictosPara(AccionEditor::GuardarProyecto).empty(),
              "defaults no tienen conflictos");

        // Remapear Rehacer a Ctrl+S crea conflicto mutuo con GuardarProyecto.
        mapa.establecer(AccionEditor::Rehacer, CombinacionTecla{"S", true, false, false});
        CHECK(mapa.coincide(AccionEditor::Rehacer, 83, 0x0002),
              "Rehacer remapeado coincide con Ctrl+S");
        CHECK(!mapa.conflictosPara(AccionEditor::GuardarProyecto).empty() &&
                  !mapa.conflictosPara(AccionEditor::Rehacer).empty(),
              "detecta conflicto cuando dos acciones comparten combinacion");

        // Movimiento continuo ignora modificadores y soporta coincideTecla.
        mapa.establecer(AccionEditor::CamaraAdelante, CombinacionTecla{"UP", true, false, false});
        CHECK(!mapa.obtener(AccionEditor::CamaraAdelante).ctrl &&
                  mapa.coincideTecla(AccionEditor::CamaraAdelante, 265 /*UP*/),
              "movimiento continuo limpia modificadores y coincide por tecla fisica");

        mapa.restablecerAccion(AccionEditor::Rehacer);
        CHECK(mapa.conflictosPara(AccionEditor::GuardarProyecto).empty(),
              "restablecerAccion resuelve el conflicto");

        // Defaults 2D: W/S intercambian con SPACE/LEFT_SHIFT.
        const MapaAtajosEditor mapa2D = MapaAtajosEditor::porDefecto2D();
        CHECK(mapa2D.obtener(AccionEditor::CamaraSubir).tecla == "W" &&
                  mapa2D.obtener(AccionEditor::CamaraBajar).tecla == "S" &&
                  mapa2D.obtener(AccionEditor::CamaraAdelante).tecla == "SPACE" &&
                  mapa2D.obtener(AccionEditor::CamaraAtras).tecla == "LEFT_SHIFT",
              "porDefecto2D intercambia W/S con SPACE/LEFT_SHIFT");

        // GestorPerfilesAtajosEditor: herencia, override por proyecto y renombre.
        GestorPerfilesAtajosEditor gestor;
        const std::string pPropio = gestor.crearOAsignarPerfilParaProyecto("Pong", true);
        CHECK(pPropio == "Proyecto: Pong" &&
                  gestor.perfilAsignadoA("Pong") == "Proyecto: Pong",
              "crearOAsignarPerfilParaProyecto crea y asocia perfil propio 2D");
        gestor.obtenerMutable(pPropio)->establecer(
            AccionEditor::CamaraSubir, CombinacionTecla{"I", false, false, false});
        CHECK(gestor.resolverParaProyecto("Pong", true).obtener(AccionEditor::CamaraSubir).tecla == "I" &&
                  gestor.resolverParaProyecto("Otro2D", true).obtener(AccionEditor::CamaraSubir).tecla == "W",
              "editar perfil de proyecto no altera el perfil global2D heredado por otros");
        gestor.renombrarProyecto("Pong", "SuperPong");
        CHECK(gestor.resolverParaProyecto("SuperPong", true).obtener(AccionEditor::CamaraSubir).tecla == "I",
              "renombrarProyecto migra la asociacion de perfil");
    }

    // --- 6. Zoom 2D con la rueda (#5) ----------------------------------------
    {
        const float base = 5.0f;
        CHECK(cerca(Zoom2D::aplicar(base, 0.0f), base),
              "sin desplazamiento de rueda el orthoSize no cambia");
        const float acercado = Zoom2D::aplicar(base, 1.0f);
        CHECK(acercado < base && cerca(acercado, base * Zoom2D::kFactorPorNotch),
              "rueda arriba acerca multiplicando por kFactorPorNotch");
        const float alejado = Zoom2D::aplicar(base, -1.0f);
        CHECK(alejado > base && cerca(alejado, base / Zoom2D::kFactorPorNotch),
              "rueda abajo aleja dividiendo por kFactorPorNotch");
        CHECK(cerca(Zoom2D::aplicar(0.11f, 50.0f), Zoom2D::kMinimo),
              "acercar demasiado acota al minimo kMinimo");
        CHECK(cerca(Zoom2D::aplicar(190.0f, -50.0f), Zoom2D::kMaximo),
              "alejar demasiado acota al maximo kMaximo");
        CHECK(cerca(Zoom2D::aplicar(base, std::nanf("")), base),
              "un yoffset NaN conserva el valor actual");
    }

    // --- 7. Transicion suave del viewport (#9) -------------------------------
    {
        const TransicionViewport::RectViewport panel{100.0f, 50.0f, 800.0f, 450.0f};
        const TransicionViewport::RectViewport completo{0.0f, 0.0f, 1280.0f, 720.0f};
        const auto r0 = TransicionViewport::interpolar(panel, completo, 0.0f);
        CHECK(cerca(r0.x, 100.0f) && cerca(r0.y, 50.0f) &&
                  cerca(r0.w, 800.0f) && cerca(r0.h, 450.0f),
              "en t=0 la interpolacion coincide con el rect del panel");
        const auto rMid = TransicionViewport::interpolar(panel, completo, 0.5f);
        CHECK(cerca(rMid.x, 50.0f) && cerca(rMid.y, 25.0f) &&
                  cerca(rMid.w, 1040.0f) && cerca(rMid.h, 585.0f),
              "en t=0.5 smoothstep esta en el punto medio exacto");
        const auto r1 = TransicionViewport::interpolar(panel, completo, 1.0f);
        CHECK(cerca(r1.x, 0.0f) && cerca(r1.y, 0.0f) &&
                  cerca(r1.w, 1280.0f) && cerca(r1.h, 720.0f),
              "en t=1 la interpolacion coincide con pantalla completa");

        float t = 0.0f;
        t = TransicionViewport::avanzar(t, 1.0f, 0.09f, 0.18f);
        CHECK(cerca(t, 0.5f) && TransicionViewport::enCurso(t),
              "avanzar la mitad de la duracion llega a 0.5 y esta en curso");
        t = TransicionViewport::avanzar(t, 1.0f, 0.5f, 0.18f);
        CHECK(cerca(t, 1.0f) && !TransicionViewport::enCurso(t),
              "avanzar mas alla de la duracion satura en 1.0");
        t = TransicionViewport::avanzar(t, 0.0f, 0.09f, 0.18f);
        CHECK(cerca(t, 0.5f) && TransicionViewport::enCurso(t),
              "volver hacia el panel retrocede suavemente");
    }

    // --- 8. Atajos de seleccion y borrado (Ctrl+D, Alt+UP, Ctrl+A, Ctrl+Shift) ---
    {
        const MapaAtajosEditor def = MapaAtajosEditor::porDefecto3D();
        CHECK(def.obtener(AccionEditor::EliminarSeleccion).tecla == "D" &&
                  def.obtener(AccionEditor::EliminarSeleccion).ctrl,
              "EliminarSeleccion usa Ctrl+D por defecto");
        CHECK(def.obtener(AccionEditor::SeleccionarAnterior).tecla == "UP" &&
                  def.obtener(AccionEditor::SeleccionarAnterior).alt &&
                  !def.obtener(AccionEditor::SeleccionarAnterior).ctrl,
              "SeleccionarAnterior usa Alt+UP por defecto");
        CHECK(def.obtener(AccionEditor::SeleccionarTodo).tecla == "A" &&
                  def.obtener(AccionEditor::SeleccionarTodo).ctrl,
              "SeleccionarTodo usa Ctrl+A por defecto");
        CHECK(def.obtener(AccionEditor::SeleccionMultipleAlternar).tecla.empty() &&
                  def.obtener(AccionEditor::SeleccionMultipleAlternar).ctrl &&
                  def.obtener(AccionEditor::SeleccionMultipleAlternar).shift &&
                  !def.obtener(AccionEditor::SeleccionMultipleAlternar).alt &&
                  def.obtener(AccionEditor::SeleccionMultipleAlternar).formatear() == "Ctrl+Shift",
              "SeleccionMultipleAlternar usa Ctrl+Shift por defecto");
        CHECK(def.coincideModificadores(AccionEditor::SeleccionMultipleAlternar, true, true, false) &&
                  !def.coincideModificadores(AccionEditor::SeleccionMultipleAlternar, false, true, false) &&
                  !def.coincideModificadores(AccionEditor::SeleccionMultipleAlternar, true, false, false),
              "coincideModificadores exige coincidencia exacta con Ctrl+Shift");
        CHECK(def.conflictosPara(AccionEditor::SeleccionMultipleAlternar).empty(),
              "SeleccionMultipleAlternar no genera falsos conflictos con atajos de tecla");

        MapaAtajosEditor custom = def;
        custom.establecer(AccionEditor::SeleccionMultipleAlternar,
                          CombinacionTecla{"K", true, false, true});
        CHECK(custom.obtener(AccionEditor::SeleccionMultipleAlternar).tecla.empty() &&
                  custom.obtener(AccionEditor::SeleccionMultipleAlternar).formatear() == "Ctrl+Alt" &&
                  custom.coincideModificadores(AccionEditor::SeleccionMultipleAlternar, true, false, true),
              "soloModificadores descarta tecla y admite remapeo a Ctrl+Alt");
        custom.establecer(AccionEditor::SeleccionMultipleAlternar, CombinacionTecla{});
        CHECK(custom.obtener(AccionEditor::SeleccionMultipleAlternar).vacia() &&
                  custom.obtener(AccionEditor::SeleccionMultipleAlternar).formatear() == "Sin asignar" &&
                  !custom.coincideModificadores(AccionEditor::SeleccionMultipleAlternar, false, false, false),
              "SeleccionMultipleAlternar vacio se formatea como Sin asignar y no coincide");

        const std::vector<int> visibles = {10, 20, 30, 40};
        CHECK(SeleccionArbol::anteriorVisible(visibles, 30, 0) == 20,
              "SeleccionarAnterior sube al elemento visible inmediatamente anterior");
        CHECK(SeleccionArbol::anteriorVisible(visibles, 10, 0) == 10,
              "en el primero de la jerarquia se mantiene en el primero");
        CHECK(SeleccionArbol::anteriorVisible(visibles, 999, 0) == 40,
              "sin seleccion previa elige el ultimo visible");
        const auto todos = SeleccionArbol::todosSinRaiz(visibles, 10, 0);
        CHECK(todos.size() == 3 && todos[0] == 20 && todos[2] == 40,
              "Ctrl+A selecciona todos los visibles excluyendo la raiz");
    }

    // --- 9. Modo de interaccion del viewport: Pan vs Seleccion (#1) ----------
    {
        CHECK(!ModoViewportUtil::esPan(ModoViewport::Seleccion),
              "Seleccion no es Pan");
        CHECK(ModoViewportUtil::esPan(ModoViewport::Pan),
              "Pan se reconoce como modo Pan");
        CHECK(!ModoViewportUtil::superoUmbralArrastre(5.9f) &&
                  ModoViewportUtil::superoUmbralArrastre(6.0f),
              "el umbral de 6 px distingue clic de arrastre");

        float der = 0.0f, arr = 0.0f;
        // En ortografica: orthoSize=5 (altura visible=10) sobre 500 px -> 100 px = 2 unidades.
        ModoViewportUtil::desplazamientoMundo(100.0f, 50.0f, true, 5.0f, 500.0f, 1.0f, der, arr);
        CHECK(cerca(der, -2.0f) && cerca(arr, 1.0f),
              "pan 2D mueve la camara en sentido inverso al arrastre con escala exacta");

        ModoViewportUtil::desplazamientoMundo(10.0f, -20.0f, false, 5.0f, 500.0f, 2.0f, der, arr);
        CHECK(der < 0.0f && arr < 0.0f,
              "pan 3D en perspectiva traduce dx/dy al plano de la camara");
    }

    std::cout << (fallos == 0 ? "OK" : "FALLOS") << ": " << total
              << " comprobaciones" << std::endl;
    return fallos == 0 ? 0 : 1;
}
