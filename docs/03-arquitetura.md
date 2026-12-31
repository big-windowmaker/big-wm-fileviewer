# Arquitetura

O Big FilesViewer é o Thunar com uma visão nova, uma prateleira, um caminho de ícones e uma pré-visualização. Copiar,
mover, lixeira, conflitos, progresso, abas, terminal, painéis, miniaturas e plugins são os do Thunar. Sobre a base há cerca
de 7.100 linhas de C em arquivos novos e mudanças em 32 arquivos C herdados.

## Componentes novos (`thunar/`)

| Arquivo | Papel |
|---|---|
| `thunar-columns-view` | A visão em colunas. É uma `ThunarStandardView`, como a de ícones e a de lista: menus, atalhos e operações chegam a ela pelo mesmo caminho. |
| `thunar-column-strip` | A faixa horizontal: largura das colunas, divisores, rolagem até a coluna ativa. A última coluna fica com a largura que sobra. |
| `thunar-column-pane` | Uma coluna: uma pasta, seu modelo e sua seleção. Mostra um arquivo por linha ou, na última, a lista compacta. |
| `thunar-icon-list` | A `XfceIconView` das listas compactas e de ícones, com os arquivos na árvore de acessibilidade, que a biblioteca deixa vazia. |
| `thunar-preview-pane` | A figura do arquivo selecionado, as propriedades e as permissões. Um painel por janela. |
| `thunar-icon-path` | O caminho de ícones, um por aba. Fica dono da barra horizontal que divide com as colunas. |
| `thunar-shelf`, `thunar-shelf-model` | A prateleira e os favoritos salvos. Uma prateleira por janela, um modelo por processo. |
| `thunar-appearance` | Carrega o estilo claro ou escuro, conforme o tema GTK em uso. |

## Estado

Cada aba tem a sua `ThunarStandardView`, com pasta atual, seleção, histórico, rolagem e raiz (`root`). O painel dividido
tem as suas próprias abas. Caminho, inspetor, menus e atalhos leem a seleção da visão ativa: há uma fonte só.

Escolher a pasta X em uma coluna faz da X a pasta atual, enquanto a seleção informada às operações continua sendo a
própria X, na coluna do pai. Assim "Duplicar" cria uma irmã de X, e "Nova pasta" cria dentro dela, como no original.

## Colunas e carga

- Escolher uma subpasta troca só as colunas à direita que deixaram de valer. As anteriores mantêm seleção e rolagem.
- Cada coluna é ligada a um `ThunarFolder`. Descartar a coluna desliga os sinais dela: uma resposta atrasada não tem
  onde aparecer. Só as pastas das colunas abertas são monitoradas.
- A lista usa `GtkTreeView`, não a `XfceTreeView` das outras visões, que atrasa a seleção em um temporizador e a
  desencontrava da coluna seguinte.
- A última coluna troca a `GtkTreeView` por uma lista compacta, que segue para o lado. A troca destrói a visão, então
  espera os tratadores dela voltarem, o botão do mouse subir e o arrasto acabar.
- Uma coluna que fecha larga a pasta na hora e é destruída depois. Se ela é a origem de um arrasto, espera o arrasto
  acabar.
- Quando uma pasta abre durante um arrasto, as colunas e o caminho não rolam sozinhos: o que está sob o ponteiro
  continua sendo o destino. Encostar o ponteiro na borda da janela rola as colunas.
- Soltar arquivos em uma pasta já aberta na coluna seguinte mantém essa coluna aberta.
- Ordem e zoom valem para todas as colunas. Com "configurações por pasta", a ordem vale só para a pasta em foco.
- A seta para a direita digitada antes de a coluna seguinte carregar fica guardada até a carga terminar.

## Pré-visualização

- A figura vem, nesta ordem: da miniatura do `tumbler`, da própria imagem, do começo do texto (4 KiB) ou do ícone do tipo.
  Assim todo arquivo mostra algo, também sem o `tumbler`. Um SVG é sempre desenhado no tamanho da figura: a miniatura de
  um ícone de 16 pixels pareceria o ícone do tipo.
- Os formatos que o `gdk-pixbuf` não lê (Photoshop, GIMP, EPS, HDR, câmeras e outros) ganham miniatura por
  `big-wm-fileviewer-image-thumbnailer`, que o `tumbler` chama. Ele roda o ImageMagick dentro do `bubblewrap`, sem rede e
  sem a pasta pessoal, por no máximo 30 segundos: o arquivo pode vir de qualquer lugar.
- Ler o arquivo é assíncrono e é cancelado na troca de seleção: um disco lento não prende a janela, e uma resposta
  atrasada não troca a figura. A miniatura só é pedida depois de 80 ms, para as setas passarem por muitos arquivos.
- Mudar uma permissão usa a mesma tarefa da janela de propriedades. No fim o painel relê o arquivo: depois de um erro ele
  mostra o que o arquivo tem.
- De um arquivo remoto só vem a miniatura, e as pastas remotas não são contadas: cada seleção custaria uma ida à rede.
- Sem nada selecionado, o painel mostra a pasta atual.

## No lugar do Thunar

O programa tem identidade própria, para o Window Maker, o wlmaker e os docks não o confundirem com o Thunar, e assume os
papéis dele no sistema.

| Recurso | Thunar | Big FilesViewer |
|---|---|---|
| Comando e arquivo `.desktop` | `thunar` | `big-wm-fileviewer`; o pacote põe `/usr/bin/thunar` como atalho para ele |
| Nome no D-Bus | `org.xfce.Thunar`, `org.xfce.FileManager`, `org.freedesktop.FileManager1` | `io.github.big_windowmaker.FileViewer`, `org.freedesktop.FileManager1` |
| `WM_CLASS` e `app_id` | `Thunar` | `big-wm-fileviewer` |
| Canal do xfconf | `thunar` | `big-wm-fileviewer` |
| Configuração | `~/.config/Thunar` | `~/.config/big-wm-fileviewer`; `uca.xml` e `accels.scm` são copiados do Thunar enquanto não existirem aqui |
| Ordem, visão e zoom guardados por pasta | chaves `metadata::thunar-*` | chaves `metadata::big-wm-fileviewer-*` |
| Ícone e destaque escolhidos para um arquivo | `metadata::thunar-custom-icon-name`, `metadata::thunar-highlight-*` | os mesmos, para o que a pessoa já tinha escolhido continuar valendo |
| Traduções | `thunar.mo` | `big-wm-fileviewer.mo` |
| Biblioteca de plugins | `libthunarx-3` | a mesma, do pacote `libthunarx` |

O repositório não leva cópia da `thunarx` nem dos plugins. O pacote `libthunarx`, do repositório
[packages](https://github.com/big-windowmaker/packages), tem a biblioteca e as extensões do Thunar sem o programa. Ele
`provides` `thunar`, porque é esse nome que os pacotes `thunar-*-plugin` da distribuição pedem, e por isso não pode ficar
ao lado do Thunar de verdade. O `replaces` do FileViewer faz a troca em uma atualização do sistema.

## Decisões que diferem do Thunar

- A barra de localização vem à vista em estilo de texto, mas as teclas começam nos arquivos: Ctrl+L leva a ela e Esc
  volta. O estilo muda, ou a barra some, no menu Ver.
- O terminal fica embaixo das colunas e da pré-visualização, na largura toda da janela, e a barra de status embaixo dele.
  Com a janela dividida, aparece o do painel em uso.
- O painel lateral vem ligado com a árvore, e não com os atalhos, que a prateleira já oferece.
- O espaço livre e a contagem de itens aparecem na divisória sob a prateleira, como no original, e também na barra de
  status, que vem ligada.
- Visões, botões de pasta e prateleira respondem ao arrasto assim que sabem o que é arrastado. No Thunar a resposta só
  sai no movimento seguinte do ponteiro, e um arrasto rápido é recusado. É uma correção que serve também ao Thunar.
- Digitar letras em uma coluna seleciona o nome sem abrir a caixa de busca do `GtkTreeView`, que engolia a tecla
  seguinte: F2 logo depois das letras não renomeava.
- Uma pasta abre sob o ponteiro parado durante um arrasto também no wlmaker, que repete o movimento a cada quadro. No
  código herdado cada repetição recomeçava a contagem.
- O aviso de que uma pasta aberta foi removida só vale depois de conferir o disco: logo após um renomear, o inotify
  entrega ao nome novo o aviso do nome antigo.
- Os plugins ficam carregados. A `libthunarx` os descarrega e recarrega a cada menu montado, o que com a seleção
  acontecia a cada tecla e fazia a memória crescer.
- As animações do GTK ficam desligadas no programa.
- Um favorito é procurado no disco antes de no cache de arquivos, que guarda o objeto de uma pasta já visitada mesmo
  depois de o volume dela sair.
- Mais de oito arquivos de uma vez só abrem depois de uma pergunta, como no original.
