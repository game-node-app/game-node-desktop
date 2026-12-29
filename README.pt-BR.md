# GameNode Desktop

**Todos os seus jogos de PC em um launcher leve.** O GameNode Desktop junta os jogos das suas lojas, dos seus emuladores e das
suas pastas DRM-free em uma biblioteca só. Ele abre os jogos, conta o tempo que você joga e protege os seus saves, também na sua
própria nuvem.

Você não precisa de conta no GameNode, e o app não tem telemetria.

[English](README.md) · **[Baixar](https://github.com/game-node-app/game-node-desktop/releases/latest)** para Windows e Linux ·
[GameNode](https://gamenode.app) · [Privacidade (em inglês)](docs/privacy.md) · [Contribuir (em inglês)](CONTRIBUTING.md)

![A biblioteca com 1.380 jogos e, ao lado, o tempo de jogo, o status, a nota e as conquistas de Path of Exile 2](docs/images/pt-BR/library.webp)

> O app ainda é novo, então espere alguns bugs. Se encontrar um, [conte pra gente](https://github.com/game-node-app/game-node-desktop/issues).

## Uma biblioteca só

Steam, Epic Games, GOG, Xbox, Heroic, Lutris, jogos emulados e jogos DRM-free ficam juntos. Use filtros, grupos, favoritos,
coleções e visões salvas, ou aperte <kbd>Ctrl</kbd> <kbd>K</kbd> para achar um jogo ou uma ação.

| Busca | Agrupada por status |
|---|---|
| ![Os jogos da biblioteca com Resident Evil no título](docs/images/pt-BR/search.webp) | ![A biblioteca em lista, agrupada pelo status no GameNode](docs/images/pt-BR/status.webp) |

- **O que eu jogo agora?** Escolha uma vontade e uma duração, e o app sorteia um jogo da sua biblioteca.
- **Liberar espaço** mostra os jogos instalados que você não joga há um tempo, começando pelos maiores.
- **Jogos DRM-free**: adicione um programa, ou deixe o app monitorar uma pasta e encontrar jogos novos nela.

## Conquistas

Veja no app as conquistas da Steam, da GOG e do RetroAchievements, com a data e a raridade de cada uma.

<img src="docs/images/pt-BR/achievements.webp" width="560" alt="As conquistas de Monster Hunter: World, com a data e a porcentagem de jogadores que têm cada uma">

## Seu tempo de jogo, com história

- **Recap**: quando o jogo fecha, veja o tempo da sessão e as conquistas novas.
- **Diário**: cada jogo guarda as sessões, as suas notas e as cópias dos saves.
- **Resumo**: no fim do mês ou do ano, veja o que você jogou e copie como imagem para compartilhar.

## Emuladores

Adicione a pasta de um console e jogue com um clique. O app conhece 49 consoles e sistemas, e encontra RetroArch, DuckStation,
PCSX2, PPSSPP, Dolphin, Ryujinx, Eden e Citron. Você pode adicionar outros emuladores e trazer as suas pastas do RetroArch, do
ES-DE ou do EmuDeck.

O RetroAchievements precisa de uma conta do GameNode conectada à sua conta do RetroAchievements.

## Jogos de Windows no Linux

Rode jogos DRM-free de Windows com o Proton, sem a Steam. Instale e remova versões do GE-Proton e do Proton-CachyOS pelo app, e
escolha a versão, o prefixo e as opções de cada jogo. [Mais sobre o Proton (em inglês)](docs/proton.md).

![As versões do Proton neste computador e as que podem ser instaladas](docs/images/pt-BR/proton.webp)

## Seus saves em todos os seus computadores

- **Uma cópia local depois de cada sessão**, com um histórico para você voltar atrás.
- **Na sua própria nuvem, se você quiser**: conecte o seu Google Drive em *Configurações > Backups* e continue em outro
  computador, também entre Windows e Linux. Não precisa de conta no GameNode, e o GameNode não recebe os seus saves.
- **Nada é substituído sem a sua confirmação.** Se os dois computadores tiverem saves novos, você escolhe quais usar, e os outros
  ficam no histórico.

[Como funciona (em inglês)](docs/cloud-saves.md)

## E também

- **Funciona offline**: a biblioteca abre sem internet, e as suas mudanças são enviadas quando a conexão volta.
- **Leve**: no Windows, cerca de 15 MB de memória na bandeja e 55 MB com a janela aberta, medidos com uma biblioteca de 1.385
  jogos. No Linux o uso é maior. [Como foi medido (em inglês)](docs/development.md#memory).
- **Ferramentas de jogo**: instale e remova o OptiScaler e o MFG Unlocker (experimental) em um jogo de Windows, também no Linux com o Proton.
- **Plugins**: cada loja é um plugin, e você pode [criar o seu (em inglês)](docs/plugins.md) em qualquer linguagem.
- **Português do Brasil e inglês.**

## Com uma conta do GameNode

A conta é opcional. Com ela, você pode:

- sincronizar o tempo de jogo e os favoritos com o seu perfil;
- mudar o status, as coleções e a nota de um jogo;
- enviar as capturas que você escolher.

Você pode desligar a sincronização quando quiser. As suas conquistas, notas do diário e arquivos de save não são enviados ao
GameNode.

## O que funciona em cada sistema

| | Windows | Linux |
|---|:---:|:---:|
| Steam | ✅ | ✅ |
| Epic Games | ✅ | ✅ |
| GOG | ✅ | Pelo Heroic |
| App Xbox, jogos instalados | ✅ | – |
| Heroic e Lutris | – | ✅ |
| Jogos dos pacotes da distribuição | – | ✅ |
| Emuladores | ✅ | ✅ |
| Jogos DRM-free e pastas monitoradas | ✅ | ✅ |
| Jogos DRM-free de Windows com o Proton | Não precisa | ✅ |
| Backup de saves de jogos de lojas, DRM-free e emulados | ✅ | ✅ |
| Saves no seu Google Drive | ✅ | ✅ |
| Ferramentas de jogo (OptiScaler, MFG Unlocker) | ✅ | Jogos de Windows com o Proton |

Algumas partes ainda não foram verificadas com contas reais ou em cada sistema.
[Esta lista (em inglês)](docs/development.md#not-verified) diz quais.

## Instalação

Baixe os arquivos da [versão mais recente](https://github.com/game-node-app/game-node-desktop/releases/latest). Nos dois
sistemas, é preciso um processador x86 de 64 bits.

**Windows**: abra o `GameNode-Desktop-Setup-VERSÃO.exe`. Ele instala só para o seu usuário. O instalador ainda não tem
assinatura digital, então o Windows SmartScreen mostra um aviso de que protegeu o computador. Compare o SHA-256 do arquivo com o
`SHA256SUMS.txt` da página da versão. Se for igual, escolha *Mais informações* e depois *Executar assim mesmo*. O arquivo `.msi`
faz a mesma instalação.

**Linux**: torne o `GameNode-Desktop-x86_64.AppImage` executável (`chmod +x`) e abra. Esse arquivo se atualiza sozinho.

Também há pacotes para Debian 13, Ubuntu 24.04, Fedora e versões mais novas. Quando você atualiza pelo app, o sistema pede
a senha de um administrador.

```sh
sudo apt install ./GameNode-Desktop-VERSÃO-amd64.deb    # Debian, Ubuntu
sudo dnf install ./GameNode-Desktop-VERSÃO-x86_64.rpm   # Fedora
```

Para remover um pacote, desligue *Iniciar ao fazer login* no app e depois use `sudo apt remove gamenode-desktop` ou
`sudo dnf remove gamenode-desktop`.

<details>
<summary>Do que o AppImage precisa e como remover</summary>

Ele precisa de glibc 2.38 ou mais nova (como no Ubuntu 24.04), FUSE, GTK 3, libsoup 3 e, para entrar em uma loja,
WebKitGTK 4.1. Sem o FUSE, abra com `--appimage-extract-and-run`. O app foi testado no Ubuntu 26.04 e no CachyOS.

Para remover, apague o arquivo e a entrada de login: o `gamenode-desktop-*.desktop` em `~/.local/share/applications` (ou em
`$XDG_DATA_HOME/applications`) cuja linha `Exec` aponta para esse arquivo.

</details>

O app procura atualizações sozinho. Em *Configurações > Sobre* você pode desligar isso ou escolher o canal nightly para receber
cada mudança antes. Quando você desinstala o app, os seus dados ficam no computador.

## Privacidade

O app não tem analytics nem telemetria. Mas ele não é totalmente isolado: para identificar os seus jogos e achar as capas, ele
envia o título ou o ID do jogo na loja para o GameNode. O tempo de jogo só é enviado se você entrar na conta e deixar a
sincronização ligada, e as capturas só quando você as envia. As cópias dos saves só saem do computador se você conectar o seu
próprio Google Drive, e vão só para lá. O GameNode nunca recebe o login das suas lojas nem do seu Drive.

A página [docs/privacy.md (em inglês)](docs/privacy.md) lista tudo o que sai do seu computador.

## Contribuir

O GameNode Desktop é escrito em [Blood](https://github.com/anomalyco/blood). O [CONTRIBUTING.md (em inglês)](CONTRIBUTING.md)
explica como compilar, onde ficam os documentos e como enviar uma mudança.

## Licença

[GPL-3.0-only](LICENSE)
