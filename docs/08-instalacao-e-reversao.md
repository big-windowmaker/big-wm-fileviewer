# Instalar, atualizar e desfazer

## Instalar

O Big WindowMaker já vem com ele, e uma instalação antiga troca o Thunar por ele em `sudo pacman -Syu`. Nos outros
sistemas, ative o repositório `[big-wm]` ([README](../README.md#-instalar)) e instale:

```sh
sudo pacman -Syu big-wm-fileviewer
```

Para gerá-lo do clone:

```sh
cd packaging
rm -rf big-wm-fileviewer src      # a cópia de um makepkg anterior, se houver
FILEVIEWER_SOURCE="git+file://$PWD/..#commit=$(git rev-parse HEAD)" makepkg -fs
sudo pacman -U big-wm-fileviewer-*.pkg.tar.zst
```

Precisa de `libthunarx` e `libxfce4ui` 4.21.8 ou mais novas, que vêm do `[big-wm]`. A `libthunarx` ocupa o lugar do
pacote `thunar`, e o `pacman` pergunta antes de tirá-lo.

Abra pelo menu **Aplicativos**, ou:

```sh
big-wm-fileviewer ~/Documentos
```

## Atualizar

`sudo pacman -Syu`. As ações personalizadas do sistema em `/etc/xdg/big-wm-fileviewer/uca.xml` são
preservadas quando alguém as editou.

## Voltar ao Thunar

O Thunar da distribuição entra no lugar dos dois pacotes, e os plugins ficam:

```sh
sudo pacman -Rdd big-wm-fileviewer libthunarx
sudo pacman -S thunar
```

A próxima atualização do sistema oferece a troca de novo, porque o FileViewer substitui o Thunar. Para ficar com o Thunar,
responda não, ou ponha `IgnorePkg = thunar` em `/etc/pacman.conf`. O Super+E e os links de pastas passam a abri-lo; o
ícone do Clip também, ou troque o comando dele pelo menu do botão direito.

## Remover

```sh
sudo pacman -Rn big-wm-fileviewer
```

Para apagar também as preferências e a prateleira:

```sh
rm -r ~/.config/big-wm-fileviewer
xfconf-query -c big-wm-fileviewer -p / -r -R
```

Os arquivos, a lixeira e as preferências do Thunar em `~/.config/Thunar` não são tocados.

## Verificado

`lab/bin/package-tests` instala, atualiza e remove o pacote em um contêiner descartável. Confere que as pastas, a lixeira e
o "Mostrar na pasta" abrem nele, que os plugins acham a biblioteca, que as ações editadas pelo administrador ficam e que
nada sobra em `/etc` e `/usr`.
