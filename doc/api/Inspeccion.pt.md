# Referência da API — Inspeccion

[Español](Inspeccion.md) · [English](Inspeccion.en.md) · **Português** · [Русский](Inspeccion.ru.md) · [Deutsch](Inspeccion.de.md) · [日本語](Inspeccion.ja.md)

API de inspeção e edição de cenas sem interface gráfica, usada pela CLI e por testes sem janela. Define o contrato `IApiEscena` com vistas de objetos, componentes e variáveis, sua implementação sobre o registro da cena e o gerenciador de comandos do editor (de modo que cada alteração pode ser desfeita), o catálogo de propriedades legíveis e graváveis de cada tipo de componente e a conversão entre valores e texto.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Inspeccion/ApiEscena.h`](../../FunshiEngineGL/src/Inspeccion/ApiEscena.h)

### `struct MotorInspeccion::FiltroObjetos`

Filtro combinável para listar objetos da cena: tipo de componente (nome canônico ou alias), tag exata, nome exato ou parcial, id exato, tipo de objeto e limite de resultados (0 sem limite). Os campos vazios não filtram.

### `struct MotorInspeccion::VistaObjeto`

Resumo de um objeto da cena: id, nome, tag, tipo de objeto, id do pai (0 na raiz), posições global e local e quantidade de componentes.

### `struct MotorInspeccion::VistaVariable`

Variável de um componente exposta pela API: nome, nome do tipo de valor e valor atual em texto.

### `struct MotorInspeccion::VistaComponente`

Componente de um objeto exposto pela API: tipo canônico, rótulo legível e lista de variáveis com seus valores.

### `class MotorInspeccion::IApiEscena`

Interface pública para inspecionar e modificar uma cena sem GUI: listar e consultar objetos, ler componentes e variáveis, criar objetos, alterar tags, adicionar e remover componentes, atribuir variáveis a partir de texto, consultar posições e salvar ou carregar a cena. É implementada por `InspeccionEscena`; os métodos que modificam retornam `false` com o motivo em `error` sem deixar alterações pela metade.

| Função | Descrição |
|---|---|
| `virtual ~IApiEscena() = default` | Destrutor virtual padrão. |
| `virtual std::vector<VistaObjeto> listarObjetos(const FiltroObjetos & filtro) = 0` | Método virtual puro: retorna as visões dos objetos da cena que cumprem `filtro`. |
| `virtual std::optional<VistaObjeto> objetoPorId(int id) = 0` | Método virtual puro: retorna a visão do objeto com o id fornecido, ou `std::nullopt` se não existir. |
| `virtual std::vector<VistaComponente> componentesDe(int idObjeto) = 0` | Método virtual puro: retorna os componentes de um objeto com suas variáveis e valores; com id 0 retorna as propriedades da cena e, se o objeto não existir, uma lista vazia. |
| `virtual std::vector<std::string> tiposDeComponente() = 0` | Método virtual puro: retorna os nomes canônicos dos tipos de componente que podem ser adicionados. |
| `virtual bool crearObjeto(const std::string & nombre,int idPadre,int & idCreado,std::string & error) = 0` | Método virtual puro: cria um objeto simples com `nombre` sob `idPadre` (0 para a raiz) e deixa seu id em `idCreado`. |
| `virtual bool establecerEtiqueta(int idObjeto,const std::string & etiqueta,std::string & error) = 0` | Método virtual puro: define o rótulo de um objeto. |
| `virtual bool crearComponente(int idObjeto,const std::string & tipo,std::string & error) = 0` | Método virtual puro: adiciona a um objeto um componente do tipo indicado respeitando os pré-requisitos do catálogo de componentes. |
| `virtual bool quitarComponente(int idObjeto,const std::string & tipo,std::string & error) = 0` | Método virtual puro: remove de um objeto o componente do tipo indicado. |
| `virtual bool asignarVariable(int idObjeto,const std::string & tipoComponente,const std::string & variable,const std::string & valor,std::string & error) = 0` | Método virtual puro: escreve uma variável de um componente a partir de seu valor em texto; com id 0, escreve uma propriedade da cena. |
| `virtual bool posicionGlobal(int idObjeto,std::array<float,3> & xyz) = 0` | Método virtual puro: obtém em `xyz` a posição global de um objeto. |
| `virtual bool guardarEscena(const std::string & prefijo,std::string & error) = 0` | Método virtual puro: salva a cena com o prefixo de caminho fornecido (índice `<prefijo>BBDDObjetos.txt` e binários na pasta `<prefijo>/`). |
| `virtual bool cargarEscena(const std::string & prefijo,std::string & error) = 0` | Método virtual puro: carrega a cena salva com o prefixo de caminho dado. |
| `virtual int version() const = 0` | Método virtual puro: retorna a versão do contrato da API. |

## [`Inspeccion/InspeccionEscena.h`](../../FunshiEngineGL/src/Inspeccion/InspeccionEscena.h)

### `class MotorInspeccion::InspeccionEscena`

Implementação de `IApiEscena` sobre um `SceneRegistry`, um `EditorController` e um `SceneSerializer` injetados, que não cria nem destrói. As modificações são executadas como comandos no gerenciador do editor e não dependem da GUI nem da pilha gráfica.

| Função | Descrição |
|---|---|
| `InspeccionEscena(SceneRegistry * escena,EditorController * editor,SceneSerializer * serializador=nullptr)` | Guarda os ponteiros para a cena, para o controlador do editor e para o serializador (este último opcional). |
| `~InspeccionEscena() override = default` | Destrutor padrão: não libera as dependências injetadas. |
| `std::vector<VistaObjeto> listarObjetos(const FiltroObjetos & filtro) override` | Percorre os objetos da cena após atualizar sua visão e retorna os que cumprem o filtro por id, tag, nome, tipo de objeto e componente, até o limite indicado. Retorna uma lista vazia se não houver cena ou se o tipo de componente não existir. |
| `std::optional<VistaObjeto> objetoPorId(int id) override` | Retorna a visão do objeto com o id fornecido, ou `std::nullopt` se não existir. |
| `std::vector<VistaComponente> componentesDe(int idObjeto) override` | Retorna cada componente do objeto (ou da raiz com id 0, apenas os marcados como exclusivos da raiz) com seu rótulo do catálogo e suas variáveis lidas como texto segundo `CatalogoPropiedades`. Retorna uma lista vazia se o objeto não existir ou não tiver componentes. |
| `std::vector<std::string> tiposDeComponente() override` | Retorna os nomes canônicos de todos os descritores de `CatalogoComponentes`. |
| `bool crearObjeto(const std::string & nombre,int idPadre,int & idCreado,std::string & error) override` | Cria um objeto simples com `GameObjectFactory` e o adiciona à cena sob o pai indicado por meio de um `CrearObjetoComando`; deixa o id em `idCreado`. Retorna `false` se não houver cena ou editor, o pai não existir ou a criação não tiver produzido um id válido. |
| `bool establecerEtiqueta(int idObjeto,const std::string & etiqueta,std::string & error) override` | Define o rótulo do objeto por meio de um `EstablecerTagComando`. Retorna `false` se o objeto ou o editor não existirem. |
| `bool crearComponente(int idObjeto,const std::string & tipo,std::string & error) override` | Cria o componente do tipo indicado e o adiciona com um `AgregarComponenteComando`. Retorna `false` se o objeto ou o tipo não existirem, o componente for exclusivo da raiz, o objeto já tiver esse componente ou um colisor, o pré-requisito não for atendido ou a criação falhar. |
| `bool quitarComponente(int idObjeto,const std::string & tipo,std::string & error) override` | Remove o componente do tipo indicado com um `QuitarComponenteComando`. Retorna `false` se o objeto ou o tipo não existirem, se o objeto não tiver esse componente ou se o componente for exclusivo da raiz. |
| `bool asignarVariable(int idObjeto,const std::string & tipoComponente,const std::string & variable,const std::string & valor,std::string & error) override` | Valida o texto com a propriedade do catálogo e aplica o valor com um `AjustarVariableComando`. Retorna `false` se o objeto, o componente ou a variável não existirem, se com id 0 o componente não for da cena, se o texto não for válido ou se o componente rejeitar o valor. |
| `bool posicionGlobal(int idObjeto,std::array<float,3> & xyz) override` | Copia em `xyz` a translação da transformação global do objeto. Retorna `false` se o objeto não existir ou não tiver transformação global. |
| `bool guardarEscena(const std::string & prefijo,std::string & error) override` | Cria a pasta `prefijo`, salva a cena com o serializador e verifica se o índice foi escrito. Retorna `false` se não houver serializador ou se a criação da pasta ou o salvamento falharem. |
| `bool cargarEscena(const std::string & prefijo,std::string & error) override` | Carrega a cena a partir de `<prefijo>BBDDObjetos.txt` e da pasta `prefijo` com o serializador. Retorna `false` se não houver serializador, se o índice não existir ou se o carregamento falhar. |
| `int version() const override` | Retorna `versionApiEscena`. |
| `GameObject * objetoPorIdInterno(int id) const` | Retorna o objeto da cena com o id fornecido, ou `nullptr` se não houver cena ou se o id não for positivo. |
| `GameObject * raizSiEsEscena(int id) const` | Retorna a raiz da cena se `id` for 0 e houver cena; caso contrário, `nullptr`. |
| `VistaObjeto vistaDe(GameObject * objeto) const` | Constrói a `VistaObjeto` de um objeto: id, nome, tag, tipo de objeto, id do pai, posições local e global e quantidade de componentes. |
| `std::string canonicalizarTipo(const std::string & tipo) const` | Retorna o nome canônico de um tipo de componente resolvendo os aliases de `CatalogoComponentes`, ou uma string vazia se o tipo não existir. |

## [`Inspeccion/InspeccionEscena.cpp`](../../FunshiEngineGL/src/Inspeccion/InspeccionEscena.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string minusculas(const std::string & texto)` | Retorna uma cópia de `texto` convertida em minúsculas com `std::tolower`. |
| `bool coincideNombre(const std::string & texto,const std::string & patron,bool parcial)` | Compara um nome com um padrão sem diferenciar maiúsculas: igualdade exata ou, se `parcial` for verdadeiro, que o texto contenha o padrão. |

## [`Inspeccion/PropiedadesComponentes.h`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentes.h)

### `struct MotorInspeccion::DefPropiedad`

Variável de um componente acessível pela API: nome estável, rótulo, `TipoValor`, valores permitidos para enumerações, funções para ler como texto, validar texto e escrever por meio dos getters e setters públicos do componente, intervalo opcional e valor padrão em texto.

### `class MotorInspeccion::CatalogoPropiedades`

Catálogo singleton das variáveis expostas por cada tipo de componente, indexado por nome canônico. É a fonte consultada por `InspeccionEscena` e pela CLI para ler e escrever variáveis.

| Função | Descrição |
|---|---|
| `static const CatalogoPropiedades & instancia()` | Retorna a instância única do catálogo, construída no primeiro uso. |
| `const std::vector<DefPropiedad> * de(const std::string & tipo) const` | Retorna as propriedades do tipo de componente indicado, ou `nullptr` se esse tipo não expuser variáveis. |
| `const DefPropiedad * buscar(const std::string & tipo,const std::string & variable) const` | Busca dentro de um tipo de componente a propriedade cujo nome coincide com `variable` sem diferenciar maiúsculas. Retorna `nullptr` se o tipo ou a variável não existirem. |
| `const std::vector<std::string> & tipos() const` | Retorna os tipos de componente que expõem variáveis, em ordem alfabética. |
| `CatalogoPropiedades()` | Registra as propriedades de todas as famílias de componentes (cena, física, renderização, interface e efeitos) e ordena alfabeticamente a lista de tipos. |
| `void registrar(const std::string & tipo,std::vector<DefPropiedad> propiedades)` | Associa a lista de propriedades ao tipo de componente; se a lista estiver vazia, não registra nada. |
| `void registrarEscena()` | Registra as propriedades dos componentes de cena: `Transform`, `Light`, `CameraComponent`, `Color`, `Grid`, `Skybox` e `PropiedadesEscena`. |
| `void registrarFisica()` | Registra as propriedades de `RigidBody` e dos colisores (`EsfereCollider`, `CubeCollider`, `CapsuleCollider`, `MallaCollider`, `TilemapCollider` e `TerrenoCollider`), estes com suas propriedades visuais comuns. |
| `void registrarRender()` | Registra as propriedades dos componentes de renderização e animação: `Material`, `SocketHueso`, `EmisorParticulas`, `Materiales`, `SpriteRenderer`, `Animador2D`, `Model`, `Tilemap`, `Terreno`, `AnimadorTransform` e `AnimadorEsqueletico`. |
| `void registrarInterfaz()` | Registra as propriedades de `AudioSource`, `Musica`, `InterfaceComponent`, `Canvas` e `Script`. |
| `void registrarEfectos()` | Registra as propriedades escalares de `EfectoPantalla`, como o shader do projeto e o modo de fixação. |

### Funções livres e internas

| Função | Descrição |
|---|---|
| `DefPropiedad conMinimo(DefPropiedad propiedad,float minimo)` | Retorna a propriedade com um mínimo admitido; os valores menores são rejeitados ao validar e escrever. |
| `DefPropiedad conRango(DefPropiedad propiedad,float minimo,float maximo)` | Retorna a propriedade com um intervalo `[minimo, maximo]` admitido; os valores fora dele ou não finitos são rejeitados ao validar e escrever. |
| `DefPropiedad conDefecto(DefPropiedad propiedad,std::string texto)` | Retorna a propriedade com `porDefecto` igual a `texto`. |

## [`Inspeccion/PropiedadesComponentes.cpp`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentes.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `DefPropiedad aplicarRango(DefPropiedad p)` | Envolve `validar` e `escribir` da propriedade com uma verificação de intervalo: o texto deve ser um float finito dentro do mínimo e do máximo definidos; caso contrário, a operação falha com o motivo em `error`. |

## [`Inspeccion/PropiedadesComponentesDetalle.h`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentesDetalle.h)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `template<typename T> DefPropiedad propiedadFlotante(std::string nombre,std::string etiqueta,std::function<float (T *)> getter,std::function<void (T *,float)> setter)` | Cria uma propriedade de ponto flutuante para o componente `T` a partir de um getter e um setter: lê com `textoFlotante` e valida e escreve com `leerFlotante`. |
| `template<typename T> DefPropiedad propiedadFlotanteValidado(std::string nombre,std::string etiqueta,std::function<float (T *)> getter,std::function<bool (T *,float)> setter)` | Cria uma propriedade de ponto flutuante cujo setter retorna `bool`; se o componente rejeitar o valor, `escribir` falha com a mensagem "el motor rechazo el valor". |
| `template<typename T> DefPropiedad propiedadBooleana(std::string nombre,std::string etiqueta,std::function<bool (T *)> getter,std::function<void (T *,bool)> setter)` | Cria uma propriedade booleana para o componente `T` que é lida e escrita como `true`/`false` (também aceita `1`/`0`). |
| `template<typename T> DefPropiedad propiedadEntera(std::string nombre,std::string etiqueta,std::function<int (T *)> getter,std::function<void (T *,int)> setter)` | Cria uma propriedade inteira para o componente `T` que é lida com `textoEntero` e validada e escrita com `leerEntero`. |
| `template<typename T> DefPropiedad propiedadTexto(std::string nombre,std::string etiqueta,std::function<std::string (T *)> getter,std::function<void (T *,const std::string &)> setter)` | Cria uma propriedade de texto para o componente `T`; qualquer texto é válido e é passado tal como é ao setter. |
| `template<typename T> DefPropiedad propiedadEnumeracion(std::string nombre,std::string etiqueta,std::vector<std::string> admitidos,std::function<int (T *)> getter,std::function<void (T *,int)> setter)` | Cria uma propriedade de enumeração que é lida e escrita pelo nome de seu valor em `admitidos`; se o inteiro lido ficar fora do intervalo, seu número é mostrado, e os textos não admitidos falham com a lista de valores válidos. |
| `template<typename T> DefPropiedad propiedadVec2(std::string nombre,std::string etiqueta,std::function<std::array<float,2> (T *)> getter,std::function<void (T *,float,float)> setter)` | Cria uma propriedade `Vec2` para o componente `T` que é lida como dois números separados por espaço e escrita com `leerVec2`. |
| `template<typename T> DefPropiedad propiedadVec3(std::string nombre,std::string etiqueta,std::function<std::array<float,3> (T *)> getter,std::function<void (T *,float,float,float)> setter)` | Cria uma propriedade `Vec3` para o componente `T` que é lida como três números separados por espaço e escrita com `leerVec3`. |
| `template<typename T> DefPropiedad propiedadVec4(std::string nombre,std::string etiqueta,std::function<std::array<float,4> (T *)> getter,std::function<void (T *,float,float,float,float)> setter)` | Cria uma propriedade `Vec4` para o componente `T` que é lida como quatro números separados por espaço e escrita com `leerVec4`. |
| `std::vector<DefPropiedad> propiedadesCapasTerreno()` | Retorna as propriedades de camadas do `Terreno`: `layerCount`, `blendContrast` e `layers`, esta última com a lista completa de camadas em JSON que, ao ser escrita, ajusta a quantidade e os dados de cada camada. |

## [`Inspeccion/PropiedadesComponentesFisica.cpp`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentesFisica.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `template<typename T> void agregarVisualesCollider(std::vector<DefPropiedad> & props)` | Adiciona a `props` as propriedades visuais comuns de um collider `T`: deslocamento local, visibilidade na cena, se usa cor personalizada e cor RGBA. |

## [`Inspeccion/PropiedadesTerreno.cpp`](../../FunshiEngineGL/src/Inspeccion/PropiedadesTerreno.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `json capasAJson(const Terreno & t)` | Converte as camadas de pintura do terreno em um array JSON com nome, cor, textura, tamanho da textura, normal map, intensidade da normal e antitiling de cada camada. |
| `bool capasDesdeJson(const std::string & texto,const Terreno & t,std::vector<CapaTerreno> & capas,std::string & error)` | Interpreta um array JSON de 1 a `Terreno::kCapasMax` camadas; cada campo omitido recebe o valor da camada existente nessa posição ou de uma nova camada. Retorna `false` com o motivo em `error` se o JSON não for uma lista válida, se uma camada não for objeto ou se uma cor não tiver três números. |

## [`Inspeccion/TextoValor.h`](../../FunshiEngineGL/src/Inspeccion/TextoValor.h)

### `enum MotorInspeccion::TipoValor`

Tipos de dado que a API de inspeção lê e escreve como texto: `Entero`, `Flotante`, `Booleano`, `Texto`, `Vec2`, `Vec3`, `Vec4` e `Enumeracion`.

### Funções livres e internas

| Função | Descrição |
|---|---|
| `const char * nombreDeTipoValor(TipoValor tipo)` | Retorna o nome legível de um `TipoValor`, ou `"Desconocido"` se não for reconhecido. |
| `std::string textoEntero(int valor)` | Retorna o inteiro como texto decimal. |
| `std::string textoFlotante(float valor)` | Retorna a representação mais curta (entre 6 e 9 dígitos significativos) que é lida novamente como o mesmo `float`; os não finitos são escritos `nan`, `inf` ou `-inf`. |
| `std::string textoBooleano(bool valor)` | Retorna `"true"` ou `"false"`. |
| `std::string textoVec2(float x,float y)` | Retorna os dois floats separados por um espaço. |
| `std::string textoVec3(float x,float y,float z)` | Retorna os três floats separados por espaços. |
| `std::string textoVec4(float x,float y,float z,float w)` | Retorna os quatro floats separados por espaços. |
| `bool leerEntero(const std::string & texto,int & valor,std::string & error)` | Interpreta o texto recortado como inteiro decimal. Retorna `false` com o motivo em `error`, sem tocar em `valor`, se for vazio, tiver caracteres sobrando ou exceder o intervalo de `int`. |
| `bool leerFlotante(const std::string & texto,float & valor,std::string & error)` | Interpreta o texto recortado como ponto flutuante. Retorna `false` com o motivo em `error`, sem tocar em `valor`, se for vazio, não numérico ou não finito. |
| `bool leerBooleano(const std::string & texto,bool & valor,std::string & error)` | Interpreta `true`/`1` ou `false`/`0` sem diferenciar maiúsculas. Retorna `false` com o motivo em `error` para qualquer outro texto. |
| `bool leerVec2(const std::string & texto,float & x,float & y,std::string & error)` | Interpreta exatamente dois números de ponto flutuante separados por espaços, vírgulas ou ponto e vírgula. Retorna `false` com o motivo se a quantidade ou algum número não for válido. |
| `bool leerVec3(const std::string & texto,float & x,float & y,float & z,std::string & error)` | Interpreta exatamente três números de ponto flutuante separados por espaços, vírgulas ou ponto e vírgula. Retorna `false` com o motivo se a quantidade ou algum número não for válido. |
| `bool leerVec4(const std::string & texto,float & x,float & y,float & z,float & w,std::string & error)` | Interpreta exatamente quatro números de ponto flutuante separados por espaços, vírgulas ou ponto e vírgula. Retorna `false` com o motivo se a quantidade ou algum número não for válido. |

## [`Inspeccion/TextoValor.cpp`](../../FunshiEngineGL/src/Inspeccion/TextoValor.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `std::string recortar(const std::string & texto)` | Retorna `texto` sem os espaços em branco iniciais e finais. |
| `std::vector<std::string> separarNumeros(const std::string & texto)` | Divide `texto` em partes separadas por espaços, vírgulas ou ponto e vírgula, descartando separadores repetidos. |
