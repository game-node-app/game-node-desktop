# Spec Delta

## MODIFIED Requirements

### Requirement: Navegação por tópicos

A navegação lateral do modal SHALL listar os tópicos em três grupos rotulados, nesta ordem: Conta (Conta e sincronização); Biblioteca (Lojas, Jogos DRM-free, Ports, Backups); Aplicativo (Geral, Ferramentas, Plugins, Sobre). O tópico Ports SHALL existir apenas em builds Linux, porque esta mudança entrega apenas o fluxo de instalação Linux; é a única exceção ao padrão de manter listados os tópicos sem suporte na plataforma. Cada tópico tem ícone e rótulo, e exatamente um aparece selecionado. Selecionar um tópico SHALL trocar o painel à direita, mostrando título e descrição do tópico, e levar a rolagem do painel ao topo. O tópico Plugins SHALL mostrar a quantidade de plugins listados. O rodapé da navegação SHALL mostrar o nome e a versão do aplicativo. O tópico selecionado SHALL ser lembrado enquanto o aplicativo estiver em execução, mas não SHALL ser persistido entre reinícios. Tópicos sem suporte nesta plataforma (Jogos DRM-free, Backups) SHALL continuar listados e explicar no painel que não estão disponíveis neste sistema.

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

#### Scenario: Formato preferido indisponível
- **WHEN** o formato preferido é *Arquivos extraídos* e a release só publica um AppImage
- **THEN** o painel explica que o formato é uma preferência e que a instalação usa o arquivo disponível

### Requirement: Formato de instalação no painel Ports

O painel Ports SHALL oferecer um controle segmentado com *Automático*, *AppImage* e *Arquivos extraídos*, com *Automático* como padrão. O texto de apoio SHALL explicar que a escolha só desempata entre arquivos que já poderiam ser instalados e que, sem o formato escolhido, a instalação usa o melhor arquivo disponível. O controle SHALL refletir o valor persistido e SHALL mostrar erro no próprio painel quando a persistência falhar, voltando ao valor salvo.

#### Scenario: Estado inicial
- **WHEN** o usuário abre Ports pela primeira vez
- **THEN** o controle mostra *Automático* selecionado

#### Scenario: Falha ao persistir
- **WHEN** a gravação da preferência falha
- **THEN** o controle volta à opção salva e o painel mostra o erro, sem perder o restante do estado

### Requirement: Busca pela cópia no painel Ports

O painel Ports SHALL oferecer um interruptor para a busca pela cópia do jogador, desligado por padrão, e a lista de pastas onde a busca pode ler. A lista SHALL iniciar com Downloads e a pasta home, marcadas como *Sugeridas* e selecionadas até o usuário alterá-las. Cada pasta SHALL poder ser desmarcada, removida ou adicionada pelo seletor do sistema, até o limite de dez pastas; uma pasta repetida ou dentro da área de dados do GameNode é recusada. Com o interruptor desligado, nenhuma pasta é lida.

#### Scenario: Primeira abertura
- **WHEN** o usuário abre Ports pela primeira vez
- **THEN** o interruptor está desligado e a lista mostra Downloads e a pasta home marcadas como *Sugeridas* e selecionadas

#### Scenario: Desmarcar uma pasta sugerida
- **WHEN** o usuário desmarca a pasta home
- **THEN** a pasta continua na lista, desmarcada, e não é lida por nenhuma busca

#### Scenario: Adicionar uma pasta
- **WHEN** o usuário adiciona uma pasta pelo seletor do sistema
- **THEN** a pasta aparece na lista, selecionada e sem o rótulo *Sugerida*, e pode ser removida depois

#### Scenario: Limite de dez pastas
- **WHEN** a lista já tem dez pastas
- **THEN** a ação de adicionar fica desabilitada e o painel explica o limite

#### Scenario: Pasta repetida
- **WHEN** o usuário tenta adicionar uma pasta que já está na lista
- **THEN** o painel recusa a adição e mantém a entrada existente

#### Scenario: Pasta na área de dados do GameNode
- **WHEN** o usuário tenta adicionar uma pasta que está dentro da área de dados do GameNode
- **THEN** o painel recusa a adição e explica por quê

#### Scenario: Interruptor desligado
- **WHEN** o interruptor está desligado e o usuário abre um slot de setup
- **THEN** nenhuma pasta é lida e o slot oferece apenas a escolha manual

#### Scenario: Lista vazia
- **WHEN** o interruptor está ligado e o usuário remove todas as pastas
- **THEN** o painel explica que nenhuma busca pode rodar e mantém a ação de adicionar pasta

### Requirement: Modo de busca por pasta no painel Ports

Cada pasta SHALL ter um seletor compacto com três modos: *Busca rápida*, *Busca normal* e *Busca profunda*. O modo de uma pasta nova SHALL ser *Busca normal*. A linha SHALL oferecer o modo pelo seletor, sem campos numéricos de profundidade ou de entradas. Alterar o modo SHALL aplicar-se à próxima busca daquela pasta, sem alterar os modos das outras. O painel SHALL indicar quando uma pasta está dentro de outra, explicando que a externa não a visita enquanto ela estiver habilitada.

#### Scenario: Modo padrão
- **WHEN** o usuário adiciona uma pasta
- **THEN** ela aparece com *Busca normal* selecionada

#### Scenario: Alterar o modo de uma pasta
- **WHEN** o usuário muda uma pasta para *Busca profunda*
- **THEN** o modo é persistido, as outras pastas mantêm os seus e o valor vale para a próxima busca

#### Scenario: Pasta aninhada
- **WHEN** o usuário adiciona uma pasta que está dentro de outra já listada
- **THEN** a nova pasta mostra a indicação de aninhamento e continua com seletor próprio

#### Scenario: Sem campos numéricos
- **WHEN** o usuário abre a linha de uma pasta
- **THEN** não há campo de profundidade nem de quantidade de itens, apenas o seletor de modo
