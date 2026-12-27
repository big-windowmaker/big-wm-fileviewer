# Desempenho

Nenhuma medida de tempo piorou em relação ao Thunar. A memória é 3 MiB maior em uma pasta pequena (10%) e 20 MiB maior
na de 100 mil arquivos em colunas (4%), e as colunas abrem uma pasta de 100 mil arquivos em 5,9 s, contra 13,7 s da
lista do Thunar.

## Como foi medido

`lab/bin/benchmark`, no Window Maker sobre um servidor X virtual de 1366×768, sem GPU, em um AMD Ryzen 7 5700G. Os dois
programas partem do mesmo commit do Thunar (`fe0938a20`); o Thunar é o pacote `thunar-git` do Big. São 10 repetições de
cada caso, e 4 na pasta de 100 mil, com os arquivos já em cache, miniaturas desligadas e nada mais rodando no laboratório.
O computador estava em uso leve, e mais ocupado durante a pasta de 100 mil. O laboratório
já não traz o Thunar: para repetir, troque nele a `libthunarx` pelo pacote `thunar`. As medidas são da versão 0.3.0, com a
pré-visualização aberta, como ela vem.

Cada célula traz a mediana e, entre parênteses, o percentil 95. "Pasta pronta" é o tempo do comando até o programa
descansar. Os dados brutos estão em [dados/](dados/).

## 100 arquivos

| Medida | Thunar, lista | FileViewer, lista | FileViewer, colunas |
|---|---|---|---|
| Janela na tela, ms | 171 (176) | 130 (132) | 131 (135) |
| Pasta pronta, ms | 366 (372) | 247 (255) | 249 (264) |
| Processador ao abrir, ms | 193 (199) | 183 (188) | 188 (199) |
| Voltar à pasta, ms | 92 (93) | 87 (93) | 90 (91) |
| Outra janela com o programa aberto, ms | 60 (62) | 53 (56) | 53 (55) |
| Memória (PSS), MiB | 32,8 (33,0) | 35,5 (35,7) | 36,1 (36,2) |
| Despertares por segundo parado | 0,5 (0,5) | 3,0 (3,0) | 5,0 (5,0) |

## 10 mil arquivos

| Medida | Thunar, lista | FileViewer, lista | FileViewer, colunas |
|---|---|---|---|
| Janela na tela, ms | 171 (183) | 131 (133) | 131 (132) |
| Pasta pronta, ms | 1451 (1486) | 1345 (1368) | 620 (642) |
| Processador ao abrir, ms | 1487 (1521) | 1431 (1453) | 732 (754) |
| Voltar à pasta, ms | 1284 (1360) | 1200 (1236) | 471 (494) |
| Outra janela com o programa aberto, ms | 59 (63) | 53 (56) | 54 (56) |
| Memória (PSS), MiB | 86,4 (86,5) | 88,9 (89,2) | 91,4 (91,5) |
| Despertares por segundo parado | 0,0 (0,3) | 0,0 (0,0) | 1,0 (1,0) |

## 100 mil arquivos

| Medida | Thunar, lista | FileViewer, lista | FileViewer, colunas |
|---|---|---|---|
| Janela na tela, ms | 211 (229) | 152 (162) | 169 (191) |
| Pasta pronta, ms | 13675 (14590) | 12961 (13882) | 5886 (6331) |
| Processador ao abrir, ms | 14128 (14936) | 13547 (14417) | 6534 (7002) |
| Voltar à pasta, ms | 13552 (14079) | 13396 (14383) | 5764 (6333) |
| Outra janela com o programa aberto, ms | 64 (73) | 62 (67) | 60 (63) |
| Memória (PSS), MiB | 563,8 (563,9) | 568,3 (568,4) | 584,3 (584,5) |
| Despertares por segundo parado | 0,0 (0,4) | 0,0 (0,0) | 0,8 (1,0) |

As colunas ganham nas pastas grandes porque mostram só ícone e nome. A lista é a do Thunar, e nessas pastas o tempo dela é
quase o mesmo.

A última coluna em lista compacta mede a largura dos nomes, o que deve ter custado parte dessa vantagem. A comparação é
aproximada, porque o computador estava menos ocupado na medida da 0.2.0: nela, com um arquivo por linha, a pasta de 10
mil abria em 456 ms e a de 100 mil em 3042 ms. A troca mostra três ou quatro vezes mais arquivos de uma vez.

Com a janela aberta, uma tecla de seta gasta de 8 a 14 ms de processador em pastas de até 10 mil arquivos, e cerca de 70 ms
na de 100 mil.

Nas pastas pequenas os despertares são o fim da abertura: depois de dois segundos parado, os dois programas ficam entre 0
e 0,5 por segundo.

## Cem ciclos de uso

Abrir e fechar uma aba, sair da pasta e voltar, cem vezes. Memória própria do processo, em MiB:

| Ciclos | Thunar, lista | FileViewer, lista | FileViewer, colunas |
|---|---|---|---|
| 0 | 17,2 | 18,2 | 18,8 |
| 50 | 26,8 | 20,1 | 22,2 |
| 100 | 34,8 | 20,2 | 22,3 |

O FileViewer estabiliza; o Thunar cresce 0,18 MiB por ciclo, pelo recarregamento dos plugins a cada mudança. Os descritores
de arquivo não crescem em nenhum dos dois.

## Não medido

Computador físico modesto, GPU real, wlmaker, pastas de rede e miniaturas em massa.
