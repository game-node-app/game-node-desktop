# desktop-settings

## MODIFIED Requirements

### Requirement: Navegação por tópicos
A navegação lateral SHALL listar os tópicos em três grupos rotulados, nesta ordem: Conta (Conta e sincronização); Biblioteca (Lojas, Jogos DRM-free, Compatibilidade, Overlay, Emuladores, Backups); Aplicativo (Geral, Big Picture, Ferramentas, Plugins, Sobre). Compatibilidade, o painel do Proton, SHALL aparecer só no Linux. Overlay SHALL configurar o MangoHud no Linux e o RTSS no Windows. Cada tópico SHALL ter ícone e rótulo, e exatamente um SHALL aparecer selecionado. O rodapé SHALL mostrar "GameNode Desktop" e a versão instalada.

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

#### Scenario: Tópicos de cada sistema
- **WHEN** o usuário abre as configurações no Windows
- **THEN** a navegação mostra Overlay, e não mostra Compatibilidade

## ADDED Requirements

### Requirement: Painel MangoHud
No Linux, o painel Overlay SHALL mostrar o perfil padrão com uma prévia e quantos jogos o usam, e SHALL permitir escolher entre o perfil do GameNode e o `MangoHud.conf` do usuário.

#### Scenario: Editar o perfil padrão
- **WHEN** o usuário muda uma opção do perfil do GameNode
- **THEN** a mudança vale na hora, sem um botão Salvar, para todos os jogos que usam o perfil padrão

#### Scenario: Usuário sem arquivo próprio
- **WHEN** o `MangoHud.conf` do usuário não existe
- **THEN** a opção de usar esse arquivo aparece desativada e diz que ele não foi encontrado

#### Scenario: MangoHud não instalado
- **WHEN** o MangoHud não está instalado
- **THEN** o painel diz isso, oferece "Verificar de novo", e avisa quantos jogos de lojas podem não abrir por causa disso
