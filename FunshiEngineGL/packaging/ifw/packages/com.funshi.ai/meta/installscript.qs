// FunshiEngineAI: no viaja dentro del .run. Al instalar se descarga el
// .tar.gz de la ultima release (la app con su propio runtime de Java), se
// extrae en <destino>/FunshiEngineAI, se registra su icono en el tema hicolor
// y se crea su acceso en el menu de aplicaciones. Al desinstalar se borra todo.

var URL_AI = "https://github.com/FunshiEngine/FunshiEngineAI/releases/latest/download/FunshiEngineAI-linux-x64.tar.gz";

// Descarga con curl o, si no esta, con wget; extrae, registra el icono y borra el temporal.
// Argumentos del sh: $0 url, $1 carpeta destino, $2 ruta destino del icono hicolor.
var DESCARGAR =
    "set -e; tmp=\"$1/.descarga-$$.tar.gz\"; " +
    "if command -v curl >/dev/null 2>&1; then curl -fL --retry 3 -o \"$tmp\" \"$0\"; " +
    "elif command -v wget >/dev/null 2>&1; then wget -q -O \"$tmp\" \"$0\"; " +
    "else echo 'Hace falta curl o wget para descargar el componente.' >&2; exit 1; fi; " +
    "rm -rf \"$1/FunshiEngineAI\"; " +
    "tar -xzf \"$tmp\" -C \"$1\"; rm -f \"$tmp\"; " +
    "icono_src=\"$1/FunshiEngineAI/lib/FunshiEngineAI.png\"; " +
    "if [ -f \"$icono_src\" ]; then " +
    "  mkdir -p \"$(dirname \"$2\")\"; " +
    "  cp -f \"$icono_src\" \"$2\"; " +
    "fi; " +
    "if command -v gtk-update-icon-cache >/dev/null 2>&1; then " +
    "  gtk-update-icon-cache -f -t \"$HOME/.local/share/icons/hicolor\" >/dev/null 2>&1 || true; " +
    "fi; " +
    "if command -v update-desktop-database >/dev/null 2>&1; then " +
    "  update-desktop-database \"$HOME/.local/share/applications\" >/dev/null 2>&1 || true; " +
    "fi; " +
    "fhome=\"${FUNSHI_HOME:-${XDG_DATA_HOME:-$HOME/.local/share}/FunshiEngine}\"; " +
    "mkdir -p \"$fhome/registry\"; reg=\"$fhome/registry/ai.json\"; " +
    "printf '{\\n  \"schemaVersion\": 1,\\n  \"tool\": \"ai\",\\n  \"executable\": \"%s/FunshiEngineAI/bin/FunshiEngineAI\"\\n}\\n' \"$1\" > \"$reg.tmp\" && mv -f \"$reg.tmp\" \"$reg\"";

var DESREGISTRAR =
    "fhome=\"${FUNSHI_HOME:-${XDG_DATA_HOME:-$HOME/.local/share}/FunshiEngine}\"; " +
    "rm -f \"$fhome/registry/ai.json\"";

function Component()
{
}

Component.prototype.createOperations = function()
{
    component.createOperations();
    var destino = installer.value("TargetDir");
    var home = installer.value("HomeDir");
    var carpeta = destino + "/FunshiEngineAI";
    var iconoUsuario = home + "/.local/share/icons/hicolor/256x256/apps/funshiengineai.png";

    component.addOperation("Execute", "sh", "-c", DESCARGAR, URL_AI, destino, iconoUsuario,
        "UNDOEXECUTE", "sh", "-c", DESREGISTRAR + "; rm -rf \"$0\" \"$1\"", carpeta, iconoUsuario);
    component.addOperation("CreateDesktopEntry",
        home + "/.local/share/applications/FunshiEngineAI.desktop",
        "Type=Application\n" +
        "Name=FunshiEngineAI\n" +
        "Comment=Asistente de escritorio de FunshiEngine\n" +
        "Exec=\"" + carpeta + "/bin/FunshiEngineAI\"\n" +
        "Path=" + carpeta + "\n" +
        "Icon=" + carpeta + "/lib/FunshiEngineAI.png\n" +
        "StartupWMClass=app-MainKt\n" +
        "Terminal=false\n" +
        "Categories=Development;");
}
