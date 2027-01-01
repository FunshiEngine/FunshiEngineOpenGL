# Referência da API — GestorDeArchivos

[Español](GestorDeArchivos.md) · [English](GestorDeArchivos.en.md) · **Português** · [Русский](GestorDeArchivos.ru.md) · [Deutsch](GestorDeArchivos.de.md) · [日本語](GestorDeArchivos.ja.md)

Acesso ao sistema de arquivos para o explorador do editor: constrói com `std::filesystem` uma árvore encadeada de pastas e arquivos de um projeto e oferece operações de criar, excluir, copiar, renomear e mover. Inclui a hierarquia `File`/`Carpeta` que forma os nós da árvore e `Binario`, um wrapper para abrir arquivos binários de leitura ou escrita.

Cada arquivo de `FunshiEngineGL/src/` aparece com suas classes, structs, uniões e enums; abaixo de cada tipo, uma tabela com todas as suas funções membro. As funções que não pertencem a um tipo (livres, de um namespace ou internas do arquivo) são listadas no final de cada arquivo.

## [`GestorDeArchivos/Binario.h`](../../FunshiEngineGL/src/GestorDeArchivos/Binario.h)

### `class Binario`

Wrapper de um arquivo binário identificado por seu caminho que possui um `std::ofstream` e um `std::ifstream` criados sob demanda para escrever ou ler. Não é copiável. Também pode escrever ou ler sobre um `std::ostream`/`std::istream` externo já aberto (por exemplo, em memória) que não possui, com os mesmos bytes que no arquivo.

| Função | Descrição |
|---|---|
| `explicit Binario(std::string path)` | Guarda o caminho do arquivo sem abrir nenhum fluxo. |
| `explicit Binario(std::ostream & salida)` | Usa `salida` como fluxo de escrita sem possuí-lo, sem caminho (`getPath()` retorna uma string vazia). O fluxo deve viver até `ofCloseBinary()`. |
| `explicit Binario(std::istream & entrada)` | Usa `entrada` como fluxo de leitura sem possuí-lo, sem caminho (`getPath()` retorna uma string vazia). O fluxo deve viver até `ifCloseBinary()`. |
| `~Binario()` | Fecha e libera os fluxos de escrita e leitura que tenham sido criados. |
| `Binario(const Binario &) = delete` | Construtor de cópia excluído: `Binario` não pode ser copiado. |
| `Binario & operator =(const Binario &) = delete` | Operador de atribuição por cópia excluído: `Binario` não pode ser copiado. |
| `std::string getPath()` | Retorna o caminho do arquivo. |
| `bool ofOpenBinary()` | Descarta o fluxo de escrita anterior e abre um novo em modo binário, truncando o arquivo. Retorna `false` e informa por `std::cerr` se não puder ser aberto; nesse caso o arquivo existente permanece intacto. Com um fluxo externo não abre nada e retorna se o fluxo está em bom estado. |
| `bool ifOpenBinary()` | Descarta o fluxo de leitura anterior e abre um novo em modo binário. Retorna `false` e informa por `std::cerr` se não puder ser aberto. Com um fluxo externo não abre nada e retorna se o fluxo está em bom estado. |
| `void ofCloseBinary()` | Fecha o fluxo de escrita se existir, sem liberá-lo. Com um fluxo externo esvazia-o com `flush()` e o solta sem fechá-lo. |
| `void ifCloseBinary()` | Fecha o fluxo de leitura se existir, sem liberá-lo. Com um fluxo externo o solta sem fechá-lo. |
| `std::ofstream * getOfBinariFile()` | Retorna o fluxo de escrita de arquivo (de propriedade de `Binario`), ou `nullptr` se nunca foi aberto ou se é usado um fluxo externo. |
| `std::ifstream * getIfBinariFile()` | Retorna o fluxo de leitura de arquivo (de propriedade de `Binario`), ou `nullptr` se nunca foi aberto ou se é usado um fluxo externo. |
| `std::ostream * getSalida()` | Retorna o fluxo de escrita vigente: o externo ou o de arquivo (mesmo que não tenha sido possível abri-lo); `nullptr` se não houver nenhum. |
| `std::istream * getEntrada()` | Retorna o fluxo de leitura vigente: o externo ou o de arquivo (mesmo que não tenha sido possível abri-lo); `nullptr` se não houver nenhum. |
| `bool salidaAbierta() const` | Indica se há um fluxo de escrita utilizável: o externo ou o arquivo aberto. |
| `bool entradaAbierta() const` | Indica se há um fluxo de leitura utilizável: o externo ou o arquivo aberto. |

## [`GestorDeArchivos/Carpeta.h`](../../FunshiEngineGL/src/GestorDeArchivos/Carpeta.h)

### `class Carpeta`

Nó de pasta da árvore de arquivos, derivado de `File`, com um indicador de se ela se encontra aberta (expandida) no explorador.

| Função | Descrição |
|---|---|
| `explicit Carpeta(std::string pathName)` | Constrói a pasta com seu nome e a deixa fechada. |
| `bool isOpen()` | Retorna `true` se a pasta for marcada como aberta. |
| `void setStateOpenOrClose(bool open)` | Marca a pasta como aberta ou fechada. |

## [`GestorDeArchivos/File.h`](../../FunshiEngineGL/src/GestorDeArchivos/File.h)

### `class File`

Nó base da árvore de arquivos: guarda o nome do elemento e o caminho da pasta que o contém. `Carpeta` o especializa para diretórios.

| Função | Descrição |
|---|---|
| `explicit File(std::string pathName)` | Constrói o nó com seu nome e um caminho de contêiner vazio. |
| `virtual ~File() = default` | Destrutor virtual padrão. |
| `virtual std::string getPathRoot()` | Retorna o caminho da pasta que contém o elemento. |
| `virtual std::string getPathName()` | Retorna o nome do elemento. |
| `virtual void setPathRoot(std::string pathRoot)` | Atribui o caminho da pasta que contém o elemento. |

## [`GestorDeArchivos/GestorDeArchivos.h`](../../FunshiEngineGL/src/GestorDeArchivos/GestorDeArchivos.h)

### `class GestorDeArchivos`

Gerenciador do sistema de arquivos do explorador: constrói uma `ArbolEnlazado<File*>` com as pastas e arquivos de um projeto (sem seguir links simbólicos) e executa operações de disco com `std::filesystem`. Possui a árvore que constrói e libera os `File*` de seus nós; não é copiável.

| Função | Descrição |
|---|---|
| `void recorrerDir(const std::string & path,Position<File * > * parent)` | Percorre recursivamente o diretório `path` e adiciona como filhos de `parent` uma `Carpeta` ou um `File` por entrada, com seu caminho contêiner. Omite links simbólicos e entradas com erro, e não faz nada se o diretório não puder ser aberto. |
| `void liberarPreOrden(ArbolEnlazado<File * > * arbol,Position<File * > * p)` | Libera em pré-ordem os `File*` da subárvore que começa em `p`, sem destruir os nós da árvore. |
| `bool compareTreesByPath(ArbolEnlazado<File * > * first,ArbolEnlazado<File * > * second)` | Retorna `true` se as duas árvores tiverem a mesma estrutura com nomes e caminhos iguais em cada nó; duas árvores vazias são iguais. |
| `bool preOrdenNoExaustivo(ArbolEnlazado<File * > * first,ArbolEnlazado<File * > * second,Position<File * > * left,Position<File * > * right)` | Compara recursivamente em pré-ordem as subárvores de `left` e `right` (nome, caminho, quantidade e ordem dos filhos) e retorna `false` na primeira diferença. |
| `explicit GestorDeArchivos(std::string pathProyect,std::string rootName="FunshiEngine-DATA")` | Cria uma árvore vazia e a constrói a partir de `pathProyect` com `setTreeFilePath`, usando `rootName` ("FunshiEngine-DATA" por padrão) como nome da raiz. |
| `~GestorDeArchivos()` | Libera os `File*` de todos os nós e a árvore. |
| `GestorDeArchivos(const GestorDeArchivos &) = delete` | Construtor de cópia excluído: `GestorDeArchivos` não pode ser copiado. |
| `GestorDeArchivos & operator =(const GestorDeArchivos &) = delete` | Operador de atribuição por cópia excluído: `GestorDeArchivos` não pode ser copiado. |
| `ArbolEnlazado<File * > * getTreeFilePath()` | Retorna a árvore de arquivos atual (propriedade do gerenciador). |
| `bool setTreeFilePath(const std::string & path,std::string name)` | Reconstrói a árvore a partir de `path` com uma raiz `Carpeta` chamada `name` (ou o nome atual se estiver vazio). Se o resultado for diferente da árvore anterior, substitui-a, libera a antiga e retorna `true`; se for idêntico, descarta o novo e retorna `false`. |
| `const std::string & getRootName() const` | Retorna o nome da pasta raiz da árvore. |
| `bool eliminarCarpeta(const std::string & path)` | Remove recursivamente a pasta ou o arquivo de `path`. Retorna `true` se não houve erro e pelo menos um elemento foi apagado. |
| `bool eliminarArchivo(const std::string & path)` | Remove o arquivo regular de `path`. Retorna `false` se o caminho estiver vazio, não for um arquivo regular ou a exclusão falhar. |
| `bool crearCarpeta(const std::string & path)` | Cria o diretório de `path`. Retorna `false` se o caminho estiver vazio, se já existia ou se o sistema rejeitar a criação. |
| `bool crearArchivo(const std::string & path,const std::string & contenido)` | Cria ou trunca o arquivo de `path` em modo binário e escreve `contenido`. Retorna `false` se o caminho estiver vazio ou se a abertura ou a escrita falhar. |
| `bool copiarCarpeta(const std::string & origen,const std::string & destino)` | Copia recursivamente `origen` em `destino`, sobrescrevendo arquivos existentes. Retorna `false` se algum caminho estiver vazio, se o destino estiver dentro da origem ou se a cópia falhar ou não deixar um diretório em `destino`. |
| `bool copiarArchivo(const std::string & origen,const std::string & destino)` | Copia o arquivo `origen` em `destino`, sobrescrevendo-o se existir. Retorna `false` se algum caminho estiver vazio ou a cópia falhar. |
| `bool renombrar(const std::string & ruta,const std::string & nuevoNombre)` | Renomeia o elemento de `ruta` para `nuevoNombre` dentro da mesma pasta. Retorna `false` se algum argumento estiver vazio, o nome contiver `/` ou `\`, o destino existir e for outro elemento, ou se a renomeação falhar. |
| `bool mover(const std::string & origen,const std::string & destino)` | Move um arquivo ou pasta para o caminho completo `destino` com `rename` e, se falhar (por exemplo, entre volumes), copia e apaga a origem. Retorna `false` se a origem não existir, se o destino já existir, se uma pasta fosse movida para dentro de si mesma ou se a operação falhar. |

## [`GestorDeArchivos/GestorDeArchivos.cpp`](../../FunshiEngineGL/src/GestorDeArchivos/GestorDeArchivos.cpp)

### Funções livres e internas

| Função | Descrição |
|---|---|
| `bool destinoDentroDelOrigen(const std::filesystem::path & origen,const std::filesystem::path & destino)` | Retorna `true` se o caminho de destino, normalizado lexicamente, estiver dentro do caminho de origem ou coincidir com ele (comparação por componentes com `rutaBajo`). |
