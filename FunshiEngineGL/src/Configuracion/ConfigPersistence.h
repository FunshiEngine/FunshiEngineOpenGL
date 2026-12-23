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
#ifndef CONFIG_PERSISTENCE_H
#define CONFIG_PERSISTENCE_H

#include <map>
#include <string>

#include <nlohmann/json.hpp>

#include "ProjectPaths.h"
#include "Apariencia.h"
#include "AtajosTecladoEditor.h"
#include "CamaraEdicion.h"
#include "DimensionProyecto.h"

// Persistencia JSON pura: carga/guarda datos de configuración general y de proyecto.
// Sin estado runtime, sin lógica de migración, sin discovery de proyectos.
class ConfigPersistence {
public:
    struct General {
        int version = 2;
        std::string ultimoProyecto;      // vacío = primer arranque
        std::string idioma = "es"; // codigo de Localizacion
        float sensibilidadCamara = 0.15f;
        float sensibilidadMovimientoCamara = 1.0f;
        float volumenMaestro = 1.0f; // volumen general de efectos (0.0 - 1.0)
        float escalaInterfaz = 0.0f; // 0 = la del monitor; otro valor = factor elegido
        Apariencia apariencia;
        MapaAtajosEditor atajosEditor;
        GestorPerfilesAtajosEditor perfilesAtajos;
        // Mods del motor activos (id -> habilitado). Los mods del proyecto
        // viven en ConfigPersistence::Proyecto, porque el ambito decide que
        // archivo los guarda.
        std::map<std::string, bool> mods;
    };

    struct Proyecto {
        int version = 3;
        bool ventanaCamarasAbierta = false;
        int gizmoOperacion = 7;
        bool gizmoGlobal = false;
        int camaraActivaId = -1;
        // Camara libre del viewport del editor (independiente de la escena).
        CamaraEdicion camaraEdicion;
        // Varias escenas: id de la escena abierta (vacio = la principal) y el
        // estado de las demas por id. camaraActivaId y camaraEdicion de arriba
        // son siempre los de la escena abierta.
        std::string escenaAbierta;
        std::map<std::string, EstadoEscenaEditor> escenas;
        // Dimension del proyecto (2D/3D). Se decide al crear el proyecto y no
        // cambia; un proyecto previo a este campo se lee como 3D.
        DimensionProyecto dimension = DimensionProyecto::TresD;
        // estadoVentanas: WindowName -> abierto. Vive en el propio struct para
        // que guardarProyecto/cargarProyecto manejen el JSON completo: con la
        // serializacion en un metodo aparte, guardarProyecto reescribia el
        // archivo sin el mapa y se perdia el estado de los paneles.
        std::map<std::string, bool> estadoVentanas;
        // Mods activos del proyecto (id -> habilitado): el ambito de cada mod
        // decide en que archivo vive su estado (general o de proyecto).
        std::map<std::string, bool> mods;
    };

    // Escribe JSON en disco, creando directorios padre. Escritura atomica
    // (temporal + rename): un corte a mitad de escritura no corrompe el archivo.
    static void escribirJson(const std::string& ruta, const nlohmann::json& j);

    // Lee JSON de disco; retorna object vacío si falla.
    static nlohmann::json leerJson(const std::string& ruta);

    // CONFIGURACIÓN GENERAL (FunshiEngine-DATA/Configuraciones/Configuracion.json)

    // Carga configuración general. Tolera archivo ausente/corrupto -> defaults.
    static General cargarGeneral(const std::string& ruta = "");

    // Guarda configuración general.
    static void guardarGeneral(const General& g, const std::string& ruta = "");

    // CONFIGURACIÓN DE PROYECTO (<Proyecto>/Memory/ConfiguracionProyecto.json)

    // Carga configuración de proyecto. Tolera archivo ausente/corrupto -> defaults.
    // Si `ruta` vacío, usa ruta canónica del proyecto.
    static Proyecto cargarProyecto(const std::string& nombreProyecto, const std::string& ruta = "");

    // Guarda configuracion de proyecto preservando claves desconocidas de disco.
    static void guardarProyecto(const Proyecto& p, const std::string& nombreProyecto, const std::string& ruta = "");

    // Guarda configuracion de proyecto fusionando sobre el JSON actual de disco
    // solo los campos que cambiaron respecto a `base` (si no es nulo), para
    // evitar sobrescribir ediciones concurrentes hechas fuera del editor.
    static Proyecto guardarProyectoFusionado(const Proyecto& actual, const Proyecto* base,
                                             const std::string& nombreProyecto,
                                             const std::string& ruta = "");

    // Apariencia <-> JSON. Publicos porque los temas guardados usan el mismo
    // formato que la configuracion global.
    static nlohmann::json aparienciaToJson(const Apariencia& a);
    static Apariencia jsonToApariencia(const nlohmann::json& j);

private:
    // Colores personalizados (objeto "colores"): solo los que el usuario fijo.
    // Lo usan tambien los temas guardados, que comparten el mismo formato.
    static nlohmann::json coloresToJson(const Apariencia& a);
    static void jsonAColores(const nlohmann::json& j, Apariencia& a);
};

#endif // CONFIG_PERSISTENCE_H