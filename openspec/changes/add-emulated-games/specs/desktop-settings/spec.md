# Spec Delta

## MODIFIED Requirements

### Requirement: Navegação por tópicos
A navegação lateral SHALL listar os tópicos em três grupos rotulados, nesta ordem: Conta (Conta e sincronização); Biblioteca (Lojas, Jogos DRM-free, Emuladores, Backups); Aplicativo (Geral, Ferramentas, Plugins, Sobre). Cada tópico SHALL ter ícone e rótulo, e exatamente um SHALL aparecer selecionado. O rodapé da navegação SHALL mostrar "GameNode Desktop" e a versão instalada.

#### Scenario: Grupos da navegação
- **WHEN** o usuário abre as configurações
- **THEN** a navegação mostra os rótulos Conta, Biblioteca e Aplicativo com seus tópicos na ordem definida, e o rodapé mostra "GameNode Desktop" e a versão instalada

#### Scenario: Trocar de tópico
- **WHEN** o usuário seleciona Jogos DRM-free, Emuladores, Plugins, Backups ou Ferramentas na navegação lateral
- **THEN** o tópico escolhido aparece selecionado, o painel mostra seu título e descrição, e o conteúdo começa no topo

#### Scenario: Quantidade de plugins
- **WHEN** o aplicativo tem quatro plugins declarados para esta plataforma
- **THEN** o tópico Plugins mostra a quantidade ao lado do rótulo

#### Scenario: Tópico que dura só nesta execução
- **WHEN** o usuário fecha o modal em Sobre e o reabre sem reiniciar o aplicativo
- **THEN** o modal abre em Conta e sincronização

## ADDED Requirements

### Requirement: Painel Emuladores
O tópico Emuladores SHALL existir no Windows e no Linux e SHALL ter três partes: os emuladores, com o estado e o local de
cada um; as pastas de jogos, com o console, a quantidade de jogos e o estado; e o emulador escolhido para cada console que
tem jogos. As regras de cada parte são as de `desktop-emulated-games`.

#### Scenario: Primeira vez
- **WHEN** o usuário abre Emuladores sem nenhuma pasta de jogos
- **THEN** o painel mostra os emuladores encontrados e a ação Adicionar pasta de jogos

#### Scenario: Emulador não encontrado
- **WHEN** um emulador conhecido não está neste computador
- **THEN** ele fica fora da lista principal e pode ser adicionado com Escolher programa

#### Scenario: Pasta indisponível
- **WHEN** o disco de uma pasta de jogos não está conectado
- **THEN** a linha mostra o ícone e o estado Indisponível e mantém a quantidade de jogos conhecida

#### Scenario: Escolha por console
- **WHEN** dois emuladores disponíveis abrem jogos de PlayStation 2
- **THEN** a linha do console permite escolher um deles, e a escolha vale para o próximo início

#### Scenario: Busca nas configurações
- **WHEN** o usuário busca por `emulador` ou `ROM`
- **THEN** o tópico Emuladores aparece no resultado

#### Scenario: Importar de outro programa
- **WHEN** há playlists do RetroArch, ou o ES-DE ou o EmuDeck indica uma pasta de jogos neste computador
- **THEN** o painel oferece importar, e nada é adicionado antes da confirmação

#### Scenario: Reconhecimento em andamento
- **WHEN** há arquivos que ainda não foram comparados com o RetroAchievements
- **THEN** o painel mostra quantos faltam, sem bloquear nenhuma ação
