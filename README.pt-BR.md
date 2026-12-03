<div align="center">

<img src="assets/logo.svg" width="112" alt="Logo do ClaudeBar">

# ClaudeBar

**Seu uso do Claude, a um olhar de distância.**<br>
Um app nativo e leve para a barra de menus do macOS e a bandeja do Windows que mostra quanto do seu plano Claude você já usou.

[![Build](https://img.shields.io/github/actions/workflow/status/MichelleBudri/my-claude-bar/build.yml?branch=main&style=for-the-badge&logo=github&label=build)](https://github.com/MichelleBudri/my-claude-bar/actions/workflows/build.yml)
[![Release](https://img.shields.io/github/v/release/MichelleBudri/my-claude-bar?style=for-the-badge&color=D97757)](https://github.com/MichelleBudri/my-claude-bar/releases/latest)
[![macOS 13+](https://img.shields.io/badge/macOS-13%2B-1C1C1E?style=for-the-badge&logo=apple&logoColor=white)](#instalacao)
[![Windows 10+](https://img.shields.io/badge/Windows-10%2B-0078D4?style=for-the-badge&logo=windows&logoColor=white)](#windows)
[![Swift 5.9+](https://img.shields.io/badge/Swift-5.9%2B-F05138?style=for-the-badge&logo=swift&logoColor=white)](Package.swift)
[![Licença: MIT](https://img.shields.io/badge/licen%C3%A7a-MIT-D97757?style=for-the-badge)](LICENSE)

[English](README.md) · **Português**

[Funcionalidades](#funcionalidades) · [Instalação](#instalacao) · [Windows](#windows) · [Como funciona](#como-funciona) · [Privacidade](#privacidade) · [Problemas](#problemas)

<br>

<img src="assets/preview.svg" width="760" alt="Prévia animada: o item da barra fica amarelo acima de 50% e vermelho acima de 80%">

</div>

<br>

<a id="funcionalidades"></a>

## ✨ Funcionalidades

<table>
<tr>
<td width="50%" valign="top">

### 👀 Sempre visível
A porcentagem da sessão de 5 horas fica na barra de menus, ao lado de um ícone no estilo do Claude. Não precisa abrir nada.

</td>
<td width="50%" valign="top">

### 🚦 Cores por nível
O item fica na cor padrão até 50%, **🟡 amarelo** acima de 50% e **🔴 vermelho** acima de 80%.

</td>
</tr>
<tr>
<td valign="top">

### 📊 Sessão + semanal
Clique para ver o limite da **sessão** (5h) e o **semanal** (7 dias), e quando cada um renova.

</td>
<td valign="top">

### 🔄 Sempre atualizado
Os números se atualizam sozinhos a cada 2 minutos e logo depois que o computador acorda. Use <kbd>⌘</kbd> <kbd>R</kbd> no macOS ou **Atualizar agora** no Windows.

</td>
</tr>
<tr>
<td valign="top">

### ⚡ Sem configuração
Usa o login que você já tem no Claude Code. Não precisa de chave de API nem de configuração.

</td>
<td valign="top">

### 🪶 Nativo e leve
Swift e SwiftUI puros no macOS, um único executável de 340 KB no Windows. Sem dependências, sem janela, e pode abrir ao iniciar sessão.

</td>
</tr>
</table>

<a id="instalacao"></a>

## 📦 Instalação

### 🍎 macOS

> [!NOTE]
> **Requisitos:** macOS 13 (Ventura) ou superior · Xcode ou Command Line Tools (Swift 5.9+) · [Claude Code](https://claude.com/claude-code) instalado e com login feito

```bash
git clone https://github.com/MichelleBudri/my-claude-bar.git
cd my-claude-bar
make install
```

O comando compila o `ClaudeBar.app`, copia para `/Applications` e abre o app. Para ele abrir sozinho ao ligar o Mac, ative **Abrir ao iniciar sessão** no menu.

<details>
<summary><b>Todos os comandos <code>make</code></b></summary>
<br>

| Comando | O que faz |
|---|---|
| `make app` | Compila `build/ClaudeBar.app` |
| `make run` | Compila e abre o app a partir de `build/` |
| `make install` | Compila e instala em `/Applications` |
| `make uninstall` | Fecha o app e remove de `/Applications` |
| `make clean` | Apaga os arquivos de build |

</details>

<a id="windows"></a>

### 🪟 Windows

> [!NOTE]
> **Requisitos:** Windows 10 ou 11, 64 bits · [Claude Code](https://claude.com/claude-code) instalado e com login feito

1. Baixe o `ClaudeBar.exe` na [versão mais recente](https://github.com/MichelleBudri/my-claude-bar/releases/latest) e coloque em qualquer pasta (por exemplo `%LOCALAPPDATA%\Programs\ClaudeBar`).
2. Abra. O ícone do ClaudeBar aparece na bandeja do sistema, perto do relógio: um anel em volta da estrelinha do Claude que vai se fechando conforme você usa a sessão de 5 horas, e fica amarelo acima de 50% e vermelho acima de 80%. Passe o mouse em cima para ver a porcentagem exata. Se não aparecer, clique na setinha <kbd>^</kbd> e arraste o ícone para a barra de tarefas.
3. Clique no ícone para ver o menu. Ative **Iniciar com o Windows** para ele abrir sozinho.

<p align="center"><img src="assets/windows-tray.png" width="620" alt="O ícone na bandeja com a barra de tarefas escura e clara: o ícone de carregando, depois o anel em 42% na cor padrão, 67% em amarelo e 93% em vermelho"></p>

O menu segue o idioma do Windows (português ou inglês). O executável não tem assinatura digital, então na primeira vez o Windows SmartScreen pode dizer que "protegeu o computador": clique em **Mais informações → Executar assim mesmo**. Ele é compilado a partir deste repositório pelo [workflow de build](.github/workflows/build.yml).

<details>
<summary><b>Compilar você mesma</b></summary>
<br>

Só precisa do [Zig](https://ziglang.org/download/) 0.17 (`winget install zig.zig`), que já traz o compilador de C++ e as bibliotecas do Windows.

```bat
windows\build.cmd
```

Ou `sh windows/build.sh` no Git Bash ou no WSL. O programa sai em `windows\dist\ClaudeBar.exe`.

| Comando | O que faz |
|---|---|
| `ClaudeBar.exe --test` | Roda os testes internos (JSON, datas, níveis) e fecha |
| `ClaudeBar.exe --icons <pasta>` | Salva ícones de exemplo em PNG e fecha |
| `ClaudeBar.exe --usage <arquivo.json>` | Mostra o uso de um arquivo em vez de consultar o servidor |

</details>

<a id="como-funciona"></a>

## ⚙️ Como funciona

```mermaid
sequenceDiagram
    autonumber
    participant Bar as ClaudeBar
    participant KC as Keychain do macOS
    participant API as api.anthropic.com
    loop a cada 2 minutos
        Bar->>KC: lê "Claude Code-credentials"
        KC-->>Bar: token OAuth
        Bar->>API: GET /api/oauth/usage
        API-->>Bar: five_hour · seven_day
        Bar->>Bar: atualiza porcentagem e cor
    end
```

1. **Lê o token:** no macOS, o ClaudeBar lê o token OAuth que o Claude Code guarda no Keychain, usando `/usr/bin/security`. No Windows, o Claude Code guarda o token em `%USERPROFILE%\.claude\.credentials.json`, e o ClaudeBar lê esse arquivo.
2. **Consulta o uso:** chama o mesmo serviço que o comando `/usage` do Claude Code usa.
3. **Mostra dois números:** da resposta, usa `five_hour` (sessão) e `seven_day` (semanal), cada um com `utilization` (0-100) e `resets_at`.

O ClaudeBar **nunca renova o token por conta própria**. A renovação troca o token, o que deslogaria o Claude Code. Quando o token expira, basta abrir o Claude Code, que ele renova sozinho. No Windows, o ClaudeBar confere a validade no arquivo antes e nem chega a enviar um token vencido.

> [!WARNING]
> O serviço de uso não é documentado oficialmente pela Anthropic e pode mudar sem aviso.

<a id="privacidade"></a>

## 🔒 Privacidade

- **Para onde vai o token:** só é enviado para `api.anthropic.com`.
- **O que o app guarda:** nenhum dado é armazenado, registrado em log ou enviado para outro lugar. No Windows, a única coisa gravada é a entrada opcional de **Iniciar com o Windows** no registro.
- **Acesso às credenciais:** só leitura; o ClaudeBar nunca altera as credenciais do Claude Code.

<a id="problemas"></a>

## 🩺 Solução de problemas

<details>
<summary><b>A barra mostra <code>…</code></b></summary>
<br>
A primeira consulta ainda está carregando. Aguarde alguns segundos ou use <kbd>⌘</kbd> <kbd>R</kbd>.
</details>

<details>
<summary><b><code>!</code> e "Faça login no Claude Code"</b></summary>
<br>
Não há credenciais do Claude Code no Keychain. Rode <code>claude</code> no terminal e faça login.
</details>

<details>
<summary><b><code>!</code> e "Token expirado"</b></summary>
<br>
O token OAuth venceu. Abra o Claude Code e mande qualquer mensagem para ele renovar o token. Depois use <kbd>⌘</kbd> <kbd>R</kbd>.
</details>

<details>
<summary><b><code>!</code> e "Erro HTTP 429" ou "5xx"</b></summary>
<br>
Excesso de requisições ou instabilidade temporária. O ClaudeBar tenta de novo sozinho a cada 2 minutos.
</details>

<details>
<summary><b>O ícone não aparece</b></summary>
<br>
O notch do MacBook pode estar escondendo o ícone. Feche outros apps da barra e confira se ele está rodando com <code>pgrep -lx ClaudeBar</code>.
</details>

<details>
<summary><b>O macOS pede a senha do Keychain</b></summary>
<br>
Escolha <b>Permitir sempre</b>. O ClaudeBar só lê o item.
</details>

<details>
<summary><b>Windows: o ícone não aparece</b></summary>
<br>
Ícones novos costumam ficar escondidos. Clique na setinha <kbd>^</kbd> perto do relógio e arraste o ClaudeBar para a barra de tarefas, ou ative em <b>Configurações → Personalização → Barra de tarefas → Outros ícones da bandeja do sistema</b>.
</details>

<details>
<summary><b>Windows: "Faça login no Claude Code", mas já fiz</b></summary>
<br>
O ClaudeBar lê <code>%USERPROFILE%\.claude\.credentials.json</code>, ou <code>%CLAUDE_CONFIG_DIR%\.credentials.json</code> se essa variável existir. Confira se o arquivo existe para o mesmo usuário do Windows que abre o ClaudeBar.
</details>

## 🗂️ Estrutura do projeto

```
Sources/ClaudeBar/
├── ClaudeBarApp.swift      # Ponto de entrada, MenuBarExtra
├── UsageModel.swift        # Estado do app e atualização periódica
├── UsageService.swift      # Token do Keychain + requisição HTTP
├── Usage.swift             # Modelos da resposta da API
├── UsageLevel.swift        # Limites 50% / 80%, cores, marcadores
├── MenuBarLabel.swift      # Ícone + porcentagem na barra
├── MenuContent.swift       # Itens do menu
└── ClaudeIcon.swift        # Desenho do ícone
Resources/Info.plist        # Metadados do app (sem ícone no Dock)
assets/                     # Imagens do README
scripts/generate-assets.py  # Gera de novo as imagens do README
Makefile                    # Compilar, rodar, instalar
windows/
├── src/
│   ├── main.cpp            # Ícone na bandeja, menu, atualização, iniciar com o Windows
│   ├── usage.cpp           # Arquivo de credenciais + requisição WinHTTP, horários de renovação
│   ├── json.cpp            # Leitor de JSON pequeno
│   ├── icon.cpp            # Desenho do ícone da bandeja (Direct2D)
│   └── app.h               # Tipos compartilhados
├── res/                    # Ícone do app, manifesto e informações de versão
├── tools/                  # make_icon.py, tray_preview.py
└── build.cmd · build.sh    # Compilar com o Zig
```

## 🛣️ Próximos passos

- [x] Uso da sessão na barra de menus
- [x] Níveis amarelo e vermelho
- [x] Abrir ao iniciar sessão
- [ ] Mostrar sessão e semanal juntas (`7% · 10%`)
- [ ] Notificações em 80% e 90%
- [ ] Uso por produto (Claude Code, Chat, Cowork)
- [x] Versão para Windows (bandeja do sistema)
- [ ] Menu em inglês no macOS (seguindo o idioma do sistema; já feito no Windows)
- [ ] Intervalo de atualização configurável

## 🤝 Como contribuir

Ideias e correções são bem-vindas: leia o [CONTRIBUTING.md](CONTRIBUTING.md) e veja no [CHANGELOG.md](CHANGELOG.md) o que mudou em cada versão.

## 📄 Licença

[MIT](LICENSE) © Michelle Budri Bognar · Versão para Windows por [Emilly Budri](https://github.com/emillybudri)

<br>

<div align="center">
<sub>O ClaudeBar é um projeto independente, sem afiliação, endosso ou patrocínio da Anthropic.<br>"Claude" é uma marca registrada da Anthropic, PBC.</sub>
</div>
