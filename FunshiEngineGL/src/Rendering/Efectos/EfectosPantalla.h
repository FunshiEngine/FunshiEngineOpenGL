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
#ifndef EFECTOSPANTALLA_H
#define EFECTOSPANTALLA_H

#include <string>
#include <utility>
#include <vector>

namespace Rendering {

// Estado de los efectos de pantalla del juego (postproceso).
//
// Un efecto es un fragment del proyecto (.frag o .glsl) que lee la imagen ya
// dibujada de la escena y escribe otra. Los scripts lo prenden por la ruta
// del archivo con una intensidad de 0 a 1 y, si quieren, un tiempo para
// llegar a ella (fundido). Los efectos se aplican en el orden en que se
// prendieron.
//
// Esta clase no sabe de GL: solo lleva intensidades, fundidos, parametros y
// tiempos. La pasada que dibuja (PasadaEfectos) la lee cada frame. Asi el
// estado se prueba sin contexto grafico.
class EfectosPantalla {
public:
    struct Efecto {
        // Lo que paso el script (la ruta relativa a los assets).
        std::string nombre;
        // Ruta absoluta del fragment.
        std::string archivo;
        float intensidad = 0.0f;
        float objetivo = 0.0f;
        // Cambio de intensidad por segundo mientras funde (0 = sin fundido).
        float velocidad = 0.0f;
        float parametros[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        // Segundos desde que se prendio (vuelve a 0 si se apago del todo).
        float tiempoEfecto = 0.0f;
        int orden = 0;
        // El fragment no compilo: no se vuelve a intentar cada frame.
        bool fallo = false;
    };

    // Estado del juego en curso (uno para todo el motor, como el audio).
    static EfectosPantalla& global();

    // Lleva el efecto a `intensidad` (0 a 1) en `segundos` (0 = de una vez).
    // Un efecto que no existe se crea; uno con intensidad 0 que termina de
    // apagarse se borra. Devuelve false si el nombre no es un archivo .frag o
    // .glsl. `archivo` es la ruta ya resuelta del fragment (vacia: la ruta es
    // el nombre).
    bool fijar(const std::string& nombre, float intensidad, float segundos,
               const std::string& archivo = std::string());
    // Intensidad actual (0 si no esta prendido).
    float intensidad(const std::string& nombre) const;
    // Cambia uno de los cuatro parametros del efecto (indice 0 a 3). Si el
    // efecto no esta prendido, el valor queda guardado para cuando se prenda.
    bool fijarParametro(const std::string& nombre, int indice, float valor);
    float parametro(const std::string& nombre, int indice) const;
    // Apaga todo de una vez (al detener la partida o cambiar de escena).
    void quitarTodos();

    // Avanza fundidos y tiempos. `dt` en segundos.
    void avanzar(float dt);
    float tiempo() const noexcept { return tiempo_; }

    // Efectos que hay que dibujar este frame, en el orden de la cadena.
    std::vector<const Efecto*> activos() const;
    bool hayActivos() const;
    // El fragment de este efecto no compilo.
    void marcarFallo(const std::string& nombre);
    // El fragment de `archivo` cambio: sus efectos se vuelven a intentar.
    void quitarFallo(const std::string& archivo);

    // El nombre es la ruta de un fragment (.frag o .glsl).
    static bool esArchivo(const std::string& nombre);

private:
    std::vector<Efecto> efectos_;
    // Parametros fijados para efectos que todavia no estan prendidos.
    std::vector<std::pair<std::string, std::vector<float>>> pendientes_;
    float tiempo_ = 0.0f;
    int siguienteOrden_ = 0;

    Efecto* buscar(const std::string& nombre);
    const Efecto* buscar(const std::string& nombre) const;
};

}  // namespace Rendering

#endif  // EFECTOSPANTALLA_H
