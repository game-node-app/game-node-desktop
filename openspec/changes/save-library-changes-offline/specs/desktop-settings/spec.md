# Spec Delta

## MODIFIED Requirements

### Requirement: Painel Conta
O painel Conta e sincronização SHALL mostrar o estado da conta: avatar ou um marcador, nome de exibição, o método de armazenamento da sessão, o indicador Conectado ou Offline, Abrir perfil e Sair quando há sessão. Offline ou com mudanças pendentes, SHALL mostrar quantas mudanças esperam pelo GameNode e, offline, Tentar agora. Sem sessão, SHALL mostrar "Sem sessão" e os botões de entrar pelo navegador com GameNode via Google, Discord e Twitter.

#### Scenario: Conta conectada
- **WHEN** há sessão válida e o usuário abre Conta e sincronização
- **THEN** o painel mostra a identidade conectada, o método de armazenamento da sessão, Abrir perfil e Sair

#### Scenario: Mudanças pendentes
- **WHEN** o GameNode não responde e duas mudanças esperam
- **THEN** o painel mostra Offline, duas mudanças pendentes e Tentar agora

#### Scenario: Sem sessão
- **WHEN** não há sessão e o usuário abre Conta e sincronização
- **THEN** o painel oferece entrar pelo navegador com Google, Discord ou Twitter e não oferece Sair nem Sincronizar agora

#### Scenario: Sair pela conta
- **WHEN** o usuário ativa Sair no painel Conta e sincronização
- **THEN** a saída ocorre como pelo menu do app, e o painel passa a mostrar o estado sem sessão

#### Scenario: Abrir perfil
- **WHEN** o usuário ativa Abrir perfil
- **THEN** a página do usuário no GameNode abre no navegador do sistema e o modal continua aberto
