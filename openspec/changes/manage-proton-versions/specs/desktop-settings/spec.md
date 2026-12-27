# Spec Delta

## ADDED Requirements

### Requirement: Instalar e remover versões no painel Proton
No Linux, o painel Proton SHALL mostrar, nesta ordem, a versão padrão, as versões deste computador e os projetos que oferecem versões. Uma versão instalada SHALL mostrar tamanho, com quem é compartilhada, quantos jogos a usam, Usar como padrão, Abrir pasta e Remover. As pastas adicionadas pelo usuário SHALL ficar recolhidas até o usuário ou a busca abri-las.

#### Scenario: Instalar e usar como padrão
- **WHEN** a instalação de uma versão termina
- **THEN** ela passa para as instaladas e oferece Usar como padrão, sem mudar o padrão sozinha

#### Scenario: Ver jogos
- **WHEN** o usuário ativa a quantidade de jogos de uma versão
- **THEN** um menu lista esses jogos

#### Scenario: Versão que não pode ser removida
- **WHEN** a versão está numa pasta em que o aplicativo não instala
- **THEN** Remover fica desativado e diz o motivo

### Requirement: Obter versões por projeto no painel Proton
Cada projeto SHALL ocupar uma só linha, com para que serve, a versão mais nova, data, tamanho e Instalar, que vira progresso com Cancelar sem mover a página. As outras versões de um projeto SHALL ficar em uma janela própria.

#### Scenario: Obter a versão mais nova
- **WHEN** o usuário abre o painel e a versão mais nova de um projeto não está instalada
- **THEN** a linha do projeto oferece Instalar para ela, sem listar as antigas na página

#### Scenario: Escolher uma versão antiga
- **WHEN** o usuário ativa Outras versões de um projeto
- **THEN** uma janela lista as versões recentes dele, da mais nova para a mais antiga, e cada uma pode ser instalada
