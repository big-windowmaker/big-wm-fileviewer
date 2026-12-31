<p align="center">
  <img src="icons/scalable/big-wm-fileviewer.svg" width="96" alt="Ícone do Big FilesViewer">
</p>

<h1 align="center">Big FilesViewer</h1>

<p align="center">
  <b>O File Viewer do NeXTSTEP, com prateleira, caminho de ícones e colunas, sobre o código do Thunar.</b><br>
  X11 (Window Maker) e Wayland (wlmaker). Parte do <a href="https://github.com/big-windowmaker">Big WindowMaker</a>.
</p>

<p align="center">
  <a href="https://github.com/big-windowmaker/big-wm-fileviewer/actions/workflows/ci.yml"><img src="https://github.com/big-windowmaker/big-wm-fileviewer/actions/workflows/ci.yml/badge.svg?branch=main" alt="CI"></a>
  <a href="https://github.com/big-windowmaker/big-wm-fileviewer/releases/latest"><img src="https://img.shields.io/badge/vers%C3%A3o-0.5.0-informational" alt="Versão 0.5.0"></a>
  <img src="https://img.shields.io/badge/licen%C3%A7a-GPL--2.0--or--later-blue" alt="Licença GPL-2.0-or-later">
  <img src="https://img.shields.io/badge/sess%C3%B5es-X11%20%7C%20Wayland-555" alt="X11 e Wayland">
  <img src="https://img.shields.io/badge/GTK-3-4a86cf" alt="GTK 3">
</p>

<p align="center">
  <a href="https://big-windowmaker.github.io/big-wm-fileviewer/help/"><b>📖 Manual e tutorial</b></a>
</p>

<p align="center">
  <img src="docs/capturas/navegacao.gif" width="860" alt="Animação: uma pasta é escolhida em cada coluna, o caminho de ícones e a pré-visualização acompanham, a pasta Temas é arrastada para a prateleira e as fotos da pasta Viagem aparecem lado a lado">
</p>
<p align="center"><sub>Escolher uma pasta abre a próxima coluna. Arrastar guarda na prateleira. O arquivo escolhido aparece ao lado, com os dados dele.</sub></p>

## 📑 Sumário

- [O que é](#-o-que-é) · [Dados gerais](#-dados-gerais) · [Capturas](#-capturas)
- [Instalar](#-instalar) · [Dependências](#-dependências) · [Usar](#-usar) · [Teclado](#-teclado)
- [Ajuda e problemas](#-ajuda-e-problemas)
- [Comparar com o original](#-comparar-com-o-original) · [Compilar](#-compilar) · [Documentação](#-documentação)
- [Contribuir](#-contribuir) · [Créditos](#-créditos) · [Licença](#-licença) · [In English](#-in-english)

## ✨ O que é

Um gerenciador de arquivos com a aparência e os gestos do File Viewer clássico e as operações do
[Thunar](https://docs.xfce.org/xfce/thunar/start): copiar, mover, lixeira, conflitos, progresso, desfazer, miniaturas,
terminal embutido, ações personalizadas e plugins são os dele.

| | Área | O que faz |
|---|---|---|
| 🗄️ | **Prateleira** | Guarda pastas, arquivos e programas. Arraste para pôr, mudar de lugar ou tirar. Um favorito de um volume desmontado fica apagado e volta quando o volume volta. |
| 🧭 | **Caminho de ícones** | Mostra da raiz até o item atual. Um clique volta a uma pasta acima. Aceita arquivos arrastados. |
| 🏛️ | **Colunas** | Uma coluna por pasta. Escolher uma pasta mostra o conteúdo dela à direita. A última ocupa o espaço que sobra: os arquivos ficam lado a lado e a rolagem é horizontal. |
| 👁️ | **Pré-visualização** | O arquivo escolhido aparece à direita: a imagem, a página do PDF, o começo do texto ou do script, ou o ícone do tipo. Embaixo, as propriedades e as permissões, que podem ser mudadas ali mesmo. |
| 🌳 | **Árvore e barra de status** | A árvore de pastas à esquerda e a contagem com o espaço livre embaixo, ligadas na primeira abertura. F9 esconde a árvore, e o menu Ver, a barra. |
| 🖼️ | **Ícones, lista e compacta** | As visões do Thunar com a mesma aparência. |
| 🔍 | **Inspetor** | Ctrl+I: a janela de propriedades acompanha a seleção. |
| 🗂️ | **Abas e painel dividido** | Ctrl+T e F3, cada um com a sua pasta e o seu histórico. |
| 🔌 | **Pendrives e discos** | Um clique monta e outro ejeta. Com o `thunar-volman`, podem montar sozinhos ao conectar. |
| 💻 | **Terminal embutido** | F4: o terminal do Thunar, na largura toda da janela. Ele acompanha a pasta, e um `cd` nele muda a janela. |
| 📍 | **Localização à vista** | O endereço da pasta fica em texto no alto da janela: Ctrl+L para digitar, Esc para voltar. |
| 🖱️ | **Menu do botão direito** | Copiar a localização ou o caminho inteiro, duplicar aqui, pôr na prateleira, abrir em visão dividida. |
| 🌐 | **Pastas de rede** | SFTP, SMB e NFS pelo GVfs. Um favorito remoto conecta antes de abrir. |
| 🌗 | **Claro e escuro** | Os cinzas do NeXTSTEP, ou a mesma janela em tons escuros, conforme o tema do sistema. |

🏠 **É o gerenciador de arquivos do Big WindowMaker**, no lugar do Thunar: abre as pastas do Clip, do Super+E e do "Mostrar
na pasta" dos outros programas. Os plugins do Thunar continuam valendo, e as suas ações e atalhos vêm junto.

## 📊 Dados gerais

| | |
|---|---|
| **Pacote e comando** | `big-wm-fileviewer` |
| **Versão** | 0.5.0, de 31 de dezembro de 2026 ([Releases](https://github.com/big-windowmaker/big-wm-fileviewer/releases)) |
| **Sistema** | Big WindowMaker, BigLinux e Manjaro, `x86_64`, com o repositório `[big-wm]` |
| **Sessões** | Window Maker (X11) e wlmaker (Wayland nativo) |
| **Feito em** | C e GTK 3, sobre o Thunar 4.21.9 |
| **Idioma** | português do Brasil completo; os outros idiomas usam as traduções do Thunar |
| **Paridade com o original** | 60 interações comparadas: 39 iguais, 13 diferentes de propósito, 7 extras, 1 lacuna ([matriz](docs/02-paridade.md)) |
| **Testes** | 85 testes gráficos no Window Maker, 80 deles também no wlmaker, repetidos a cada mudança ([como](docs/06-testes.md)) |
| **Memória** | cerca de 36 MiB em uma pasta pequena, 3 MiB a mais que o Thunar |
| **Pasta de 100 mil arquivos** | 5,9 s nas colunas, contra 13,7 s na lista do Thunar ([medições](docs/07-desempenho.md)) |

> [!NOTE]
> O programa foi testado em laboratório e em máquina virtual. Falta o uso em computadores de verdade, com placa de vídeo
> e dois monitores.

## 📸 Capturas

As capturas têm a árvore e a barra de status escondidas.

<p align="center">
  <img src="docs/capturas/janela-claro.png" width="100%" alt="Big FilesViewer: em cima a prateleira com sete favoritos, no meio o caminho de ícones até a foto praia 2.jpg, embaixo as colunas, com as 45 fotos lado a lado na última, e à direita a pré-visualização da foto com as propriedades">
  <br><sub>☀️ Prateleira, caminho de ícones, colunas e pré-visualização. A última coluna segue para o lado.</sub>
</p>

<p align="center">
  <img src="docs/capturas/janela-escuro.png" width="100%" alt="A mesma janela no tema escuro">
  <br><sub>🌙 O estilo escuro segue o tema do Big WindowMaker.</sub>
</p>

<p align="center">
  <img src="docs/capturas/permissoes.png" width="100%" alt="A pré-visualização do script backup.sh rolada até as permissões: leitura, escrita e execução do proprietário, do grupo e dos outros, o número 755 e o grupo">
  <br><sub>🔐 As propriedades e as permissões de um script. As marcas e o número mudam o arquivo na hora.</sub>
</p>

<p align="center">
  <img src="docs/capturas/terminal.png" width="100%" alt="A janela com o terminal embutido embaixo das colunas e da pré-visualização, na mesma pasta, com a saída de ls -l">
  <br><sub>💻 O terminal embutido (F4), na mesma pasta da janela.</sub>
</p>

<p align="center">
  <img src="docs/capturas/painel-dividido.png" width="100%" alt="Janela dividida em dois painéis: à esquerda as abas Temas e Recibos, à direita a pasta Viagem">
  <br><sub>🗂️ Abas e painel dividido (Ctrl+T e F3), cada um com o seu caminho.</sub>
</p>

| 🖼️ Ícones, com miniaturas | 📋 Lista |
|---|---|
| <img src="docs/capturas/icones.png" alt="A pasta Viagem na visão de ícones, com as miniaturas das fotos"> | <img src="docs/capturas/lista.png" alt="A pasta Documentos na visão de lista, com tamanho, tipo e data"> |

| ⚙️ Preferências | ℹ️ Sobre |
|---|---|
| <img src="docs/capturas/preferencias.png" width="430" alt="A aba Comportamento das preferências, com o clique único ou duplo, as abas e os links"> | <img src="docs/capturas/sobre.png" width="320" alt="A janela Sobre o Big FilesViewer, com os créditos"> |

<p align="center">
  <img src="docs/capturas/sessao-x11.png" width="100%" alt="Área de trabalho do Window Maker com o Big FilesViewer na pasta Viagem, com a foto pôr do sol 4.jpg selecionada e a pré-visualização dela à direita">
  <br><sub>🖥️ No Window Maker (X11).</sub>
</p>

<p align="center">
  <img src="docs/capturas/sessao-wayland.png" width="80%" alt="O Big FilesViewer em uma sessão do wlmaker">
  <br><sub>🖥️ No wlmaker (Wayland nativo).</sub>
</p>

<p align="center">
  <img src="docs/capturas/comparacao-pasta.png" width="100%" alt="À esquerda o File Viewer do GWorkspace, à direita o Big FilesViewer, na mesma pasta">
  <br><sub>🔬 À esquerda o File Viewer original do GWorkspace, à direita o Big FilesViewer, com a mesma pasta e fonte. A pré-visualização é nova: no original ela fica em outra janela.</sub>
</p>

## 📥 Instalar

### 1. Ative o repositório `[big-wm]`

No **Big WindowMaker** ele já vem ativado: vá para o passo 2.

O programa, a `libthunarx` e a `libxfce4ui` 4.21.8 ou mais nova vêm do repositório assinado `[big-wm]`. O passo a passo completo está no [README do repositório](https://github.com/big-windowmaker/repo#ativar):

```sh
curl -fsSLO https://raw.githubusercontent.com/big-windowmaker/repo/main/keys/big-wm.asc
gpg --show-keys big-wm.asc      # 2F36 D64F 633B BA80 052F  4893 4AF5 FC29 61C2 E4AF
sudo pacman-key --add big-wm.asc
sudo pacman-key --lsign-key 2F36D64F633BBA80052F48934AF5FC2961C2E4AF
```

Em `/etc/pacman.conf`, **antes** do primeiro repositório (`[core]`, ou `[biglinux-priority]` no BigLinux):

```ini
[big-wm]
SigLevel = Required
Server = https://github.com/big-windowmaker/repo/releases/download/$arch
```

### 2. Instale o pacote

```sh
sudo pacman -Syu big-wm-fileviewer
```

> [!IMPORTANT]
> Ele **substitui o Thunar**: o `pacman` pergunta antes de tirar o pacote antigo. O programa carrega os mesmos plugins, e a
> biblioteca deles vem no pacote `libthunarx`, que não pode ficar ao lado do `thunar`. No Big WindowMaker que ainda tem o
> Thunar, a atualização do sistema faz a troca.

O mesmo pacote fica também nos [Releases](https://github.com/big-windowmaker/big-wm-fileviewer/releases/latest), com o
`SHA256SUMS`.

### Ou gere o pacote do código

```sh
git clone https://github.com/big-windowmaker/big-wm-fileviewer.git
cd big-wm-fileviewer/packaging
makepkg -si
```

O `makepkg` compila a versão publicada. Para compilar o que está no clone, apague antes a cópia que o comando acima deixou:

```sh
rm -rf big-wm-fileviewer src
FILEVIEWER_SOURCE="git+file://$PWD/..#commit=$(git rev-parse HEAD)" makepkg -fsi
```

### Remover

```sh
sudo pacman -Rn big-wm-fileviewer
```

Os seus arquivos e a lixeira não são tocados. Como voltar ao Thunar e os outros detalhes estão em
[docs/08-instalacao-e-reversao.md](docs/08-instalacao-e-reversao.md).

## 📦 Dependências

O `pacman` instala as obrigatórias sozinho. A lista que vale é a do [packaging/PKGBUILD](packaging/PKGBUILD).

| Obrigatória | Para quê |
|---|---|
| `gtk3`, `glib2`, `cairo`, `pango`, `gdk-pixbuf2`, `at-spi2-core` | janela, arquivos, desenho e acessibilidade |
| `libthunarx` 4.21.8 ou mais nova | a biblioteca dos plugins `thunar-*-plugin`, sem o programa Thunar |
| `libxfce4ui` 4.21.8 ou mais nova, `libxfce4util`, `xfconf` | menus, atalhos e preferências |
| `vte3` | o terminal embutido |
| `libnotify`, `libcanberra` | avisos ao ejetar volumes e sons |
| `libgudev` | perceber pendrives, discos e câmeras |
| `glibc`, `libgcc`, `hicolor-icon-theme` | base e ícones |

| Opcional | O que acrescenta |
|---|---|
| `gvfs` | lixeira, volumes e pastas remotas |
| `gvfs-smb`, `gvfs-nfs`, `gvfs-mtp` | pastas do Windows e do Samba, NFS, e arquivos do celular |
| `thunar-volman` | montar pendrives e discos assim que são conectados, depois de ligar isso nas preferências |
| `openssh` | pastas SFTP e o terminal nelas |
| `tumbler`, `poppler-glib`, `ffmpegthumbnailer` | miniaturas e pré-visualização de imagens, de PDF e de vídeos |
| `imagemagick` | miniaturas de Photoshop, GIMP, EPS, HDR, câmeras e outros formatos, pelo `tumbler` |
| `thunar-archive-plugin`, `file-roller` | criar e extrair arquivos compactados |
| `catfish` | procurar dentro dos arquivos |

Para compilar: `base-devel`, `git`, `meson`, `glib2-devel`, `libx11` e `desktop-file-utils`.

## 🖱 Usar

Abra pelo menu **Aplicativos**, ou pelo terminal:

```sh
big-wm-fileviewer ~/Documentos
```

- 🧭 **Navegar**: clique nas colunas ou use as setas. ← vai para o pai, → entra na pasta. Digite as primeiras letras para
  achar um nome.
- 👁️ **Ver um arquivo**: clique nele. A pré-visualização aparece à direita, sem abrir o arquivo. F7 a esconde e
  mostra, e a divisória muda a largura.
- 🔐 **Mudar as permissões**: na pré-visualização, marque R (ler), W (escrever) ou X (executar), ou digite o número, por
  exemplo `755`, e Enter.
- 🗄️ **Guardar na prateleira**: arraste, ou Ctrl+Shift+D. Para tirar, arraste para fora ou use Delete no favorito.
- 📋 **Mover e copiar**: arraste para outra coluna, para o caminho, para um favorito ou para o outro painel. Ctrl copia.
  Com o botão direito, um menu pergunta.
- ↩️ **Desfazer**: Ctrl+Z desfaz a última operação de arquivos, Ctrl+Shift+Z refaz.
- 💻 **Terminal**: F4 abre e fecha, um por aba. O clique direito muda a fonte, as cores e a sincronia com a pasta.
- 🌐 **Pasta de rede**: Ctrl+L e o endereço, por exemplo `sftp://usuario@servidor/pasta` ou `smb://servidor/pasta`.
- 🪟 **Abrir uma pasta como raiz de outra janela**: Ctrl+Alt+O.

### 🏠 Quem abre as pastas

No Big WindowMaker, é ele. Para usar outro programa, clique com o botão direito em uma pasta e escolha
**Abrir com → Definir aplicativo padrão…**.

## ⌨ Teclado

| Tecla | Ação | Tecla | Ação |
|---|---|---|---|
| ↑ ↓ ← → | andam nas colunas | Ctrl+T, Ctrl+W | aba nova, fechar a aba |
| letras | acham um nome | Ctrl+N | janela nova |
| Tab | troca de área | F3 | painel dividido |
| Enter | abre | F4 | terminal |
| F2 | renomeia | Ctrl+I | inspetor |
| Delete | lixeira | Ctrl+F | procura arquivos |
| Alt+←, Alt+→ | histórico | Ctrl+L | digita o caminho |
| Alt+↑ | pasta acima (no Window Maker, ←) | Ctrl+H | mostra os ocultos |
| Alt+Home | pasta pessoal | Ctrl+Shift+D | põe na prateleira |
| F7 | pré-visualização | Ctrl+1 a Ctrl+4 | ícones, lista, compacta, colunas |
| F5 | recarrega | F9 | árvore de pastas |

Os atalhos mudam em **Editar → Preferências → Atalhos**.

## 🆘 Ajuda e problemas

📖 O [**manual completo**](https://big-windowmaker.github.io/big-wm-fileviewer/help/) explica cada parte do programa, com
imagens e busca. No programa, ele abre com F1 ou em **Ajuda → Conteúdo**.

| O que acontece | O que fazer |
|---|---|
| O `pacman` não encontra `libthunarx>=4.21.8` ou `libxfce4ui>=4.21.8` | ative o [`[big-wm]`](#1-ative-o-repositório-big-wm) antes do `[core]` e rode `sudo pacman -Syu` |
| Não há miniaturas, ou o PDF mostra só o ícone | instale o `tumbler`, para PDF o `poppler-glib`, para vídeos o `ffmpegthumbnailer` e, para Photoshop, GIMP e câmeras, o `imagemagick` |
| Pastas de rede não abrem | instale o `gvfs` e o complemento do tipo de pasta: `gvfs-smb` ou `gvfs-nfs`; para SFTP, o `openssh` |
| Um favorito está apagado | o volume está desmontado, ou a pasta mudou de lugar; o clique pergunta se ele fica |
| No Wayland, arrastar um favorito para fora não o tira | use Delete ou o menu do botão direito: o Wayland não informa onde ele foi solto |
| As pastas abrem em outro programa | botão direito em uma pasta, **Abrir com → Definir aplicativo padrão…** |

Não resolveu? Abra uma [issue](https://github.com/big-windowmaker/big-wm-fileviewer/issues) com a sessão (X11 ou Wayland),
os passos e a saída destes comandos:

```sh
big-wm-fileviewer --version
pacman -Q libthunarx libxfce4ui gtk3
```

## 🔬 Comparar com o original

O laboratório compila o GWorkspace e este programa em um contêiner e abre os dois sobre as mesmas pastas de exemplo. Só
precisa do Docker. Não tem rede nem acesso aos seus arquivos.

```sh
lab/lab build       # na primeira vez, baixa e compila tudo
lab/lab x11         # os dois lado a lado, no Window Maker
lab/lab wayland     # os dois lado a lado, no wlmaker
lab/lab test        # os testes gráficos; SESSION=wayland para o wlmaker
```

O ramo `reference/gworkspace` guarda o original sem mudanças. Todas as diferenças estão na
[matriz de paridade](docs/02-paridade.md).

## 🔧 Compilar

```sh
meson setup build --prefix=/usr
meson compile -C build
meson test -C build
```

O que instalar antes está em [Dependências](#-dependências).

## 📚 Documentação

| Documento | Assunto |
|---|---|
| [Manual e tutorial](https://big-windowmaker.github.io/big-wm-fileviewer/help/) | Cada parte do programa, para quem usa; a página está em [docs/help](docs/help) |
| [00-progresso](docs/00-progresso.md) | O que está pronto e o que falta |
| [01-origens](docs/01-origens.md) | Revisões, licenças e como atualizar as bases |
| [02-paridade](docs/02-paridade.md) | Cada interação comparada com o original |
| [03-arquitetura](docs/03-arquitetura.md) | Componentes e decisões |
| [04-design](docs/04-design.md) | Medidas, temas e teclado |
| [05-integracao](docs/05-integracao.md) | Window Maker, wlmaker, docks e padrões |
| [06-testes](docs/06-testes.md) | O que foi testado e como repetir |
| [07-desempenho](docs/07-desempenho.md) | Medições contra o Thunar |
| [08-instalacao-e-reversao](docs/08-instalacao-e-reversao.md) | Instalar, atualizar e desfazer |

## 🤝 Contribuir

Encontrou um defeito? Veja [o que mandar na issue](#-ajuda-e-problemas). Para mudar o código, rode `lab/lab test` nas duas
sessões antes do pull request. Para ver tudo o que difere do Thunar:

```sh
git diff thunar-base-4.21.9-r21...HEAD
```

## 🙏 Créditos

### 👤 Melhorias de 2026

**Rafael Ruscher** <<rruscher@gmail.com>> é o autor e mantenedor do Big FilesViewer: a prateleira, o caminho de
ícones, as colunas, a pré-visualização, os estilos claro e escuro, a integração com o Window Maker e o wlmaker, o
pacote, o laboratório, os testes e a documentação.

### 🏗️ Sobre o trabalho de

- [Thunar](https://gitlab.xfce.org/xfce/thunar), de Benedikt Meurer e da equipe do Xfce, é a base deste programa. Autores
  em [AUTHORS](AUTHORS) e [THANKS](THANKS).
- [GWorkspace](https://github.com/gnustep/apps-gworkspace), de Enrico Sersale e da equipe do GNUstep, é a referência de
  comportamento e aparência. Nenhum código ou imagem dele entra no programa.
- O desenho original é o File Viewer do NeXTSTEP.

## 📄 Licença

GPL-2.0-or-later, com partes LGPL-2.0-or-later herdadas do Thunar. Veja [COPYING](COPYING) e [COPYING.LIB](COPYING.LIB).

## 🌐 In English

**Big FilesViewer** brings the NeXTSTEP File Viewer (shelf, icon path and browser columns), with a preview pane, to
Window Maker (X11) and wlmaker (Wayland), on top of the Thunar code. File operations, thumbnails, the embedded terminal
and plugins are Thunar's. It is the file manager of Big WindowMaker and replaces
Thunar.

- **Install:** enable the signed [`[big-wm]` repository](https://github.com/big-windowmaker/repo#ativar) (already there on
  Big WindowMaker) and run `sudo pacman -Syu big-wm-fileviewer`.
- **Build:** `meson setup build --prefix=/usr && meson compile -C build && meson test -C build`; package with
  `packaging/PKGBUILD`.
- **Use:** click through the columns or use the arrows; the selected file is shown on the right with its properties and
  permissions (F7 hides it); drag to the shelf to keep a favorite; F4 opens the terminal and F3
  splits the window.
- **Compare:** `lab/lab build && lab/lab x11` opens the original GNUstep GWorkspace and this program side by side.
- **Manual:** <https://big-windowmaker.github.io/big-wm-fileviewer/help/> (Brazilian Portuguese), also under F1.

2026 improvements and maintenance: Rafael Ruscher <<rruscher@gmail.com>>. License: GPL-2.0-or-later.
