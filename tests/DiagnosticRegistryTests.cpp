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
#include <filesystem>
#include <fstream>
#include <iterator>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "TempPruebas.h"
#include "../FunshiEngineGL/src/Diagnosticos/EscritorDiagnosticos.h"
#include "../FunshiEngineGL/src/Diagnosticos/RegistroDiagnosticos.h"
#include "../FunshiEngineGL/src/ExcepcionesCPP/RuntimeException.h"

namespace fs = std::filesystem;

namespace {
int total = 0;
int fallos = 0;

#define CHECK(condicion, mensaje)                                             \
    do {                                                                      \
        ++total;                                                              \
        if (!(condicion)) {                                                   \
            ++fallos;                                                         \
            std::cout << "FALLO: " << mensaje << " (linea " << __LINE__     \
                      << ")" << std::endl;                                   \
        }                                                                     \
    } while (false)

EventoDiagnostico crearEvento(const std::string& mensaje,
                              NivelDiagnostico nivel =
                                  NivelDiagnostico::Informacion) {
    EventoDiagnostico evento;
    evento.nivel = nivel;
    evento.modulo = "Pruebas/Registro";
    evento.mensaje = mensaje;
    evento.proyecto = "ProyectoPrueba";
    return evento;
}

std::string leerTodo(const fs::path& archivo) {
    std::ifstream entrada(archivo, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(entrada),
                       std::istreambuf_iterator<char>());
}

std::vector<std::string> mensajesEn(const fs::path& archivo) {
    std::vector<std::string> mensajes;
    for (const auto& e : RegistroDiagnosticos::leerArchivo(archivo, 1000))
        mensajes.push_back(e.mensaje);
    return mensajes;
}

// Contrato del archivo mientras el registro sigue vivo: cada evento queda en
// disco al volver de registrar (otro lector lo ve sin cerrar el registro), y
// lo que pase con el archivo por fuera (borrarlo, reemplazarlo, agregarle
// lineas) se respeta en el evento siguiente.
void probarEscrituraEnDisco(const fs::path& base) {
    const fs::path carpeta = base / "escritura";
    const fs::path archivo = carpeta / "Diagnosticos" / "diagnosticos.jsonl";
    RegistroDiagnosticos registro(archivo, 50);

    CHECK(registro.registrar(crearEvento("uno")), "el primer evento crea carpeta y archivo");
    CHECK(mensajesEn(archivo) == std::vector<std::string>{"uno"},
          "el evento esta en disco sin cerrar el registro");
    CHECK(registro.registrar(crearEvento("dos")), "el segundo evento se persiste");
    CHECK((mensajesEn(archivo) == std::vector<std::string>{"uno", "dos"}),
          "cada evento se vacia al disco al registrarse");

    // Otro proceso agrega una linea: el evento siguiente va despues de ella.
    {
        std::ofstream extra(archivo, std::ios::app | std::ios::binary);
        extra << "{\"level\":\"info\",\"message\":\"externo\"}\n";
    }
    CHECK(registro.registrar(crearEvento("tres")), "registrar tras una linea externa");
    CHECK((mensajesEn(archivo) == std::vector<std::string>{"uno", "dos", "externo", "tres"}),
          "el evento se agrega al final aunque otro haya escrito en el archivo");

    // El archivo se borra por fuera: el evento siguiente lo vuelve a crear.
    std::error_code ec;
    fs::remove(archivo, ec);
    CHECK(!fs::exists(archivo), "el archivo se borro por fuera");
    CHECK(registro.registrar(crearEvento("cuatro")), "registrar tras borrar el archivo");
    CHECK(mensajesEn(archivo) == std::vector<std::string>{"cuatro"},
          "el evento recrea el archivo borrado");

    // Se borra la carpeta entera: se recrea la carpeta y el archivo.
    fs::remove_all(carpeta, ec);
    CHECK(registro.registrar(crearEvento("cinco")), "registrar tras borrar la carpeta");
    CHECK(mensajesEn(archivo) == std::vector<std::string>{"cinco"},
          "el evento recrea la carpeta y el archivo");

    // El archivo se reemplaza por otro (renombrar encima): el evento va al
    // archivo que esta ahora en la ruta.
    const fs::path reemplazo = carpeta / "Diagnosticos" / "nuevo.jsonl";
    {
        std::ofstream otro(reemplazo, std::ios::binary);
        otro << "{\"level\":\"info\",\"message\":\"reemplazo\"}\n";
    }
    fs::rename(reemplazo, archivo, ec);
    CHECK(!ec, "el archivo se reemplazo por fuera");
    CHECK(registro.registrar(crearEvento("seis")), "registrar tras reemplazar el archivo");
    CHECK((mensajesEn(archivo) == std::vector<std::string>{"reemplazo", "seis"}),
          "el evento va al archivo que ocupa la ruta");

    // El archivo se trunca por fuera: el evento siguiente queda solo.
    { std::ofstream vaciar(archivo, std::ios::binary | std::ios::trunc); }
    CHECK(registro.registrar(crearEvento("siete")), "registrar tras truncar por fuera");
    CHECK(leerTodo(archivo).find("siete") != std::string::npos &&
              mensajesEn(archivo) == std::vector<std::string>{"siete"},
          "tras truncar por fuera el archivo tiene solo el evento nuevo");

    // limpiarTodo y insertarAntes reescriben el archivo; lo que se registra
    // despues se agrega a lo que dejaron.
    CHECK(registro.limpiarTodo(), "limpiarTodo trunca el archivo");
    CHECK(leerTodo(archivo).empty(), "el archivo queda vacio tras limpiarTodo");
    CHECK(registro.registrar(crearEvento("ocho")), "registrar tras limpiarTodo");
    CHECK(mensajesEn(archivo) == std::vector<std::string>{"ocho"},
          "tras limpiarTodo el archivo tiene solo el evento nuevo");
    CHECK(registro.insertarAntes({crearEvento("previo")}), "insertarAntes reescribe");
    CHECK((mensajesEn(archivo) == std::vector<std::string>{"previo", "ocho"}),
          "insertarAntes deja el archivo en el orden de la memoria");
    CHECK(registro.registrar(crearEvento("nueve")), "registrar tras insertarAntes");
    CHECK((mensajesEn(archivo) == std::vector<std::string>{"previo", "ocho", "nueve"}),
          "tras insertarAntes el evento nuevo va al final");

    // Cambiar de archivo: lo nuevo va al otro archivo y el anterior no se toca.
    const fs::path otroArchivo = carpeta / "Otro" / "diagnosticos.jsonl";
    const std::string antesDeCambiar = leerTodo(archivo);
    registro.cambiarArchivo(otroArchivo, "Otro");
    CHECK(registro.registrar(crearEvento("diez")), "registrar tras cambiar de archivo");
    CHECK(mensajesEn(otroArchivo) == std::vector<std::string>{"diez"},
          "tras cambiar de archivo el evento va al archivo nuevo");
    CHECK(leerTodo(archivo) == antesDeCambiar, "el archivo anterior queda como estaba");
    registro.cambiarArchivo(archivo, "Alfa");
    CHECK(registro.registrar(crearEvento("once")), "registrar al volver al archivo");
    CHECK((mensajesEn(archivo) == std::vector<std::string>{"previo", "ocho", "nueve", "once"}),
          "al volver al archivo anterior se sigue agregando al final");
    CHECK(mensajesEn(otroArchivo) == std::vector<std::string>{"diez"},
          "el otro archivo no recibe eventos tras volver");

    // Una carpeta imposible (su padre es un archivo): registrar devuelve false
    // y el evento queda en memoria.
    const fs::path bloqueo = carpeta / "bloqueo";
    { std::ofstream archivoBloqueo(bloqueo, std::ios::binary); archivoBloqueo << "x"; }
    RegistroDiagnosticos imposible(bloqueo / "Diagnosticos" / "diagnosticos.jsonl", 5);
    CHECK(!imposible.registrar(crearEvento("sin disco")),
          "registrar devuelve false si no se puede crear la carpeta");
    CHECK(imposible.ultimos(1).size() == 1 && imposible.ultimos(1)[0].mensaje == "sin disco",
          "el evento queda en memoria aunque no se pueda escribir");
    CHECK(!imposible.limpiarTodo(), "limpiarTodo devuelve false sin carpeta posible");
}

// El escritor deja los mismos bytes en disco con el archivo abierto entre
// escrituras o abriendo en cada una; el modo persistente abre una sola vez
// mientras la ruta siga nombrando el mismo archivo.
void probarEscritor(const fs::path& base, bool persistente) {
    const std::string modo = persistente ? " (persistente)" : " (por escritura)";
    const fs::path carpeta = base / (persistente ? "escritor_p" : "escritor_e");
    const fs::path archivo = carpeta / "sub" / "log.jsonl";
    EscritorDiagnosticos escritor(persistente);
    const bool abreUnaVez = escritor.persistente();
    CHECK(escritor.persistente() ==
              (persistente && EscritorDiagnosticos::kPersistenteDisponible),
          "el modo persistente depende de la plataforma" + modo);

    for (int i = 0; i < 100; ++i) {
        CHECK(escritor.agregar(archivo, "linea " + std::to_string(i) + "\n"),
              "agregar escribe la linea" + modo);
    }
    std::string esperado;
    for (int i = 0; i < 100; ++i) esperado += "linea " + std::to_string(i) + "\n";
    CHECK(leerTodo(archivo) == esperado, "las lineas quedan en disco en orden" + modo);
    CHECK(escritor.aperturas() == (abreUnaVez ? 1u : 100u),
          "aperturas del archivo para 100 escrituras" + modo);
    CHECK(escritor.abierto() == abreUnaVez, "el archivo queda abierto solo en modo persistente" + modo);

    std::error_code ec;
    fs::remove(archivo, ec);
    CHECK(escritor.agregar(archivo, "tras borrar\n") &&
              leerTodo(archivo) == "tras borrar\n",
          "tras borrar el archivo la escritura lo recrea" + modo);
    CHECK(escritor.aperturas() == (abreUnaVez ? 2u : 101u),
          "borrar el archivo obliga a reabrirlo" + modo);

    CHECK(escritor.reemplazar(archivo, "a\nb\n") && leerTodo(archivo) == "a\nb\n",
          "reemplazar trunca y escribe" + modo);
    CHECK(escritor.agregar(archivo, "c\n") && leerTodo(archivo) == "a\nb\nc\n",
          "agregar tras reemplazar sigue al final" + modo);
    CHECK(escritor.reemplazar(archivo, std::string()) && leerTodo(archivo).empty(),
          "reemplazar con nada deja el archivo vacio" + modo);

    const fs::path otro = carpeta / "otro.jsonl";
    CHECK(escritor.agregar(otro, "x\n") && leerTodo(otro) == "x\n" && leerTodo(archivo).empty(),
          "cambiar de ruta escribe en el archivo nuevo" + modo);
    escritor.cerrar();
    CHECK(!escritor.abierto(), "cerrar suelta el archivo" + modo);
    CHECK(escritor.agregar(otro, "y\n") && leerTodo(otro) == "x\ny\n",
          "tras cerrar la escritura reabre y agrega" + modo);
}
}  // namespace

int main() {
    TempPruebas::CarpetaPrueba carpeta("funshi_diagnosticos_tests");
    const fs::path archivo = carpeta.ruta() / "diagnosticos.jsonl";

    {
        RegistroDiagnosticos registro(carpeta.ruta() / "resumen.jsonl", 10);
        RegistroDiagnosticos::Resumen vacio = registro.resumen();
        CHECK(!vacio.hayUltimo && vacio.errores == 0 && vacio.advertencias == 0,
              "sin eventos el resumen esta vacio");
        registro.registrar(crearEvento("aviso", NivelDiagnostico::Advertencia));
        registro.registrar(crearEvento("falla", NivelDiagnostico::Error));
        registro.registrar(crearEvento("grave", NivelDiagnostico::Critico));
        registro.registrar(crearEvento("dato", NivelDiagnostico::Informacion));
        const RegistroDiagnosticos::Resumen r = registro.resumen();
        CHECK(r.errores == 2, "el resumen cuenta errores y criticos juntos");
        CHECK(r.advertencias == 1, "el resumen cuenta las advertencias");
        CHECK(r.hayUltimo && r.ultimo.mensaje == "dato",
              "el resumen trae el ultimo evento");
    }

    {
        RegistroDiagnosticos registro(archivo, 3);
        CHECK(registro.ultimos().empty(),
              "el registro nuevo empieza sin eventos");

        const std::vector<NivelDiagnostico> niveles = {
            NivelDiagnostico::Depuracion, NivelDiagnostico::Informacion,
            NivelDiagnostico::Advertencia, NivelDiagnostico::Error,
            NivelDiagnostico::Critico};
        const std::vector<std::string> nombres = {
            "debug", "info", "warning", "error", "critical"};
        for (std::size_t i = 0; i < niveles.size(); ++i) {
            CHECK(RegistroDiagnosticos::nombreNivel(niveles[i]) == nombres[i],
                  "el nivel tiene una etiqueta estable");
        }

        CHECK(registro.registrar(crearEvento("primero",
                                               NivelDiagnostico::Advertencia)),
              "el evento se persiste");
        CHECK(registro.registrar(crearEvento("segundo",
                                               NivelDiagnostico::Error)),
              "el segundo evento se persiste");
        const auto enMemoria = registro.ultimos(10);
        CHECK(enMemoria.size() == 2, "ultimos devuelve los eventos disponibles");
        CHECK(enMemoria[0].modulo == "Pruebas/Registro" &&
                  enMemoria[0].proyecto == "ProyectoPrueba" &&
                  enMemoria[0].mensaje == "primero" &&
                  enMemoria[0].nivel == NivelDiagnostico::Advertencia,
              "el evento conserva módulo, proyecto, mensaje y nivel");
        CHECK(!enMemoria[0].fechaUtc.empty(), "el evento recibe timestamp UTC");
        CHECK(registro.ultimos(0).empty(), "un límite cero no devuelve eventos");
    }

    const auto persistidos = RegistroDiagnosticos::leerArchivo(archivo, 10);
    CHECK(persistidos.size() == 2, "el historial JSONL se vuelve a leer");
    CHECK(persistidos.size() == 2 &&
              persistidos[0].nivel == NivelDiagnostico::Advertencia &&
              persistidos[0].modulo == "Pruebas/Registro" &&
              persistidos[0].proyecto == "ProyectoPrueba" &&
              persistidos[0].mensaje == "primero",
          "JSONL conserva los campos estructurados");
    CHECK(RegistroDiagnosticos::leerArchivo(archivo, 1).size() == 1 &&
              RegistroDiagnosticos::leerArchivo(archivo, 1)[0].mensaje ==
                  "segundo",
          "la lectura limita el historial desde el evento más reciente");

    const fs::path archivoRetencion = carpeta.ruta() / "retencion.jsonl";
    {
        RegistroDiagnosticos registro(archivoRetencion, 2);
        CHECK(registro.registrar(crearEvento("uno")),
              "se persiste el primer evento de retención");
        CHECK(registro.registrar(crearEvento("dos")),
              "se persiste el segundo evento de retención");
        CHECK(registro.registrar(crearEvento("tres")),
              "se persiste el tercer evento de retención");
        const auto recientes = registro.ultimos(10);
        CHECK(recientes.size() == 2 && recientes[0].mensaje == "dos" &&
                  recientes[1].mensaje == "tres",
              "la memoria conserva solo los eventos más recientes");
    }
    CHECK(RegistroDiagnosticos::leerArchivo(archivoRetencion, 10).size() == 3,
          "la retención en memoria no borra el historial persistido");

    const fs::path archivoPublicadores = carpeta.ruta() / "publicadores.jsonl";
    RegistroDiagnosticos registro(archivoPublicadores, 20);
    RuntimeException excepcion("fallo de carga", "AssetLoadException");
    registrarExcepcionDiagnostica(registro, "Assets/Modelo", excepcion,
                                  NivelDiagnostico::Error, "malla: nave");
    registrarExcepcionDiagnostica(registro, "Assets/Modelo", excepcion,
                                  NivelDiagnostico::Error, "malla: nave");
    auto eventos = registro.ultimos(10);
    CHECK(eventos.size() == 1, "la misma excepción se deduplica por clave");
    CHECK(eventos.size() == 1 && eventos[0].modulo == "Assets/Modelo" &&
              eventos[0].tipoExcepcion == "AssetLoadException" &&
              eventos[0].mensaje == "fallo de carga" &&
              eventos[0].nivel == NivelDiagnostico::Error,
          "el publicador conserva contexto y tipo de RuntimeException");

    registrarExcepcionDiagnostica(registro, "Scripts/Compilacion",
                                  std::runtime_error("compilador no disponible"),
                                  NivelDiagnostico::Advertencia, "script:1");
    registrarFalloDiagnostico(registro, "Scenes/Load", "SCENE_CORRUPT",
                              "La escena está truncada",
                              NivelDiagnostico::Error);
    registrarFalloDiagnostico(registro, "Scenes/Load", "SCENE_CORRUPT",
                              "La escena está truncada",
                              NivelDiagnostico::Error);
    eventos = registro.ultimos(10);
    CHECK(eventos.size() == 3,
          "los publicadores agregan cada fallo distinto una sola vez");
    CHECK(eventos.size() == 3 && eventos[1].modulo == "Scripts/Compilacion" &&
              eventos[1].nivel == NivelDiagnostico::Advertencia &&
              !eventos[1].tipoExcepcion.empty(),
          "una excepción estándar conserva módulo y nivel");
    CHECK(eventos.size() == 3 && eventos[2].modulo == "Scenes/Load" &&
              eventos[2].tipoExcepcion == "SCENE_CORRUPT" &&
              eventos[2].mensaje == "La escena está truncada",
          "un fallo sin excepción conserva el código y el mensaje");
    CHECK(RegistroDiagnosticos::leerArchivo(archivoPublicadores, 10).size() == 3,
          "los publicadores escriben sus eventos en JSONL");

    // Un log por proyecto: al cambiar de archivo se recargan los eventos de
    // ese archivo y los nuevos se anotan con el proyecto activo.
    {
        const fs::path archivoA = carpeta.ruta() / "Alfa" / "diagnosticos.jsonl";
        const fs::path archivoB = carpeta.ruta() / "Beta" / "diagnosticos.jsonl";
        RegistroDiagnosticos registro(archivoA, 50);
        EventoDiagnostico enAlfa;
        enAlfa.nivel = NivelDiagnostico::Informacion;
        enAlfa.modulo = "Pruebas";
        enAlfa.mensaje = "evento de Alfa";
        registro.registrar(enAlfa);

        registro.cambiarArchivo(archivoB, "Beta");
        CHECK(registro.ultimos().empty(), "el log del otro proyecto no muestra eventos ajenos");
        EventoDiagnostico enBeta = enAlfa;
        enBeta.mensaje = "evento de Beta";
        registro.registrar(enBeta);
        const auto deBeta = RegistroDiagnosticos::leerArchivo(archivoB, 10);
        CHECK(deBeta.size() == 1 && deBeta[0].proyecto == "Beta",
              "el evento nuevo va al archivo del proyecto y se anota con su nombre");

        registro.cambiarArchivo(archivoA, "Alfa");
        const auto deAlfa = registro.ultimos();
        CHECK(deAlfa.size() == 1 && deAlfa[0].mensaje == "evento de Alfa",
              "al volver al proyecto se recarga solo su log");
        CHECK(registro.proyecto() == "Alfa", "el registro sabe de que proyecto es el log");

        const fs::path deJuego = RegistroDiagnosticos::archivoDeProyecto("Juego");
        CHECK(deJuego.filename() == "diagnosticos.jsonl" &&
                  deJuego.parent_path().filename() == "Diagnosticos" &&
                  deJuego.parent_path().parent_path().filename() == "Memory",
              "el log de un proyecto vive en su carpeta Memory/Diagnosticos");
        CHECK(RegistroDiagnosticos::archivoDeProyecto("") == RegistroDiagnosticos::archivoPorDefecto(),
              "sin proyecto se usa el log global");

        // La revision avanza en cada mutacion del registro (registrar, limpiar, cambiarArchivo).
        const std::uint64_t rev0 = registro.revision();
        registro.registrar(enAlfa);
        const std::uint64_t rev1 = registro.revision();
        CHECK(rev1 > rev0, "registrar avanza la revision del registro");
        registro.limpiarTodo();
        const std::uint64_t rev2 = registro.revision();
        CHECK(rev2 > rev1, "limpiarTodo avanza la revision del registro");
    }

    // Lectura de un historial largo con líneas vacías y truncadas: se ignoran
    // las líneas que no son JSON, se conservan los últimos `limite` eventos en
    // el orden del archivo y el archivo no se reescribe al leerlo.
    {
        const fs::path archivoLargo = carpeta.ruta() / "largo.jsonl";
        {
            RegistroDiagnosticos registro(archivoLargo, 500);
            for (int i = 0; i < 40; ++i) {
                registro.registrar(crearEvento("evento " + std::to_string(i)));
            }
        }
        {
            std::ofstream extra(archivoLargo, std::ios::app | std::ios::binary);
            extra << "\n{\"timestamp\":\"2026-01-01T00:00:00.000Z\",\"level\":\"error\"\n";
            extra << "{\"level\":\"warning\",\"module\":\"Final\",\"message\":\"ultimo\"}\n";
            extra << "{\"level\":\"info\",\"mess";
        }
        std::string antes;
        {
            std::ifstream entrada(archivoLargo, std::ios::binary);
            antes.assign(std::istreambuf_iterator<char>(entrada),
                         std::istreambuf_iterator<char>());
        }

        const auto cinco = RegistroDiagnosticos::leerArchivo(archivoLargo, 5);
        CHECK(cinco.size() == 5, "la lectura acotada devuelve el tope pedido");
        CHECK(cinco.size() == 5 && cinco[0].mensaje == "evento 36" &&
                  cinco[1].mensaje == "evento 37" &&
                  cinco[2].mensaje == "evento 38" &&
                  cinco[3].mensaje == "evento 39" &&
                  cinco[4].mensaje == "ultimo" &&
                  cinco[4].modulo == "Final" &&
                  cinco[4].nivel == NivelDiagnostico::Advertencia,
              "la lectura acotada conserva los últimos eventos en orden y "
              "salta las líneas truncadas");
        const auto todosLeidos = RegistroDiagnosticos::leerArchivo(archivoLargo, 1000);
        CHECK(todosLeidos.size() == 41 && todosLeidos.front().mensaje == "evento 0",
              "sin tope alcanzado se leen todas las líneas válidas");
        CHECK(RegistroDiagnosticos::leerArchivo(archivoLargo, 1).size() == 1 &&
                  RegistroDiagnosticos::leerArchivo(archivoLargo, 1)[0].mensaje ==
                      "ultimo",
              "con tope uno queda solo el evento más reciente");

        RegistroDiagnosticos recargado(archivoLargo, 3);
        const auto enMemoria = recargado.todos();
        CHECK(enMemoria.size() == 3 && enMemoria[0].mensaje == "evento 38" &&
                  enMemoria[2].mensaje == "ultimo",
              "el registro arranca con los últimos eventos del archivo");
        std::string despues;
        {
            std::ifstream entrada(archivoLargo, std::ios::binary);
            despues.assign(std::istreambuf_iterator<char>(entrada),
                           std::istreambuf_iterator<char>());
        }
        CHECK(antes == despues, "leer el historial no modifica el archivo");

        // insertarAntes antepone los eventos, respeta el tope en memoria
        // descartando los más viejos y reescribe el archivo con lo que queda.
        std::vector<EventoDiagnostico> previos = {crearEvento("previo 1"),
                                                  crearEvento("previo 2")};
        CHECK(recargado.insertarAntes(std::move(previos)),
              "insertarAntes reescribe el archivo");
        const auto tras = recargado.todos();
        CHECK(tras.size() == 3 && tras[0].mensaje == "evento 38" &&
                  tras[1].mensaje == "evento 39" && tras[2].mensaje == "ultimo",
              "insertarAntes antepone y recorta desde el más viejo");
        const auto releidos = RegistroDiagnosticos::leerArchivo(archivoLargo, 10);
        CHECK(releidos.size() == 3 && releidos[0].mensaje == "evento 38" &&
                  releidos[2].mensaje == "ultimo",
              "el archivo reescrito tiene los eventos que quedan en memoria");
        CHECK(recargado.registrar(crearEvento("nuevo")) &&
                  recargado.ultimos(2).size() == 2 &&
                  recargado.ultimos(2)[0].mensaje == "ultimo" &&
                  recargado.ultimos(2)[1].mensaje == "nuevo",
              "registrar tras insertarAntes agrega al final y recorta al tope");
        {
            RegistroDiagnosticos amplio(carpeta.ruta() / "amplio.jsonl", 10);
            amplio.registrar(crearEvento("a"));
            amplio.registrar(crearEvento("b"));
            CHECK(amplio.insertarAntes({crearEvento("p1"), crearEvento("p2")}),
                  "insertarAntes sin recorte reescribe el archivo");
            const auto orden = amplio.todos();
            CHECK(orden.size() == 4 && orden[0].mensaje == "p1" &&
                      orden[1].mensaje == "p2" && orden[2].mensaje == "a" &&
                      orden[3].mensaje == "b",
                  "insertarAntes sin recorte deja los previos delante");
        }
        const auto resumen = recargado.resumen();
        CHECK(resumen.hayUltimo && resumen.ultimo.mensaje == "nuevo" &&
                  resumen.advertencias == 1,
              "el resumen recorre los eventos que quedan en memoria");
    }

    probarEscrituraEnDisco(carpeta.ruta());
    probarEscritor(carpeta.ruta(), true);
    probarEscritor(carpeta.ruta(), false);

    std::cout << (fallos == 0 ? "OK" : "FALLOS") << ": " << total
              << " comprobaciones" << std::endl;
    return fallos == 0 ? 0 : 1;
}
