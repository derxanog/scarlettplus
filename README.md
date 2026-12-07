# 🌟 Scarlett Plus

<div align="center">

**Utilitário nativo em C++20 / Win32 para otimização de desempenho no Windows**

*Libere recursos do seu computador e dedique o máximo de capacidade possível à execução de programas e scripts — com possibilidade de restauração completa das configurações originais do sistema.*

<br>

![Platform](https://img.shields.io/badge/Platform-Windows%2010%2F11%20x64-0078D6?style=for-the-badge&logo=windows&logoColor=white)
![Language](https://img.shields.io/badge/Language-C%2B%2B20%20Win32-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![Open Source](https://img.shields.io/badge/Open%20Source-Yes-success?style=for-the-badge&logo=opensourceinitiative&logoColor=white)
![Version](https://img.shields.io/badge/Version-0.1.4-orange?style=for-the-badge)

</div>

---

## 📖 Índice

- [✨ O que ele faz](#-o-que-ele-faz)
- [📁 Estrutura do Projeto](#-estrutura-do-projeto)
- [🔨 Como Compilar](#-como-compilar)
- [🛡️ Whitelist de Processos](#️-whitelist-de-processos)
- [⚠️ Segurança e Avisos](#️-segurança-e-avisos)
- [📊 Status do Projeto](#-status-do-projeto)
- [💚 Código Aberto](#-código-aberto)

---

## ✨ O que ele faz

### ⚡ Máximo Desempenho
- 🧹 Encerra processos da sessão do usuário e aplicativos em segundo plano que consomem **RAM, CPU e VRAM**, preservando processos considerados críticos.
- 🪟 Fecha o `explorer.exe` de forma controlada.
- ⏸️ Pausa temporariamente serviços não essenciais do Windows, caso estejam em execução.
- 🔋 Ativa o plano de energia **Desempenho Máximo** (*Ultimate Performance*), com alternativa para *High Performance*.
- 🎬 Desativa temporariamente animações de janela.
- 🧠 Realiza operações de gerenciamento e liberação de memória.

### 🔄 Reverter Desempenho
- 🔋 Restaura o plano de energia original.
- 🎬 Reativa as animações do Windows.
- ▶️ Religa os serviços que foram pausados.
- 🪟 Reinicia o `explorer.exe`.
- 📂 Permite reabrir aplicativos do usuário, conforme as configurações disponíveis.

### 🚀 Iniciar Scarlett
- 📜 Executa o script configurado, com suporte ao `series-s.cmd`.
- ⚡ Possui opção de **Boost automático** antes da inicialização.
- 🔝 Permite definir **prioridade alta** para o processo.
- 🔌 Desativa o **Power Throttling** quando configurado.

### 📈 Aba Monitor
- 🖥️ Monitoramento de **CPU, RAM, disco e rede**.
- 🎮 Monitoramento de **GPU e VRAM**.
- 📋 Lista de processos abertos agrupados por executável.
- 🔍 Visualização individual de **PIDs** e consumo de memória.

### 🎨 Interface Leve e Configurável
- 🪟 Interface desenvolvida em **Win32/GDI**.
- 📡 Telemetria em tempo real.
- 💾 Configurações persistidas no arquivo `scarlett-plus.ini`.
- 📝 Seleção personalizada do script que será executado.

---

## 📁 Estrutura do Projeto

```text
ScarlettPlus/
├── .github/workflows/build.yml   # Build automático no GitHub Actions
├── docs/HANDOFF.md               # Registro técnico do projeto
├── src/
│   ├── app.manifest              # Manifesto UAC e DPI
│   ├── booster.cpp / booster.h   # Motor de otimização e reversão
│   ├── common.h                  # Estruturas e utilitários
│   ├── main.cpp                  # Ponto de entrada do programa
│   ├── nt_native.h               # Funções nativas do Windows
│   ├── resource.rc               # Recursos Win32
│   ├── ui.cpp / ui.h             # Interface gráfica
│   └── monitor.cpp / monitor.h   # Monitoramento do sistema
├── CMakeLists.txt                # Configuração CMake
└── README.md
```

---

## 🔨 Como Compilar

A compilação pode ser realizada diretamente pelo **CMD**, sem a necessidade de utilizar arquivos `.bat`.

### 📋 Pré-requisitos

| Requisito | Descrição |
|-----------|-----------|
| 🪟 **Sistema** | Windows 10 ou Windows 11 (64 bits) |
| 🛠️ **Build Tools** | Visual Studio Build Tools com ferramentas de C++ (MSVC) |
| 📦 **SDK** | Windows SDK instalado |
| ⚙️ **Compilador** | C++20 configurado |

### 💻 Compilação pelo CMD (MSVC)

Abra o **Developer Command Prompt for Visual Studio**, navegue até a pasta raiz do projeto e execute os comandos abaixo:

```cmd
if not exist build mkdir build

rc /nologo /fo build\resource.res src\resource.rc

cl /nologo /std:c++20 /O2 /W4 /EHsc /utf-8 /DUNICODE /D_UNICODE /Febuild\ScarlettPlus.exe /Fobuild\ src\main.cpp src\booster.cpp src\monitor.cpp src\ui.cpp build\resource.res user32.lib gdi32.lib gdiplus.lib shell32.lib advapi32.lib psapi.lib powrprof.lib comdlg32.lib ole32.lib pdh.lib dxgi.lib /link /SUBSYSTEM:WINDOWS /MANIFEST:NO
```

Após a compilação, o executável estará disponível em:

```text
📦 build\ScarlettPlus.exe
```

### 🧩 Compilação com CMake

Também é possível utilizar o **CMake** com MSVC:

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

### 🤖 GitHub Actions

O projeto também pode ser compilado automaticamente pelo **GitHub Actions**. Ao enviar alterações para o repositório, o workflow configurado poderá gerar o executável e disponibilizá-lo nos **Artifacts** da execução.

---

## 🛡️ Whitelist de Processos

Caso queira impedir que algum aplicativo específico seja encerrado durante o processo de otimização, adicione-o ao arquivo `scarlett-plus.ini`, localizado na mesma pasta do executável.

**Exemplo:**

```ini
[protegidos]
whitelist=obs64.exe|voicemeeter.exe
```

> 💡 **Dica:** Separe múltiplos executáveis usando o caractere `|` (pipe).

---

## ⚠️ Segurança e Avisos

> 🚨 **Leia com atenção antes de usar o modo Máximo Desempenho.**

- 🔐 O aplicativo solicita privilégios de **Administrador** para executar determinadas operações de gerenciamento do Windows.
- 💾 O encerramento de processos pode causar **perda de dados não salvos**.
- ⚙️ Alguns serviços e aplicativos podem apresentar comportamentos inesperados após a otimização.
- ✅ Recomenda-se **salvar todos os trabalhos** antes de utilizar o modo **Máximo Desempenho**.
- 🔄 A restauração das configurações depende das operações que o programa conseguiu registrar e executar corretamente.

---

## 📊 Status do Projeto

<div align="center">

![Status](https://img.shields.io/badge/Status-Em%20Desenvolvimento-yellow?style=for-the-badge)
![Version](https://img.shields.io/badge/Versão%20Atual-0.1.4-orange?style=for-the-badge)

</div>

> ⚠️ O **Scarlett Plus** ainda está em fase de testes e desenvolvimento. Bugs, falhas e incompatibilidades podem ocorrer.
>
> 🚧 O projeto continuará recebendo melhorias, correções e atualizações conforme os problemas forem identificados.

---

## 💚 Código Aberto

<div align="center">

**O Scarlett Plus é 100% open source.**

</div>

Você pode:

- 📖 Acessar o código-fonte
- 🔬 Estudar seu funcionamento
- 💡 Propor melhorias
- ✏️ Realizar modificações
- 🛠️ Criar sua própria build do programa

> 🔒 **Privacidade:** não coletamos dados dos usuários.

---

<div align="center">

**Feito com ❤️ para a comunidade Windows**

⭐ Se este projeto te ajudou, considere deixar uma estrela!

</div>