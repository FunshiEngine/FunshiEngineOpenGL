// Crea un acceso directo ejecutable en el escritorio (respeta XDG: Desktop,
// Escritorio, etc.) con el icono de FunshiEngineGL y marcado como confiable en GNOME.

var CREAR_ESCRITORIO =
    "destino=\"$0\"; " +
    "escritorio=\"\"; " +
    "if command -v xdg-user-dir >/dev/null 2>&1; then escritorio=\"$(xdg-user-dir DESKTOP 2>/dev/null)\"; fi; " +
    "if [ -z \"$escritorio\" ] || [ ! -d \"$escritorio\" ]; then escritorio=\"$HOME/Desktop\"; fi; " +
    "mkdir -p \"$escritorio\"; " +
    "archivo=\"$escritorio/FunshiEngineGL.desktop\"; " +
    "cat > \"$archivo\" <<EOF\n" +
    "[Desktop Entry]\n" +
    "Type=Application\n" +
    "Name=FunshiEngineGL\n" +
    "Comment=Motor grafico y editor de escenas 2D/3D\n" +
    "Exec=\"${destino}/FunshiEngineGL\" %f\n" +
    "Path=${destino}\n" +
    "Icon=${destino}/Imagenes/logo_256.png\n" +
    "StartupWMClass=FunshiEngineGL\n" +
    "Terminal=false\n" +
    "Categories=Development;Graphics;\n" +
    "EOF\n" +
    "chmod +x \"$archivo\"; " +
    "if command -v gio >/dev/null 2>&1; then gio set \"$archivo\" metadata::trusted true >/dev/null 2>&1 || true; fi";

var BORRAR_ESCRITORIO =
    "escritorio=\"\"; " +
    "if command -v xdg-user-dir >/dev/null 2>&1; then escritorio=\"$(xdg-user-dir DESKTOP 2>/dev/null)\"; fi; " +
    "if [ -z \"$escritorio\" ] || [ ! -d \"$escritorio\" ]; then escritorio=\"$HOME/Desktop\"; fi; " +
    "rm -f \"$escritorio/FunshiEngineGL.desktop\"";

function Component()
{
}

Component.prototype.createOperations = function()
{
    component.createOperations();
    var destino = installer.value("TargetDir");
    component.addOperation("Execute", "sh", "-c", CREAR_ESCRITORIO, destino,
        "UNDOEXECUTE", "sh", "-c", BORRAR_ESCRITORIO);
}
