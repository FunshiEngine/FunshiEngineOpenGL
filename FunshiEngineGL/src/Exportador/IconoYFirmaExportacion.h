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
#ifndef ICONO_Y_FIRMA_EXPORTACION_H
#define ICONO_Y_FIRMA_EXPORTACION_H

#include <string>

// Configuracion del icono de la aplicacion exportada.
// - Windows: se embebe como recurso ICO en el .exe (windres/rc) y ademas se
//   copia junto al binario para el icono de ventana GLFW.
// - Linux: se copia junto al binario (ventana GLFW) y se genera un lanzador
//   .desktop apuntando al icono.
// - Android: se instala en res/mipmap-*/ic_launcher(.png) y se referencia en
//   AndroidManifest.xml.
struct ConfigIconoExportacion {
    std::string rutaIcono;  // .png, .ico, .jpg o .bmp (vacio = sin icono propio)
};

// Configuracion de firma digital del paquete o ejecutable exportado.
// - Windows: firma Authenticode con certificado PKCS#12 (.pfx / .p12) via
//   signtool.exe (en Windows) u osslsigncode (cross-compile desde Linux).
// - Linux: genera hash SHA-256 (.sha256) y firma GPG separada (.asc).
// - Android: genera signingConfigs("release") con keystore (.jks / .keystore).
struct ConfigFirmaExportacion {
    bool habilitar = false;

    // Escritorio - Windows Authenticode (.pfx / .p12)
    std::string rutaCertificado;
    std::string passwordCertificado;
    std::string servidorTimestamp = "http://timestamp.digicert.com";

    // Escritorio - Linux GPG (vacio = clave GPG por defecto del sistema)
    std::string claveGpg;

    // Android - Release Keystore (.jks / .keystore)
    std::string rutaKeystore;
    std::string passwordKeystore;
    std::string aliasClave;
    std::string passwordClave;
};

namespace IconoYFirmaExportacion {

// Valida la ruta del icono (vacio = valido, no se usa icono).
// En Android exige PNG (formato requerido por aapt2 en res/mipmap).
bool validarIcono(const ConfigIconoExportacion& icono, bool esAndroid,
                  std::string& errorOut);

// Valida la configuracion de firma antes de iniciar la exportacion.
bool validarFirma(bool esWindows, bool esAndroid,
                  const ConfigFirmaExportacion& firma, std::string& errorOut);

// Verifica si un archivo tiene cabecera valida de icono Windows (.ico).
bool esArchivoIcoValido(const std::string& ruta);

// Genera un archivo .ico Windows (32-bit BGRA, hasta 256x256) a partir de una
// imagen (.png/.jpg/.bmp) o copia un .ico ya valido.
bool generarArchivoIco(const std::string& rutaOrigen,
                       const std::string& rutaDestinoIco,
                       std::string& errorOut);

// Genera el script de recursos Windows (.rc) que enlaza el icono al .exe.
bool generarArchivoRcIcono(const std::string& nombreArchivoIco,
                           const std::string& rutaRcDestino,
                           std::string& errorOut);

// Escribe un lanzador FreeDesktop (.desktop) en Linux con el icono y binario.
bool escribirLanzadorLinuxDesktop(const std::string& directorioSalida,
                                  const std::string& nombreApp,
                                  const std::string& nombreEjecutable,
                                  const std::string& nombreArchivoIcono,
                                  std::string& errorOut);

// Instala el icono PNG en res/mipmap-*/ic_launcher.png y ic_launcher_round.png.
bool instalarIconoAndroid(const std::string& rutaIconoPng,
                          const std::string& directorioRes,
                          std::string& errorOut);

// Firma un ejecutable Windows (.exe) con Authenticode (signtool / osslsigncode).
bool firmarEjecutableWindows(const std::string& rutaExe,
                             const ConfigFirmaExportacion& firma,
                             const std::string& rutaLog,
                             std::string& errorOut);

// Firma un ejecutable Linux: escribe <exe>.sha256 y <exe>.asc (GPG detached).
bool firmarEjecutableLinux(const std::string& rutaExe,
                           const ConfigFirmaExportacion& firma,
                           const std::string& rutaLog,
                           std::string& errorOut);

// Calcula SHA-256 en hexadecimal minusculas de un archivo (sin herramientas externas).
bool calcularSha256Archivo(const std::string& rutaArchivo,
                           std::string& hexOut,
                           std::string& errorOut);

}  // namespace IconoYFirmaExportacion

#endif  // ICONO_Y_FIRMA_EXPORTACION_H
