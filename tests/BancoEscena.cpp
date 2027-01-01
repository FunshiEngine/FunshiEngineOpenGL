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

// Banco headless de escena (no es una prueba: no se registra en ctest; la CI
// solo lo compila). Arma escenas sinteticas en un SceneRegistry y mide el costo
// de las consultas por objeto y de las pasadas por cuadro que recorren la
// escena entera, sin ventana ni contexto GL. Compilar en Release:
//   cmake --build <build> --target banco-escena && <build>/banco-escena
//
// Argumentos (todos opcionales):
//   --objetos 1000,5000,20000   cantidades de objetos a medir
//   --profundidades 2,6,12      largo de las cadenas padre->hijo
//   --repeticiones 7            repeticiones por medida (se informa la mediana)
//   --sin-disco                 no mide el guardado ni la carga de escena ni el
//                               snapshot de Play en disco
//   --csv                       salida en CSV en lugar de texto
//
// Escena: cada objeto es un SimpleObject con Transform (lo trae el objeto),
// Color y Sombras; uno de cada tres lleva ademas una Light. Los objetos forman
// cadenas de 'profundidad' niveles que cuelgan de la raiz del registro.
//
// La recoleccion del renderer (SceneRenderer) no se mide aca: es privada de
// SceneRenderer::render y solo se alcanza con la pasada completa (camara,
// gestor de shaders, cielo y grilla), que no se puede aislar con un backend
// falso sin reproducir la pasada entera.

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <functional>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "TempPruebas.h"
#include "../FunshiEngineGL/src/Assets/Mallas/AssetManager.h"
#include "../FunshiEngineGL/src/Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"
#include "../FunshiEngineGL/src/Events/EventBus.h"
#include "../FunshiEngineGL/src/Iluminacion/LightSystem.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Efectos/SocketHueso.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Light.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Transform.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/Color.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Sombras/Sombras.h"
#include "../FunshiEngineGL/src/Objetos/GameObject.h"
#include "../FunshiEngineGL/src/Objetos/SimpleObject.h"
#include "../FunshiEngineGL/src/Scenes/Editor/EditorController.h"
#include "../FunshiEngineGL/src/Scenes/GameScene.h"
#include "../FunshiEngineGL/src/Scenes/Registro/SceneRegistry.h"
#include "../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializer.h"

namespace {

namespace fs = std::filesystem;
using Reloj = std::chrono::steady_clock;

// Destino de los resultados de cada consulta: impide que el compilador
// descarte los recorridos medidos.
volatile std::uintptr_t sumidero = 0;

struct Opciones {
    std::vector<int> objetos{1000, 5000, 20000};
    std::vector<int> profundidades{2, 6, 12};
    int repeticiones = 7;
    bool disco = true;
    bool csv = false;
};

// Resultado de una medida: mediana, minimo y maximo de las repeticiones.
struct Medida {
    std::string nombre;
    std::string unidad;
    double mediana = 0.0;
    double minimo = 0.0;
    double maximo = 0.0;
};

std::vector<int> listaEnteros(const char* texto) {
    std::vector<int> valores;
    std::stringstream entrada(texto);
    std::string parte;
    while (std::getline(entrada, parte, ',')) {
        const int valor = std::atoi(parte.c_str());
        if (valor > 0) valores.push_back(valor);
    }
    return valores;
}

// Campo de texto CSV: entre comillas y con las comillas internas duplicadas.
std::string campoCsv(const std::string& texto) {
    std::string campo = "\"";
    for (char c : texto) {
        if (c == '"') campo += '"';
        campo += c;
    }
    return campo + "\"";
}

void mostrarUso() {
    std::fprintf(stderr,
                 "uso: banco-escena [--objetos 1000,5000,20000] "
                 "[--profundidades 2,6,12] [--repeticiones 7] [--sin-disco] "
                 "[--csv]\n");
}

bool leerOpciones(int argc, char** argv, Opciones& opciones) {
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const bool conValor = i + 1 < argc;
        if (arg == "--objetos" && conValor) {
            opciones.objetos = listaEnteros(argv[++i]);
        } else if (arg == "--profundidades" && conValor) {
            opciones.profundidades = listaEnteros(argv[++i]);
        } else if (arg == "--repeticiones" && conValor) {
            opciones.repeticiones = std::max(1, std::atoi(argv[++i]));
        } else if (arg == "--sin-disco") {
            opciones.disco = false;
        } else if (arg == "--csv") {
            opciones.csv = true;
        } else {
            return false;
        }
    }
    return !opciones.objetos.empty() && !opciones.profundidades.empty();
}

// Corre 'cuerpo' una vez por repeticion y divide el tiempo de cada una por
// 'divisor' (cantidad de llamadas o de pasadas que hizo el cuerpo). Se
// informa la mediana: no la mueven las repeticiones interrumpidas por el
// sistema.
Medida medir(const std::string& nombre, const std::string& unidad, int repeticiones,
             double divisor, const std::function<void()>& cuerpo) {
    double escala = 1.0;
    if (unidad == "us") escala = 1e-3;
    else if (unidad == "ms") escala = 1e-6;
    std::vector<double> tiempos;
    tiempos.reserve(static_cast<std::size_t>(repeticiones));
    for (int r = 0; r < repeticiones; ++r) {
        const auto t0 = Reloj::now();
        cuerpo();
        const double ns =
            std::chrono::duration<double, std::nano>(Reloj::now() - t0).count();
        tiempos.push_back(ns * escala / divisor);
    }
    std::sort(tiempos.begin(), tiempos.end());
    const std::size_t n = tiempos.size();
    Medida medida;
    medida.nombre = nombre;
    medida.unidad = unidad;
    medida.mediana = n % 2 ? tiempos[n / 2] : 0.5 * (tiempos[n / 2 - 1] + tiempos[n / 2]);
    medida.minimo = tiempos.front();
    medida.maximo = tiempos.back();
    return medida;
}

// Mediana, minimo y maximo de tiempos ya medidos.
Medida medidaDe(const std::string& nombre, const std::string& unidad,
                std::vector<double> tiempos) {
    std::sort(tiempos.begin(), tiempos.end());
    const std::size_t n = tiempos.size();
    Medida medida;
    medida.nombre = nombre;
    medida.unidad = unidad;
    if (n == 0) return medida;
    medida.mediana = n % 2 ? tiempos[n / 2] : 0.5 * (tiempos[n / 2 - 1] + tiempos[n / 2]);
    medida.minimo = tiempos.front();
    medida.maximo = tiempos.back();
    return medida;
}

// Escena sintetica dentro de un registro real, con los objetos en el orden en
// que se crearon (el mismo de la vista plana: preorden de cadenas).
struct EscenaSintetica {
    SceneRegistry registro;
    EventBus eventos;
    AssetManager assets;
    EditorController editor{&registro, nullptr, &eventos, &assets};
    std::vector<GameObject*> objetos;
    int luces = 0;

    void construir(int cantidad, int profundidad) {
        objetos.clear();
        objetos.reserve(static_cast<std::size_t>(cantidad));
        luces = 0;
        GameObject* raiz = registro.getRoot();
        registro.iniciarCargaLote();
        for (int i = 0; i < cantidad; ++i) {
            auto objeto = std::make_unique<SimpleObject>();
            std::snprintf(objeto->inputName, sizeof(objeto->inputName), "Objeto %d", i + 1);
            objeto->addComponent(std::make_unique<Color>());
            objeto->addComponent(std::make_unique<Sombras>());
            if (i % 3 == 0) {
                objeto->addComponent(std::make_unique<Light>());
                ++luces;
            }
            // Cadenas de 'profundidad' niveles: el primero de cada cadena
            // cuelga de la raiz y los demas del anterior.
            GameObject* padre = (i % profundidad != 0) ? objetos.back() : raiz;
            GameObject* creado = registro.createObject(std::move(objeto), padre);
            creado->getComponent<Transform>()->setTranslatef(static_cast<float>(i % 7), 1.f, 2.f);
            objetos.push_back(creado);
        }
        registro.finalizarCargaLote();
        registro.refreshGameObjectView();
    }

    // Recorre la vista plana del registro como lo hace la escena por cuadro.
    template <class F>
    void recorrerVista(F&& f) {
        ListaDE<GameObject*>* vista = registro.getGameObjects();
        if (vista->isEmpty()) return;
        Position<GameObject*>* pos = vista->first();
        while (pos && pos->getElement()) {
            f(pos->getElement());
            pos = (pos != vista->last()) ? vista->next(pos) : nullptr;
        }
    }

    // Cuenta los objetos y las luces de la vista (para validar la carga).
    void contar(int& cantidad, int& conLuz) {
        cantidad = 0;
        conLuz = 0;
        recorrerVista([&](GameObject* o) {
            ++cantidad;
            if (o->getComponent<Light>()) ++conLuz;
        });
    }
};

// Pasadas sobre los objetos para que cada repeticion dure lo suficiente como
// para medirla con el reloj (al menos ~objetivo llamadas por repeticion).
int pasadasPara(int cantidad, int objetivo) {
    return std::max(1, objetivo / std::max(1, cantidad));
}

std::vector<Medida> medirEscenario(const Opciones& opciones, int cantidad, int profundidad,
                                   bool& valido) {
    std::vector<Medida> medidas;
    const int reps = opciones.repeticiones;
    EscenaSintetica escena;
    escena.construir(cantidad, profundidad);
    std::vector<GameObject*>& objs = escena.objetos;

    // --- Consultas por objeto (ns por llamada) ---------------------------
    const int pu = pasadasPara(cantidad, 200000);
    const double llamadas = static_cast<double>(pu) * cantidad;
    medidas.push_back(medir("getComponent<Transform> (presente, primero)", "ns", reps, llamadas, [&] {
        for (int p = 0; p < pu; ++p)
            for (GameObject* o : objs) sumidero += reinterpret_cast<std::uintptr_t>(o->getComponent<Transform>());
    }));
    medidas.push_back(medir("getComponent<SocketHueso> (ausente)", "ns", reps, llamadas, [&] {
        for (int p = 0; p < pu; ++p)
            for (GameObject* o : objs) sumidero += reinterpret_cast<std::uintptr_t>(o->getComponent<SocketHueso>());
    }));
    medidas.push_back(medir("getComponentByName(\"Transform\")", "ns", reps, llamadas, [&] {
        for (int p = 0; p < pu; ++p)
            for (GameObject* o : objs)
                sumidero += reinterpret_cast<std::uintptr_t>(o->getComponentByName("Transform"));
    }));
    medidas.push_back(medir("hasComponent(\"Light\")", "ns", reps, llamadas, [&] {
        for (int p = 0; p < pu; ++p)
            for (GameObject* o : objs) sumidero += o->hasComponent("Light") ? 1u : 0u;
    }));
    medidas.push_back(medir("estaActivoEnJerarquia", "ns", reps, llamadas, [&] {
        for (int p = 0; p < pu; ++p)
            for (GameObject* o : objs) sumidero += o->estaActivoEnJerarquia() ? 1u : 0u;
    }));
    medidas.push_back(medir("getGlobalTransform (sin cambios)", "ns", reps, llamadas, [&] {
        for (int p = 0; p < pu; ++p)
            for (GameObject* o : objs) sumidero += reinterpret_cast<std::uintptr_t>(o->getGlobalTransform());
    }));

    // --- Pasadas por cuadro sobre la escena entera (us por pasada) --------
    const int pc = pasadasPara(cantidad, 20000);
    // Pasada completa del transform global con todo invalidado: cada pasada
    // mueve la raiz de cada cadena (alterna entre dos posiciones) y despues
    // pide el global de todos los objetos en el orden de la vista plana.
    std::vector<GameObject*> raicesCadenas;
    for (std::size_t i = 0; i < objs.size(); i += static_cast<std::size_t>(profundidad))
        raicesCadenas.push_back(objs[i]);
    int pasadaGlobal = 0;
    medidas.push_back(medir("getGlobalTransform tras mover las raices", "us", reps, pc, [&] {
        for (int p = 0; p < pc; ++p) {
            const float x = (++pasadaGlobal % 2) ? 0.5f : 0.25f;
            for (GameObject* r : raicesCadenas) r->getComponent<Transform>()->setTranslatef(x, 1.f, 2.f);
            for (GameObject* o : objs) sumidero += reinterpret_cast<std::uintptr_t>(o->getGlobalTransform());
        }
    }));
    // Lo mismo con la pasada en preorden del registro antes de las consultas
    // (como en el cuadro: la pasada y despues los sistemas que leen).
    medidas.push_back(medir("pasada de globales tras mover las raices", "us", reps, pc, [&] {
        for (int p = 0; p < pc; ++p) {
            const float x = (++pasadaGlobal % 2) ? 0.5f : 0.25f;
            for (GameObject* r : raicesCadenas) r->getComponent<Transform>()->setTranslatef(x, 1.f, 2.f);
            escena.registro.actualizarTransformsGlobales();
        }
    }));
    medidas.push_back(medir("pasada de globales + getGlobalTransform", "us", reps, pc, [&] {
        for (int p = 0; p < pc; ++p) {
            const float x = (++pasadaGlobal % 2) ? 0.5f : 0.25f;
            for (GameObject* r : raicesCadenas) r->getComponent<Transform>()->setTranslatef(x, 1.f, 2.f);
            escena.registro.actualizarTransformsGlobales();
            for (GameObject* o : objs) sumidero += reinterpret_cast<std::uintptr_t>(o->getGlobalTransform());
        }
    }));
    escena.registro.actualizarTransformsGlobales();
    medidas.push_back(medir("getGlobalTransform tras la pasada (sin cambios)", "ns", reps, llamadas, [&] {
        for (int p = 0; p < pu; ++p)
            for (GameObject* o : objs) sumidero += reinterpret_cast<std::uintptr_t>(o->getGlobalTransform());
    }));
    medidas.push_back(medir("GameObject::update (toda la escena)", "us", reps, pc, [&] {
        for (int p = 0; p < pc; ++p)
            escena.recorrerVista([](GameObject* o) { o->update(1.0f / 60.0f); });
    }));
    medidas.push_back(medir("buscar luces (vista plana + getComponent)", "us", reps, pc, [&] {
        for (int p = 0; p < pc; ++p) {
            float suma = 0.f;
            escena.recorrerVista([&](GameObject* o) {
                if (o->estaActivoEnJerarquia() && o->getComponent<Light>())
                    suma += o->getComponent<Transform>()->getTranslatef()[0];
            });
            sumidero += static_cast<std::uintptr_t>(suma);
        }
    }));
    LightSystem sistemaLuces;
    std::vector<LightData> datosLuces;
    std::vector<GameObject*> duenosLuces;
    medidas.push_back(medir("LightSystem::collectLights", "us", reps, pc, [&] {
        for (int p = 0; p < pc; ++p) {
            sistemaLuces.collectLights(escena.registro.getGameObjects(), datosLuces, &duenosLuces);
            sumidero += datosLuces.size();
        }
    }));
    if (static_cast<int>(datosLuces.size()) != escena.luces) {
        std::fprintf(stderr, "collectLights devolvio %zu luces y la escena tiene %d\n",
                     datosLuces.size(), escena.luces);
        valido = false;
    }
    // Las mismas pasadas sobre la vista de luces del registro: solo visitan
    // los objetos con Light.
    medidas.push_back(medir("buscar luces (vista por tipo)", "us", reps, pc, [&] {
        for (int p = 0; p < pc; ++p) {
            float suma = 0.f;
            for (const ParComponente& par : escena.registro.vistaComponentes<Light>()) {
                if (par.objeto->estaActivoEnJerarquia())
                    suma += par.objeto->getComponent<Transform>()->getTranslatef()[0];
            }
            sumidero += static_cast<std::uintptr_t>(suma);
        }
    }));
    medidas.push_back(medir("LightSystem::collectLights (registro)", "us", reps, pc, [&] {
        for (int p = 0; p < pc; ++p) {
            sistemaLuces.collectLights(escena.registro, datosLuces, &duenosLuces);
            sumidero += datosLuces.size();
        }
    }));
    // Con la pasada de globales antes, como en el cuadro.
    medidas.push_back(medir("pasada de globales + collectLights (registro)", "us", reps, pc, [&] {
        for (int p = 0; p < pc; ++p) {
            escena.registro.actualizarTransformsGlobales();
            sistemaLuces.collectLights(escena.registro, datosLuces, &duenosLuces);
            sumidero += datosLuces.size();
        }
    }));
    // Reconstruir la vista de luces: cada repeticion agrega y quita un
    // componente de un objeto registrado (lo que invalida las vistas).
    medidas.push_back(medir("alta y baja de componente + vista de luces", "us", reps, pc, [&] {
        for (int p = 0; p < pc; ++p) {
            objs.front()->addComponent(std::make_unique<SocketHueso>());
            objs.front()->deleteComponent(objs.front()->getComponent<SocketHueso>());
            sumidero += escena.registro.vistaComponentes<Light>().size();
        }
    }));
    if (static_cast<int>(datosLuces.size()) != escena.luces) {
        std::fprintf(stderr, "collectLights devolvio %zu luces y la escena tiene %d\n",
                     datosLuces.size(), escena.luces);
        valido = false;
    }

    // Refresco de la vista plana: solo reconstruye tras una mutacion. Cada
    // repeticion agrega un objeto en modo lote (marca la vista sin
    // reconstruirla), mide el refresco que hace finalizarCargaLote y despues
    // quita el objeto fuera de la medida.
    {
        std::vector<double> tiempos;
        GameObject* raiz = escena.registro.getRoot();
        for (int r = 0; r < reps; ++r) {
            escena.registro.iniciarCargaLote();
            GameObject* marca = escena.registro.createObject(std::make_unique<SimpleObject>(), raiz);
            const auto t0 = Reloj::now();
            escena.registro.finalizarCargaLote();
            tiempos.push_back(std::chrono::duration<double, std::micro>(Reloj::now() - t0).count());
            escena.registro.deleteObject(marca);
            escena.registro.refreshGameObjectView();
        }
        std::sort(tiempos.begin(), tiempos.end());
        const std::size_t n = tiempos.size();
        Medida medida;
        medida.nombre = "SceneRegistry::refreshGameObjectView";
        medida.unidad = "us";
        medida.mediana = n % 2 ? tiempos[n / 2] : 0.5 * (tiempos[n / 2 - 1] + tiempos[n / 2]);
        medida.minimo = tiempos.front();
        medida.maximo = tiempos.back();
        medidas.push_back(medida);
    }

    // --- Guardado y carga de escena en una carpeta temporal (ms) -----------
    if (opciones.disco) {
        TempPruebas::CarpetaPrueba carpeta("funshi_banco_escena");
        const fs::path base = carpeta.ruta();
        std::error_code ec;
        fs::create_directories(base / "Scene", ec);
        const std::string prefijo = (base / "Scene").string();
        const std::string pathTxt = (base / "SceneBBDDObjetos.txt").string();
        const std::string semiPath = (base / "Scene").string() + "/";
        SceneSerializer serializador(&escena.registro, &escena.editor, &escena.assets);

        medidas.push_back(medir("SceneSerializer::save", "ms", reps, 1.0,
                                [&] { serializador.save(prefijo); }));
        bool cargaOk = true;
        medidas.push_back(medir("SceneSerializer::load", "ms", reps, 1.0, [&] {
            cargaOk = serializador.load(pathTxt, semiPath) && cargaOk;
        }));
        // La carga reemplaza los objetos: los punteros previos ya no valen.
        objs.clear();
        int cargados = 0;
        int lucesCargadas = 0;
        escena.contar(cargados, lucesCargadas);
        if (!cargaOk || cargados != cantidad || lucesCargadas != escena.luces) {
            std::fprintf(stderr,
                         "la carga no reprodujo la escena: %d objetos (%d luces), "
                         "se esperaban %d (%d)\n",
                         cargados, lucesCargadas, cantidad, escena.luces);
            valido = false;
        }
    }

    // --- Snapshot de Play en disco (ms) -----------------------------------
    // Reproduce lo que hace el editor al entrar en Play, al pulsar Stop o
    // Reset y al terminar: guardar = crear la carpeta temporal, escribir el
    // indice y un ObjectN<id>.db por objeto y validar el indice; restaurar =
    // validar el indice y recargar la escena; retirar = borrar la carpeta.
    if (opciones.disco) {
        std::vector<double> tGuardar, tRestaurar, tRetirar;
        SceneSerializer serializador(&escena.registro, &escena.editor, &escena.assets);
        std::error_code ec;
        fs::path base("/dev/shm");
        if (!fs::is_directory(base, ec) || ec) base = fs::temp_directory_path(ec);
        bool restauradoOk = true;
        for (int r = 0; r < reps; ++r) {
            const fs::path carpeta =
                base / (".funshi-banco-snapshot-" + std::to_string(r));
            fs::remove_all(carpeta, ec);
            const std::string indice = (carpeta / "SceneBBDDObjetos.txt").string();
            const std::string binarios = (carpeta / "Scene").string();

            auto t0 = Reloj::now();
            fs::create_directory(carpeta, ec);
            fs::create_directory(carpeta / "Scene", ec);
            serializador.save(binarios);
            restauradoOk = GameScene::validarIndiceSnapshot(indice, binarios) && restauradoOk;
            tGuardar.push_back(std::chrono::duration<double, std::milli>(Reloj::now() - t0).count());

            t0 = Reloj::now();
            restauradoOk = GameScene::validarIndiceSnapshot(indice, binarios) && restauradoOk;
            restauradoOk = serializador.load(indice, binarios) && restauradoOk;
            tRestaurar.push_back(std::chrono::duration<double, std::milli>(Reloj::now() - t0).count());

            t0 = Reloj::now();
            fs::remove_all(carpeta, ec);
            tRetirar.push_back(std::chrono::duration<double, std::milli>(Reloj::now() - t0).count());
        }
        medidas.push_back(medidaDe("snapshot de Play en disco: guardar", "ms", tGuardar));
        medidas.push_back(medidaDe("snapshot de Play en disco: restaurar", "ms", tRestaurar));
        medidas.push_back(medidaDe("snapshot de Play en disco: retirar", "ms", tRetirar));
        objs.clear();
        int cargados = 0;
        int lucesCargadas = 0;
        escena.contar(cargados, lucesCargadas);
        if (!restauradoOk || cargados != cantidad || lucesCargadas != escena.luces) {
            std::fprintf(stderr,
                         "el snapshot en disco no reprodujo la escena: %d objetos (%d luces), "
                         "se esperaban %d (%d)\n",
                         cargados, lucesCargadas, cantidad, escena.luces);
            valido = false;
        }
    }

    // --- Snapshot de Play en memoria (ms) ---------------------------------
    // Lo que hace el editor desde que el snapshot vive en memoria: guardar =
    // escribir el indice y los FOB2 en memoria y validarlo; restaurar =
    // recargar la escena desde memoria; retirar = soltar la memoria.
    {
        std::vector<double> tGuardar, tRestaurar, tRetirar;
        SceneSerializer serializador(&escena.registro, &escena.editor, &escena.assets);
        bool restauradoOk = true;
        for (int r = 0; r < reps; ++r) {
            SnapshotEscena snapshot;

            auto t0 = Reloj::now();
            serializador.save(snapshot);
            restauradoOk = snapshot.valido() && restauradoOk;
            tGuardar.push_back(std::chrono::duration<double, std::milli>(Reloj::now() - t0).count());

            t0 = Reloj::now();
            restauradoOk = serializador.load(snapshot) && restauradoOk;
            tRestaurar.push_back(std::chrono::duration<double, std::milli>(Reloj::now() - t0).count());

            t0 = Reloj::now();
            snapshot.clear();
            tRetirar.push_back(std::chrono::duration<double, std::milli>(Reloj::now() - t0).count());
        }
        medidas.push_back(medidaDe("snapshot de Play en memoria: guardar", "ms", tGuardar));
        medidas.push_back(medidaDe("snapshot de Play en memoria: restaurar", "ms", tRestaurar));
        medidas.push_back(medidaDe("snapshot de Play en memoria: retirar", "ms", tRetirar));
        objs.clear();
        int cargados = 0;
        int lucesCargadas = 0;
        escena.contar(cargados, lucesCargadas);
        if (!restauradoOk || cargados != cantidad || lucesCargadas != escena.luces) {
            std::fprintf(stderr,
                         "el snapshot en memoria no reprodujo la escena: %d objetos (%d luces), "
                         "se esperaban %d (%d)\n",
                         cargados, lucesCargadas, cantidad, escena.luces);
            valido = false;
        }
    }
    return medidas;
}

}  // namespace

int main(int argc, char** argv) {
    Opciones opciones;
    if (!leerOpciones(argc, argv, opciones)) {
        mostrarUso();
        return 2;
    }
    bool valido = true;
    if (opciones.csv) {
        std::printf("objetos,profundidad,luces,medida,unidad,mediana,minimo,maximo\n");
    } else {
        std::printf("Banco de escena: mediana de %d repeticiones (minimo-maximo)\n",
                    opciones.repeticiones);
    }
    for (int cantidad : opciones.objetos) {
        for (int profundidad : opciones.profundidades) {
            const int luces = (cantidad + 2) / 3;
            const std::vector<Medida> medidas =
                medirEscenario(opciones, cantidad, profundidad, valido);
            if (opciones.csv) {
                for (const Medida& m : medidas)
                    std::printf("%d,%d,%d,%s,%s,%.3f,%.3f,%.3f\n", cantidad, profundidad,
                                luces, campoCsv(m.nombre).c_str(), m.unidad.c_str(), m.mediana,
                                m.minimo, m.maximo);
            } else {
                std::printf("N=%d objetos (%d luces), profundidad=%d, componentes por objeto=3-4\n",
                            cantidad, luces, profundidad);
                for (const Medida& m : medidas)
                    std::printf("  %-44s %10.1f %-2s  (%.1f-%.1f)\n", m.nombre.c_str(),
                                m.mediana, m.unidad.c_str(), m.minimo, m.maximo);
            }
            std::fflush(stdout);
        }
    }
    return valido ? 0 : 1;
}
