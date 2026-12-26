# Desempenho

Nenhuma medida de tempo piorou em relação ao Thunar. A memória é 2 MiB maior (6% em uma pasta pequena), e as colunas abrem
uma pasta de 100 mil arquivos em 3,0 s, contra 12,8 s da lista do Thunar.

## Como foi medido

`lab/bin/benchmark`, no Window Maker sobre um servidor X virtual de 1366×768, sem GPU, em um AMD Ryzen 7 5700G. Os dois
programas partem do mesmo commit do Thunar (`fe0938a20`); o Thunar é o pacote `thunar-git` do Big. São 10 repetições de
cada caso, com os arquivos já em cache, miniaturas desligadas e nada mais rodando no laboratório. O computador estava em
uso leve. A revisão medida é `2e3a09356`; as seguintes só mudam arrastos, uma mensagem e o recarregamento.

Cada célula traz a mediana e, entre parênteses, o percentil 95. "Pasta pronta" é o tempo do comando até o programa
descansar. Os dados brutos estão em [dados/](dados/).

## 100 arquivos

| Medida | Thunar, lista | FileViewer, lista | FileViewer, colunas |
|---|---|---|---|
| Janela na tela, ms | 168 (173) | 128 (133) | 129 (131) |
| Pasta pronta, ms | 362 (367) | 210 (215) | 214 (216) |
| Processador ao abrir, ms | 190 (195) | 158 (163) | 154 (156) |
| Voltar à pasta, ms | 91 (93) | 86 (87) | 53 (74) |
| Outra janela com o programa aberto, ms | 59 (60) | 48 (51) | 50 (54) |
| Memória (PSS), MiB | 32,4 (32,7) | 34,6 (34,8) | 34,6 (34,8) |
| Despertares por segundo parado | 0,5 (0,5) | 3,0 (3,0) | 5,0 (5,0) |

## 10 mil arquivos

| Medida | Thunar, lista | FileViewer, lista | FileViewer, colunas |
|---|---|---|---|
| Janela na tela, ms | 167 (174) | 129 (134) | 128 (131) |
| Pasta pronta, ms | 1431 (1463) | 1328 (1355) | 456 (479) |
| Processador ao abrir, ms | 1467 (1498) | 1376 (1399) | 488 (515) |
| Voltar à pasta, ms | 1263 (1291) | 1192 (1227) | 341 (360) |
| Outra janela com o programa aberto, ms | 57 (59) | 49 (51) | 51 (54) |
| Memória (PSS), MiB | 86,2 (86,2) | 88,2 (88,4) | 88,1 (88,3) |
| Despertares por segundo parado | 0,0 (0,0) | 0,0 (0,0) | 1,5 (1,5) |

## 100 mil arquivos

| Medida | Thunar, lista | FileViewer, lista | FileViewer, colunas |
|---|---|---|---|
| Janela na tela, ms | 183 (187) | 129 (143) | 130 (142) |
| Pasta pronta, ms | 12841 (13026) | 12277 (12553) | 3042 (3100) |
| Processador ao abrir, ms | 13384 (13574) | 12829 (13120) | 3620 (3683) |
| Voltar à pasta, ms | 12307 (12600) | 11892 (12145) | 2787 (2814) |
| Outra janela com o programa aberto, ms | 62 (972) | 49 (50) | 50 (53) |
| Memória (PSS), MiB | 563,8 (564,1) | 564,6 (564,9) | 565,0 (565,5) |
| Despertares por segundo parado | 0,0 (0,0) | 0,0 (0,3) | 1,0 (1,0) |

As colunas ganham nas pastas grandes porque mostram só ícone e nome, em linhas de altura fixa. A lista é a do Thunar, e
nessas pastas o tempo dela é quase o mesmo.

Nas pastas pequenas os despertares são o fim da abertura: depois de dois segundos parado, os dois programas ficam entre 0
e 0,5 por segundo.

## Cem ciclos de uso

Abrir e fechar uma aba, sair da pasta e voltar, cem vezes. Memória própria do processo, em MiB:

| Ciclos | Thunar, lista | FileViewer, lista | FileViewer, colunas |
|---|---|---|---|
| 0 | 17,2 | 13,0 | 13,3 |
| 50 | 26,7 | 14,9 | 24,4 |
| 100 | 34,8 | 14,9 | 24,4 |

O FileViewer estabiliza; o Thunar cresce 0,16 MiB por ciclo, pelo recarregamento dos plugins a cada mudança. Os descritores
de arquivo não crescem em nenhum dos dois.

## Não medido

Computador físico modesto, GPU real, wlmaker, pastas de rede e miniaturas em massa.
