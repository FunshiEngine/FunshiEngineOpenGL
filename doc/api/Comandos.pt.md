# Referência da API — Comandos

[Español](Comandos.md) · [English](Comandos.en.md) · **Português** · [Русский](Comandos.ru.md) · [Deutsch](Comandos.de.md) · [日本語](Comandos.ja.md)

Sistema de desfazer e refazer do editor baseado no padrão Command. `IComando` define a operação, `GestorComandos` mantém os históricos e `ComandoAgrupado` combina vários comandos; as implementações cobrem objetos, componentes, transformações, terreno, tilemaps e propriedades de cena, e referenciam os objetos por id.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`Comandos/ComandoAgrupado.h`](../../FunshiEngineGL/src/Comandos/ComandoAgrupado.h)

### `class ComandoAgrupado`

Comando composto que agrupa vários `IComando` e os trata como uma única operação do histórico: `ejecutar` os aplica em ordem e `deshacer` os reverte em ordem inversa.

| Função | Descrição |
|---|---|
| `explicit ComandoAgrupado(std::string descripcion)` | Cria um grupo vazio com a descrição indicada. |
| `void agregar(std::unique_ptr<IComando> comando)` | Adiciona o comando ao final do grupo assumindo sua posse; ignora ponteiros nulos. |
| `bool vacio() const` | Retorna `true` se o grupo não contiver comandos. |
| `std::size_t cantidad() const` | Retorna a quantidade de comandos do grupo. |
| `void ejecutar() override` | Executa todos os comandos do grupo na ordem em que foram adicionados. |
| `void deshacer() override` | Desfaz todos os comandos do grupo na ordem inversa. |
| `std::string descripcion() const override` | Retorna a descrição informada ao construir o grupo. |

## [`Comandos/Componentes/AgregarComponenteComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AgregarComponenteComando.h)

### `class AgregarComponenteComando`

Comando desfazível que adiciona um componente a um objeto da cena por meio de `EditorController`. Conserva o componente enquanto ele não é adicionado e o recupera ao desfazer; identifica o objeto por id.

| Função | Descrição |
|---|---|
| `AgregarComponenteComando(EditorController * ec,GameObject * obj,std::unique_ptr<Component> comp,SceneRegistry * sr)` | Assume a posse do componente e guarda o id e o nome do objeto de destino e o nome simples do tipo do componente; ainda não o adiciona. |
| `~AgregarComponenteComando() override = default` | Destrutor padrão; libera o componente se o comando ainda o possuir. |
| `void ejecutar() override` | Procura o objeto por id e adiciona a ele o componente por meio de `EditorController::addComponent` (que também o registra na física, se for o caso), lembrando se foi adicionado e seu ponteiro. Não faz nada se faltarem o editor, o registro, o objeto ou o componente. |
| `void deshacer() override` | Se o componente foi adicionado, localiza-o no objeto (por ponteiro ou, se não o encontrar assim, por nome de tipo) e o extrai com `EditorController::extraerComponente`, recuperando sua posse. |
| `std::string descripcion() const override` | Retorna o texto "Agregar componente: <componente> a <objeto>". |

## [`Comandos/Componentes/AjustarPropiedadesEscenaComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AjustarPropiedadesEscenaComando.h)

### `class AjustarPropiedadesEscenaComando`

Comando desfazível que altera as propriedades da cena (luz ambiente, neblina, gravidade e fundo 2D) editadas a partir do inspetor. Guarda o estado completo anterior e posterior e busca o componente raiz a cada aplicação.

| Função | Descrição |
|---|---|
| `AjustarPropiedadesEscenaComando(EditorController * editor,const funshi::escena::PropiedadesEscena & antes,const funshi::escena::PropiedadesEscena & despues)` | Guarda o editor e cópias das propriedades da cena antes e depois da alteração. |
| `void ejecutar() override` | Aplica as propriedades posteriores à mudança. |
| `void deshacer() override` | Aplica as propriedades anteriores à mudança. |
| `std::string descripcion() const override` | Retorna o texto localizado do componente de propriedades da cena. |
| `void aplicar(const funshi::escena::PropiedadesEscena & datos)` | Obtém o componente `PropiedadesEscena` da raiz da cena atual do editor e define nele os dados indicados; não faz nada se não houver editor ou componente. |

## [`Comandos/Componentes/AjustarRectUIComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AjustarRectUIComando.h)

### `class AjustarRectUIComando`

Comando desfazível que altera o `RectTransformUI` de um elemento de Canvas ajustado com o mouse na visualização da cena. Guarda os valores completos de antes e de depois, e executar restaura o novo valor.

| Função | Descrição |
|---|---|
| `AjustarRectUIComando(SceneRegistry * registro,int idObjeto,const funshi::escena::RectTransformUI & antes,const funshi::escena::RectTransformUI & despues)` | Guarda o registro, o id do objeto e os retângulos anterior e posterior. |
| `void ejecutar() override` | Aplica o retângulo posterior à mudança. |
| `void deshacer() override` | Aplica o retângulo anterior à mudança. |
| `std::string descripcion() const override` | Retorna "Ajustar el rectangulo de interfaz del objeto <id>". |
| `void poner(const funshi::escena::RectTransformUI & valor)` | Busca o objeto por id e, se ele tiver `RectTransformUI`, define nele os dados indicados; não faz nada se faltar o registro, o objeto ou o componente. |

## [`Comandos/Componentes/AjustarVariableComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/AjustarVariableComando.h)

### `class AjustarVariableComando`

Comando desfazível que ajusta uma variável de um componente de um objeto por meio de um leitor e um escritor injetados que trabalham com texto. Captura o valor anterior ao ser construído e registra o erro da última escrita.

| Função | Descrição |
|---|---|
| `AjustarVariableComando(EditorController * ec,SceneRegistry * sr,int idObjeto,std::string nombreComponente,std::string nombreVariable,Lector lector,Escritor escritor,std::string valorNuevo)` | Guarda as referências, os nomes, as funções de acesso e o novo valor, e lê com o leitor o valor atual da variável como valor anterior se o objeto (id 0 é a raiz da cena) e o componente existirem. |
| `~AjustarVariableComando() override = default` | Destrutor padrão. |
| `void ejecutar() override` | Escreve o novo valor na variável. |
| `void deshacer() override` | Escreve o valor anterior capturado ao construir o comando. |
| `std::string descripcion() const override` | Retorna "Ajustar <variable> de <componente> en el objeto <id>". |
| `const std::string & valorAnterior() const` | Retorna o valor que a variável tinha antes do ajuste, em texto. |
| `const std::string & ultimoError() const` | Retorna a mensagem de erro da última escrita; vazia se foi aceita. |
| `void escribir(const std::string & valor)` | Limpa o último erro, procura o objeto e o componente por nome e escreve o valor com o escritor; se este o rejeitar, salva o motivo no último erro. |

## [`Comandos/Componentes/QuitarComponenteComando.h`](../../FunshiEngineGL/src/Comandos/Componentes/QuitarComponenteComando.h)

### `class QuitarComponenteComando`

Comando desfazível que remove um componente (por nome) de um objeto por meio de `EditorController`, conservando o componente extraído para reinseri-lo ao desfazer.

| Função | Descrição |
|---|---|
| `QuitarComponenteComando(EditorController * ec,GameObject * obj,const std::string & nombreComp,SceneRegistry * sr)` | Guarda o editor, o registro, o nome do componente e o id e o nome do objeto; ainda não remove nada. |
| `~QuitarComponenteComando() override = default` | Destrutor padrão; libera o componente extraído se o comando o possuir. |
| `void ejecutar() override` | Procura o componente por nome no objeto e o extrai com `EditorController::extraerComponente`, que também cancela seu registro na física; não faz nada se já houver um componente extraído ou faltarem dados. |
| `void deshacer() override` | Reinsere no objeto o componente extraído por meio de `EditorController::addComponent`. |
| `std::string descripcion() const override` | Retorna "Quitar componente: <componente> de <objeto>". |

## [`Comandos/GestorComandos.h`](../../FunshiEngineGL/src/Comandos/GestorComandos.h)

### `class GestorComandos`

Histórico de desfazer e refazer do editor baseado em `IComando`. Mantém duas pilhas com um limite padrão de 50 comandos, executa ou registra comandos e permite extrair o último ou descartar os empilhados a partir de uma marca.

| Função | Descrição |
|---|---|
| `GestorComandos() = default` | Construtor padrão: históricos vazios e limite de 50 comandos. |
| `~GestorComandos() = default` | Destrutor padrão; libera os comandos de ambas as pilhas. |
| `void ejecutar(std::unique_ptr<IComando> comando)` | Executa o comando, empilha-o no histórico de desfazer (descartando o mais antigo se o limite for excedido) e esvazia o histórico de refazer. |
| `std::string deshacer()` | Desfaz o último comando e o passa para a pilha de refazer. Retorna sua descrição, ou string vazia se não havia nada para desfazer. |
| `std::string rehacer()` | Executa novamente o último comando desfeito e o passa para a pilha de desfazer. Retorna sua descrição, ou string vazia se não havia nada para refazer. |
| `void registrar(std::unique_ptr<IComando> comando)` | Empilha um comando cujo efeito já foi aplicado, sem executá-lo, respeitando o limite e esvaziando o histórico de refazer; ignora ponteiros nulos. |
| `const IComando * ultimo() const` | Retorna o último comando da pilha de desfazer, ou `nullptr` se ela estiver vazia. |
| `std::unique_ptr<IComando> extraerUltimo()` | Retira e retorna o último comando da pilha de desfazer sem desfazê-lo, ou `nullptr` se ela estiver vazia. |
| `bool puedeDeshacer() const` | Retorna `true` se há comandos para desfazer. |
| `bool puedeRehacer() const` | Retorna `true` se há comandos para refazer. |
| `size_t cantidadDeshacer() const` | Retorna a quantidade de comandos na pilha de desfazer. |
| `void limpiar()` | Esvazia ambas as pilhas do histórico. |
| `void descartarHastaMarca(size_t cantidadPrevia,const IComando * ultimoPrevio)` | Recorta a pilha de desfazer para o tamanho `cantidadPrevia` (e esvazia a de refazer) se o comando nessa posição ainda for `ultimoPrevio`; se a marca for 0 ou não coincidir, esvazia ambas as pilhas. |
| `size_t getMaxHistorial() const` | Retorna o limite de comandos do histórico de desfazer. |
| `void setMaxHistorial(size_t max)` | Define o limite de comandos do histórico de desfazer; aplica-se nas próximas inserções. |

## [`Comandos/IComando.h`](../../FunshiEngineGL/src/Comandos/IComando.h)

### `class IComando`

Interface das operações desfazíveis do editor (padrão Command): cada implementação sabe executar-se, desfazer-se e descrever-se. É usada por `GestorComandos` e `ComandoAgrupado`.

| Função | Descrição |
|---|---|
| `virtual ~IComando() = default` | Destrutor virtual padrão. |
| `virtual void ejecutar() = 0` | Aplica o efeito do comando. |
| `virtual void deshacer() = 0` | Reverte o efeito do comando. |
| `virtual std::string descripcion() const = 0` | Retorna um texto legível que descreve o comando. |

## [`Comandos/Objetos/BorrarObjetoComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/BorrarObjetoComando.h)

### `class BorrarObjetoComando`

Comando desfazível que apaga um objeto e sua subárvore por meio de `EditorController`. Em vez de destruí-los, conserva os objetos extraídos para restaurá-los sob o pai original ao desfazer.

| Função | Descrição |
|---|---|
| `BorrarObjetoComando(EditorController * ec,GameObject * obj,SceneRegistry * sr)` | Guarda o editor, o registro e o id, o nome e o id do pai do objeto a apagar. |
| `~BorrarObjetoComando() override = default` | Destrutor padrão; libera os objetos extraídos que o comando mantiver. |
| `void ejecutar() override` | Procura o objeto por id, atualiza o id de seu pai e extrai sua subárvore com `EditorController::extraerSubarbol` (que cancela o registro de corpos físicos e limpa a seleção), salvando-a para desfazer. |
| `void deshacer() override` | Restaura a subárvore extraída sob o pai original (procurado por id) por meio de `EditorController::restaurarSubarbol`. |
| `std::string descripcion() const override` | Retorna "Borrar objeto: <nombre>". |

## [`Comandos/Objetos/CrearObjetoComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/CrearObjetoComando.h)

### `class CrearObjetoComando`

Comando desfazível que insere na cena um objeto já construído por uma fábrica. Guarda o pai por id e o resolve a cada execução; ao desfazer, extrai a subárvore criada e a conserva para refazer.

| Função | Descrição |
|---|---|
| `GameObject * resolverPadre() const` | Retorna o objeto pai buscado por id, ou a raiz da cena se não existir; `nullptr` se não houver registro. |
| `CrearObjetoComando(EditorController * ec,SceneRegistry * sr,std::unique_ptr<GameObject> o,GameObject * p=nullptr)` | Assume a posse do objeto, guarda o id do pai (0, a raiz, se não for indicado) e o nome do objeto, ou o nome de seu tipo se não tiver nome. |
| `~CrearObjetoComando() override = default` | Destrutor padrão; libera o objeto ou a subárvore que o comando mantiver. |
| `void ejecutar() override` | Na primeira vez insere o objeto com `EditorController::createGameObject` sob o pai resolvido; ao refazer, restaura a subárvore salva. Em ambos os casos registra o id do objeto criado. |
| `void deshacer() override` | Extrai da cena a subárvore do objeto criado, salva-a para refazer e deixa o id criado em -1. |
| `std::string descripcion() const override` | Retorna "Crear objeto: <nombre>". |
| `int idCreado() const` | Retorna o id do objeto criado na última execução, ou -1 se ainda não foi executado ou foi desfeito. |

## [`Comandos/Objetos/DuplicarObjetoComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/DuplicarObjetoComando.h)

### `class DuplicarObjetoComando`

Comando desfazível que duplica um objeto com sua subárvore por meio de `EditorController`, que registra os corpos clonados e publica os eventos. Guarda apenas ids: desfazer apaga as cópias e refazer duplica novamente o original.

| Função | Descrição |
|---|---|
| `DuplicarObjetoComando(EditorController * ec,GameObject * obj,GameObject * padre,SceneRegistry * sr)` | Guarda o editor, o registro, o id e o nome do objeto original e o id do pai da cópia. |
| `~DuplicarObjetoComando() override = default` | Destrutor padrão. |
| `void ejecutar() override` | Duplica o original sob o pai indicado com `EditorController::duplicarObjeto` e percorre recursivamente a cópia para registrar os ids de todos os objetos criados. |
| `void deshacer() override` | Apaga com `EditorController::deleteGameObject`, na ordem inversa, os objetos criados que ainda existam e esvazia a lista de ids. |
| `std::string descripcion() const override` | Retorna "Duplicar objeto: <nombre>". |

## [`Comandos/Objetos/EstablecerTagComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/EstablecerTagComando.h)

### `class EstablecerTagComando`

Comando desfazível que define a tag de um objeto e restaura a anterior ao desfazer.

| Função | Descrição |
|---|---|
| `EstablecerTagComando(EditorController * ec,SceneRegistry * sr,GameObject * obj,std::string nuevaEtiqueta)` | Guarda a nova tag e, do objeto, seu id, nome e tag atual. |
| `~EstablecerTagComando() override = default` | Destrutor padrão. |
| `void ejecutar() override` | Procura o objeto por id e atribui a ele o novo rótulo. |
| `void deshacer() override` | Procura o objeto por id e restaura nele o rótulo anterior. |
| `std::string descripcion() const override` | Retorna "Etiquetar <objeto> como <etiqueta>". |

## [`Comandos/Objetos/LimpiarEscenaComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/LimpiarEscenaComando.h)

### `class LimpiarEscenaComando`

Comando desfazível que esvazia a cena extraindo cada subárvore filha direta da raiz, exceto a que contém a primeira câmera do jogo. Guarda as subárvores em ordem e a posição da câmera para restaurar a hierarquia igual ao desfazer.

| Função | Descrição |
|---|---|
| `LimpiarEscenaComando(EditorController * ec,SceneRegistry * sr)` | Guarda o editor e o registro; ainda não extrai nada. |
| `~LimpiarEscenaComando() override = default` | Destrutor padrão; libera as subárvores extraídas que o comando mantiver. |
| `void ejecutar() override` | Localiza o filho direto da raiz que contém o primeiro objeto com `CameraComponent` e o conserva, anotando sua posição; extrai com `EditorController::extraerSubarbol` todos os demais filhos diretos da raiz e salva suas subárvores em ordem. |
| `void deshacer() override` | Extrai momentaneamente a subárvore conservada da câmera e restaura sob a raiz todas as subárvores salvas, reinserindo a da câmera em sua posição original. |
| `std::string descripcion() const override` | Retorna o texto localizado da ação de esvaziar a cena. |

## [`Comandos/Objetos/ReparentarComando.h`](../../FunshiEngineGL/src/Comandos/Objetos/ReparentarComando.h)

### `class ReparentarComando`

Comando desfazível que altera o pai de um objeto na hierarquia por meio de `EditorController::reparentGameObject`, guardando os ids do pai anterior e do novo.

| Função | Descrição |
|---|---|
| `ReparentarComando(EditorController * ec,GameObject * obj,GameObject * nuevoPadre,SceneRegistry * sr)` | Guarda o id e o nome do objeto, o id de seu pai atual e o id do novo pai. |
| `~ReparentarComando() override = default` | Destrutor padrão. |
| `void ejecutar() override` | Procura o objeto e o novo pai por id e move o objeto para baixo dele com `EditorController::reparentGameObject`, que atualiza o corpo físico conservando a pose; não faz nada se algum não existir. |
| `void deshacer() override` | Procura o objeto e o pai anterior por id e volta a colocá-lo sob esse pai; não faz nada se algum não existir. |
| `std::string descripcion() const override` | Retorna "Reparentar: <nombre>". |

## [`Comandos/Terreno/CapasTerrenoComando.h`](../../FunshiEngineGL/src/Comandos/Terreno/CapasTerrenoComando.h)

### `class CapasTerrenoComando`

Comando desfazível que registra no histórico a adição ou a remoção de uma camada de pintura de um `Terreno`. Guarda o `EstadoCapasTerreno` anterior e posterior; é criado com a alteração já aplicada, por isso sua primeira execução não faz nada.

| Função | Descrição |
|---|---|
| `CapasTerrenoComando(SceneRegistry * escena,int idObjeto,EstadoCapasTerreno antes,EstadoCapasTerreno despues,std::string descripcion)` | Guarda o registro, o id do objeto, os estados de camadas anterior e posterior e a descrição, marcando a alteração como já aplicada. |
| `void ejecutar() override` | Na primeira vez apenas remove a marca de mudança já aplicada; nas seguintes (refazer) restaura no `Terreno` o estado de camadas posterior. |
| `void deshacer() override` | Restaura no `Terreno` o estado de camadas anterior. |
| `std::string descripcion() const override` | Retorna a descrição recebida ao construir o comando. |
| `Terreno * terreno() const` | Retorna o componente `Terreno` do objeto buscado por id, ou `nullptr` se o objeto ou o componente não existirem. |

## [`Comandos/Terreno/PincelTerrenoComando.h`](../../FunshiEngineGL/src/Comandos/Terreno/PincelTerrenoComando.h)

### `class PincelTerrenoComando`

Comando desfazível que representa um traço completo de pincel sobre um `Terreno` como um `ParcheTerreno`. O traço já foi aplicado ao pintar: a primeira execução não faz nada, refazer escreve o estado posterior e desfazer, o anterior.

| Função | Descrição |
|---|---|
| `PincelTerrenoComando(SceneRegistry * escena,int idObjeto,ParcheTerreno parche)` | Guarda o registro, o id do objeto e o `ParcheTerreno` do traço, marcando o traço como já aplicado. |
| `void ejecutar() override` | Na primeira vez apenas remove a marca de traço já aplicado; nas seguintes aplica o `ParcheTerreno` com o estado posterior ao traço. |
| `void deshacer() override` | Aplica o `ParcheTerreno` com o estado anterior ao traço. |
| `std::string descripcion() const override` | Retorna "Pincel de terreno (<n> KB)" com o tamanho do `ParcheTerreno` em kilobytes. |
| `class:Terreno * terreno() const` | Retorna o componente `Terreno` do objeto buscado por id, ou `nullptr` se não existir. |

## [`Comandos/Terreno/ResolucionTerrenoComando.h`](../../FunshiEngineGL/src/Comandos/Terreno/ResolucionTerrenoComando.h)

### `class ResolucionTerrenoComando`

Comando desfazível que registra a alteração da quantidade de vértices de um `Terreno`, guardando os dados completos do terreno antes e depois da reamostragem. É criado com a alteração já aplicada, por isso sua primeira execução não faz nada.

| Função | Descrição |
|---|---|
| `ResolucionTerrenoComando(SceneRegistry * escena,int idObjeto,Datos antes,Datos despues,std::string descripcion)` | Guarda o registro, o id do objeto, os dados de terreno anteriores e posteriores (compartilhados) e a descrição, marcando a alteração como já aplicada. |
| `void ejecutar() override` | Na primeira vez apenas remove a marca de mudança já aplicada; nas seguintes restaura no `Terreno` os dados posteriores. |
| `void deshacer() override` | Restaura no `Terreno` os dados anteriores à mudança de resolução. |
| `std::string descripcion() const override` | Retorna a descrição recebida ao construir o comando. |
| `Terreno * terreno() const` | Retorna o componente `Terreno` do objeto buscado por id, ou `nullptr` se não existir. |

## [`Comandos/Tilemap/PintarTilesComando.h`](../../FunshiEngineGL/src/Comandos/Tilemap/PintarTilesComando.h)

### `class PintarTilesComando`

Comando desfazível que representa um traço de pintura de tiles como a lista de células alteradas (`CambioTile`) de um `Tilemap`. Executar reaplica os novos valores e desfazer devolve cada célula ao seu valor anterior.

| Função | Descrição |
|---|---|
| `PintarTilesComando(SceneRegistry * escena,int idObjeto,std::vector<CambioTile> cambios)` | Guarda o registro, o id do objeto e a lista de alterações de células. |
| `void ejecutar() override` | Reaplica ao `Tilemap` os novos valores de cada célula com `PincelTilemap::rehacer`. |
| `void deshacer() override` | Devolve cada célula do `Tilemap` ao seu valor anterior com `PincelTilemap::deshacer`. |
| `std::string descripcion() const override` | Retorna "Pintar tiles (<n> celdas)" com a quantidade de alterações. |
| `class:Tilemap * tilemap() const` | Retorna o componente `Tilemap` do objeto buscado por id, ou `nullptr` se não existir. |

## [`Comandos/Transform/TransformComando.h`](../../FunshiEngineGL/src/Comandos/Transform/TransformComando.h)

### `class TransformComando`

Comando desfazível que altera posição, rotação (ângulo e eixo) e escala do `Transform` de um objeto. Captura o estado anterior ao ser construído e recebe o novo com `setNuevoEstado`.

| Função | Descrição |
|---|---|
| `TransformComando(EditorController * ec,GameObject * obj,SceneRegistry * sr)` | Guarda o id e o nome do objeto e copia a translação, a rotação e a escala atuais de seu `Transform` como estado anterior. |
| `~TransformComando() override = default` | Destrutor padrão. |
| `void setNuevoEstado(float px,float py,float pz,float angle,float rx,float ry,float rz,float sx,float sy,float sz)` | Armazena a nova posição, o novo ângulo e eixo de rotação e a nova escala, e marca o novo estado como disponível. |
| `void ejecutar() override` | Aplica ao `Transform` do objeto a nova posição, rotação e escala; não faz nada se `setNuevoEstado` não foi chamado ou o objeto não existir. |
| `void deshacer() override` | Restaura no `Transform` do objeto a posição, a rotação e a escala anteriores. |
| `std::string descripcion() const override` | Retorna "Transformar: <nombre>". |
