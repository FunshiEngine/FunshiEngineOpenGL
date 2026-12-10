// Crea un acceso directo ejecutable en el escritorio para FunshiEngineAI
// (solo cuando el usuario elige instalar FunshiEngineAI y marca esta casilla).

var CREAR_ESCRITORIO_AI =
    "carpeta=\"$0\"; " +
    "if [ ! -d \"$carpeta\" ]; then exit 0; fi; " +
    "escritorio=\"\"; " +
    "if command -v xdg-user-dir >/dev/null 2>&1; then escritorio=\"$(xdg-user-dir DESKTOP 2>/dev/null)\"; fi; " +
    "if [ -z \"$escritorio\" ] || [ ! -d \"$escritorio\" ]; then escritorio=\"$HOME/Desktop\"; fi; " +
    "mkdir -p \"$escritorio\"; " +
    "archivo=\"$escritorio/FunshiEngineAI.desktop\"; " +
    "cat > \"$archivo\" <<EOF\n" +
    "[Desktop Entry]\n" +
    "Type=Application\n" +
    "Name=FunshiEngineAI\n" +
    "Comment=Asistente de escritorio de FunshiEngine\n" +
    "Exec=\"${carpeta}/bin/FunshiEngineAI\"\n" +
    "Path=${carpeta}\n" +
    "Icon=${carpeta}/lib/FunshiEngineAI.png\n" +
    "StartupWMClass=app-MainKt\n" +
    "Terminal=false\n" +
    "Categories=Development;\n" +
    "EOF\n" +
    "chmod +x \"$archivo\"; " +
    "if command -v gio >/dev/null 2>&1; then gio set \"$archivo\" metadata::trusted true >/dev/null 2>&1 || true; fi";

var BORRAR_ESCRITORIO_AI =
    "escritorio=\"\"; " +
    "if command -v xdg-user-dir >/dev/null 2>&1; then escritorio=\"$(xdg-user-dir DESKTOP 2>/dev/null)\"; fi; " +
    "if [ -z \"$escritorio\" ] || [ ! -d \"$escritorio\" ]; then escritorio=\"$HOME/Desktop\"; fi; " +
    "rm -f \"$escritorio/FunshiEngineAI.desktop\"";

function Component()
{
}

Component.prototype.createOperations = function()
{
    component.createOperations();
    var carpeta = installer.value("TargetDir") + "/FunshiEngineAI";
    component.addOperation("Execute", "sh", "-c", CREAR_ESCRITORIO_AI, carpeta,
        "UNDOEXECUTE", "sh", "-c", BORRAR_ESCRITORIO_AI);
}
