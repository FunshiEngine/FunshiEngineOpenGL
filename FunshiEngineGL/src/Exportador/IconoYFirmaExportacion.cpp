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
#include "IconoYFirmaExportacion.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <vector>

#include "../Assets/Imagenes/StbImageLoader.h"
#include "../FileManager/Procesos/Proceso.h"

namespace fs = std::filesystem;

namespace IconoYFirmaExportacion {

namespace {

std::string extensionMinusculas(const std::string& ruta) {
    std::string ext = fs::path(ruta).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return ext;
}

void escribirU16LE(std::vector<std::uint8_t>& out, std::uint16_t v) {
    out.push_back(static_cast<std::uint8_t>(v & 0xFFu));
    out.push_back(static_cast<std::uint8_t>((v >> 8u) & 0xFFu));
}

void escribirU32LE(std::vector<std::uint8_t>& out, std::uint32_t v) {
    out.push_back(static_cast<std::uint8_t>(v & 0xFFu));
    out.push_back(static_cast<std::uint8_t>((v >> 8u) & 0xFFu));
    out.push_back(static_cast<std::uint8_t>((v >> 16u) & 0xFFu));
    out.push_back(static_cast<std::uint8_t>((v >> 24u) & 0xFFu));
}

std::string buscarEnPath(const std::vector<std::string>& nombres) {
    const char* pathEnv = std::getenv("PATH");
    if (!pathEnv) return {};
#ifdef _WIN32
    constexpr char sep = ';';
#else
    constexpr char sep = ':';
#endif
    std::stringstream ss(pathEnv);
    std::string seg;
    std::error_code ec;
    while (std::getline(ss, seg, sep)) {
        if (seg.empty()) continue;
        for (const std::string& nm : nombres) {
            const fs::path cand = fs::path(seg) / nm;
            if (fs::is_regular_file(cand, ec) && !ec) return cand.string();
        }
    }
    return {};
}

// Implementacion compacta y estandar de SHA-256 (FIPS 180-4) para generar
// .sha256 sin depender de binarios externos.
class Sha256 {
public:
    void actualizar(const std::uint8_t* datos, std::size_t largo) {
        for (std::size_t i = 0; i < largo; ++i) {
            bloque_[enBloque_++] = datos[i];
            if (enBloque_ == 64) {
                comprimir(bloque_.data());
                bitsTotales_ += 512;
                enBloque_ = 0;
            }
        }
    }

    std::string finalizarHex() {
        bitsTotales_ += static_cast<std::uint64_t>(enBloque_) * 8u;
        bloque_[enBloque_++] = 0x80u;
        if (enBloque_ > 56) {
            while (enBloque_ < 64) bloque_[enBloque_++] = 0u;
            comprimir(bloque_.data());
            enBloque_ = 0;
        }
        while (enBloque_ < 56) bloque_[enBloque_++] = 0u;
        for (int i = 7; i >= 0; --i) {
            bloque_[enBloque_++] =
                static_cast<std::uint8_t>((bitsTotales_ >> (i * 8)) & 0xFFu);
        }
        comprimir(bloque_.data());

        std::ostringstream oss;
        oss << std::hex << std::setfill('0');
        for (std::uint32_t h : estado_) {
            oss << std::setw(8) << h;
        }
        return oss.str();
    }

private:
    static std::uint32_t rotr(std::uint32_t x, std::uint32_t n) {
        return (x >> n) | (x << (32u - n));
    }

    void comprimir(const std::uint8_t* b) {
        static constexpr std::uint32_t k[64] = {
            0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u,
            0x923f82a4u, 0xab1c5ed5u, 0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
            0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u, 0xe49b69c1u, 0xefbe4786u,
            0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
            0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u,
            0x06ca6351u, 0x14292967u, 0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
            0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u, 0xa2bfe8a1u, 0xa81a664bu,
            0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
            0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au,
            0x5b9cca4fu, 0x682e6ff3u, 0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
            0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u};

        std::uint32_t w[64];
        for (int i = 0; i < 16; ++i) {
            w[i] = (static_cast<std::uint32_t>(b[i * 4 + 0]) << 24u) |
                   (static_cast<std::uint32_t>(b[i * 4 + 1]) << 16u) |
                   (static_cast<std::uint32_t>(b[i * 4 + 2]) << 8u) |
                   static_cast<std::uint32_t>(b[i * 4 + 3]);
        }
        for (int i = 16; i < 64; ++i) {
            const std::uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            const std::uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        std::uint32_t a = estado_[0], bb = estado_[1], c = estado_[2], d = estado_[3];
        std::uint32_t e = estado_[4], f = estado_[5], g = estado_[6], h = estado_[7];
        for (int i = 0; i < 64; ++i) {
            const std::uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            const std::uint32_t ch = (e & f) ^ ((~e) & g);
            const std::uint32_t temp1 = h + S1 + ch + k[i] + w[i];
            const std::uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            const std::uint32_t maj = (a & bb) ^ (a & c) ^ (bb & c);
            const std::uint32_t temp2 = S0 + maj;
            h = g;
            g = f;
            f = e;
            e = d + temp1;
            d = c;
            c = bb;
            bb = a;
            a = temp1 + temp2;
        }
        estado_[0] += a;
        estado_[1] += bb;
        estado_[2] += c;
        estado_[3] += d;
        estado_[4] += e;
        estado_[5] += f;
        estado_[6] += g;
        estado_[7] += h;
    }

    std::uint32_t estado_[8] = {0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
                                0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u};
    std::array<std::uint8_t, 64> bloque_{};
    std::size_t enBloque_ = 0;
    std::uint64_t bitsTotales_ = 0;
};

}  // namespace

bool esArchivoIcoValido(const std::string& ruta) {
    std::ifstream f(ruta, std::ios::binary);
    if (!f.is_open()) return false;
    std::uint8_t cab[6] = {};
    f.read(reinterpret_cast<char*>(cab), sizeof(cab));
    if (f.gcount() != 6) return false;
    // ICONDIR: reserved=0, type=1 (ICO), count>=1.
    const std::uint16_t reserved =
        static_cast<std::uint16_t>(cab[0] | (cab[1] << 8u));
    const std::uint16_t type =
        static_cast<std::uint16_t>(cab[2] | (cab[3] << 8u));
    const std::uint16_t count =
        static_cast<std::uint16_t>(cab[4] | (cab[5] << 8u));
    return reserved == 0 && type == 1 && count >= 1;
}

bool validarIcono(const ConfigIconoExportacion& icono, bool esAndroid,
                  std::string& errorOut) {
    errorOut.clear();
    if (icono.rutaIcono.empty()) return true;
    std::error_code ec;
    if (!fs::is_regular_file(icono.rutaIcono, ec) || ec) {
        errorOut = "El archivo de icono no existe: " + icono.rutaIcono;
        return false;
    }
    const std::string ext = extensionMinusculas(icono.rutaIcono);
    if (esAndroid) {
        if (ext != ".png") {
            errorOut = "Para Android el icono debe ser una imagen PNG (.png).";
            return false;
        }
        int w = 0, h = 0;
        if (!StbImageLoader::dimensiones(icono.rutaIcono, w, h) || w <= 0 || h <= 0) {
            errorOut = "No se pudo leer la imagen PNG del icono.";
            return false;
        }
        return true;
    }
    if (ext == ".ico") {
        if (!esArchivoIcoValido(icono.rutaIcono)) {
            errorOut = "El archivo .ico seleccionado no tiene un formato ICO valido.";
            return false;
        }
        return true;
    }
    int w = 0, h = 0;
    if (!StbImageLoader::dimensiones(icono.rutaIcono, w, h) || w <= 0 || h <= 0) {
        errorOut = "Formato de icono no soportado (usa .png, .ico, .jpg o .bmp).";
        return false;
    }
    return true;
}

bool validarFirma(bool esWindows, bool esAndroid,
                  const ConfigFirmaExportacion& firma, std::string& errorOut) {
    errorOut.clear();
    if (!firma.habilitar) return true;
    std::error_code ec;
    if (esAndroid) {
        if (firma.rutaKeystore.empty() || !fs::is_regular_file(firma.rutaKeystore, ec) || ec) {
            errorOut = "Selecciona un archivo Keystore (.jks/.keystore) valido para firmar Android.";
            return false;
        }
        if (firma.aliasClave.empty()) {
            errorOut = "Indica el alias de la clave del Keystore de Android.";
            return false;
        }
        return true;
    }
    if (esWindows) {
        if (firma.rutaCertificado.empty() ||
            !fs::is_regular_file(firma.rutaCertificado, ec) || ec) {
            errorOut = "Selecciona un certificado PKCS#12 (.pfx/.p12) valido para firmar Windows.";
            return false;
        }
        return true;
    }
    // Linux: GPG usa la clave indicada o la clave por defecto del sistema.
    return true;
}

bool generarArchivoIco(const std::string& rutaOrigen,
                       const std::string& rutaDestinoIco,
                       std::string& errorOut) {
    errorOut.clear();
    std::error_code ec;
    if (!fs::is_regular_file(rutaOrigen, ec) || ec) {
        errorOut = "No existe la imagen de icono: " + rutaOrigen;
        return false;
    }
    if (extensionMinusculas(rutaOrigen) == ".ico" && esArchivoIcoValido(rutaOrigen)) {
        fs::create_directories(fs::path(rutaDestinoIco).parent_path(), ec);
        fs::copy_file(rutaOrigen, rutaDestinoIco,
                      fs::copy_options::overwrite_existing, ec);
        if (ec) {
            errorOut = "No se pudo copiar el archivo .ico: " + ec.message();
            return false;
        }
        return true;
    }

    StbImageLoader loader;
    std::shared_ptr<Image> img;
    try {
        img = loader.load(rutaOrigen);
    } catch (const std::exception& e) {
        errorOut = std::string("Error cargando imagen para icono: ") + e.what();
        return false;
    }
    if (!img || img->isEmpty() || img->width <= 0 || img->height <= 0) {
        errorOut = "La imagen de icono esta vacia.";
        return false;
    }

    // Escalar manteniendo proporcion si supera 256x256 (maximo estandar ICO).
    int dstW = img->width;
    int dstH = img->height;
    if (dstW > 256 || dstH > 256) {
        const float factor =
            256.0f / static_cast<float>(std::max(dstW, dstH));
        dstW = std::max(1, static_cast<int>(dstW * factor + 0.5f));
        dstH = std::max(1, static_cast<int>(dstH * factor + 0.5f));
    }

    // StbImageLoader entrega las filas de abajo hacia arriba (convencion OpenGL),
    // que coincide exactamente con el orden bottom-up del DIB dentro de un .ico.
    const std::size_t bytesColor =
        static_cast<std::size_t>(dstW) * static_cast<std::size_t>(dstH) * 4u;
    const std::size_t strideAnd = ((static_cast<std::size_t>(dstW) + 31u) / 32u) * 4u;
    const std::size_t bytesAnd = strideAnd * static_cast<std::size_t>(dstH);
    const std::uint32_t tamanoRecurso =
        static_cast<std::uint32_t>(40u + bytesColor + bytesAnd);

    std::vector<std::uint8_t> buf;
    buf.reserve(6u + 16u + tamanoRecurso);

    // ICONDIR (6 bytes)
    escribirU16LE(buf, 0u);
    escribirU16LE(buf, 1u);
    escribirU16LE(buf, 1u);

    // ICONDIRENTRY (16 bytes): 0 en ancho/alto representa 256 px.
    buf.push_back(static_cast<std::uint8_t>(dstW >= 256 ? 0 : dstW));
    buf.push_back(static_cast<std::uint8_t>(dstH >= 256 ? 0 : dstH));
    buf.push_back(0u);  // palette
    buf.push_back(0u);  // reserved
    escribirU16LE(buf, 1u);   // planes
    escribirU16LE(buf, 32u);  // bpp
    escribirU32LE(buf, tamanoRecurso);
    escribirU32LE(buf, 22u);  // offset = 6 + 16

    // BITMAPINFOHEADER (40 bytes)
    escribirU32LE(buf, 40u);
    escribirU32LE(buf, static_cast<std::uint32_t>(dstW));
    escribirU32LE(buf, static_cast<std::uint32_t>(dstH * 2));  // XOR + AND
    escribirU16LE(buf, 1u);   // planes
    escribirU16LE(buf, 32u);  // bitCount
    escribirU32LE(buf, 0u);   // BI_RGB
    escribirU32LE(buf, static_cast<std::uint32_t>(bytesColor + bytesAnd));
    escribirU32LE(buf, 0u);
    escribirU32LE(buf, 0u);
    escribirU32LE(buf, 0u);
    escribirU32LE(buf, 0u);

    // Pixeles BGRA (muestreo vecino / caja simple).
    for (int y = 0; y < dstH; ++y) {
        const int srcY = std::min(img->height - 1, (y * img->height) / dstH);
        for (int x = 0; x < dstW; ++x) {
            const int srcX = std::min(img->width - 1, (x * img->width) / dstW);
            const std::size_t idx =
                (static_cast<std::size_t>(srcY) * static_cast<std::size_t>(img->width) +
                 static_cast<std::size_t>(srcX)) * 4u;
            const std::uint8_t r = img->pixels[idx + 0];
            const std::uint8_t g = img->pixels[idx + 1];
            const std::uint8_t b = img->pixels[idx + 2];
            const std::uint8_t a = img->pixels[idx + 3];
            buf.push_back(b);
            buf.push_back(g);
            buf.push_back(r);
            buf.push_back(a);
        }
    }

    // Mascara AND de 1 bit (0 = opaco/controlado por alpha, 1 = transparente).
    std::vector<std::uint8_t> andMask(bytesAnd, 0u);
    for (int y = 0; y < dstH; ++y) {
        const int srcY = std::min(img->height - 1, (y * img->height) / dstH);
        for (int x = 0; x < dstW; ++x) {
            const int srcX = std::min(img->width - 1, (x * img->width) / dstW);
            const std::size_t idx =
                (static_cast<std::size_t>(srcY) * static_cast<std::size_t>(img->width) +
                 static_cast<std::size_t>(srcX)) * 4u;
            if (img->pixels[idx + 3] == 0u) {
                andMask[static_cast<std::size_t>(y) * strideAnd +
                        static_cast<std::size_t>(x / 8)] |=
                    static_cast<std::uint8_t>(0x80u >> (x % 8));
            }
        }
    }
    buf.insert(buf.end(), andMask.begin(), andMask.end());

    if (fs::path(rutaDestinoIco).has_parent_path())
        fs::create_directories(fs::path(rutaDestinoIco).parent_path(), ec);
    std::ofstream out(rutaDestinoIco, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        errorOut = "No se pudo crear el archivo ICO: " + rutaDestinoIco;
        return false;
    }
    out.write(reinterpret_cast<const char*>(buf.data()),
              static_cast<std::streamsize>(buf.size()));
    if (!out.good()) {
        errorOut = "Error escribiendo el archivo ICO: " + rutaDestinoIco;
        return false;
    }
    return true;
}

bool generarArchivoRcIcono(const std::string& nombreArchivoIco,
                           const std::string& rutaRcDestino,
                           std::string& errorOut) {
    errorOut.clear();
    std::string rutaEscapada = nombreArchivoIco;
    std::replace(rutaEscapada.begin(), rutaEscapada.end(), '\\', '/');
    std::ofstream out(rutaRcDestino, std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        errorOut = "No se pudo crear el archivo de recursos .rc: " + rutaRcDestino;
        return false;
    }
    out << "IDI_ICON1 ICON DISCARDABLE \"" << rutaEscapada << "\"\n";
    return out.good();
}

bool escribirLanzadorLinuxDesktop(const std::string& directorioSalida,
                                  const std::string& nombreApp,
                                  const std::string& nombreEjecutable,
                                  const std::string& nombreArchivoIcono,
                                  std::string& errorOut) {
    errorOut.clear();
    std::error_code ec;
    const fs::path salidaAbs = fs::absolute(directorioSalida, ec);
    const fs::path rutaDesktop = fs::path(directorioSalida) / (nombreEjecutable + ".desktop");
    std::ofstream out(rutaDesktop, std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        errorOut = "No se pudo escribir el lanzador .desktop.";
        return false;
    }
    out << "[Desktop Entry]\n"
        << "Type=Application\n"
        << "Version=1.0\n"
        << "Name=" << (nombreApp.empty() ? nombreEjecutable : nombreApp) << "\n"
        << "Exec=" << (salidaAbs / nombreEjecutable).string() << "\n"
        << "Path=" << salidaAbs.string() << "\n";
    if (!nombreArchivoIcono.empty()) {
        out << "Icon=" << (salidaAbs / nombreArchivoIcono).string() << "\n";
    }
    out << "Terminal=false\n"
        << "Categories=Game;\n";
    out.close();
    if (!out) {
        errorOut = "Error al escribir el lanzador .desktop.";
        return false;
    }
    fs::permissions(rutaDesktop,
                    fs::perms::owner_read | fs::perms::owner_write | fs::perms::owner_exec |
                        fs::perms::group_read | fs::perms::group_exec |
                        fs::perms::others_read | fs::perms::others_exec,
                    fs::perm_options::replace, ec);
    return true;
}

bool instalarIconoAndroid(const std::string& rutaIconoPng,
                          const std::string& directorioRes,
                          std::string& errorOut) {
    errorOut.clear();
    std::error_code ec;
    if (!fs::is_regular_file(rutaIconoPng, ec) || ec) {
        errorOut = "El icono PNG de Android no existe: " + rutaIconoPng;
        return false;
    }
    static constexpr const char* kDensidades[] = {
        "mipmap-mdpi", "mipmap-hdpi", "mipmap-xhdpi", "mipmap-xxhdpi", "mipmap-xxxhdpi"};
    for (const char* dens : kDensidades) {
        const fs::path dir = fs::path(directorioRes) / dens;
        fs::create_directories(dir, ec);
        if (ec) {
            errorOut = "No se pudo crear carpeta de recursos Android: " + dir.string();
            return false;
        }
        fs::copy_file(rutaIconoPng, dir / "ic_launcher.png",
                      fs::copy_options::overwrite_existing, ec);
        if (ec) {
            errorOut = "No se pudo copiar ic_launcher.png: " + ec.message();
            return false;
        }
        fs::copy_file(rutaIconoPng, dir / "ic_launcher_round.png",
                      fs::copy_options::overwrite_existing, ec);
        if (ec) {
            errorOut = "No se pudo copiar ic_launcher_round.png: " + ec.message();
            return false;
        }
    }
    return true;
}

bool calcularSha256Archivo(const std::string& rutaArchivo,
                           std::string& hexOut,
                           std::string& errorOut) {
    hexOut.clear();
    errorOut.clear();
    std::ifstream f(rutaArchivo, std::ios::binary);
    if (!f.is_open()) {
        errorOut = "No se pudo abrir archivo para calcular SHA-256: " + rutaArchivo;
        return false;
    }
    Sha256 sha;
    std::uint8_t buffer[8192];
    while (f) {
        f.read(reinterpret_cast<char*>(buffer), sizeof(buffer));
        const std::streamsize leidos = f.gcount();
        if (leidos > 0) sha.actualizar(buffer, static_cast<std::size_t>(leidos));
    }
    hexOut = sha.finalizarHex();
    return true;
}

bool firmarEjecutableWindows(const std::string& rutaExe,
                             const ConfigFirmaExportacion& firma,
                             const std::string& rutaLog,
                             std::string& errorOut) {
    errorOut.clear();
    if (!validarFirma(true, false, firma, errorOut)) return false;

    std::error_code ec;
    if (!fs::is_regular_file(rutaExe, ec) || ec) {
        errorOut = "No se encontro el ejecutable a firmar: " + rutaExe;
        return false;
    }

#ifdef _WIN32
    const std::string signtool = buscarEnPath({"signtool.exe"});
    if (signtool.empty()) {
        errorOut = "No se encontro signtool.exe en PATH (instala Windows SDK).";
        return false;
    }
    std::vector<std::string> argv = {
        signtool, "sign", "/fd", "SHA256", "/f", firma.rutaCertificado};
    if (!firma.passwordCertificado.empty()) {
        argv.push_back("/p");
        argv.push_back(firma.passwordCertificado);
    }
    if (!firma.servidorTimestamp.empty()) {
        argv.push_back("/tr");
        argv.push_back(firma.servidorTimestamp);
        argv.push_back("/td");
        argv.push_back("SHA256");
    }
    argv.push_back(rutaExe);
    if (Proceso::ejecutar(argv, rutaLog, "", {}, false) != 0) {
        errorOut = "signtool fallo al firmar el ejecutable Windows (revisa la traza).";
        return false;
    }
    return true;
#else
    const std::string osslsigncode = buscarEnPath({"osslsigncode"});
    if (osslsigncode.empty()) {
        errorOut = "Para firmar ejecutables Windows desde Linux instala 'osslsigncode'.";
        return false;
    }
    const std::string temporal = rutaExe + ".signed.tmp";
    fs::remove(temporal, ec);
    std::vector<std::string> argv = {
        osslsigncode, "sign", "-pkcs12", firma.rutaCertificado, "-h", "sha256"};
    if (!firma.passwordCertificado.empty()) {
        argv.push_back("-pass");
        argv.push_back(firma.passwordCertificado);
    }
    if (!firma.servidorTimestamp.empty()) {
        argv.push_back("-t");
        argv.push_back(firma.servidorTimestamp);
    }
    argv.push_back("-in");
    argv.push_back(rutaExe);
    argv.push_back("-out");
    argv.push_back(temporal);
    if (Proceso::ejecutar(argv, rutaLog, "", {}, false) != 0) {
        fs::remove(temporal, ec);
        errorOut = "osslsigncode fallo al firmar el ejecutable Windows (revisa certificado/contrasena).";
        return false;
    }
    fs::rename(temporal, rutaExe, ec);
    if (ec) {
        fs::copy_file(temporal, rutaExe, fs::copy_options::overwrite_existing, ec);
        fs::remove(temporal, ec);
        if (ec) {
            errorOut = "No se pudo reemplazar el ejecutable firmado: " + ec.message();
            return false;
        }
    }
    return true;
#endif
}

bool firmarEjecutableLinux(const std::string& rutaExe,
                           const ConfigFirmaExportacion& firma,
                           const std::string& rutaLog,
                           std::string& errorOut) {
    errorOut.clear();
    std::error_code ec;
    if (!fs::is_regular_file(rutaExe, ec) || ec) {
        errorOut = "No se encontro el ejecutable a firmar: " + rutaExe;
        return false;
    }

    // 1. Generar archivo de suma SHA-256 (<exe>.sha256).
    std::string hex;
    if (!calcularSha256Archivo(rutaExe, hex, errorOut)) return false;
    {
        std::ofstream fSha(rutaExe + ".sha256", std::ios::out | std::ios::trunc);
        if (!fSha.is_open()) {
            errorOut = "No se pudo escribir el archivo .sha256.";
            return false;
        }
        fSha << hex << "  " << fs::path(rutaExe).filename().string() << "\n";
    }

    // 2. Firma GPG separada (<exe>.asc).
    const std::string gpg = buscarEnPath({"gpg", "gpg2"});
    if (gpg.empty()) {
        errorOut = "Se genero el SHA-256, pero no se encontro 'gpg' en PATH para generar la firma .asc.";
        return false;
    }
    const std::string rutaSig = rutaExe + ".asc";
    std::vector<std::string> argv = {
        gpg, "--batch", "--yes", "--armor", "--detach-sign"};
    if (!firma.claveGpg.empty()) {
        argv.push_back("--local-user");
        argv.push_back(firma.claveGpg);
    }
    argv.push_back("--output");
    argv.push_back(rutaSig);
    argv.push_back(rutaExe);
    if (Proceso::ejecutar(argv, rutaLog, "", {}, false) != 0) {
        errorOut = "gpg fallo al firmar el ejecutable Linux (verifica tu clave GPG en el sistema).";
        return false;
    }
    return true;
}

}  // namespace IconoYFirmaExportacion
