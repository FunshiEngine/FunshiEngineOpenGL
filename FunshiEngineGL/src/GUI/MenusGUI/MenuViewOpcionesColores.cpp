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
// Pestaña Apariencia de Opciones: colores personalizados y temas guardados.
#include "MenuViewDetalle.h"

#include <cstdio>
#include <string>
#include <vector>

#include "../../Configuracion/TemasGuardados.h"
#include "../../Localizacion/Localizacion.h"
#include "../Tema/TemaEditor.h"

namespace {

// Fila de un color opcional: rotulo, "(del tema)" mientras no se haya tocado,
// el selector y "Restablecer" cuando esta personalizado. El selector muestra
// el color que se ve hoy, asi el usuario parte de ahi al personalizarlo.
bool filaColor(const MenuModel* model, const char* id, Texto rotulo,
               ColorOpcional& c, const ImVec4& vigente, Texto sinPersonalizar,
               bool conAlfa) {
    bool cambio = false;
    ImGui::PushID(id);
    ImGui::TextUnformatted(model->traducir(rotulo));
    if (!c.personalizado) {
        ImGui::SameLine();
        ImGui::TextDisabled("(%s)", model->traducir(sinPersonalizar));
    }
    float rgba[4] = {vigente.x, vigente.y, vigente.z, vigente.w};
    if (c.personalizado)
        for (int i = 0; i < 4; ++i) rgba[i] = c.rgba[i];
    const ImGuiColorEditFlags flags =
        conAlfa ? ImGuiColorEditFlags_AlphaBar : ImGuiColorEditFlags_NoAlpha;
    if (c.personalizado) ImGui::SetNextItemWidth(-Ui::px(110.0f));
    if (ImGui::ColorEdit4("##color", rgba, flags)) {
        c.fijar(rgba[0], rgba[1], rgba[2], conAlfa ? rgba[3] : 1.0f);
        cambio = true;
    }
    if (c.personalizado) {
        ImGui::SameLine();
        if (ImGui::Button(etiqueta(model, Texto::RestablecerColor).c_str())) {
            c.restablecer();
            cambio = true;
        }
    }
    ImGui::PopID();
    return cambio;
}

// Aviso bajo el color del texto cuando no se lee bien sobre el fondo.
void avisoContraste(ImGuiCol texto) {
    const ImGuiStyle& s = ImGui::GetStyle();
    const float t[3] = {s.Colors[texto].x, s.Colors[texto].y, s.Colors[texto].z};
    const float f[3] = {s.Colors[ImGuiCol_WindowBg].x, s.Colors[ImGuiCol_WindowBg].y,
                        s.Colors[ImGuiCol_WindowBg].z};
    const float relacion = AparienciaUtil::contraste(t, f);
    if (relacion < AparienciaUtil::kContrasteTextoMin)
        TemaEditor::texto(TemaEditor::RolColor::Aviso, "%s",
                          Localizacion::formato(Texto::AvisoContraste, relacion).c_str());
}

struct FilaRol {
    RolTema rol;
    ImGuiCol col;
    Texto rotulo;
    bool alfa;
};

constexpr FilaRol kFilasRol[] = {
    {RolTema::FondoVentana, ImGuiCol_WindowBg, Texto::RolFondoVentana, false},
    {RolTema::FondoPanel, ImGuiCol_ChildBg, Texto::RolFondoPanel, true},
    {RolTema::FondoPopup, ImGuiCol_PopupBg, Texto::RolFondoPopup, true},
    {RolTema::Texto, ImGuiCol_Text, Texto::RolTexto, false},
    {RolTema::TextoAtenuado, ImGuiCol_TextDisabled, Texto::RolTextoAtenuado, false},
    {RolTema::Borde, ImGuiCol_Border, Texto::RolBorde, true},
    {RolTema::BarraMenu, ImGuiCol_MenuBarBg, Texto::RolBarraMenu, false},
    {RolTema::BarraTitulo, ImGuiCol_TitleBg, Texto::RolBarraTitulo, false},
    {RolTema::Campo, ImGuiCol_FrameBg, Texto::RolCampo, true},
};

constexpr Texto kRotulosEstado[kRolesEstado] = {
    Texto::EstadoError, Texto::EstadoAviso, Texto::EstadoExito, Texto::EstadoAtenuado};

ImVec4 aVec(const float c[3]) { return ImVec4(c[0], c[1], c[2], 1.0f); }

// Estado de la seccion de temas guardados entre frames.
struct EstadoTemas {
    char nombre[64] = "";
    char ruta[512] = "";
    std::string mensaje;
    bool mensajeEsError = false;
    std::vector<TemasGuardados::Tema> lista;
    bool listaCargada = false;
};

EstadoTemas& estadoTemas() {
    static EstadoTemas estado;
    return estado;
}

}  // namespace

bool MenuView::renderizarColoresApariencia(Apariencia& ap) {
    bool cambio = false;
    const ImGuiStyle& estilo = ImGui::GetStyle();

    if (ImGui::CollapsingHeader(etiqueta(model, Texto::SeccionColoresInterfaz).c_str())) {
        for (const FilaRol& fila : kFilasRol) {
            cambio |= filaColor(model, AparienciaUtil::claveRolTema(fila.rol), fila.rotulo,
                                ap.rol(fila.rol), estilo.Colors[fila.col],
                                Texto::ColorDelTema, fila.alfa);
            if (fila.rol == RolTema::Texto) avisoContraste(ImGuiCol_Text);
            if (fila.rol == RolTema::TextoAtenuado) avisoContraste(ImGuiCol_TextDisabled);
        }
    }

    if (ImGui::CollapsingHeader(etiqueta(model, Texto::SeccionColoresEstado).c_str())) {
        // El color "del tema" se calcula con el perfil sin ese estado, para
        // que el selector muestre el de fabrica y no el personalizado.
        Apariencia deFabrica = ap;
        for (ColorOpcional& c : deFabrica.estados) c.restablecer();
        for (int i = 0; i < kRolesEstado; ++i) {
            const auto rol = static_cast<RolEstado>(i);
            cambio |= filaColor(model, AparienciaUtil::claveRolEstado(rol), kRotulosEstado[i],
                                ap.estado(rol),
                                TemaEditor::color(static_cast<TemaEditor::RolColor>(i),
                                                  deFabrica),
                                Texto::ColorDelTema, false);
        }
    }

    if (ImGui::CollapsingHeader(etiqueta(model, Texto::SeccionColoresVista).c_str())) {
        cambio |= filaColor(model, "resaltado", Texto::ColorResaltadoSeleccion, ap.resaltado,
                            aVec(ap.acento), Texto::ColorSigueAcento, false);
        cambio |= filaColor(model, "marcadorLuz", Texto::ColorMarcadorLuz, ap.marcadorLuz,
                            aVec(AparienciaUtil::kMarcadorLuzPorDefecto),
                            Texto::ColorDelTema, false);
        cambio |= filaColor(model, "marcadorCamara", Texto::ColorMarcadorCamara,
                            ap.marcadorCamara, aVec(AparienciaUtil::kMarcadorCamaraPorDefecto),
                            Texto::ColorDelTema, false);
    }

    if (ImGui::CollapsingHeader(etiqueta(model, Texto::SeccionTemasGuardados).c_str())) {
        EstadoTemas& e = estadoTemas();
        const std::string carpeta = TemasGuardados::carpetaPorDefecto();
        if (!e.listaCargada) {
            e.lista = TemasGuardados::listar(carpeta, ap);
            e.listaCargada = true;
        }
        const auto avisar = [&e](const std::string& texto, bool error) {
            e.mensaje = texto;
            e.mensajeEsError = error;
        };

        ImGui::TextUnformatted(model->traducir(Texto::NombreTema));
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::InputText("##nombreTema", e.nombre, sizeof(e.nombre));
        if (ImGui::Button(etiqueta(model, Texto::GuardarTemaActual).c_str(),
                          ImVec2(-1.0f, 0.0f))) {
            std::string error;
            if (TemasGuardados::guardar(carpeta, e.nombre, ap, error)) {
                avisar(model->traducir(Texto::TemaGuardado), false);
                e.listaCargada = false;
            } else {
                avisar(Localizacion::formato(Texto::TemaNoValido, error.c_str()), true);
            }
        }

        if (e.lista.empty()) ImGui::TextDisabled("%s", model->traducir(Texto::SinTemasGuardados));
        for (std::size_t i = 0; i < e.lista.size(); ++i) {
            const TemasGuardados::Tema& tema = e.lista[i];
            ImGui::PushID(static_cast<int>(i));
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(tema.nombre.c_str());
            ImGui::SameLine();
            if (ImGui::SmallButton(etiqueta(model, Texto::AplicarTema).c_str())) {
                ap = tema.apariencia;
                ap.radioDifuminado = model->getApariencia().radioDifuminado;
                cambio = true;
            }
            ImGui::SameLine();
            if (ImGui::SmallButton(etiqueta(model, Texto::EliminarTema).c_str())) {
                TemasGuardados::eliminar(carpeta, tema.nombre);
                e.listaCargada = false;
            }
            ImGui::PopID();
        }

        ImGui::Separator();
        ImGui::TextUnformatted(model->traducir(Texto::RutaArchivoTema));
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::InputText("##rutaTema", e.ruta, sizeof(e.ruta));
        if (ImGui::Button(etiqueta(model, Texto::ExportarTema).c_str())) {
            std::string error;
            const std::string nombre = e.nombre[0] ? e.nombre : "Tema";
            if (TemasGuardados::exportar(e.ruta, nombre, ap, error))
                avisar(model->traducir(Texto::TemaExportado), false);
            else
                avisar(Localizacion::formato(Texto::TemaNoValido, error.c_str()), true);
        }
        ImGui::SameLine();
        if (ImGui::Button(etiqueta(model, Texto::ImportarTema).c_str())) {
            std::string error;
            TemasGuardados::Tema tema;
            if (TemasGuardados::importar(e.ruta, ap, tema, error)) {
                ap = tema.apariencia;
                cambio = true;
                avisar(model->traducir(Texto::TemaImportado), false);
            } else {
                avisar(Localizacion::formato(Texto::TemaNoValido, error.c_str()), true);
            }
        }
        if (!e.mensaje.empty())
            TemaEditor::texto(e.mensajeEsError ? TemaEditor::RolColor::Error
                                               : TemaEditor::RolColor::Exito,
                              "%s", e.mensaje.c_str());
    }
    return cambio;
}
