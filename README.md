<p align="center">
  <img src="icons/scalable/big-wm-fileviewer.svg" width="96" alt="Ícone do Big WM FileViewer">
</p>

<h1 align="center">Big WM FileViewer</h1>

<p align="center">
  <b>O File Viewer do NeXTSTEP, com prateleira, caminho de ícones e colunas, sobre o código do Thunar.</b><br>
  X11 (Window Maker) e Wayland (wlmaker). Parte do <a href="https://github.com/big-windowmaker">Big WindowMaker</a>.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/vers%C3%A3o-0.2.1-informational" alt="Versão 0.2.1">
  <img src="https://img.shields.io/badge/licen%C3%A7a-GPL--2.0--or--later-blue" alt="Licença GPL-2.0-or-later">
  <img src="https://img.shields.io/badge/sess%C3%B5es-X11%20%7C%20Wayland-555" alt="X11 e Wayland">
</p>

<p align="center">
  <img src="docs/capturas/janela-claro.png" width="862" alt="Big WM FileViewer: em cima a prateleira com cinco pastas favoritas, no meio o caminho de ícones Casa, Projetos, BigWM e Ícones, embaixo quatro colunas com o conteúdo de cada pasta do caminho">
</p>
<p align="center"><sub>Prateleira, caminho de ícones e colunas. Cada ícone do caminho fica sobre a sua coluna.</sub></p>

## 📑 Sumário

- [O que é](#-o-que-é)
- [Capturas](#-capturas)
- [Instalar](#-instalar)
- [Usar](#-usar)
- [Comparar com o original](#-comparar-com-o-original)
- [Compilar](#-compilar)
- [Documentação](#-documentação)
- [Contribuir](#-contribuir) · [Créditos](#-créditos) · [Licença](#-licença) · [In English](#-in-english)

## ✨ O que é

Um gerenciador de arquivos com a aparência e os gestos do File Viewer clássico e as operações do
[Thunar](https://docs.xfce.org/xfce/thunar/start): copiar, mover, lixeira, conflitos, progresso, desfazer, miniaturas,
terminal embutido, ações personalizadas e plugins são os dele.

| Área | O que faz |
|---|---|
| **Prateleira** | Guarda pastas, arquivos e programas. Arraste para pôr, mudar de lugar ou tirar. Um favorito de um volume desmontado fica apagado e volta quando o volume volta. |
| **Caminho de ícones** | Mostra da raiz até o item atual. Um clique volta a uma pasta acima. Aceita arquivos arrastados. |
| **Colunas** | Uma coluna por pasta. Escolher uma pasta mostra o conteúdo dela à direita. |
| **Ícones, lista e compacta** | As visões do Thunar com a mesma aparência. |
| **Inspetor** | Ctrl+I: a janela de propriedades acompanha a seleção. |
| **Abas e painel dividido** | Ctrl+T e F3, cada um com a sua pasta e o seu histórico. |
| **Terminal embutido** | F4: o terminal do Thunar, dentro da janela. Ele acompanha a pasta, e um `cd` nele muda a janela. |

Ele convive com o Thunar: outro nome, outra configuração, outro ícone. Instalar não muda o gerenciador padrão.

## 📸 Capturas

<p align="center">
  <img src="docs/capturas/janela-escuro.png" width="862" alt="A mesma janela no tema escuro">
  <br><sub>O estilo escuro segue o tema do Big WindowMaker.</sub>
</p>

<p align="center">
  <img src="docs/capturas/terminal.png" width="862" alt="A janela com o terminal embutido embaixo das colunas, na mesma pasta">
  <br><sub>O terminal embutido (F4), na mesma pasta da janela.</sub>
</p>

<p align="center">
  <img src="docs/capturas/comparacao-pasta.png" width="100%" alt="À esquerda o File Viewer do GWorkspace, à direita o Big WM FileViewer, na mesma pasta">
  <br><sub>À esquerda o File Viewer original do GWorkspace, à direita o Big WM FileViewer, com a mesma pasta, fonte e tamanho.</sub>
</p>

## 📥 Instalar

O pacote ainda não está no repositório `[big-wm]`. Gere-o a partir de um clone:

```sh
git clone https://github.com/big-windowmaker/big-wm-fileviewer.git
cd big-wm-fileviewer/packaging
FILEVIEWER_SOURCE="git+file://$PWD/..#commit=$(git rev-parse HEAD)" makepkg -si
```

Para desfazer: `sudo pacman -Rn big-wm-fileviewer`. Os detalhes estão em
[docs/08-instalacao-e-reversao.md](docs/08-instalacao-e-reversao.md).

## 🖱 Usar

- **Navegar**: clique nas colunas ou use as setas. ← vai para o pai, → entra na pasta. Digite as primeiras letras para
  achar um nome.
- **Guardar na prateleira**: arraste, ou Ctrl+Shift+D.
- **Mover e copiar**: arraste para outra coluna, para o caminho, para um favorito ou para o outro painel. Ctrl copia. Com o
  botão direito, um menu pergunta.
- **Terminal**: F4 abre e fecha, um por aba. O clique direito muda a fonte, as cores e a sincronia com a pasta.
- **Abrir uma pasta como raiz de outra janela**: Ctrl+Alt+O.
- **Super+E e links de pastas**: em **Editar → Preferências → Comportamento**, marque "Abrir as pastas deste ambiente com
  o Big WM FileViewer". Desmarcar devolve o que havia antes.

A lista de teclas está em [docs/04-design.md](docs/04-design.md#acessibilidade).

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

As dependências estão em [packaging/PKGBUILD](packaging/PKGBUILD).

## 📚 Documentação

| Documento | Assunto |
|---|---|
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

Abra uma [issue](https://github.com/big-windowmaker/big-wm-fileviewer/issues) com a sessão (X11 ou Wayland), a versão
(`big-wm-fileviewer --version`) e os passos. Para mudar o código, rode `lab/lab test` nas duas sessões antes do pull
request. Para ver tudo o que difere do Thunar:

```sh
git diff thunar-base-4.21.9-r21...HEAD
```

## 🙏 Créditos

- [Thunar](https://gitlab.xfce.org/xfce/thunar), de Benedikt Meurer e da equipe do Xfce, é a base deste programa. Autores
  em [AUTHORS](AUTHORS) e [THANKS](THANKS).
- [GWorkspace](https://github.com/gnustep/apps-gworkspace), de Enrico Sersale e da equipe do GNUstep, é a referência de
  comportamento e aparência. Nenhum código ou imagem dele entra no programa.
- O desenho original é o File Viewer do NeXTSTEP.

## 📄 Licença

GPL-2.0-or-later, com partes LGPL-2.0-or-later herdadas do Thunar. Veja [COPYING](COPYING) e [COPYING.LIB](COPYING.LIB).

## 🌐 In English

Big WM FileViewer brings the NeXTSTEP File Viewer (shelf, icon path and browser columns) to Window Maker and wlmaker, on
top of the Thunar code. File operations, thumbnails, the embedded terminal and plugins are Thunar's. It installs beside Thunar and changes no
default. `lab/lab build && lab/lab x11` opens the original GNUstep GWorkspace and this program side by side.
