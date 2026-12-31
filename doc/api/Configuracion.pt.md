# Referência da API — Configuracion

[Español](Configuracion.md) · [English](Configuracion.en.md) · **Português** · [Русский](Configuracion.ru.md) · [Deutsch](Configuracion.de.md) · [日本語](Configuracion.ja.md)

Configuração persistente do editor e gerenciamento de projetos em disco. Resolve a raiz de dados `FunshiEngine-DATA` e os caminhos de cada projeto, lê e escreve em JSON a configuração geral e a de projeto (aparência, atalhos de teclado, desempenho, temas, aplicativos externos por extensão) e mantém o registro de projetos, os arquivos `.fnep`, a importação de projetos e a publicação do local do motor para outras ferramentas.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Configuracion/Apariencia.h`](../../FunshiEngineGL/src/Configuracion/Apariencia.h)

### `enum RolTema`

Enumeração dos papéis de cor da interface que o usuário pode personalizar: `FondoVentana`, `FondoPanel`, `FondoPopup`, `Texto`, `TextoAtenuado`, `Borde`, `BarraMenu`, `BarraTitulo` e `Campo`. `Count` indica a quantidade de papéis e define o tamanho de `Apariencia::roles`.

### `enum RolEstado`

Enumeração das cores de estado da interface: `Error`, `Aviso`, `Exito` e `Atenuado`; `Count` dá a quantidade e indexa `Apariencia::estados`.

### `enum SkyboxPreset`

Enumeração dos presets procedurais do skybox do viewport: `Personalizado` (usa as cores de fundo definidas pelo usuário), `DiaDespejado`, `Atardecer`, `NocheEstrellada`, `Nublado` e `Estudio`. Seus valores inteiros são persistidos na configuração.

### `struct ColorOpcional`

Cor RGBA que pode ser personalizada ou não. Quando `personalizado` é falso, o valor de `rgba` é ignorado e quem o consome usa a cor do tema; é usada pelos papéis, estados, destaque e marcadores de `Apariencia`.

| Função | Descrição |
|---|---|
| `void fijar(float r,float g,float b,float a=1.0f)` | Marca a cor como personalizada e atribui os componentes `r`, `g`, `b` e `a` (alfa 1 por padrão). |
| `void restablecer()` | Restaura a cor para o estado inicial: não personalizada e RGBA (0, 0, 0, 1). |

### `struct Apariencia`

Perfil de aparência do editor: tema claro ou escuro, modo preto e branco, cor de destaque, cores do céu do viewport ou preset de skybox, raio do esmaecimento do piso, cor do wireframe dos colliders e cores personalizáveis por papel, estado, destaque e marcadores de luzes e câmeras. É salvo na configuração geral e consumido pelo tema do ImGui e pela renderização do viewport por meio de `AparienciaUtil`.

| Função | Descrição |
|---|---|
| `ColorOpcional & rol(RolTema r)` | Retorna uma referência modificável à cor personalizável do papel `r`. |
| `const ColorOpcional & rol(RolTema r) const` | Retorna uma referência constante à cor personalizável do papel `r`. |
| `ColorOpcional & estado(RolEstado e)` | Retorna uma referência modificável à cor do estado `e`. |
| `const ColorOpcional & estado(RolEstado e) const` | Retorna uma referência constante à cor do estado `e`. |
| `void restablecer()` | Restaura o perfil completo para os valores padrão de `Apariencia`. |

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline bool operator ==(const ColorOpcional & a,const ColorOpcional & b)` | Compara dois `ColorOpcional`: são iguais se ambos não forem personalizados, ou se ambos forem e tiverem os quatro componentes idênticos. |
| `inline bool operator !=(const ColorOpcional & a,const ColorOpcional & b)` | Retorna a negação de `operator==` entre dois `ColorOpcional`. |
| `inline bool operator ==(const Apariencia & a,const Apariencia & b)` | Compara dois perfis de aparência campo a campo: destaque, fundos, cor do collider, papéis, estados, flags de tema, preset de skybox, raio de desfoque, realce e marcadores. |
| `inline bool operator !=(const Apariencia & a,const Apariencia & b)` | Retorna a negação de `operator==` entre duas `Apariencia`. |
| `inline float luminancia(float r,float g,float b)` | Retorna a luminância linear de uma cor RGB com os coeficientes 0.2126, 0.7152 e 0.0722. |
| `inline void aGris(const float in[3],float out[3])` | Converte a cor `in` para cinza, escrevendo sua luminância nos três componentes de `out`. |
| `inline bool esSkyboxPresetValido(int valor)` | Retorna `true` se `valor` estiver no intervalo de presets de skybox válidos. |
| `inline SkyboxPreset skyboxPresetDesdeEntero(int valor)` | Converte um inteiro em `SkyboxPreset`; retorna `Personalizado` se o valor estiver fora do intervalo. |
| `inline const char * claveSkyboxPreset(SkyboxPreset p)` | Retorna a chave de texto de um preset de skybox (`"personalizado"`, `"dia_despejado"`, `"atardecer"`, `"noche_estrellada"`, `"nublado"` ou `"estudio"`) usada ao serializar. |
| `inline SkyboxPreset skyboxPresetDesdeClave(const char * clave)` | Converte uma chave de texto em `SkyboxPreset`; retorna `Personalizado` se a chave for nula ou não for reconhecida. |
| `inline SkyboxPreset skyboxPresetEfectivo(const Apariencia & ap)` | Retorna o preset de skybox realmente aplicado: `Personalizado` se o modo preto e branco estiver ativo, ou o preset salvo validado caso contrário. |
| `inline void fondoEfectivoSuperior(const Apariencia & ap,float out[3])` | Escreve em `out` a cor da parte superior do céu: branco ou preto de acordo com o tema no modo preto e branco, a cor fixa do preset ativo ou `fondoSuperior` se o preset for `Personalizado`. |
| `inline void fondoEfectivoInferior(const Apariencia & ap,float out[3])` | Escreve em `out` a cor da parte inferior do céu: branco ou preto de acordo com o tema no modo preto e branco, a cor fixa do preset ativo ou `fondoInferior` se o preset for `Personalizado`. |
| `inline void fondoEfectivo(const Apariencia & ap,float out[3])` | Escreve em `out` a média das cores efetivas superior e inferior do céu, usada como cor de fundo única. |
| `inline void colorColliderEfectivo(const Apariencia & ap,bool colorPersonalizado,const float colorPropio[4],float out[4])` | Escreve em `out` a cor do wireframe de um collider: usa `colorPropio` se `colorPersonalizado` for verdadeiro e não for nulo, ou a cor global do perfil; no modo preto e branco força o RGB para preto (tema claro) ou branco (tema escuro) conservando o alfa. |
| `inline void colorColliderEfectivo(const Apariencia & ap,float out[4])` | Escreve em `out` a cor global do wireframe de colliders, sem cor própria do componente. |
| `inline void grillaEfectiva(const Apariencia & ap,const float componente[3],float out[3])` | Escreve em `out` a cor da grade: o `componente` recebido ou, no modo preto e branco, preto com tema claro e branco com tema escuro. |
| `inline void ejeContraste(const float base[3],const float grilla[3],float out[3])` | Ajusta a cor de um eixo para que sua luminância difira da da grade em pelo menos `kContrasteEjeMin`, escalando `base` para mais escuro ou mais claro (fator máximo 3, componentes recortados em 1). Se já houver contraste suficiente ou a base for preta, copia `base` sem alterações. |
| `inline const char * claveRolTema(RolTema r)` | Retorna a chave JSON de um papel de tema (por exemplo `"fondoVentana"` ou `"texto"`); retorna uma string vazia para `Count`. |
| `inline const char * claveRolEstado(RolEstado e)` | Retorna a chave JSON de um papel de estado (`"error"`, `"aviso"`, `"exito"` ou `"atenuado"`); retorna uma string vazia para `Count`. |
| `inline float luminanciaRelativa(const float c[3])` | Calcula a luminância relativa sRGB de uma cor de acordo com a WCAG: recorta cada componente para [0, 1], lineariza-o e aplica os coeficientes 0.2126, 0.7152 e 0.0722. |
| `inline float contraste(const float a[3],const float b[3])` | Retorna a razão de contraste WCAG entre duas cores, `(L1 + 0.05) / (L2 + 0.05)` com L1 sendo a maior luminância relativa; o resultado fica entre 1 e 21. |
| `inline void resaltadoEfectivo(const Apariencia & ap,float out[3])` | Escreve em `out` a cor de destaque da seleção: a cor personalizada de `resaltado` ou, se não houver, a cor de destaque do tema; no modo preto e branco usa preto com tema claro e branco com tema escuro. |
| `inline void marcadorEfectivo(const Apariencia & ap,const ColorOpcional & c,const float porDefecto[3],float out[3])` | Escreve em `out` a cor de um marcador do viewport (luz ou câmera): a de `c` se for personalizada ou `porDefecto` caso contrário; no modo preto e branco, converte-a em cinza por luminância. |

## [`Configuracion/AppsPorExtension.h`](../../FunshiEngineGL/src/Configuracion/AppsPorExtension.h)

### `struct AppsPorExtension::detalle::Cache`

Cache em memória do mapa extensão → aplicativo lido do disco. Guarda o caminho, se o arquivo existia, sua data de modificação, o mapa e se a entrada é válida.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline std::string rutaPorDefecto()` | Retorna o caminho do arquivo `AppsPorExtension.json`, localizado na mesma pasta que a configuração geral. |
| `inline std::string normalizarExtension(std::string ext)` | Normaliza uma extensão: remove espaços nas extremidades, antepõe um ponto se faltar e a converte em minúsculas. Retorna uma string vazia se a entrada só tinha espaços. |
| `inline std::string recortar(std::string s)` | Retorna a string sem espaços em branco no início nem no final. |
| `inline std::string nombreLegible(const std::string & comandoApp)` | Retorna o nome de arquivo do comando de um aplicativo externo (o último componente do caminho) para mostrá-lo na interface; se não houver componente de arquivo, retorna o comando recortado, e vazio se o comando for vazio. |
| `inline std::mutex & mutexCache()` | Retorna o mutex estático que protege o acesso ao cache do mapa de aplicativos. |
| `inline Cache & cache()` | Retorna a instância estática única do cache do mapa de aplicativos. |
| `inline std::string resolverRuta(const std::string & ruta)` | Retorna `ruta`, ou o caminho padrão de `AppsPorExtension.json` se estiver vazio. |
| `inline std::map<std::string,std::string> cargarSinCache(const std::string & ruta)` | Lê o JSON de `ruta` sem usar o cache e retorna o mapa de extensões normalizadas para comandos; aceita as entradas sob a chave `"apps"` ou na raiz e ignora valores que não sejam texto ou fiquem vazios. |
| `inline std::map<std::string,std::string> leerTodos(const std::string & rutaArchivo={})` | Retorna o mapa completo extensão → comando de aplicativo. Reutiliza o cache se o caminho, a existência do arquivo e sua data de modificação não mudaram; caso contrário, recarrega do disco. Adquire o mutex do cache. |
| `inline std::string obtener(const std::string & extension,const std::string & rutaArchivo={})` | Retorna o comando de aplicativo externo atribuído a `extension` (normalizada), ou uma string vazia se não houver nenhum, caso em que o arquivo é aberto com o editor de texto do motor. |
| `inline void guardarMapa(const std::map<std::string,std::string> & mapa,const std::string & rutaArchivo={})` | Escreve o mapa normalizado em disco com o formato `{"version": 1, "apps": {...}}` por meio de `ConfigPersistence::escribirJson` e atualiza o cache com o mapa e a nova data de modificação sob o mutex. |
| `inline void establecer(const std::string & extension,const std::string & comandoApp,const std::string & rutaArchivo={})` | Atribui `comandoApp` à extensão indicada e salva o mapa em disco; se o comando ficar vazio, remove a entrada. Não faz nada se a extensão for vazia. |
| `inline void quitar(const std::string & extension,const std::string & rutaArchivo={})` | Remove o aplicativo atribuído à extensão e salva o mapa; equivale a `establecer` com um comando vazio. |
| `inline void invalidarCache()` | Esvazia o cache do mapa de aplicativos sob o mutex, de modo que a próxima leitura volte a ler o arquivo. |

## [`Configuracion/AtajosTecladoEditor.h`](../../FunshiEngineGL/src/Configuracion/AtajosTecladoEditor.h)

### `enum AccionEditor`

Enumeração das ações do editor que podem ser atribuídas a um atalho de teclado: movimento da câmera, captura do cursor, salvar, desfazer e refazer, seleção, mostrar ou ocultar a interface, controle da simulação, modos do gizmo e guias de eixo. `Total` dá a quantidade de ações e indexa os arrays de combinações e metadados.

### `enum CategoriaAtajoEditor`

Enumeração das categorias em que os atalhos do editor são agrupados na interface de configuração: `Navegacion`, `Edicion`, `Interfaz`, `Simulacion` e `Gizmo`.

### `struct CombinacionTecla`

Combinação de teclado atribuída a uma ação: nome canônico da tecla no formato GLFW sem prefixo (por exemplo, `"W"`, `"SPACE"`, `"F5"`, `"D1"`) e os modificadores Ctrl, Shift e Alt. Uma combinação sem tecla e sem modificadores é vazia.

| Função | Descrição |
|---|---|
| `bool tieneModificadores() const` | Retorna `true` se a combinação incluir pelo menos um dos modificadores Ctrl, Shift ou Alt. |
| `bool vacia() const` | Retorna `true` se a combinação não tiver tecla nem modificadores, ou seja, se a ação não estiver atribuída. |
| `bool operator ==(const CombinacionTecla & o) const` | Retorna `true` se ambas as combinações têm a mesma tecla e os mesmos modificadores. |
| `bool operator !=(const CombinacionTecla & o) const` | Retorna a negação de `operator==` entre duas combinações. |
| `std::string formatear() const` | Retorna o texto legível da combinação, por exemplo `"Ctrl+Shift+S"`; as teclas numéricas `D0`–`D9` são mostradas como seu dígito, uma combinação apenas de modificadores omite o `+` final e uma vazia retorna `"Sin asignar"`. |

### `struct MetadatoAccionEditor`

Metadados estáticos de uma ação do editor: chave JSON, rótulo para a interface, categoria, combinação padrão, se é um movimento contínuo (sem modificadores, avaliado enquanto a tecla permanece pressionada) e se é disparada apenas com modificadores.

### `class MapaAtajosEditor`

Mapa de atalhos do editor: guarda uma `CombinacionTecla` para cada `AccionEditor` e oferece a tabela de nomes e códigos de teclas GLFW, os metadados de cada ação, valores padrão para projetos 3D e 2D, consultas de correspondência com eventos de teclado e detecção de conflitos.

| Função | Descrição |
|---|---|
| `MapaAtajosEditor()` | Construtor: inicializa todas as ações com suas combinações padrão do modo 3D. |
| `static inline const std::array<std::pair<const char *,int>,85> & tablaTeclas()` | Retorna a tabela estática de 85 pares nome canônico → código de tecla GLFW (letras, dígitos `D0`–`D9`, sinais, teclas de navegação, F1–F12, teclado numérico e `LEFT_SHIFT`). |
| `static inline std::string normalizarNombre(const std::string & raw)` | Converte o nome de tecla em maiúsculas e converte um dígito avulso em sua forma canônica com prefixo `D` (por exemplo `"1"` → `"D1"`). |
| `static inline int codigoDeNombre(const std::string & nombre)` | Retorna o código GLFW correspondente ao nome de tecla normalizado, incluindo Shift, Control e Alt de ambos os lados; retorna -1 se o nome estiver vazio ou não for reconhecido. |
| `static inline std::string nombreDeCodigo(int codigo)` | Retorna o nome canônico de um código de tecla GLFW, incluindo os modificadores direitos e de control ou alt; retorna uma string vazia se o código não constar na tabela. |
| `static inline bool esModificadorPuro(int codigo)` | Retorna `true` se o código GLFW corresponder a uma tecla modificadora (Shift, Control, Alt ou Super, esquerda ou direita; códigos 340 a 347). |
| `static inline const char * nombreCategoria(CategoriaAtajoEditor cat)` | Retorna o nome visível de uma categoria de atalhos; `Gizmo` é mostrado como `"Gizmo y guias"` e um valor desconhecido como `"General"`. |
| `static inline const std::array<MetadatoAccionEditor,kTotalAccionesEditor> & metadatos()` | Retorna a tabela estática de metadados de todas as ações do editor, com sua chave JSON, rótulo, categoria e combinação padrão (por exemplo WASD para a câmera, Ctrl+S para salvar e F5–F7 para a simulação). |
| `static inline const MetadatoAccionEditor & metadato(AccionEditor accion)` | Retorna os metadados da ação indicada. |
| `static inline bool accionPorClaveJson(const std::string & clave,AccionEditor & out)` | Busca a ação cuja chave JSON coincide com `clave` e a escreve em `out`. Retorna `false` se não existir nenhuma. |
| `static inline MapaAtajosEditor porDefecto3D()` | Retorna um mapa com as combinações padrão para projetos 3D. |
| `static inline MapaAtajosEditor porDefecto2D()` | Retorna um mapa com as combinações padrão para projetos 2D, no qual frente e trás usam Espaço e Shift esquerdo, e subir e descer usam W e S. |
| `void restablecer(bool modo2D=false)` | Restaura todas as ações para sua combinação padrão, na variante 2D se `modo2D` for verdadeiro. |
| `void restablecerAccion(AccionEditor accion,bool modo2D=false)` | Restaura uma ação para sua combinação padrão; no modo 2D troca as teclas de frente/trás e subir/descer da câmera. |
| `const CombinacionTecla & obtener(AccionEditor accion) const` | Retorna a combinação atribuída à ação. |
| `void establecer(AccionEditor accion,CombinacionTecla combinacion)` | Atribui uma combinação a uma ação aplicando suas restrições: em ações apenas de modificadores descarta a tecla, normaliza o nome da tecla, ignora a atribuição se a tecla não for reconhecida, apaga os modificadores se a tecla ficar vazia e em movimentos contínuos sempre os descarta. |
| `bool coincide(AccionEditor accion,int codigoGlfw,int modsGlfw) const` | Retorna `true` se o código de tecla e a máscara de modificadores de um evento GLFW coincidirem exatamente com a combinação da ação; retorna `false` se a ação não tiver tecla. |
| `bool coincideModificadores(AccionEditor accion,bool ctrl,bool shift,bool alt) const` | Retorna `true` se a ação estiver atribuída apenas a modificadores e o estado de Ctrl, Shift e Alt recebido coincidir exatamente com eles. |
| `bool coincideModificadoresGlfw(AccionEditor accion,int modsGlfw) const` | Igual a `coincideModificadores`, mas recebe a máscara de modificadores GLFW (`0x1` Shift, `0x2` Ctrl, `0x4` Alt). |
| `bool coincideTecla(AccionEditor accion,int codigoGlfw) const` | Retorna `true` se o código de tecla GLFW coincidir com a tecla da ação, sem comparar modificadores; é usado para ações de movimento contínuo. |
| `std::vector<AccionEditor> conflictosPara(AccionEditor accion) const` | Retorna as demais ações que têm exatamente a mesma combinação que `accion`; a lista fica vazia se a ação não estiver atribuída. |
| `bool operator ==(const MapaAtajosEditor & o) const` | Retorna `true` se ambos os mapas têm as mesmas combinações para todas as ações. |
| `bool operator !=(const MapaAtajosEditor & o) const` | Retorna a negação de `operator==` entre dois mapas de atalhos. |

### `struct GestorPerfilesAtajosEditor`

Gerenciador de perfis de atalhos do editor: contém os perfis globais 3D e 2D, perfis personalizados por nome e a atribuição de perfil a cada projeto. Resolve o mapa ativo conforme o projeto e sua dimensão, e é persistido dentro da configuração do editor.

| Função | Descrição |
|---|---|
| `static inline bool esReservado(const std::string & id)` | Retorna `true` se o identificador for reservado: vazio, `"__global_3d__"`, `"__global_2d__"` ou `"__auto__"`. |
| `void restablecer()` | Restaura os perfis globais para seus valores padrão e remove os perfis personalizados e as atribuições por projeto. |
| `const MapaAtajosEditor & resolverParaProyecto(const std::string & nombreProyecto,bool esProyecto2D) const` | Retorna o mapa de atalhos que corresponde ao projeto: o perfil atribuído, se existir; se não houver atribuição válida, o global 2D ou 3D conforme `esProyecto2D`. |
| `std::string perfilAsignadoA(const std::string & nombreProyecto) const` | Retorna o identificador do perfil atribuído ao projeto, ou uma string vazia se não houver atribuição, se ficar em automático ou se o perfil personalizado atribuído não existir. |
| `void asignarPerfilAProyecto(const std::string & nombreProyecto,const std::string & perfilId)` | Atribui um perfil a um projeto se o perfil for global ou um personalizado existente; com identificador vazio ou `"__auto__"`, remove a atribuição para que o perfil automático seja usado. |
| `bool crearPerfil(const std::string & nombre,const MapaAtajosEditor & base)` | Cria um perfil personalizado com o nome e o mapa base indicados. Retorna `false` se o nome for reservado ou já existir. |
| `std::string crearOAsignarPerfilParaProyecto(const std::string & nombreProyecto,bool esProyecto2D)` | Garante que o projeto tenha um perfil próprio chamado `"Proyecto: <nombre>"`, criando-o como cópia do mapa resolvido atualmente se não existir, e o atribui ao projeto. Retorna o nome do perfil ou uma string vazia se o nome do projeto estiver vazio. |
| `bool eliminarPerfil(const std::string & nombre)` | Remove um perfil personalizado e retira as atribuições de projetos que o usavam. Retorna `false` se o nome for reservado ou não existir. |
| `MapaAtajosEditor * obtenerMutable(const std::string & perfilId)` | Retorna um ponteiro modificável para o perfil indicado (global ou personalizado), ou `nullptr` se não existir. |
| `const MapaAtajosEditor & obtener(const std::string & perfilId,bool fallback2D=false) const` | Retorna o perfil indicado; se não existir, retorna o global 2D ou 3D de acordo com `fallback2D`. |
| `void renombrarProyecto(const std::string & anterior,const std::string & nuevo)` | Transfere a atribuição de perfil de um projeto renomeado para seu novo nome; se o projeto usava seu perfil automático `"Proyecto: <anterior>"` e o novo nome estiver livre, também renomeia esse perfil. |
| `void eliminarProyecto(const std::string & nombre)` | Remove a atribuição de perfil do projeto indicado. |
| `bool operator ==(const GestorPerfilesAtajosEditor & o) const` | Retorna `true` se ambos os gerenciadores têm perfis globais, perfis personalizados e atribuições iguais. |
| `bool operator !=(const GestorPerfilesAtajosEditor & o) const` | Retorna a negação de `operator==` entre dois gerenciadores de perfis. |

## [`Configuracion/CamaraEdicion.h`](../../FunshiEngineGL/src/Configuracion/CamaraEdicion.h)

### `struct CamaraEdicion`

Estado persistido da câmera livre do viewport do editor para uma cena: se foi configurada, posição, rotação como quatérnio, campo de visão, tamanho ortográfico e tipo de projeção (0 perspectiva, 1 ortográfica). É salvo na configuração do projeto.

| Função | Descrição |
|---|---|
| `bool operator ==(const CamaraEdicion & o) const` | Retorna `true` se ambas as câmeras têm o mesmo indicador de configuração, posição, rotação, campo de visão, tamanho ortográfico e projeção. |
| `bool operator !=(const CamaraEdicion & o) const` | Retorna a negação de `operator==` entre duas `CamaraEdicion`. |

### `struct EstadoEscenaEditor`

Estado do editor associado a uma cena: identificador da câmera ativa (-1 se nenhuma) e a câmera livre de edição. `ConfigPersistence::Proyecto` guarda um por cena.

| Função | Descrição |
|---|---|
| `bool operator ==(const EstadoEscenaEditor & o) const` | Retorna `true` se ambos os estados têm a mesma câmera ativa e a mesma câmera de edição. |
| `bool operator !=(const EstadoEscenaEditor & o) const` | Retorna a negação de `operator==` entre dois `EstadoEscenaEditor`. |

## [`Configuracion/ConfigPersistence.h`](../../FunshiEngineGL/src/Configuracion/ConfigPersistence.h)

### `class ConfigPersistence`

Serialização da configuração do editor em JSON. Define as estruturas `General` (configuração global) e `Proyecto` (configuração por projeto) e oferece funções estáticas para lê-las e escrevê-las em disco, além de converter `Apariencia` para JSON e vice-versa.

| Função | Descrição |
|---|---|
| `static void escribirJson(const std::string & ruta,const nlohmann::json & j)` | Escreve o JSON em `ruta` de forma atômica criando os diretórios pai; delega para a função interna `escribirJson`. |
| `static nlohmann::json leerJson(const std::string & ruta)` | Lê o JSON de `ruta`; retorna um objeto vazio se o arquivo faltar ou não for válido. |
| `static General cargarGeneral(const std::string & ruta="")` | Carrega a configuração geral a partir de `ruta` ou do caminho canônico se ele for vazio, tolerando arquivo ausente ou inválido com valores padrão. Lê o idioma normalizado, as sensibilidades, o volume, a escala, a aparência, os mapas de atalhos 3D e 2D, os perfis personalizados, as atribuições por projeto e os mods; se não houver `ultimoProyecto`, também lê a seção `menu`. |
| `static void guardarGeneral(const General & g,const std::string & ruta="")` | Serializa a configuração geral em JSON (idioma, sensibilidades, volume, escala, aparência, mapas de atalhos 3D e 2D, perfis personalizados, atribuições por projeto e mods) e a escreve de forma atômica em `ruta` ou no caminho canônico. Como mapa 3D usa `atajosEditor` quando o global 3D tem os valores padrão e `atajosEditor` não. |
| `static Proyecto cargarProyecto(const std::string & nombreProyecto,const std::string & ruta="")` | Carrega a configuração do projeto a partir de `ruta` ou de seu caminho canônico; se estiver vazio e não houver caminho explícito, tenta `Memory/Configuracion.json`. Lê a seção `editor` (gizmo, câmeras, cenas, dimensão, janelas) e os mods, com valores padrão para o que estiver faltando. |
| `static void guardarProyecto(const Proyecto & p,const std::string & nombreProyecto,const std::string & ruta="")` | Salva a configuração do projeto sobre o JSON existente em disco, preservando as chaves desconhecidas; equivale a `guardarProyectoFusionado` sem estado base. |
| `static Proyecto guardarProyectoFusionado(const Proyecto & actual,const Proyecto * base,const std::string & nombreProyecto,const std::string & ruta="")` | Escreve a configuração do projeto preservando as chaves desconhecidas do arquivo. Se existir em disco e `base` for passado, cada campo assume o valor local quando difere de `base` e o do disco caso contrário, e os mapas de cenas, janelas e mods são mesclados por chave. Retorna a configuração resultante que foi escrita. |
| `static nlohmann::json aparienciaToJson(const Apariencia & a)` | Converte uma `Apariencia` para JSON com tema, preto e branco, destaque, cores superior e inferior do céu, chave do preset de skybox, raio de esmaecimento, cor dos colliders e, se houver alguma, o objeto `colores` com as cores personalizadas. |
| `static Apariencia jsonToApariencia(const nlohmann::json & j)` | Constrói uma `Apariencia` a partir de JSON validando cada campo: se faltarem `fondoSuperior` ou `fondoInferior`, usa a chave `fondo`, limita as cores do céu e do collider a [0, 1], aceita o preset como chave ou inteiro, limita `radioDifuminado` ao intervalo admitido e lê as cores personalizadas. |
| `static nlohmann::json coloresToJson(const Apariencia & a)` | Retorna um objeto JSON apenas com as cores personalizadas da aparência (papéis, estados, destaque e marcadores), indexadas por sua chave. |
| `static void jsonAColores(const nlohmann::json & j,Apariencia & a)` | Lê do objeto JSON `colores` as cores personalizadas de papéis, estados, destaque e marcadores e as define em `a`; ignora entradas inválidas. |

### `struct ConfigPersistence::General`

Configuração global do editor salva em `Configuraciones/Configuracion.json`: último projeto aberto, idioma, sensibilidades da câmera, volume mestre, escala da interface, perfil de aparência, atalhos e perfis de atalhos, e mods do motor habilitados.

### `struct ConfigPersistence::Proyecto`

Configuração de um projeto salva em `Memory/ConfiguracionProyecto.json`: janela de câmeras, operação e espaço do gizmo, câmera ativa e câmera de edição da cena aberta, estado por cena, dimensão 2D/3D, painéis abertos e mods habilitados do projeto.

## [`Configuracion/ConfigPersistence.cpp`](../../FunshiEngineGL/src/Configuracion/ConfigPersistence.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `int pidActualConfig()` | Retorna o identificador do processo atual (`_getpid` no Windows, `getpid` nos demais), usado para nomear arquivos temporários. |
| `void escribirJson(const std::string & ruta,const nlohmann::json & j)` | Escreve o JSON com recuo de 2 espaços de forma atômica: cria os diretórios pai, escreve em um temporário único por processo e sequência e o renomeia sobre `ruta`. Se a renomeação falhar, apaga o temporário e escreve diretamente sobre o destino; se não conseguir abrir o temporário, não escreve nada. |
| `nlohmann::json leerJson(const std::string & ruta)` | Lê e faz o parse do JSON de `ruta`. Retorna um objeto vazio se o arquivo não existir, se o conteúdo não for um objeto ou se o parse falhar, caso em que registra um aviso de diagnóstico. |
| `void leerCamaraEdicion(const nlohmann::json & ce,CamaraEdicion & out)` | Preenche `out` a partir do objeto JSON `camaraEdicion`, aceitando apenas valores numéricos finitos: posição de 3 componentes, rotação de 4, campo de visão entre 1 e 179, tamanho ortográfico maior que 0.01 e projeção 0 ou 1. Marca a câmera como configurada somente se a posição for válida. |
| `nlohmann::json camaraEdicionAJson(const CamaraEdicion & c)` | Converte uma `CamaraEdicion` em um objeto JSON com `posicion`, `rotacion`, `fov`, `orthoSize` e `proyeccion`. |
| `nlohmann::json colorAJson(const ColorOpcional & c)` | Converte um `ColorOpcional` em uma lista JSON RGBA de quatro números. |
| `bool jsonAColor(const nlohmann::json & j,ColorOpcional & out)` | Lê uma cor JSON `[r,g,b]` ou `[r,g,b,a]`, limita cada canal a [0, 1] e a define como personalizada em `out`. Retorna `false` se não for uma lista de 3 ou 4 números finitos. |

## [`Configuracion/ConfigRendimiento.h`](../../FunshiEngineGL/src/Configuracion/ConfigRendimiento.h)

### `struct ConfigRendimiento`

Chaves de desempenho de um projeto, persistidas em `Memory/Rendimiento.json`: perfil, opções de desenho, qualidade, sombras e física. Não depende de OpenGL nem de GLFW, por isso é usada pelo editor, pelo jogo exportado e pela CLI; conserva as chaves desconhecidas do arquivo ao salvar e `actual()` expõe a instância global.

| Função | Descrição |
|---|---|
| `static const char * nombre(Perfil p)` | Retorna o nome em minúsculas de um perfil (`"bajo"`, `"medio"`, `"alto"` ou `"personalizado"`). |
| `static bool perfilDesdeNombre(const std::string & n,Perfil & p)` | Converte o nome `n` em um `Perfil` e o escreve em `p`. Retorna `false` se o nome não for reconhecido. |
| `static const char * nombre(AnimacionFueraDeCamara a)` | Retorna o nome em minúsculas do modo de animação fora da câmera (`"normal"`, `"reducir"` ou `"pausar"`). |
| `static bool animacionDesdeNombre(const std::string & n,AnimacionFueraDeCamara & a)` | Converte o nome `n` em um modo `AnimacionFueraDeCamara` e o escreve em `a`. Retorna `false` se o nome não for reconhecido. |
| `void aplicarPerfil(Perfil p)` | Aplica um perfil predefinido: ajusta o tamanho mínimo em pixels, o viés de LOD, as partículas por distância, a animação fora da câmera, a distância e a resolução das sombras, e ativa o descarte por frustum e distância, o instanciamento, os lotes estáticos, o LOD e o cache de sombras. Com `Personalizado`, altera apenas o perfil; nunca modifica a física. |
| `int validar()` | Limita todos os valores aos seus intervalos válidos: distâncias, tamanhos, viés de LOD, resolução do impostor (potência de dois entre 64 e 512), vistas do impostor (1, 4, 8 ou 16), resolução de sombras (potência de dois entre 256 e 8192), Hz e subpassos de física, quantidade de camadas e pares `noChocan` ordenados, dentro do intervalo e sem repetição. Retorna a quantidade de valores corrigidos. |
| `nlohmann::json aJson() const` | Serializa a configuração para JSON sobre uma cópia de `original`, de modo que as chaves desconhecidas são conservadas, escrevendo versão, perfil e os grupos `dibujado`, `calidad`, `sombras` e `fisica`. |
| `static ConfigRendimiento desdeJson(const nlohmann::json & j,std::string * error=nullptr)` | Constrói uma configuração a partir de JSON lendo cada chave conhecida com seu tipo; os valores de tipo incorreto são ignorados e o primeiro problema é escrito em `error` se não for nulo. Salva o JSON em `original` e termina chamando `validar()`. |
| `static bool cargar(const std::string & ruta,ConfigRendimiento & salida,std::string * error=nullptr)` | Carrega a configuração a partir de `ruta` em `salida`. Se o arquivo não existir, deixa os valores padrão e retorna `true`; retorna `false` com o motivo em `error` se não for possível abri-lo ou se o JSON for inválido. |
| `bool guardar(const std::string & ruta,std::string * error=nullptr) const` | Escreve a configuração em `ruta` criando os diretórios pai, por meio de um arquivo `.tmp` que depois é renomeado sobre o destino. Retorna `false` com o motivo em `error` se a escrita ou a substituição falharem. |
| `static ConfigRendimiento & actual()` | Retorna a instância global estática da configuração de desempenho usada pelo motor em execução. |

### `enum ConfigRendimiento::Perfil`

Perfil de desempenho predefinido: `Bajo`, `Medio`, `Alto` ou `Personalizado` (os valores são ajustados manualmente).

### `enum ConfigRendimiento::AnimacionFueraDeCamara`

Comportamento das animações dos objetos fora da câmera: `Normal` (sempre atualizadas), `Reducir` (atualizadas com menor frequência) ou `Pausar`.

### `struct ConfigRendimiento::Dibujado`

Opções de desenho: descarte por frustum, por distância e por tamanho mínimo em pixels, descarte de faces traseiras, ordenação de objetos, instanciamento, lotes estáticos, oclusão e divisão de malhas em clusters com seu mínimo de triângulos, margem de frustum e raio próximo sempre carregado.

### `struct ConfigRendimiento::Calidad`

Opções de qualidade: níveis de detalhe (LOD) com seu viés e geração automática, impostores para malhas distantes com seu limiar, resolução por vista e quantidade de vistas, redução de partículas por distância e comportamento das animações fora da câmera.

### `struct ConfigRendimiento::Sombras`

Opções de sombras: distância máxima (0 usa a de cada luz), reutilização de shadow maps estáticos e resolução máxima do mapa.

### `struct ConfigRendimiento::Fisica`

Opções de física: frequência de simulação em Hz, subpassos máximos, interpolação, repouso de corpos, piso invisível em y = -1, casco simplificado para `MallaCollider` grandes, nomes das camadas de colisão (até 32) e pares de camadas que não colidem entre si.

| Função | Descrição |
|---|---|
| `std::uint32_t mascaraCapa(int capa) const` | Retorna a máscara de 32 bits das camadas com as quais `capa` colide: parte de todas ativas e desliga o bit de cada camada que forma um par em `noChocan` com ela. |
| `bool chocan(int a,int b) const` | Retorna `true` se as camadas `a` e `b` colidem entre si segundo `noChocan`. |
| `void fijarChocan(int a,int b,bool si)` | Define se as camadas `a` e `b` colidem: remove o par de `noChocan` e, se `si` for falso, volta a adicioná-lo ordenado. |

## [`Configuracion/DimensionProyecto.h`](../../FunshiEngineGL/src/Configuracion/DimensionProyecto.h)

### `enum DimensionProyecto`

Dimensão de um projeto, escolhida ao criá-lo: `DosD` (valor 2, plano XY com câmera ortográfica) ou `TresD` (valor 3, mundo com profundidade). O valor inteiro é o que é persistido em JSON.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline int dimensionProyectoAEntero(DimensionProyecto d)` | Retorna o inteiro persistido da dimensão (2 ou 3). |
| `inline DimensionProyecto dimensionProyectoDesdeEntero(int valor)` | Converte o inteiro persistido em `DimensionProyecto`: 2 resulta em `DosD` e qualquer outro valor em `TresD`. |

## [`Configuracion/EditorConfig.h`](../../FunshiEngineGL/src/Configuracion/EditorConfig.h)

### `class EditorConfig`

Configuração do editor em memória. Agrupa em `Datos` a configuração geral e a do projeto ativo, carrega-as e salva-as por meio de `ConfigPersistence`, expõe como funções estáticas os caminhos de `ProjectPaths` e o gerenciamento de projetos de `ProjectManager`, e converte caminhos de assets entre absolutos e relativos à pasta `src` do projeto.

| Função | Descrição |
|---|---|
| `static std::string directorioBaseDatos()` | Retorna o diretório raiz `FunshiEngine-DATA`; delega para `ProjectPaths::directorioBase`. |
| `static std::string directorioProyecto(const std::string & nombreProyecto="Nuevo Proyecto")` | Retorna o diretório raiz do projeto, resolvido a partir do registro de projetos ou sob `Proyects/`; delega para `ProjectPaths::directorioProyecto`. |
| `static std::string directorioMemory(const std::string & nombreProyecto="Nuevo Proyecto")` | Retorna o diretório `Memory` do projeto; delega para `ProjectPaths::directorioMemory`. |
| `static std::string directorioSrc(const std::string & nombreProyecto="Nuevo Proyecto")` | Retorna o diretório `src<Proyecto>` do projeto, raiz do explorador de arquivos; delega para `ProjectPaths::directorioSrc`. |
| `static std::string nombreRaizSrc(const std::string & nombreProyecto="Nuevo Proyecto")` | Retorna o nome da pasta `src<Proyecto>`; delega para `ProjectPaths::nombreRaizSrc`. |
| `static std::string rutaConfiguracionGeneral()` | Retorna o caminho de `Configuraciones/Configuracion.json`; delega a `ProjectPaths::rutaConfiguracionGeneral`. |
| `static std::string rutaConfiguracionProyecto(const std::string & nombreProyecto="Nuevo Proyecto")` | Retorna o caminho de `Memory/ConfiguracionProyecto.json` do projeto; delega a `ProjectPaths::rutaConfiguracionProyecto`. |
| `static std::string directorioBinarios(const std::string & nombreProyecto="Nuevo Proyecto")` | Retorna o diretório `Memory/Binarios` do projeto; delega para `ProjectPaths::directorioBinarios`. |
| `static std::string rutaScenePrefijo(const std::string & nombreProyecto="Nuevo Proyecto")` | Retorna o prefixo `Memory/Binarios/Scene` dos arquivos binários de cena; delega a `ProjectPaths::rutaScenePrefijo`. |
| `static std::string rutaSceneBBDD(const std::string & nombreProyecto="Nuevo Proyecto")` | Retorna o caminho de `Memory/Binarios/SceneBBDDObjetos.txt`; delega a `ProjectPaths::rutaSceneBBDD`. |
| `static std::string rutaSceneDir(const std::string & nombreProyecto="Nuevo Proyecto")` | Retorna o diretório `Memory/Binarios/Scene/` do projeto; delega a `ProjectPaths::rutaSceneDir`. |
| `static std::string rutaImguiIni(const std::string & nombreProyecto="Nuevo Proyecto")` | Retorna o caminho do `imgui.ini` do projeto dentro de `Memory`; delega a `ProjectPaths::rutaImguiIni`. |
| `static std::string directorioScripts(const std::string & nombreProyecto="Nuevo Proyecto")` | Retorna o diretório `Scripts` dentro de `src<Proyecto>`; delega para `ProjectPaths::directorioScripts`. |
| `static std::string directorioExportaciones()` | Retorna o diretório `Exportaciones` de `FunshiEngine-DATA`; delega para `ProjectPaths::directorioExportaciones`. |
| `static std::string directorioExportacion(const std::string & nombreExportacion)` | Retorna o diretório de uma exportação concreta dentro de `Exportaciones`; delega para `ProjectPaths::directorioExportacion`. |
| `static std::string directorioProyects()` | Retorna o diretório `Proyects` de `FunshiEngine-DATA`; delega para `ProjectPaths::directorioProyects`. |
| `static std::string directorioConfiguraciones()` | Retorna o diretório `Configuraciones` de `FunshiEngine-DATA`; delega para `ProjectPaths::directorioConfiguraciones`. |
| `static void asegurarEstructuraProyecto(const std::string & nombreProyecto="Nuevo Proyecto")` | Cria a estrutura base de dados e a do projeto indicado (`"Nuevo Proyecto"` se o nome for vazio) por meio de `ProjectManager`. |
| `static void asegurarEstructuraBase()` | Cria a estrutura base de `FunshiEngine-DATA` sem criar nenhum projeto; delega a `ProjectManager::asegurarEstructuraBase`. |
| `static bool renombrarProyecto(const std::string & viejo,const std::string & nuevo)` | Renomeia um projeto em disco; delega a `ProjectManager::renombrarProyecto` e retorna seu resultado. |
| `static bool eliminarProyecto(const std::string & nombre)` | Remove um projeto; delega para `ProjectManager::eliminarProyecto` e retorna seu resultado. |
| `static void fijarRaizAssets(const std::string & srcRoot)` | Define a raiz de assets usada para relativizar e tornar absolutos os caminhos salvos. |
| `static void limpiarRaizAssets()` | Esvazia a raiz de assets, com o que os caminhos deixam de ser convertidos. |
| `static bool hayRaizAssets()` | Retorna `true` se há uma raiz de assets definida. |
| `static const std::string & raizAssetsFijada()` | Retorna a raiz de assets definida (vazia se não houver nenhuma). |
| `static std::string relativizarRuta(const std::string & rutaAbsoluta)` | Converte um caminho absoluto em relativo à raiz de assets se ele estiver sob ela (string vazia se coincidir com a raiz); caso contrário, ou sem raiz definida, retorna-o sem alterações. |
| `static std::string absolutizarRuta(const std::string & rutaGuardada)` | Converte um caminho salvo como relativo em absoluto antepondo a raiz de assets; retorna o caminho sem alterações se ele for vazio, já for absoluto ou não houver raiz definida. |
| `static std::string reemplazarPrefijoRuta(const std::string & ruta,const std::string & anterior,const std::string & reemplazo)` | Se `ruta` cair sob o prefixo `anterior`, retorna o caminho com esse prefixo substituído por `reemplazo`; retorna uma string vazia se ele não cair sob o prefixo, se `anterior` for vazio ou se ambos os prefixos forem iguais. |
| `static std::string rutaPorDefecto()` | Retorna o caminho da configuração geral, que é a carregada ao iniciar sem argumentos. |
| `static std::string directorioProyectoPorDefecto()` | Retorna o diretório `Memory` do projeto `"Nuevo Proyecto"`. |
| `void cargar(const std::string & ruta)` | Carrega a configuração geral a partir de `ruta` (ou da canônica) e depois a configuração do projeto que ficou como ativo. |
| `void guardar(const std::string & ruta)` | Salva a configuração geral em `ruta` e a do projeto ativo em seu caminho canônico. |
| `void guardarGeneral(const std::string & ruta="")` | Transfere os campos gerais de `Datos` para `ConfigPersistence::General` e os escreve em disco imediatamente; se o perfil global 3D tiver valores padrão e `atajosEditor` não, copia este para o perfil. Marca o salvamento adiado como feito e registra o instante da escrita. |
| `void cargarGeneral(const std::string & ruta="")` | Carrega a configuração geral e copia seus campos para `Datos` sem alterar os do projeto; o projeto ativo só é substituído se o arquivo tiver `ultimoProyecto`. |
| `void guardarProyecto(const std::string & nombreProyecto,const std::string & ruta="")` | Salva a configuração do projeto mesclando com o disco: inclui a cena aberta no mapa de cenas, usa como base o último estado lido ou escrito desse mesmo caminho para preservar alterações externas, adota em `Datos` o resultado mesclado e o registra como nova base. |
| `void cargarProyecto(const std::string & nombreProyecto,const std::string & ruta="")` | Carrega a configuração do projeto e substitui os campos de projeto de `Datos` (sem mesclar com o projeto anterior). Registra o que foi lido e o caminho como base para mesclagens posteriores. |
| `bool recargarProyectoExterno(const std::string & nombreProyecto,const std::string & ruta="")` | Relê a configuração do projeto do disco e adota apenas os valores alterados externamente que não foram modificados no editor, mesclando por chave cenas, janelas e mods. Se não houver base para esse caminho, faz um carregamento completo. Atualiza a base e retorna `true` se algum dado mudou. |
| `void solicitarGuardadoGeneral(const std::string & ruta="")` | Marca a configuração geral para ser salva em `ruta` e tenta gravá-la imediatamente. |
| `void volcarGuardadoGeneral()` | Escreve a configuração geral marcada para salvamento se tiverem passado pelo menos 250 ms desde a última escrita; se não houver nada marcado ou o intervalo não tiver passado, não faz nada. |
| `const Datos & datos() const` | Retorna uma referência constante aos dados de configuração. |
| `Datos & datos()` | Retorna uma referência modificável aos dados de configuração. |
| `const MapaAtajosEditor & resolverAtajosActivos() const` | Retorna o mapa de atalhos ativo para o projeto atual conforme seu perfil atribuído e sua dimensão 2D ou 3D. |
| `void restablecer()` | Restaura os dados para seus valores padrão e descarta a base em disco do projeto. |

### `struct EditorConfig::Datos`

Dados de configuração do editor: projeto ativo, idioma, sensibilidades da câmera, volume mestre e escala da interface (parte geral), estado do gizmo, câmera ativa e de edição, cena aberta e estado por cena, dimensão do projeto e painéis abertos (parte do projeto), mods do motor e do projeto, aparência e atalhos.

### `struct EditorConfig::BaseProyectoDisco`

Cópia dos campos do projeto tal como foram lidos ou escritos pela última vez em disco, junto com seu caminho; serve de base para detectar o que mudou no editor e o que mudou externamente ao salvar ou recarregar.

## [`Configuracion/EditorConfig.cpp`](../../FunshiEngineGL/src/Configuracion/EditorConfig.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string & raizAssets()` | Retorna uma referência à string estática que guarda a raiz de assets do projeto ativo (pasta `src<Proyecto>`), vazia se nenhuma tiver sido definida. |
| `bool esRutaAbsoluta(const std::string & ruta)` | Retorna `true` se o caminho começar com `/` ou `\` ou com uma letra de unidade seguida de `:`. |

## [`Configuracion/ProjectManager.h`](../../FunshiEngineGL/src/Configuracion/ProjectManager.h)

### `class ProjectManager`

Gerenciamento de projetos em disco: cria a estrutura base de `FunshiEngine-DATA`, descobre, busca, cria, renomeia, exclui e desvincula projetos, mantendo sincronizados o registro `proyectos.json` e o arquivo `.fnep` de cada projeto. Todas as suas funções são estáticas.

| Função | Descrição |
|---|---|
| `static void asegurarEstructuraBase()` | Cria as pastas `Proyects`, `Configuraciones`, `Exportaciones` e `Mods`, move para `Proyects` as pastas de projeto localizadas na raiz de dados, copia `Configuracion.json` da raiz para `Configuraciones` se ele faltar lá, sincroniza `proyectos.json` com `Proyects` e gera o `.fnep` dos projetos válidos que não o tenham. Pode ser chamada repetidamente. |
| `static std::vector<Proyecto> descubrirProyectos()` | Retorna a lista ordenada por nome de projetos existentes em disco, obtidos primeiro de `proyectos.json` e depois das pastas de `Proyects`, sem duplicados por nome e descartando nomes inválidos ou que começam com ponto. |
| `static std::optional<Proyecto> buscarProyecto(const std::string & nombre)` | Busca um projeto por nome resolvendo sua pasta a partir do registro ou de `Proyects`; retorna `std::nullopt` se o nome for inválido ou se a pasta não existir. |
| `static bool crearProyecto(const std::string & nombre,const std::string & ubicacionPadre=std::string ())` | Cria ou completa a estrutura de um projeto (`Memory/Binarios/Scene` e `src<nombre>`) em `ubicacionPadre` ou em `Proyects`, registra-o em `proyectos.json` e garante seu `.fnep`. Retorna `false` se o nome for inválido ou a escrita falhar. |
| `static bool crearProyectoNuevo(const std::string & nombre,std::error_code & error,const std::string & ubicacionPadre=std::string ())` | Cria um novo projeto reservando sua pasta de forma exclusiva (falha se já existir), cria `Memory/Binarios/Scene` e `src<nombre>`, registra-o, gera o `.fnep` e escreve um `Rendimiento.json` padrão. Se algo falhar, reverte as pastas criadas e deixa o motivo em `error` (`invalid_argument`, `file_exists` ou `io_error`). |
| `static bool renombrarProyecto(const std::string & viejo,const std::string & nuevo)` | Renomeia a pasta do projeto dentro de sua mesma pasta pai, junto com sua subpasta `src<viejo>`, atualiza `proyectos.json` e substitui o `.fnep` por um com o novo nome. Retorna `false` se algum nome for inválido, a origem não existir, o destino já existir ou uma operação de disco falhar. |
| `static bool eliminarProyecto(const std::string & nombre)` | Remove recursivamente a pasta do projeto e o retira de `proyectos.json`; a operação não pode ser desfeita. Retorna `false` se o nome for inválido, a pasta não existir ou a exclusão falhar. |
| `static bool desvincularProyecto(const std::string & nombre)` | Remove o projeto de `proyectos.json` sem apagar sua pasta. Retorna `false` se o nome for inválido ou a escrita do registro falhar. |
| `static void migrarProyectosAntiguosEn(const std::string & base,const std::string & destino)` | Move para `destino` cada subpasta de `base` cujo nome seja um nome de projeto válido e que ainda não exista em `destino`; cria `destino` se faltar. |
| `static void migrarProyectosAntiguos()` | Move para `Proyects` as pastas de projeto que ficam diretamente na raiz de dados. |
| `static void migrarConfiguracionGlobal()` | Copia `Configuracion.json` da raiz de dados para `Configuraciones` se existir lá e ainda não existir no destino. |
| `static bool crearEstructuraProyecto(const std::string & nombre)` | Cria as pastas `Memory/Binarios/Scene` e `src<nombre>` do projeto; se o projeto não tiver `SceneBBDDObjetos.txt` e existir um em `Binarios` da raiz de dados, copia-o junto com sua pasta `Scene`. Retorna `false` se não conseguir criar alguma pasta. |

### `struct ProjectManager::Proyecto`

Descrição de um projeto descoberto: nome, caminho de sua pasta, caminho de sua pasta `src<nombre>` e se é válido (existem `Memory` e `src<nombre>`).

## [`Configuracion/ProjectManager.cpp`](../../FunshiEngineGL/src/Configuracion/ProjectManager.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::error_code makeEc()` | Retorna um `std::error_code` vazio. |
| `bool crearDirs(const std::string & path,std::error_code & ec)` | Cria `path` e seus diretórios pai; retorna `true` se não houve erro e deixa o erro em `ec`. |
| `bool existeDir(const std::string & path)` | Retorna `true` se `path` existir e for um diretório, sem lançar exceções. |

## [`Configuracion/ProjectPaths.h`](../../FunshiEngineGL/src/Configuracion/ProjectPaths.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string elegirRaizDeDatos(const std::string & rutaOriginal,const std::string & rutaUsuario)` | Retorna `rutaOriginal` se for gravável; caso contrário, `rutaUsuario` quando não estiver vazia e for gravável; se nenhuma for, retorna `rutaOriginal`. |
| `std::string directorioEjecutable()` | Retorna o diretório do executável com separador final, ou uma string vazia se não for possível obtê-lo. |
| `std::string rutaEjecutable()` | Retorna o caminho completo do executável do processo (`GetModuleFileNameA` no Windows, `/proc/self/exe` no Linux), ou uma string vazia se não for possível obtê-lo. |
| `std::string directorioDatosPorUsuario()` | Retorna a pasta de dados por usuário `FunshiEngineGL`, ou uma string vazia se o processo não tiver variáveis de ambiente de usuário. |
| `void fijarNombreJuegoActual(const std::string & nombreJuego)` | Define o nome do jogo ativo, usado por `directorioGuardadoJuego` quando um nome não é passado. |
| `std::string directorioGuardadoJuego(const std::string & nombreJuego="")` | Retorna a pasta de jogos salvos: `FUNSHI_SAVE_DIR`, se estiver definida, ou `<base>/Saves/<nombre saneado>`, onde a base é `FUNSHI_HOME`, `FUNSHI_DATA_DIR`, `FUNSHI_PROJECTS_DATA_DIR`, a pasta `home` de uma instalação do Funshi Hub, a pasta por usuário ou a raiz de dados, nessa ordem. |
| `std::string directorioFunshiHome()` | Retorna a raiz compartilhada `FUNSHI_HOME` do ecossistema FunshiEngine resolvida de acordo com o ambiente e a plataforma. |
| `std::string directorioBase()` | Retorna a raiz `FunshiEngine-DATA` onde ficam projetos, cenas e configuração, resolvida uma vez por processo. |
| `std::string directorioBaseOriginal()` | Retorna o caminho `FunshiEngine-DATA` junto ao executável, seja ou não a raiz escolhida. |
| `bool datosEnRutaDeUsuario()` | Retorna `true` se a raiz de dados resolvida for diferente da localização junto ao executável. |
| `bool migrarDatosDesdeRutaOriginal(std::string & mensaje)` | Se a raiz de dados não for o local junto ao executável, copia para ela os dados desse local ou, se for vazio, da pasta `FunshiEngine-DATA` por usuário, somente quando o destino for vazio. Retorna `true` e um texto para o usuário em `mensaje` se copiou algo; retorna `false` com `mensaje` vazio se não havia nada a copiar, ou com o erro se a cópia falhou. |
| `bool copiarArbolSiDestinoVacio(const std::string & origen,const std::string & destino,std::string & error)` | Copia recursivamente `origen` para dentro de `destino` conservando links simbólicos, somente se `destino` não existir ou estiver vazio. Retorna `false` com `error` vazio se o destino já tinha conteúdo, e `false` com o motivo se a origem não for um diretório ou a cópia falhar. |
| `std::string directorioProyects()` | Retorna a pasta `Proyects` dentro da raiz de dados. |
| `std::string directorioConfiguraciones()` | Retorna a pasta `Configuraciones` dentro da raiz de dados. |
| `std::string directorioExportaciones()` | Retorna a pasta `Exportaciones` dentro da raiz de dados. |
| `std::string directorioToolchains()` | Retorna a pasta `Toolchains` dentro da raiz de dados, onde são salvas as ferramentas de compilação baixadas. |
| `std::string rutaRegistroProyectos()` | Retorna o caminho do registro de projetos `proyectos.json` dentro de `Proyects`. |
| `std::string directorioProyectoEn(const std::string & ubicacionPadre,const std::string & nombreProyecto)` | Retorna a pasta `<ubicacionPadre>/<nombre>` de um projeto, ou `Proyects/<nombre>` se a localização estiver vazia ou não puder ser normalizada; usa `"Nuevo Proyecto"` se o nome estiver vazio. |
| `std::string directorioProyecto(const std::string & nombreProyecto)` | Retorna a pasta do projeto registrada em `proyectos.json` ou, se não estiver registrado, `Proyects/<nombre>`; usa `"Nuevo Proyecto"` se o nome estiver vazio. |
| `std::string directorioMemory(const std::string & nombreProyecto)` | Retorna a pasta `Memory` do projeto, que contém sua configuração, cenas e índices. |
| `std::string directorioBinarios(const std::string & nombreProyecto)` | Retorna a pasta `Memory/Binarios` do projeto. |
| `std::string nombreRaizSrc(const std::string & nombreProyecto)` | Retorna o nome da pasta de assets do projeto, `src<nombre>`, usando `"Nuevo Proyecto"` se o nome for vazio. |
| `std::string directorioSrc(const std::string & nombreProyecto)` | Retorna a pasta de assets `src<nombre>` do projeto, raiz do explorador de arquivos. |
| `std::string directorioScripts(const std::string & nombreProyecto)` | Retorna a pasta `Scripts` dentro da pasta de assets do projeto. |
| `std::string rutaConfiguracionGeneral()` | Retorna o caminho da configuração geral `Configuraciones/Configuracion.json`. |
| `std::string rutaConfiguracionProyecto(const std::string & nombreProyecto)` | Retorna o caminho da configuração do projeto `Memory/ConfiguracionProyecto.json`. |
| `std::string rutaScenePrefijo(const std::string & nombreProyecto)` | Retorna o prefixo `Memory/Binarios/Scene` dos arquivos binários de cena do projeto. |
| `std::string rutaSceneBBDD(const std::string & nombreProyecto)` | Retorna o caminho de `Memory/Binarios/SceneBBDDObjetos.txt` do projeto. |
| `std::string rutaSceneDir(const std::string & nombreProyecto)` | Retorna a pasta `Memory/Binarios/Scene/` do projeto, com separador final. |
| `std::string rutaIndiceEscenas(const std::string & nombreProyecto)` | Retorna o caminho do índice de cenas `Memory/Escenas.json` do projeto. |
| `std::string rutaEscena(const std::string & nombreProyecto,const std::string & prefijoRelativo)` | Retorna o caminho absoluto de uma cena a partir de seu prefixo relativo à pasta `Memory` do projeto. |
| `std::string rutaImguiIni(const std::string & nombreProyecto)` | Retorna o caminho do `imgui.ini` do projeto dentro de `Memory`. |
| `std::string directorioExportacion(const std::string & nombreExportacion)` | Retorna a pasta de uma exportação concreta dentro de `Exportaciones`. |
| `bool esNombreValido(const std::string & nombre)` | Retorna `true` se o nome não estiver vazio, não contiver `/ \ : * ? " < > \|` e não for um nome reservado. |
| `std::string directorioMods()` | Retorna a pasta global de mods do motor, `Mods`, dentro da raiz de dados. |
| `std::string directorioModsProyecto(const std::string & nombreProyecto)` | Retorna a pasta `Mods` do projeto. |

## [`Configuracion/ProjectPaths.cpp`](../../FunshiEngineGL/src/Configuracion/ProjectPaths.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string exeDir()` | Retorna o diretório do executável com separador final, obtido com `GetModuleFileNameA` no Windows ou `/proc/self/exe` no Linux; retorna uma string vazia se não for possível determiná-lo. |
| `bool esReservado(const std::string & nombre)` | Retorna `true` se o nome coincidir com uma pasta ou arquivo reservado da raiz de dados (`Proyects`, `Configuraciones`, `Exportaciones`, `Binarios`, `Memory`, `Mods`, `cache`, `Toolchains`, `logs`, entre outros) ou começar com `src` seguido de mais caracteres. |
| `std::string directorioDatosUsuario()` | Retorna a pasta de dados por usuário `FunshiEngineGL`: sob `%APPDATA%` no Windows, ou sob `$XDG_DATA_HOME` ou `~/.local/share` no Linux; vazia se não houver variáveis de ambiente de usuário. |
| `std::string funshiHomeResuelto()` | Resolve a raiz `FUNSHI_HOME`: a variável de ambiente, se estiver definida (normalizada para absoluta), a pasta `home` de uma versão instalada pelo Funshi Hub se o executável ficar em `<version>/motor` junto a `version.json`, ou `FunshiEngine` sob `%LOCALAPPDATA%`/`%APPDATA%` no Windows ou `$XDG_DATA_HOME`/`~/.local/share` no Linux. |
| `bool modoPortableActivado()` | Retorna `true` se existe o arquivo marcador `.funshi-portable` junto ao executável. |
| `bool esEscribible(const std::string & dir)` | Verifica se é possível escrever em `dir`: cria o diretório se faltar, cria e apaga um arquivo de teste. Retorna `false` se alguma das etapas falhar. |
| `std::string baseOriginal()` | Retorna o caminho `FunshiEngine-DATA` junto ao executável, ou relativo ao diretório de trabalho se o diretório do executável não for conhecido. |
| `std::string normalizarRutaAbsoluta(const std::string & ruta)` | Converte o caminho em absoluto e normalizado lexicamente; se for vazio ou a conversão falhar, retorna-o sem alterações. |
| `std::string baseResuelta()` | Resolve uma única vez por processo a raiz `FunshiEngine-DATA` nesta ordem: `FUNSHI_DATA_DIR` ou `FUNSHI_PROJECTS_DATA_DIR`, `FUNSHI_HOME/FunshiEngine-DATA` se a variável estiver definida, a pasta junto ao executável no modo portátil, a raiz do ecossistema se for gravável e, por último, a pasta junto ao executável ou a pasta por usuário, conforme qual for gravável. |
| `std::string & nombreJuegoGuardado()` | Retorna uma referência à string estática com o nome do jogo ativo usado para a pasta de salvamento. |
| `std::string sanitizarNombreGuardado(const std::string & texto)` | Sanitiza um nome para usá-lo como pasta de salvamento: preserva letras, dígitos, `-` e `_`, converte espaços e pontos em `_` e descarta o resto. Retorna `"Juego"` se o resultado ficar vazio. |

## [`Configuracion/Proyecto/ArchivoProyecto.h`](../../FunshiEngineGL/src/Configuracion/Proyecto/ArchivoProyecto.h)

### `struct ArchivoProyecto::Datos`

Conteúdo de um arquivo de projeto `.fnep`: nome do projeto, versão do formato e versão do motor que o escreveu.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string rutaDe(const std::string & nombreProyecto)` | Retorna o caminho do arquivo `.fnep` do projeto: `<carpeta del proyecto>/<nombre>.fnep`. |
| `bool escribir(const std::string & ruta,const Datos & datos,std::string & error)` | Escreve um `.fnep` em `ruta` com `formato`, `version`, `nombre` e `motor` (a versão atual do motor se `datos.motor` estiver vazio), por meio de um `.tmp` renomeado sobre o destino. Retorna `false` com o motivo em `error` se a escrita ou a substituição falharem. |
| `std::optional<Datos> leer(const std::string & ruta,std::string & error)` | Lê e valida um `.fnep`: ele deve existir, não ultrapassar o tamanho máximo, ser JSON com `formato` igual a `"fnep"`, uma versão suportada e um nome de projeto válido. Retorna os dados ou `std::nullopt` com o motivo em `error`. |
| `bool asegurar(const std::string & nombreProyecto,std::string & error)` | Cria o `.fnep` do projeto se ele ainda não existir. Retorna `true` se ele já existia ou foi escrito, e `false` com o motivo em `error` se a pasta do projeto não existir ou se a escrita falhar. |
| `std::optional<std::string> resolverApertura(const std::string & rutaFnep,std::string & error)` | Valida um `.fnep` que se deseja abrir: lê-o, verifica se sua pasta tem `Memory` e `src<nombre>` e se não há outro projeto com o mesmo nome registrado em outra pasta existente, e registra o local em `proyectos.json`. Retorna o nome do projeto ou `std::nullopt` com o motivo em `error`. |

## [`Configuracion/Proyecto/ArchivoProyecto.cpp`](../../FunshiEngineGL/src/Configuracion/Proyecto/ArchivoProyecto.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool mismaRuta(const fs::path & a,const fs::path & b)` | Retorna `true` se dois caminhos apontam para o mesmo lugar comparando suas formas canônicas (`weakly_canonical`); se não puderem ser canonizados, compara suas formas normalizadas lexicamente. |

## [`Configuracion/Proyecto/ImportarProyecto.h`](../../FunshiEngineGL/src/Configuracion/Proyecto/ImportarProyecto.h)

### `enum ImportarProyecto::Problema`

Resultado da análise ou importação de um projeto: `Ninguno`, `NoExiste` (o caminho não existe), `NoEsProyecto` (faltam `Memory` e `src<Nombre>`), `YaEstaEnProyectos`, `NombreInvalido`, `NombreRepetido` ou `ErrorCopia` (falha de disco ao copiar ou renomear).

### `struct ImportarProyecto::Origen`

Projeto de origem analisado para importar ou vincular: problema detectado, pasta normalizada, nome do projeto (o de sua pasta `src<Nombre>`) e versão do motor indicada em seu `.fnep`, se houver.

| Função | Descrição |
|---|---|
| `bool valido() const` | Retorna `true` se a análise não encontrou nenhum problema. |

### Funções livres e internas

| Função | Descrição |
|---|---|
| `Origen analizar(const std::string & ruta,const std::string & raizProyectos)` | Analisa uma pasta de projeto ou seu `.fnep`: verifica se existe, obtém o nome da pasta ou do `.fnep` conforme qual tenha `src<Nombre>` e `Memory`, e marca `YaEstaEnProyectos` se ela ficar dentro de `raizProyectos`. Retorna o `Origen` com o problema encontrado. |
| `Origen analizar(const std::string & ruta)` | Analisa a pasta ou o `.fnep` indicados usando como raiz de projetos a pasta `Proyects` da raiz de dados. |
| `Origen analizarParaRegistro(const std::string & ruta,const std::string & rutaRegistro=std::string ())` | Analisa a pasta sem verificar a raiz de projetos e marca `YaEstaEnProyectos` se essa pasta já constar no registro `rutaRegistro`. |
| `Problema validarNombre(const std::string & nombre,const std::string & raizProyectos)` | Valida o nome de destino de uma importação: `NombreInvalido` se não for válido ou começar com ponto, `NombreRepetido` se já existir uma entrada com esse nome em `raizProyectos`, e `Ninguno` nos demais casos. |
| `Problema importar(const Origen & origen,const std::string & nombreDestino,const std::string & raizProyectos)` | Importa uma cópia do projeto em `raizProyectos`: copia a pasta para uma pasta temporária oculta (os links são copiados como links), renomeia `src<Origen>` se o nome mudar, deixa um único `.fnep` com o nome de destino e só no final a renomeia para o destino. Diante de qualquer falha, apaga o temporário e retorna o problema. |
| `Problema importar(const Origen & origen,const std::string & nombreDestino)` | Importa uma cópia do projeto com o nome indicado em `Proyects` e a registra em `proyectos.json`; delega para `importarEn`. |
| `Problema importarEn(const Origen & origen,const std::string & nombreDestino,const std::string & ubicacionDestino,const std::string & rutaRegistro=std::string ())` | Importa uma cópia do projeto em `ubicacionDestino` (ou em `Proyects` se for vazio) e a registra no registro `rutaRegistro`. Retorna `NombreRepetido` se já houver um projeto registrado com esse nome em uma pasta existente, ou o problema da cópia ou do registro. |
| `Problema vincular(const Origen & origen,const std::string & nombreDestino,const std::string & rutaRegistro=std::string ())` | Registra o projeto em seu local atual sem copiá-lo; se o nome de destino for diferente, renomeia no próprio lugar `src<Nombre>` e substitui o `.fnep`. Retorna `YaEstaEnProyectos` se a pasta já estiver registrada, `NombreRepetido` se o nome estiver ocupado, ou `ErrorCopia` se uma operação de disco falhar. |

## [`Configuracion/Proyecto/ImportarProyecto.cpp`](../../FunshiEngineGL/src/Configuracion/Proyecto/ImportarProyecto.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool esDirectorio(const fs::path & p)` | Retorna `true` se o caminho for um diretório existente, sem lançar exceções. |
| `bool tieneEstructura(const fs::path & carpeta,const std::string & nombre)` | Retorna `true` se o nome não estiver vazio e a pasta contiver as subpastas `Memory` e `src<nombre>`. |
| `fs::path normalizada(const fs::path & p)` | Retorna o caminho canônico (`weakly_canonical`) ou, se falhar, o absoluto normalizado lexicamente. |
| `bool estaDentroDe(const fs::path & p,const fs::path & raiz)` | Retorna `true` se o caminho `p`, normalizado, estiver dentro de `raiz` ou coincidir com ele, comparando componente a componente. |
| `bool leerFnep(const fs::path & carpeta,ArchivoProyecto::Datos & datos)` | Busca na pasta um `.fnep` legível, primeiro `<nombre de carpeta>.fnep` e depois qualquer outro com essa extensão, e deixa seu conteúdo em `datos`. Retorna `false` se não encontrar nenhum válido. |
| `void borrarSinError(const fs::path & p)` | Apaga recursivamente o caminho ignorando qualquer erro. |

## [`Configuracion/Proyecto/RegistroProyectos.h`](../../FunshiEngineGL/src/Configuracion/Proyecto/RegistroProyectos.h)

### `struct RegistroProyectos::Entrada`

Entrada do registro de projetos: nome, caminho normalizado de sua pasta e carimbo de tempo em milissegundos da última abertura ou criação (0 se nunca foi aberto a partir do editor).

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string rutaPorDefecto()` | Retorna o caminho padrão do registro, `Proyects/proyectos.json`. |
| `std::string normalizarRuta(const std::string & ruta)` | Normaliza um caminho para compará-lo e guardá-lo: forma canônica ou, se falhar, absoluta normalizada lexicamente, sem separador final. Retorna uma string vazia se a entrada for vazia. |
| `bool mismosNombres(const std::string & a,const std::string & b)` | Compara dois nomes de projeto: sem diferenciar maiúsculas de minúsculas no Windows e de forma exata nos demais. |
| `bool mismasRutas(const std::string & a,const std::string & b)` | Retorna `true` se dois caminhos normalizados coincidem (sem diferenciar maiúsculas no Windows); retorna `false` se algum ficar vazio. |
| `std::vector<Entrada> leer(const std::string & rutaArchivo=std::string ())` | Retorna as entradas do registro de projetos, usando o cache quando o arquivo não mudou. |
| `bool guardar(const std::vector<Entrada> & entradas,std::string & error,const std::string & rutaArchivo=std::string ())` | Escreve o registro de forma atômica (temporário e renomeação), descartando entradas inválidas, normalizando caminhos, eliminando duplicados por nome e ordenando por nome, e atualiza o cache sob o mutex. Retorna `false` com o motivo em `error` se não conseguir criar a pasta, escrever ou substituir o arquivo. |
| `std::optional<std::string> buscarRuta(const std::string & nombre,const std::string & rutaArchivo=std::string ())` | Retorna o caminho registrado do projeto com esse nome, ou `std::nullopt` se o nome for vazio ou não estiver registrado. |
| `std::optional<Entrada> buscarPorRuta(const std::string & rutaCarpeta,const std::string & rutaArchivo=std::string ())` | Retorna a entrada cujo diretório coincide com `rutaCarpeta`, ou `std::nullopt` se não houver nenhuma. |
| `bool registrar(const std::string & nombre,const std::string & rutaCarpeta,std::string & error,const std::string & rutaArchivo=std::string ())` | Adiciona ou atualiza a entrada do projeto com o caminho normalizado e salva o registro; se já estava igual e o arquivo existe, não escreve. Retorna `false` com o motivo em `error` se o nome ou o caminho forem inválidos ou se a escrita falhar. |
| `bool eliminar(const std::string & nombre,std::string & error,const std::string & rutaArchivo=std::string ())` | Remove do registro a entrada com esse nome e o salva. Retorna `true` sem escrever se o nome estiver vazio ou não estava registrado. |
| `bool renombrar(const std::string & viejo,const std::string & nuevo,const std::string & rutaNueva,std::string & error,const std::string & rutaArchivo=std::string ())` | Altera o nome e o caminho da entrada `viejo` para `nuevo` e `rutaNueva` (ou adiciona a entrada se não existia) e salva o registro. Retorna `false` se os parâmetros forem inválidos ou se a escrita falhar. |
| `bool sincronizarConCarpeta(const std::string & raizProyects,std::string & error,const std::string & rutaArchivo=std::string ())` | Adiciona ao registro as subpastas de `raizProyects` com nome válido que não estejam registradas e o salva se houve alterações ou se o arquivo não existia. Retorna `false` com o motivo em `error` se a escrita falhar. |
| `bool marcarAcceso(const std::string & nombre,std::string & error,const std::string & rutaArchivo=std::string ())` | Marca o projeto como aberto agora com um carimbo de data/hora estritamente maior que qualquer outro do registro; se não estiver registrado e o registro padrão for usado, adiciona-o se sua pasta existir. Retorna `false` se o nome for inválido, se o projeto não for encontrado ou se a escrita falhar. |
| `std::vector<std::string> recientes(std::size_t limite=4,const std::string & priorizado=std::string (),const std::string & rutaArchivo=std::string ())` | Retorna até `limite` nomes de projetos abertos alguma vez, ordenados do acesso mais recente ao mais antigo; se `priorizado` estiver registrado, aparece primeiro. |
| `void invalidarCache()` | Esvazia o cache do registro sob o mutex para forçar uma nova leitura do arquivo. |

## [`Configuracion/Proyecto/RegistroProyectos.cpp`](../../FunshiEngineGL/src/Configuracion/Proyecto/RegistroProyectos.cpp)

### `struct RegistroProyectos::(anônimo)::CacheArchivo`

Cache em memória do registro de projetos: caminho do arquivo, se existia, data de modificação, tamanho, entradas lidas e validade.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::mutex & mutexCache()` | Retorna o mutex estático que protege o cache do registro de projetos. |
| `CacheArchivo & cache()` | Retorna a instância estática única do cache do registro de projetos. |
| `std::string resolverRutaArchivo(const std::string & rutaArchivo)` | Retorna `rutaArchivo`, ou o caminho padrão de `proyectos.json` se estiver vazio. |
| `std::string quitarBarraFinal(std::string s)` | Remove os separadores `/` e `\` finais de um caminho, preservando a raiz (`/` ou, no Windows, `C:\`). |
| `std::vector<Entrada> parsearDesdeDisco(const std::string & ruta)` | Lê `proyectos.json` sem cache: valida formato e versão e retorna as entradas com nome válido e caminho normalizado, mesclando duplicados por nome (preserva o último caminho e o maior `ultimoAcceso`), ordenadas por nome. Retorna uma lista vazia se o arquivo faltar ou for inválido. |
| `std::vector<Entrada> leerConCache(const std::string & rutaArchivo)` | Retorna as entradas do registro usando o cache se o caminho, a existência, a data de modificação e o tamanho do arquivo não mudaram; caso contrário, volta a lê-lo. Adquire o mutex do cache. |

## [`Configuracion/ProyectoInicial.h`](../../FunshiEngineGL/src/Configuracion/ProyectoInicial.h)

### `struct ProyectoInicial::Resolucion`

Resultado da decisão do projeto inicial ao iniciar o editor: nome do projeto a abrir (vazio se for preciso mostrar o menu para escolher ou criar um) e se é a primeira inicialização (a configuração geral não existe).

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline Resolucion resolver(const std::string & nombrePersistido,const std::string & proyectoCLI,bool hayConfigGeneral)` | Decide o projeto inicial: se um projeto foi passado pela linha de comando, usa-o e descarta a primeira inicialização; caso contrário, deixa o nome vazio para que o menu seja mostrado, sem usar `nombrePersistido`. Marca primeira inicialização quando não há configuração geral. |

## [`Configuracion/RutasLog.h`](../../FunshiEngineGL/src/Configuracion/RutasLog.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `inline std::vector<std::string> candidatas(const std::string & raizDatos,const std::string & dirEjecutable,const std::string & dirTemp)` | Retorna, em ordem e sem duplicatas, as pastas `logs` candidatas para escrever registros: sob a raiz de dados, sob o diretório do executável e sob `<dirTemp>/FunshiEngineGL`, omitindo as bases vazias. |

## [`Configuracion/TemasGuardados.h`](../../FunshiEngineGL/src/Configuracion/TemasGuardados.h)

### `struct TemasGuardados::Tema`

Tema de aparência salvo pelo usuário: nome visível e perfil de `Apariencia` associado.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string carpetaPorDefecto()` | Retorna a pasta padrão de temas salvos, `Configuraciones/Temas`. |
| `std::string nombreArchivo(const std::string & nombre)` | Converte o nome de um tema em nome de arquivo `<nombre>.json`, removendo caracteres de controle e os inválidos em caminhos e recortando espaços e pontos das extremidades. Retorna uma string vazia se não sobrar nada. |
| `nlohmann::json aJson(const std::string & nombre,const Apariencia & ap)` | Serializa um tema para JSON com `version`, `nombre` e `apariencia` (no mesmo formato da configuração geral, sem `radioDifuminado`). |
| `bool desdeJson(const nlohmann::json & j,const Apariencia & base,Tema & out,std::string & error)` | Constrói um tema a partir de JSON: exige versão inteira não maior que a suportada e um objeto `apariencia`. Os campos ausentes recebem o valor de `base`, as cores personalizadas são substituídas por completo e `radioDifuminado` é conservado de `base`. Retorna `false` com o motivo em `error` se o JSON não for válido. |
| `std::vector<Tema> listar(const std::string & carpeta,const Apariencia & base)` | Retorna os temas `.json` legíveis da pasta, ordenados por nome; os que não têm nome assumem o do arquivo e os inválidos são omitidos. |
| `bool guardar(const std::string & carpeta,const std::string & nombre,const Apariencia & ap,std::string & error)` | Salva a aparência como tema em `<carpeta>/<nombre>.json`. Retorna `false` com o motivo em `error` se o nome ficar vazio ou a escrita falhar. |
| `bool eliminar(const std::string & carpeta,const std::string & nombre)` | Apaga o arquivo do tema com esse nome na pasta. Retorna `true` somente se o arquivo existia e foi removido. |
| `bool exportar(const std::string & ruta,const std::string & nombre,const Apariencia & ap,std::string & error)` | Escreve a aparência como tema no caminho indicado para compartilhá-la. Retorna `false` com o motivo em `error` se a escrita falhar. |
| `bool importar(const std::string & ruta,const Apariencia & base,Tema & out,std::string & error)` | Lê um tema a partir do caminho indicado, completando os campos ausentes com `base`. Retorna `false` com o motivo em `error` se não puder lê-lo ou se não for um tema válido. |

## [`Configuracion/TemasGuardados.cpp`](../../FunshiEngineGL/src/Configuracion/TemasGuardados.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool escribir(const std::string & ruta,const nlohmann::json & j,std::string & error)` | Escreve o JSON com recuo de 2 espaços em `ruta`, criando os diretórios pai. Retorna `false` com o motivo em `error` se não conseguir abrir ou escrever o arquivo. |
| `bool leer(const std::string & ruta,nlohmann::json & j,std::string & error)` | Lê e faz o parse do JSON de `ruta` em `j`. Retorna `false` com o motivo em `error` se não conseguir abrir o arquivo ou se o conteúdo não for JSON válido. |

## [`Configuracion/UbicacionMotor.h`](../../FunshiEngineGL/src/Configuracion/UbicacionMotor.h)

### `struct UbicacionMotor::Datos`

Localização do editor publicada para outras ferramentas: raiz `FunshiEngine-DATA` e caminho do executável.

### `struct UbicacionMotor::RegistroHerramienta`

Registro de uma ferramenta do ecossistema FunshiEngine salvo em `registry/<tool>.json`: identificador (`engine`, `cli`, `assets`, `ai` ou `mcp`), versão, executável, raiz de dados, comando de inicialização com seus argumentos e transporte (por exemplo, `stdio`).

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string archivoPorDefecto()` | Retorna o caminho de `ubicacion-motor.json` na pasta de dados por usuário, ou uma string vazia se não houver pasta de usuário. |
| `std::string directorioRegistro()` | Retorna a pasta `registry` dentro de `FUNSHI_HOME`, ou uma string vazia se não for possível resolvê-la. |
| `std::string archivoRegistroHerramienta(const std::string & tool)` | Retorna o caminho `registry/<tool>.json` do registro de uma ferramenta, ou uma string vazia se o nome for vazio ou se não houver pasta de registro. |
| `bool anotar(const std::string & archivo,const Datos & datos,std::string & error)` | Escreve de forma atômica em `archivo` a versão, a raiz de dados normalizada e o executável. Retorna `false` com o motivo em `error` se faltar o arquivo ou a raiz, ou se a escrita falhar. |
| `bool leer(const std::string & archivo,Datos & datos)` | Lê a localização do editor aceitando as chaves `dataDir` ou `raizDatos` e `executable` ou `ejecutable`. Retorna `false` se o arquivo não existir, não for um objeto JSON, não tiver raiz ou se a raiz não for um diretório existente; nesse caso não modifica `datos`. |
| `bool anotarHerramienta(const std::string & archivo,const RegistroHerramienta & reg,std::string & error)` | Escreve de forma atômica o registro da ferramenta com `schemaVersion`, `tool` e os campos opcionais não vazios (`version`, `executable`, `dataDir`, `command`, `args`, `transport`). Retorna `false` com o motivo em `error` se faltar o arquivo ou a ferramenta, ou se a escrita falhar. |
| `bool leerHerramienta(const std::string & archivo,RegistroHerramienta & reg)` | Lê um registro de ferramenta; exige a chave `tool` e obtém os demais campos se forem do tipo esperado. Retorna `false` sem modificar `reg` se o arquivo não existir ou não for válido. |
| `bool anotarEsteProceso(std::string & error)` | Publica a localização do processo atual: escreve `registry/engine.json` com versão, executável e raiz de dados, e `ubicacion-motor.json` na pasta por usuário. Retorna `true` se pelo menos uma escrita teve sucesso; caso contrário, deixa o erro em `error`. |

## [`Configuracion/UbicacionMotor.cpp`](../../FunshiEngineGL/src/Configuracion/UbicacionMotor.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool escribirJsonAtomico(const std::string & archivo,const nlohmann::json & j,std::string & error)` | Escreve o JSON em `archivo` de forma atômica: cria os diretórios pai, escreve em um `.tmp` e o renomeia; se a renomeação falhar, apaga o destino e tenta novamente. Retorna `false` com o motivo em `error` se falhar. |
