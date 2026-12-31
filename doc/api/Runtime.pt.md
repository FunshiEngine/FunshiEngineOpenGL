# Referência da API — Runtime

[Español](Runtime.md) · [English](Runtime.en.md) · **Português** · [Русский](Runtime.ru.md) · [Deutsch](Runtime.de.md) · [日本語](Runtime.ja.md)

Pontos de entrada e núcleo de execução do jogo exportado, sem código do editor. Contém `NucleoRuntimeJuego` (carga de cena, ações de entrada, ciclo de atualização e renderização, pausa e entrada por toque), o `main` de desktop com GLFW e ImGui e a inicialização no Android com GameActivity e EGL, incluindo a extração dos assets do APK para o disco.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Runtime/Android/GestorAssetsAndroid.h`](../../FunshiEngineGL/src/Runtime/Android/GestorAssetsAndroid.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool sincronizarAssetsADisco(AAssetManager * manager,const std::string & internalDataPath,const std::string & versionBuild,std::string & directorioDatosOut)` | Extrai `assets/Data/` do APK para `internalDataPath/Data/` quando a chave de versão (versão de build mais `funshi_build_id.txt`) for diferente da armazenada em `.funshi_version`; copia conforme o manifesto ou, se ele não existir, uma lista fixa de pastas, e escreve a nova chave. Retorna o diretório de dados em `directorioDatosOut` e `false` se faltarem o gerenciador ou o caminho. |

## [`Runtime/Android/GestorAssetsAndroid.cpp`](../../FunshiEngineGL/src/Runtime/Android/GestorAssetsAndroid.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool copiarArchivoAsset(AAssetManager * manager,const std::string & rutaAsset,const fs::path & destino)` | Copia um asset do APK para o arquivo `destino` em blocos de 64 KiB, criando as pastas pai e truncando o arquivo. Retorna `false` se o asset não existir ou o arquivo não puder ser aberto ou escrito. |
| `void copiarDirectorioAsset(AAssetManager * manager,const std::string & dirAsset,const fs::path & dirDestino)` | Copia para `dirDestino` todos os arquivos listados pelo `AAssetManager` no diretório de assets indicado, sem descer a subdiretórios. |
| `bool copiarDesdeManifiesto(AAssetManager * manager,const fs::path & destino,int & copiadosOut)` | Lê `Data/funshi_manifest.txt` do APK e copia cada caminho listado (relativo a `Data/`) para `destino`, omitindo caminhos absolutos ou com `..`; deixa em `copiadosOut` a quantidade copiada. Retorna `false` se o manifesto não existir. |

## [`Runtime/Android/MainAndroid.cpp`](../../FunshiEngineGL/src/Runtime/Android/MainAndroid.cpp)

### `struct (anônimo)::EstadoAndroid`

Estado do aplicativo Android: display, superfície e contexto EGL, tamanho da superfície, flags de atividade e do ImGui, ponteiro de toque primário do ImGui, o `NucleoRuntimeJuego` e o diretório de dados extraído.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool iniciarEgl(EstadoAndroid & st,ANativeWindow * ventana)` | Inicializa o EGL sobre a janela nativa com uma configuração RGBA8 e profundidade de 24 bits, cria a superfície e um contexto OpenGL ES 3, torna-o atual e lê o tamanho da superfície. Retorna `false` se algum passo falhar. |
| `void iniciarImGuiAndroid(EstadoAndroid & st)` | Cria o contexto do ImGui sem arquivos ini nem log, com o tamanho da superfície e estilo escuro, e inicializa o backend OpenGL3 com `#version 300 es`. Não faz nada se já estava ativo. |
| `void apagarImGuiAndroid(EstadoAndroid & st)` | Desliga o backend OpenGL3 do ImGui e destrói seu contexto se ele estiver ativo. |
| `void apagarEgl(EstadoAndroid & st)` | Desliga o ImGui, libera o contexto atual, destrói o contexto e a superfície EGL, encerra o display e deixa os handles em seus valores nulos. |
| `void actualizarMargenesSeguros(android_app * app,EstadoAndroid & st)` | Lê os insets de recorte da tela e das barras do sistema da `GameActivity` e passa ao núcleo margens seguras de UI, usando a maior margem horizontal em ambos os lados. |
| `void manejarComando(android_app * app,int32_t cmd)` | Atende os comandos do ciclo de vida do app: ao criar a janela, inicializa o EGL, o backend de renderização, o ImGui e o núcleo; ao destruí-la, desliga o EGL; em pausa e retomada, chama `pausar` e `reanudar` do núcleo. |
| `void procesarEntradaTactil(android_app * app,EstadoAndroid & st)` | Drena os eventos de movimento da `GameActivity`, traduz cada ponteiro em uma `AccionToque` e o injeta no núcleo; o primeiro ponteiro pressionado também alimenta o mouse do ImGui até ser solto ou cancelado. |
| `JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM * vm,void *)` | Ponto de carregamento JNI da biblioteca: com `FUNSHI_JAVA`, entrega a JVM do app a `BackendJava`. Retorna `JNI_VERSION_1_6`. |
| `void android_main(android_app * app)` | Ponto de entrada do app Android: define `FUNSHI_SAVE_DIR`, sincroniza os assets com o disco e executa o loop que processa eventos do looper, entrada de toque, margens seguras, o frame do núcleo com ImGui e a troca de buffers EGL até que seja solicitada a destruição do app; ao sair, desliga o núcleo e o EGL. |

## [`Runtime/NucleoRuntimeJuego.h`](../../FunshiEngineGL/src/Runtime/NucleoRuntimeJuego.h)

### `class NucleoRuntimeJuego`

Núcleo de execução do jogo exportado independente da plataforma. Possui a `GameScene`, o carregamento a partir do diretório de dados com suas ações de entrada e configuração de desempenho, avança e desenha cada frame, gerencia a pausa do ciclo de vida móvel e injeta teclado e toques na cena; é usado pela inicialização do Android.

| Função | Descrição |
|---|---|
| `NucleoRuntimeJuego()` | Construtor padrão: deixa o núcleo sem cena, não iniciado e sem pausa. |
| `~NucleoRuntimeJuego()` | Destrutor: chama `apagar()` para interromper a simulação, descarregar os scripts e liberar a cena. |
| `bool iniciar(const std::string & directorioDatos)` | Desativa o hot reload de scripts, cria a `GameScene`, lê `JuegoExportado.json`, define a raiz de assets e a dimensão, carrega a cena inicial do catálogo exportado, as ações de entrada e seu perfil e a configuração de desempenho, e deixa a cena em modo jogo iniciada. Retorna `true` (inclusive se já estava iniciado). |
| `void pasoFrame(float deltaTime,int ancho,int alto)` | Avança a simulação da cena com `deltaTime`, limpa o framebuffer com a cor de fundo da cena e a desenha. Não faz nada se não estiver iniciado, se estiver em pausa ou se o tamanho não for positivo. |
| `void pausar()` | Pausa a simulação da cena e coloca em 0 os volumes mestre e de música do áudio. Não faz nada se não estiver iniciado ou se já estiver em pausa. |
| `void reanudar()` | Retoma a simulação da cena e restabelece para 1 os volumes mestre e de música. Não faz nada se não estiver iniciado ou se não estiver em pausa. |
| `bool pausado() const` | Indica se o núcleo se encontra em pausa. |
| `void fijarMargenesSegurosUI(float izquierda,float derecha,float arriba,float abajo)` | Passa à cena as margens seguras de tela, em pixels, para a interface gráfica. |
| `void inyectarTecla(int codigoGlfw,int accion)` | Registra na cena um evento de teclado com código e ação do GLFW para os scripts. |
| `void inyectarToque(int pointerId,AccionToque accion,float x,float y)` | Injeta um evento de toque: o ponteiro 0 também move o mouse e pressiona ou solta o botão esquerdo dos scripts; todos os ponteiros são expostos como entrada virtual `TOUCH_POINTER_<id>` (1 ao pressionar ou mover, 0 ao soltar) e como evento `onToque`. |
| `void inyectarTactilVirtual(const std::string & id,float valor)` | Define o valor de um controle de toque virtual identificado por `id` na entrada de scripts da cena. |
| `void apagar()` | Limpa o estado de simulação, descarrega os scripts e libera a cena; em seguida, desliga o runtime de scripts. Não faz nada se não tiver sido iniciado. |
| `bool cierreSolicitado() const` | Indica se um script solicitou o fechamento do jogo. |
| `GameScene * escena()` | Retorna a cena do jogo, ou `nullptr` se ele não tiver sido iniciado. |
| `const GameScene * escena() const` | Retorna a cena do jogo como ponteiro constante, ou `nullptr` se ele não tiver sido iniciado. |

### `enum NucleoRuntimeJuego::AccionToque`

Tipo de evento de um ponteiro de toque: `Presionar`, `Mover`, `Soltar` ou `Cancelar`.

## [`Runtime/main_juego.cpp`](../../FunshiEngineGL/src/Runtime/main_juego.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `static std::string redirigirSalidaALog(char * argv0)` | Redireciona `stdout` e `stderr` do jogo exportado para um arquivo `JuegoExportado_<fecha UTC>.log` na primeira pasta gravável de `RutasLog::candidatas`, e retorna o caminho do arquivo escolhido. |
| `static int EjecutarJuego(int argc,char * argv[])` | Executa o jogo exportado para desktop: redireciona a saída para um log, lê `JuegoExportado.json`, cria a janela GLFW com OpenGL 3.3 e ImGui, aplica o ícone, carrega a cena inicial, as ações de entrada e o desempenho, entra no estado `Playing` e executa o loop de atualização e renderização até a janela ser fechada; ao fechar, libera todos os recursos. Retorna 0, ou -1 se não conseguiu criar a janela. |
| `int WINAPI WinMain(HINSTANCE,HINSTANCE,LPSTR,int)` | Ponto de entrada do Windows sem console: converte a linha de comando UTF-16 em argumentos na página de código ativa, chama `EjecutarJuego` e libera as cópias. Retorna o código de `EjecutarJuego`. |
| `int main(int argc,char * argv[])` | Ponto de entrada fora do Windows: delega para `EjecutarJuego` e retorna seu resultado. |
