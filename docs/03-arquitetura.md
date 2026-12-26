# Arquitetura

O Big WM FileViewer é o Thunar com uma visão nova, uma prateleira e um caminho de ícones. Copiar, mover, lixeira,
conflitos, progresso, abas, terminal, painéis, miniaturas e plugins são os do Thunar. Sobre a base há cerca de 4.800
linhas de C em arquivos novos e mudanças em 29 arquivos C herdados.

## Componentes novos (`thunar/`)

| Arquivo | Papel |
|---|---|
| `thunar-columns-view` | A visão em colunas. É uma `ThunarStandardView`, como a de ícones e a de lista: menus, atalhos e operações chegam a ela pelo mesmo caminho. |
| `thunar-column-strip` | A faixa horizontal: largura das colunas, divisores, rolagem até a coluna ativa. |
| `thunar-column-pane` | Uma coluna: uma pasta, seu modelo e sua seleção. |
| `thunar-icon-path` | O caminho de ícones, um por aba. Fica dono da barra horizontal que divide com as colunas. |
| `thunar-shelf`, `thunar-shelf-model` | A prateleira e os favoritos salvos. Uma prateleira por janela, um modelo por processo. |
| `thunar-appearance` | Carrega o estilo claro ou escuro, conforme o tema GTK em uso. |
| `thunar-default-handler` | Escolhe e desfaz o uso do programa para abrir pastas na sessão atual. |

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
- Uma coluna que fecha larga a pasta na hora e é destruída depois. Se ela é a origem de um arrasto, espera o arrasto
  acabar.
- Quando uma pasta abre durante um arrasto, as colunas e o caminho não rolam sozinhos: o que está sob o ponteiro
  continua sendo o destino. Encostar o ponteiro na borda da janela rola as colunas.
- Soltar arquivos em uma pasta já aberta na coluna seguinte mantém essa coluna aberta.
- Ordem e zoom valem para todas as colunas. Com "configurações por pasta", a ordem vale só para a pasta em foco.
- A seta para a direita digitada antes de a coluna seguinte carregar fica guardada até a carga terminar.

## Convivência com o Thunar

| Recurso | Thunar | Big WM FileViewer |
|---|---|---|
| Comando e arquivo `.desktop` | `thunar` | `big-wm-fileviewer` |
| Nome no D-Bus | `org.xfce.Thunar`, `org.xfce.FileManager`, `org.freedesktop.FileManager1` | `io.github.big_windowmaker.FileViewer` |
| `WM_CLASS` e `app_id` | `Thunar` | `big-wm-fileviewer` |
| Canal do xfconf | `thunar` | `big-wm-fileviewer` |
| Configuração | `~/.config/Thunar` | `~/.config/big-wm-fileviewer` |
| Ordem, visão e zoom guardados por pasta | chaves `metadata::thunar-*` | chaves `metadata::big-wm-fileviewer-*` |
| Ícone e destaque escolhidos para um arquivo | `metadata::thunar-custom-icon-name`, `metadata::thunar-highlight-*` | os mesmos, de propósito: valem nos dois |
| Traduções | `thunar.mo` | `big-wm-fileviewer.mo` |
| Biblioteca de plugins | `libthunarx-3` | a mesma, do Thunar instalado |

O repositório não leva cópia da `thunarx` nem dos plugins. O pacote depende de `thunar>=4.21.8`, que os fornece.

## Decisões que diferem do Thunar

- Painel lateral e barra de localização vêm ocultos: a prateleira e o caminho fazem esses papéis. Ambos continuam no menu
  Exibir.
- O espaço livre e a contagem de itens ficam na divisória sob a prateleira, em vez de uma barra de estado.
- Visões, botões de pasta e prateleira respondem ao arrasto assim que sabem o que é arrastado. No Thunar a resposta só
  sai no movimento seguinte do ponteiro, e um arrasto rápido é recusado. É uma correção que serve também ao Thunar.
- Digitar letras em uma coluna seleciona o nome sem abrir a caixa de busca do `GtkTreeView`, que engolia a tecla
  seguinte: F2 logo depois das letras não renomeava.
- Uma pasta abre sob o ponteiro parado durante um arrasto também no wlmaker, que repete o movimento a cada quadro. No
  código herdado cada repetição recomeçava a contagem.
- O aviso de que uma pasta aberta foi removida só vale depois de conferir o disco: logo após um renomear, o inotify
  entrega ao nome novo o aviso do nome antigo.
- Gerenciar mídias removíveis (`thunar-volman`) fica com o Thunar; a opção não existe aqui.
- Os plugins ficam carregados. A `libthunarx` os descarrega e recarrega a cada menu montado, o que com a seleção
  acontecia a cada tecla e fazia a memória crescer.
- As animações do GTK ficam desligadas no programa.
- Um favorito é procurado no disco antes de no cache de arquivos, que guarda o objeto de uma pasta já visitada mesmo
  depois de o volume dela sair.
- Mais de oito arquivos de uma vez só abrem depois de uma pergunta, como no original.
