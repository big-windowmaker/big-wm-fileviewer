# Instalar, atualizar e desfazer

## Instalar

O pacote ainda não está no repositório `[big-wm]`. Baixe-o dos
[Releases](https://github.com/big-windowmaker/big-wm-fileviewer/releases/latest), confira com `sha256sum -c SHA256SUMS` e
instale com `sudo pacman -U`. O passo a passo, com o repositório e as dependências, está no
[README](../README.md#-instalar).

Para gerá-lo do clone:

```sh
cd packaging
rm -rf big-wm-fileviewer src      # a cópia de um makepkg anterior, se houver
FILEVIEWER_SOURCE="git+file://$PWD/..#commit=$(git rev-parse HEAD)" makepkg -fs
sudo pacman -U big-wm-fileviewer-*.pkg.tar.zst
```

Precisa de `thunar` e `libxfce4ui` 4.21.8 ou mais novos, que vêm do `[big-wm]`. O Thunar continua instalado e padrão.

Abra pelo menu **Aplicativos**, ou:

```sh
big-wm-fileviewer ~/Documentos
```

## Atualizar

`pacman -U` com o pacote novo. As ações personalizadas do sistema em `/etc/xdg/big-wm-fileviewer/uca.xml` são
preservadas quando alguém as editou.

## Desfazer

1. Se marcou a opção de abrir as pastas do ambiente, desmarque-a em **Editar → Preferências → Comportamento**. Pular
   este passo não quebra nada: sem o programa, o padrão volta ao Thunar.
2. Remova:

   ```sh
   sudo pacman -Rn big-wm-fileviewer
   ```

3. Para apagar também as preferências e a prateleira:

   ```sh
   rm -r ~/.config/big-wm-fileviewer
   xfconf-query -c big-wm-fileviewer -p / -r -R
   ```

Os arquivos, a lixeira e as preferências do Thunar não são tocados.

## Verificado

`lab/bin/package-tests` instala, atualiza, escolhe como padrão e remove o pacote em um contêiner descartável. Confere que
nenhum arquivo do Thunar mudou, que nenhum nome D-Bus foi tomado, que a escolha não chega ao Plasma e que nada sobra em
`/etc` e `/usr`. Instalar, atualizar, escolher e remover também foi feito à mão em uma máquina virtual com a ISO do Big.
