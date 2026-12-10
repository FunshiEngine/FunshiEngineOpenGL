// FunshiEngineMCP: no viaja dentro del .run. Al instalar se descarga el
// .tar.gz de la ultima release, se extrae en <destino>/FunshiEngineMCP, se
// enlaza FunshiMCP en ~/.local/bin y se registra en
// ${FUNSHI_HOME:-${XDG_DATA_HOME:-$HOME/.local/share}/FunshiEngine}/registry/mcp.json
// para que FunshiEngineAI y clientes MCP lo descubran automaticamente.

var URL_MCP = "https://github.com/FunshiEngine/FunshiEngineMCP/releases/latest/download/FunshiEngineMCP-linux-x64.tar.gz";

// Argumentos del sh: $0 url, $1 carpeta destino, $2 ruta binario instalado.
var DESCARGAR_Y_REGISTRAR =
    "set -e; tmp=\"$1/.descarga-mcp-$$.tar.gz\"; " +
    "if command -v curl >/dev/null 2>&1; then curl -fL --retry 3 -o \"$tmp\" \"$0\"; " +
    "elif command -v wget >/dev/null 2>&1; then wget -q -O \"$tmp\" \"$0\"; " +
    "else echo 'Hace falta curl o wget para descargar el componente.' >&2; exit 1; fi; " +
    "rm -rf \"$1/FunshiEngineMCP\"; " +
    "tar -xzf \"$tmp\" -C \"$1\"; rm -f \"$tmp\"; " +
    "fhome=\"${FUNSHI_HOME:-${XDG_DATA_HOME:-$HOME/.local/share}/FunshiEngine}\"; " +
    "mkdir -p \"$fhome/registry\"; " +
    "reg=\"$fhome/registry/mcp.json\"; " +
    "printf '{\\n  \"schemaVersion\": 1,\\n  \"tool\": \"mcp\",\\n  \"executable\": \"%s\",\\n  \"command\": \"%s\",\\n  \"args\": [],\\n  \"transport\": \"stdio\",\\n  \"dataDir\": \"%s/FunshiEngine-DATA\"\\n}\\n' \"$2\" \"$2\" \"$fhome\" > \"$reg.tmp\" && mv -f \"$reg.tmp\" \"$reg\"";

var DESREGISTRAR =
    "fhome=\"${FUNSHI_HOME:-${XDG_DATA_HOME:-$HOME/.local/share}/FunshiEngine}\"; " +
    "rm -f \"$fhome/registry/mcp.json\"";

function Component()
{
}

Component.prototype.createOperations = function()
{
    component.createOperations();
    var destino = installer.value("TargetDir");
    var carpeta = destino + "/FunshiEngineMCP";
    var binario = carpeta + "/FunshiMCP";
    var enlace = installer.value("HomeDir") + "/.local/bin/FunshiMCP";

    component.addOperation("Execute", "sh", "-c", DESCARGAR_Y_REGISTRAR, URL_MCP, destino, binario,
        "UNDOEXECUTE", "sh", "-c", DESREGISTRAR + "; rm -rf \"$0\"", carpeta);
    component.addOperation("Mkdir", installer.value("HomeDir") + "/.local/bin");
    component.addOperation("Execute", "ln", "-sf", binario, enlace,
        "UNDOEXECUTE", "rm", "-f", enlace);
}
