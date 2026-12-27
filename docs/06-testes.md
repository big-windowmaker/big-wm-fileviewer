# Testes

## Como repetir

| Comando | O que roda |
|---|---|
| `meson test -C build` | os testes herdados do Thunar e a validação dos arquivos `.desktop` |
| `lab/lab test` | 85 testes gráficos no Window Maker (X11) |
| `SESSION=wayland lab/lab test` | os mesmos no wlmaker, com o programa em Wayland nativo |
| `lab/bin/package-tests PACOTE` | instalar, atualizar, escolher como padrão e remover, em um contêiner descartável |

Os testes gráficos usam arquivos reais em uma pasta de exemplo refeita a cada teste. O ponteiro e o teclado são
sintéticos; o que aparece é lido da árvore de acessibilidade. Uma mensagem `CRITICAL` ou `Gtk-WARNING` também reprova o
teste.

## Resultado por tipo de sessão

| Suíte | Sessão aninhada, X11 | Sessão aninhada, Wayland | Sessão real, em VM |
|---|---|---|---|
| 85 testes gráficos | 85 passaram | 80 passaram, 5 pulados | não se aplica |
| 85 testes gráficos com AddressSanitizer e UBSan | 85 passaram, nenhum achado | 80 passaram, 5 pulados, nenhum achado | não se aplica |
| Roteiro manual de [05-integracao](05-integracao.md) | | | passou no Window Maker e no wlmaker |

Um dos pulados é o dos botões laterais do mouse, que o wlmaker aninhado em X11 não repassa. Foram conferidos na sessão
real: "voltar" nas duas, "avançar" no Wayland. Três precisam pôr a janela em um lugar ou tamanho exato, o que no
Wayland é do compositor, e um pergunta qual janela está ativa, o que só o X11 informa.

Quatro testes usam um servidor SFTP de verdade, iniciado por eles na própria máquina de testes: abrir um favorito remoto,
um servidor que para de responder e uma janela fechada enquanto a pasta é montada, com e sem pré-visualização. O roteiro com o Samba (abrir, renomear,
copiar, favoritar, apagar, perder o servidor e voltar) foi feito nas duas sessões.

A sessão aninhada é o Window Maker ou o wlmaker de verdade dentro de um servidor X virtual, sem GPU. A sessão real é
um sistema instalado pelo Calamares em QEMU. Nada foi testado em um computador físico.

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
| FV-08 | Dock, atalho, abertura externa e "Mostrar na pasta" | passou | passou | `test_other_programs_show_files_here`; VM |
| FV-09 | Tarefa principal só com o teclado, claro e escuro | passou | passou | `test_the_main_task_by_keyboard` |
| FV-10 | Instalar, atualizar, escolher, desfazer, remover | passou | passou | `package-tests`; VM |
| FV-11 | Compilar e rodar sem `docs` e sem `README.md` | passou | passou | cópia descartável do repositório: compilação, testes do Meson e suíte gráfica |
| FV-12 | As duas versões na mesma pasta | passou | aberto lado a lado | [02-paridade](02-paridade.md), `docs/capturas` |
| FV-13 | Escolher arquivos de cada tipo e mudar a permissão | passou | passou | `test_preview.py` |
| FV-14 | A última coluna segue para o lado, abre com duplo clique e recebe arquivos | passou | passou, sem o arrasto de outro programa | `test_only_the_last_column_goes_on_to_the_side`, `test_a_double_click_in_the_last_column_opens_the_file_once`, `test_a_drop_from_another_program_ends_the_wait_of_the_columns` |

## Com e sem as dependências opcionais

Conferido na sessão real, em X11:

| Sem | O que acontece |
|---|---|
| `thunar-archive-plugin` | o item "Criar arquivo…" some do menu |
| um programa de compactação | o item continua e diz "Nenhum gerenciador de arquivos compactados localizado" |
| `tumbler` | ícones no lugar das miniaturas; a pré-visualização ainda mostra imagens e textos |
| `gvfs` | navegar, renomear e mover para a lixeira continuam |

Com eles instalados, compactar abre o Xarchiver e "Abrir terminal aqui" abre o terminal na pasta.

## Só no modo live

A raiz do modo live é um overlay, em que pastas e arquivos têm dispositivos diferentes. Por isso arrastar copia em vez de
mover, e as propriedades de uma pasta não contam os arquivos. No Thunar é igual. Em um disco comum não acontece.

## Não testado

- Computador físico, GPU real e mais de um monitor.
- Compartilhamentos em outro computador e rede lenta. SFTP e SMB foram testados com servidores locais.
- Leitor de tela com uma pessoa usando. Os nomes e papéis são lidos pelos testes.
- Escala fracionária.
