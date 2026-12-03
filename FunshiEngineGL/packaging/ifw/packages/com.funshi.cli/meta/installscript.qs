// FunshiEngineCLI: no viaja dentro del .run. Al instalar se descarga el
// .tar.gz de la ultima release, se extrae en <destino>/FunshiEngineCLI y se
// enlaza FunshiCLI en ~/.local/bin para usarlo desde cualquier terminal.
// Al desinstalar (MaintenanceTool) se borran la carpeta y el enlace.

var URL_CLI = "https://github.com/FunshiEngine/FunshiEngineCLI/releases/latest/download/FunshiEngineCLI-linux-x64.tar.gz";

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
    var carpeta = destino + "/FunshiEngineCLI";
    var enlace = installer.value("HomeDir") + "/.local/bin/FunshiCLI";

    component.addOperation("Execute", "sh", "-c", DESCARGAR, URL_CLI, destino,
        "UNDOEXECUTE", "rm", "-rf", carpeta);
    component.addOperation("Mkdir", installer.value("HomeDir") + "/.local/bin");
    component.addOperation("Execute", "ln", "-sf", carpeta + "/FunshiCLI", enlace,
        "UNDOEXECUTE", "rm", "-f", enlace);
}
