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

### Requirement: Painel RTSS
No Windows, o painel Overlay SHALL mostrar o estado do RTSS com a ação que falta, o perfil padrão com uma prévia, e quantos jogos o usam.

#### Scenario: Editar o perfil padrão
- **WHEN** o usuário muda uma opção do perfil padrão
- **THEN** a mudança vale na hora, sem um botão Salvar, para todos os jogos que usam o perfil padrão; só o limite de FPS espera por "Aplicar"

#### Scenario: Configuração pendente
- **WHEN** o RTSS está instalado e ainda não foi configurado
- **THEN** o painel oferece configurar o RTSS e avisa que o Windows vai pedir permissão de administrador

#### Scenario: RTSS pronto
- **WHEN** o RTSS está configurado e aberto
- **THEN** o painel diz que ele está pronto e oferece "Remover do RTSS"

#### Scenario: Limite de FPS
- **WHEN** o usuário vê o perfil padrão no Windows
- **THEN** o painel oferece o limite de FPS com "Aplicar" e avisa que ele vale também para jogos desativados e outros programas 3D
