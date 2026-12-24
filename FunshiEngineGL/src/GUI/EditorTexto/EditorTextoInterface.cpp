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
#include "EditorTextoInterface.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <filesystem>

#include <imgui.h>
#include <ImGuiColorTextEdit/TextEditor.h>

#include "../Tema/Escala.h"
#include "../Tema/FuentesEditor.h"
#include "../Tema/TemaEditor.h"
#include "../Widgets/Widgets.h"
#include "../WindowNames.h"
#include "../../Localizacion/Localizacion.h"

using Localizacion::Texto;

namespace {

std::string extensionMinusculas(const std::string& ruta) {
    std::string ext = std::filesystem::path(ruta).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return ext;
}

TextEditor::LanguageDefinition definicionJava() {
    TextEditor::LanguageDefinition def = TextEditor::LanguageDefinition::CPlusPlus();
    def.mName = "Java";
    def.mKeywords.clear();
    static const char* const kPalabras[] = {
        "abstract", "assert", "boolean", "break", "byte", "case", "catch", "char", "class",
        "const", "continue", "default", "do", "double", "else", "enum", "extends", "false",
        "final", "finally", "float", "for", "goto", "if", "implements", "import", "instanceof",
        "int", "interface", "long", "native", "new", "null", "package", "private", "protected",
        "public", "return", "short", "static", "strictfp", "super", "switch", "synchronized",
        "this", "throw", "throws", "transient", "true", "try", "var", "void", "volatile", "while",
    };
    for (const char* k : kPalabras) def.mKeywords.insert(k);
    def.mIdentifiers.clear();
    static const char* const kTipos[] = {
        "String", "Object", "Math", "System", "List", "ArrayList", "Map", "HashMap",
        "Comportamiento", "Nativo",
    };
    for (const char* t : kTipos) {
        TextEditor::Identifier id;
        def.mIdentifiers.insert(std::make_pair(std::string(t), id));
    }
    return def;
}

TextEditor::LanguageDefinition definicionKotlin() {
    TextEditor::LanguageDefinition def = TextEditor::LanguageDefinition::CPlusPlus();
    def.mName = "Kotlin";
    def.mKeywords.clear();
    static const char* const kPalabras[] = {
        "as", "break", "class", "continue", "do", "else", "false", "for", "fun", "if", "in",
        "interface", "is", "null", "object", "override", "package", "private", "protected",
        "public", "return", "super", "this", "throw", "true", "try", "typealias", "val", "var",
        "when", "while", "import", "data", "sealed", "enum", "companion", "lateinit",
    };
    for (const char* k : kPalabras) def.mKeywords.insert(k);
    return def;
}

TextEditor::LanguageDefinition definicionRust() {
    TextEditor::LanguageDefinition def = TextEditor::LanguageDefinition::CPlusPlus();
    def.mName = "Rust";
    def.mKeywords.clear();
    static const char* const kPalabras[] = {
        "as", "async", "await", "break", "const", "continue", "crate", "dyn", "else", "enum",
        "extern", "false", "fn", "for", "if", "impl", "in", "let", "loop", "match", "mod",
        "move", "mut", "pub", "ref", "return", "self", "Self", "static", "struct", "super",
        "trait", "true", "type", "unsafe", "use", "where", "while",
    };
    for (const char* k : kPalabras) def.mKeywords.insert(k);
    return def;
}

TextEditor::LanguageDefinition definicionJson() {
    TextEditor::LanguageDefinition def;
    def.mName = "JSON";
    def.mKeywords = {"true", "false", "null"};
    def.mTokenRegexStrings.push_back(
        std::make_pair<std::string, TextEditor::PaletteIndex>(
            "\"(\\\\.|[^\"\\\\])*\"", TextEditor::PaletteIndex::String));
    def.mTokenRegexStrings.push_back(
        std::make_pair<std::string, TextEditor::PaletteIndex>(
            "-?[0-9]+(\\.[0-9]+)?([eE][+-]?[0-9]+)?", TextEditor::PaletteIndex::Number));
    def.mTokenRegexStrings.push_back(
        std::make_pair<std::string, TextEditor::PaletteIndex>(
            "[a-zA-Z_][a-zA-Z0-9_]*", TextEditor::PaletteIndex::Identifier));
    def.mTokenRegexStrings.push_back(
        std::make_pair<std::string, TextEditor::PaletteIndex>(
            "[\\{\\}\\[\\]:,]", TextEditor::PaletteIndex::Punctuation));
    def.mCommentStart = "";
    def.mCommentEnd = "";
    def.mSingleLineComment = "";
    def.mCaseSensitive = true;
    def.mAutoIndentation = true;
    return def;
}

TextEditor::LanguageDefinition definicionParaRuta(const std::string& ruta,
                                                  std::string& nombreSalida) {
    const std::string ext = extensionMinusculas(ruta);
    if (ext == ".java") {
        nombreSalida = "Java";
        return definicionJava();
    }
    if (ext == ".kt" || ext == ".kts") {
        nombreSalida = "Kotlin";
        return definicionKotlin();
    }
    if (ext == ".rs") {
        nombreSalida = "Rust";
        return definicionRust();
    }
    if (ext == ".json" || ext == ".fnep") {
        nombreSalida = "JSON";
        return definicionJson();
    }
    if (ext == ".cpp" || ext == ".cc" || ext == ".cxx" || ext == ".hpp" || ext == ".h") {
        nombreSalida = "C++";
        return TextEditor::LanguageDefinition::CPlusPlus();
    }
    if (ext == ".c") {
        nombreSalida = "C";
        return TextEditor::LanguageDefinition::C();
    }
    if (ext == ".glsl" || ext == ".vert" || ext == ".frag") {
        nombreSalida = "GLSL";
        return TextEditor::LanguageDefinition::GLSL();
    }
    if (ext == ".lua") {
        nombreSalida = "Lua";
        return TextEditor::LanguageDefinition::Lua();
    }
    if (ext == ".js") {
        nombreSalida = "JavaScript";
        return TextEditor::LanguageDefinition::CPlusPlus();
    }
    if (ext == ".html" || ext == ".htm") {
        nombreSalida = "HTML";
    } else if (ext == ".css") {
        nombreSalida = "CSS";
    } else if (ext == ".md") {
        nombreSalida = "Markdown";
    } else {
        nombreSalida = "Texto";
    }
    TextEditor::LanguageDefinition plano;
    plano.mName = nombreSalida;
    plano.mAutoIndentation = true;
    return plano;
}

// Paleta de sintaxis moderna inspirada en IDEs actuales, sincronizada con el
// tema oscuro/claro y el acento activo del motor.
TextEditor::Palette construirPaletaModerna(bool oscuro) {
    const ImVec4 acento = ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive);
    const ImU32 selCol = ImGui::ColorConvertFloat4ToU32(
        ImVec4(acento.x, acento.y, acento.z, oscuro ? 0.34f : 0.24f));
    const ImU32 curCol = ImGui::ColorConvertFloat4ToU32(
        ImVec4(acento.x, acento.y, acento.z, 1.0f));

    if (oscuro) {
        return {{
            IM_COL32(216, 222, 233, 255),  // Default
            IM_COL32(108, 182, 255, 255),  // Keyword
            IM_COL32(181, 206, 168, 255),  // Number
            IM_COL32(229, 169, 112, 255),  // String
            IM_COL32(229, 169, 112, 255),  // CharLiteral
            IM_COL32(166, 174, 188, 255),  // Punctuation
            IM_COL32(197, 134, 192, 255),  // Preprocessor
            IM_COL32(216, 222, 233, 255),  // Identifier
            IM_COL32(86, 212, 192, 255),   // KnownIdentifier
            IM_COL32(197, 134, 192, 255),  // PreprocIdentifier
            IM_COL32(106, 153, 85, 255),   // Comment (single line)
            IM_COL32(106, 153, 85, 255),   // Comment (multi line)
            IM_COL32(26, 27, 30, 255),     // Background (charcoal moderno)
            curCol,                        // Cursor
            selCol,                        // Selection
            IM_COL32(235, 77, 75, 110),    // ErrorMarker
            IM_COL32(214, 73, 73, 128),    // Breakpoint
            IM_COL32(96, 104, 118, 255),   // LineNumber
            IM_COL32(38, 40, 46, 255),     // CurrentLineFill
            IM_COL32(32, 34, 39, 255),     // CurrentLineFillInactive
            IM_COL32(52, 56, 65, 255),     // CurrentLineEdge
        }};
    }
    return {{
        IM_COL32(36, 41, 47, 255),     // Default
        IM_COL32(5, 80, 174, 255),     // Keyword
        IM_COL32(17, 99, 41, 255),     // Number
        IM_COL32(163, 21, 21, 255),    // String
        IM_COL32(163, 21, 21, 255),    // CharLiteral
        IM_COL32(87, 96, 106, 255),    // Punctuation
        IM_COL32(130, 80, 223, 255),   // Preprocessor
        IM_COL32(36, 41, 47, 255),     // Identifier
        IM_COL32(17, 110, 130, 255),   // KnownIdentifier
        IM_COL32(130, 80, 223, 255),   // PreprocIdentifier
        IM_COL32(94, 118, 94, 255),    // Comment
        IM_COL32(94, 118, 94, 255),    // MultiLineComment
        IM_COL32(250, 250, 252, 255),  // Background
        curCol,                        // Cursor
        selCol,                        // Selection
        IM_COL32(220, 53, 69, 90),     // ErrorMarker
        IM_COL32(220, 53, 69, 110),    // Breakpoint
        IM_COL32(140, 149, 159, 255),  // LineNumber
        IM_COL32(238, 241, 246, 255),  // CurrentLineFill
        IM_COL32(243, 245, 248, 255),  // CurrentLineFillInactive
        IM_COL32(216, 222, 228, 255),  // CurrentLineEdge
    }};
}

std::string textoNormalizado(const TextEditor& editor, const std::string& original) {
    std::string texto = editor.GetText();
    if (!texto.empty() && texto.back() == '\n' && (original.empty() || original.back() != '\n'))
        texto.pop_back();
    return texto;
}

std::string rutaCorta(const std::string& ruta) {
    const std::filesystem::path p(ruta);
    if (!p.has_parent_path()) return p.filename().string();
    const std::string padre = p.parent_path().filename().string();
    return padre.empty() ? p.filename().string() : (padre + "/" + p.filename().string());
}

std::string minusculasAscii(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

std::string normalizarRutaComparacion(const std::string& ruta) {
    if (ruta.empty()) return {};
    std::error_code ec;
    const std::filesystem::path canon = std::filesystem::weakly_canonical(ruta, ec);
    const std::filesystem::path norm =
        (!ec && !canon.empty()) ? canon : std::filesystem::path(ruta).lexically_normal();
    return norm.generic_string();
}

}  // namespace

EditorTextoInterface::EditorTextoInterface()
    : GeneralUserInterface(WindowNames::EditorTexto, false,
                           ImGuiWindowFlags_NoFocusOnAppearing) {}

EditorTextoInterface::~EditorTextoInterface() = default;

void EditorTextoInterface::aplicarPaletaTema(TextEditor& editor) const {
    const ImVec4 texto = ImGui::GetStyleColorVec4(ImGuiCol_Text);
    const bool oscuro = (texto.x + texto.y + texto.z) > 1.5f;
    editor.SetPalette(construirPaletaModerna(oscuro));
}

void EditorTextoInterface::abrir(const std::string& ruta) {
    stateGUI = true;
    traerAlFrente_ = true;
    const std::string objetivo = normalizarRutaComparacion(ruta);
    for (std::size_t i = 0; i < pestanas_.size(); ++i) {
        if (normalizarRutaComparacion(pestanas_[i]->documento.ruta()) == objetivo) {
            enfocar_ = static_cast<int>(i);
            activa_ = static_cast<int>(i);
            return;
        }
    }
    auto pestana = std::make_unique<Pestana>();
    std::string error;
    if (!pestana->documento.abrir(ruta, error)) {
        mensaje_ = Localizacion::formato(Texto::NoSePudoAbrir, error.c_str());
        mensajeEsError_ = true;
        return;
    }
    pestana->rutaNormalizada = normalizarRutaComparacion(pestana->documento.ruta());
    pestana->editor = std::make_unique<TextEditor>();
    pestana->editor->SetLanguageDefinition(
        definicionParaRuta(ruta, pestana->nombreLenguaje));
    pestana->editor->SetShowWhitespaces(false);
    pestana->editor->SetTabSize(4);
    pestana->editor->SetText(pestana->documento.textoGuardado());
    pestanas_.push_back(std::move(pestana));
    enfocar_ = static_cast<int>(pestanas_.size()) - 1;
    activa_ = enfocar_;
    mensaje_.clear();
    mensajeEsError_ = false;
}

void EditorTextoInterface::cerrarTodas() {
    pestanas_.clear();
    activa_ = -1;
    enfocar_ = -1;
    traerAlFrente_ = false;
    pidiendoCerrar_ = -1;
    mensaje_.clear();
    mensajeEsError_ = false;
    buscando_ = false;
    enfocarBusqueda_ = false;
    filtroBusqueda_[0] = '\0';
    totalCoincidencias_ = 0;
}

bool EditorTextoInterface::estaAbierto(const std::string& ruta) const {
    if (!stateGUI || ruta.empty()) return false;
    const std::string objetivo = normalizarRutaComparacion(ruta);
    for (const auto& pestana : pestanas_) {
        if (pestana->rutaNormalizada == objetivo) return true;
    }
    return false;
}

bool EditorTextoInterface::esArchivoActivo(const std::string& ruta) const {
    if (!stateGUI || ruta.empty()) return false;
    if (activa_ < 0 || activa_ >= static_cast<int>(pestanas_.size())) return false;
    return pestanas_[static_cast<std::size_t>(activa_)]->rutaNormalizada ==
           normalizarRutaComparacion(ruta);
}

std::string EditorTextoInterface::rutaActiva() const {
    if (!stateGUI || activa_ < 0 || activa_ >= static_cast<int>(pestanas_.size())) return {};
    return pestanas_[static_cast<std::size_t>(activa_)]->documento.ruta();
}

void EditorTextoInterface::guardar(Pestana& pestana) {
    std::string error;
    const std::string texto =
        textoNormalizado(*pestana.editor, pestana.documento.textoGuardado());
    if (pestana.documento.guardar(texto, error)) {
        pestana.sucio = false;
        pestana.cambioEnDisco = false;
        mensaje_ =
            Localizacion::formato(Texto::ArchivoGuardado, pestana.documento.nombre().c_str());
        mensajeEsError_ = false;
    } else {
        mensaje_ = Localizacion::formato(Texto::NoSePudoGuardar, error.c_str());
        mensajeEsError_ = true;
    }
}

void EditorTextoInterface::recargar(Pestana& pestana) {
    std::string error;
    const std::string ruta = pestana.documento.ruta();
    if (pestana.documento.abrir(ruta, error)) {
        pestana.editor->SetText(pestana.documento.textoGuardado());
        pestana.sucio = false;
        mensaje_.clear();
        mensajeEsError_ = false;
    }
    pestana.cambioEnDisco = false;
}

void EditorTextoInterface::cerrar(std::size_t indice) {
    if (indice >= pestanas_.size()) return;
    pestanas_.erase(pestanas_.begin() + static_cast<std::ptrdiff_t>(indice));
    if (activa_ >= static_cast<int>(pestanas_.size())) {
        activa_ = static_cast<int>(pestanas_.size()) - 1;
    }
}

void EditorTextoInterface::revisarDisco() {
    const double ahora = ImGui::GetTime();
    if (ahora - ultimaRevision_ < 1.0) return;
    ultimaRevision_ = ahora;
    for (auto& pestana : pestanas_) {
        if (!pestana->documento.cambioEnDisco()) continue;
        if (pestana->sucio)
            pestana->cambioEnDisco = true;
        else
            recargar(*pestana);
    }
}

void EditorTextoInterface::buscarEnPestana(Pestana& pestana, bool haciaAtras) {
    const std::string aguja = minusculasAscii(filtroBusqueda_);
    totalCoincidencias_ = 0;
    if (aguja.empty() || !pestana.editor) return;

    const auto lineas = pestana.editor->GetTextLines();
    std::vector<std::pair<int, int>> hits;
    for (int r = 0; r < static_cast<int>(lineas.size()); ++r) {
        const std::string baja = minusculasAscii(lineas[static_cast<std::size_t>(r)]);
        std::size_t pos = 0;
        while ((pos = baja.find(aguja, pos)) != std::string::npos) {
            hits.emplace_back(r, static_cast<int>(pos));
            pos += std::max<std::size_t>(1, aguja.size());
        }
    }
    totalCoincidencias_ = static_cast<int>(hits.size());
    if (hits.empty()) return;

    const auto cur = pestana.editor->GetCursorPosition();
    int elegido = 0;
    if (!haciaAtras) {
        elegido = 0;
        for (int i = 0; i < static_cast<int>(hits.size()); ++i) {
            if (hits[i].first > cur.mLine ||
                (hits[i].first == cur.mLine && hits[i].second > cur.mColumn)) {
                elegido = i;
                break;
            }
        }
    } else {
        elegido = static_cast<int>(hits.size()) - 1;
        for (int i = static_cast<int>(hits.size()) - 1; i >= 0; --i) {
            if (hits[i].first < cur.mLine ||
                (hits[i].first == cur.mLine && hits[i].second < cur.mColumn)) {
                elegido = i;
                break;
            }
        }
    }
    const auto [fila, col] = hits[static_cast<std::size_t>(elegido)];
    const TextEditor::Coordinates ini(fila, col);
    const TextEditor::Coordinates fin(fila, col + static_cast<int>(aguja.size()));
    pestana.editor->SetCursorPosition(fin);
    pestana.editor->SetSelection(ini, fin);
}

void EditorTextoInterface::dibujarBarraHerramientas() {
    Pestana* actual = (activa_ >= 0 && activa_ < static_cast<int>(pestanas_.size()))
                          ? pestanas_[static_cast<std::size_t>(activa_)].get()
                          : nullptr;

    Widgets::comenzarBarraPanel();
    ImGui::BeginDisabled(actual == nullptr);
    if (actual && actual->sucio) {
        const std::string lblGuardar = Localizacion::etiqueta(Texto::Guardar);
        const float anchoGuardar =
            ImGui::CalcTextSize(lblGuardar.c_str(), nullptr, true).x +
            ImGui::GetStyle().FramePadding.x * 2.0f + Ui::px(8.0f);
        if (Widgets::botonPrincipal(lblGuardar.c_str(), ImVec2(anchoGuardar, 0.0f)))
            guardar(*actual);
    } else {
        if (ImGui::Button(Localizacion::etiqueta(Texto::Guardar).c_str())) {
            if (actual) guardar(*actual);
        }
    }
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("Guardar archivo activo (Ctrl+S)");

    ImGui::SameLine();
    if (ImGui::Button(Localizacion::etiqueta(Texto::Recargar).c_str()) && actual)
        recargar(*actual);

    ImGui::SameLine();
    ImGui::BeginDisabled(!actual || !actual->editor || !actual->editor->CanUndo());
    if (ImGui::Button("Deshacer")) {
        if (actual && actual->editor) actual->editor->Undo();
    }
    ImGui::EndDisabled();

    ImGui::SameLine();
    ImGui::BeginDisabled(!actual || !actual->editor || !actual->editor->CanRedo());
    if (ImGui::Button("Rehacer")) {
        if (actual && actual->editor) actual->editor->Redo();
    }
    ImGui::EndDisabled();

    ImGui::SameLine();
    if (ImGui::Button("Buscar")) {
        buscando_ = !buscando_;
        enfocarBusqueda_ = buscando_;
    }
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        ImGui::SetTooltip("Buscar en el archivo (Ctrl+F)");
    ImGui::EndDisabled();

    // Lado derecho: indicador de cambios sin guardar o ultimo aviso.
    if (actual && actual->sucio) {
        const char* etiquetaMod = "● Sin guardar";
        const float ancho = ImGui::CalcTextSize(etiquetaMod).x;
        const float x = ImGui::GetWindowWidth() - ancho - Ui::px(14.0f);
        if (x > ImGui::GetCursorPosX() + Ui::px(8.0f)) {
            ImGui::SameLine();
            ImGui::SetCursorPosX(x);
            ImGui::TextColored(ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive), "%s",
                               etiquetaMod);
        }
    } else if (!mensaje_.empty()) {
        const float ancho = ImGui::CalcTextSize(mensaje_.c_str()).x;
        const float x = ImGui::GetWindowWidth() - ancho - Ui::px(14.0f);
        if (x > ImGui::GetCursorPosX() + Ui::px(8.0f)) {
            ImGui::SameLine();
            ImGui::SetCursorPosX(x);
            if (mensajeEsError_) {
                ImGui::TextColored(TemaEditor::color(TemaEditor::RolColor::Error), "%s",
                                   mensaje_.c_str());
            } else {
                ImGui::TextDisabled("%s", mensaje_.c_str());
            }
        }
    }
    Widgets::terminarBarraPanel();
}

void EditorTextoInterface::dibujarBarraBusqueda(Pestana& pestana) {
    if (!buscando_) return;
    const Widgets::Paleta pal = Widgets::paleta();
    ImGui::PushStyleColor(ImGuiCol_ChildBg, pal.cabecera);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, Ui::px(8.0f, 5.0f));
    const float altoBar = ImGui::GetFrameHeight() + Ui::px(10.0f);
    ImGui::BeginChild("##BarraBusquedaTexto", ImVec2(0.0f, altoBar),
                      ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_Borders,
                      ImGuiWindowFlags_NoScrollbar);
    if (enfocarBusqueda_) {
        ImGui::SetKeyboardFocusHere();
        enfocarBusqueda_ = false;
    }
    Widgets::campoBuscar("##filtroBusqueda", filtroBusqueda_, sizeof(filtroBusqueda_),
                         Ui::px(220.0f), "Buscar texto...");
    if ((ImGui::IsItemFocused() || ImGui::IsItemDeactivated()) &&
        (ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter))) {
        buscarEnPestana(pestana, ImGui::GetIO().KeyShift);
    }
    ImGui::SameLine();
    if (ImGui::Button("Anterior")) buscarEnPestana(pestana, true);
    ImGui::SameLine();
    if (ImGui::Button("Siguiente")) buscarEnPestana(pestana, false);
    if (filtroBusqueda_[0] != '\0') {
        ImGui::SameLine();
        ImGui::TextDisabled("%d", totalCoincidencias_);
    }
    ImGui::SameLine();
    if (ImGui::Button("X##cerrarBuscar") ||
        (ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows) &&
         ImGui::IsKeyPressed(ImGuiKey_Escape))) {
        buscando_ = false;
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
}

void EditorTextoInterface::dibujarBarraEstado(const Pestana& pestana) {
    const Widgets::Paleta pal = Widgets::paleta();
    const float altoPie = ImGui::GetTextLineHeight() + Ui::px(10.0f);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, pal.cabecera);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, Ui::px(10.0f, 4.0f));
    ImGui::BeginChild("##PieEditorTexto", ImVec2(0.0f, altoPie),
                      ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_Borders,
                      ImGuiWindowFlags_NoScrollbar);

    const std::string corta = rutaCorta(pestana.documento.ruta());
    ImGui::TextDisabled("%s", corta.c_str());
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", pestana.documento.ruta().c_str());
    Widgets::comenzarEstiloMenus();
    if (ImGui::BeginPopupContextItem("##ctxRutaEditor")) {
        if (Widgets::opcionMenu("Copiar ruta")) {
            ImGui::SetClipboardText(pestana.documento.ruta().c_str());
        }
        ImGui::EndPopup();
    }
    Widgets::terminarEstiloMenus();

    const auto cur = pestana.editor ? pestana.editor->GetCursorPosition()
                                    : TextEditor::Coordinates(0, 0);
    const int lineas = pestana.editor ? pestana.editor->GetTotalLines() : 0;
    const std::string info = "Ln " + std::to_string(cur.mLine + 1) + ", Col " +
                             std::to_string(cur.mColumn + 1) + "  ·  " +
                             std::to_string(lineas) + " líneas  ·  UTF-8  ·  " +
                             pestana.nombreLenguaje;
    const float anchoInfo = ImGui::CalcTextSize(info.c_str()).x;
    const float x = ImGui::GetWindowWidth() - anchoInfo - Ui::px(12.0f);
    if (x > ImGui::GetCursorPosX() + Ui::px(10.0f)) {
        ImGui::SameLine();
        ImGui::SetCursorPosX(x);
        ImGui::TextDisabled("%s", info.c_str());
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
}

void EditorTextoInterface::dibujarEstadoVacio() {
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float anchoTarjeta = std::min(Ui::px(380.0f), avail.x - Ui::px(24.0f));
    const float altoTarjeta = Ui::px(92.0f);
    const ImVec2 pos = ImGui::GetCursorPos();
    ImGui::SetCursorPos(ImVec2(pos.x + std::max(0.0f, (avail.x - anchoTarjeta) * 0.5f),
                               pos.y + std::max(0.0f, (avail.y - altoTarjeta) * 0.42f)));
    const Widgets::Paleta pal = Widgets::paleta();
    ImGui::PushStyleColor(ImGuiCol_ChildBg, pal.caja);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, Ui::px(6.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, Ui::px(16.0f, 14.0f));
    ImGui::BeginChild("##EditorVacio", ImVec2(anchoTarjeta, altoTarjeta),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoScrollbar);
    ImGui::PushFont(FuentesEditor::negrita());
    ImGui::TextUnformatted(Localizacion::tr(Texto::VentanaEditorTexto));
    ImGui::PopFont();
    ImGui::Spacing();
    ImGui::TextWrapped("%s", Localizacion::tr(Texto::SinArchivosAbiertos));
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor();
}

void EditorTextoInterface::dibujarModalCerrar() {
    if (pidiendoCerrar_ < 0 || pidiendoCerrar_ >= static_cast<int>(pestanas_.size())) {
        pidiendoCerrar_ = -1;
        return;
    }
    ImGui::OpenPopup("###GuardarCambiosTexto");
    if (!Widgets::comenzarModal(
            Localizacion::etiqueta(Texto::GuardarCambios, "###GuardarCambiosTexto").c_str()))
        return;
    Pestana& pestana = *pestanas_[static_cast<std::size_t>(pidiendoCerrar_)];
    ImGui::TextUnformatted(
        Localizacion::formato(Texto::GuardarCambiosDe, pestana.documento.nombre().c_str())
            .c_str());
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    const std::size_t indice = static_cast<std::size_t>(pidiendoCerrar_);
    if (Widgets::botonPrincipal(Localizacion::etiqueta(Texto::Guardar).c_str(),
                                ImVec2(Ui::px(100.0f), 0.0f))) {
        guardar(pestana);
        if (!pestana.sucio) cerrar(indice);
        pidiendoCerrar_ = -1;
        ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button(Localizacion::etiqueta(Texto::Descartar).c_str())) {
        cerrar(indice);
        pidiendoCerrar_ = -1;
        ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str()) ||
        ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
        pidiendoCerrar_ = -1;
        ImGui::CloseCurrentPopup();
    }
    Widgets::terminarModal();
}

void EditorTextoInterface::contentGUI() {
    revisarDisco();
    if (enfocar_ >= 0 && enfocar_ < static_cast<int>(pestanas_.size())) {
        activa_ = enfocar_;
    }
    dibujarBarraHerramientas();

    if (pestanas_.empty()) {
        activa_ = -1;
        dibujarEstadoVacio();
        return;
    }

    // Atajos de teclado cuando el editor tiene foco: Ctrl+S guardar, Ctrl+F buscar.
    const ImGuiIO& io = ImGui::GetIO();
    if (activa_ >= 0 && activa_ < static_cast<int>(pestanas_.size()) &&
        ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && io.KeyCtrl) {
        if (ImGui::IsKeyPressed(ImGuiKey_S, false))
            guardar(*pestanas_[static_cast<std::size_t>(activa_)]);
        if (ImGui::IsKeyPressed(ImGuiKey_F, false)) {
            buscando_ = true;
            enfocarBusqueda_ = true;
        }
    }

    // Estilo propio de las pestanas de documentos: marca clara del archivo
    // abierto con linea superior de acento y contraste visible aunque el foco
    // viva dentro del area de codigo (BeginChild).
    const ImVec4 acento = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
    const Widgets::Paleta pal = Widgets::paleta();
    const ImVec4 tabActiva(
        pal.ventana.x + (acento.x - pal.ventana.x) * 0.22f,
        pal.ventana.y + (acento.y - pal.ventana.y) * 0.22f,
        pal.ventana.z + (acento.z - pal.ventana.z) * 0.22f, 1.0f);
    Widgets::comenzarEstiloPestanas();
    ImGui::PushStyleColor(ImGuiCol_TabSelected, tabActiva);
    ImGui::PushStyleColor(ImGuiCol_TabDimmedSelected, tabActiva);
    ImGui::PushStyleColor(ImGuiCol_TabSelectedOverline, ImVec4(acento.x, acento.y, acento.z, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_TabDimmedSelectedOverline, ImVec4(acento.x, acento.y, acento.z, 0.90f));
    if (ImGui::BeginTabBar("##documentos",
                           ImGuiTabBarFlags_Reorderable | ImGuiTabBarFlags_AutoSelectNewTabs |
                               ImGuiTabBarFlags_FittingPolicyScroll |
                               ImGuiTabBarFlags_DrawSelectedOverline)) {
        int cerrarSinCambios = -1;
        for (std::size_t i = 0; i < pestanas_.size(); ++i) {
            Pestana& pestana = *pestanas_[i];
            const std::string titulo =
                pestana.documento.nombre() + "###doc" +
                std::to_string(reinterpret_cast<std::uintptr_t>(&pestana));
            ImGuiTabItemFlags flags = pestana.sucio ? ImGuiTabItemFlags_UnsavedDocument : 0;
            if (enfocar_ == static_cast<int>(i)) flags |= ImGuiTabItemFlags_SetSelected;
            bool abierta = true;
            const bool seleccionada = ImGui::BeginTabItem(titulo.c_str(), &abierta, flags);
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("%s", pestana.documento.ruta().c_str());
            }
            if (seleccionada) {
                activa_ = static_cast<int>(i);
                dibujarBarraBusqueda(pestana);

                if (pestana.cambioEnDisco) {
                    const Widgets::Paleta pal = Widgets::paleta();
                    ImGui::PushStyleColor(ImGuiCol_ChildBg, pal.cabecera);
                    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, Ui::px(8.0f, 5.0f));
                    ImGui::BeginChild("##AvisoDisco",
                                      ImVec2(0.0f, ImGui::GetFrameHeight() + Ui::px(10.0f)),
                                      ImGuiChildFlags_AlwaysUseWindowPadding |
                                          ImGuiChildFlags_Borders,
                                      ImGuiWindowFlags_NoScrollbar);
                    ImGui::TextUnformatted(
                        Localizacion::formato(Texto::CambioEnDisco,
                                              pestana.documento.nombre().c_str())
                            .c_str());
                    ImGui::SameLine();
                    const std::string lblRecargar = Localizacion::etiqueta(Texto::Recargar);
                    const float anchoRecargar =
                        ImGui::CalcTextSize(lblRecargar.c_str(), nullptr, true).x +
                        ImGui::GetStyle().FramePadding.x * 2.0f + Ui::px(8.0f);
                    if (Widgets::botonPrincipal(lblRecargar.c_str(), ImVec2(anchoRecargar, 0.0f)))
                        recargar(pestana);
                    ImGui::SameLine();
                    if (ImGui::Button(Localizacion::etiqueta(Texto::Ignorar).c_str()))
                        pestana.cambioEnDisco = false;
                    ImGui::EndChild();
                    ImGui::PopStyleVar();
                    ImGui::PopStyleColor();
                }

                // Area principal de codigo con fuente monoespaciada (Noto Sans Mono)
                // dejando espacio exacto para la barra de estado inferior.
                aplicarPaletaTema(*pestana.editor);
                const float altoPie = ImGui::GetTextLineHeight() + Ui::px(12.0f);
                const float altoEditor =
                    std::max(Ui::px(80.0f), ImGui::GetContentRegionAvail().y - altoPie);
                ImGui::PushFont(FuentesEditor::monoespaciada());
                pestana.editor->Render("##texto", ImVec2(0.0f, altoEditor), true);
                ImGui::PopFont();
                Widgets::comenzarEstiloMenus();
                if (ImGui::BeginPopupContextItem("##ctxEditorCodigo")) {
                    const bool haySel = pestana.editor->HasSelection();
                    const bool editable = !pestana.editor->IsReadOnly();
                    if (Widgets::opcionMenu("Copiar", ImTextureID_Invalid, "Ctrl+C", false,
                                            haySel)) {
                        pestana.editor->Copy();
                    }
                    if (Widgets::opcionMenu("Cortar", ImTextureID_Invalid, "Ctrl+X", false,
                                            haySel && editable)) {
                        pestana.editor->Cut();
                    }
                    if (Widgets::opcionMenu("Pegar", ImTextureID_Invalid, "Ctrl+V", false,
                                            editable)) {
                        pestana.editor->Paste();
                    }
                    ImGui::Separator();
                    if (Widgets::opcionMenu("Seleccionar todo", ImTextureID_Invalid, "Ctrl+A")) {
                        pestana.editor->SelectAll();
                    }
                    ImGui::EndPopup();
                }
                Widgets::terminarEstiloMenus();
                if (pestana.editor->IsTextChanged()) {
                    pestana.sucio = pestana.documento.estaSucio(
                        textoNormalizado(*pestana.editor, pestana.documento.textoGuardado()));
                }
                dibujarBarraEstado(pestana);
                ImGui::EndTabItem();
            }
            if (!abierta) {
                if (pestana.sucio) pidiendoCerrar_ = static_cast<int>(i);
                else cerrarSinCambios = static_cast<int>(i);
            }
        }
        enfocar_ = -1;
        ImGui::EndTabBar();
        if (cerrarSinCambios >= 0) cerrar(static_cast<std::size_t>(cerrarSinCambios));
    }
    ImGui::PopStyleColor(4);
    Widgets::terminarEstiloPestanas();
    dibujarModalCerrar();
}

void EditorTextoInterface::printGUI() {
    if (!stateGUI) return;
    Widgets::comenzarEstilo();
    ImGui::SetNextWindowSize(ImVec2(Ui::px(760.0f), Ui::px(520.0f)), ImGuiCond_FirstUseEver);
    if (traerAlFrente_) {
        ImGui::SetNextWindowFocus();
        traerAlFrente_ = false;
    }
    const bool mostrar = ImGui::Begin(WindowNames::titulo(nameGUI).c_str(), &stateGUI, flagGUI);
    if (mostrar) contentGUI();
    ImGui::End();
    Widgets::terminarEstilo();
}
