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
#include "MenuViewDetalle.h"
#include "../Widgets/Widgets.h"

#include <algorithm>
#include <cmath>

#include <cstdio>
#include <string>
#include "../../Localizacion/Localizacion.h"

using Localizacion::Texto;

void MenuView::renderizarOpciones() {
    // Una ventana centrada: titulo, la caja General (idioma, que afecta a
    // todo), las pestanas como grupo segmentado y la caja de la pestana
    // elegida, con "Volver" abajo.
    const ImVec2 win = ImGui::GetWindowSize();
    const float ancho = std::min(Ui::px(640.0f), win.x - Ui::px(32.0f));
    const float arriba = Ui::px(60.0f);
    Widgets::comenzarEstilo();
    const Widgets::Paleta paleta = Widgets::paleta();
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, Ui::px(16.0f, 14.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, Ui::px(6.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, paleta.ventana);
    ImGui::PushStyleColor(ImGuiCol_Border, paleta.borde);
    ImGui::SetCursorPos(ImVec2(std::floor((win.x - ancho) * 0.5f), arriba));
    ImGui::BeginChild("##ventanaOpciones", ImVec2(ancho, std::max(win.y - arriba * 2.0f, Ui::px(200.0f))),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoScrollbar);
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(2);

    // Titulo con el engranaje.
    {
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float lado = std::round(Ui::px(24.0f));
        const ImTextureID engranaje = icono("MenuBar/settings-white.png");
        if (engranaje != ImTextureID_Invalid)
            ImGui::GetWindowDrawList()->AddImage(engranaje, p, ImVec2(p.x + lado, p.y + lado));
        ImGui::SetCursorScreenPos(ImVec2(p.x + lado + Ui::px(10.0f), p.y));
        ImGui::PushFont(Widgets::fuenteNegrita(), ImGui::GetFontSize() * 1.3f);
        ImGui::TextUnformatted(model->traducir(Texto::Opciones));
        ImGui::PopFont();
        ImGui::Dummy(ImVec2(0.0f, Ui::px(4.0f)));
    }

    Widgets::OpcionesCaja opcionesGeneral;
    opcionesGeneral.icono = icono("MenuBar/settings-white.png");
    opcionesGeneral.sinMenu = true;
    if (Widgets::comenzarCaja(model->traducir(Texto::General), "##cajaGeneral", opcionesGeneral)
            .abierta) {
        // Idioma: afecta a todas las pestanas, por eso vive fuera de ellas.
        // El modelo guarda codigos ("es"); el combo muestra los nombres.
        Widgets::etiqueta(model->traducir(Texto::Idioma));
        const std::vector<std::string>& idiomas = model->getIdiomas();
        const std::string& actual = model->getIdioma();
        ImGui::SetNextItemWidth(Widgets::anchoValor());
        if (ImGui::BeginCombo("##idioma", Localizacion::nombreIdioma(actual).c_str())) {
            for (const std::string& opcion : idiomas) {
                const bool seleccionada = (opcion == actual);
                if (ImGui::Selectable(Localizacion::nombreIdioma(opcion).c_str(), seleccionada))
                    model->setIdioma(opcion);
                if (seleccionada) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
    }
    Widgets::terminarCaja();

    // Pestanas.
    const Widgets::Segmento pestanas[] = {
        {ImTextureID_Invalid, model->traducir(Texto::Audio), nullptr},
        {ImTextureID_Invalid, model->traducir(Texto::Apariencia), nullptr},
        {ImTextureID_Invalid, model->traducir(Texto::Controles), nullptr},
        {ImTextureID_Invalid, "Atajos", nullptr},
        {ImTextureID_Invalid, model->traducir(Texto::Proyectos), nullptr}};
    Widgets::grupoSegmentado("##pestanasOpciones", pestanas, 5, &pestanaOpciones_);
    ImGui::Dummy(ImVec2(0.0f, Ui::px(2.0f)));

    // Contenido de la pestana con scroll; "Volver" queda fijo abajo.
    const float altoVolver = ImGui::GetFrameHeight() + Ui::px(8.0f);
    ImGui::BeginChild("##contenidoOpciones",
                      ImVec2(0.0f, -(altoVolver + ImGui::GetStyle().ItemSpacing.y * 2.0f)));
    auto cajaPestana = [this](const char* titulo, const char* id, const char* rutaIcono) {
        Widgets::OpcionesCaja opciones;
        opciones.icono = rutaIcono ? icono(rutaIcono) : ImTextureID_Invalid;
        opciones.sinMenu = true;
        opciones.hastaAbajo = true;
        return Widgets::comenzarCaja(titulo, id, opciones).abierta;
    };
    {
        // ---- Audio: volumen maestro de efectos de sonido. ----
        if (pestanaOpciones_ == 0) {
            if (cajaPestana(model->traducir(Texto::Audio), "##cajaAudio",
                            "Component-Image/Sonidos/audio-white.png")) {
                float volumen = model->getVolumenMaestro();
                if (Widgets::campoDeslizador(model->traducir(Texto::VolumenMaestro), &volumen, 0.0f,
                                             1.0f, "%.2f"))
                    model->setVolumenMaestro(volumen);
                Widgets::notaValor(Localizacion::tr(Texto::AfectaATodosLosEfectos));
            }
            Widgets::terminarCaja();
        }

        // ---- Apariencia: tema, B/N, acento y fondos de cielo. ----
        if (pestanaOpciones_ == 1) {
          if (cajaPestana(model->traducir(Texto::Apariencia), "##cajaApariencia",
                          "Component-Image/Skybox/skybox-white.png")) {
            // Escala de la interfaz: automatica (la del monitor) o un factor fijo.
            static const float kEscalas[] = {0.0f, 0.75f, 1.0f, 1.25f, 1.5f, 1.75f, 2.0f};
            const float escala = model->getEscalaInterfaz();
            char actual[48];
            if (escala == 0.0f)
                std::snprintf(actual, sizeof(actual), "%s", model->traducir(Texto::EscalaAutomatica));
            else
                std::snprintf(actual, sizeof(actual), "%d %%", static_cast<int>(escala * 100.0f + 0.5f));
            Widgets::etiqueta(model->traducir(Texto::EscalaDeLaInterfaz));
            ImGui::SetNextItemWidth(Widgets::anchoValor());
            if (ImGui::BeginCombo("##escalaInterfaz", actual)) {
                for (float opcion : kEscalas) {
                    char etiquetaOpcion[48];
                    if (opcion == 0.0f)
                        std::snprintf(etiquetaOpcion, sizeof(etiquetaOpcion), "%s",
                                      model->traducir(Texto::EscalaAutomatica));
                    else
                        std::snprintf(etiquetaOpcion, sizeof(etiquetaOpcion), "%d %%",
                                      static_cast<int>(opcion * 100.0f + 0.5f));
                    if (ImGui::Selectable(etiquetaOpcion, opcion == escala)) model->setEscalaInterfaz(opcion);
                }
                ImGui::EndCombo();
            }
            // Radio del circulo-horizonte de la grilla y de la guia de eje,
            // en unidades de mundo: por debajo del slider el piso se ve mas
            // cerca y con menos lineas (mas performant); por encima llega mas
            // lejos. Se edita sobre una copia y se delega al modelo UNA vez,
            // como el resto de apariencia.
            {
                Apariencia apRadio = model->getApariencia();
                float radio = apRadio.radioDifuminado;
                if (Widgets::campoDeslizador(model->traducir(Texto::RadioDifuminado), &radio,
                                             AparienciaUtil::kRadioDifuminadoMinimo,
                                             AparienciaUtil::kRadioDifuminadoMaximo, "%.0f")) {
                    apRadio.radioDifuminado = radio;
                    model->setApariencia(apRadio);
                }
            }

            // Se edita una copia y se delega al modelo UNA vez si hubo
            // cambios; asi el modelo sigue siendo la unica fuente de verdad
            // (patron MVP).
            Apariencia ap = model->getApariencia();
            bool cambio = false;

            cambio |= Widgets::casilla(model->traducir(Texto::TemaClaro), &ap.temaClaro);
            cambio |= Widgets::casilla(model->traducir(Texto::ModoBN), &ap.blancoYNegro);
            // Acento solo RGB: el alpha del perfil no participa del tema (cada
            // rol aporta su propia transparencia, ver TemaEditor::acento), asi
            // que no se expone; el campo edita los tres primeros valores y
            // acento[3] queda como estaba guardado.
            cambio |= static_cast<bool>(
                Widgets::campoColor(model->traducir(Texto::ColorAcento), ap.acento));
            {
                static const Texto kTextosSkybox[kCantidadSkyboxPresets] = {
                    Texto::SkyboxPresetPersonalizado,
                    Texto::SkyboxPresetDiaDespejado,
                    Texto::SkyboxPresetAtardecer,
                    Texto::SkyboxPresetNocheEstrellada,
                    Texto::SkyboxPresetNublado,
                    Texto::SkyboxPresetEstudio,
                };
                const int idxActual = static_cast<int>(
                    AparienciaUtil::skyboxPresetDesdeEntero(static_cast<int>(ap.skyboxPreset)));
                Widgets::etiqueta(model->traducir(Texto::SkyboxApariencia));
                ImGui::SetNextItemWidth(Widgets::anchoValor());
                if (ImGui::BeginCombo("##skyboxPreset", model->traducir(kTextosSkybox[idxActual]))) {
                    for (int i = 0; i < kCantidadSkyboxPresets; ++i) {
                        const bool sel = (i == idxActual);
                        if (ImGui::Selectable(model->traducir(kTextosSkybox[i]), sel)) {
                            ap.skyboxPreset = static_cast<SkyboxPreset>(i);
                            cambio = true;
                        }
                        if (sel) ImGui::SetItemDefaultFocus();
                    }
                    ImGui::EndCombo();
                }
            }
            if (ap.skyboxPreset == SkyboxPreset::Personalizado) {
                cambio |= static_cast<bool>(
                    Widgets::campoColor(model->traducir(Texto::ColorCieloSuperior), ap.fondoSuperior));
                cambio |= static_cast<bool>(
                    Widgets::campoColor(model->traducir(Texto::ColorCieloInferior), ap.fondoInferior));
            }
            cambio |= static_cast<bool>(
                Widgets::campoColor4(model->traducir(Texto::ColorCollider), ap.colorCollider));
            {
                // El texto trae saltos de linea pensados para el ancho viejo: aca se ajusta solo.
                std::string ayuda = model->traducir(Texto::AyudaBN);
                for (char& c : ayuda)
                    if (c == '\n') c = ' ';
                Widgets::notaValor(ayuda.c_str());
            }

            cambio |= renderizarColoresApariencia(ap);

            if (Widgets::botonAncho(etiqueta(model, Texto::RestablecerApariencia).c_str())) {
                ap.restablecer();
                cambio = true;
            }

            if (cambio) model->setApariencia(ap);
          }
          Widgets::terminarCaja();
        }

        // ---- Controles: sensibilidad de camara y de movimiento. ----
        if (pestanaOpciones_ == 2) {
            if (cajaPestana(model->traducir(Texto::Controles), "##cajaControles",
                            "gamepad-white.png")) {
                float sensibilidad = model->getSensibilidadCamara();
                if (Widgets::campoDeslizador(model->traducir(Texto::SensibilidadCamara),
                                             &sensibilidad, 0.02f, 5.0f, "%.2f"))
                    model->setSensibilidadCamara(sensibilidad);
                float movimiento = model->getSensibilidadMovimientoCamara();
                if (Widgets::campoDeslizador(model->traducir(Texto::SensibilidadMovimiento),
                                             &movimiento, 0.1f, 5.0f, "%.2f"))
                    model->setSensibilidadMovimientoCamara(movimiento);
            }
            Widgets::terminarCaja();
        }

        // ---- Atajos: perfiles globales (3D/2D), personalizados y por proyecto. ----
        if (pestanaOpciones_ == 3) {
          if (cajaPestana("Atajos", "##cajaAtajos", "gamepad-white.png")) {
            // Borde derecho de la caja: los botones de tecla se alinean contra el.
            const float bordeAtajos = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x;
            static int accionCapturando = -1;
            static char filtroAtajos[64] = "";
            static char nuevoPerfilNombre[64] = "";
            static std::string perfilEditando = GestorPerfilesAtajosEditor::kPerfilGlobal3D;
            static std::string proyectoAsociar;

            const GestorPerfilesAtajosEditor& gestorActual = model->getPerfilesAtajos();
            if (perfilEditando != GestorPerfilesAtajosEditor::kPerfilGlobal3D &&
                perfilEditando != GestorPerfilesAtajosEditor::kPerfilGlobal2D &&
                gestorActual.perfilesPersonalizados.find(perfilEditando) ==
                    gestorActual.perfilesPersonalizados.end()) {
                perfilEditando = GestorPerfilesAtajosEditor::kPerfilGlobal3D;
            }

            auto etiquetaPerfil = [](const std::string& id) -> std::string {
                if (id == GestorPerfilesAtajosEditor::kPerfilGlobal3D)
                    return "Global (3D por defecto)";
                if (id == GestorPerfilesAtajosEditor::kPerfilGlobal2D)
                    return "Global (2D: W/S subir/bajar)";
                return id;
            };

            // 1) Selector de perfil en edicion + crear/eliminar perfil
            ImGui::TextDisabled("Perfil de atajos a editar");
            ImGui::SetNextItemWidth(-1.0f);
            if (ImGui::BeginCombo("##perfilEditando", etiquetaPerfil(perfilEditando).c_str())) {
                const bool sel3D = (perfilEditando == GestorPerfilesAtajosEditor::kPerfilGlobal3D);
                if (ImGui::Selectable("Global (3D por defecto)", sel3D)) {
                    perfilEditando = GestorPerfilesAtajosEditor::kPerfilGlobal3D;
                    accionCapturando = -1;
                }
                const bool sel2D = (perfilEditando == GestorPerfilesAtajosEditor::kPerfilGlobal2D);
                if (ImGui::Selectable("Global (2D: W/S subir/bajar)", sel2D)) {
                    perfilEditando = GestorPerfilesAtajosEditor::kPerfilGlobal2D;
                    accionCapturando = -1;
                }
                if (!gestorActual.perfilesPersonalizados.empty()) ImGui::Separator();
                for (const auto& [nombre, _] : gestorActual.perfilesPersonalizados) {
                    const bool sel = (perfilEditando == nombre);
                    if (ImGui::Selectable(nombre.c_str(), sel)) {
                        perfilEditando = nombre;
                        accionCapturando = -1;
                    }
                }
                ImGui::EndCombo();
            }

            // Crear nuevo perfil (clona el perfil actual) y eliminar personalizado
            const bool esPersonalizado =
                perfilEditando != GestorPerfilesAtajosEditor::kPerfilGlobal3D &&
                perfilEditando != GestorPerfilesAtajosEditor::kPerfilGlobal2D;
            ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - Ui::px(esPersonalizado ? 160.0f : 80.0f));
            ImGui::InputTextWithHint("##nuevoPerfilNombre", "Nuevo perfil...",
                                     nuevoPerfilNombre, sizeof(nuevoPerfilNombre));
            ImGui::SameLine();
            if (ImGui::Button("Crear##crearPerfil", ImVec2(Ui::px(72.0f), 0.0f))) {
                std::string nombre = nuevoPerfilNombre;
                if (!nombre.empty() && !GestorPerfilesAtajosEditor::esReservado(nombre)) {
                    GestorPerfilesAtajosEditor copia = gestorActual;
                    if (copia.crearPerfil(nombre, gestorActual.obtener(perfilEditando))) {
                        model->setPerfilesAtajos(copia);
                        perfilEditando = nombre;
                        nuevoPerfilNombre[0] = '\0';
                        accionCapturando = -1;
                    }
                }
            }
            if (esPersonalizado) {
                ImGui::SameLine();
                if (ImGui::Button("Eliminar##delPerfil", ImVec2(Ui::px(72.0f), 0.0f))) {
                    GestorPerfilesAtajosEditor copia = gestorActual;
                    if (copia.eliminarPerfil(perfilEditando)) {
                        model->setPerfilesAtajos(copia);
                        perfilEditando = GestorPerfilesAtajosEditor::kPerfilGlobal3D;
                        accionCapturando = -1;
                    }
                }
            }

            // 2) Asociacion por proyecto (hereda Global auto 2D/3D o usa perfil propio)
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::TextDisabled("Asociar perfil a un proyecto");

            std::vector<std::string> listaProyectos = model->getProyectosDisponibles();
            const std::string& proyActivo = model->getNombreProyecto();
            if (!proyActivo.empty() &&
                std::find(listaProyectos.begin(), listaProyectos.end(), proyActivo) ==
                    listaProyectos.end()) {
                listaProyectos.insert(listaProyectos.begin(), proyActivo);
            }
            if (proyectoAsociar.empty() ||
                std::find(listaProyectos.begin(), listaProyectos.end(), proyectoAsociar) ==
                    listaProyectos.end()) {
                proyectoAsociar = !proyActivo.empty()
                                      ? proyActivo
                                      : (listaProyectos.empty() ? std::string() : listaProyectos.front());
            }

            if (listaProyectos.empty()) {
                ImGui::TextDisabled("No hay proyectos disponibles para asociar.");
            } else {
                const bool es2D = (model->getDimensionDeProyecto(proyectoAsociar) ==
                                   DimensionProyecto::DosD);
                const std::string etProy =
                    proyectoAsociar + (es2D ? " [2D]" : " [3D]");
                ImGui::SetNextItemWidth(-1.0f);
                if (ImGui::BeginCombo("##proyAsociar", etProy.c_str())) {
                    for (const std::string& p : listaProyectos) {
                        const bool p2d = (model->getDimensionDeProyecto(p) ==
                                          DimensionProyecto::DosD);
                        const std::string et = p + (p2d ? " [2D]" : " [3D]");
                        if (ImGui::Selectable(et.c_str(), p == proyectoAsociar)) {
                            proyectoAsociar = p;
                        }
                    }
                    ImGui::EndCombo();
                }

                const std::string asignado = gestorActual.perfilAsignadoA(proyectoAsociar);
                const std::string etAuto =
                    std::string("Heredar Global (auto -> ") + (es2D ? "Global 2D)" : "Global 3D)");
                const std::string etAsignado =
                    asignado.empty() ? etAuto : etiquetaPerfil(asignado);
                ImGui::SetNextItemWidth(-1.0f);
                if (ImGui::BeginCombo("##perfilDeProyecto", etAsignado.c_str())) {
                    if (ImGui::Selectable(etAuto.c_str(), asignado.empty())) {
                        GestorPerfilesAtajosEditor copia = gestorActual;
                        copia.asignarPerfilAProyecto(proyectoAsociar, "");
                        model->setPerfilesAtajos(copia);
                    }
                    if (ImGui::Selectable("Global (3D por defecto)",
                                          asignado == GestorPerfilesAtajosEditor::kPerfilGlobal3D)) {
                        GestorPerfilesAtajosEditor copia = gestorActual;
                        copia.asignarPerfilAProyecto(proyectoAsociar,
                                                     GestorPerfilesAtajosEditor::kPerfilGlobal3D);
                        model->setPerfilesAtajos(copia);
                    }
                    if (ImGui::Selectable("Global (2D: W/S subir/bajar)",
                                          asignado == GestorPerfilesAtajosEditor::kPerfilGlobal2D)) {
                        GestorPerfilesAtajosEditor copia = gestorActual;
                        copia.asignarPerfilAProyecto(proyectoAsociar,
                                                     GestorPerfilesAtajosEditor::kPerfilGlobal2D);
                        model->setPerfilesAtajos(copia);
                    }
                    if (!gestorActual.perfilesPersonalizados.empty()) ImGui::Separator();
                    for (const auto& [nombre, _] : gestorActual.perfilesPersonalizados) {
                        if (ImGui::Selectable(nombre.c_str(), asignado == nombre)) {
                            GestorPerfilesAtajosEditor copia = gestorActual;
                            copia.asignarPerfilAProyecto(proyectoAsociar, nombre);
                            model->setPerfilesAtajos(copia);
                        }
                    }
                    ImGui::EndCombo();
                }

                const std::string btnPropio =
                    "Personalizar perfil para '" + proyectoAsociar + "'";
                if (ImGui::Button(btnPropio.c_str(), ImVec2(-1.0f, 0.0f))) {
                    GestorPerfilesAtajosEditor copia = gestorActual;
                    const std::string creado =
                        copia.crearOAsignarPerfilParaProyecto(proyectoAsociar, es2D);
                    if (!creado.empty()) {
                        model->setPerfilesAtajos(copia);
                        perfilEditando = creado;
                        accionCapturando = -1;
                    }
                }
            }

            // 3) Tabla de teclas del perfil seleccionado
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::SetNextItemWidth(-1.0f);
            ImGui::InputTextWithHint("##filtroAtajos", "Buscar accion...", filtroAtajos,
                                     sizeof(filtroAtajos));
            ImGui::Spacing();

            const bool modoDefecto2D =
                (perfilEditando == GestorPerfilesAtajosEditor::kPerfilGlobal2D) ||
                (!proyectoAsociar.empty() &&
                 perfilEditando == ("Proyecto: " + proyectoAsociar) &&
                 model->getDimensionDeProyecto(proyectoAsociar) == DimensionProyecto::DosD);

            // Captura en vivo de la siguiente tecla o acorde de modificadores.
            static bool capPicoCtrl = false;
            static bool capPicoShift = false;
            static bool capPicoAlt = false;
            static bool capModVisto = false;
            auto limpiarCapturaMods = [&]() {
                capPicoCtrl = false;
                capPicoShift = false;
                capPicoAlt = false;
                capModVisto = false;
            };
            if (accionCapturando >= 0 &&
                accionCapturando < static_cast<int>(kTotalAccionesEditor)) {
                const auto accionObj = static_cast<AccionEditor>(accionCapturando);
                const auto& metaCap = MapaAtajosEditor::metadato(accionObj);
                if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
                    accionCapturando = -1;
                    limpiarCapturaMods();
                } else if (ImGui::IsKeyPressed(ImGuiKey_Delete, false) ||
                           ImGui::IsKeyPressed(ImGuiKey_Backspace, false)) {
                    GestorPerfilesAtajosEditor copia = model->getPerfilesAtajos();
                    if (MapaAtajosEditor* mapa = copia.obtenerMutable(perfilEditando)) {
                        mapa->establecer(accionObj, CombinacionTecla{});
                        model->setPerfilesAtajos(copia);
                    }
                    accionCapturando = -1;
                    limpiarCapturaMods();
                } else if (metaCap.soloModificadores) {
                    const ImGuiIO& io = ImGui::GetIO();
                    const bool algunoActivo = io.KeyCtrl || io.KeyShift || io.KeyAlt;
                    if (algunoActivo) {
                        capPicoCtrl |= io.KeyCtrl;
                        capPicoShift |= io.KeyShift;
                        capPicoAlt |= io.KeyAlt;
                        capModVisto = true;
                    } else if (capModVisto) {
                        CombinacionTecla nueva;
                        nueva.ctrl = capPicoCtrl;
                        nueva.shift = capPicoShift;
                        nueva.alt = capPicoAlt;
                        GestorPerfilesAtajosEditor copia = model->getPerfilesAtajos();
                        if (MapaAtajosEditor* mapa = copia.obtenerMutable(perfilEditando)) {
                            mapa->establecer(accionObj, nueva);
                            model->setPerfilesAtajos(copia);
                        }
                        accionCapturando = -1;
                        limpiarCapturaMods();
                    }
                } else {
                    struct MapaImGuiTecla {
                        ImGuiKey clave;
                        const char* nombre;
                    };
                    static const MapaImGuiTecla kTeclasCapturables[] = {
                        {ImGuiKey_A, "A"}, {ImGuiKey_B, "B"}, {ImGuiKey_C, "C"}, {ImGuiKey_D, "D"},
                        {ImGuiKey_E, "E"}, {ImGuiKey_F, "F"}, {ImGuiKey_G, "G"}, {ImGuiKey_H, "H"},
                        {ImGuiKey_I, "I"}, {ImGuiKey_J, "J"}, {ImGuiKey_K, "K"}, {ImGuiKey_L, "L"},
                        {ImGuiKey_M, "M"}, {ImGuiKey_N, "N"}, {ImGuiKey_O, "O"}, {ImGuiKey_P, "P"},
                        {ImGuiKey_Q, "Q"}, {ImGuiKey_R, "R"}, {ImGuiKey_S, "S"}, {ImGuiKey_T, "T"},
                        {ImGuiKey_U, "U"}, {ImGuiKey_V, "V"}, {ImGuiKey_W, "W"}, {ImGuiKey_X, "X"},
                        {ImGuiKey_Y, "Y"}, {ImGuiKey_Z, "Z"},
                        {ImGuiKey_0, "D0"}, {ImGuiKey_1, "D1"}, {ImGuiKey_2, "D2"}, {ImGuiKey_3, "D3"},
                        {ImGuiKey_4, "D4"}, {ImGuiKey_5, "D5"}, {ImGuiKey_6, "D6"}, {ImGuiKey_7, "D7"},
                        {ImGuiKey_8, "D8"}, {ImGuiKey_9, "D9"},
                        {ImGuiKey_Space, "SPACE"}, {ImGuiKey_Enter, "ENTER"}, {ImGuiKey_Tab, "TAB"},
                        {ImGuiKey_UpArrow, "UP"}, {ImGuiKey_DownArrow, "DOWN"},
                        {ImGuiKey_LeftArrow, "LEFT"}, {ImGuiKey_RightArrow, "RIGHT"},
                        {ImGuiKey_Home, "HOME"}, {ImGuiKey_End, "END"},
                        {ImGuiKey_PageUp, "PAGE_UP"}, {ImGuiKey_PageDown, "PAGE_DOWN"},
                        {ImGuiKey_F1, "F1"}, {ImGuiKey_F2, "F2"}, {ImGuiKey_F3, "F3"}, {ImGuiKey_F4, "F4"},
                        {ImGuiKey_F5, "F5"}, {ImGuiKey_F6, "F6"}, {ImGuiKey_F7, "F7"}, {ImGuiKey_F8, "F8"},
                        {ImGuiKey_F9, "F9"}, {ImGuiKey_F10, "F10"}, {ImGuiKey_F11, "F11"}, {ImGuiKey_F12, "F12"},
                        {ImGuiKey_LeftShift, "LEFT_SHIFT"},
                    };
                    const ImGuiIO& io = ImGui::GetIO();
                    const bool esMov = metaCap.movimientoContinuo;
                    for (const auto& t : kTeclasCapturables) {
                        if (!esMov && t.clave == ImGuiKey_LeftShift) continue;
                        if (ImGui::IsKeyPressed(t.clave, false)) {
                            CombinacionTecla nueva;
                            nueva.tecla = t.nombre;
                            if (!esMov) {
                                nueva.ctrl = io.KeyCtrl;
                                nueva.shift = io.KeyShift;
                                nueva.alt = io.KeyAlt;
                            }
                            GestorPerfilesAtajosEditor copia = model->getPerfilesAtajos();
                            if (MapaAtajosEditor* mapa = copia.obtenerMutable(perfilEditando)) {
                                mapa->establecer(accionObj, nueva);
                                model->setPerfilesAtajos(copia);
                            }
                            accionCapturando = -1;
                            limpiarCapturaMods();
                            break;
                        }
                    }
                }
            }

            std::string filtroMin = filtroAtajos;
            std::transform(filtroMin.begin(), filtroMin.end(), filtroMin.begin(),
                           [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });

            const MapaAtajosEditor& mapaActual =
                model->getPerfilesAtajos().obtener(perfilEditando, modoDefecto2D);
            CategoriaAtajoEditor catAnterior = static_cast<CategoriaAtajoEditor>(255);
            for (const auto& m : MapaAtajosEditor::metadatos()) {
                if (!filtroMin.empty()) {
                    std::string et = m.etiqueta;
                    std::transform(et.begin(), et.end(), et.begin(),
                                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
                    if (et.find(filtroMin) == std::string::npos) continue;
                }
                if (m.categoria != catAnterior) {
                    catAnterior = m.categoria;
                    ImGui::Spacing();
                    ImGui::TextDisabled("%s", MapaAtajosEditor::nombreCategoria(m.categoria));
                    ImGui::Separator();
                }

                const int idx = static_cast<int>(m.accion);
                const auto conflictos = mapaActual.conflictosPara(m.accion);
                ImGui::PushID(idx);

                if (!conflictos.empty()) {
                    ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.2f, 1.0f), "%s (!)", m.etiqueta);
                } else {
                    ImGui::TextUnformatted(m.etiqueta);
                }
                const float anchoBtnAtajo = Ui::px(130.0f);
                ImGui::SameLine(bordeAtajos - anchoBtnAtajo - ImGui::GetStyle().ItemSpacing.x -
                                ImGui::GetFrameHeight());
                const bool capturando = (accionCapturando == idx);
                std::string textoBtn;
                if (capturando) {
                    if (m.soloModificadores) {
                        if (capModVisto) {
                            CombinacionTecla vista{"", capPicoCtrl, capPicoShift, capPicoAlt};
                            textoBtn = vista.formatear() + "...";
                        } else {
                            textoBtn = "Modificadores...";
                        }
                    } else {
                        textoBtn = "Pulsa tecla...";
                    }
                } else {
                    textoBtn = mapaActual.obtener(m.accion).formatear();
                }
                if (ImGui::Button(textoBtn.c_str(), ImVec2(anchoBtnAtajo, 0.0f))) {
                    accionCapturando = capturando ? -1 : idx;
                    limpiarCapturaMods();
                }
                ImGui::SameLine();
                if (ImGui::Button("R", ImVec2(ImGui::GetFrameHeight(), 0.0f))) {
                    GestorPerfilesAtajosEditor copia = model->getPerfilesAtajos();
                    if (MapaAtajosEditor* mapa = copia.obtenerMutable(perfilEditando)) {
                        mapa->restablecerAccion(m.accion, modoDefecto2D);
                        model->setPerfilesAtajos(copia);
                    }
                    if (accionCapturando == idx) {
                        accionCapturando = -1;
                        limpiarCapturaMods();
                    }
                }
                ImGui::PopID();
            }

            ImGui::Spacing();
            ImGui::TextDisabled("Esc cancela captura; Supr limpia el atajo.");
            if (ImGui::Button("Restablecer este perfil", ImVec2(-1.0f, 0.0f))) {
                GestorPerfilesAtajosEditor copia = model->getPerfilesAtajos();
                if (MapaAtajosEditor* mapa = copia.obtenerMutable(perfilEditando)) {
                    mapa->restablecer(modoDefecto2D);
                    model->setPerfilesAtajos(copia);
                }
                accionCapturando = -1;
            }
          }
          Widgets::terminarCaja();
        }

        // ---- Proyectos: sistemas de exportacion, scripting y Pruebas y Entorno. ----
        if (pestanaOpciones_ == 4) {
            if (cajaPestana(model->traducir(Texto::Proyectos), "##cajaProyectosOpciones",
                            "package-white.png"))
                renderizarPestanaProyectosOpciones();
            Widgets::terminarCaja();
        }
    }
    ImGui::EndChild();

    // Abajo, fuera del area con scroll y de las pestanas: "Restablecer
    // configuracion" y "Volver", centrados juntos. El reset pide confirmacion
    // porque vuelve todo a los valores de fabrica de una vez.
    const float anchoVolver = Ui::px(180.0f);
    const std::string textoReset = etiqueta(model, Texto::RestablecerConfiguracion);
    const float anchoReset = std::max(
        anchoVolver, ImGui::CalcTextSize(textoReset.c_str(), nullptr, true).x +
                         ImGui::GetStyle().FramePadding.x * 2.0f + Ui::px(24.0f));
    const float espacioBotones = ImGui::GetStyle().ItemSpacing.x;
    ImGui::SetCursorPosX(std::floor(
        (ImGui::GetWindowWidth() - (anchoReset + espacioBotones + anchoVolver)) * 0.5f));
    if (ImGui::Button(textoReset.c_str(), ImVec2(anchoReset, altoVolver)))
        ImGui::OpenPopup("###ConfirmarRestablecerConfiguracion");
    ImGui::SameLine(0.0f, espacioBotones);
    if (ImGui::Button(etiqueta(model, Texto::Volver).c_str(), ImVec2(anchoVolver, altoVolver)))
        model->volver();

    const ImVec2 centro = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(centro, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(Ui::px(460.0f), 0.0f));
    const std::string tituloReset =
        std::string(model->traducir(Texto::ConfirmarRestablecerConfiguracion)) +
        "###ConfirmarRestablecerConfiguracion";
    if (ImGui::BeginPopupModal(tituloReset.c_str(), nullptr,
                               ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove)) {
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextUnformatted(model->traducir(Texto::AvisoRestablecerConfiguracion));
        ImGui::PopTextWrapPos();
        ImGui::Dummy(ImVec2(0.0f, Ui::px(6.0f)));
        const float anchoModal = Ui::px(140.0f);
        ImGui::SetCursorPosX(ImGui::GetWindowWidth() - ImGui::GetStyle().WindowPadding.x -
                             anchoModal * 2.0f - espacioBotones);
        if (ImGui::Button(etiqueta(model, Texto::Cancelar).c_str(), ImVec2(anchoModal, 0.0f)) ||
            ImGui::IsKeyPressed(ImGuiKey_Escape))
            ImGui::CloseCurrentPopup();
        ImGui::SameLine(0.0f, espacioBotones);
        if (Widgets::botonPrincipal(model->traducir(Texto::Restablecer),
                                    ImVec2(anchoModal, 0.0f))) {
            model->restablecerConfiguracion();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
    ImGui::EndChild();
    Widgets::terminarEstilo();
}
