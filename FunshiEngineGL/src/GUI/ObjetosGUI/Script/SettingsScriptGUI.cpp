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
#include "SettingsScriptDetalle.h"
#include "../../Widgets/Widgets.h"
#include "../../../Herramientas/IconosGUI/IconosGUI.h"
#include "../../../Localizacion/Localizacion.h"

#include <cctype>
#include <cstdio>
#include <string>

using Localizacion::Texto;
using Localizacion::tr;

namespace {

// Fuentes que acepta Script::setDllPath (<ClassName>.cpp, .java, .rs o .kt).
bool esFuenteScript(const std::string& ruta) {
    const std::string ext = SelectorArchivoProyecto::extension(ruta);
    return ext == ".cpp" || ext == ".java" || ext == ".rs" || ext == ".kt";
}

// Lista de un campo serializado: una seccion con el nombre y la cantidad, una
// fila por elemento (indice, valor y boton para quitarlo) y un boton para
// agregar al final. editar recibe el elemento y devuelve true si lo cambio.
template <typename T, typename Editar>
bool editarLista(const std::string& nombre, std::vector<T>& lista, const T& nuevo, Editar editar) {
    bool camb = false;
    char titulo[256];
    std::snprintf(titulo, sizeof(titulo), "%s (%d)###%s", nombre.c_str(), static_cast<int>(lista.size()),
                  nombre.c_str());
    if (!Widgets::seccion(titulo, true)) return false;
    int quitar = -1;
    for (int j = 0; j < static_cast<int>(lista.size()); ++j) {
        ImGui::PushID(j);
        if (etiquetaElemento(j)) quitar = j;
        if (editar(lista[static_cast<std::size_t>(j)])) camb = true;
        ImGui::PopID();
    }
    if (quitar >= 0) {
        lista.erase(lista.begin() + quitar);
        camb = true;
    }
    if (Widgets::botonAncho(tr(Texto::Agregar))) {
        lista.push_back(nuevo);
        camb = true;
    }
    Widgets::terminarSeccion();
    return camb;
}

// Filas de un grupo: el nombre de cada subcampo en la columna de etiquetas y
// su valor al lado.
bool editarGrupo(const std::vector<ReflejoScripts::DefCampo>& subcampos,
                 std::vector<ReflejoScripts::ValorCampo>& valores) {
    bool camb = false;
    for (int j = 0; j < static_cast<int>(valores.size()) && j < static_cast<int>(subcampos.size()); ++j) {
        ImGui::PushID(j);
        Widgets::etiqueta(subcampos[static_cast<std::size_t>(j)].nombre.c_str());
        camb = editarScalar(valores[static_cast<std::size_t>(j)],
                            &subcampos[static_cast<std::size_t>(j)]) || camb;
        ImGui::PopID();
    }
    return camb;
}

}  // namespace

void SettingsScript::showDataComponent() {
    using namespace ReflejoScripts;

    if (editandoNombre_) {
        const bool confirmar = Widgets::campoTexto(tr(Texto::NombreDelComponente), bufferNombre_,
                                                   sizeof(bufferNombre_), ImGuiInputTextFlags_EnterReturnsTrue);
        const char* botones[] = {tr(Texto::Aceptar), tr(Texto::Cancelar)};
        const int apretado = Widgets::filaBotones(botones, 2);
        if (apretado == 0 || confirmar) {
            myScript->setNombreComponente(bufferNombre_);
            editandoNombre_ = false;
        } else if (apretado == 1) {
            editandoNombre_ = false;
        }
    }

    // 1. Fuente del script (<ClassName>.cpp): se suelta desde el explorador o
    // se elige de la lista del proyecto. Doble clic recompila.
    const std::string& className = myScript->getNameClass();
    const std::string& ruta = myScript->getPath();
    ImGui::PushID(myScript);
    Widgets::CampoObjeto campo;
    campo.nombre = className.c_str();
    campo.nombreVacio = tr(Texto::NingunScript);
    campo.detalle = ruta.c_str();
    if (contexto_.iconos && !ruta.empty())
        campo.icono = contexto_.iconos->getIconoPorExtension(SelectorArchivoProyecto::extension(ruta));
    const Widgets::AccionCampoObjeto accion = Widgets::campoObjeto(tr(Texto::Script), campo);

    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload =
                ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
            const char* path = (const char*)payload->Data;
            // setDllPath invalida la carga previa y fija la nueva ruta.
            // La compilacion/carga NO se hace aqui dentro (H-4): invocar
            // cl.exe o javac sincronicamente bloquea el hilo varios segundos
            // en plena re-entrada de ImGui y la ventana parece colgada. Se
            // marca pendiente para el frame siguiente, fuera del target.
            myScript->setDllPath(path);
            cargaDiferidaPendiente_ = true;
        }
        ImGui::EndDragDropTarget();
    }
    if (accion.elegir) selector_.abrir(contexto_, esFuenteScript);
    SelectorArchivoProyecto::Textos textos;
    textos.pista = tr(Texto::BuscarArchivo);
    textos.vacia = tr(Texto::SinArchivosEnProyecto);
    std::string elegida;
    if (selector_.dibujar(contexto_, ruta, textos, elegida) && !elegida.empty()) {
        myScript->setDllPath(elegida);
        cargaDiferidaPendiente_ = true;
    }
    // Recompilar manualmente (aplicar cambios editados del fuente).
    if (accion.doble) myScript->recargar(nullptr);
    if (!ruta.empty() && Widgets::botonAncho(tr(Texto::Recargar))) myScript->recargar(nullptr);
    ImGui::PopID();

    // Procesar la carga diferida al comienzo del siguiente frame (fuera de
    // cualquier contexto de drag & drop).
    if (cargaDiferidaPendiente_) {
        cargaDiferidaPendiente_ = false;
        myScript->cargarSiNecesario();
    }

    // Los errores de carga/compilacion se informan en la ventana Estado y el
    // log; el panel conserva el fuente y los campos reflejados.

    const std::vector<DefCampo>& campos = myScript->obtenerCampos();
    std::vector<ValorCampo>& valores = myScript->obtenerValores();
    if (campos.empty()) {
        Widgets::nota("%s", tr(Texto::SinCamposSerializeFieldAgregaREFLECT));
        return;
    }

    // El bucle va por el MENOR de los dos cardinales, no solo por `campos`.
    // Script::cargarSiNecesario deja `valores_` con una entrada por campo,
    // pero una escena guardada puede traer menos valores que los que expone
    // el script actual (un SerializeField agregado despues, o una reflexion
    // que no llego a correr). Iterar solo por `campos` leia `valores[i]` fuera
    // de rango, sobre basura, y el std::get siguiente lanzaba
    // bad_variant_access: eso terminaba el proceso al abrir el inspector del
    // script.
    const int nCampos = static_cast<int>(std::min(campos.size(), valores.size()));
    for (int i = 0; i < nCampos; ++i) {
        const DefCampo& def = campos[static_cast<std::size_t>(i)];
        ValorCampo& valor = valores[static_cast<std::size_t>(i)];
        bool camb = false;

        ImGui::PushID(i);
        switch (def.tag) {
        case TagTipo::Grupo: {
            if (Widgets::seccion(def.nombre.c_str(), true)) {
                camb = editarGrupo(def.subcampos, valor.como<std::vector<ValorCampo>>());
                Widgets::terminarSeccion();
            }
            break;
        }
        case TagTipo::Grupos: {
            if (Widgets::seccion(def.nombre.c_str(), true)) {
                auto& lista = valor.como<std::vector<std::vector<ValorCampo>>>();
                int eliminar = -1;
                for (int g = 0; g < static_cast<int>(lista.size()); ++g) {
                    ImGui::PushID(g);
                    // ID fijo ("###grupo"): la seccion no se cierra al cambiar de idioma.
                    char tituloGrupo[64];
                    std::snprintf(tituloGrupo, sizeof(tituloGrupo), tr(Texto::GrupoN), g);
                    if (Widgets::seccion((std::string(tituloGrupo) + "###grupo").c_str(), true)) {
                        camb = editarGrupo(def.subcampos, lista[static_cast<std::size_t>(g)]) || camb;
                        if (Widgets::botonAncho(tr(Texto::EliminarGrupo))) eliminar = g;
                        Widgets::terminarSeccion();
                    }
                    ImGui::PopID();
                }
                if (eliminar >= 0) {
                    lista.erase(lista.begin() + eliminar);
                    camb = true;
                }
                if (Widgets::botonAncho(tr(Texto::AgregarGrupo))) {
                    std::vector<ValorCampo> nuevo;
                    for (const DefCampo& sub : def.subcampos) nuevo.push_back(valorPorDefecto(sub));
                    lista.push_back(std::move(nuevo));
                    camb = true;
                }
                Widgets::terminarSeccion();
            }
            break;
        }
        case TagTipo::Enteros:
            camb = editarLista<int>(def.nombre, valor.como<std::vector<int>>(), 0, [](int& dato) {
                ImGui::SetNextItemWidth(Widgets::anchoValor());
                return ImGui::DragInt("##v", &dato, 0.5f);
            });
            break;
        case TagTipo::Flotantes:
            camb = editarLista<float>(def.nombre, valor.como<std::vector<float>>(), 0.0f, [](float& dato) {
                ImGui::SetNextItemWidth(Widgets::anchoValor());
                return ImGui::DragFloat("##v", &dato, 0.05f);
            });
            break;
        case TagTipo::Dobles:
            camb = editarLista<double>(def.nombre, valor.como<std::vector<double>>(), 0.0, [](double& dato) {
                ImGui::SetNextItemWidth(Widgets::anchoValor());
                return ImGui::DragScalar("##v", ImGuiDataType_Double, &dato, 0.01);
            });
            break;
        case TagTipo::Booleanos:
            camb = editarLista<bool>(def.nombre, valor.como<std::vector<bool>>(), false, [](auto&& elemento) {
                bool dato = elemento;
                if (!ImGui::Checkbox("##v", &dato)) return false;
                Widgets::notificarEdicion();
                elemento = dato;
                return true;
            });
            break;
        case TagTipo::Textos:
            camb = editarLista<std::string>(def.nombre, valor.como<std::vector<std::string>>(), std::string(),
                                            [](std::string& texto) {
                                                char buffer[1024];
                                                std::strncpy(buffer, texto.c_str(), sizeof(buffer) - 1);
                                                buffer[sizeof(buffer) - 1] = '\0';
                                                ImGui::SetNextItemWidth(Widgets::anchoValor());
                                                if (!ImGui::InputText("##v", buffer, sizeof(buffer)))
                                                    return false;
                                                texto = buffer;
                                                return true;
                                            });
            break;
        case TagTipo::Vec3s:
            camb = editarLista<vec3>(def.nombre, valor.como<std::vector<vec3>>(), vec3(0.0f, 0.0f, 0.0f),
                                     [](vec3& dato) {
                                         float comp[3] = {dato.x, dato.y, dato.z};
                                         if (!Widgets::campoVector(nullptr, comp, 3)) return false;
                                         dato.x = comp[0];
                                         dato.y = comp[1];
                                         dato.z = comp[2];
                                         return true;
                                     });
            break;
        case TagTipo::Objetos:
            camb = editarLista<std::string>(def.nombre, valor.como<std::vector<std::string>>(), std::string(),
                                            [](std::string& nombre) { return editarReferenciaObjeto(nombre); });
            break;
        case TagTipo::Componente: {
            Widgets::etiqueta(def.nombre.c_str());
            camb = editarReferenciaComponente(valor.como<std::string>(), def.tipoComponente);
            break;
        }
        default: {
            Widgets::etiqueta(def.nombre.c_str());
            camb = editarScalar(valor, &def);
            break;
        }
        }

        if (camb) myScript->escribirCampo(i, valor);  // sincroniza instancia viva
        ImGui::PopID();
    }
}
