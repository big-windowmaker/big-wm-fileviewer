# Matriz de paridade

Compara o File Viewer do GWorkspace (revisão em [01-origens](01-origens.md)) com o Big FilesViewer. O comportamento
original vem do código (`GWorkspace/FileViewer/*.m`, `FSNode/*.m`) e das capturas do programa compilado.

**Decisão**: *igual*, *diferente* (mudança consciente, com o motivo), *lacuna* (falta) ou *extra* (vem do Thunar).
**Prova**: o teste de `tests/gui` que repete o gesto sobre arquivos reais, no Window Maker (X11) e no
wlmaker (Wayland nativo). "Captura" e "manual" indicam o que não tem teste automático.

## Prateleira

| Id | Interação | No original | Decisão | Prova |
|---|---|---|---|---|
| P1 | Primeiro uso | mostra a pasta pessoal | igual | `test_favorites_are_placed_moved_and_removed_by_dragging` |
| P2 | Arrastar pasta para célula livre | cria o favorito na célula indicada | igual | idem |
| P3 | Reposicionar um favorito | arrastar para outra célula | igual | idem |
| P4 | Remover um favorito | arrastar para fora; a pasta fica | igual no X11. No Wayland o compositor não distingue soltar fora de cancelar: remover pelo menu ou com Delete | idem, `test_favorite_removed_by_keyboard_keeps_the_folder` |
| P5 | Ordem depois de reiniciar | mantida | igual | `test_favorite_survives_a_restart_and_opens` |
| P6 | Clicar no favorito | mostra a pasta no visualizador | igual | idem |
| P7 | Soltar arquivos sobre um favorito que é pasta | move para dentro dela | igual | `test_files_dropped_on_a_favorite_folder_move_there` |
| P8 | Favorito cujo alvo ou volume sumiu | removido em silêncio | diferente: fica apagado, e o clique oferece remover ou manter, para não perder a referência de um volume desmontado; montado de novo, volta sozinho | `test_missing_favorite_is_kept`; volume: VM |
| P9 | Altura da prateleira | divisória com três alturas | igual, em linhas inteiras (até 4) | manual |
| P10 | Espaço livre na divisória | sim | igual, com a contagem da pasta ou da seleção | captura |
| P11 | Prateleira com abas (Tabbed Shelf) | janela à parte | diferente: esse papel é do Big WM Tabbed Dock | |

## Caminho de ícones

| Id | Interação | No original | Decisão | Prova |
|---|---|---|---|---|
| C1 | Da raiz ao item atual, fim visível | sim | igual | `test_opens_the_folder_of_the_command_line` |
| C2 | Voltar a um ancestral com um clique | sim | igual | `test_path_goes_back_to_an_ancestor` |
| C3 | Arquivo selecionado aparece no fim | sim | igual | `test_a_file_ends_the_path_and_several_are_counted` |
| C4 | Várias seleções | "2 elements", ícone de várias folhas | igual ("2 itens") | idem |
| C5 | Arrastar o item correto, receber arquivos | sim | igual | `test_favorites_are_placed_moved_and_removed_by_dragging` |
| C6 | Menu de contexto de cada ícone | sim | igual, com as ações do Thunar | `test_menu_of_the_path_belongs_to_its_icon` |
| C7 | Renomear no último ícone | edição no lugar | diferente: F2 abre a janela de renomear do Thunar, que valida o nome | `test_typed_letters_find_a_name_and_f2_changes_it` |
| C8 | Barra horizontal dividida com as colunas | sim | igual | captura |
| C9 | Digitar o caminho | não há | extra: barra à vista, Ctrl+L leva a ela e Esc volta aos arquivos | `test_a_hidden_location_comes_for_one_use`, `test_the_location_is_in_sight_and_leaves_the_keys_to_the_files` |

## Colunas

| Id | Interação | No original | Decisão | Prova |
|---|---|---|---|---|
| L1 | Escolher subpasta abre a próxima coluna | sim | igual | `test_arrows_walk_the_columns` |
| L2 | Trocar de pasta depressa | mostra a última | igual, sem resultado antigo | `test_quick_change_of_folder_shows_only_the_last` |
| L3 | Ancestrais mantêm a seleção | sim | igual | `test_opens_the_folder_of_the_command_line` |
| L4 | Escolher um arquivo | mostra uma coluna vazia à direita | diferente: a última coluna continua larga; o arquivo aparece no caminho e na pré-visualização | `test_a_file_ends_the_path_and_several_are_counted` |
| L5 | Setas | ↑ ↓ na coluna, ← → entre colunas | igual | `test_arrows_walk_the_columns` |
| L6 | Digitar o começo do nome | sim, por 5 s, sem mostrar as letras | igual, também sem acentos | `test_typed_letters_find_a_name_and_f2_changes_it` |
| L7 | Várias seleções com Ctrl e Shift | sim | igual | `test_a_file_ends_the_path_and_several_are_counted` |
| L8 | Largura | todas iguais, em colunas inteiras | igual, ajustável pela divisória | manual |
| L9 | Lista de cada coluna | um arquivo por linha, com barra vertical | igual, menos na última: ela ocupa a largura que sobra, põe os arquivos lado a lado e rola na horizontal, para mostrar mais de uma vez | `test_only_the_last_column_goes_on_to_the_side` |
| L10 | Nome longo com reticências no meio | sim | igual | captura |
| L11 | Ocultos | mostrados no fim | diferente: ocultos por padrão, Ctrl+H mostra | `test_hidden_files_follow_the_setting` |
| L12 | Abrir pasta com duplo clique ou Enter | abre outra janela com raiz nela | diferente: a seleção já a mostra; outra janela com raiz é Ctrl+Alt+O | `test_folder_opens_as_the_root_of_a_window` |
| L13 | Abrir mais de 8 arquivos | pergunta antes | igual | `test_many_files_open_only_after_a_question` |
| L14 | Links quebrados e em ciclo | listados uma vez | igual | `test_a_link_cycle_and_a_broken_link_are_listed_once` |
| L15 | Pasta sem permissão | coluna vazia, sem aviso (pelo código) | diferente: a coluna diz por que está vazia | `test_folder_without_permission_says_so_in_its_column` |
| L16 | Parar sobre uma pasta durante um arrasto | não abre (pelo código) | extra: abre em 1 s, sem mover o que está sob o ponteiro; na borda, as colunas rolam | `test_columns_stay_below_a_drag_that_opens_a_folder`, `test_a_drag_at_the_edge_scrolls_to_the_folder_it_opened` |

## Ícones e lista

| Id | Interação | No original | Decisão | Prova |
|---|---|---|---|---|
| V1 | Trocar a visão mantém pasta e seleção | sim | igual | `test_views_keep_the_folder_and_the_selection` |
| V2 | Lista: cabeçalho escuro, coluna ordenada clara | sim | igual | captura |
| V3 | Tamanho dos ícones, miniaturas | menus Icon Size e Thumbnails | igual, com o zoom do Thunar | manual |
| V4 | Visão e ordem lembradas por pasta | arquivo `.gwdir` em cada pasta | diferente: opcional em Preferências, guardada fora da pasta, separada da do Thunar | `test_each_folder_keeps_its_own_order` |
| V5 | Visão compacta | não há | extra | manual |

## Arquivos

| Id | Interação | No original | Decisão | Prova |
|---|---|---|---|---|
| A1 | Arrastar | move sem perguntar; modificadores mudam a ação | igual: Ctrl copia, Shift move, Ctrl+Shift cria link. Com o botão direito, um menu pergunta: é o caminho no Wayland, onde o compositor fica com o teclado durante o arrasto | `test_copy_drop_on_another_column` |
| A2 | Lixeira | Backspace ou Command+d | igual, com Delete; Backspace volta no histórico | `test_trash_of_the_selected_folder_and_undo` |
| A3 | Desfazer | não há | extra: Ctrl+Z e Ctrl+Shift+Z | idem |
| A4 | Duplicar | Command+u | igual, no menu Editar e no do botão direito | `test_duplicate_of_the_selected_folder_is_its_sibling`, `test_menu_duplicates_and_puts_on_the_shelf` |
| A5 | Excluir sem lixeira | pergunta | igual, sempre com confirmação | `test_permanent_removal_is_always_confirmed` |
| A6 | Conflito de nomes | pergunta | igual, com as opções do Thunar | `test_a_collision_asks_before_replacing` |
| A7 | Nomes com espaço, aspas, acento e hífen inicial | aceitos | igual | `test_hard_names_are_copied_trashed_and_restored` |
| A8 | Pasta aberta renomeada ou removida por fora | fecha a janela | diferente: volta para a pasta mais próxima que existe | `test_external_rename_and_removal_leave_a_usable_window` |

## Janelas e inspetor

| Id | Interação | No original | Decisão | Prova |
|---|---|---|---|---|
| J1 | Inspetor segue a seleção | janela com Atributos, Conteúdo, Ferramentas, Anotações | igual para atributos, permissões, programa e imagem, na janela de propriedades do Thunar (Ctrl+I) | `test_inspector_follows_the_selection` |
| J2 | Anotações por arquivo | painel do inspetor | lacuna | |
| J3 | Prévia do conteúdo | painel Conteúdo do inspetor: texto, imagem, PDF e som | diferente: ao lado da lista, com as propriedades e as permissões; o som não toca | `test_each_kind_of_file_has_its_picture`, `test_properties_follow_the_selection`, `test_permissions_change_by_mark_and_by_number` |
| J4 | Janela com raiz em uma pasta | sim | igual | `test_folder_opens_as_the_root_of_a_window` |
| J5 | Histórico por janela | Ctrl+← e Ctrl+→ | diferente: por aba, com Alt+←, Alt+→ e os botões laterais do mouse | `test_history_returns_to_the_folders_seen`, `test_side_buttons_of_the_mouse_go_back_and_forward` |
| J6 | Abas e painel dividido | não há | extra: Ctrl+T, F3 | `test_tabs_and_panes_are_independent`, `test_files_dragged_to_the_other_pane` |
| J7 | Finder, Terminal, Run, Fiend, serviços GNUstep | menu Tools | diferente: o Big já oferece terminal, executar e lançadores; busca com Ctrl+F | |
| J8 | Abrir pastas do ambiente com este programa | o GWorkspace é o ambiente | igual: é o padrão das duas sessões, e responde ao "Mostrar na pasta" | `test_other_programs_show_files_here`; `lab/bin/package-tests`; VM |
| J9 | Vir do Thunar | não há | extra: ações personalizadas e atalhos copiados, sem trocar os que já existem aqui | `test_settings_of_thunar_come_along_once` |
| J10 | Área de trabalho, Dock e Recycler do GWorkspace | mesmo processo | diferente: são do Window Maker e do wlmaker | |
| J11 | Terminal dentro da janela | não tem | extra: F4, na largura toda da janela, acompanha a pasta nos dois sentidos | `test_terminal_follows_the_folder_and_leads_it`, `test_terminal_has_the_whole_width_and_keeps_its_height` |

