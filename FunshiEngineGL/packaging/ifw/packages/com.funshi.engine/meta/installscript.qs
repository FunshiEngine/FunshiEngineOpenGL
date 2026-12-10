// FunshiEngineGL: registra el icono en el tema hicolor del usuario y crea el
// lanzador del menu de aplicaciones (con ruta absoluta al icono y StartupWMClass
// para que aparezca en el dock y la barra de tareas).

var INSTALAR_ICONO =
    "src=\"$0\"; dst=\"$1\"; " +
    "mkdir -p \"$(dirname \"$dst\")\"; " +
    "if [ -f \"$src\" ]; then cp -f \"$src\" \"$dst\"; fi; " +
    "if command -v gtk-update-icon-cache >/dev/null 2>&1; then " +
    "  gtk-update-icon-cache -f -t \"$HOME/.local/share/icons/hicolor\" >/dev/null 2>&1 || true; " +
    "fi; " +
    "if command -v update-desktop-database >/dev/null 2>&1; then " +
    "  update-desktop-database \"$HOME/.local/share/applications\" >/dev/null 2>&1 || true; " +
    "fi";

function Component()
{
}

Component.prototype.createOperations = function()
{
    component.createOperations();
    var destino = installer.value("TargetDir");
    var home = installer.value("HomeDir");
    var iconoOrigen = destino + "/Imagenes/logo_256.png";
    var iconoUsuario = home + "/.local/share/icons/hicolor/256x256/apps/funshienginegl.png";

    component.addOperation("Execute", "sh", "-c", INSTALAR_ICONO, iconoOrigen, iconoUsuario,
        "UNDOEXECUTE", "rm", "-f", iconoUsuario);

    component.addOperation("CreateDesktopEntry",
        home + "/.local/share/applications/FunshiEngineGL.desktop",
        "Type=Application\n" +
        "Name=FunshiEngineGL\n" +
        "Comment=Motor grafico y editor de escenas 2D/3D\n" +
        "Exec=\"" + destino + "/FunshiEngineGL\" %f\n" +
        "Path=" + destino + "\n" +
        "Icon=" + iconoOrigen + "\n" +
        "StartupWMClass=FunshiEngineGL\n" +
        "Terminal=false\n" +
        "Categories=Development;Graphics;\n" +
        "MimeType=application/x-funshi-proyecto;");
}
