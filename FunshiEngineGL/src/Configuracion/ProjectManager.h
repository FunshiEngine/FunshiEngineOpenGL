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
#ifndef PROJECT_MANAGER_H
#define PROJECT_MANAGER_H

#include "ProjectPaths.h"

#include <optional>
#include <string>
#include <system_error>
#include <vector>

// Gestiona proyectos: descubrimiento, CRUD, migración de estructura antigua.
// Sin side effects en constructores; toda E/S es explícita.
class ProjectManager {
public:
    struct Proyecto {
        std::string nombre;
        std::string ruta;           // <Proyects>/<nombre>
        std::string rutaSrc;        // <Proyects>/<nombre>/src<nombre>
        bool valido = false;        // true si existe y tiene estructura mínima
    };

    // Asegura estructura base (Proyects/, Configuraciones/, Exportaciones/)
    // y ejecuta migración automática de estructura antigua -> nueva.
    // Idempotente: seguro llamar al arrancar.
    static void asegurarEstructuraBase();

    // Lista proyectos descubiertos en proyectos.json y en Proyects/
    // (solo directorios existentes en disco, deduplicados por nombre).
    static std::vector<Proyecto> descubrirProyectos();

    // Busca proyecto por nombre exacto (consulta proyectos.json y respaldo Proyects/).
    static std::optional<Proyecto> buscarProyecto(const std::string& nombre);

    // Crea un nuevo proyecto con estructura completa en `ubicacionPadre`
    // (si esta vacia, usa ProjectPaths::directorioProyects()) y lo registra en
    // proyectos.json. Devuelve false si nombre invalido o fallo E/S.
    static bool crearProyecto(const std::string& nombre,
                              const std::string& ubicacionPadre = std::string());

    // Crea un proyecto nuevo sin migrar ni alterar un directorio existente.
    // La carpeta se reserva de forma exclusiva en `ubicacionPadre` (o en
    // Proyects/ si esta vacia) y se registra en proyectos.json.
    // Si falla la preparacion, solo intenta retirar las carpetas vacias que creo.
    static bool crearProyectoNuevo(const std::string& nombre,
                                   std::error_code& error,
                                   const std::string& ubicacionPadre = std::string());

    // Renombra proyecto en disco (en su misma carpeta padre):
    // <padre>/<viejo> -> <padre>/<nuevo> (incluye src<viejo> -> src<nuevo>)
    // y actualiza proyectos.json.
    // Devuelve false si origen no existe, destino existe, nombre invalido o fallo E/S.
    static bool renombrarProyecto(const std::string& viejo, const std::string& nuevo);

    // Elimina proyecto completo (recursivo) y lo quita de proyectos.json. Irreversible.
    // Devuelve false si no existe o fallo E/S.
    static bool eliminarProyecto(const std::string& nombre);

    // Quita un proyecto de proyectos.json sin borrar su carpeta del disco.
    static bool desvincularProyecto(const std::string& nombre);

    // Verifica si un proyecto tiene estructura mínima válida.
    static bool esProyectoValido(const std::string& nombre);

    // El recorrido y el renombrado de la migración legacy, con las rutas
    // inyectadas. Igual que ProjectPaths::copiarArbolSiDestinoVacio, se expone
    // para ejercitar la migración headless con carpetas de verdad, sin depender
    // de dónde viva el ejecutable (la raíz es una decisión de proceso, cacheada).
    static void migrarProyectosAntiguosEn(const std::string& base,
                                          const std::string& destino);

private:
    // Migración interna: mueve carpetas sueltas bajo FunshiEngine-DATA/ a Proyects/
    static void migrarProyectosAntiguos();

    // Migración interna: mueve Configuracion.json raíz a Configuraciones/
    static void migrarConfiguracionGlobal();

    // Crea estructura de carpetas para un proyecto (sin validar nombre).
    static bool crearEstructuraProyecto(const std::string& nombre);
};

#endif // PROJECT_MANAGER_H
