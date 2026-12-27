# Progresso

O programa está completo para uso e testado em laboratório e em máquina virtual. Ainda não é recomendado como gerenciador
padrão: falta o uso em computadores de verdade.

| Etapa | Estado |
|---|---|
| Bases fixadas, com o histórico das duas | pronto: [01-origens](01-origens.md) |
| GWorkspace original compilado e aberto no laboratório | pronto: `lab/lab x11`, `lab/lab wayland` |
| Matriz de paridade | pronto: 60 interações, 38 iguais, 13 diferentes de propósito, 8 extras, 1 lacuna |
| Prateleira, caminho de ícones, colunas, ícones, lista, compacta | pronto |
| Última coluna em lista compacta, pré-visualização com propriedades e permissões | pronto: [03-arquitetura](03-arquitetura.md) |
| Abas, painel dividido, terminal embutido, inspetor, busca, teclado, claro e escuro | pronto |
| Integração com Window Maker, wlmaker, Dock com Abas, Super+E | pronto: [05-integracao](05-integracao.md) |
| Pacote, instalação e reversão | pronto: [08-instalacao-e-reversao](08-instalacao-e-reversao.md) |
| Testes nas duas sessões | pronto: [06-testes](06-testes.md) |
| Medições contra o Thunar | pronto: [07-desempenho](07-desempenho.md) |

## O que falta

- Usar em um computador físico, com GPU, dois monitores e escala fracionária.
- Testar com compartilhamentos de rede em outro computador.
- Pôr o pacote no repositório `[big-wm]` e, depois, na ISO.
- A lacuna da matriz de paridade: as anotações por arquivo.

## Mudanças de comportamento em relação ao original

Estão em [02-paridade](02-paridade.md), nas linhas marcadas como *diferente*, cada uma com o motivo.
