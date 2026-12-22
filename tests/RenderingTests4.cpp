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
#include "RenderingTestsDetalle.h"

#include "../FunshiEngineGL/src/Rendering/Escena/ProyeccionCamara.h"
#include "../FunshiEngineGL/src/Rendering/Escena/ResaltadoSeleccion.h"

// Resaltado de la seleccion: parametros desde la apariencia y la escala de la
// interfaz, curvas del borde y de la linea de la parte tapada, y la
// comparacion de profundidad que decide que parte del objeto se ve.

namespace {

// Proyecciones de glm (col-major) armadas a mano para no depender de glm.
void perspectiva(float fovY, float aspecto, float cerca, float lejos, float m[16]) {
    for (int i = 0; i < 16; ++i) m[i] = 0.0f;
    const float f = 1.0f / std::tan(fovY * 0.5f);
    m[0] = f / aspecto;
    m[5] = f;
    m[10] = -(lejos + cerca) / (lejos - cerca);
    m[11] = -1.0f;
    m[14] = -2.0f * lejos * cerca / (lejos - cerca);
}

void ortografica(float lado, float cerca, float lejos, float m[16]) {
    for (int i = 0; i < 16; ++i) m[i] = 0.0f;
    m[0] = 1.0f / lado;
    m[5] = 1.0f / lado;
    m[10] = -2.0f / (lejos - cerca);
    m[14] = -(lejos + cerca) / (lejos - cerca);
    m[15] = 1.0f;
}

// Profundidad del z-buffer ([0, 1]) de un punto a "distancia" de la camara.
float profundidad(const float m[16], float distancia) {
    const float z = -distancia;
    const float clipZ = m[10] * z + m[14];
    const float clipW = m[11] * z + m[15];
    return (clipZ / clipW) * 0.5f + 0.5f;
}

}  // namespace

void testResaltadoResolver() {
    using namespace ResaltadoSeleccion;
    const Parametros base = resolver(nullptr, 1.0f);
    CHECK(cerca(base.nucleo, kNucleo) && cerca(base.caida, kCaida),
          "a escala 1 el borde usa los anchos de referencia");
    CHECK(base.radio == 5, "a escala 1 los shaders recorren 5 pixeles");

    Apariencia ap;
    ap.acento[0] = 0.9f;
    ap.acento[1] = 0.2f;
    ap.acento[2] = 0.1f;
    const Parametros conAcento = resolver(&ap, 1.0f);
    CHECK(cerca(conAcento.color[0], 0.9f) && cerca(conAcento.color[1], 0.2f) &&
              cerca(conAcento.color[2], 0.1f),
          "el borde toma el color de acento de la interfaz");

    ap.resaltado.fijar(0.1f, 0.8f, 0.3f);
    const Parametros conPropio = resolver(&ap, 1.0f);
    CHECK(cerca(conPropio.color[0], 0.1f) && cerca(conPropio.color[1], 0.8f) &&
              cerca(conPropio.color[2], 0.3f),
          "con un color de resaltado personalizado el borde usa ese y no el acento");

    ap.blancoYNegro = true;
    ap.temaClaro = false;
    const Parametros bnOscuro = resolver(&ap, 1.0f);
    CHECK(cerca(bnOscuro.color[0], 1.0f) && cerca(bnOscuro.color[2], 1.0f),
          "en blanco y negro con tema oscuro el borde es blanco");
    ap.temaClaro = true;
    const Parametros bnClaro = resolver(&ap, 1.0f);
    CHECK(cerca(bnClaro.color[0], 0.0f) && cerca(bnClaro.color[1], 0.0f),
          "en blanco y negro con tema claro el borde es negro");

    const Parametros doble = resolver(nullptr, 2.0f);
    CHECK(cerca(doble.nucleo, 2.0f * kNucleo) &&
              cerca(doble.caida, 2.0f * kCaida) &&
              cerca(doble.grosorOculto, 2.0f * kGrosorOculto),
          "a escala 2 el borde mide el doble");
    CHECK(doble.radio == 9, "a escala 2 los shaders recorren 9 pixeles");

    const Parametros enorme = resolver(nullptr, 50.0f);
    CHECK(cerca(enorme.nucleo, kEscalaMaxima * kNucleo),
          "la escala se acota al maximo");
    CHECK(enorme.radio <= kRadioMaximo, "el radio nunca pasa el maximo");
    const Parametros rota = resolver(nullptr, std::nanf(""));
    CHECK(cerca(rota.nucleo, kNucleo), "una escala no finita cae a 1");

    Apariencia corrupta;
    corrupta.acento[0] = std::nanf("");
    corrupta.acento[1] = 3.0f;
    const Parametros limpio = resolver(&corrupta, 1.0f);
    CHECK(std::isfinite(limpio.color[0]) && limpio.color[1] <= 1.0f,
          "un acento corrupto no llega al shader");
}

void testResaltadoAlfaHalo() {
    using namespace ResaltadoSeleccion;
    const Parametros p = resolver(nullptr, 1.0f);
    CHECK(cerca(alfaHalo(1.0f, p), 1.0f), "pegado a la silueta el borde es pleno");
    CHECK(cerca(alfaHalo(p.nucleo, p), 1.0f), "todo el nucleo es pleno");
    CHECK(cerca(alfaHalo(p.nucleo + p.caida, p), 0.0f),
          "al final de la caida el borde desaparece");
    CHECK(alfaHalo(p.nucleo + p.caida + 1.0f, p) == 0.0f,
          "mas alla de la caida no hay borde");
    const float medio = alfaHalo(p.nucleo + p.caida * 0.5f, p);
    CHECK(medio > 0.4f && medio < 0.6f, "a mitad de la caida el borde esta a medias");
    bool monotona = true;
    float anterior = 1.0f;
    for (float d = 0.0f; d <= p.nucleo + p.caida + 1.0f; d += 0.1f) {
        const float a = alfaHalo(d, p);
        if (a > anterior + 1e-6f || a < 0.0f || a > 1.0f) monotona = false;
        anterior = a;
    }
    CHECK(monotona, "el borde nunca vuelve a crecer al alejarse");
    CHECK(alfaHalo(std::nanf(""), p) == 0.0f && alfaHalo(-1.0f, p) == 0.0f,
          "una distancia invalida no pinta");
}

void testResaltadoAlfaOculto() {
    using namespace ResaltadoSeleccion;
    const Parametros p = resolver(nullptr, 1.0f);
    int encendidos = 0;
    const int muestras = 600;
    for (int i = 0; i < muestras; ++i) {
        const float x = static_cast<float>(i) + 0.5f;
        const float a = alfaOculto(1.0f, x, 0.5f, p);
        if (a > 0.0f) {
            ++encendidos;
            if (!cerca(a, kAlfaOculto)) encendidos = -100000;
        }
    }
    CHECK(encendidos > muestras * 0.45f && encendidos < muestras * 0.55f,
          "la linea de la parte tapada es punteada: mitad encendida, mitad apagada");
    CHECK(alfaOculto(p.grosorOculto + 0.5f, 3.5f, 0.5f, p) == 0.0f,
          "fuera del grosor no hay linea");
    float maximo = 0.0f;
    for (int i = 0; i < 12; ++i)
        maximo = std::fmax(maximo, alfaOculto(1.0f, i + 0.5f, 0.5f, p));
    CHECK(maximo < alfaHalo(1.0f, p), "la parte tapada se ve mas tenue que el borde");
}

void testResaltadoProfundidad() {
    using namespace ResaltadoSeleccion;
    float m[16];
    perspectiva(1.0f, 16.0f / 9.0f, 0.1f, 1000.0f, m);
    CHECK(!ProyeccionCamara::esOrtografica(m), "la perspectiva no es ortografica");
    const float distancias[3] = {1.0f, 50.0f, 500.0f};
    for (float d : distancias) {
        const float z = profundidad(m, d);
        const float vuelta = distanciaVista(z, m[10], m[14], false);
        CHECK(std::fabs(vuelta - d) <= d * 1e-3f,
              "la distancia sale de la profundidad en perspectiva");
        // El propio objeto escribio esa profundidad: tiene que contar como
        // visible aunque la lectura no sea exacta.
        CHECK(esVisible(vuelta * (1.0f + 1e-4f), d),
              "el objeto que se ve no queda marcado como tapado");
        CHECK(!esVisible(d * 1.1f + 0.5f, d), "lo que esta detras queda tapado");
        CHECK(esVisible(d * 0.9f, d), "lo que esta delante se ve");
    }

    float o[16];
    ortografica(10.0f, 0.1f, 100.0f, o);
    CHECK(ProyeccionCamara::esOrtografica(o), "la ortografica se reconoce");
    const float z = profundidad(o, 30.0f);
    CHECK(cerca(distanciaVista(z, o[10], o[14], true), 30.0f),
          "la distancia sale de la profundidad en ortografica");
}

// Los shaders del resaltado repiten las curvas de ResaltadoSeleccion: si una
// cambia sin la otra, las pruebas de arriba dejan de describir lo que se ve.
void testShaderResaltado() {
    const std::string mascara = kFragmentoResaltadoMascara;
    CHECK(mascara.find("texelFetch(uProfundidadEscena") != std::string::npos &&
              mascara.find("gl_FragCoord.z") != std::string::npos,
          "la silueta compara su profundidad con la de la escena");
    CHECK(mascara.find("max(0.01, abs(dEscena) * 0.002)") != std::string::npos,
          "el margen del shader es el de ResaltadoSeleccion::margen");
    CHECK(mascara.find("uHayProfundidad == 0") != std::string::npos,
          "sin profundidad de la escena todo cuenta como visible");
    const std::string silueta = kResaltadoSiluetaFragmentShader;
    const std::string silueta2d = kResaltadoSilueta2DFragmentShader;
    CHECK(silueta.find("#include \"resaltado_mascara\"") != std::string::npos &&
              silueta2d.find("#include \"resaltado_mascara\"") != std::string::npos,
          "las dos siluetas comparten la clasificacion");
    CHECK(silueta2d.find("discard") != std::string::npos,
          "los pixeles transparentes de un sprite no son parte de la silueta");
    const std::string borde = kResaltadoBordeFragmentShader;
    CHECK(borde.find("smoothstep(uNucleo, uNucleo + uCaida") != std::string::npos,
          "el borde cae con la curva de alfaHalo");
    CHECK(borde.find("fract(t) >= 0.5 ? uAlfaOculto") != std::string::npos,
          "la parte tapada usa el punteado de alfaOculto");
    CHECK(borde.find("centro.b > 0.5 || centro.a > 0.5") != std::string::npos,
          "dentro de la silueta no se pinta");
    const std::string distancia = kResaltadoDistanciaFragmentShader;
    CHECK(distancia.find("for (int dx = -uRadio") != std::string::npos &&
              borde.find("for (int dy = -uRadio") != std::string::npos,
          "la distancia se calcula en dos pasadas separables");
}
