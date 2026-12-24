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
// Pruebas headless de los controles del editor (GUI/Widgets) y de la logica
// de sus paneles (busqueda, iconos, migas y consola). Los controles solo
// necesitan el contexto de ImGui, sin backends: se dibujan cuadros enteros y
// se mira la geometria y el estado que dejan.

#include <imgui.h>
#include <imgui_internal.h>

#include <cmath>
#include <initializer_list>
#include <iostream>
#include <string>
#include <vector>

#include "../FunshiEngineGL/src/GUI/Estado/LineasConsola.h"
#include "../FunshiEngineGL/src/GUI/FileManagerGUI/MigasRuta.h"
#include "../FunshiEngineGL/src/GUI/SceneGUI/IconoObjeto.h"
#include "../FunshiEngineGL/src/GUI/Widgets/Busqueda.h"
#include "../FunshiEngineGL/src/GUI/Widgets/Widgets.h"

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

bool cerca(float a, float b, float tol = 0.51f) { return std::fabs(a - b) <= tol; }

void crearContexto() {
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    // Mismo contrato que el backend del motor: el atlas lo arma ImGui.
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    io.DisplaySize = ImVec2(1280.0f, 720.0f);
    io.DeltaTime = 1.0f / 60.0f;
    io.IniFilename = nullptr;
}

// Corre un cuadro con una ventana fija de 400 px y el cuerpo dado.
template <typename F>
void cuadro(F&& cuerpo) {
    ImGui::NewFrame();
    ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f));
    ImGui::SetNextWindowSize(ImVec2(400.0f, 600.0f));
    ImGui::Begin("Inspector de prueba", nullptr, ImGuiWindowFlags_NoSavedSettings);
    cuerpo();
    ImGui::End();
    ImGui::Render();
}

void laCajaDevuelveLaCabeceraComoUltimoItem() {
    crearContexto();
    bool ok = false;
    cuadro([&] {
        ImGui::PushID("caja");
        const ImGuiID cabecera = ImGui::GetID("##cabecera");
        ImGui::PopID();
        const Widgets::ResultadoCaja r = Widgets::comenzarCaja("Transformacion", "caja");
        ok = ImGui::GetItemID() == cabecera;
        if (r.abierta) ImGui::TextUnformatted("contenido");
        Widgets::terminarCaja();
    });
    CHECK(ok, "despues de comenzarCaja el ultimo item es la cabecera (menu contextual y arrastre)");
    ImGui::DestroyContext();
}

void laCajaRespetaElEstadoInicialYForzado() {
    crearContexto();
    bool abiertaPorDefecto = false, cerradaPorDefecto = true, forzada = false;
    cuadro([&] {
        abiertaPorDefecto = Widgets::comenzarCaja("A", "a").abierta;
        Widgets::terminarCaja();
        Widgets::OpcionesCaja cerrada;
        cerrada.abiertaPorDefecto = false;
        cerradaPorDefecto = Widgets::comenzarCaja("B", "b", cerrada).abierta;
        Widgets::terminarCaja();
        Widgets::OpcionesCaja forzar;
        forzar.abiertaPorDefecto = false;
        forzar.forzarAbierta = true;
        forzada = Widgets::comenzarCaja("C", "c", forzar).abierta;
        Widgets::terminarCaja();
    });
    CHECK(abiertaPorDefecto, "una caja nueva arranca abierta");
    CHECK(!cerradaPorDefecto, "abiertaPorDefecto = false la deja cerrada");
    CHECK(forzada, "forzarAbierta la abre aunque estuviera cerrada");
    ImGui::DestroyContext();
}

void elContenidoDeLaCajaTerminaAntesDelBorde() {
    crearContexto();
    float bordeVentana = 0.0f, bordeDentro = 0.0f, bordeAnidado = 0.0f, bordeDespues = 0.0f;
    cuadro([&] {
        bordeVentana = Widgets::bordeDerecho();
        if (Widgets::comenzarCaja("Afuera", "afuera").abierta) {
            bordeDentro = Widgets::bordeDerecho();
            if (Widgets::comenzarCaja("Adentro", "adentro").abierta)
                bordeAnidado = Widgets::bordeDerecho();
            Widgets::terminarCaja();
        }
        Widgets::terminarCaja();
        bordeDespues = Widgets::bordeDerecho();
    });
    CHECK(bordeDentro < bordeVentana, "el contenido de la caja deja un margen a la derecha");
    CHECK(bordeAnidado < bordeDentro, "una caja anidada deja su propio margen");
    CHECK(cerca(bordeDespues, bordeVentana), "al cerrar la caja el borde vuelve al de la ventana");
    ImGui::DestroyContext();
}

void lasCajasAnidadasNoDejanCanalesAbiertos() {
    crearContexto();
    int canales = -1;
    cuadro([&] {
        for (int i = 0; i < 3; ++i) {
            ImGui::PushID(i);
            if (Widgets::comenzarCaja("Externa", "e").abierta) {
                Widgets::comenzarCaja("Interna", "i");
                Widgets::terminarCaja();
            }
            Widgets::terminarCaja();
            ImGui::PopID();
        }
        canales = ImGui::GetWindowDrawList()->_Splitter._Count;
    });
    CHECK(canales <= 1, "despues de las cajas la lista de dibujo queda sin dividir");
    ImGui::DestroyContext();
}

void laEtiquetaOcupaElTreintaYOchoPorCiento() {
    crearContexto();
    float inicio = 0.0f, valor = 0.0f, borde = 0.0f;
    cuadro([&] {
        inicio = ImGui::GetCursorScreenPos().x;
        borde = Widgets::bordeDerecho();
        Widgets::etiqueta("Posicion");
        valor = ImGui::GetCursorScreenPos().x;
        ImGui::NewLine();
    });
    const float esperado = std::floor(inicio + (borde - inicio) * Widgets::kProporcionEtiqueta);
    CHECK(cerca(valor, esperado), "la columna del valor empieza al 38% del ancho");
    ImGui::DestroyContext();
}

void elVectorLlenaLaFilaHastaElBorde() {
    crearContexto();
    float borde = 0.0f, fin = 0.0f, finOtraFila = 0.0f;
    float pos[3] = {1.0f, 2.0f, 3.0f};
    float esc[3] = {1.0f, 1.0f, 1.0f};
    cuadro([&] {
        borde = Widgets::bordeDerecho();
        Widgets::campoVector3("Posicion", pos);
        fin = ImGui::GetItemRectMax().x;
        Widgets::campoVector3("Escala con nombre largo", esc);
        finOtraFila = ImGui::GetItemRectMax().x;
    });
    CHECK(cerca(fin, borde), "el campo Z termina en el borde derecho");
    CHECK(cerca(fin, finOtraFila), "dos filas de vectores terminan alineadas");
    ImGui::DestroyContext();
}

void losEjesTienenColorYEnGrisesSiguenDistinguiendose() {
    crearContexto();
    ImGui::StyleColorsDark();
    const ImU32 x = Widgets::colorEje(0), y = Widgets::colorEje(1), z = Widgets::colorEje(2);
    CHECK(x != y && y != z && x != z, "X, Y y Z tienen colores distintos");
    const ImVec4 rojo = ImGui::ColorConvertU32ToFloat4(x);
    CHECK(rojo.x > rojo.y && rojo.x > rojo.z, "X es rojizo");
    ImGui::GetStyle().Colors[ImGuiCol_CheckMark] = ImVec4(0.8f, 0.8f, 0.8f, 1.0f);
    const ImVec4 gx = ImGui::ColorConvertU32ToFloat4(Widgets::colorEje(0));
    const ImVec4 gz = ImGui::ColorConvertU32ToFloat4(Widgets::colorEje(2));
    CHECK(cerca(gx.x, gx.y, 0.01f) && cerca(gx.y, gx.z, 0.01f), "en blanco y negro X es gris");
    CHECK(!cerca(gx.x, gz.x, 0.1f), "en blanco y negro X y Z se distinguen por el tono");
    ImGui::DestroyContext();
}

void elRangoNoDejaElMaximoDebajoDelMinimo() {
    crearContexto();
    float minimo = 5.0f, maximo = 2.0f;
    float borde = 0.0f, fin = 0.0f;
    cuadro([&] {
        borde = Widgets::bordeDerecho();
        Widgets::campoRango("Vida", &minimo, &maximo);
        fin = ImGui::GetItemRectMax().x;
    });
    CHECK(maximo >= minimo, "el maximo del rango no queda debajo del minimo");
    CHECK(cerca(fin, borde), "el campo del maximo termina en el borde derecho");
    ImGui::DestroyContext();
}

void elSegmentadoLlenaLaFilaYNoCambiaSinClic() {
    crearContexto();
    const char* modos[] = {"Pincel", "Borrador", "Relleno", "Rectangulo"};
    int elegido = 2;
    bool cambio = true;
    float inicio = 0.0f, primero = 0.0f, borde = 0.0f, fin = 0.0f, y1 = 0.0f, y2 = 0.0f;
    cuadro([&] {
        inicio = ImGui::GetCursorScreenPos().x;
        borde = Widgets::bordeDerecho();
        cambio = Widgets::segmentado(modos, 4, &elegido, 2);
        fin = ImGui::GetItemRectMax().x;
        y2 = ImGui::GetItemRectMin().y;
    });
    cuadro([&] {
        primero = ImGui::GetCursorScreenPos().x;
        y1 = ImGui::GetCursorScreenPos().y;
        Widgets::segmentado(modos, 4, &elegido, 2);
    });
    CHECK(!cambio, "sin clic el segmentado no informa cambios");
    CHECK(elegido == 2, "sin clic la opcion elegida queda igual");
    CHECK(cerca(primero, inicio), "el primer boton empieza en el borde izquierdo");
    CHECK(cerca(fin, borde), "el ultimo boton termina en el borde derecho");
    CHECK(y2 > y1, "con dos columnas, los botones siguen en una segunda fila");
    ImGui::DestroyContext();
}

void elVectorSinEtiquetaUsaTodoElAncho() {
    crearContexto();
    float pos[3] = {0.0f, 0.0f, 0.0f};
    float borde = 0.0f, finSin = 0.0f, zSin = 0.0f, zCon = 0.0f;
    cuadro([&] {
        borde = Widgets::bordeDerecho();
        Widgets::campoVector(nullptr, pos, 3);
        finSin = ImGui::GetItemRectMax().x;
        zSin = ImGui::GetItemRectMin().x;
        Widgets::campoVector3("Posicion", pos);
        zCon = ImGui::GetItemRectMin().x;
    });
    CHECK(cerca(finSin, borde), "sin etiqueta el vector igual termina en el borde");
    CHECK(zSin < zCon - 20.0f, "sin etiqueta los ejes ocupan tambien la columna de etiquetas");
    ImGui::DestroyContext();
}

void elDeslizadorDejaElNumeroAparteYNoCambiaSinTocar() {
    crearContexto();
    float valor = 0.5f;
    float borde = 0.0f, finBarra = 0.0f, inicioNumero = 0.0f, finNumero = 0.0f;
    bool cambio = true;
    cuadro([&] {
        borde = Widgets::bordeDerecho();
        cambio = Widgets::campoDeslizador("Fuerza", &valor, 0.0f, 1.0f).cambio;
        finNumero = ImGui::GetItemRectMax().x;
        inicioNumero = ImGui::GetItemRectMin().x;
    });
    cuadro([&] {
        Widgets::etiqueta("Fuerza");
        finBarra = ImGui::GetCursorScreenPos().x;
    });
    CHECK(!cambio, "sin tocarlo el deslizador no informa cambios");
    CHECK(cerca(valor, 0.5f), "sin tocarlo el valor queda igual");
    CHECK(cerca(finNumero, borde), "el numero termina en el borde derecho");
    CHECK(inicioNumero > finBarra + 20.0f, "el numero va aparte, a la derecha de la barra");
    ImGui::DestroyContext();
}

void elSegmentadoConAnchoNoLlenaLaFila() {
    crearContexto();
    const char* modos[] = {"Mover", "Rotar", "Escalar"};
    int elegido = 0;
    float inicio = 0.0f, fin = 0.0f, borde = 0.0f;
    cuadro([&] {
        inicio = ImGui::GetCursorScreenPos().x;
        borde = Widgets::bordeDerecho();
        Widgets::segmentado(modos, 3, &elegido, 0, 150.0f);
        fin = ImGui::GetItemRectMax().x;
    });
    CHECK(cerca(fin, inicio + 150.0f), "con ancho, el grupo termina donde se pidio");
    CHECK(fin < borde - 20.0f, "con ancho, el grupo deja lugar a la derecha");
    ImGui::DestroyContext();
}

void elGrupoSegmentadoMideLoQueDiceAnchoGrupo() {
    crearContexto();
    const Widgets::Segmento segmentos[] = {{ImTextureID_Invalid, "Mover", nullptr},
                                           {ImTextureID_Invalid, "Rotar", nullptr},
                                           {ImTextureID_Invalid, "Escalar", nullptr}};
    int elegido = 1;
    bool cambio = true;
    float medido = 0.0f, dibujado = 0.0f;
    cuadro([&] {
        medido = Widgets::anchoGrupo(segmentos, 3);
        const float inicio = ImGui::GetCursorScreenPos().x;
        cambio = Widgets::grupoSegmentado("##grupo", segmentos, 3, &elegido);
        dibujado = ImGui::GetItemRectMax().x - inicio;
    });
    CHECK(medido > 0.0f, "anchoGrupo devuelve un ancho positivo");
    CHECK(cerca(dibujado, medido, 1.01f), "el grupo dibujado ocupa lo que dice anchoGrupo");
    CHECK(!cambio && elegido == 1, "sin clic el grupo segmentado no cambia la eleccion");
    ImGui::DestroyContext();
}

void losInterruptoresNoDevuelvenNadaSinClic() {
    crearContexto();
    const Widgets::Segmento segmentos[] = {{ImTextureID_Invalid, "Grilla", nullptr},
                                           {ImTextureID_Invalid, "Gizmos", nullptr}};
    const bool activos[] = {true, false};
    int apretado = 99;
    cuadro([&] { apretado = Widgets::grupoInterruptores("##inter", segmentos, 2, activos); });
    CHECK(apretado == -1, "sin clic grupoInterruptores devuelve -1");
    ImGui::DestroyContext();
}

void laCajaHastaAbajoLlegaAlFondoDeLaVentana() {
    crearContexto();
    float fondoCaja = 0.0f, fondoVentana = 0.0f, fondoNormal = 0.0f;
    cuadro([&] {
        if (Widgets::comenzarCaja("Normal", "normal").abierta) ImGui::TextUnformatted("uno");
        Widgets::terminarCaja();
        fondoNormal = ImGui::GetItemRectMax().y;
        Widgets::OpcionesCaja opciones;
        opciones.hastaAbajo = true;
        if (Widgets::comenzarCaja("Larga", "larga", opciones).abierta)
            ImGui::TextUnformatted("dos");
        Widgets::terminarCaja();
        fondoCaja = ImGui::GetItemRectMax().y;
        ImGuiWindow* ventana = ImGui::GetCurrentWindow();
        fondoVentana = ventana->InnerRect.Max.y - ImGui::GetStyle().WindowPadding.y;
    });
    CHECK(fondoNormal < 200.0f, "una caja comun termina debajo de su contenido");
    // Deja el margen de abajo y el espacio entre items para que no aparezca
    // la barra de scroll.
    CHECK(fondoCaja <= fondoVentana && fondoCaja > fondoVentana - 16.0f,
          "hastaAbajo estira la caja hasta el fondo sin pasarse");
    if (!(fondoCaja <= fondoVentana && fondoCaja > fondoVentana - 16.0f))
        std::cout << "  caja " << fondoCaja << " ventana " << fondoVentana << std::endl;
    ImGui::DestroyContext();
}

// ---- Logica de los paneles (sin ImGui) ----

void laBusquedaIgnoraMayusculasYEspacios() {
    CHECK(Busqueda::coincide("Camara principal", nullptr), "sin filtro coincide todo");
    CHECK(Busqueda::coincide("Camara principal", "   "), "un filtro de espacios no filtra");
    CHECK(Busqueda::coincide("Camara principal", "CAMARA"), "no distingue mayusculas");
    CHECK(Busqueda::coincide("Camara principal", "  princ "), "ignora los espacios de los extremos");
    CHECK(!Busqueda::coincide("Camara principal", "luz"), "no coincide si el texto no esta");
    CHECK(!Busqueda::coincide("Sol", "Soleado"), "un filtro mas largo que el texto no coincide");
    CHECK(Busqueda::coincide(std::string("Árbol"), "Árb"), "UTF-8 escrito igual coincide");
}

void elIconoDelObjetoSaleDelComponenteMasRepresentativo() {
    auto con = [](std::initializer_list<const char*> tipos) {
        return [tipos](const std::string& tipo) {
            for (const char* t : tipos)
                if (tipo == t) return true;
            return false;
        };
    };
    CHECK(IconoObjeto::tipoParaIcono(con({"Script", "CameraComponent"})) == "CameraComponent",
          "camara con script se ve como camara");
    CHECK(IconoObjeto::tipoParaIcono(con({"RigidBody", "Model"})) == "Model",
          "un modelo pesa mas que el cuerpo rigido");
    CHECK(IconoObjeto::tipoParaIcono(con({"Transform"})).empty(),
          "sin componentes de la lista no hay icono especial");
}

void lasMigasArmanCadaCarpetaConSuRuta() {
    const auto partes = MigasRuta::partes("/p/Demo/", "Demo", "/p/Demo/Assets/Texturas/");
    CHECK(partes.size() == 3, "raiz mas dos carpetas");
    if (partes.size() == 3) {
        CHECK(partes[0].nombre == "Demo" && partes[0].ruta == "/p/Demo", "la raiz con su nombre");
        CHECK(partes[1].nombre == "Assets" && partes[1].ruta == "/p/Demo/Assets",
              "la carpeta intermedia con su ruta");
        CHECK(partes[2].nombre == "Texturas" && partes[2].ruta == "/p/Demo/Assets/Texturas",
              "la carpeta abierta al final");
    }
    const auto fuera = MigasRuta::partes("/p/Demo", "Demo", "/otro/lugar");
    CHECK(fuera.size() == 1 && fuera[0].nombre == "lugar",
          "fuera de la raiz queda solo el ultimo nombre");
    const auto parecida = MigasRuta::partes("/p/Demo", "Demo", "/p/Demo2/Assets");
    CHECK(parecida.size() == 1, "una carpeta que solo empieza igual no esta dentro de la raiz");
}

void laConsolaAgrupaLosMensajesRepetidos() {
    using LineasConsola::Linea;
    using LineasConsola::Nivel;
    std::vector<Linea> lineas = {
        {Nivel::Info, "10:00:00", "Cargando", "", 1},
        {Nivel::Aviso, "10:00:01", "Textura grande", "a", 1},
        {Nivel::Info, "10:00:02", "Cargando", "", 1},
        {Nivel::Error, "10:00:03", "Textura grande", "", 1},
        {Nivel::Aviso, "10:00:04", "Textura grande", "b", 2},
    };
    const auto agrupadas = LineasConsola::agrupar(lineas);
    CHECK(agrupadas.size() == 3, "mismo nivel y texto se juntan; otro nivel queda aparte");
    if (agrupadas.size() == 3) {
        CHECK(agrupadas[0].texto == "Cargando" && agrupadas[0].repeticiones == 2 &&
                  agrupadas[0].hora == "10:00:02",
              "la linea agrupada queda con la hora de la ultima vez");
        CHECK(agrupadas[1].nivel == Nivel::Error, "el error con el mismo texto no se mezcla");
        CHECK(agrupadas[2].repeticiones == 3 && agrupadas[2].detalle == "b",
              "suma las repeticiones y guarda el ultimo detalle");
    }
    CHECK(LineasConsola::unaLinea("a\nb\tc") == "a b c", "unaLinea quita saltos y tabulaciones");
    CHECK(LineasConsola::horaLocal("no es una fecha").empty(), "una fecha ilegible da vacio");
    CHECK(LineasConsola::horaLocal("2026-12-12T21:42:01.123Z").size() == 8,
          "una fecha UTC se muestra como HH:MM:SS");
}

void elPopupDeOpcionMenuNoCreceInfinitamente() {
    crearContexto();
    float anchoFrame2 = 0.0f;
    float anchoFrame15 = 0.0f;
    for (int f = 0; f < 16; ++f) {
        cuadro([&] {
            if (f == 0) ImGui::OpenPopup("##popupMenuPrueba");
            Widgets::comenzarEstiloMenus();
            if (ImGui::BeginPopup("##popupMenuPrueba")) {
                Widgets::opcionMenu("Abrir");
                Widgets::opcionMenu("Editar nombre");
                Widgets::opcionMenu("Quitar de la lista");
                ImGui::Separator();
                Widgets::opcionMenu("Eliminar proyecto", ImTextureID_Invalid, "Del");
                const float anchoActual = ImGui::GetWindowWidth();
                if (f == 2) anchoFrame2 = anchoActual;
                if (f == 15) anchoFrame15 = anchoActual;
                ImGui::EndPopup();
            }
            Widgets::terminarEstiloMenus();
        });
    }
    CHECK(anchoFrame2 > 40.0f && anchoFrame2 < 400.0f,
          "el popup con Widgets::opcionMenu tiene un ancho acotado");
    CHECK(cerca(anchoFrame2, anchoFrame15, 0.5f),
          "el popup con Widgets::opcionMenu no se estira hacia la derecha entre frames");
    ImGui::DestroyContext();
}

void textoSeleccionableYMultilineaMantienenContenidoYAltoAcotado() {
    crearContexto();
    const std::string corto = "Error en linea 42";
    const std::string largo =
        "Linea 1\nLinea 2\nLinea 3\nLinea 4\nLinea 5\nLinea 6\nLinea 7\nLinea 8\nLinea 9\n"
        "Linea 10\nLinea 11\nLinea 12\nLinea 13\nLinea 14\nLinea 15";
    float altoVacio = 0.0f;
    float altoCorto = 0.0f;
    float altoLargo = 0.0f;
    cuadro([&] {
        Widgets::textoSeleccionable("##selVacio", "");
        Widgets::textoSeleccionable("##selCorto", corto);
        Widgets::textoMultilineaSeleccionable("##multiVacio", "", ImVec2(-1.0f, 0.0f), true, nullptr,
                                              120.0f);
        altoVacio = ImGui::GetItemRectSize().y;
        Widgets::textoMultilineaSeleccionable("##multiCorto", corto, ImVec2(-1.0f, 0.0f), true,
                                              nullptr, 120.0f);
        altoCorto = ImGui::GetItemRectSize().y;
        Widgets::textoMultilineaSeleccionable("##multiLargo", largo, ImVec2(-1.0f, 0.0f), false,
                                              nullptr, 120.0f);
        altoLargo = ImGui::GetItemRectSize().y;
    });
    CHECK(altoVacio > 0.0f, "textoMultilineaSeleccionable vacio tiene alto positivo");
    CHECK(altoCorto > 0.0f && altoCorto <= 120.5f,
          "textoMultilineaSeleccionable corto se mantiene acotado");
    CHECK(altoLargo > altoCorto && altoLargo <= 120.5f,
          "textoMultilineaSeleccionable largo crece y respeta maxAlto");
    ImGui::DestroyContext();
}

void comenzarEstiloAnidadoNoPierdeEstilos() {
    crearContexto();
    ImGui::StyleColorsDark();
    int coloresAntes = 0, coloresDespues = 0;
    int varsAntes = 0, varsDespues = 0;
    cuadro([&] {
        ImGuiContext& g = *GImGui;
        coloresAntes = g.ColorStack.Size;
        varsAntes = g.StyleVarStack.Size;
        Widgets::comenzarEstilo();
        Widgets::comenzarEstilo();
        Widgets::terminarEstilo();
        Widgets::terminarEstilo();
        coloresDespues = g.ColorStack.Size;
        varsDespues = g.StyleVarStack.Size;
    });
    CHECK(coloresAntes == coloresDespues, "anidar comenzarEstilo restaura toda la pila de colores");
    CHECK(varsAntes == varsDespues, "anidar comenzarEstilo restaura toda la pila de medidas");
    ImGui::DestroyContext();
}

void comenzarModalAbreYCierraSinFugas() {
    crearContexto();
    ImGui::StyleColorsDark();
    bool seAbrio = false;
    int coloresFinal = -1, varsFinal = -1;
    for (int f = 0; f < 3; ++f) {
        cuadro([&] {
            Widgets::comenzarEstilo();
            if (f == 0) ImGui::OpenPopup("###ModalPrueba");
            if (Widgets::comenzarModal("Prueba###ModalPrueba")) {
                seAbrio = true;
                ImGui::TextUnformatted("contenido");
                Widgets::terminarModal();
            }
            Widgets::terminarEstilo();
            if (f == 2) {
                coloresFinal = GImGui->ColorStack.Size;
                varsFinal = GImGui->StyleVarStack.Size;
            }
        });
    }
    CHECK(seAbrio, "comenzarModal abre el popup modal correctamente");
    CHECK(coloresFinal == 0 && varsFinal == 0,
          "comenzarModal dentro de comenzarEstilo no filtra colores ni medidas");
    ImGui::DestroyContext();
}

void deslizadorEnteroMultilineaYBarraProgresoAlinean() {
    crearContexto();
    ImGui::StyleColorsDark();
    int entero = 60;
    std::string texto = "Hola";
    float borde = 0.0f, finEntero = 0.0f, finMulti = 0.0f, anchoBarra = 0.0f;
    cuadro([&] {
        borde = Widgets::bordeDerecho();
        Widgets::campoDeslizadorEntero("Hz", &entero, 15, 240);
        finEntero = ImGui::GetItemRectMax().x;
        Widgets::campoTextoMultilinea("Texto", texto);
        finMulti = ImGui::GetItemRectMax().x;
        Widgets::barraProgreso(0.5f, "50%", 200.0f);
        anchoBarra = ImGui::GetItemRectSize().x;
    });
    CHECK(cerca(finEntero, borde), "campoDeslizadorEntero termina en el borde derecho");
    CHECK(cerca(finMulti, borde), "campoTextoMultilinea termina en el borde derecho");
    CHECK(cerca(anchoBarra, 200.0f), "barraProgreso respeta el ancho pedido");
    const ImVec4 barraOscura = Widgets::colorBarraFija();
    ImGui::StyleColorsLight();
    const ImVec4 barraClara = Widgets::colorBarraFija();
    CHECK(barraOscura.x < 0.3f && barraClara.x > 0.7f,
          "colorBarraFija se adapta a tema oscuro y claro");
    ImGui::DestroyContext();
}

}  // namespace

int main() {
    laCajaDevuelveLaCabeceraComoUltimoItem();
    laCajaRespetaElEstadoInicialYForzado();
    elContenidoDeLaCajaTerminaAntesDelBorde();
    lasCajasAnidadasNoDejanCanalesAbiertos();
    laEtiquetaOcupaElTreintaYOchoPorCiento();
    elVectorLlenaLaFilaHastaElBorde();
    losEjesTienenColorYEnGrisesSiguenDistinguiendose();
    elRangoNoDejaElMaximoDebajoDelMinimo();
    elSegmentadoLlenaLaFilaYNoCambiaSinClic();
    elVectorSinEtiquetaUsaTodoElAncho();
    elDeslizadorDejaElNumeroAparteYNoCambiaSinTocar();
    elSegmentadoConAnchoNoLlenaLaFila();
    elGrupoSegmentadoMideLoQueDiceAnchoGrupo();
    losInterruptoresNoDevuelvenNadaSinClic();
    laCajaHastaAbajoLlegaAlFondoDeLaVentana();
    laBusquedaIgnoraMayusculasYEspacios();
    elIconoDelObjetoSaleDelComponenteMasRepresentativo();
    lasMigasArmanCadaCarpetaConSuRuta();
    laConsolaAgrupaLosMensajesRepetidos();
    elPopupDeOpcionMenuNoCreceInfinitamente();
    textoSeleccionableYMultilineaMantienenContenidoYAltoAcotado();
    comenzarEstiloAnidadoNoPierdeEstilos();
    comenzarModalAbreYCierraSinFugas();
    deslizadorEnteroMultilineaYBarraProgresoAlinean();
    std::cout << (total - fallos) << "/" << total << " pruebas de widgets OK" << std::endl;
    return fallos == 0 ? 0 : 1;
}
