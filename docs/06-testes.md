# Testes

## Como repetir

| Comando | O que roda |
|---|---|
| `meson test -C build` | os testes herdados do Thunar e a validação dos arquivos `.desktop` |
| `lab/lab test` | 51 testes gráficos no Window Maker (X11) |
| `SESSION=wayland lab/lab test` | os mesmos no wlmaker, com o programa em Wayland nativo |
| `lab/bin/package-tests PACOTE` | instalar, atualizar, escolher como padrão e remover, em um contêiner descartável |

Os testes gráficos usam arquivos reais em uma pasta de exemplo refeita a cada teste. O ponteiro e o teclado são
sintéticos; o que aparece é lido da árvore de acessibilidade. Uma mensagem `CRITICAL` ou `Gtk-WARNING` também reprova o
teste.

## Resultado por tipo de sessão

| Suíte | Sessão aninhada, X11 | Sessão aninhada, Wayland | Sessão real, em VM |
|---|---|---|---|
| 51 testes gráficos | 51 passaram | 50 passaram, 1 pulado | não se aplica |
| 51 testes gráficos com AddressSanitizer e UBSan | 51 passaram, nenhum achado | não rodou | não se aplica |
| Roteiro manual de [05-integracao](05-integracao.md) | | | passou no Window Maker e no wlmaker |

O pulado é o dos botões laterais do mouse, que o wlmaker aninhado em X11 não repassa. Foram conferidos na sessão real:
"voltar" nas duas, "avançar" no Wayland.

As suítes também rodaram com 12 sessões ao mesmo tempo, para expor corridas: três rodadas completas da versão final em
cada sessão, sem falha.

A sessão aninhada é o Window Maker ou o wlmaker de verdade dentro de um servidor X virtual, sem GPU. A sessão real é a
ISO RC 2 do Big em QEMU. Nada foi testado em um computador físico.

## Cenários de aceite

| Id | Cenário | X11 | Wayland | Prova |
|---|---|---|---|---|
| FV-01 | Trocar de pasta depressa mostra só a última | passou | passou | `test_quick_change_of_folder_shows_only_the_last` |
| FV-02 | Favorito: arrastar, mudar de lugar, reiniciar, remover | passou | passou, removendo pelo menu | `test_favorites_are_placed_moved_and_removed_by_dragging`, `test_favorite_survives_a_restart_and_opens` |
| FV-03 | Soltar na prateleira, no caminho, em outra coluna, no outro painel, com modificador, cancelar | passou | parcial: modificadores e Esc não chegam durante o arrasto | `test_copy_drop_on_another_column`, `test_files_dropped_on_a_favorite_folder_move_there`, `test_files_dragged_to_the_other_pane` |
| FV-04 | Várias seleções, visões, abas e painel | passou | passou | `test_views_keep_the_folder_and_the_selection`, `test_tabs_and_panes_are_independent` |
| FV-05 | Renomear por fora, volume desmontado, sem permissão | passou | passou; volume na VM | `test_external_rename_and_removal_leave_a_usable_window`, `test_folder_without_permission_says_so_in_its_column` |
| FV-06 | Conflito, lixeira, restaurar, nomes difíceis | passou | passou | `test_a_collision_asks_before_replacing`, `test_hard_names_are_copied_trashed_and_restored` |
| FV-07 | Link quebrado, ciclo, pasta vazia, ocultos | passou | passou | `test_a_link_cycle_and_a_broken_link_are_listed_once`, `test_hidden_files_follow_the_setting` |
| FV-08 | Com o Thunar, nas duas ordens; Dock, atalho, abertura externa | passou | passou | `test_thunar_and_the_viewer_live_together`; VM |
| FV-09 | Tarefa principal só com o teclado, claro e escuro | passou | passou | `test_the_main_task_by_keyboard` |
| FV-10 | Instalar, atualizar, escolher, desfazer, remover | passou | passou | `package-tests`; VM |
| FV-11 | Compilar e rodar sem `docs` e sem `README.md` | passou | passou | cópia descartável do repositório: compilação, testes do Meson e suíte gráfica |
| FV-12 | As duas versões na mesma pasta | passou | aberto lado a lado | [02-paridade](02-paridade.md), `docs/capturas` |

## Com e sem as dependências opcionais

Conferido na sessão real, em X11:

| Sem | O que acontece |
|---|---|
| `thunar-archive-plugin` | o item "Criar arquivo…" some do menu |
| um programa de compactação | o item continua e diz "Nenhum gerenciador de arquivos compactados localizado" |
| `tumbler` | ícones no lugar das miniaturas |
| `gvfs` | navegar, renomear e mover para a lixeira continuam |

Com eles instalados, compactar abre o Xarchiver e "Abrir terminal aqui" abre o terminal na pasta.

## Só no modo live

A raiz do modo live é um overlay, em que pastas e arquivos têm dispositivos diferentes. Por isso arrastar copia em vez de
mover, e as propriedades de uma pasta não contam os arquivos. No Thunar é igual. Em um disco comum não acontece.

## Não testado

- Computador físico, GPU real e mais de um monitor.
- Compartilhamentos de rede de verdade (SMB, SFTP) e rede lenta.
- Leitor de tela com uma pessoa usando. Os nomes e papéis são lidos pelos testes.
- Escala fracionária.

## Defeitos achados e corrigidos pelos testes

- F2 depois de digitar letras não renomeava: a caixa de busca do GTK ficava com a tecla.
- Um favorito de volume desmontado parecia disponível e falhava com uma mensagem confusa. Só apareceu na sessão real.
- Um arrasto rápido era recusado, também no Thunar.
- A memória crescia a cada tecla, também no Thunar, pelo recarregamento dos plugins.
- Ordem e zoom guardados por pasta nunca eram lidos de volta, e entrar em uma pasta gravava a ordem dela na anterior.
- Um link para uma pasta já listada deixava o caminho e as colunas em desacordo.
- Uma coluna fechada durante um arrasto levava o arrasto junto.
- Uma pasta não abria sob o ponteiro parado durante um arrasto no wlmaker. O código é herdado do Thunar.
- Soltar um arquivo na pasta aberta ao lado fechava a coluna dela.
- Uma prateleira ilegível era substituída por uma vazia. Ela fica como está, e uma mensagem avisa.
- Uma pasta renomeada podia sumir da coluna, embora estivesse no disco: o aviso atrasado do nome antigo era tomado como
  remoção. O código é herdado do Thunar; aparecia em até 1 de 15 vezes com a máquina carregada.
- Quando uma pasta abria durante um arrasto, as colunas e o caminho deslizavam, e o arquivo caía na pasta que passava a
  ficar sob o ponteiro. Só apareceu na sessão real.
- Uma pasta aberta por um arrasto podia ficar fora da janela, sem como chegar a ela. Encostar o ponteiro na borda rola as
  colunas.
- Soltar um arquivo em uma pasta aberta em outra coluna podia fechar as colunas à direita dela.
- Limpar as configurações salvas de uma pasta deixava o menu com a ordem antiga, e escolhê-la de novo não fazia nada.
- O terminal embutido espremia as colunas e cortava o caminho de ícones quando a janela tinha mudado de tamanho antes.
- Os botões "voltar" e "avançar" do mouse não funcionavam sobre um item não selecionado.
- A ação "Abrir terminal aqui" aparecia em inglês, também no Thunar.
- O arrasto do teste errava o alvo no wlmaker quando a tela cheia demorava: era do teste, que agora espera.
