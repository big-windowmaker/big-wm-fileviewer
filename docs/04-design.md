# Design

Objetivo: quem conhece o File Viewer do NeXTSTEP usa o programa sem aprender nada, e quem conhece o Thunar encontra os
mesmos menus e operações.

## A janela

De cima para baixo: menu, prateleira, divisória com a contagem e o espaço livre, caminho de ícones, barra horizontal,
colunas e barra de status. A barra horizontal rola o caminho e as colunas juntos: cada ícone fica sobre a sua coluna. À
esquerda, a árvore de pastas (F9 a esconde). À direita, a pré-visualização do arquivo selecionado (F7 a esconde).

As capturas desta página têm a árvore e a barra de status escondidas.

![Janela no tema claro](capturas/janela-claro.png)

![Janela no tema escuro](capturas/janela-escuro.png)

## Medidas tiradas da referência

Lidas nas capturas do GWorkspace compilado, com DejaVu Sans 9 e escala 1.

| Elemento | Original | Big FilesViewer |
|---|---|---|
| Fundo | `#aaaaaa` | igual |
| Canaleta das barras | `#808080` | igual |
| Relevo afundado | `#555555` e `#000000` em cima, branco embaixo | igual |
| Seleção | branca, texto preto | igual |
| Largura inicial da coluna | 145 px | 144 px |
| Altura da linha | 18 px | da fonte: 18 px com a fonte acima |
| Célula da prateleira | 90 px | 90 px ou 11 letras médias da fonte, o que for maior |
| Setas da barra vertical | juntas, embaixo | igual |
| Setas da barra horizontal | juntas, à esquerda | igual |

## Diferenças conscientes

- **Última coluna**: ocupa a largura que sobra e põe os arquivos lado a lado, com rolagem horizontal. As outras seguem com
  um arquivo por linha.
- **Árvore e barra de status**: o original não tem. Vêm ligadas para quem chega de outros gerenciadores de arquivos;
  F9 e o menu Ver as escondem.
- **Pré-visualização**: no original o conteúdo fica em uma janela à parte. Aqui ele fica ao lado da lista, com 270 px,
  as propriedades e as permissões. Os controles têm o relevo do resto da janela.
- **Escuro**: o original não tem. O estilo escuro mantém relevos e proporções e troca só a escala de cinza. A escolha
  segue a cor de fundo do tema GTK em uso.
- **Ícones**: os de pasta e arquivo são do tema do sistema, e combinam com o resto do Big. Setas, alças e o ícone do
  programa, um gaveteiro de aço azul com pastas douradas, foram desenhados aqui e se leem a partir de 16 px.
- **Sem animação**: esmaecer e deslizar redesenhavam a janela por até 300 ms depois de cada clique. O original também
  responde de uma vez.
- **Alto contraste**: com um tema `HighContrast*`, o programa não aplica o seu estilo.

## Acessibilidade

- Prateleira, caminho, colunas e cada favorito têm nome e papel na árvore AT-SPI. Os testes gráficos leem a janela por
  ela, então um nome que falta quebra um teste.
- Tudo o que o ponteiro faz tem caminho no teclado:

| Tecla | Ação |
|---|---|
| ↑ ↓ ← → | andam nas colunas; ← vai para o pai, → entra na pasta |
| letras | selecionam o nome que começa com elas |
| Tab, Shift+Tab | trocam de área: prateleira, caminho, colunas |
| Enter | abre |
| F2 | renomeia |
| Ctrl+Shift+D | põe a seleção na prateleira; Delete em um favorito o retira |
| Ctrl+I | inspetor |
| F7 | mostra e esconde a pré-visualização; Tab chega às permissões, Enter aplica o número |
| Ctrl+Alt+O | abre a pasta como raiz de outra janela |
| Ctrl+1 a Ctrl+4 | ícones, lista, compacta, colunas |
| Ctrl+L | digita o caminho; Esc volta para os arquivos |
| Ctrl+T, F3 | aba nova, painel dividido |
| F4 | abre e fecha o terminal da aba |
| Alt+←, Alt+→, Backspace | histórico |

## Tamanhos verificados por captura

800×600, 1366×768, 1920×1080, 3440×1000, escala 2× e fonte de 18 pontos, nos dois temas. Escala fracionária: o GTK 3 não
a oferece; o compositor amplia a imagem, como em qualquer programa GTK 3.
