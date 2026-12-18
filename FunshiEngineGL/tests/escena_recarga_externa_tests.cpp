/*
    FunshiEngineGL - Motor de juegos 3D con OpenGL e ImGui
    Copyright 2026 Gianfranco Ivan Enrique
    SPDX-License-Identifier: Apache-2.0
*/
// Pruebas headless de VigilanteEscenaExterna (recarga en vivo + bandera dirty).
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include "Proyectos/VigilanteArchivosMemory.h"
#include "Scenes/GameScene.h"
#include "Scenes/VigilanteEscenaExterna.h"

namespace fs = std::filesystem;

int main() {
    const fs::path base = fs::temp_directory_path() / "funshi_vigilante_test";
    std::error_code ec;
    fs::remove_all(base, ec);

    const fs::path dirMem = base / "Memory";
    const fs::path dirBin = dirMem / "Binarios";
    const fs::path dirScene = dirBin / "Scene";
    fs::create_directories(dirScene, ec);

    const fs::path txt = dirBin / "SceneBBDDObjetos.txt";
    const fs::path manifest = dirBin / "SceneSceneAssets.json";
    const fs::path obj1 = dirScene / "ObjectN1.db";

    auto escribir = [](const fs::path& p, const std::string& contenido) {
        std::ofstream out(p, std::ios::trunc | std::ios::binary);
        out << contenido;
    };

    escribir(txt, "1\n");
    escribir(manifest, "{\"version\":1,\"assets\":{}}\n");
    escribir(obj1, "datos_v1");

    {
        VigilanteEscenaExterna vig;
        vig.configurar(dirMem.string(), txt.string(), dirScene.string(), 0.05f);

        // 1. Sin cambios externos no dispara recarga.
        assert(!vig.actualizarYDetectarCambioExterno(0.10f));
        assert(!VigilanteEscenaExterna::hayCambiosSinGuardarEnDisco(dirMem.string()));

        // 2. Marcar dirty escribe Memory/.editor_dirty con PID vivo.
        vig.fijarCambiosSinGuardar(true);
        assert(vig.tieneCambiosSinGuardar());
        int pidLeido = 0;
        assert(VigilanteEscenaExterna::hayCambiosSinGuardarEnDisco(dirMem.string(), &pidLeido));
        assert(pidLeido > 0);

        // 2b. Llamar repetidamente fijarCambiosSinGuardar(true) no reescribe el archivo.
        const fs::path rutaDirty = dirMem / ".editor_dirty";
        const auto mtimePrev = fs::last_write_time(rutaDirty);
        fs::last_write_time(rutaDirty, mtimePrev - std::chrono::seconds(10));
        const auto mtimeMarcado = fs::last_write_time(rutaDirty);
        vig.fijarCambiosSinGuardar(true);
        assert(fs::last_write_time(rutaDirty) == mtimeMarcado);

        // 3. Limpiar dirty (como al guardar) remueve la bandera.
        vig.fijarCambiosSinGuardar(false);
        assert(!vig.tieneCambiosSinGuardar());
        assert(!VigilanteEscenaExterna::hayCambiosSinGuardarEnDisco(dirMem.string()));

        // 4. Escritura externa (simula CLI): detectada tras debounce.
        escribir(obj1, "datos_v2_actualizados_desde_fuera");
        escribir(manifest, "{\"version\":1,\"assets\":{\"1\":{\"malla\":\"Modelos/soldado.obj\"}}}\n");

        bool detectado = false;
        for (int i = 0; i < 12; ++i) {
            if (vig.actualizarYDetectarCambioExterno(0.05f)) {
                detectado = true;
                break;
            }
        }
        assert(detectado);

        // 5. Tras sincronizar con disco ya no dispara de nuevo.
        vig.marcarSincronizadoConDisco();
        assert(!vig.actualizarYDetectarCambioExterno(0.10f));
        assert(!vig.actualizarYDetectarCambioExterno(0.40f));

        // 6. Al destruirse limpia .editor_dirty si quedaba activa.
        vig.fijarCambiosSinGuardar(true);
    }
    assert(!VigilanteEscenaExterna::hayCambiosSinGuardarEnDisco(dirMem.string()));

    // 7. Bandera huerfana con PID inexistente se limpia sola.
    escribir(dirMem / ".editor_dirty", "pid=99999999\n");
    assert(!VigilanteEscenaExterna::hayCambiosSinGuardarEnDisco(dirMem.string()));
    assert(!fs::exists(dirMem / ".editor_dirty"));

    // 8. Reconfigurar VigilanteEscenaExterna dentro del mismo directorio Memory
    //    (ej. abrir otra escena descartando cambios) limpia .editor_dirty.
    {
        VigilanteEscenaExterna vig;
        vig.configurar(dirMem.string(), txt.string(), dirScene.string(), 0.05f);
        vig.fijarCambiosSinGuardar(true);
        assert(VigilanteEscenaExterna::hayCambiosSinGuardarEnDisco(dirMem.string()));
        vig.configurar(dirMem.string(), (dirBin / "Scene2BBDDObjetos.txt").string(),
                       dirScene.string(), 0.05f);
        assert(!vig.tieneCambiosSinGuardar());
        assert(!VigilanteEscenaExterna::hayCambiosSinGuardarEnDisco(dirMem.string()));
        assert(!fs::exists(dirMem / ".editor_dirty"));
    }

    // 9. VigilanteArchivosMemory detecta cambios independientes en
    //    ConfiguracionProyecto.json y Escenas.json tras debounce.
    {
        const fs::path cfg = dirMem / "ConfiguracionProyecto.json";
        const fs::path esc = dirMem / "Escenas.json";
        escribir(cfg, "{\"version\":3,\"editor\":{\"camaraActivaId\":1}}\n");
        escribir(esc, "{\"version\":1,\"inicial\":\"principal\",\"escenas\":[]}\n");

        VigilanteArchivosMemory vigMem;
        vigMem.configurar(dirMem.string(), cfg.string(), esc.string(), 0.04f);
        bool cCfg = false;
        bool cEsc = false;
        vigMem.actualizar(0.05f, cCfg, cEsc);
        assert(!cCfg && !cEsc);

        escribir(cfg, "{\"version\":3,\"editor\":{\"camaraActivaId\":7}}\n");
        bool detectoCfg = false;
        for (int i = 0; i < 15 && !detectoCfg; ++i) {
            vigMem.actualizar(0.05f, cCfg, cEsc);
            if (cCfg) detectoCfg = true;
            assert(!cEsc);
        }
        assert(detectoCfg);
        vigMem.marcarConfigSincronizada();

        escribir(esc, "{\"version\":1,\"inicial\":\"menu\",\"escenas\":[{\"id\":\"menu\"}]}\n");
        bool detectoEsc = false;
        for (int i = 0; i < 15 && !detectoEsc; ++i) {
            vigMem.actualizar(0.05f, cCfg, cEsc);
            if (cEsc) detectoEsc = true;
            assert(!cCfg);
        }
        assert(detectoEsc);
    }

    // 10. GameScene::validarIndiceSnapshot acepta # FUNSHI_SCENE_VERSION 2 y
    //     raiz con ID distinto de 0, y rechaza binarios faltantes o vacios.
    {
        const fs::path dirSnap = base / "SnapshotV2";
        const fs::path dirSnapScene = dirSnap / "Scene";
        fs::create_directories(dirSnapScene, ec);
        const fs::path idxSnap = dirSnap / "SceneBBDDObjetos.txt";
        escribir(dirSnapScene / "ObjectN5.db", "FOB2payload");
        escribir(dirSnapScene / "ObjectN9.db", "FOB2child");
        escribir(idxSnap,
                 "# FUNSHI_SCENE_VERSION 2\n"
                 "ObjectN5.db\n"
                 "=>\n"
                 "ObjectN9.db\n"
                 "<=\n");
        assert(GameScene::validarIndiceSnapshot(idxSnap.string(),
                                                dirSnapScene.string()));

        // Si falta un binario listado, debe fallar.
        fs::remove(dirSnapScene / "ObjectN9.db", ec);
        assert(!GameScene::validarIndiceSnapshot(idxSnap.string(),
                                                 dirSnapScene.string()));
    }

    fs::remove_all(base, ec);
    std::cout << "OK: escena-recarga-externa-tests\n";
    return 0;
}
