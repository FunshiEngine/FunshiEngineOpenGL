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
#ifndef ATAJOSTECLADOEDITOR_H
#define ATAJOSTECLADOEDITOR_H

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

// Atajos y teclas configurables del editor (persistidos en Configuracion.json).
// Header puro sin dependencia de GLFW ni ImGui: usa los codigos numericos
// estandar de GLFW para que las pruebas headless y la persistencia no necesiten
// enlazar bibliotecas graficas.
enum class AccionEditor : std::uint8_t {
    CamaraAdelante = 0,
    CamaraAtras,
    CamaraIzquierda,
    CamaraDerecha,
    CamaraSubir,
    CamaraBajar,
    AlternarCursorLibre,
    GuardarProyecto,
    Deshacer,
    Rehacer,
    EliminarSeleccion,
    SeleccionarAnterior,
    SeleccionarTodo,
    SeleccionMultipleAlternar,
    AlternarInterfazEditor,
    VolverMenuODetener,
    SimulacionIniciar,
    SimulacionPausar,
    SimulacionDetener,
    GizmoTrasladar,
    GizmoRotar,
    GizmoEscalar,
    GizmoEspacioLocalGlobal,
    GuiaEjeX,
    GuiaEjeY,
    GuiaEjeZ,
    Total
};

inline constexpr std::size_t kTotalAccionesEditor =
    static_cast<std::size_t>(AccionEditor::Total);

enum class CategoriaAtajoEditor : std::uint8_t {
    Navegacion = 0,
    Edicion,
    Interfaz,
    Simulacion,
    Gizmo
};

struct CombinacionTecla {
    std::string tecla;  // Nombre canonico GLFW sin prefijo ("W", "SPACE", "F5", "D1"...)
    bool ctrl = false;
    bool shift = false;
    bool alt = false;

    bool tieneModificadores() const noexcept { return ctrl || shift || alt; }
    bool vacia() const noexcept { return tecla.empty() && !ctrl && !shift && !alt; }

    bool operator==(const CombinacionTecla& o) const noexcept {
        return tecla == o.tecla && ctrl == o.ctrl && shift == o.shift && alt == o.alt;
    }
    bool operator!=(const CombinacionTecla& o) const noexcept { return !(*this == o); }

    std::string formatear() const {
        if (vacia()) return "Sin asignar";
        std::string out;
        if (ctrl) out += "Ctrl+";
        if (shift) out += "Shift+";
        if (alt) out += "Alt+";
        if (tecla.empty()) {
            if (!out.empty() && out.back() == '+') out.pop_back();
            return out;
        }
        if (tecla.size() == 2 && tecla[0] == 'D' && std::isdigit(static_cast<unsigned char>(tecla[1]))) {
            out.push_back(tecla[1]);
        } else {
            out += tecla;
        }
        return out;
    }
};

struct MetadatoAccionEditor {
    AccionEditor accion;
    const char* claveJson;
    const char* etiqueta;
    CategoriaAtajoEditor categoria;
    const char* teclaDefecto;
    bool ctrlDefecto;
    bool shiftDefecto;
    bool altDefecto;
    bool movimientoContinuo;
    bool soloModificadores = false;
};

class MapaAtajosEditor {
public:
    MapaAtajosEditor() { restablecer(); }

    static inline const std::array<std::pair<const char*, int>, 85>& tablaTeclas() {
        static const std::array<std::pair<const char*, int>, 85> kTabla = {{
            {"A", 65}, {"B", 66}, {"C", 67}, {"D", 68}, {"E", 69}, {"F", 70},
            {"G", 71}, {"H", 72}, {"I", 73}, {"J", 74}, {"K", 75}, {"L", 76},
            {"M", 77}, {"N", 78}, {"O", 79}, {"P", 80}, {"Q", 81}, {"R", 82},
            {"S", 83}, {"T", 84}, {"U", 85}, {"V", 86}, {"W", 87}, {"X", 88},
            {"Y", 89}, {"Z", 90},
            {"D0", 48}, {"D1", 49}, {"D2", 50}, {"D3", 51}, {"D4", 52},
            {"D5", 53}, {"D6", 54}, {"D7", 55}, {"D8", 56}, {"D9", 57},
            {"SPACE", 32}, {"APOSTROPHE", 39}, {"COMMA", 44}, {"MINUS", 45},
            {"PERIOD", 46}, {"SLASH", 47}, {"SEMICOLON", 59}, {"EQUAL", 61},
            {"LEFT_BRACKET", 91}, {"BACKSLASH", 92}, {"RIGHT_BRACKET", 93},
            {"GRAVE_ACCENT", 96},
            {"ESCAPE", 256}, {"ENTER", 257}, {"TAB", 258}, {"BACKSPACE", 259},
            {"INSERT", 260}, {"DELETE", 261},
            {"RIGHT", 262}, {"LEFT", 263}, {"DOWN", 264}, {"UP", 265},
            {"PAGE_UP", 266}, {"PAGE_DOWN", 267}, {"HOME", 268}, {"END", 269},
            {"F1", 290}, {"F2", 291}, {"F3", 292}, {"F4", 293},
            {"F5", 294}, {"F6", 295}, {"F7", 296}, {"F8", 297},
            {"F9", 298}, {"F10", 299}, {"F11", 300}, {"F12", 301},
            {"KP_0", 320}, {"KP_1", 321}, {"KP_2", 322}, {"KP_3", 323},
            {"KP_4", 324}, {"KP_5", 325}, {"KP_6", 326}, {"KP_7", 327},
            {"KP_8", 328}, {"KP_9", 329},
            {"LEFT_SHIFT", 340}
        }};
        return kTabla;
    }

    static inline std::string normalizarNombre(const std::string& raw) {
        std::string s = raw;
        std::transform(s.begin(), s.end(), s.begin(),
                       [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
        if (s.size() == 1 && std::isdigit(static_cast<unsigned char>(s[0]))) {
            return std::string("D") + s;
        }
        return s;
    }

    static inline int codigoDeNombre(const std::string& nombre) {
        if (nombre.empty()) return -1;
        const std::string norm = normalizarNombre(nombre);
        if (norm == "RIGHT_SHIFT") return 344;
        if (norm == "LEFT_CONTROL") return 341;
        if (norm == "RIGHT_CONTROL") return 345;
        if (norm == "LEFT_ALT") return 342;
        if (norm == "RIGHT_ALT") return 346;
        for (const auto& par : tablaTeclas()) {
            if (norm == par.first) return par.second;
        }
        return -1;
    }

    static inline std::string nombreDeCodigo(int codigo) {
        if (codigo == 344) return "RIGHT_SHIFT";
        if (codigo == 341) return "LEFT_CONTROL";
        if (codigo == 345) return "RIGHT_CONTROL";
        if (codigo == 342) return "LEFT_ALT";
        if (codigo == 346) return "RIGHT_ALT";
        for (const auto& par : tablaTeclas()) {
            if (par.second == codigo) return par.first;
        }
        return {};
    }

    static inline bool esModificadorPuro(int codigo) noexcept {
        return codigo == 340 || codigo == 341 || codigo == 342 || codigo == 343 ||
               codigo == 344 || codigo == 345 || codigo == 346 || codigo == 347;
    }

    static inline const char* nombreCategoria(CategoriaAtajoEditor cat) noexcept {
        switch (cat) {
            case CategoriaAtajoEditor::Navegacion: return "Navegacion";
            case CategoriaAtajoEditor::Edicion: return "Edicion";
            case CategoriaAtajoEditor::Interfaz: return "Interfaz";
            case CategoriaAtajoEditor::Simulacion: return "Simulacion";
            case CategoriaAtajoEditor::Gizmo: return "Gizmo y guias";
        }
        return "General";
    }

    static inline const std::array<MetadatoAccionEditor, kTotalAccionesEditor>& metadatos() {
        static const std::array<MetadatoAccionEditor, kTotalAccionesEditor> kMeta = {{
            {AccionEditor::CamaraAdelante, "camaraAdelante", "Camara: adelante", CategoriaAtajoEditor::Navegacion, "W", false, false, false, true},
            {AccionEditor::CamaraAtras, "camaraAtras", "Camara: atras", CategoriaAtajoEditor::Navegacion, "S", false, false, false, true},
            {AccionEditor::CamaraIzquierda, "camaraIzquierda", "Camara: izquierda", CategoriaAtajoEditor::Navegacion, "A", false, false, false, true},
            {AccionEditor::CamaraDerecha, "camaraDerecha", "Camara: derecha", CategoriaAtajoEditor::Navegacion, "D", false, false, false, true},
            {AccionEditor::CamaraSubir, "camaraSubir", "Camara: subir", CategoriaAtajoEditor::Navegacion, "SPACE", false, false, false, true},
            {AccionEditor::CamaraBajar, "camaraBajar", "Camara: bajar", CategoriaAtajoEditor::Navegacion, "LEFT_SHIFT", false, false, false, true},
            {AccionEditor::AlternarCursorLibre, "alternarCursorLibre", "Capturar/liberar cursor (vista libre)", CategoriaAtajoEditor::Navegacion, "C", false, false, false, false},

            {AccionEditor::GuardarProyecto, "guardarProyecto", "Guardar proyecto", CategoriaAtajoEditor::Edicion, "S", true, false, false, false},
            {AccionEditor::Deshacer, "deshacer", "Deshacer", CategoriaAtajoEditor::Edicion, "Z", true, false, false, false},
            {AccionEditor::Rehacer, "rehacer", "Rehacer", CategoriaAtajoEditor::Edicion, "Y", true, false, false, false},
            {AccionEditor::EliminarSeleccion, "eliminarSeleccion", "Eliminar objeto/tiles", CategoriaAtajoEditor::Edicion, "D", true, false, false, false, false},
            {AccionEditor::SeleccionarAnterior, "seleccionarAnterior", "Seleccionar objeto anterior", CategoriaAtajoEditor::Edicion, "UP", false, false, true, false, false},
            {AccionEditor::SeleccionarTodo, "seleccionarTodo", "Seleccionar todos los objetos", CategoriaAtajoEditor::Edicion, "A", true, false, false, false, false},
            {AccionEditor::SeleccionMultipleAlternar, "seleccionMultipleAlternar", "Seleccion multiple: agregar/quitar (clic)", CategoriaAtajoEditor::Edicion, "", true, true, false, false, true},

            {AccionEditor::AlternarInterfazEditor, "alternarInterfazEditor", "Mostrar/ocultar paneles del editor", CategoriaAtajoEditor::Interfaz, "E", false, false, false, false},
            {AccionEditor::VolverMenuODetener, "volverMenuODetener", "Menu principal (desde edicion)", CategoriaAtajoEditor::Interfaz, "ESCAPE", false, false, false, false},

            {AccionEditor::SimulacionIniciar, "simulacionIniciar", "Iniciar depuracion (Play)", CategoriaAtajoEditor::Simulacion, "F5", false, false, false, false},
            {AccionEditor::SimulacionPausar, "simulacionPausar", "Pausar simulacion", CategoriaAtajoEditor::Simulacion, "F6", false, false, false, false},
            {AccionEditor::SimulacionDetener, "simulacionDetener", "Detener simulacion", CategoriaAtajoEditor::Simulacion, "F7", false, false, false, false},

            {AccionEditor::GizmoTrasladar, "gizmoTrasladar", "Gizmo: trasladar", CategoriaAtajoEditor::Gizmo, "T", false, false, false, false},
            {AccionEditor::GizmoRotar, "gizmoRotar", "Gizmo: rotar", CategoriaAtajoEditor::Gizmo, "R", false, false, false, false},
            {AccionEditor::GizmoEscalar, "gizmoEscalar", "Gizmo: escalar", CategoriaAtajoEditor::Gizmo, "U", false, false, false, false},
            {AccionEditor::GizmoEspacioLocalGlobal, "gizmoEspacioLocalGlobal", "Gizmo: alternar Local/Global", CategoriaAtajoEditor::Gizmo, "G", false, false, false, false},
            {AccionEditor::GuiaEjeX, "guiaEjeX", "Guia de eje X", CategoriaAtajoEditor::Gizmo, "X", false, false, false, false},
            {AccionEditor::GuiaEjeY, "guiaEjeY", "Guia de eje Y", CategoriaAtajoEditor::Gizmo, "Y", false, false, false, false},
            {AccionEditor::GuiaEjeZ, "guiaEjeZ", "Guia de eje Z", CategoriaAtajoEditor::Gizmo, "Z", false, false, false, false},
        }};
        return kMeta;
    }

    static inline const MetadatoAccionEditor& metadato(AccionEditor accion) noexcept {
        return metadatos()[static_cast<std::size_t>(accion)];
    }

    static inline bool accionPorClaveJson(const std::string& clave, AccionEditor& out) noexcept {
        for (const auto& m : metadatos()) {
            if (clave == m.claveJson) {
                out = m.accion;
                return true;
            }
        }
        return false;
    }

    static inline MapaAtajosEditor porDefecto3D() {
        MapaAtajosEditor m;
        m.restablecer(false);
        return m;
    }

    // Por defecto para proyectos 2D: intercambia SPACE/LEFT_SHIFT con W/S
    // para que W/S muevan la camara arriba y abajo en el plano 2D.
    static inline MapaAtajosEditor porDefecto2D() {
        MapaAtajosEditor m;
        m.restablecer(true);
        return m;
    }

    void restablecer(bool modo2D = false) {
        for (const auto& m : metadatos()) {
            restablecerAccion(m.accion, modo2D);
        }
    }

    void restablecerAccion(AccionEditor accion, bool modo2D = false) {
        const auto& m = metadato(accion);
        CombinacionTecla c;
        c.tecla = m.teclaDefecto;
        c.ctrl = m.ctrlDefecto;
        c.shift = m.shiftDefecto;
        c.alt = m.altDefecto;
        if (modo2D) {
            if (accion == AccionEditor::CamaraAdelante) c.tecla = "SPACE";
            else if (accion == AccionEditor::CamaraAtras) c.tecla = "LEFT_SHIFT";
            else if (accion == AccionEditor::CamaraSubir) c.tecla = "W";
            else if (accion == AccionEditor::CamaraBajar) c.tecla = "S";
        }
        combinaciones_[static_cast<std::size_t>(accion)] = std::move(c);
    }

    const CombinacionTecla& obtener(AccionEditor accion) const noexcept {
        return combinaciones_[static_cast<std::size_t>(accion)];
    }

    void establecer(AccionEditor accion, CombinacionTecla combinacion) {
        const auto& meta = metadato(accion);
        if (meta.soloModificadores) {
            combinacion.tecla.clear();
            combinaciones_[static_cast<std::size_t>(accion)] = std::move(combinacion);
            return;
        }
        combinacion.tecla = normalizarNombre(combinacion.tecla);
        if (combinacion.tecla.empty()) {
            combinacion.ctrl = false;
            combinacion.shift = false;
            combinacion.alt = false;
        } else if (codigoDeNombre(combinacion.tecla) < 0) {
            return;
        }
        if (meta.movimientoContinuo) {
            combinacion.ctrl = false;
            combinacion.shift = false;
            combinacion.alt = false;
        }
        combinaciones_[static_cast<std::size_t>(accion)] = std::move(combinacion);
    }

    // Coincidencia exacta de tecla + modificadores GLFW (0x1=SHIFT, 0x2=CTRL, 0x4=ALT).
    bool coincide(AccionEditor accion, int codigoGlfw, int modsGlfw) const noexcept {
        const CombinacionTecla& c = obtener(accion);
        if (c.tecla.empty()) return false;
        if (codigoDeNombre(c.tecla) != codigoGlfw) return false;
        const bool shift = (modsGlfw & 0x0001) != 0;
        const bool ctrl = (modsGlfw & 0x0002) != 0;
        const bool alt = (modsGlfw & 0x0004) != 0;
        return ctrl == c.ctrl && shift == c.shift && alt == c.alt;
    }

    // Coincidencia exacta para acciones de solo modificadores (ej. Ctrl+Shift + clic).
    bool coincideModificadores(AccionEditor accion, bool ctrl, bool shift,
                               bool alt) const noexcept {
        const CombinacionTecla& c = obtener(accion);
        if (c.vacia() || !c.tecla.empty()) return false;
        return ctrl == c.ctrl && shift == c.shift && alt == c.alt;
    }

    bool coincideModificadoresGlfw(AccionEditor accion, int modsGlfw) const noexcept {
        return coincideModificadores(accion, (modsGlfw & 0x0002) != 0,
                                     (modsGlfw & 0x0001) != 0,
                                     (modsGlfw & 0x0004) != 0);
    }

    // Coincidencia solo de tecla fisica (para movimiento continuo y soltar teclas).
    bool coincideTecla(AccionEditor accion, int codigoGlfw) const noexcept {
        const CombinacionTecla& c = obtener(accion);
        if (c.tecla.empty()) return false;
        return codigoDeNombre(c.tecla) == codigoGlfw;
    }

    std::vector<AccionEditor> conflictosPara(AccionEditor accion) const {
        std::vector<AccionEditor> out;
        const CombinacionTecla& propia = obtener(accion);
        if (propia.vacia()) return out;
        for (std::size_t i = 0; i < kTotalAccionesEditor; ++i) {
            const auto otra = static_cast<AccionEditor>(i);
            if (otra == accion) continue;
            if (combinaciones_[i] == propia) out.push_back(otra);
        }
        return out;
    }

    bool operator==(const MapaAtajosEditor& o) const noexcept {
        return combinaciones_ == o.combinaciones_;
    }
    bool operator!=(const MapaAtajosEditor& o) const noexcept { return !(*this == o); }

private:
    std::array<CombinacionTecla, kTotalAccionesEditor> combinaciones_{};
};

// Gestor de perfiles configurables de atajos del editor:
// - Dos perfiles globales editables: Global (3D) y Global (2D, con W/S <-> SPACE/SHIFT).
// - Perfiles personalizados nombrados (pueden crearse para uno o varios proyectos).
// - Asociacion opcional por proyecto: si un proyecto no tiene asignacion explicita,
//   hereda automaticamente Global (2D) si es 2D o Global (3D) si es 3D.
struct GestorPerfilesAtajosEditor {
    static constexpr const char* kPerfilAuto = "";
    static constexpr const char* kPerfilGlobal3D = "__global_3d__";
    static constexpr const char* kPerfilGlobal2D = "__global_2d__";

    MapaAtajosEditor global3D = MapaAtajosEditor::porDefecto3D();
    MapaAtajosEditor global2D = MapaAtajosEditor::porDefecto2D();
    std::map<std::string, MapaAtajosEditor> perfilesPersonalizados;
    std::map<std::string, std::string> asignacionPorProyecto;

    static inline bool esReservado(const std::string& id) noexcept {
        return id.empty() || id == kPerfilGlobal3D || id == kPerfilGlobal2D ||
               id == "__auto__";
    }

    void restablecer() {
        global3D = MapaAtajosEditor::porDefecto3D();
        global2D = MapaAtajosEditor::porDefecto2D();
        perfilesPersonalizados.clear();
        asignacionPorProyecto.clear();
    }

    const MapaAtajosEditor& resolverParaProyecto(const std::string& nombreProyecto,
                                                 bool esProyecto2D) const noexcept {
        if (!nombreProyecto.empty()) {
            const auto it = asignacionPorProyecto.find(nombreProyecto);
            if (it != asignacionPorProyecto.end() && !it->second.empty() &&
                it->second != "__auto__") {
                if (it->second == kPerfilGlobal3D) return global3D;
                if (it->second == kPerfilGlobal2D) return global2D;
                const auto pIt = perfilesPersonalizados.find(it->second);
                if (pIt != perfilesPersonalizados.end()) return pIt->second;
            }
        }
        return esProyecto2D ? global2D : global3D;
    }

    std::string perfilAsignadoA(const std::string& nombreProyecto) const {
        if (nombreProyecto.empty()) return {};
        const auto it = asignacionPorProyecto.find(nombreProyecto);
        if (it == asignacionPorProyecto.end() || it->second == "__auto__") return {};
        if (it->second != kPerfilGlobal3D && it->second != kPerfilGlobal2D &&
            perfilesPersonalizados.find(it->second) == perfilesPersonalizados.end()) {
            return {};
        }
        return it->second;
    }

    void asignarPerfilAProyecto(const std::string& nombreProyecto,
                                const std::string& perfilId) {
        if (nombreProyecto.empty()) return;
        if (perfilId.empty() || perfilId == "__auto__") {
            asignacionPorProyecto.erase(nombreProyecto);
            return;
        }
        if (perfilId == kPerfilGlobal3D || perfilId == kPerfilGlobal2D ||
            perfilesPersonalizados.find(perfilId) != perfilesPersonalizados.end()) {
            asignacionPorProyecto[nombreProyecto] = perfilId;
        }
    }

    bool crearPerfil(const std::string& nombre, const MapaAtajosEditor& base) {
        if (esReservado(nombre)) return false;
        if (perfilesPersonalizados.find(nombre) != perfilesPersonalizados.end()) return false;
        perfilesPersonalizados[nombre] = base;
        return true;
    }

    std::string crearOAsignarPerfilParaProyecto(const std::string& nombreProyecto,
                                                bool esProyecto2D) {
        if (nombreProyecto.empty()) return {};
        const std::string nombrePerfil = "Proyecto: " + nombreProyecto;
        if (perfilesPersonalizados.find(nombrePerfil) == perfilesPersonalizados.end()) {
            perfilesPersonalizados[nombrePerfil] =
                resolverParaProyecto(nombreProyecto, esProyecto2D);
        }
        asignacionPorProyecto[nombreProyecto] = nombrePerfil;
        return nombrePerfil;
    }

    bool eliminarPerfil(const std::string& nombre) {
        if (esReservado(nombre)) return false;
        const auto it = perfilesPersonalizados.find(nombre);
        if (it == perfilesPersonalizados.end()) return false;
        perfilesPersonalizados.erase(it);
        for (auto aIt = asignacionPorProyecto.begin(); aIt != asignacionPorProyecto.end();) {
            if (aIt->second == nombre) aIt = asignacionPorProyecto.erase(aIt);
            else ++aIt;
        }
        return true;
    }

    MapaAtajosEditor* obtenerMutable(const std::string& perfilId) noexcept {
        if (perfilId == kPerfilGlobal3D) return &global3D;
        if (perfilId == kPerfilGlobal2D) return &global2D;
        const auto it = perfilesPersonalizados.find(perfilId);
        return (it != perfilesPersonalizados.end()) ? &it->second : nullptr;
    }

    const MapaAtajosEditor& obtener(const std::string& perfilId,
                                    bool fallback2D = false) const noexcept {
        if (perfilId == kPerfilGlobal3D) return global3D;
        if (perfilId == kPerfilGlobal2D) return global2D;
        const auto it = perfilesPersonalizados.find(perfilId);
        if (it != perfilesPersonalizados.end()) return it->second;
        return fallback2D ? global2D : global3D;
    }

    void renombrarProyecto(const std::string& anterior, const std::string& nuevo) {
        if (anterior.empty() || nuevo.empty() || anterior == nuevo) return;
        const auto it = asignacionPorProyecto.find(anterior);
        if (it == asignacionPorProyecto.end()) return;
        std::string perfil = it->second;
        asignacionPorProyecto.erase(it);
        const std::string nombreAutoViejo = "Proyecto: " + anterior;
        const std::string nombreAutoNuevo = "Proyecto: " + nuevo;
        if (perfil == nombreAutoViejo &&
            perfilesPersonalizados.find(nombreAutoNuevo) == perfilesPersonalizados.end()) {
            auto pIt = perfilesPersonalizados.find(nombreAutoViejo);
            if (pIt != perfilesPersonalizados.end()) {
                perfilesPersonalizados[nombreAutoNuevo] = std::move(pIt->second);
                perfilesPersonalizados.erase(pIt);
                perfil = nombreAutoNuevo;
            }
        }
        asignacionPorProyecto[nuevo] = std::move(perfil);
    }

    void eliminarProyecto(const std::string& nombre) {
        if (nombre.empty()) return;
        asignacionPorProyecto.erase(nombre);
    }

    bool operator==(const GestorPerfilesAtajosEditor& o) const noexcept {
        return global3D == o.global3D &&
               global2D == o.global2D &&
               perfilesPersonalizados == o.perfilesPersonalizados &&
               asignacionPorProyecto == o.asignacionPorProyecto;
    }
    bool operator!=(const GestorPerfilesAtajosEditor& o) const noexcept {
        return !(*this == o);
    }
};

#endif // ATAJOSTECLADOEDITOR_H
