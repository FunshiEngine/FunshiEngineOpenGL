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
// Listas largas del editor dibujadas en cuadros headless: la jerarquia de la
// escena y el registro de la Consola. Fijan lo que el usuario ve y toca con
// muchas filas: el orden de las filas visibles (nodos abiertos, filtro), el
// alto total que define la barra de desplazamiento y que un clic sobre una
// fila desplazada lejos del principio selecciona esa fila.
#include "SceneSerializationTestsDetalle.h"
#include "../FunshiEngineGL/src/Behaviour/ScriptRuntime.h"
#include "../FunshiEngineGL/src/GUI/Estado/StatusBarInterface.h"
#include "../FunshiEngineGL/src/GUI/SceneGUI/FilasJerarquia.h"
#include "../FunshiEngineGL/src/GUI/SceneGUI/SceneObjectTree.h"
#include "../FunshiEngineGL/src/GUI/Tema/Escala.h"
#include "../FunshiEngineGL/src/GUI/Widgets/Widgets.h"
#include "../FunshiEngineGL/src/Hilos/MotorHilos.h"

#include <functional>

namespace {

constexpr ImVec2 kTamanoVentana(420.0f, 300.0f);

// Contexto ImGui sin backend con una ventana fija en el origen.
struct CuadrosHeadless {
    CuadrosHeadless() {
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        io.DisplaySize = ImVec2(1280.0f, 720.0f);
        io.DeltaTime = 1.0f / 60.0f;
        io.IniFilename = nullptr;
    }
    ~CuadrosHeadless() { ImGui::DestroyContext(); }

    // Dibuja un cuadro con el raton en `raton` (boton izquierdo `apretado`) y
    // la ventana desplazada a `scroll`. Devuelve la posicion vertical del
    // cursor al terminar el contenido, relativa a la ventana sin desplazar:
    // el alto total que ve la barra de desplazamiento.
    float cuadro(const std::function<void()>& contenido, float scroll = 0.0f,
                 ImVec2 raton = ImVec2(-1.0f, -1.0f), bool apretado = false) {
        ImGuiIO& io = ImGui::GetIO();
        io.AddMousePosEvent(raton.x, raton.y);
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, apretado);
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(kTamanoVentana);
        ImGui::SetNextWindowScroll(ImVec2(0.0f, scroll));
        ImGui::Begin("##listaLarga", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings |
                         ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize);
        contenido();
        const float alto = ImGui::GetCursorPosY();
        ImGui::End();
        ImGui::Render();
        return alto;
    }

    // Clic completo (apretar y soltar) en un punto de la ventana desplazada.
    void clic(const std::function<void()>& contenido, float scroll, ImVec2 punto) {
        cuadro(contenido, scroll, punto, false);
        cuadro(contenido, scroll, punto, true);
        cuadro(contenido, scroll, punto, false);
    }
};

std::vector<std::string> nombresDe(const std::vector<GameObject*>& objetos) {
    std::vector<std::string> nombres;
    for (const GameObject* o : objetos) nombres.push_back(o ? o->inputName : "");
    return nombres;
}

GameObject* crearObjetoJerarquia(EditorController& editor, GameObject* padre,
                                 const std::string& nombre) {
    auto obj = GameObjectFactory::createSimpleObject(padre, nombre.c_str());
    return editor.createGameObject(std::move(obj), padre);
}

void jerarquiaConMuchasFilas() {
    SceneRegistry registry;
    EventBus events;
    AssetManager assets;
    EditorController editor(&registry, nullptr, &events, &assets);
    GameObject* raiz = registry.getRoot();

    // 300 objetos en la raiz; "Objeto 10" tiene tres hijos y "Hijo 10.1" dos
    // nietos (abiertos); "Objeto 20" tiene dos hijos (cerrado).
    std::vector<GameObject*> objetos;
    for (int i = 0; i < 300; ++i)
        objetos.push_back(crearObjetoJerarquia(editor, raiz, "Objeto " + std::to_string(i)));
    std::vector<GameObject*> hijos;
    for (int j = 0; j < 3; ++j)
        hijos.push_back(crearObjetoJerarquia(editor, objetos[10], "Hijo 10." + std::to_string(j)));
    for (int k = 0; k < 2; ++k)
        crearObjetoJerarquia(editor, hijos[1], "Nieto 10.1." + std::to_string(k));
    for (int j = 0; j < 2; ++j)
        crearObjetoJerarquia(editor, objetos[20], "Hijo 20." + std::to_string(j));

    SceneObjectTree arbol;
    arbol.bindScene(&registry, &editor, &events);
    arbol.fijarNodosAbiertos({objetos[10]->getId(), hijos[1]->getId()});

    CuadrosHeadless cuadros;
    auto dibujar = [&arbol]() { arbol.draw(); };
    const float alto = cuadros.cuadro(dibujar);

    std::vector<std::string> esperado;
    for (int i = 0; i < 300; ++i) {
        esperado.push_back("Objeto " + std::to_string(i));
        if (i == 10) {
            esperado.push_back("Hijo 10.0");
            esperado.push_back("Hijo 10.1");
            esperado.push_back("Nieto 10.1.0");
            esperado.push_back("Nieto 10.1.1");
            esperado.push_back("Hijo 10.2");
        }
    }
    CHECK(nombresDe(arbol.ordenVisible()) == esperado,
          "la jerarquia lista en preorden todas las filas visibles, con sus nodos abiertos");
    const std::size_t enVentana =
        static_cast<std::size_t>(kTamanoVentana.y / (Widgets::altoFila() + Ui::px(1.0f))) + 3;
    CHECK(arbol.filasDibujadas() <= enVentana,
          "la jerarquia dibuja solo las filas que caen en la ventana");

    // Cada fila ocupa su alto mas el espaciado de 1 px: el alto total crece
    // una fila por objeto visible aunque la mayoria quede fuera de la ventana.
    const float paso = Widgets::altoFila() + Ui::px(1.0f);
    arbol.fijarNodosAbiertos({objetos[10]->getId(), hijos[1]->getId(), objetos[20]->getId()});
    const float altoConVeinte = cuadros.cuadro(dibujar);
    CHECK(arbol.ordenVisible().size() == esperado.size() + 2,
          "abrir un nodo suma sus hijos a las filas visibles");
    CHECK(std::fabs((altoConVeinte - alto) - 2.0f * paso) < 0.5f,
          "abrir un nodo con dos hijos suma dos filas al alto total");
    arbol.fijarNodosAbiertos({objetos[10]->getId(), hijos[1]->getId()});
    CHECK(std::fabs(cuadros.cuadro(dibujar) - alto) < 0.5f,
          "cerrar el nodo devuelve el alto total");

    // Clic sobre "Objeto 250" con la ventana desplazada hasta esa fila.
    const std::size_t filas = arbol.ordenVisible().size();
    const float inicioFilas = alto - static_cast<float>(filas) * paso;
    std::size_t indice = 0;
    while (indice < filas && arbol.ordenVisible()[indice] != objetos[250]) ++indice;
    const float yFila = inicioFilas + static_cast<float>(indice) * paso;
    const float scroll = yFila - 100.0f;
    cuadros.clic(dibujar, scroll, ImVec2(200.0f, 100.0f + paso * 0.5f));
    CHECK(editor.getSelectedObject() == objetos[250],
          "un clic sobre una fila desplazada lejos selecciona ese objeto");
    CHECK(arbol.filasDibujadas() <= enVentana,
          "desplazada, la jerarquia dibuja solo las filas de la ventana");
    cuadros.clic(dibujar, 0.0f, ImVec2(200.0f, inicioFilas + 2.0f * paso + paso * 0.5f));
    CHECK(editor.getSelectedObject() == objetos[2],
          "un clic sobre una fila del principio selecciona ese objeto");

    // Con el filtro se ven los que coinciden y sus padres, abiertos.
    arbol.setFiltro("Nieto");
    cuadros.cuadro(dibujar);
    CHECK((nombresDe(arbol.ordenVisible()) ==
           std::vector<std::string>{"Objeto 10", "Hijo 10.1", "Nieto 10.1.0", "Nieto 10.1.1"}),
          "con filtro se ven las coincidencias y sus padres");
    CHECK(!arbol.sinResultados(), "el filtro con coincidencias tiene resultados");
    arbol.setFiltro("Hijo 20");
    cuadros.cuadro(dibujar);
    CHECK((nombresDe(arbol.ordenVisible()) ==
           std::vector<std::string>{"Objeto 20", "Hijo 20.0", "Hijo 20.1"}),
          "el filtro abre los padres cerrados de las coincidencias");
    arbol.setFiltro("ninguno");
    cuadros.cuadro(dibujar);
    CHECK(arbol.ordenVisible().empty() && arbol.sinResultados(),
          "un filtro sin coincidencias no deja filas");
    arbol.setFiltro("");
    cuadros.cuadro(dibujar);
    CHECK(nombresDe(arbol.ordenVisible()) == esperado, "sin filtro vuelven todas las filas");

    // Arrastrar "Objeto 3" y soltarlo sobre "Objeto 250": durante el
    // arrastre la ventana se desplaza y la fila de origen queda lejos.
    auto yDe = [&](GameObject* objeto, float desplazamiento) {
        std::size_t i = 0;
        while (i < arbol.ordenVisible().size() && arbol.ordenVisible()[i] != objeto) ++i;
        return inicioFilas + static_cast<float>(i) * paso + paso * 0.5f - desplazamiento;
    };
    const float yOrigen = yDe(objetos[3], 0.0f);
    cuadros.cuadro(dibujar, 0.0f, ImVec2(200.0f, yOrigen), false);
    cuadros.cuadro(dibujar, 0.0f, ImVec2(200.0f, yOrigen), true);
    cuadros.cuadro(dibujar, 0.0f, ImVec2(200.0f, yOrigen + 12.0f), true);
    cuadros.cuadro(dibujar, 0.0f, ImVec2(200.0f, yOrigen + 24.0f), true);
    CHECK(ImGui::GetDragDropPayload() != nullptr, "arrastrar una fila inicia el arrastre");
    const float lejos = yDe(objetos[250], 0.0f) - 150.0f;
    const float yDestino = yDe(objetos[250], lejos);
    for (int i = 0; i < 3; ++i) cuadros.cuadro(dibujar, lejos, ImVec2(200.0f, yDestino), true);
    CHECK(ImGui::GetDragDropPayload() != nullptr,
          "el arrastre sigue con la fila de origen fuera de la ventana");
    cuadros.cuadro(dibujar, lejos, ImVec2(200.0f, yDestino), false);
    cuadros.cuadro(dibujar, lejos, ImVec2(200.0f, yDestino), false);
    CHECK(objetos[3]->getParentEntity() == objetos[250],
          "soltar sobre una fila lejana reparenta el objeto arrastrado");

    // Menu contextual de una fila: sigue abierto aunque la ventana se
    // desplace y la fila quede fuera de vista.
    const float yMenu = yDe(objetos[5], 0.0f);
    ImGuiIO& io = ImGui::GetIO();
    cuadros.cuadro(dibujar, 0.0f, ImVec2(200.0f, yMenu), false);
    io.AddMouseButtonEvent(ImGuiMouseButton_Right, true);
    cuadros.cuadro(dibujar, 0.0f, ImVec2(200.0f, yMenu), false);
    io.AddMouseButtonEvent(ImGuiMouseButton_Right, false);
    cuadros.cuadro(dibujar, 0.0f, ImVec2(200.0f, yMenu), false);
    cuadros.cuadro(dibujar, 0.0f, ImVec2(200.0f, yMenu), false);
    CHECK(ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel),
          "el clic derecho abre el menu contextual de la fila");
    for (int i = 0; i < 3; ++i) cuadros.cuadro(dibujar, lejos, ImVec2(-1.0f, -1.0f), false);
    CHECK(ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel),
          "el menu contextual sigue abierto con la fila fuera de la ventana");
}

// Las filas aplanadas: preorden, padre y profundidad de cada fila, nodos
// abiertos o forzados por el filtro y la fila que se renombra sin sus hijos.
void filasAplanadasDeLaJerarquia() {
    SceneRegistry registry;
    EventBus events;
    AssetManager assets;
    EditorController editor(&registry, nullptr, &events, &assets);
    GameObject* raiz = registry.getRoot();
    GameObject* a = crearObjetoJerarquia(editor, raiz, "A");
    GameObject* a1 = crearObjetoJerarquia(editor, a, "A1");
    GameObject* a11 = crearObjetoJerarquia(editor, a1, "A11");
    GameObject* a2 = crearObjetoJerarquia(editor, a, "A2");
    GameObject* b = crearObjetoJerarquia(editor, raiz, "B");
    GameObject* b1 = crearObjetoJerarquia(editor, b, "B1");
    const std::unordered_set<const GameObject*> conHijos = {a, a1, b};
    std::vector<FilaJerarquia> filas;

    auto nombres = [&filas]() {
        std::vector<std::string> n;
        for (const FilaJerarquia& f : filas) n.push_back(f.objeto->inputName);
        return n;
    };

    aplanarFilasJerarquia(registry.getEntitysTree(), {a->getId(), a1->getId()}, nullptr,
                          conHijos, nullptr, filas);
    CHECK((nombres() == std::vector<std::string>{"A", "A1", "A11", "A2", "B"}),
          "las filas abiertas muestran sus hijos en preorden");
    CHECK(filas.size() == 5 && filas[0].padre == -1 && filas[1].padre == 0 &&
              filas[2].padre == 1 && filas[3].padre == 0 && filas[4].padre == -1 &&
              filas[2].profundidad == 2 && filas[3].profundidad == 1,
          "cada fila conoce su fila padre y su profundidad");
    CHECK(filas.size() == 5 && filas[0].tieneHijos && filas[0].abierta && !filas[3].tieneHijos &&
              filas[4].tieneHijos && !filas[4].abierta && !filas[4].forzarAbierta,
          "cada fila sabe si tiene hijos y si esta abierta");

    // El que se renombra entra sin sus hijos aunque este abierto.
    aplanarFilasJerarquia(registry.getEntitysTree(), {a->getId(), a1->getId()}, nullptr,
                          conHijos, a1, filas);
    CHECK((nombres() == std::vector<std::string>{"A", "A1", "A2", "B"}) && filas[1].renombrando,
          "la fila que se renombra no muestra sus hijos");

    // Con filtro: solo los visibles, y los que tienen hijos, abiertos.
    const std::unordered_set<const GameObject*> visibles = {b, b1};
    aplanarFilasJerarquia(registry.getEntitysTree(), {}, &visibles, conHijos, nullptr, filas);
    CHECK((nombres() == std::vector<std::string>{"B", "B1"}) && filas[0].forzarAbierta,
          "con filtro los padres de las coincidencias quedan abiertos");
    // La fila que se renombra entra aunque el filtro no la muestre, si su
    // padre se ve abierto.
    aplanarFilasJerarquia(registry.getEntitysTree(), {}, &visibles, conHijos, b1, filas);
    CHECK((nombres() == std::vector<std::string>{"B", "B1"}) && filas[1].renombrando,
          "con filtro la fila que se renombra sigue en su lugar");
    const std::unordered_set<const GameObject*> soloB = {b};
    aplanarFilasJerarquia(registry.getEntitysTree(), {}, &soloB, conHijos, b1, filas);
    CHECK((nombres() == std::vector<std::string>{"B", "B1"}) && filas[1].renombrando,
          "la fila que se renombra entra aunque el filtro no la incluya");
    aplanarFilasJerarquia(registry.getEntitysTree(), {}, &soloB, conHijos, a2, filas);
    CHECK((nombres() == std::vector<std::string>{"B"}),
          "la fila que se renombra no entra si su padre no se ve");
    aplanarFilasJerarquia(nullptr, {}, nullptr, conHijos, nullptr, filas);
    CHECK(filas.empty(), "sin arbol no hay filas");
}

void consolaConMuchasLineas() {
    TempPruebas::CarpetaPrueba carpeta("funshi_consola_larga");
    RegistroDiagnosticos& registro = RegistroDiagnosticos::global();
    const fs::path archivoPrevio = registro.archivo();
    const std::string proyectoPrevio = registro.proyecto();
    registro.cambiarArchivo(carpeta.ruta() / "diagnosticos.jsonl", "Consola");
    for (int i = 0; i < 300; ++i) {
        EventoDiagnostico e;
        e.modulo = "Prueba";
        e.mensaje = "mensaje " + std::to_string(i);
        if (i == 250) e.mensaje += "\nsegunda linea del detalle";
        registro.registrar(std::move(e));
    }

    {
        StatusBarInterface consola(true);
        CuadrosHeadless cuadros;
        auto dibujar = [&consola]() { consola.contentGUI(); };
        // El estado de las herramientas se consulta en el pool en el primer
        // cuadro; con la respuesta ya recogida la cantidad de lineas no cambia.
        cuadros.cuadro(dibujar);
        MotorHilos::compartido().esperar();
        cuadros.cuadro(dibujar);
        const float alto = cuadros.cuadro(dibujar);

        const ScriptRuntime::EstadoHerramientas herramientas = ScriptRuntime::estadoHerramientas();
        const std::size_t lineasHerramientas = herramientas.soporteJava ? 5 : 3;
        const float altoLinea = ImGui::GetTextLineHeight() + Ui::px(8.0f);
        const float inicioLineas =
            alto - static_cast<float>(lineasHerramientas + 300) * altoLinea - Ui::px(4.0f) -
            ImGui::GetStyle().ItemSpacing.y;
        CHECK(std::fabs(inicioLineas - ImGui::GetStyle().WindowPadding.y) < 0.5f,
              "el alto total es una linea por mensaje mas el borde");
        // Solo se dibujan las lineas que caen en la ventana (mas la que mide
        // el alto de las filas).
        const std::size_t enVentana =
            static_cast<std::size_t>(kTamanoVentana.y / altoLinea) + 3;
        CHECK(consola.lineasDibujadas() <= enVentana,
              "la consola dibuja solo las lineas que caen en la ventana");

        // Clic sobre "mensaje 250", desplazada hasta esa linea: se elige y
        // muestra su detalle debajo, lo que agranda el alto total.
        const float yLinea =
            inicioLineas + static_cast<float>(lineasHerramientas + 250) * altoLinea;
        const float scroll = yLinea - 120.0f;
        cuadros.clic(dibujar, scroll, ImVec2(200.0f, 120.0f + altoLinea * 0.5f));
        const float altoElegida = cuadros.cuadro(dibujar, scroll);
        CHECK(consola.lineasDibujadas() <= enVentana + 2,
              "con una linea elegida se dibujan las de la ventana y la elegida");
        CHECK(altoElegida > alto + altoLinea * 0.5f,
              "elegir una linea lejana muestra su detalle y agranda el alto total");
        // La linea elegida sigue agrandando el alto aunque quede fuera de vista.
        CHECK(std::fabs(cuadros.cuadro(dibujar, 0.0f) - altoElegida) < 0.5f,
              "el detalle de la linea elegida cuenta aunque no este a la vista");
        // Ctrl+C copia solo la linea elegida, con su detalle.
        ImGuiIO& io = ImGui::GetIO();
        ImGui::SetClipboardText("");
        io.AddKeyEvent(ImGuiMod_Ctrl, true);
        io.AddKeyEvent(ImGuiKey_C, true);
        cuadros.cuadro(dibujar, scroll, ImVec2(200.0f, 50.0f));
        io.AddKeyEvent(ImGuiKey_C, false);
        io.AddKeyEvent(ImGuiMod_Ctrl, false);
        cuadros.cuadro(dibujar, scroll, ImVec2(200.0f, 50.0f));
        const std::string copiado = ImGui::GetClipboardText() ? ImGui::GetClipboardText() : "";
        CHECK(copiado.find("mensaje 250") != std::string::npos &&
                  copiado.find("segunda linea del detalle") != std::string::npos &&
                  copiado.find("mensaje 249") == std::string::npos,
              "Ctrl+C copia la linea elegida con su detalle");

        // Un clic en otra linea cercana al principio cambia la eleccion: el
        // bloque de la elegida tiene un renglon menos que el de la anterior.
        cuadros.clic(dibujar, 0.0f,
                     ImVec2(200.0f, inicioLineas + static_cast<float>(lineasHerramientas + 2) *
                                                       altoLinea + altoLinea * 0.5f));
        const float altoOtra = cuadros.cuadro(dibujar, 0.0f);
        CHECK(altoOtra > alto && altoOtra < altoElegida,
              "elegir una linea de un renglon muestra un bloque mas corto");
        // Un segundo clic sobre la elegida la suelta: el alto vuelve al de
        // las lineas solas.
        cuadros.clic(dibujar, 0.0f,
                     ImVec2(200.0f, inicioLineas + static_cast<float>(lineasHerramientas + 2) *
                                                       altoLinea + altoLinea * 0.5f));
        CHECK(std::fabs(cuadros.cuadro(dibujar, 0.0f) - alto) < 0.5f,
              "soltar la linea elegida devuelve el alto de las lineas solas");
    }

    registro.cambiarArchivo(archivoPrevio, proyectoPrevio);
}

}  // namespace

void listasLargasDelEditor() {
    filasAplanadasDeLaJerarquia();
    jerarquiaConMuchasFilas();
    consolaConMuchasLineas();
}
