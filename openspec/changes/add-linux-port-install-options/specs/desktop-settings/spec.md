# Spec Delta

## MODIFIED Requirements

### Requirement: Navegação por tópicos

A navegação lateral do modal SHALL listar os tópicos em três grupos rotulados, nesta ordem: Conta (Conta e sincronização); Biblioteca (Lojas, Jogos DRM-free, Ports, Backups); Aplicativo (Geral, Ferramentas, Plugins, Sobre). O tópico Ports SHALL existir apenas em builds Linux, porque esta mudança entrega apenas o fluxo de instalação Linux; é a única exceção ao padrão de manter listados os tópicos sem suporte: ele SHALL ser removido da lista em builds não-Linux, não apenas marcado como indisponível. Cada tópico tem ícone e rótulo, e exatamente um aparece selecionado. Selecionar um tópico SHALL trocar o painel à direita, mostrando título e descrição do tópico, e levar a rolagem do painel ao topo. O tópico Plugins SHALL mostrar a quantidade de plugins listados. O rodapé da navegação SHALL mostrar o nome e a versão do aplicativo. O tópico selecionado SHALL ser lembrado enquanto o aplicativo estiver em execução, mas não SHALL ser persistido entre reinícios. Tópicos sem suporte neste sistema (Jogos DRM-free, Backups) SHALL continuar listados e explicar no painel que não estão disponíveis neste sistema.

#### Scenario: Trocar de tópico
- **WHEN** o usuário seleciona Jogos DRM-free, Ports, Plugins, Backups ou Ferramentas (`Tools`) na navegação lateral
- **THEN** o tópico escolhido aparece selecionado, o painel mostra seu título e descrição, e o conteúdo começa no topo

#### Scenario: Grupos da navegação
- **WHEN** o usuário abre as configurações
- **THEN** a navegação mostra os rótulos Conta, Biblioteca e Aplicativo com seus tópicos na ordem definida, e o rodapé mostra "GameNode Desktop" e a versão instalada

#### Scenario: Reabrir na mesma execução
- **WHEN** o usuário fecha o modal com Sobre selecionado e o reabre sem reiniciar o aplicativo
- **THEN** o modal abre em Sobre

#### Scenario: Abrir num tópico específico
- **WHEN** a explicação de sincronização da primeira execução é dispensada com a opção de abrir as configurações
- **THEN** o modal abre no tópico Conta e sincronização, que contém "Sync with GameNode"

#### Scenario: Build Windows
- **WHEN** o usuário abre Settings numa build Windows
- **THEN** a navegação não mostra o tópico Ports e os demais tópicos continuam nos grupos e na ordem definidos

## ADDED Requirements

### Requirement: Painel Ports

O painel Ports SHALL reunir as opções de instalação de ports nativos: o formato de instalação e a busca pela cópia do jogador. Alterações SHALL ser aplicadas e persistidas no momento da interação, como os demais controles do modal.

#### Scenario: Alterar o formato de instalação
- **WHEN** o usuário escolhe *AppImage* no controle de formato de instalação
- **THEN** a escolha é persistida e a próxima instalação de um port Linux prefere o AppImage quando a release tiver um

### Requirement: Formato de instalação no painel Ports

O painel Ports SHALL oferecer um controle segmentado com *Automático*, *AppImage* e *Arquivos extraídos*, com *Automático* como padrão. O texto de apoio SHALL explicar que a escolha só desempata entre arquivos que já poderiam ser instalados e que têm checksum, e que, sem o formato escolhido, a instalação usa o melhor arquivo disponível (ver *Linux install format preference* em `desktop-port-install`). O controle SHALL refletir o valor persistido e SHALL mostrar erro no próprio painel quando a persistência falhar, voltando ao valor salvo.

#### Scenario: Estado inicial
- **WHEN** o usuário abre Ports pela primeira vez
- **THEN** o controle mostra *Automático* selecionado

#### Scenario: Falha ao persistir
- **WHEN** a gravação da preferência falha
- **THEN** o controle volta à opção salva e o painel mostra o erro, sem perder o restante do estado

### Requirement: Busca pela cópia no painel Ports

O painel Ports SHALL oferecer um interruptor para a busca pela cópia do jogador, desligado por padrão, e a lista de pastas onde a busca pode ler. A lista SHALL iniciar só com Downloads, *Sugerida* e selecionada. Cada pasta pode ser marcada, desmarcada, removida ou adicionada pelo seletor do sistema, até dez. Uma pasta desmarcada SHALL continuar listada e não ser lida por nenhuma busca, nem como parte de uma pasta marcada que a contenha; é assim que o usuário exclui uma subpasta. Uma pasta repetida, que seja link simbólico, que esteja dentro ou seja igual à área de dados do GameNode, ou dentro de `/proc`, `/sys` ou `/dev`, é recusada. A primeira alteração grava a lista explícita, com a sugerida. Com o interruptor desligado, nenhuma pasta é lida.

#### Scenario: Primeira abertura
- **WHEN** o usuário abre Ports pela primeira vez
- **THEN** o interruptor está desligado e a lista mostra apenas Downloads, *Sugerida* e selecionada

#### Scenario: Desmarcar uma pasta habilitada
- **WHEN** o usuário desmarca Downloads, que vinha marcada
- **THEN** a pasta continua na lista, desmarcada, e não é lida por nenhuma busca

#### Scenario: Excluir uma subpasta
- **WHEN** o usuário adiciona a pasta home e também adiciona e desmarca uma subpasta dela
- **THEN** a busca lê a home sem ler a subpasta desmarcada, e o painel indica que ela fica fora da busca

#### Scenario: Adicionar uma pasta
- **WHEN** o usuário adiciona pelo seletor do sistema uma pasta que não é a sugerida
- **THEN** a pasta aparece na lista, selecionada e sem o rótulo *Sugerida*, e pode ser removida depois

#### Scenario: Adicionar a pasta sugerida
- **WHEN** o usuário adiciona pelo seletor a pasta Downloads, depois de removê-la
- **THEN** a pasta aparece selecionada e com o rótulo *Sugerida*

#### Scenario: Limite de dez pastas
- **WHEN** a lista já tem dez pastas
- **THEN** a ação de adicionar fica desabilitada e o painel explica o limite

#### Scenario: Pasta repetida
- **WHEN** o usuário tenta adicionar uma pasta que já está na lista
- **THEN** o painel recusa a adição e mantém a entrada existente

#### Scenario: Pasta recusada
- **WHEN** o usuário tenta adicionar um link simbólico, a área de dados do GameNode ou uma pasta dentro dela, ou uma pasta de sistema virtual
- **THEN** o painel recusa a adição e explica por quê

#### Scenario: Interruptor desligado
- **WHEN** o interruptor está desligado e o usuário abre um slot de setup
- **THEN** nenhuma pasta é lida e o slot oferece apenas a escolha manual

#### Scenario: Lista vazia
- **WHEN** o interruptor está ligado e o usuário remove todas as pastas
- **THEN** o painel explica que nenhuma busca pode rodar e mantém a ação de adicionar pasta

#### Scenario: Nenhuma pasta habilitada
- **WHEN** o interruptor está ligado e todas as pastas listadas estão desmarcadas
- **THEN** o painel explica que nenhuma busca pode rodar sem uma pasta habilitada
