// FunshiEngineAI: no viaja dentro del .run. Al instalar se descarga el
// .tar.gz de la ultima release (la app con su propio runtime de Java), se
// extrae en <destino>/FunshiEngineAI y se crea su acceso en el menu de
// aplicaciones. Al desinstalar (MaintenanceTool) se borra todo.

var URL_AI = "https://github.com/FunshiEngine/FunshiEngineAI/releases/latest/download/FunshiEngineAI-linux-x64.tar.gz";

// Descarga con curl o, si no esta, con wget; extrae y borra el archivo.
// Argumentos del sh: $0 url, $1 carpeta destino.
var DESCARGAR =
    "set -e; tmp=\"$1/.descarga-$$.tar.gz\"; " +
    "if command -v curl >/dev/null 2>&1; then curl -fL --retry 3 -o \"$tmp\" \"$0\"; " +
    "elif command -v wget >/dev/null 2>&1; then wget -q -O \"$tmp\" \"$0\"; " +
    "else echo 'Hace falta curl o wget para descargar el componente.' >&2; exit 1; fi; " +
    "tar -xzf \"$tmp\" -C \"$1\"; rm -f \"$tmp\"";

function Component()
{
}

Component.prototype.createOperations = function()
{
    component.createOperations();
    var destino = installer.value("TargetDir");
    var carpeta = destino + "/FunshiEngineAI";

    component.addOperation("Execute", "sh", "-c", DESCARGAR, URL_AI, destino,
        "UNDOEXECUTE", "rm", "-rf", carpeta);
    component.addOperation("CreateDesktopEntry",
        installer.value("HomeDir") + "/.local/share/applications/FunshiEngineAI.desktop",
        "Type=Application\nName=FunshiEngineAI\nComment=Asistente de FunshiEngine\n" +
        "Exec=\"" + carpeta + "/bin/FunshiEngineAI\"\n" +
        "Icon=" + carpeta + "/lib/FunshiEngineAI.png\n" +
        "Terminal=false\nCategories=Development;");
}
