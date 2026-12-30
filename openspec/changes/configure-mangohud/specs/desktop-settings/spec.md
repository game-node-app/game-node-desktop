# desktop-settings

## MODIFIED Requirements

### Requirement: Navegação por tópicos
A navegação lateral SHALL listar os tópicos em três grupos rotulados, nesta ordem: Conta (Conta e sincronização); Biblioteca (Lojas, Jogos DRM-free, Proton, MangoHud, Emuladores, Backups); Aplicativo (Geral, Ferramentas, Plugins, Sobre). Proton e MangoHud SHALL aparecer só no Linux. Cada tópico SHALL ter ícone e rótulo, e exatamente um SHALL aparecer selecionado. O rodapé da navegação SHALL mostrar "GameNode Desktop" e a versão instalada.

#### Scenario: Grupos da navegação
- **WHEN** o usuário abre as configurações
- **THEN** a navegação mostra os rótulos Conta, Biblioteca e Aplicativo com seus tópicos na ordem definida, e o rodapé mostra "GameNode Desktop" e a versão instalada

#### Scenario: Trocar de tópico
- **WHEN** o usuário seleciona Jogos DRM-free, Plugins, Backups ou Ferramentas na navegação lateral
- **THEN** o tópico escolhido aparece selecionado, o painel mostra seu título e descrição, e o conteúdo começa no topo

#### Scenario: Quantidade de plugins
- **WHEN** o aplicativo tem quatro plugins declarados para esta plataforma
- **THEN** o tópico Plugins mostra a quantidade ao lado do rótulo

#### Scenario: Tópico que dura só nesta execução
- **WHEN** o usuário fecha o modal em Sobre e o reabre sem reiniciar o aplicativo
- **THEN** o modal abre em Conta e sincronização

#### Scenario: Tópicos só do Linux
- **WHEN** o usuário abre as configurações no Windows
- **THEN** a navegação não mostra Proton nem MangoHud

## ADDED Requirements

### Requirement: Painel MangoHud
No Linux, o painel MangoHud SHALL mostrar o perfil padrão com uma prévia e quantos jogos o usam, e SHALL permitir escolher entre o perfil do GameNode e o `MangoHud.conf` do usuário.

#### Scenario: Editar o perfil padrão
- **WHEN** o usuário muda uma opção do perfil do GameNode
- **THEN** a mudança vale na hora, sem um botão Salvar, para todos os jogos que usam o perfil padrão

#### Scenario: Usuário sem arquivo próprio
- **WHEN** o `MangoHud.conf` do usuário não existe
- **THEN** a opção de usar esse arquivo aparece desativada e diz que ele não foi encontrado

#### Scenario: MangoHud não instalado
- **WHEN** o MangoHud não está instalado
- **THEN** o painel diz isso, oferece "Verificar de novo", e avisa quantos jogos de lojas podem não abrir por causa disso
