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
#ifndef APARIENCIA_H
#define APARIENCIA_H

#include <cmath>

// ============================================================================
// Perfil de apariencia del editor.
//
// Es un tipo de DATOS PURO (sin ImGui/OpenGL) para que la capa de
// configuracion (EditorConfig) pueda persistirlo y la capa de presentacion
// (GUI/Tema/TemaEditor) se encargue de aplicarlo. Las funciones de
// resolucion (fondo/grilla) viven aca porque son logica de color pura y las
// necesitan tanto la escena (grilla/fondo) como la GUI, sin acoplarlas.
//
// Modo "blanco y negro": fuerza el fondo del viewport y la grilla a blanco o
// negro segun el tema (claro/oscuro). El modo normal respeta los colores
// elegidos por el usuario.
// ============================================================================

namespace AparienciaUtil {

// Radio del difuminado de la grilla (la guia de eje comparte el mismo valor):
// el circulo-horizonte que hace de limite de dibujado y desde el que se
// difumina el piso. Lo elige el usuario en Opciones, porque segun el proyecto
// y el zoom conviene un circulo corto o uno amplio.
//
// El rango acota el COSTO: la grilla genera una linea por unidad de distancia
// a la camara, asi que las lineas por frame crecen en proporcion al radio (a
// 150 son unas 300 por eje; a 600, unas 1200). Se declaran antes de la struct
// porque el perfil los usa como valor por defecto y Difuminado los usa para
// acotar.
inline constexpr float kRadioDifuminadoPorDefecto = 150.0f;
inline constexpr float kRadioDifuminadoMinimo = 20.0f;
inline constexpr float kRadioDifuminadoMaximo = 600.0f;

} // namespace AparienciaUtil

// Roles base de la interfaz que el usuario puede personalizar. El resto de la
// paleta (botones, solapas, cabeceras...) se deriva del acento y de estos
// roles, asi que cambiar un fondo arrastra a los colores que salen de el.
enum class RolTema : int {
    FondoVentana,
    FondoPanel,
    FondoPopup,
    Texto,
    TextoAtenuado,
    Borde,
    BarraMenu,
    BarraTitulo,
    Campo,
    Count
};
inline constexpr int kRolesTema = static_cast<int>(RolTema::Count);

// Colores con significado (mismo orden que TemaEditor::RolColor).
enum class RolEstado : int { Error, Aviso, Exito, Atenuado, Count };
inline constexpr int kRolesEstado = static_cast<int>(RolEstado::Count);

// Set basico de skybox procedurales del viewport (0 = degradado personalizado).
enum class SkyboxPreset : int {
    Personalizado = 0,
    DiaDespejado = 1,
    Atardecer = 2,
    NocheEstrellada = 3,
    Nublado = 4,
    Estudio = 5
};
inline constexpr int kCantidadSkyboxPresets = 6;

// Color que el usuario puede dejar "del tema" (personalizado = false) o fijar
// a mano. Mientras no este personalizado, rgba no se usa ni se guarda.
struct ColorOpcional {
    bool personalizado = false;
    float rgba[4] = {0.0f, 0.0f, 0.0f, 1.0f};

    void fijar(float r, float g, float b, float a = 1.0f) {
        personalizado = true;
        rgba[0] = r; rgba[1] = g; rgba[2] = b; rgba[3] = a;
    }
    void restablecer() { *this = ColorOpcional{}; }
};

inline bool operator==(const ColorOpcional& a, const ColorOpcional& b) {
    if (a.personalizado != b.personalizado) return false;
    if (!a.personalizado) return true;  // sin personalizar, rgba no cuenta
    for (int i = 0; i < 4; ++i)
        if (a.rgba[i] != b.rgba[i]) return false;
    return true;
}
inline bool operator!=(const ColorOpcional& a, const ColorOpcional& b) {
    return !(a == b);
}

struct Apariencia {
    // Tema base de la interfaz ImGui: false = oscuro (por defecto), true = claro.
    bool temaClaro = false;
    // Modo monocromo: desatura TODA la interfaz (paleta de ImGui y acento
    // incluidos) y fuerza el fondo del viewport y la grilla a blanco/negro
    // segun el tema (claro/oscuro).
    bool blancoYNegro = false;
    // Color de acento de la interfaz (RGB). Azul historico de Dear ImGui; el
    // usuario puede cambiarlo para que la UI no sea siempre azul. El cuarto
    // componente (alpha) se conserva por compatibilidad con la configuracion
    // guardada, pero el tema no lo usa: cada rol aporta su propia
    // transparencia (ver TemaEditor::acento).
    float acento[4] = {0.26f, 0.59f, 0.98f, 1.0f};
    // Color de la parte SUPERIOR del cielo (RGB). Default = gris oscuro historico.
    float fondoSuperior[3] = {0.10f, 0.10f, 0.10f};
    // Color de la parte INFERIOR del cielo (RGB). Default = gris oscuro historico.
    float fondoInferior[3] = {0.10f, 0.10f, 0.10f};
    // Preset procedural del skybox del viewport. Personalizado usa fondoSuperior/fondoInferior.
    SkyboxPreset skyboxPreset = SkyboxPreset::Personalizado;
    // Radio del difuminado del piso: el circulo-horizonte de la grilla y de la
    // guia de eje, en unidades de mundo. Acotado a
    // [kRadioDifuminadoMinimo, kRadioDifuminadoMaximo].
    float radioDifuminado = AparienciaUtil::kRadioDifuminadoPorDefecto;
    // Color RGBA del wireframe de los colliders (caja/esfera/malla/terreno/
    // tilemap). Default verde historico. Se dibuja en el viewport, no es color
    // de la GUI.
    float colorCollider[4] = {0.0f, 1.0f, 0.0f, 1.0f};

    // Colores personalizados de la interfaz, indexados por RolTema. Los que
    // quedan sin personalizar toman el valor del tema claro u oscuro.
    ColorOpcional roles[kRolesTema];
    // Colores de estado (error, aviso, exito, atenuado), indexados por RolEstado.
    ColorOpcional estados[kRolesEstado];
    // Resaltado de la seleccion en la vista: sin personalizar sigue al acento.
    ColorOpcional resaltado;
    // Marcadores de la vista: octaedro de las luces y frustum de las camaras.
    ColorOpcional marcadorLuz;
    ColorOpcional marcadorCamara;

    ColorOpcional& rol(RolTema r) { return roles[static_cast<int>(r)]; }
    const ColorOpcional& rol(RolTema r) const { return roles[static_cast<int>(r)]; }
    ColorOpcional& estado(RolEstado e) { return estados[static_cast<int>(e)]; }
    const ColorOpcional& estado(RolEstado e) const { return estados[static_cast<int>(e)]; }

    // Restablece el perfil a los valores de fabrica.
    void restablecer() { *this = Apariencia{}; }
};

// Igualdad exacta por campos: la usan main/GUI para aplicar el estilo solo
// cuando el perfil cambia (evita reescribir el estilo de ImGui cada frame).
inline bool operator==(const Apariencia& a, const Apariencia& b) {
    for (int i = 0; i < 4; ++i)
        if (a.acento[i] != b.acento[i]) return false;
    for (int i = 0; i < 3; ++i)
        if (a.fondoSuperior[i] != b.fondoSuperior[i]) return false;
    for (int i = 0; i < 3; ++i)
        if (a.fondoInferior[i] != b.fondoInferior[i]) return false;
    for (int i = 0; i < 4; ++i)
        if (a.colorCollider[i] != b.colorCollider[i]) return false;
    for (int i = 0; i < kRolesTema; ++i)
        if (a.roles[i] != b.roles[i]) return false;
    for (int i = 0; i < kRolesEstado; ++i)
        if (a.estados[i] != b.estados[i]) return false;
    return a.temaClaro == b.temaClaro && a.blancoYNegro == b.blancoYNegro &&
           a.skyboxPreset == b.skyboxPreset &&
           a.radioDifuminado == b.radioDifuminado &&
           a.resaltado == b.resaltado && a.marcadorLuz == b.marcadorLuz &&
           a.marcadorCamara == b.marcadorCamara;
}
inline bool operator!=(const Apariencia& a, const Apariencia& b) {
    return !(a == b);
}

namespace AparienciaUtil {

// Luminancia perceptual (Rec. 709): convierte un color a escala de grises.
inline float luminancia(float r, float g, float b) {
    return 0.2126f * r + 0.7152f * g + 0.0722f * b;
}

inline void aGris(const float in[3], float out[3]) {
    const float v = luminancia(in[0], in[1], in[2]);
    out[0] = out[1] = out[2] = v;
}

inline bool esSkyboxPresetValido(int valor) {
    return valor >= 0 && valor < kCantidadSkyboxPresets;
}

inline SkyboxPreset skyboxPresetDesdeEntero(int valor) {
    return esSkyboxPresetValido(valor) ? static_cast<SkyboxPreset>(valor)
                                       : SkyboxPreset::Personalizado;
}

inline const char* claveSkyboxPreset(SkyboxPreset p) {
    switch (p) {
    case SkyboxPreset::Personalizado: return "personalizado";
    case SkyboxPreset::DiaDespejado: return "dia_despejado";
    case SkyboxPreset::Atardecer: return "atardecer";
    case SkyboxPreset::NocheEstrellada: return "noche_estrellada";
    case SkyboxPreset::Nublado: return "nublado";
    case SkyboxPreset::Estudio: return "estudio";
    }
    return "personalizado";
}

inline SkyboxPreset skyboxPresetDesdeClave(const char* clave) {
    if (!clave) return SkyboxPreset::Personalizado;
    auto igual = [](const char* a, const char* b) {
        while (*a && *b && *a == *b) { ++a; ++b; }
        return *a == '\0' && *b == '\0';
    };
    if (igual(clave, "dia_despejado")) return SkyboxPreset::DiaDespejado;
    if (igual(clave, "atardecer")) return SkyboxPreset::Atardecer;
    if (igual(clave, "noche_estrellada")) return SkyboxPreset::NocheEstrellada;
    if (igual(clave, "nublado")) return SkyboxPreset::Nublado;
    if (igual(clave, "estudio")) return SkyboxPreset::Estudio;
    return SkyboxPreset::Personalizado;
}

// Preset efectivo del cielo: en modo B/N se fuerza a Personalizado para mantener
// el fondo monocromatico coherente con el tema claro/oscuro.
inline SkyboxPreset skyboxPresetEfectivo(const Apariencia& ap) {
    if (ap.blancoYNegro) return SkyboxPreset::Personalizado;
    return skyboxPresetDesdeEntero(static_cast<int>(ap.skyboxPreset));
}

// Color SUPERIOR efectivo para el degradado del cielo. En modo B/N ambas
// partes se fuerzan al mismo valor (blanco tema claro / negro tema oscuro).
inline void fondoEfectivoSuperior(const Apariencia& ap, float out[3]) {
    if (ap.blancoYNegro) {
        const float v = ap.temaClaro ? 1.0f : 0.0f;
        out[0] = out[1] = out[2] = v;
        return;
    }
    switch (skyboxPresetEfectivo(ap)) {
    case SkyboxPreset::DiaDespejado:
        out[0] = 0.13f; out[1] = 0.38f; out[2] = 0.78f; return;
    case SkyboxPreset::Atardecer:
        out[0] = 0.12f; out[1] = 0.15f; out[2] = 0.34f; return;
    case SkyboxPreset::NocheEstrellada:
        out[0] = 0.015f; out[1] = 0.025f; out[2] = 0.065f; return;
    case SkyboxPreset::Nublado:
        out[0] = 0.42f; out[1] = 0.48f; out[2] = 0.56f; return;
    case SkyboxPreset::Estudio:
        out[0] = 0.26f; out[1] = 0.28f; out[2] = 0.32f; return;
    case SkyboxPreset::Personalizado:
        break;
    }
    out[0] = ap.fondoSuperior[0];
    out[1] = ap.fondoSuperior[1];
    out[2] = ap.fondoSuperior[2];
}

// Color INFERIOR efectivo para el degradado del cielo. En modo B/N ambas
// partes se fuerzan al mismo valor (blanco tema claro / negro tema oscuro).
inline void fondoEfectivoInferior(const Apariencia& ap, float out[3]) {
    if (ap.blancoYNegro) {
        const float v = ap.temaClaro ? 1.0f : 0.0f;
        out[0] = out[1] = out[2] = v;
        return;
    }
    switch (skyboxPresetEfectivo(ap)) {
    case SkyboxPreset::DiaDespejado:
        out[0] = 0.30f; out[1] = 0.33f; out[2] = 0.35f; return;
    case SkyboxPreset::Atardecer:
        out[0] = 0.18f; out[1] = 0.12f; out[2] = 0.14f; return;
    case SkyboxPreset::NocheEstrellada:
        out[0] = 0.02f; out[1] = 0.025f; out[2] = 0.035f; return;
    case SkyboxPreset::Nublado:
        out[0] = 0.28f; out[1] = 0.30f; out[2] = 0.32f; return;
    case SkyboxPreset::Estudio:
        out[0] = 0.11f; out[1] = 0.12f; out[2] = 0.14f; return;
    case SkyboxPreset::Personalizado:
        break;
    }
    out[0] = ap.fondoInferior[0];
    out[1] = ap.fondoInferior[1];
    out[2] = ap.fondoInferior[2];
}

// Color de fondo efectivo del viewport 3D (compatibilidad: usado por
// glClearColor en codigo legacy). En modo B/N se fuerza a blanco/negro;
// en modo normal devuelve el promedio de superior/inferior efectivos.
inline void fondoEfectivo(const Apariencia& ap, float out[3]) {
    float sup[3], inf[3];
    fondoEfectivoSuperior(ap, sup);
    fondoEfectivoInferior(ap, inf);
    out[0] = (sup[0] + inf[0]) * 0.5f;
    out[1] = (sup[1] + inf[1]) * 0.5f;
    out[2] = (sup[2] + inf[2]) * 0.5f;
}

// Color efectivo del wireframe de los colliders. En modo B/N se fuerza al
// opuesto al fondo (blanco en tema oscuro, negro en tema claro) conservando el
// alpha elegido, para que el wireframe nunca se pierda contra el fondo.
inline void colorColliderEfectivo(const Apariencia& ap,
                                  bool colorPersonalizado,
                                  const float colorPropio[4],
                                  float out[4]) {
    const float* fuente =
        (colorPersonalizado && colorPropio) ? colorPropio : ap.colorCollider;
    if (ap.blancoYNegro) {
        const float v = ap.temaClaro ? 0.0f : 1.0f;
        out[0] = out[1] = out[2] = v;
        out[3] = fuente[3];
        return;
    }
    for (int i = 0; i < 4; ++i) out[i] = fuente[i];
}

inline void colorColliderEfectivo(const Apariencia& ap, float out[4]) {
    colorColliderEfectivo(ap, false, nullptr, out);
}

// Color de la grilla segun el perfil: en modo B/N se ignora el color del
// componente Grid y se usa el opuesto al fondo para que siempre se vea.
inline void grillaEfectiva(const Apariencia& ap, const float componente[3],
                           float out[3]) {
    if (ap.blancoYNegro) {
        const float v = ap.temaClaro ? 0.0f : 1.0f;
        out[0] = out[1] = out[2] = v;
        return;
    }
    out[0] = componente[0];
    out[1] = componente[1];
    out[2] = componente[2];
}

// Contraste minimo de luminancia (Rec. 709) entre un eje y la grilla.
inline constexpr float kContrasteEjeMin = 0.35f;

// Ajusta el color de un eje para que contraste con el color de la grilla: si la
// diferencia de luminancia es menor al umbral, se escala el color manteniendo
// su tono pero empujando su brillo en la direccion que ya llevaba (mas claro si
// era mas claro, mas oscuro si era mas oscuro) hasta distanciarse de la
// grilla. Los tres ejes (X rojo, Y verde, Z azul) quedan como estan sobre una
// grilla blanca o negra, que es el caso de partida; el ajuste solo entra
// cuando el usuario pone una grilla de un color parecido al del eje. Como el
// ajuste es una escala acotada a 1.0 por canal, con un eje ya saturado puede no
// alcanzar el minimo: se aleja todo lo que el rango permite.
inline void ejeContraste(const float base[3], const float grilla[3],
                         float out[3]) {
    const float lGrilla = luminancia(grilla[0], grilla[1], grilla[2]);
    const float lBase = luminancia(base[0], base[1], base[2]);

    out[0] = base[0];
    out[1] = base[1];
    out[2] = base[2];
    if (std::fabs(lGrilla - lBase) >= kContrasteEjeMin) return;

    // Direccion: distanciarse de la luminancia de la grilla (si el eje iguala
    // a la grilla, se aleja hacia el lado opuesto al brillo de esta).
    float objetivo;
    if (lBase < lGrilla - 1e-4f)
        objetivo = lGrilla - kContrasteEjeMin; // eje mas oscuro que la grilla
    else if (lBase > lGrilla + 1e-4f)
        objetivo = lGrilla + kContrasteEjeMin; // eje mas claro que la grilla
    else
        objetivo = (lGrilla >= 0.5f) ? lGrilla - kContrasteEjeMin
                                     : lGrilla + kContrasteEjeMin;

    if (lBase <= 1e-6f) return; // base negra: no se puede aclarar por escala
    const float k = objetivo / lBase;
    if (k <= 0.f) return; // objetivo negativo: ya se quedo sin brillo
    const float kRecorte = (k > 3.f) ? 3.f : k;
    for (int i = 0; i < 3; ++i) {
        float c = base[i] * kRecorte;
        out[i] = (c > 1.f) ? 1.f : c;
    }
}

// Nombre estable de cada rol en la configuracion guardada (JSON).
inline const char* claveRolTema(RolTema r) {
    switch (r) {
    case RolTema::FondoVentana: return "fondoVentana";
    case RolTema::FondoPanel: return "fondoPanel";
    case RolTema::FondoPopup: return "fondoPopup";
    case RolTema::Texto: return "texto";
    case RolTema::TextoAtenuado: return "textoAtenuado";
    case RolTema::Borde: return "borde";
    case RolTema::BarraMenu: return "barraMenu";
    case RolTema::BarraTitulo: return "barraTitulo";
    case RolTema::Campo: return "campo";
    case RolTema::Count: break;
    }
    return "";
}

inline const char* claveRolEstado(RolEstado e) {
    switch (e) {
    case RolEstado::Error: return "error";
    case RolEstado::Aviso: return "aviso";
    case RolEstado::Exito: return "exito";
    case RolEstado::Atenuado: return "atenuado";
    case RolEstado::Count: break;
    }
    return "";
}

// Luminancia relativa WCAG 2 (canales sRGB linealizados).
inline float luminanciaRelativa(const float c[3]) {
    float lin[3];
    for (int i = 0; i < 3; ++i) {
        const float v = c[i] < 0.0f ? 0.0f : (c[i] > 1.0f ? 1.0f : c[i]);
        lin[i] = v <= 0.04045f ? v / 12.92f
                               : std::pow((v + 0.055f) / 1.055f, 2.4f);
    }
    return 0.2126f * lin[0] + 0.7152f * lin[1] + 0.0722f * lin[2];
}

// Relacion de contraste WCAG entre dos colores: de 1 (iguales) a 21
// (negro contra blanco). La vista Opciones avisa por debajo de 4.5 para el
// texto, que es el minimo recomendado para texto normal.
inline float contraste(const float a[3], const float b[3]) {
    const float la = luminanciaRelativa(a);
    const float lb = luminanciaRelativa(b);
    const float claro = la > lb ? la : lb;
    const float oscuro = la > lb ? lb : la;
    return (claro + 0.05f) / (oscuro + 0.05f);
}
inline constexpr float kContrasteTextoMin = 4.5f;

// Color del resaltado de la seleccion: el personalizado si lo hay; si no, el
// acento. En modo B/N, el opuesto al fondo para que se vea siempre.
inline void resaltadoEfectivo(const Apariencia& ap, float out[3]) {
    if (ap.blancoYNegro) {
        const float v = ap.temaClaro ? 0.0f : 1.0f;
        out[0] = out[1] = out[2] = v;
        return;
    }
    const float* c = ap.resaltado.personalizado ? ap.resaltado.rgba : ap.acento;
    out[0] = c[0];
    out[1] = c[1];
    out[2] = c[2];
}

// Colores de los marcadores de la vista (luces amarillas y camaras cian de
// fabrica). En modo B/N se pasan a gris como el resto de la interfaz.
inline constexpr float kMarcadorLuzPorDefecto[3] = {1.0f, 0.85f, 0.1f};
inline constexpr float kMarcadorCamaraPorDefecto[3] = {0.3f, 0.8f, 0.9f};

inline void marcadorEfectivo(const Apariencia& ap, const ColorOpcional& c,
                             const float porDefecto[3], float out[3]) {
    const float* base = c.personalizado ? c.rgba : porDefecto;
    out[0] = base[0];
    out[1] = base[1];
    out[2] = base[2];
    if (ap.blancoYNegro) {
        const float v = luminancia(out[0], out[1], out[2]);
        out[0] = out[1] = out[2] = v;
    }
}

} // namespace AparienciaUtil

#endif
