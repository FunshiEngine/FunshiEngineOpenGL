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
// Carga de objetos FOB2 v2 (con largo de payload por componente) y v1 (sin
// largo): componentes que leen con AdaptadorFlujo (Transform, Canvas, TextoUI,
// EfectoPantalla) junto a componentes desconocidos, payloads con bytes de mas
// al final o de menos, el TransformOrigin de los hijos y los mismos bytes al
// volver a guardar lo que se cargo. Tambien la validacion del indice de un
// snapshot de Play.
#include "SceneSerializationTestsDetalle.h"

#include "../FunshiEngineGL/src/Objetos/Componentes/Efectos/EfectoPantalla.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Light.h"
#include "../FunshiEngineGL/src/Scenes/GameScene.h"

namespace {

std::string leerBytes(const fs::path& ruta) {
    std::ifstream entrada(ruta, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(entrada)),
                       std::istreambuf_iterator<char>());
}

bool cerca(float a, float b) { return std::fabs(a - b) < 1e-5f; }

template <typename T>
void escribirValor(std::ostream& out, const T& valor) {
    out.write(reinterpret_cast<const char*>(&valor), sizeof(valor));
}

// Escribe un componente con el framing de FOB2 v2: largo del nombre (uint32),
// nombre, largo del payload (uint32) y payload.
template <typename Fn>
void escribirComponenteV2(std::ofstream& out, const std::string& tipo, Fn&& payload) {
    escribirValor(out, static_cast<std::uint32_t>(tipo.size()));
    out.write(tipo.data(), static_cast<std::streamsize>(tipo.size()));
    const std::streampos posTam = out.tellp();
    escribirValor(out, std::uint32_t{0});
    const std::streampos posInicio = out.tellp();
    payload(out);
    const std::streampos posFin = out.tellp();
    out.seekp(posTam);
    escribirValor(out, static_cast<std::uint32_t>(posFin - posInicio));
    out.seekp(posFin);
}

// Componente con el formato v1: largo del nombre (size_t), nombre y payload
// sin largo.
template <typename Fn>
void escribirComponenteV1(std::ofstream& out, const std::string& tipo, Fn&& payload) {
    escribirValor(out, static_cast<std::size_t>(tipo.size()));
    out.write(tipo.data(), static_cast<std::streamsize>(tipo.size()));
    payload(out);
}

void escribirTag(std::ofstream& out, const std::string& tag) {
    escribirValor(out, std::uint32_t{0x31474154u});  // TAG1
    escribirValor(out, std::uint32_t{1u});
    escribirValor(out, static_cast<std::uint32_t>(tag.size()));
    out.write(tag.data(), static_cast<std::streamsize>(tag.size()));
}

void escribirAtributosLocales(std::ofstream& out, int id, const char* nombre) {
    escribirValor(out, std::uint8_t{1});  // activo
    escribirValor(out, static_cast<std::int32_t>(id));
    escribirValor(out, std::int32_t{1});
    char nombreLegacy[GameObject::kLargoNombreLegacy] = {};
    std::strncpy(nombreLegacy, nombre, sizeof(nombreLegacy) - 1);
    out.write(nombreLegacy, sizeof(nombreLegacy));
}

int contarComponentes(GameObject& objeto) {
    ListaDE<Component*>* lista = objeto.getComponents();
    return lista ? lista->tam() : 0;
}

// Un hijo con TransformOrigin y componentes que leen con AdaptadorFlujo se
// guarda, se carga en otro objeto y se vuelve a guardar con los mismos bytes.
void mismosBytesAlVolverAGuardar(const fs::path& base) {
    const fs::path dirA = base / "ida";
    const fs::path dirB = base / "vuelta";
    fs::create_directories(dirA);
    fs::create_directories(dirB);

    SimpleObject padre;
    padre.setId(7000);
    padre.getComponent<Transform>()->setTranslatef(1.0f, 2.0f, 3.0f);

    SimpleObject hijo;
    hijo.setId(7001);
    hijo.setParentEntity(&padre);
    hijo.setName("HijoFob2");
    hijo.setTag("Payload");
    hijo.getComponent<Transform>()->setTranslatef(-4.0f, 0.5f, 9.0f);

    auto color = std::make_unique<Color>();
    color->setColor(0.25f, 0.5f, 0.75f);
    hijo.addComponent(std::move(color));

    auto canvas = std::make_unique<Canvas>();
    canvas->datos().modo = 1;
    canvas->datos().orden = 5;
    canvas->datos().camara = "CamaraUI";
    canvas->datos().distancia = 3.5f;
    hijo.addComponent(std::move(canvas));

    auto texto = std::make_unique<TextoUI>();
    texto->datos().texto = "Hola FOB2";
    texto->datos().tamanoFuente = 31.0f;
    hijo.addComponent(std::move(texto));

    auto efecto = std::make_unique<EfectoPantalla>();
    efecto->datos().orden = 4;
    efecto->datos().intensidad = 0.6f;
    funshi::escena::ParametroEfecto parametro;
    parametro.nombre = "uFuerza";
    parametro.valor[0] = 2.0f;
    efecto->datos().parametros.push_back(parametro);
    hijo.addComponent(std::move(efecto));

    auto luz = std::make_unique<Light>();
    luz->setDiffuse(0.1f, 0.2f, 0.3f);
    hijo.addComponent(std::move(luz));

    CHECK(hijo.saveEntity(dirA.string()), "FOB2: se guarda el hijo con TransformOrigin");
    const std::string bytesIda = leerBytes(dirA / "ObjectN7001.db");

    SimpleObject cargado;
    cargado.setId(7001);
    CHECK(cargado.loadEntity(dirA.string()), "FOB2: se carga el hijo guardado");
    CHECK(contarComponentes(cargado) == contarComponentes(hijo),
          "FOB2: la carga trae los mismos componentes");
    Canvas* canvasLeido = cargado.getComponent<Canvas>();
    TextoUI* textoLeido = cargado.getComponent<TextoUI>();
    EfectoPantalla* efectoLeido = cargado.getComponent<EfectoPantalla>();
    CHECK(canvasLeido && canvasLeido->datos().camara == "CamaraUI" &&
              canvasLeido->datos().orden == 5 &&
              cerca(canvasLeido->datos().distancia, 3.5f),
          "FOB2: el Canvas conserva sus datos");
    CHECK(textoLeido && textoLeido->datos().texto == "Hola FOB2" &&
              cerca(textoLeido->datos().tamanoFuente, 31.0f),
          "FOB2: el TextoUI conserva sus datos");
    CHECK(efectoLeido && efectoLeido->datos().orden == 4 &&
              efectoLeido->datos().parametros.size() == 1 &&
              efectoLeido->datos().parametros[0].nombre == "uFuerza",
          "FOB2: el EfectoPantalla conserva sus datos");
    CHECK(cargado.getTag() == "Payload" &&
              std::string(cargado.getName()) == "HijoFob2",
          "FOB2: tag y nombre se leen despues de los componentes");

    CHECK(cargado.saveEntity(dirB.string()), "FOB2: se vuelve a guardar lo cargado");
    const std::string bytesVuelta = leerBytes(dirB / "ObjectN7001.db");
    CHECK(!bytesIda.empty() && bytesIda == bytesVuelta,
          "FOB2: guardar lo cargado da los mismos bytes");
    hijo.setParentEntity(nullptr);
}

// FOB2 v2 escrito a mano: TransformOrigin y Canvas con bytes de mas al final
// de su payload, componentes desconocidos antes y despues de los que leen con
// AdaptadorFlujo y un Color al final.
void v2ConDesconocidosYPayloadsLargos(const fs::path& base) {
    const fs::path dir = base / "v2";
    fs::create_directories(dir);
    {
        std::ofstream out(dir / "ObjectN7100.db", std::ios::binary | std::ios::trunc);
        escribirValor(out, std::uint32_t{0x32424F46u});  // FOB2
        escribirValor(out, std::uint32_t{2u});
        escribirValor(out, std::uint32_t{0u});

        Transform origen;
        origen.setTranslatef(10.0f, 20.0f, 30.0f);
        escribirValor(out, std::uint8_t{1});
        const std::string nombreOrigen = "TransformOrigin";
        escribirValor(out, static_cast<std::uint32_t>(nombreOrigen.size()));
        out.write(nombreOrigen.data(), static_cast<std::streamsize>(nombreOrigen.size()));
        const std::streampos posTam = out.tellp();
        escribirValor(out, std::uint32_t{0});
        const std::streampos posInicio = out.tellp();
        origen.saveComponent(&out);
        const char relleno[7] = {'r', 'e', 'l', 'l', 'e', 'n', 'o'};
        out.write(relleno, sizeof(relleno));
        const std::streampos posFin = out.tellp();
        out.seekp(posTam);
        escribirValor(out, static_cast<std::uint32_t>(posFin - posInicio));
        out.seekp(posFin);

        escribirAtributosLocales(out, 7100, "ConPayloads");
        escribirValor(out, std::uint32_t{6u});

        Transform local;
        local.setTranslatef(1.5f, -2.5f, 3.5f);
        escribirComponenteV2(out, "Transform",
                             [&](std::ofstream& f) { local.saveComponent(&f); });
        escribirComponenteV2(out, "ComponenteFuturoA", [](std::ofstream& f) {
            const char datos[23] = "TRF2 datos del futuro";
            f.write(datos, sizeof(datos));
        });
        TextoUI texto;
        texto.datos().texto = "Entre desconocidos";
        escribirComponenteV2(out, "TextoUI",
                             [&](std::ofstream& f) { texto.saveComponent(&f); });
        Canvas canvas;
        canvas.datos().orden = 12;
        canvas.datos().camara = "Lejana";
        escribirComponenteV2(out, "Canvas", [&](std::ofstream& f) {
            canvas.saveComponent(&f);
            const char extra[5] = {1, 2, 3, 4, 5};
            f.write(extra, sizeof(extra));
        });
        escribirComponenteV2(out, "ComponenteFuturoB", [](std::ofstream& f) {
            for (std::uint32_t i = 0; i < 64; ++i) escribirValor(f, i);
        });
        Color color;
        color.setColor(0.9f, 0.8f, 0.7f);
        escribirComponenteV2(out, "Color",
                             [&](std::ofstream& f) { color.saveComponent(&f); });
        escribirTag(out, "TrasPayloads");
    }

    SimpleObject objeto;
    objeto.setId(7100);
    CHECK(objeto.loadEntity(dir.string()),
          "FOB2 v2: carga con desconocidos y payloads con bytes de mas");
    Transform* origen = objeto.getOriginTransform();
    CHECK(origen && cerca(origen->getTranslatef()[0], 10.0f) &&
              cerca(origen->getTranslatef()[2], 30.0f),
          "FOB2 v2: el TransformOrigin se lee y su relleno se salta");
    Transform* local = objeto.getComponent<Transform>();
    CHECK(local && cerca(local->getTranslatef()[0], 1.5f) &&
              cerca(local->getTranslatef()[1], -2.5f),
          "FOB2 v2: el Transform local se lee alineado tras el TransformOrigin");
    TextoUI* texto = objeto.getComponent<TextoUI>();
    CHECK(texto && texto->datos().texto == "Entre desconocidos",
          "FOB2 v2: el TextoUI posterior a un desconocido se lee alineado");
    Canvas* canvas = objeto.getComponent<Canvas>();
    CHECK(canvas && canvas->datos().orden == 12 && canvas->datos().camara == "Lejana",
          "FOB2 v2: el Canvas con bytes de mas en su payload se lee");
    Color* color = objeto.getComponent<Color>();
    CHECK(color && cerca(color->getColor()[1], 0.8f),
          "FOB2 v2: el Color tras otro desconocido se lee alineado");
    CHECK(contarComponentes(objeto) == 4,
          "FOB2 v2: los desconocidos no agregan componentes");
    CHECK(objeto.getTag() == "TrasPayloads",
          "FOB2 v2: el tag posterior a los componentes se conserva");
}

// FOB2 v1 (sin cabecera ni largo de payload): TransformOrigin, Transform,
// TextoUI, Color y Canvas leidos del resto del flujo, y el tag al final.
void v1SinLargoSigueCargando(const fs::path& base) {
    const fs::path dir = base / "v1";
    fs::create_directories(dir);
    {
        std::ofstream out(dir / "ObjectN7200.db", std::ios::binary | std::ios::trunc);
        escribirValor(out, std::uint8_t{1});
        const std::string nombreOrigen = "TransformOrigin";
        escribirValor(out, static_cast<std::size_t>(nombreOrigen.size()));
        out.write(nombreOrigen.data(), static_cast<std::streamsize>(nombreOrigen.size()));
        Transform origen;
        origen.setTranslatef(-1.0f, -2.0f, -3.0f);
        origen.saveComponent(&out);

        escribirAtributosLocales(out, 7200, "Legado");
        escribirValor(out, std::size_t{4});
        Transform local;
        local.setTranslatef(4.0f, 5.0f, 6.0f);
        escribirComponenteV1(out, "Transform",
                             [&](std::ofstream& f) { local.saveComponent(&f); });
        TextoUI texto;
        texto.datos().texto = "Formato v1";
        escribirComponenteV1(out, "TextoUI",
                             [&](std::ofstream& f) { texto.saveComponent(&f); });
        Color color;
        color.setColor(0.1f, 0.3f, 0.5f);
        escribirComponenteV1(out, "Color",
                             [&](std::ofstream& f) { color.saveComponent(&f); });
        Canvas canvas;
        canvas.datos().orden = 3;
        escribirComponenteV1(out, "Canvas",
                             [&](std::ofstream& f) { canvas.saveComponent(&f); });
        escribirTag(out, "Antiguo");
    }

    SimpleObject objeto;
    objeto.setId(7200);
    CHECK(objeto.loadEntity(dir.string()), "FOB2 v1: el formato sin largo sigue cargando");
    Transform* origen = objeto.getOriginTransform();
    CHECK(origen && cerca(origen->getTranslatef()[1], -2.0f),
          "FOB2 v1: el TransformOrigin se lee");
    Transform* local = objeto.getComponent<Transform>();
    CHECK(local && cerca(local->getTranslatef()[2], 6.0f),
          "FOB2 v1: el Transform se lee del resto del flujo");
    TextoUI* texto = objeto.getComponent<TextoUI>();
    CHECK(texto && texto->datos().texto == "Formato v1",
          "FOB2 v1: el TextoUI se lee alineado");
    Color* color = objeto.getComponent<Color>();
    CHECK(color && cerca(color->getColor()[2], 0.5f), "FOB2 v1: el Color se lee alineado");
    Canvas* canvas = objeto.getComponent<Canvas>();
    CHECK(canvas && canvas->datos().orden == 3, "FOB2 v1: el Canvas se lee alineado");
    CHECK(contarComponentes(objeto) == 4, "FOB2 v1: se cargan los cuatro componentes");
    CHECK(objeto.getTag() == "Antiguo", "FOB2 v1: el tag final se lee");
}

// FOB2 v2 con el payload de un Canvas mas corto que su bloque: la lectura
// del Canvas no toma bytes del componente siguiente, el Canvas queda con los
// valores por defecto y el componente siguiente se lee alineado.
void v2PayloadCortoNoLeeDelSiguiente(const fs::path& base) {
    const fs::path dir = base / "v2corto";
    fs::create_directories(dir);
    {
        std::ofstream out(dir / "ObjectN7300.db", std::ios::binary | std::ios::trunc);
        escribirValor(out, std::uint32_t{0x32424F46u});  // FOB2
        escribirValor(out, std::uint32_t{2u});
        escribirValor(out, std::uint32_t{0u});
        escribirValor(out, std::uint8_t{0});  // sin TransformOrigin
        escribirAtributosLocales(out, 7300, "PayloadCorto");
        escribirValor(out, std::uint32_t{2u});

        Canvas canvas;
        canvas.datos().orden = 12;
        std::ostringstream completo;
        canvas.saveComponent(&completo);
        const std::string bytesCanvas = completo.str();
        escribirComponenteV2(out, "Canvas", [&](std::ofstream& f) {
            f.write(bytesCanvas.data(),
                    static_cast<std::streamsize>(bytesCanvas.size() - 4));
        });
        Color color;
        color.setColor(0.4f, 0.6f, 0.2f);
        escribirComponenteV2(out, "Color",
                             [&](std::ofstream& f) { color.saveComponent(&f); });
        escribirTag(out, "Corto");
    }

    SimpleObject objeto;
    objeto.setId(7300);
    CHECK(objeto.loadEntity(dir.string()), "FOB2 v2: carga con un payload corto");
    Canvas* canvas = objeto.getComponent<Canvas>();
    CHECK(canvas && canvas->datos().orden == 0,
          "FOB2 v2: un bloque mas largo que su payload no lee del componente "
          "siguiente y queda con los valores por defecto");
    Color* color = objeto.getComponent<Color>();
    CHECK(color && cerca(color->getColor()[1], 0.6f),
          "FOB2 v2: el componente tras un payload corto se lee alineado");
    CHECK(objeto.getTag() == "Corto", "FOB2 v2: el tag tras un payload corto se lee");
}

}  // namespace

void cargaFob2ConComponentesDesconocidos() {
    TempPruebas::CarpetaPrueba carpeta("funshi_fob2_payload_componentes");
    mismosBytesAlVolverAGuardar(carpeta.ruta());
    v2ConDesconocidosYPayloadsLargos(carpeta.ruta());
    v1SinLargoSigueCargando(carpeta.ruta());
    v2PayloadCortoNoLeeDelSiguiente(carpeta.ruta());
}

// Validacion del indice de un snapshot de Play: el indice y cada binario que
// nombra tienen que existir y no estar vacios; las marcas de jerarquia, los
// comentarios y los finales de linea CRLF no cuentan como objetos.
void validacionDelIndiceDeSnapshot() {
    TempPruebas::CarpetaPrueba carpeta("funshi_indice_snapshot");
    const fs::path dirScene = carpeta.ruta() / "Scene";
    fs::create_directories(dirScene);
    const std::string indice = (carpeta.ruta() / "SceneBBDDObjetos.txt").string();
    auto escribir = [](const fs::path& ruta, const std::string& texto) {
        std::ofstream out(ruta, std::ios::binary | std::ios::trunc);
        out << texto;
    };
    escribir(dirScene / "ObjectN1.db", "uno");
    escribir(dirScene / "ObjectN2.db", "dos");

    CHECK(!GameScene::validarIndiceSnapshot(indice, dirScene.string()),
          "snapshot: sin indice no es valido");
    escribir(indice, "");
    CHECK(!GameScene::validarIndiceSnapshot(indice, dirScene.string()),
          "snapshot: un indice vacio no es valido");
    escribir(indice, "# FUNSHI_SCENE_VERSION 2\r\nObjectN1.db\r\n=>\r\nObjectN2.db\r\n<=\r\n");
    CHECK(GameScene::validarIndiceSnapshot(indice, dirScene.string()),
          "snapshot: indice con objetos existentes, marcas y CRLF es valido");
    CHECK(!GameScene::validarIndiceSnapshot(indice, ""),
          "snapshot: sin carpeta de binarios no es valido");
    escribir(indice, "# solo comentarios\n=>\n<=\n");
    CHECK(!GameScene::validarIndiceSnapshot(indice, dirScene.string()),
          "snapshot: un indice sin objetos no es valido");
    escribir(indice, "ObjectN1.db\nObjectN3.db\n");
    CHECK(!GameScene::validarIndiceSnapshot(indice, dirScene.string()),
          "snapshot: un binario que falta invalida el indice");
    escribir(dirScene / "ObjectN3.db", "");
    CHECK(!GameScene::validarIndiceSnapshot(indice, dirScene.string()),
          "snapshot: un binario vacio invalida el indice");
}
