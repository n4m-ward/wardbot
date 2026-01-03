# Lua Dev Tools DLL

Ferramenta de teste de scripts Lua para desenvolvedores do cliente Tibia.

## Funcionalidades

- **Sistema de Login**: Autenticação com usuários hardcoded
- **Salvar Credenciais**: Opção de lembrar usuário e senha
- **CRUD de Scripts**: Criar, editar, excluir scripts Lua
- **Execução Temporizada**: Cada script pode ter um intervalo de execução em ms
- **Ativar/Desativar**: Controle individual de cada script
- **Editor com Suporte a Tab**: Identação com Tab e Shift+Tab
- **Interface Dark Mode**: UI moderna em tema escuro
- **Log de Saída**: Visualização de erros e mensagens
- **Data de Expiração**: DLL expira automaticamente na data configurada

## Credenciais de Acesso

| Email | Senha |
|-------|-------|
| user@example.com | admin123 |
| dev@tibia.com | dev123 |
| admin@server.com | adminpass |

## Compilação com GCC (MinGW-w64)

### Requisitos

- **MinGW-w64** (GCC para Windows)
- **Lua 5.4** (headers e biblioteca)

### Passo 1: Instalar MinGW-w64

**Opção A - MSYS2 (Recomendado):**
1. Baixe e instale o MSYS2: https://www.msys2.org/
2. Abra o terminal MSYS2 e execute:
   ```bash
   pacman -S mingw-w64-x86_64-gcc
   ```
3. Adicione ao PATH: `C:\msys64\mingw64\bin`

**Opção B - MinGW-w64 standalone:**
1. Baixe de: https://www.mingw-w64.org/downloads/
2. Extraia e adicione a pasta `bin` ao PATH do sistema

**Verificar instalação:**
```cmd
g++ --version
```

### Passo 2: Instalar Lua

1. Baixe Lua 5.4 de: https://www.lua.org/download.html
2. Extraia para `C:\Lua` (ou outro diretório)
3. A estrutura deve ser:
   ```
   C:\Lua\
   ├── include\
   │   ├── lua.h
   │   ├── luaconf.h
   │   ├── lualib.h
   │   └── lauxlib.h
   └── lib\
       └── lua54.dll (ou liblua54.a)
   ```

**Alternativa com MSYS2:**
```bash
pacman -S mingw-w64-x86_64-lua
```

### Passo 3: Compilar a DLL

1. Edite `build.bat` e ajuste o caminho do Lua se necessário:
   ```batch
   set LUA_DIR=C:\Lua
   ```

2. Execute o script de build:
   ```cmd
   build.bat
   ```

3. O arquivo `lua_dev_tools.dll` será criado na pasta `build`

### Compilação Manual (sem script)

```cmd
g++ -std=c++17 -O2 -shared -o lua_dev_tools.dll ^
    -DWIN32 -D_WINDOWS -D_USRDLL ^
    -IC:\Lua\include ^
    dllmain.cpp lua_dev_tools.cpp ^
    -LC:\Lua\lib -llua54 ^
    -lcomctl32 -lgdi32 -luser32 -lkernel32 ^
    -static-libgcc -static-libstdc++ ^
    -Wl,--subsystem,windows
```

### Usando CMake (alternativo)

```bash
mkdir build
cd build
cmake .. -G "MinGW Makefiles" -DLUA_INCLUDE_DIR="C:/Lua/include" -DLUA_LIBRARIES="C:/Lua/lib/liblua54.a"
cmake --build .
```

## Instalação

1. Copie `lua_dev_tools.dll` para a pasta do cliente Tibia
2. A DLL será carregada automaticamente pelo cliente
3. Faça login com as credenciais acima

## Uso

### Interface Principal

- **Lista de Scripts**: Mostra todos os scripts salvos com status (ON/OFF)
- **Editor**: Área para editar o código Lua
- **Título**: Nome do script
- **Intervalo (ms)**: Tempo entre execuções (mínimo 100ms)
- **Botões**:
  - **New Script**: Criar novo script
  - **Toggle**: Ativar/Desativar script selecionado
  - **Delete**: Excluir script selecionado
  - **Save Script**: Salvar alterações
  - **Logout**: Sair da conta

### Atalhos do Editor

- `Tab`: Adicionar indentação
- `Shift+Tab`: Remover indentação

## Armazenamento

Os scripts são salvos em `lua_scripts.json` na mesma pasta da DLL.
As credenciais salvas ficam em `credentials.json`.

## API Exportada

A DLL exporta funções que podem ser chamadas pelo cliente:

```cpp
// Mostrar a janela
void ShowLuaDevTools();

// Esconder a janela
void HideLuaDevTools();

// Executar código Lua diretamente
int ExecuteLuaScript(const char* code);
```

## Segurança

⚠️ **ATENÇÃO**: Esta DLL é apenas para uso em desenvolvimento!
- Não distribua para jogadores
- As credenciais são hardcoded para simplicidade
- Os scripts têm acesso total ao ambiente Lua do cliente

## Estrutura de Arquivos

```
lua_dev_tools/
├── CMakeLists.txt      # Build com CMake
├── build.bat           # Build com Visual Studio
├── dllmain.cpp         # Entry point da DLL
├── lua_dev_tools.cpp   # Implementação principal
├── lua_dev_tools.h     # Header principal
├── json.hpp            # Parser JSON simples
└── README.md           # Este arquivo
```
