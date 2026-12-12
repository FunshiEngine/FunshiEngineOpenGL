; ============================================================================
;  FunshiEngineGL - Instalador Windows (Inno Setup 6)
; ============================================================================
;  PARA PUBLICAR UNA BETA / ALPHA / DEMO:
;    1. Edita MiVersion y MiCanal abajo. MiVersion tiene que coincidir con
;       FUNSHI_VERSION de FunshiEngineGL/CMakeLists.txt (la del .exe que se
;       empaqueta): al publicar desde GitHub Actions el numero sale del tag y
;       este archivo se reescribe solo, asi que ahi no hay que tocar nada.
;    2. Ejecuta HacerInstalador.bat (monta packaging/dist/ y compila este
;       script con ISCC). Alternativa manual: ISCC.exe FunshiEngineGL_setup.iss
;    3. El instalador queda en packaging/instalador/.
;
;  Cada canal genera un archivo distinto (evita confusiones entre builds):
;    Demo  -> FunshiEngineGL-0.5.0-demo-setup.exe
;    Alpha -> FunshiEngineGL-0.5.0-alpha-setup.exe
;    Beta  -> FunshiEngineGL-0.5.0-beta-setup.exe
; ============================================================================

#define MiNombre "FunshiEngineGL"
#define MiVersion "0.6.31"
#define MiCanal "alpha"          ; demo | alpha | beta | rc
#define MiExe "FunshiEngineGL.exe"
; MiEdicion se construye con + (expresion evaluada por ISPP): un literal de
; cadena no expande las {#...} internas y quedarian como texto crudo.
#define MiEdicion MiNombre + " " + MiVersion + " (" + MiCanal + ")"
#define MiId "{{62F2D6B7-8C4E-4A1B-B3D5-9E7A1F0C2B8A}}"

[Setup]
AppId={#MiId}
AppName={#MiEdicion}
AppVersion={#MiVersion}-{#MiCanal}
AppVerName={#MiEdicion}
AppPublisher=FunshiEngineGL
AppComments=Camara y editor de escenas 3D con OpenGL e ImGui
DefaultDirName={autopf}\FunshiEngineGL
DefaultGroupName=FunshiEngineGL
SetupIconFile=..\icon\app.ico
UninstallDisplayIcon={app}\{#MiExe}
Compression=lzma2
SolidCompression=yes
SourceDir=dist
OutputDir=instalador
OutputBaseFilename=FunshiEngineGL-{#MiVersion}-{#MiCanal}-setup
; x64 solamente: el proyecto usa Assimp/Bullet/GLFW de 64 bits (vcpkg x64-windows).
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
; Instalacion POR USUARIO, sin UAC: el motor no necesita escribir junto al
; ejecutable para funcionar. Toda escritura cuelga de la raiz que resuelve el
; propio motor (ProjectPaths::directorioBase): {app}\FunshiEngine-DATA si ahi se
; puede escribir y, si no, la carpeta del usuario. Con lowest, Inno mapea
; {autopf} a la version de usuario (%LOCALAPPDATA%\Programs), de modo que la
; carpeta de datos tambien queda en el perfil y nunca en Program Files.
; Verificado con el ejecutable real: con su carpeta de solo lectura no escribe
; nada ahi y todo cae en la carpeta de datos del usuario.
; Lo unico que puede pedir elevacion es el MSI del JDK de la seccion [Code],
; porque deja JAVA_HOME en el entorno de la maquina.
PrivilegesRequired=lowest
SetupLogging=yes
; Asociacion de los proyectos .fnep: Windows avisa al explorador al terminar.
ChangesAssociations=yes
; FunshiCLI se agrega al PATH del usuario si se instala la CLI.
ChangesEnvironment=yes

[Languages]
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

; ============================================================================
;  Componentes opcionales: FunshiEngineCLI, FunshiEngineAI y FunshiEngineMCP
;  no viajan dentro del instalador. Si se marcan, se descargan de la ultima
;  GitHub Release de cada repositorio (ver [Code]) y se extraen en
;  {app}\FunshiEngineCLI, {app}\FunshiEngineAI y {app}\FunshiEngineMCP.
;  Sin internet (o si una release todavia no existe) el motor se instala igual
;  y se avisa al final.
; ============================================================================
[Types]
Name: "motor"; Description: "Solo el motor y el editor"
Name: "completa"; Description: "Completa (descarga FunshiEngineCLI, FunshiEngineAI y FunshiEngineMCP)"
Name: "personalizada"; Description: "Personalizada"; Flags: iscustom

[Components]
Name: "motor"; Description: "FunshiEngineGL (motor y editor)"; Types: motor completa personalizada; Flags: fixed
Name: "cli"; Description: "FunshiEngineCLI: linea de comandos (se descarga de internet)"; Types: completa
Name: "ai"; Description: "FunshiEngineAI: asistente de escritorio (se descarga de internet)"; Types: completa
Name: "mcp"; Description: "FunshiEngineMCP: servidor MCP para agentes e IA (se descarga de internet)"; Types: completa

[Tasks]
Name: "desktopicon"; Description: "Crear acceso directo en el escritorio para {#MiNombre}"; GroupDescription: "Accesos directos en el escritorio:"
Name: "desktopicon_ai"; Description: "Crear acceso directo en el escritorio para FunshiEngineAI"; GroupDescription: "Accesos directos en el escritorio:"; Components: ai

[Files]
Source: "{#MiExe}"; DestDir: "{app}"; Flags: ignoreversion; AfterInstall: InstalarComponentes

Source: "*.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "Imagenes\*"; DestDir: "{app}\Imagenes"; Flags: ignoreversion recursesubdirs
Source: "Fuentes\*"; DestDir: "{app}\Fuentes"; Flags: ignoreversion recursesubdirs
Source: "include\*"; DestDir: "{app}\include"; Flags: ignoreversion recursesubdirs
Source: "..\..\..\LICENSE"; DestDir: "{app}\licencia"; Flags: ignoreversion
Source: "..\..\..\NOTICE"; DestDir: "{app}\licencia"; Flags: ignoreversion
Source: "..\..\..\THIRD_PARTY_NOTICES.md"; DestDir: "{app}\licencia"; Flags: ignoreversion

; ============================================================================
; Raiz compartida del ecosistema (FUNSHI_HOME = %LOCALAPPDATA%\FunshiEngine):
; separa los datos del usuario (proyectos, modelos IA, credenciales y registro)
; de la carpeta de binarios {app}, evitando duplicar FunshiEngine-DATA o borrar
; datos del usuario al actualizar/desinstalar.
; ============================================================================
[Dirs]
Name: "{localappdata}\FunshiEngine\FunshiEngine-DATA"
Name: "{localappdata}\FunshiEngine\registry"

[Icons]
Name: "{group}\{#MiNombre} {#MiVersion} ({#MiCanal})"; Filename: "{app}\{#MiExe}"; WorkingDir: "{app}"; IconFilename: "{app}\{#MiExe}"
Name: "{group}\Carpeta del proyecto (FunshiEngine-DATA)"; Filename: "{localappdata}\FunshiEngine\FunshiEngine-DATA"; WorkingDir: "{localappdata}\FunshiEngine"
Name: "{autodesktop}\{#MiNombre} {#MiVersion} ({#MiCanal})"; Filename: "{app}\{#MiExe}"; WorkingDir: "{app}"; IconFilename: "{app}\{#MiExe}"; Tasks: desktopicon
Name: "{group}\FunshiEngineAI"; Filename: "{app}\FunshiEngineAI\FunshiEngineAI.exe"; WorkingDir: "{app}\FunshiEngineAI"; IconFilename: "{app}\FunshiEngineAI\FunshiEngineAI.exe"; Components: ai; Check: AiListaParaAccesoDirecto
Name: "{autodesktop}\FunshiEngineAI"; Filename: "{app}\FunshiEngineAI\FunshiEngineAI.exe"; WorkingDir: "{app}\FunshiEngineAI"; IconFilename: "{app}\FunshiEngineAI\FunshiEngineAI.exe"; Components: ai; Tasks: desktopicon_ai; Check: AiListaParaAccesoDirecto

; Lo descargado no esta en [Files]: se borra a mano al desinstalar.
; Los datos de usuario en {localappdata}\FunshiEngine NO se borran.
[UninstallDelete]
Type: filesandordirs; Name: "{app}\FunshiEngineCLI"
Type: filesandordirs; Name: "{app}\FunshiEngineAI"
Type: filesandordirs; Name: "{app}\FunshiEngineMCP"

[Registry]
; Proyectos .fnep: doble clic abre el proyecto en el editor. HKA es HKCU con
; instalacion por usuario (PrivilegesRequired=lowest), asi no pide elevacion.
Root: HKA; Subkey: "Software\Classes\.fnep"; ValueType: string; ValueName: ""; ValueData: "FunshiEngine.Proyecto"; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Classes\FunshiEngine.Proyecto"; ValueType: string; ValueName: ""; ValueData: "Proyecto de FunshiEngine"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\FunshiEngine.Proyecto\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\{#MiExe},0"
Root: HKA; Subkey: "Software\Classes\FunshiEngine.Proyecto\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MiExe}"" ""%1"""

[Run]
Filename: "{app}\{#MiExe}"; Description: "Ejecutar {#MiNombre} ahora"; WorkingDir: "{app}"; Flags: nowait postinstall skipifsilent

; ============================================================================
;  Requisito de JDK
;
;  El backend Java del motor compila el .java del usuario con javac y lo carga
;  en una JVM, asi que necesita un JDK (no alcanza un JRE). El instalador NO
;  empaqueta ningun runtime: si falta, se ofrece descargarlo e instalarlo.
;  El motor (rutaLibjvm/javacEnRaiz en BackendJava.cpp) busca el JDK por su
;  cuenta en JAVA_HOME, en el registro y en las carpetas usuales, asi que con
;  que JAVA_HOME quede seteado alcanza.
; ============================================================================
#define JdkUrl "https://api.adoptium.net/v3/installer/latest/17/ga/windows/x64/jdk/hotspot/normal/eclipse"
; Nombres fijos publicados por el workflow de release de cada repositorio.
#define CliUrl "https://github.com/FunshiEngine/FunshiEngineCLI/releases/latest/download/FunshiEngineCLI-windows-x64.zip"
#define AiUrl "https://github.com/FunshiEngine/FunshiEngineAI/releases/latest/download/FunshiEngineAI-windows-x64.zip"
#define McpUrl "https://github.com/FunshiEngine/FunshiEngineMCP/releases/latest/download/FunshiEngineMCP-windows-x64.zip"

[Code]
const
  { El salto de linea va en una constante y no suelto como #13#10 porque ISPP
    (el preprocesador de Inno) interpreta cualquier linea que arranque con # como
    una directiva y aborta con "Unknown preprocessor directive". }
  NL = #13#10;

var
  JdkAdvertencia: string;
  ComponentesAdvertencia: string;
  PaginaDescarga: TDownloadWizardPage;
  CliDescargada, AiDescargada, McpDescargada: Boolean;
  CliIntentada, AiIntentada, McpIntentada: Boolean;
  ComponentesInstalados: Boolean;

{ Un JDK utilizable en <Raiz>: la biblioteca de la JVM Y el compilador. Comprobar
  solo jvm.dll daba un falso positivo con un JRE: el instalador decia "JDK
  detectado" y el motor no podia compilar ningun .java. El predicado es el mismo
  que aplica el motor (libjvmEnRaiz + javacEnRaiz en BackendJava.cpp), con los
  nombres de archivo de Windows. }
function JdkCompletoEn(const Raiz: string): Boolean;
begin
  Result := FileExists(Raiz + '\bin\server\jvm.dll') and
            FileExists(Raiz + '\bin\javac.exe');
end;

// JDK completo en <base>\<algo>\. Se recorren las carpetas donde los JDK se
// instalan de verdad en vez de consultar el registro, que en Pascal Script exige
// enumerar subclaves a mano.
function HayJdkEn(const Carpeta: string): Boolean;
var
  Buscador: TFindRec;
  Sub: string;
begin
  Result := False;
  if (Carpeta = '') or not DirExists(Carpeta) then Exit;
  if FindFirst(Carpeta + '\*', Buscador) then
  begin
    try
      repeat
        if (Buscador.Attributes and FILE_ATTRIBUTE_DIRECTORY) <> 0 then
        begin
          Sub := Buscador.Name;
          if JdkCompletoEn(Carpeta + '\' + Sub) then
          begin
            Result := True;
            Exit;
          end;
        end;
      until not FindNext(Buscador);
    finally
      FindClose(Buscador);
    end;
  end;
end;

// JAVA_HOME de la maquina. GetEnv solo ve el entorno del proceso de setup, que
// no incluye lo que se acaba de instalar, asi que para el JDK recien puesto se
// lee del registro.
function JavaHomeMaquina(): string;
var
  Valor: string;
begin
  Result := '';
  if RegQueryStringValue(HKEY_LOCAL_MACHINE,
      'SYSTEM\CurrentControlSet\Control\Session Manager\Environment',
      'JAVA_HOME', Valor) then
    Result := Valor;
end;

function DetectarJdk(): Boolean;
var
  Home: string;
begin
  { 1. JRE embebido junto al ejecutable: tiene que traer javac, igual que en
     cualquier otra ruta (si solo trae la JVM, el motor no puede compilar) }
  if JdkCompletoEn(ExpandConstant('{app}\jre')) then
  begin
    Result := True;
    Exit;
  end;
  { 2. JAVA_HOME, primero el del proceso y luego el de la maquina }
  if JdkCompletoEn(ExpandConstant('{env:JAVA_HOME}')) then
  begin
    Result := True;
    Exit;
  end;
  Home := JavaHomeMaquina();
  if (Home <> '') and JdkCompletoEn(Home) then
  begin
    Result := True;
    Exit;
  end;
  { 3. Instalaciones tipicas }
  Result := HayJdkEn(ExpandConstant('{commonpf}\Java')) or
            HayJdkEn(ExpandConstant('{commonpf}\Eclipse Adoptium')) or
            HayJdkEn(ExpandConstant('{commonpf}\Microsoft')) or
            HayJdkEn(ExpandConstant('{commonpf}\Amazon Corretto')) or
            HayJdkEn(ExpandConstant('{commonpf}\Zulu')) or
            HayJdkEn(ExpandConstant('{commonpf32}\Java')) or
            HayJdkEn(ExpandConstant('{localappdata}\Programs\Eclipse Adoptium'));
end;

{ ---------------------------------------------------------------------------
  Componentes descargables (FunshiEngineCLI / FunshiEngineAI)
  --------------------------------------------------------------------------- }

procedure AgregarAdvertencia(const Texto: string);
begin
  if ComponentesAdvertencia <> '' then
    ComponentesAdvertencia := ComponentesAdvertencia + NL;
  ComponentesAdvertencia := ComponentesAdvertencia + Texto;
end;

procedure InitializeWizard();
begin
  PaginaDescarga := CreateDownloadPage(SetupMessage(msgWizardPreparing),
    'Descargando los componentes elegidos...', nil);
end;

{ Descarga un componente a la carpeta temporal. Con la pagina visible se ve el
  progreso; en modo silencioso se usa DownloadTemporaryFile sin interfaz. Un
  fallo no corta la instalacion del motor: se recuerda para avisar al final. }
function DescargarComponente(const Url, Archivo, Nombre: string): Boolean;
begin
  Result := False;
  try
    if WizardSilent then
      Result := DownloadTemporaryFile(Url, Archivo, '', nil) > 0
    else
    begin
      PaginaDescarga.Clear;
      PaginaDescarga.Add(Url, Archivo, '');
      PaginaDescarga.Download;
      Result := True;
    end;
  except
    Result := False;
  end;
  if not Result then
    AgregarAdvertencia('No se pudo descargar ' + Nombre + ' (sin conexion o la ' +
      'release no esta disponible). Se puede volver a ejecutar el instalador mas tarde.');
end;

procedure DescargarComponentesElegidos();
begin
  if WizardIsComponentSelected('cli') and not CliIntentada then
  begin
    CliIntentada := True;
    CliDescargada := DescargarComponente('{#CliUrl}', 'FunshiEngineCLI.zip', 'FunshiEngineCLI');
  end;
  if WizardIsComponentSelected('ai') and not AiIntentada then
  begin
    AiIntentada := True;
    AiDescargada := DescargarComponente('{#AiUrl}', 'FunshiEngineAI.zip', 'FunshiEngineAI');
  end;
  if WizardIsComponentSelected('mcp') and not McpIntentada then
  begin
    McpIntentada := True;
    McpDescargada := DescargarComponente('{#McpUrl}', 'FunshiEngineMCP.zip', 'FunshiEngineMCP');
  end;
end;

{ La descarga se hace al confirmar en "Listo para instalar", con la barra de
  progreso de Inno. }
function NextButtonClick(CurPageID: Integer): Boolean;
begin
  Result := True;
  if (CurPageID = wpReady) and
     (WizardIsComponentSelected('cli') or WizardIsComponentSelected('ai') or WizardIsComponentSelected('mcp')) then
  begin
    PaginaDescarga.Show;
    try
      DescargarComponentesElegidos();
    finally
      PaginaDescarga.Hide;
    end;
  end;
end;

{ Extrae el .zip descargado en la carpeta de instalacion. Cada .zip trae su
  carpeta de primer nivel (FunshiEngineCLI o FunshiEngineAI). Se usa
  Expand-Archive de PowerShell, que viene con Windows 10/11. }
function ExtraerComponente(const Archivo, Nombre: string): Boolean;
var
  Codigo: Integer;
begin
  Result := Exec('powershell.exe',
    '-NoProfile -ExecutionPolicy Bypass -Command "Expand-Archive -LiteralPath ''' +
    ExpandConstant('{tmp}') + '\' + Archivo + ''' -DestinationPath ''' +
    ExpandConstant('{app}') + ''' -Force"',
    '', SW_HIDE, ewWaitUntilTerminated, Codigo) and (Codigo = 0);
  if not Result then
    AgregarAdvertencia('No se pudo extraer ' + Nombre + ' en la carpeta de instalacion.');
end;

{ PATH del usuario (HKCU\Environment): sin elevacion, como el resto. }
function PathUsuario(): string;
begin
  if not RegQueryStringValue(HKEY_CURRENT_USER, 'Environment', 'Path', Result) then
    Result := '';
end;

function PathContiene(const Path, Carpeta: string): Boolean;
begin
  Result := Pos(';' + Uppercase(Carpeta) + ';', ';' + Uppercase(Path) + ';') > 0;
end;

procedure AgregarAlPath(const Carpeta: string);
var
  Path: string;
begin
  Path := PathUsuario();
  if PathContiene(Path, Carpeta) then Exit;
  if (Path <> '') and (Copy(Path, Length(Path), 1) <> ';') then
    Path := Path + ';';
  RegWriteExpandStringValue(HKEY_CURRENT_USER, 'Environment', 'Path', Path + Carpeta);
end;

procedure QuitarDelPath(const Carpeta: string);
var
  Path: string;
  P: Integer;
begin
  Path := ';' + PathUsuario() + ';';
  P := Pos(';' + Uppercase(Carpeta) + ';', Uppercase(Path));
  if P = 0 then Exit;
  Delete(Path, P, Length(Carpeta) + 1);
  Path := Copy(Path, 2, Length(Path) - 2);
  RegWriteExpandStringValue(HKEY_CURRENT_USER, 'Environment', 'Path', Path);
end;

function AiListaParaAccesoDirecto(): Boolean;
begin
  Result := AiDescargada and FileExists(ExpandConstant('{app}\FunshiEngineAI\FunshiEngineAI.exe'));
end;

function EscaparJson(const S: string): string;
begin
  Result := S;
  StringChangeEx(Result, '\', '\\', True);
  StringChangeEx(Result, '"', '\"', True);
end;

function DirRegistroFunshi(): string;
begin
  Result := ExpandConstant('{localappdata}\FunshiEngine\registry');
end;

procedure RegistrarHerramientaJson(const Tool, Exe, DataDir, Transport: string);
var
  Dir, Archivo, Contenido: string;
begin
  Dir := DirRegistroFunshi();
  ForceDirectories(Dir);
  Archivo := Dir + '\' + Tool + '.json';
  Contenido := '{' + NL +
    '  "schemaVersion": 1,' + NL +
    '  "tool": "' + EscaparJson(Tool) + '",' + NL +
    '  "executable": "' + EscaparJson(Exe) + '"';
  if DataDir <> '' then
    Contenido := Contenido + ',' + NL + '  "dataDir": "' + EscaparJson(DataDir) + '"';
  if Transport <> '' then
  begin
    Contenido := Contenido + ',' + NL +
      '  "command": "' + EscaparJson(Exe) + '",' + NL +
      '  "args": [],' + NL +
      '  "transport": "' + EscaparJson(Transport) + '"';
  end;
  Contenido := Contenido + NL + '}' + NL;
  SaveStringToFile(Archivo, Contenido, False);
end;

procedure InstalarComponentes();
var
  DataDir: string;
begin
  if ComponentesInstalados then Exit;
  ComponentesInstalados := True;
  DataDir := ExpandConstant('{localappdata}\FunshiEngine\FunshiEngine-DATA');
  RegistrarHerramientaJson('engine', ExpandConstant('{app}\{#MiExe}'), DataDir, '');
  if CliDescargada and ExtraerComponente('FunshiEngineCLI.zip', 'FunshiEngineCLI') then
  begin
    AgregarAlPath(ExpandConstant('{app}\FunshiEngineCLI'));
    RegistrarHerramientaJson('cli', ExpandConstant('{app}\FunshiEngineCLI\FunshiCLI.exe'), DataDir, '');
  end;
  if AiDescargada and ExtraerComponente('FunshiEngineAI.zip', 'FunshiEngineAI') then
    RegistrarHerramientaJson('ai', ExpandConstant('{app}\FunshiEngineAI\FunshiEngineAI.exe'), '', '');
  if McpDescargada and ExtraerComponente('FunshiEngineMCP.zip', 'FunshiEngineMCP') then
  begin
    AgregarAlPath(ExpandConstant('{app}\FunshiEngineMCP'));
    RegistrarHerramientaJson('mcp', ExpandConstant('{app}\FunshiEngineMCP\FunshiMCP.exe'), DataDir, 'stdio');
  end;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  Dir: string;
begin
  if CurUninstallStep = usPostUninstall then
  begin
    QuitarDelPath(ExpandConstant('{app}\FunshiEngineCLI'));
    QuitarDelPath(ExpandConstant('{app}\FunshiEngineMCP'));
    Dir := DirRegistroFunshi();
    DeleteFile(Dir + '\engine.json');
    DeleteFile(Dir + '\cli.json');
    DeleteFile(Dir + '\ai.json');
    DeleteFile(Dir + '\mcp.json');
  end;
end;

{ Preparacion: si no hay JDK, se ofrece traer Adoptium Temurin 17. El MSI se
  instala con FeatureEnvironment para que ademas deje JAVA_HOME en la maquina.
  Nunca se aborta la instalacion del motor por esto: si el usuario no quiere o
  no hay red, se sigue y se avisa al final. }
function PrepareToInstall(var NeedsRestart: Boolean): string;
var
  Msi: string;
  Bytes: Int64;
  Codigo: Integer;
begin
  Result := '';
  NeedsRestart := False;
  JdkAdvertencia := '';

  { En modo silencioso no hay pagina "Listo para instalar": los componentes
    elegidos (/COMPONENTS=cli,ai) se descargan aca. }
  if WizardSilent then
    DescargarComponentesElegidos();

  if DetectarJdk() then
    Exit;

  if WizardSilent then
    Exit;  { en /VERYSILENT no se pregunta nada }

  if MsgBox('No se encontro un JDK (Java Development Kit) en este equipo.' + NL + NL +
            'Los scripts Java del motor necesitan un JDK porque compila los .java ' +
            'del proyecto con javac antes de cargarlos en la JVM. Sin el, el editor ' +
            'abre igual pero los scripts Java no van a funcionar.' + NL + NL +
            'Deseas descargar e instalar Temurin JDK 17 ahora? Son unos 190 MB y ' +
            'requiere conexion a internet.',
            mbConfirmation, MB_YESNO) = IDNO then
  begin
    JdkAdvertencia := 'No se instalo un JDK, asi que los scripts Java no van a funcionar.';
    Exit;
  end;

  { DownloadTemporaryFile deja el archivo en la carpeta temporal con el nombre
    pedido y muestra el progreso con su propio dialogo cuando
    OnDownloadProgress es nil. Si algo falla (sin red, URL caida) levanta
    excepcion, de ahi el except. }
  Msi := ExpandConstant('{tmp}\temurin-jdk17.msi');
  try
    Bytes := DownloadTemporaryFile('{#JdkUrl}', 'temurin-jdk17.msi', '', nil);
  except
    Bytes := 0;
  end;
  if (Bytes <= 0) or not FileExists(Msi) then
  begin
    JdkAdvertencia := 'No se pudo descargar el JDK, asi que los scripts Java no van ' +
                     'a funcionar.';
    Exit;
  end;

  { FeatureMain: el JDK. FeatureEnvironment: deja JAVA_HOME y el PATH.
    FeatureJavaHome/FeatureJarFileRunWith: completan la instalacion estandar.
    /qn es la instalacion silenciosa del propio MSI. }
  if not Exec(Msi,
    '/qn /norestart ADDLOCAL=FeatureMain,FeatureEnvironment,FeatureJavaHome,FeatureJarFileRunWith',
    '', SW_HIDE, True, Codigo) then
  begin
    JdkAdvertencia := 'No se pudo lanzar el instalador del JDK. Los scripts Java no ' +
                     'van a funcionar hasta instalar un JDK.';
    Exit;
  end;

  if (Codigo <> 0) then
  begin
    JdkAdvertencia := 'La instalacion del JDK termino con codigo ' + IntToStr(Codigo) +
      '. Los scripts Java no van a funcionar hasta instalar un JDK.';
    Exit;
  end;

  { El MSI se instala por maquina, asi que ESTE es el paso que puede pedir
    elevacion aunque el resto de la instalacion no la pida.
    El MSI deja JAVA_HOME en el entorno de la maquina, pero este proceso ya
    estaba corriendo y no lo ve. No hace falta pasarselo a mano: el motor
    descubre el JDK por su cuenta en el registro y en Program Files, asi que
    lo encuentra igual aunque JAVA_HOME no sea visible todavia. }
  if not DetectarJdk() then
    JdkAdvertencia := 'El JDK se instalo, pero no se pudo localizar. Si los scripts Java ' +
                     'no funcionan, reinicia Windows o configura JAVA_HOME a mano.';
end;

{ Al terminar se extraen los componentes descargados y, si falto el JDK o
  algun componente, se avisa una vez con un mensaje claro. }
procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep <> ssPostInstall then Exit;
  InstalarComponentes();
  if JdkAdvertencia <> '' then
    SuppressibleMsgBox(JdkAdvertencia + NL + NL +
           'Se puede instalar despues desde https://adoptium.net',
           mbInformation, MB_OK, IDOK);
  if ComponentesAdvertencia <> '' then
    SuppressibleMsgBox(ComponentesAdvertencia, mbInformation, MB_OK, IDOK);
end;
