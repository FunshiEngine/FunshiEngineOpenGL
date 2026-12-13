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
#include "InspeccionEscenaTestsDetalle.h"

// --- Tipos y version ------------------------------------------------------------

void probarVersion() {
    Contexto ctx;
    const std::vector<std::string> tipos = ctx.api.tiposDeComponente();
    bool tieneTransform = false;
    bool tieneRigidBody = false;
    for (const std::string& tipo : tipos) {
        if (tipo == "Transform") tieneTransform = true;
        if (tipo == "RigidBody") tieneRigidBody = true;
    }
    CHECK(tieneTransform && tieneRigidBody,
          "la API enumera los tipos de componente del catalogo");
    CHECK(ctx.api.version() == MotorInspeccion::versionApiEscena,
          "la version del contrato es la del modulo de inspeccion");
    CHECK(MotorInspeccion::versionApiEscena != MotorScript::versionRuntimeScript,
          "el contrato de inspeccion y el de scripts se versionan por separado");
}

// --- Guardar y cargar ------------------------------------------------------------

void probarGuardarCargar() {
    TempPruebas::CarpetaPrueba carpeta("funshi_inspeccion_tests");
    const fs::path base = carpeta.ruta();

    EventBus events;
    AssetManager assets;
    SceneRegistry escena;
    EditorController editor(&escena, nullptr, &events, &assets);
    SceneSerializer serializer(&escena, &editor, &assets);
    MotorInspeccion::InspeccionEscena api(&escena, &editor, &serializer);

    std::string error;
    int id = -1;
    CHECK(api.crearObjeto("Enemigo", 0, id, error), "se crea el objeto");
    CHECK(api.asignarVariable(id, "Transform", "position", "1 2 3", error),
          "se le mueve");

    const fs::path archivo = base / "escena.db";
    CHECK(api.guardarEscena(archivo.string(), error), "se guarda la escena");
    CHECK(fs::exists(std::string(archivo.string()) + MotorInspeccion::indiceEscena),
          "el indice de la escena existe");
    CHECK(fs::is_directory(archivo),
          "la escena se guarda en una carpeta con un binario por objeto");

    // Recargar en una escena nueva debe recuperar el cambio: si la escritura
    // del transform se desincronizara de la copia que se serializa, el
    // valor guardado seria el viejo.
    SceneRegistry recargada;
    EditorController editorRecarga(&recargada, nullptr, &events, &assets);
    SceneSerializer serializerRecarga(&recargada, &editorRecarga, &assets);
    MotorInspeccion::InspeccionEscena apiRecarga(&recargada, &editorRecarga,
                                                  &serializerRecarga);
    CHECK(apiRecarga.cargarEscena(archivo.string(), error),
          "la escena guardada se puede cargar");
    std::optional<VistaObjeto> vista = apiRecarga.objetoPorId(id);
    CHECK(vista.has_value() && vista->posicionLocal[0] == 1.0f,
          "el objeto recargado conserva la posicion");

    // Una ruta imposible: dentro de un archivo, no de una carpeta.
    const fs::path bloqueo = base / "bloqueo";
    {
        std::ofstream archivo(bloqueo);
        archivo << "bloquea la carpeta";
    }
    CHECK(!api.guardarEscena((bloqueo / "escena").string(), error),
          "guardar en una ruta imposible falla con motivo");
    CHECK(!error.empty(), "el motivo de la ruta imposible se explica");
    CHECK(!api.cargarEscena((base / "no-existe").string(), error),
          "cargar una escena inexistente falla con motivo");
}

void probarEmisorParticulasTexturePath() {
    SceneRegistry scene;
    AssetManager assets;
    EventBus events;
    EditorController editor(&scene, nullptr, &events, &assets);
    MotorInspeccion::InspeccionEscena api(&scene, &editor);

    int id = 0;
    std::string error;
    CHECK(api.crearObjeto("Fuego", 0, id, error), "se crea objeto con emisor");
    CHECK(api.crearComponente(id, "EmisorParticulas", error),
          "se agrega EmisorParticulas");
    CHECK(api.asignarVariable(id, "EmisorParticulas", "texturePath",
                              "Texturas/chispa.png", error),
          "EmisorParticulas expone texturePath en MotorInspeccion");

    std::string valorLeido;
    for (const VistaComponente& c : api.componentesDe(id)) {
        if (c.tipo != "EmisorParticulas") continue;
        for (const MotorInspeccion::VistaVariable& v : c.variables) {
            if (v.nombre == "texturePath") valorLeido = v.valor;
        }
    }
    CHECK(valorLeido == "Texturas/chispa.png",
          "texturePath de EmisorParticulas se lee de vuelta igual");
}

void probarRangosCamara() {
    using MotorInspeccion::CatalogoPropiedades;
    using MotorInspeccion::DefPropiedad;
    const CatalogoPropiedades& catalogo = CatalogoPropiedades::instancia();
    const DefPropiedad* fov = catalogo.buscar("CameraComponent", "fov");
    const DefPropiedad* orto = catalogo.buscar("CameraComponent", "orthoSize");
    const DefPropiedad* pintar = catalogo.buscar("CameraComponent", "pintar");
    CHECK(fov && orto && pintar, "la camara expone fov, orthoSize y pintar");
    if (!fov || !orto || !pintar) return;
    std::string error;
    CHECK(fov->tieneMinimo && fov->tieneMaximo && fov->minimo == 1.0f &&
              fov->maximo == 179.0f && fov->porDefecto == "45",
          "fov declara rango 1..179 y defecto 45");
    CHECK(fov->validar("90", error), "fov 90 es valido");
    CHECK(!fov->validar("0", error) && !error.empty(), "fov 0 se rechaza con motivo");
    CHECK(!fov->validar("200", error), "fov 200 se rechaza");
    CHECK(!fov->validar("nan", error), "fov nan se rechaza");
    CHECK(orto->tieneMinimo && !orto->tieneMaximo && !orto->validar("0", error),
          "orthoSize no admite 0");
    CHECK(pintar->tipo == MotorInspeccion::TipoValor::Booleano && pintar->porDefecto == "false",
          "pintar es booleano y arranca en false");

    SceneRegistry scene;
    AssetManager assets;
    EventBus events;
    EditorController editor(&scene, nullptr, &events, &assets);
    MotorInspeccion::InspeccionEscena api(&scene, &editor);
    int id = 0;
    CHECK(api.crearObjeto("Camara", 0, id, error) &&
              api.crearComponente(id, "CameraComponent", error),
          "se crea un objeto con camara");
    CHECK(!api.asignarVariable(id, "CameraComponent", "fov", "500", error),
          "asignarVariable rechaza un fov fuera de rango");
    CHECK(api.asignarVariable(id, "CameraComponent", "pintar", "true", error) &&
              api.asignarVariable(id, "CameraComponent", "orthoSize", "12", error),
          "pintar y orthoSize se asignan");
    std::string leidoFov, leidoPintar, leidoOrto;
    for (const VistaComponente& c : api.componentesDe(id)) {
        if (c.tipo != "CameraComponent") continue;
        for (const MotorInspeccion::VistaVariable& v : c.variables) {
            if (v.nombre == "fov") leidoFov = v.valor;
            if (v.nombre == "pintar") leidoPintar = v.valor;
            if (v.nombre == "orthoSize") leidoOrto = v.valor;
        }
    }
    CHECK(leidoFov == "45" && leidoPintar == "true" && leidoOrto == "12",
          "el fov rechazado no cambio; pintar y orthoSize se leen de vuelta");
}

// --- Canvas en el espacio -----------------------------------------------------------
void probarCanvasEnElEspacio() {
    using MotorInspeccion::CatalogoPropiedades;
    using MotorInspeccion::DefPropiedad;
    const CatalogoPropiedades& catalogo = CatalogoPropiedades::instancia();
    const DefPropiedad* modo = catalogo.buscar("Canvas", "renderMode");
    const DefPropiedad* ppu = catalogo.buscar("Canvas", "pixelsPerUnit");
    const DefPropiedad* distancia = catalogo.buscar("Canvas", "planeDistance");
    const DefPropiedad* camara = catalogo.buscar("Canvas", "camera");
    CHECK(modo && ppu && distancia && camara,
          "el Canvas expone renderMode, camera, planeDistance y pixelsPerUnit");
    if (!modo || !ppu || !distancia || !camara) return;
    std::string error;
    CHECK(modo->tipo == MotorInspeccion::TipoValor::Enumeracion &&
              modo->porDefecto == "Pantalla" && modo->admitidos.size() == 3,
          "renderMode admite Pantalla, Camara y Mundo");
    CHECK(!ppu->validar("0", error) && !distancia->validar("0", error),
          "pixelsPerUnit y planeDistance no admiten 0");

    SceneRegistry scene;
    AssetManager assets;
    EventBus events;
    EditorController editor(&scene, nullptr, &events, &assets);
    MotorInspeccion::InspeccionEscena api(&scene, &editor);
    int id = 0;
    CHECK(api.crearObjeto("Cartel", 0, id, error) &&
              api.crearComponente(id, "Canvas", error),
          "se crea un objeto con Canvas");
    CHECK(!api.asignarVariable(id, "Canvas", "renderMode", "Holograma", error),
          "un modo desconocido se rechaza");
    CHECK(api.asignarVariable(id, "Canvas", "renderMode", "Mundo", error) &&
              api.asignarVariable(id, "Canvas", "pixelsPerUnit", "50", error) &&
              api.asignarVariable(id, "Canvas", "planeDistance", "3", error) &&
              api.asignarVariable(id, "Canvas", "camera", "CamaraHUD", error),
          "modo, pixeles por unidad, distancia y camara se asignan");
    std::string leidoModo, leidoPpu, leidoDistancia, leidoCamara;
    for (const VistaComponente& c : api.componentesDe(id)) {
        if (c.tipo != "Canvas") continue;
        for (const MotorInspeccion::VistaVariable& v : c.variables) {
            if (v.nombre == "renderMode") leidoModo = v.valor;
            if (v.nombre == "pixelsPerUnit") leidoPpu = v.valor;
            if (v.nombre == "planeDistance") leidoDistancia = v.valor;
            if (v.nombre == "camera") leidoCamara = v.valor;
        }
    }
    CHECK(leidoModo == "Mundo" && leidoPpu == "50" && leidoDistancia == "3" &&
              leidoCamara == "CamaraHUD",
          "los valores del Canvas se leen de vuelta");
}

// --- Propiedades de la escena (id 0) ---------------------------------------------
void probarPropiedadesDeEscena() {
    Contexto ctx;
    std::string error;
    const std::vector<VistaComponente> componentes = ctx.api.componentesDe(0);
    CHECK(componentes.size() == 1 && componentes[0].tipo == "PropiedadesEscena",
          "la escena (id 0) muestra solo sus propiedades");
    bool tieneGravedad = false;
    if (!componentes.empty())
        for (const MotorInspeccion::VistaVariable& v : componentes[0].variables)
            if (v.nombre == "gravity" && v.tipo == "Vec3") tieneGravedad = true;
    CHECK(tieneGravedad, "las propiedades exponen la gravedad como Vec3");

    CHECK(ctx.api.asignarVariable(0, "PropiedadesEscena", "gravity", "0 -3 0", error) &&
              ctx.api.asignarVariable(0, "PropiedadesEscena", "fogEnabled", "true", error) &&
              ctx.api.asignarVariable(0, "PropiedadesEscena", "fogEnd", "40", error),
          "se asignan gravedad, niebla y distancia de la escena");
    const PropiedadesEscena* props = PropiedadesEscenaRaiz::de(&ctx.escena);
    CHECK(props && props->gravedad()[1] == -3.0f && props->nieblaActiva() &&
              props->nieblaFin() == 40.0f,
          "los valores quedan en la raiz");
    ctx.editor.deshacer();
    CHECK(props && props->nieblaFin() != 40.0f,
          "asignar una propiedad de la escena se puede deshacer");
    CHECK(!ctx.api.asignarVariable(0, "Transform", "position", "1 2 3", error) &&
              !error.empty(),
          "la escena no acepta componentes de objeto");
    CHECK(!ctx.api.objetoPorId(0).has_value(),
          "el id 0 sigue sin ser un objeto de la lista");
}

int main() {
    probarTextoValor();
    probarCatalogo();
    probarFiltros();
    probarPosiciones();
    probarMutaciones();
    probarObjetos();
    probarVersion();
    probarGuardarCargar();
    probarEmisorParticulasTexturePath();
    probarRangosCamara();
    probarCanvasEnElEspacio();
    probarPropiedadesDeEscena();

    std::cout << (fallos == 0 ? "OK" : "FALLOS") << ": " << total
              << " comprobaciones" << std::endl;
    return fallos == 0 ? 0 : 1;
}
